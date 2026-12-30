#include "client_mp.h"
#include <stddef.h>
#include <stdio.h>

extern clientConnection_t clientConnections[1];
#define clc clientConnections[0]
extern clientActive_t clients[1];
extern dvar_t *net_profile;

#define CLC_CHALLENGE_OFF offsetof(clientConnection_t, challenge)
#define CLC_RELIABLEACK_OFF offsetof(clientConnection_t, reliableAcknowledge)
#define CLC_RELIABLECMDS_OFF offsetof(clientConnection_t, reliableCommands)
#define CLC_SERVERMSGSEQ_OFF offsetof(clientConnection_t, serverMessageSequence)
#define CLC_SERVERCMDSEQ_OFF offsetof(clientConnection_t, serverCommandSequence)
#define CLC_SERVERCMDS_OFF offsetof(clientConnection_t, serverCommands)
#define CLC_NETCHAN_OFF offsetof(clientConnection_t, netchan)
#define CLC_NETCHAN_PPROF_OFF (offsetof(clientConnection_t, netchan) + offsetof(netchan_t, pProf))
#define CLC_POOBPROF_OFF offsetof(clientConnection_t, pOOBProf)

#define CL_SERVERID_OFF 0x8628

#define RELIABLECMD_SIZE 1024

extern bool Netchan_TransmitNextFragment(netchan_t *chan);
extern bool Netchan_Transmit(netchan_t *chan, int length, const byte *data);
extern void NetProf_PrepProfiling(netProfileInfo_t **prof);
extern void NetProf_AddPacket(netProfileStream_t *stream, int iLength, qboolean bFragment);
extern void NetProf_UpdateStatistics(netProfileStream_t *stream);
extern "C" int Com_sprintf(char *dest, int size, const char *fmt, ...);
extern void Com_Printf(const char *fmt, ...);
extern void CL_DrawString(int x, int y, const char *str, int color, int size);
extern const dvar_t *cl_profileTextHeight;
extern bool NET_SendPacket( netsrc_t sock, int length, const void *data, netadr_t to );

void CL_Netchan_Decode(byte *data, int size);
void CL_Netchan_TransmitNextFragment(netchan_t *chan);
void CL_Netchan_Transmit(netchan_t *chan, byte *data, int length);
void CL_Netchan_AddOOBProfilePacket(int iLength);
void CL_Netchan_SendOOBPacket(int iLength, const void *pData, netadr_t to);
void CL_Netchan_PrintProfileStats(qboolean bPrintToConsole);

static void CL_Netchan_Encode(byte *data, int size)
{
    const char *string;
    byte key;
    int index;
    int i;

    string = clc.serverCommands[clc.serverCommandSequence & 0x7f];
    index = 0;
    key = (byte)clc.challenge ^ (byte)clients[0].serverId ^ (byte)clc.serverMessageSequence;

    for (i = 0; i < size; i++, data++) {
        if (!string[index])
            index = 0;
        key ^= string[index] << (i & 1);
        index++;
        *data ^= key;
    }
}

void CL_Netchan_Decode(byte *data, int size)
{
    byte *clc_base;
    int reliableAcknowledge;
    const char *string;
    byte key;
    int challenge;
    int index;
    int i;

    clc_base = (byte *)&::clc;

    reliableAcknowledge = ((clientConnection_t *)clc_base)->reliableAcknowledge;
    string = ((clientConnection_t *)clc_base)->reliableCommands[reliableAcknowledge & 0x7f];

    index = 0;
    key = (byte)clc.challenge ^ (byte)clc.serverMessageSequence;
    challenge = clc.challenge;

    for (i = 0; i < size; i++, data++) {
        if (!string[index])
            index = 0;
        key ^= string[index] << (i & 1);
        index++;
        *data ^= key;
    }

}

void CL_Netchan_TransmitNextFragment(netchan_t *chan)
{
    Netchan_TransmitNextFragment(chan);
}

void CL_Netchan_Transmit(netchan_t *chan, byte *data, int length)
{
    CL_Netchan_Encode(data + 9, length - 9);
    Netchan_Transmit(chan, length, data);
}

void CL_Netchan_AddOOBProfilePacket(int iLength)
{
    if (net_profile->current.integer)
    {
        NetProf_PrepProfiling(&clc.pOOBProf);
        NetProf_AddPacket(&clc.pOOBProf->send, iLength, 0);
    }
}

void CL_Netchan_SendOOBPacket(int iLength, const void *pData, netadr_t to)
{
    byte *clc_base;

    if (*(int *)pData != -1) {
        Com_Printf("CL_Netchan_SendOOBPacket used to send non-OOB packet.\n");
    }

    clc_base = (byte *)&::clc;
    NetProf_PrepProfiling(&((clientConnection_t *)clc_base)->pOOBProf);

    NET_SendPacket(NS_CLIENT1, iLength, pData, to);

    if (net_profile->current.integer == 0)
        return;

    NetProf_PrepProfiling(&((clientConnection_t *)clc_base)->pOOBProf);
    NetProf_AddPacket(&((clientConnection_t *)clc_base)->pOOBProf->send, iLength, 0);
}



void CL_Netchan_UpdateProfileStats(void)
{
    if (clc.netchan.pProf) {
        NetProf_UpdateStatistics(&clc.netchan.pProf->send);
        NetProf_UpdateStatistics(&clc.netchan.pProf->recieve);
    }

    if (clc.pOOBProf) {
        NetProf_UpdateStatistics(&clc.pOOBProf->send);
        NetProf_UpdateStatistics(&clc.pOOBProf->recieve);
    }
}

