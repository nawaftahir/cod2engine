#include "client.h"
#include <stdlib.h>
#include <string.h>
#include "../universal/memfile.h"
#include "../qcommon/legacyhacks.h"

extern clientActive_t * const cl;
extern clientConnection_t * const clc;
extern clientStatic_t cls;
extern int com_time;
extern dvar_t *com_sv_running;

extern void Com_Printf(const char *fmt, ...);
extern void Com_DPrintf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern "C" int Com_sprintf(char *dest, size_t size, const char *fmt, ...);
extern "C" char *va(const char *format, ...);
extern "C" int I_stricmp(const char *s1, const char *s2);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern const char *Info_ValueForKey(const char *s, const char *key);
extern void Com_StripExtension(const char *in, char *out);
extern int Sys_Milliseconds(void);
extern int Cmd_Argc(void);
extern const char *Cmd_Argv(int arg);
extern void Cbuf_AddText(const char *text);
extern void Cbuf_Execute(void);
extern void Com_Shutdown(const char *finalmsg);
extern const char *Dvar_GetString(const char *dvarName);
extern void Dvar_SetBoolByName(const char *dvarName, bool value);
extern void Dvar_SetIntByName(const char *dvarName, int value);
extern void Dvar_SetStringByName(const char *dvarName, const char *value);
extern const char *SL_ConvertToString(unsigned int stringValue);

extern int FS_Read(void *buffer, int len, fileHandle_t h);
extern "C" int FS_ReadFile(const char *qpath, void **buffer);
extern int FS_Write(const void *buffer, int len, fileHandle_t h);
extern void FS_FCloseFile(fileHandle_t f);
extern fileHandle_t FS_FOpenFileWrite(const char *filename);
extern int FS_FOpenFileRead(const char *filename, fileHandle_t *file, qboolean uniqueFILE);
extern void FS_ConvertPath(char *s);

extern "C" void *Z_MallocInternal(int size);
extern "C" void Z_FreeInternal(void *ptr);
extern "C" void *Z_VirtualAllocInternal(unsigned int size);
extern "C" void Z_VirtualFreeInternal(void *ptr);
extern "C" void *Hunk_AllocateTempMemoryInternal(int size);
extern void Hunk_ClearTempMemory(void);

extern void MSG_Init(msg_t *buf, byte *data, int length);
extern int MSG_ReadLong(msg_t *msg);
extern qboolean MSG_ReadString(msg_t *msg, char *buffer, int bufsize);
extern void MSG_WriteLong(msg_t *msg, int c);
extern void MSG_WriteString(msg_t *sb, const char *s);

extern const char *XModelGetName(const XModel *model);
extern XModel *XModelFindExisting(const char *name);
extern void DObjGetCreateParms(const DObj_s *obj, DObjModel_s *dobjModels, unsigned short *numModels, XAnimTree_s **tree, unsigned short *entnum);
extern XAnimTree_s *DObjGetTree(const DObj_s *obj);
extern void XAnimClearTree(XAnimTree_s *tree);
extern void XAnimSaveAnimTree(const XAnimTree_s *tree, MemoryFile *memFile);
extern void XAnimLoadAnimTree(XAnimTree_s *tree, MemoryFile *memFile);
extern DObj_s *Com_GetServerDObj(int handle);
extern void Com_SafeServerDObjFree(int handle);
extern void Com_ServerDObjCreate(DObjModel_s *dobjModels, unsigned short numModels, XAnimTree_s *tree, int handle);

extern int G_GetEntAnimTreeId(int entnum);
extern XAnimTree_s *G_GetEntAnimTreeForId(int entnum, int id);
extern void G_ArchiveSpecialEntityInfo(const entityState_t *es, MemoryFile *memFile);
extern void G_ClearDemoEntities(void);
extern void G_UpdateDemoEntity(entityState_t *es);
extern void G_SetModelIndex(int modelIndex, const char *name);
extern void G_SetClientDemoTime(int time);
extern entityState_t *SV_GetEntityState(int entnum);
extern void SV_SetConfigstring(int index, const char *val);
extern void SV_SendGameState(void);
extern void SV_SpawnServer(const char *server, qboolean savegame);

