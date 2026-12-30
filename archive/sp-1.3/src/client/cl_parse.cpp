#include "client.h"
#include <stdlib.h>
#include <string.h>

// the four names do not match the command values
static const char *svc_strings[256] = {
    "svc_gamestate",
    "svc_configstring",
    "svc_snapshot",
    "svc_EOF",
};

extern clientActive_t * const cl;
extern clientConnection_t * const clc;
extern clientStatic_t cls;
extern int com_time;
extern dvar_t *cl_shownet;

extern void Com_Printf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern const char *Info_ValueForKey(const char *s, const char *key);
extern void Dvar_SetCheatState(void);
extern const char *SL_ConvertToString(unsigned int stringValue);
extern "C" unsigned int SL_GetString_(const char *str, unsigned int user, int type);
extern void SL_RemoveRefToString(unsigned int stringValue);
extern void MSG_Init(msg_t *buf, byte *data, int length);
extern int MSG_ReadBits(msg_t *msg, int bits);
extern int MSG_ReadByte(msg_t *msg);
extern int MSG_ReadShort(msg_t *msg);
extern int MSG_ReadLong(msg_t *msg);
extern qboolean MSG_ReadString(msg_t *msg, char *buffer, int bufsize);
extern void MSG_ReadDeltaPlayerstate(msg_t *msg, playerState_t *to);
extern void MSG_WriteByte(msg_t *msg, int c);
extern void MSG_WriteShort(msg_t *msg, int c);
extern void MSG_WriteString(msg_t *sb, const char *s);
extern void CG_SetTime(int time);
extern void CG_ConfigStringModifiedInternal(int num);
extern void CG_ExecuteNewServerCommands(int latestSequence);
extern void CG_ServerCommand(void);
extern void G_SetClientDemoServerSnapTime(int time);
extern void CL_SetFrametime(int frametime, int animFrametime);
extern qboolean CL_PreprocessServerCommand(const char *s);
extern void CL_ReadDemoSnapshotData(void);
extern void CL_WriteDemoMessage(msg_t *msg, int headerBytes);

void SHOWNET(msg_t *msg, const char *s)
{
    if (cl_shownet->current.integer >= 2)
        Com_Printf("%3i %3i:%s\n", msg->readcount - 1, msg->cursize, s);
}

void CL_ParsePacketEntities(msg_t *msg, clSnapshot_t *newframe)
{
    int newnum;

    newframe->parseEntitiesNum = cl->parseEntitiesNum;
    newframe->numEntities = 0;

    while (1) {
        newnum = MSG_ReadBits(msg, 11);
        if (newnum == 0x7ff)
            break;

        cl->parseEntityNums[cl->parseEntitiesNum & 0x7ff] = newnum;
        cl->parseEntitiesNum++;
        newframe->numEntities++;
    }
}

void CL_ParseSnapshot(msg_t *msg)
{
    memset(&cl->snap, 0, sizeof(cl->snap));

    cl->snap.serverCommandNum = clc->serverCommands.header.sequence;
    cl->snap.serverTime = MSG_ReadLong(msg);
    cl->snap.messageNum = clc->serverMessageSequence;
    cl->snap.snapFlags = MSG_ReadByte(msg);
    cl->snap.valid = 1;

    SHOWNET(msg, "playerstate");
    MSG_ReadDeltaPlayerstate(msg, &cl->snap.ps);

    SHOWNET(msg, "packet entities");
    CL_ParsePacketEntities(msg, &cl->snap);

    memcpy(cl->snapshots, &cl->snap, sizeof(cl->snap));

    if (cl_shownet->current.integer == 3)
        Com_Printf("   snapshot:%i\n", cl->snap.messageNum);
}

void CL_SystemInfoChanged(void)
{
    const char *systemInfo;

    systemInfo = SL_ConvertToString(cl->configstrings[1]);
    if (cls.demoplaying)
        return;

    if (!atoi(Info_ValueForKey(systemInfo, "sv_cheats")))
        Dvar_SetCheatState();
}