static void CL_ProfDraw(int y, const char *line)
{
    CL_DrawString(32, y, line, 0, cl_profileTextHeight->current.integer);
}

void CL_Netchan_PrintProfileStats(qboolean bPrintToConsole)
{
    char szLine[1024];
    int iTotalBPSSent = 0;
    int iTotalBPSRecieved = 0;
    int iYPos = 0x50;
    netProfileInfo_t *pOOBProf;
    netProfileInfo_t *pProf;

    if (clc.netchan.pProf) {
        NetProf_UpdateStatistics(&clc.netchan.pProf->send);
        NetProf_UpdateStatistics(&clc.netchan.pProf->recieve);
    }

    if (clc.pOOBProf) {
        NetProf_UpdateStatistics(&clc.pOOBProf->send);
        NetProf_UpdateStatistics(&clc.pOOBProf->recieve);
    }

    if (bPrintToConsole) {
        Com_Printf("\n\n");
    }

    Com_sprintf(szLine, 0x400, "====================");
    if (bPrintToConsole) {
        Com_Printf("%s\n", szLine);
    } else {
        iYPos = 0x5a;
        CL_ProfDraw(iYPos, szLine);
    }

    Com_sprintf(szLine, 0x400, "Client Network Profile:");
    if (bPrintToConsole) {
        Com_Printf("%s\n\n", szLine);
    } else {
        iYPos += 0xa;
        CL_ProfDraw(iYPos, szLine);
        iYPos += 0xa;
    }

    Com_sprintf(szLine, 0x400, "      Source    bps   max   min frag%%");
    if (bPrintToConsole) {
        Com_Printf("%s\n", szLine);
    } else {
        iYPos += 0xa;
        CL_ProfDraw(iYPos, szLine);
    }

    if (clc.pOOBProf) {
        pOOBProf = clc.pOOBProf;
        iTotalBPSSent += pOOBProf->send.iBytesPerSecond;
        iTotalBPSRecieved += pOOBProf->recieve.iBytesPerSecond;

        Com_sprintf(szLine, 0x400, "    OOB Sent: %5i %5i %5i    -",
                    iTotalBPSSent,
                    pOOBProf->send.iLargestPacket,
                    pOOBProf->send.iSmallestPacket);
        if (bPrintToConsole) {
            Com_Printf("%s\n", szLine);
        } else {
            iYPos += 0xa;
            CL_ProfDraw(iYPos, szLine);
        }

        Com_sprintf(szLine, 0x400, "OOB Recieved: %5i %5i %5i    -",
                    pOOBProf->recieve.iBytesPerSecond,
                    pOOBProf->recieve.iLargestPacket,
                    pOOBProf->recieve.iSmallestPacket);
        if (bPrintToConsole) {
            Com_Printf("%s\n", szLine);
        } else {
            iYPos += 0xa;
            CL_ProfDraw(iYPos, szLine);
        }
    } else {

        Com_sprintf(szLine, 0x400, "    OOB Sent:     0     0     0    -");
        if (bPrintToConsole) {
            Com_Printf("%s\n", szLine);
        } else {
            iYPos += 0xa;
            CL_ProfDraw(iYPos, szLine);
        }

        Com_sprintf(szLine, 0x400, "OOB Recieved:     0     0     0    -");
        if (bPrintToConsole) {
            Com_Printf("%s\n", szLine);
        } else {
            iYPos += 0xa;
            CL_ProfDraw(iYPos, szLine);
        }
    }

    if (clc.netchan.pProf) {
        pProf = clc.netchan.pProf;
        iTotalBPSSent += pProf->send.iBytesPerSecond;
        iTotalBPSRecieved += pProf->recieve.iBytesPerSecond;

        Com_sprintf(szLine, 0x400, "        Sent: %5i %5i %5i  %3i%%",
                    pProf->send.iBytesPerSecond,
                    pProf->send.iLargestPacket,
                    pProf->send.iSmallestPacket,
                    pProf->send.iFragmentPercentage);
        if (bPrintToConsole) {
            Com_Printf("%s\n", szLine);
        } else {
            iYPos += 0xa;
            CL_ProfDraw(iYPos, szLine);
        }

        Com_sprintf(szLine, 0x400, "    Recieved: %5i %5i %5i  %3i%%",
                    pProf->recieve.iBytesPerSecond,
                    pProf->recieve.iLargestPacket,
                    pProf->recieve.iSmallestPacket,
                    pProf->recieve.iFragmentPercentage);
        if (bPrintToConsole) {
            Com_Printf("%s\n", szLine);
        } else {
            iYPos += 0xa;
            CL_ProfDraw(iYPos, szLine);
        }
    } else {

        Com_sprintf(szLine, 0x400, "        Sent:     0     0     0    0%");
        if (bPrintToConsole) {
            Com_Printf("%s\n", szLine);
        } else {
            iYPos += 0xa;
            CL_ProfDraw(iYPos, szLine);
        }

        Com_sprintf(szLine, 0x400, "    Recieved:     0     0     0    0%");
        if (bPrintToConsole) {
            Com_Printf("%s\n", szLine);
        } else {
            iYPos += 0xa;
            CL_ProfDraw(iYPos, szLine);
        }
    }

    Com_sprintf(szLine, 0x400, "       Total: %5i",
                iTotalBPSSent + iTotalBPSRecieved);
    if (bPrintToConsole) {
        Com_Printf("%s\n", szLine);
    } else {
        iYPos += 0xa;
        CL_ProfDraw(iYPos, szLine);
    }
}