extern void SND_FadeAllSounds(float volume, int fadetime);
extern qboolean UI_IsFullscreen(void);
extern bool UI_AutoContinue(void);
extern void Con_Close(void);
extern void CL_Disconnect(void);
extern void CL_ParseServerMessage(msg_t *msg);
extern void CL_ArchiveClientState(MemoryFile *memFile);

void CL_DemoCompleted(void);
void CL_NextDemo(void);

void CL_WriteDemoShortCString(MemoryFile *memFile, const char *string)
{
    int len;

    if (string) {
        len = strlen(string) + 1;
        MemFile_WriteByte(memFile, len);
        MemFile_WriteData(memFile, len - 1, string);
    } else {
        MemFile_WriteByte(memFile, 0);
    }
}

char *CL_ReadDemoShortCString(MemoryFile *memFile, char *string)
{
    byte len;

    len = MemFile_ReadByte(memFile);
    if (!len)
        return NULL;

    len--;
    MemFile_ReadData(memFile, len, string);
    string[len] = 0;
    return string;
}

void CL_WriteDemoDObjModel(MemoryFile *memFile, const DObjModel_s *dobjModel)
{
    CL_WriteDemoShortCString(memFile, XModelGetName(dobjModel->model));
    CL_WriteDemoShortCString(memFile, dobjModel->boneName);
    MemFile_WriteByte(memFile, dobjModel->ignoreCollision);
}

void CL_ReadDemoDObjModel(MemoryFile *memFile, DObjModel_s *dobjModel)
{
    char string[256];

    dobjModel->model = XModelFindExisting(CL_ReadDemoShortCString(memFile, string));
    dobjModel->boneName = CL_ReadDemoShortCString(memFile, string);
    if (dobjModel->boneName)
        dobjModel->boneName = va("%s", dobjModel->boneName);

    dobjModel->ignoreCollision = MemFile_ReadByte(memFile);
}

void CL_WriteAnimTree(MemoryFile *memFile, int entnum, const XAnimTree_s *tree)
{
    if (!tree) {
        MemFile_WriteByte(memFile, 0);
        return;
    }

    MemFile_WriteByte(memFile, 1);
    MemFile_WriteShort(memFile, G_GetEntAnimTreeId(entnum));
    XAnimSaveAnimTree(tree, memFile);
}

XAnimTree_s *CL_ReadAnimTree(MemoryFile *memFile, int entnum)
{
    XAnimTree_s *tree;

    if (!MemFile_ReadByte(memFile))
        return NULL;

    tree = G_GetEntAnimTreeForId(entnum, MemFile_ReadShort(memFile));
    XAnimClearTree(tree);
    XAnimLoadAnimTree(tree, memFile);
    return tree;
}

void CL_WriteDemoDObj(int entnum, const DObj_s *obj)
{
    DObjModel_s dobjModels[8];
    MemoryFile memFile;
    XAnimTree_s *tree;
    unsigned short modelCount;
    unsigned short dobjEntnum;
    int i;

    DObjGetCreateParms(obj, dobjModels, &modelCount, &tree, &dobjEntnum);

    MemFile_InitForWriting(&memFile, 0x100000, cls.demobuf, true);
    CL_WriteAnimTree(&memFile, entnum, DObjGetTree(obj));
    MemFile_WriteByte(&memFile, modelCount);
    for (i = 0; i < modelCount; i++)
        CL_WriteDemoDObjModel(&memFile, &dobjModels[i]);

    FS_Write(&memFile.bytesUsed, 4, cls.demofile);
    FS_Write(memFile.buffer, memFile.bytesUsed, cls.demofile);
}