void CL_ParseGamestate(unsigned short *configstrings)
{
    int i;
    const char *s;

    if (cl->cgameInitialized) {
        CG_SetTime(com_time);
        CL_SetFrametime(0, 0);
    }

    for (i = 0; i < 2048; i++) {
        s = SL_ConvertToString(configstrings[i]);

        if (cl->configstrings[i]) {
            if (!strcmp(s, SL_ConvertToString(cl->configstrings[i])))
                continue;
            SL_RemoveRefToString(cl->configstrings[i]);
        }

        cl->configstrings[i] = SL_GetString_(s, 0, 18);

        if (cl->isLoadComplete)
            CG_ConfigStringModifiedInternal(i);
    }

    CL_SystemInfoChanged();
}

void CL_ParseServerCommands(msg_t *msg)
{
    int count;
    int seq;
    char serverCommand[0x4000];

    count = MSG_ReadShort(msg);
    for (seq = 0; seq < count; seq++) {
        MSG_ReadString(msg, serverCommand, sizeof(serverCommand));
        if (CL_PreprocessServerCommand(serverCommand))
            CG_ServerCommand();
    }
}

void CL_RecordServerCommands(serverCommands_s *serverCommands)
{
    byte msgBuf[0x4000];
    msg_t msg;
    int seq;

    MSG_Init(&msg, msgBuf, sizeof(msgBuf));
    MSG_WriteByte(&msg, 3);
    MSG_WriteShort(&msg, serverCommands->header.sequence - serverCommands->header.sent);
    for (seq = serverCommands->header.sent + 1; seq <= serverCommands->header.sequence; seq++)
        MSG_WriteString(&msg, &serverCommands->buf[serverCommands->commands[seq & 0xff]]);

    MSG_WriteByte(&msg, 4);
    CL_WriteDemoMessage(&msg, 0);
}

void CL_ParseCommandString(serverCommands_s *serverCommands)
{
    int seq;
    int index;

    CG_ExecuteNewServerCommands(clc->serverCommands.header.sequence);
    if (clc->serverCommands.header.sequence == serverCommands->header.sequence)
        return;

    clc->serverCommands.header = serverCommands->header;
    memcpy(clc->serverCommands.buf, serverCommands->buf, serverCommands->header.rover);

    for (seq = serverCommands->header.sent + 1; seq <= serverCommands->header.sequence; seq++) {
        index = seq & 0xff;
        clc->serverCommands.commands[index] = serverCommands->commands[index];
    }

    if (cls.demorecording)
        CL_RecordServerCommands(serverCommands);
}

void CL_ParseServerMessage(msg_t *msg)
{
    int cmd;

    if (cl_shownet->current.integer == 1)
        Com_Printf("%i ", msg->cursize);
    else if (cl_shownet->current.integer >= 2)
        Com_Printf("------------------\n");

    while (1) {
        if (msg->readcount > msg->cursize)
            Com_Error(ERR_DROP, "\x15" "CL_ParseServerMessage: read past end of server message");

        cmd = MSG_ReadByte(msg);
        if (cmd == 4) {
            SHOWNET(msg, "END OF MESSAGE");
            break;
        }

        if (cl_shownet->current.integer >= 2) {
            if (!svc_strings[cmd])
                Com_Printf("%3i:BAD CMD %i\n", msg->readcount - 1, cmd);
            else
                SHOWNET(msg, svc_strings[cmd]);
        }

        switch (cmd) {
        case 2:
            CL_ParseSnapshot(msg);
            if (cls.demoplaying) {
                CL_ReadDemoSnapshotData();
                G_SetClientDemoServerSnapTime(cl->snap.serverTime);
            }
            break;
        case 3:
            CL_ParseServerCommands(msg);
            break;
        default:
            Com_Error(ERR_DROP, "\x15" "CL_ParseServerMessage: Illegible server message %d\n", cmd);
            break;
        }
    }
}