void CL_ReadDemoDObj(int entnum)
{
    DObjModel_s dobjModels[8];
    MemoryFile memFile;
    XAnimTree_s *tree;
    unsigned short modelCount;
    int i;

    if (FS_Read(&memFile.bufferSize, 4, cls.demofile) != 4)
        return;

    MemFile_InitForReading(&memFile, memFile.bufferSize, Hunk_AllocateTempMemoryInternal(memFile.bufferSize));
    if (FS_Read(memFile.buffer, memFile.bufferSize, cls.demofile) != memFile.bufferSize)
        return;

    tree = CL_ReadAnimTree(&memFile, entnum);
    modelCount = MemFile_ReadByte(&memFile);
    for (i = 0; i < modelCount; i++)
        CL_ReadDemoDObjModel(&memFile, &dobjModels[i]);

    Com_ServerDObjCreate(dobjModels, modelCount, tree, entnum);
    Hunk_ClearTempMemory();
}

void CL_WriteDemoDObjs(void)
{
    const DObj_s *obj;
    short entnum;

    for (entnum = 1; entnum < 2048; entnum++) {
        obj = Com_GetServerDObj(entnum);
        if (!obj)
            continue;

        FS_Write(&entnum, 2, cls.demofile);
        CL_WriteDemoDObj(entnum, obj);
    }

    entnum = 0;
    FS_Write(&entnum, 2, cls.demofile);
}

void CL_ClearDemoDObjs(void)
{
    int i;

    for (i = 1; i < 2048; i++)
        Com_SafeServerDObjFree(i);
}

void CL_ReadDemoDObjs(void)
{
    short entnum;

    CL_ClearDemoDObjs();

    while (1) {
        entnum = 0;
        FS_Read(&entnum, 2, cls.demofile);
        if (!entnum)
            break;

        CL_ReadDemoDObj(entnum);
    }
}

// name unknown
void CL_WriteDemoRun(const byte *data, byte zeroRun, byte nonZeroRun)
{
    if (nonZeroRun <= 3) {
        zeroRun |= nonZeroRun << 6;
        FS_Write(&zeroRun, 1, cls.demofile);
    } else {
        FS_Write(&zeroRun, 1, cls.demofile);
        FS_Write(&nonZeroRun, 1, cls.demofile);
    }

    FS_Write(data, nonZeroRun, cls.demofile);
}

// name unknown
int CL_ReadDemoRun(byte *data)
{
    byte readByte;
    int zeroRun;
    int nonZeroRun;

    FS_Read(&readByte, 1, cls.demofile);
    nonZeroRun = readByte >> 6;
    zeroRun = readByte & 0x3f;
    if (!nonZeroRun) {
        FS_Read(&readByte, 1, cls.demofile);
        nonZeroRun = readByte;
    }

    FS_Read(data, nonZeroRun, cls.demofile);
    return zeroRun + nonZeroRun;
}

// runs of nonzero bytes followed by up to 63 zero bytes, then the special entity info
void CL_WriteDemoEntityState(const entityState_t *es)
{
    int zeroRun;
    int nonZeroRun;
    int remaining;
    int maxRun;
    const byte *data;
    byte byteLen;
    byte memFileBuf[255];
    MemoryFile memFile;

    data = (const byte *)es;
    remaining = sizeof(*es);
    do {
        zeroRun = 0;
        nonZeroRun = 1;
        do {
            nonZeroRun += zeroRun;
            zeroRun = 0;

            maxRun = remaining < 255 ? remaining : 255;
            while (nonZeroRun < maxRun && data[nonZeroRun])
                nonZeroRun++;

            maxRun = remaining - nonZeroRun < 63 ? remaining - nonZeroRun : 63;
            while (zeroRun < maxRun && !data[nonZeroRun + zeroRun])
                zeroRun++;
        } while (zeroRun <= 2 && zeroRun < maxRun);

        CL_WriteDemoRun(data, zeroRun, nonZeroRun);
        data += nonZeroRun + zeroRun;
        remaining -= nonZeroRun + zeroRun;
    } while (remaining);

    MemFile_InitForWriting(&memFile, sizeof(memFileBuf), memFileBuf, true);
    G_ArchiveSpecialEntityInfo(es, &memFile);
    byteLen = memFile.bytesUsed;
    FS_Write(&byteLen, 1, cls.demofile);
    FS_Write(memFileBuf, byteLen, cls.demofile);
}

void CL_ReadDemoEntityState(entityState_t *es)
{
    int bytesRead;
    int remaining;
    byte *data;
    byte byteLen;
    byte memFileBuf[255];
    MemoryFile memFile;

    data = (byte *)es;
    remaining = sizeof(*es);
    memset(es, 0, sizeof(*es));

    do {
        bytesRead = CL_ReadDemoRun(data);
        data += bytesRead;
        remaining -= bytesRead;
    } while (remaining);

    FS_Read(&byteLen, 1, cls.demofile);
    if (byteLen) {
        FS_Read(memFileBuf, byteLen, cls.demofile);
        MemFile_InitForReading(&memFile, byteLen, memFileBuf);
        G_ArchiveSpecialEntityInfo(es, &memFile);
    }

    G_UpdateDemoEntity(es);
}

void CL_WriteDemoSnapshotData(void)
{
    int entIndex;

    for (entIndex = 0; entIndex < cl->snap.numEntities; entIndex++)
        CL_WriteDemoEntityState(SV_GetEntityState(cl->parseEntityNums[(cl->snap.parseEntitiesNum + entIndex) & 0x7ff]));

    CL_WriteDemoDObjs();
}

void CL_ReadDemoSnapshotData(void)
{
    int entIndex;

    G_ClearDemoEntities();

    for (entIndex = 0; entIndex < cl->snap.numEntities; entIndex++)
        CL_ReadDemoEntityState(SV_GetEntityState(cl->parseEntityNums[(cl->snap.parseEntitiesNum + entIndex) & 0x7ff]));

    CL_ReadDemoDObjs();
}

void CL_WriteDemoMessage(msg_t *msg, int headerBytes)
{
    int swlen;
    int len;

    swlen = clc->serverMessageSequence;
    FS_Write(&swlen, 4, cls.demofile);

    len = msg->cursize - headerBytes;
    swlen = len;
    FS_Write(&swlen, 4, cls.demofile);
    FS_Write(msg->data + headerBytes, len, cls.demofile);
}

void CL_StopRecord_f(void)
{
    int len;

    if (!cls.demorecording) {
        Com_Printf("Not recording a demo.\n");
        return;
    }

    len = -1;
    FS_Write(&len, 4, cls.demofile);
    FS_Write(&len, 4, cls.demofile);
    FS_FCloseFile(cls.demofile);
    cls.demofile = 0;
    cls.demorecording = 0;
    Z_VirtualFreeInternal(cls.demobuf);
    cls.demobuf = NULL;
    Com_Printf("Stopped demo.\n");
}

void CL_Record_f(void)
{
    char name[256];
    char demoName[64];
    byte bufData[0x4000];
    msg_t buf;
    int i;
    int len;
    byte nameLen;
    const char *s;
    MemoryFile memFile;
    int number;

    if (Cmd_Argc() > 2) {
        Com_Printf("record <demoname>\n");
        return;
    }

    if (cls.demorecording) {
        Com_Printf("Already recording.\n");
        return;
    }

    if (clc->state != CA_ACTIVE) {
        Com_Printf("You must be in a level to record.\n");
        return;
    }

    if (Cmd_Argc() == 2) {
        I_strncpyz(demoName, Cmd_Argv(1), sizeof(demoName));
        Com_sprintf(name, sizeof(name), "demos/%s.spd", demoName);
    } else {
        for (number = 0; number <= 9999; number++) {
            Com_sprintf(demoName, sizeof(demoName), "demo%04i", number);
            Com_sprintf(name, sizeof(name), "demos/%s.spd", demoName);

            len = FS_ReadFile(name, NULL);
            if (len <= 0)
                break;
        }
    }

    Com_Printf("recording to %s.\n", name);
    cls.demofile = FS_FOpenFileWrite(name);
    if (!cls.demofile) {
        Com_Printf("ERROR: couldn't open.\n");
        return;
    }

    cls.demorecording = 1;
    cls.demobuf = (char *)Z_VirtualAllocInternal(0x100000);
    I_strncpyz(cls.demoName, demoName, sizeof(cls.demoName));

    MSG_Init(&buf, bufData, sizeof(bufData));
    MSG_WriteLong(&buf, clc->serverCommands.header.sent);
    for (i = 0; i < 2048; i++)
        MSG_WriteString(&buf, SL_ConvertToString(cl->configstrings[i]));

    s = Info_ValueForKey(SL_ConvertToString(cl->configstrings[0]), "mapname");
    nameLen = strlen(s);
    FS_Write(&nameLen, 1, cls.demofile);
    FS_Write(s, nameLen, cls.demofile);

    MemFile_InitForWriting(&memFile, 0x100000, cls.demobuf, true);
    CL_ArchiveClientState(&memFile);
    FS_Write(&memFile.bytesUsed, 4, cls.demofile);
    FS_Write(memFile.buffer, memFile.bytesUsed, cls.demofile);

    len = 0;
    FS_Write(&len, 4, cls.demofile);
    len = buf.cursize;
    FS_Write(&len, 4, cls.demofile);
    FS_Write(buf.data, buf.cursize, cls.demofile);
}

// name unknown
bool CL_StayAfterDemo(void)
{
    if (!UI_IsFullscreen())
        return false;
    if (UI_AutoContinue())
        return false;
    return true;
}

void CL_DemoCompleted(void)
{
    int time;

    CL_ClearDemoDObjs();

    if (cls.isTimeDemo) {
        time = Sys_Milliseconds() - cls.timeDemoStart;
        if (time > 0)
            Com_Printf("%i frames, %3.1f seconds: %3.1f fps\n", cls.timeDemoFrames, time / 1000.0, cls.timeDemoFrames * 1000.0 / time);
    }

    if (cls.timeDemoLog) {
        FS_FCloseFile(cls.timeDemoLog);
        cls.timeDemoLog = 0;
    }

    FS_FCloseFile(cls.demofile);
    cls.demofile = 0;
    cls.demoplaying = 0;

    if (CL_StayAfterDemo())
        return;

    Com_Shutdown("EXE_DEMOFINISHED");
    CL_NextDemo();
}

qboolean CL_GetDemoMessage(msg_t *buf, byte *bufData, int bufDataSize)
{
    int s;

    if (!cls.demofile) {
        CL_DemoCompleted();
        return 0;
    }

    if (FS_Read(&s, 4, cls.demofile) != 4) {
        CL_DemoCompleted();
        return 0;
    }
    clc->serverMessageSequence = s;

    MSG_Init(buf, bufData, bufDataSize);

    if (FS_Read(&buf->cursize, 4, cls.demofile) != 4) {
        CL_DemoCompleted();
        return 0;
    }

    if (buf->cursize == -1) {
        CL_DemoCompleted();
        return 0;
    }

    if (buf->cursize > buf->maxsize)
        Com_Error(ERR_DROP, "\x15" "CL_GetDemoMessage: demoMsglen > MAX_MSGLEN");

    if (FS_Read(buf->data, buf->cursize, cls.demofile) != buf->cursize) {
        Com_Printf("Demo file was truncated.\n");
        CL_DemoCompleted();
        return 0;
    }

    clc->lastPacketTime = cls.realtime;
    buf->readcount = 0;
    return 1;
}

void CL_ReadDemoMessage(void)
{
    msg_t buf;
    byte bufData[0x4000];

    if (CL_GetDemoMessage(&buf, bufData, sizeof(bufData)))
        CL_ParseServerMessage(&buf);
}

void CL_ReadDemoMessagesUntilNextSnap(void)
{
    int startSnapTime;

    startSnapTime = cl->snap.serverTime;
    do {
        if (!cls.demoplaying)
            break;
        CL_ReadDemoMessage();
    } while (startSnapTime == cl->snap.serverTime);
}

void CL_FinishLoadingDemo(void)
{
    msg_t buf;
    byte bufData[0x4000];
    char cs[1024];
    int csIndex;

    if (!CL_GetDemoMessage(&buf, bufData, sizeof(bufData)))
        return;

    clc->serverCommands.header.sent = MSG_ReadLong(&buf);
    for (csIndex = 0; csIndex < 2048; csIndex++) {
        MSG_ReadString(&buf, cs, sizeof(cs));

        if (cs[0] && csIndex >= CS_MODELS && csIndex < CS_MODELS + 256)
            G_SetModelIndex(csIndex - CS_MODELS, cs);
        else
            SV_SetConfigstring(csIndex, cs);
    }

    SV_SendGameState();
}

void CL_DemoPlaybackStartup(void)
{
    byte nameLen;
    char mapname[64];
    int len;
    void *buffer;
    MemoryFile memFile;

    nameLen = 0;
    if (FS_Read(&nameLen, 1, cls.demofile) != 1)
        return;
    if (nameLen >= 63)
        return;
    if (FS_Read(mapname, nameLen, cls.demofile) != nameLen)
        return;
    mapname[nameLen] = 0;

    if (FS_Read(&len, 4, cls.demofile) != 4)
        return;

    buffer = Z_MallocInternal(len);
    if (FS_Read(buffer, len, cls.demofile) != len) {
        Z_FreeInternal(buffer);
        return;
    }

    Dvar_SetBoolByName("sv_cheats", true);
    FS_ConvertPath(mapname);
    SV_SpawnServer(mapname, 0);
    MemFile_InitForReading(&memFile, len, buffer);
    CL_ArchiveClientState(&memFile);
    Z_FreeInternal(buffer);
}

void CL_PlayDemo_f(void)
{
    if (Cmd_Argc() != 2) {
        Com_Printf("%s <demoname>\n", Cmd_Argv(0));
        return;
    }

    if (com_sv_running->current.boolean) {
        Com_Printf("listen server cannot play a demo.\n");
        return;
    }

    CL_Disconnect();
    I_strncpyz(cls.demoName, Cmd_Argv(1), sizeof(cls.demoName));
    Com_StripExtension(cls.demoName, cls.demoName);
    cls.demoPending = 1;
    cls.isTimeDemo = I_stricmp(Cmd_Argv(0), "timedemo") == 0;
}

void CL_CheckStartPlayingDemo(void)
{
    char filename[256];

    if (!cls.demoPending)
        return;

    cls.demoPending = 0;
    Com_sprintf(filename, sizeof(filename), "demos/%s.spd", cls.demoName);
    FS_FOpenFileRead(filename, &cls.demofile, 1);
    if (!cls.demofile)
        Com_Error(ERR_DROP, va("EXE_ERR_CANT_READ\x15%s", filename));

    Con_Close();
    cls.demoplaying = 1;
    CL_DemoPlaybackStartup();
}

void CL_StartPlayingDemo(void)
{
    I_strncpyz(cls.servername, cls.demoName, sizeof(cls.servername));
    Dvar_SetIntByName("cl_paused", 0);
    legacyHacks->cg_norender = 0;
    SND_FadeAllSounds(1.0f, 0);
    CL_ReadDemoMessagesUntilNextSnap();
    G_SetClientDemoTime(cl->snap.serverTime);
    com_time = cl->snap.serverTime - 50;
    cls.timeDemoBaseTime = cl->snap.serverTime;
    cls.timeDemoFrames = 0;
}

void CL_StartDemoLoop(void)
{
    Cbuf_AddText("d1\n");
    cl->keyCatchers = 0;
    cl->displayHUDWithKeycatchUI = 0;
}

void CL_NextDemo(void)
{
    const char *nextdemo;

    nextdemo = Dvar_GetString("nextdemo");
    Com_DPrintf("CL_NextDemo: %s\n", nextdemo);
    if (!*nextdemo)
        return;

    Cbuf_AddText(nextdemo);
    Cbuf_AddText("\n");
    Dvar_SetStringByName("nextdemo", "");
    Cbuf_Execute();
}

int CL_DemoPlaybackTime(void)
{
    return cl->snap.serverTime;
}

qboolean CL_DemoPlaying(void)
{
    return cls.demoplaying;
}

qboolean CL_DemoRecording(void)
{
    return cls.demorecording;
}
