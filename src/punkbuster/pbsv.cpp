#include "pbsv.h"
struct Pb_Sv_Client_s;

void set_sv_punkbuster(char *value);
void Cmd_ExecuteString(const char *text);
void PB_DropClient(int clientNum, char *reason);
int Pb_Q_maxclients();
int Pb_Q_client(int clientNum, Pb_Sv_Client_s *c);
int Pb_Q_stats(int clientNum, char *data);
const char *Dvar_GetVariantString(const char *dvarName);
void PbMsgToScreen(char *prefix, char *msg);
void Com_Printf(const char *fmt, ...);
void SV_SendPbPacket(int datalen, char *data, int clientNum);
void Sys_PBSendUdpPacket(char *addr, unsigned short port, int datalen, char *data);
void PBdvar_set(const char *var_name, const char *value);

char *PbSvGameCommand(char *Cmd, char *Result);
char *PbSvGameQuery(int Qtype, char *Data);
char *PbSvGameMsg(char *Msg, int Type);
char *PbSvSendToClient(int DataLen, char *Data, int clientIndex);
char *PbSvSendToAddrPort(char *addr, unsigned short port, int DataLen, char *Data);


// original name unknown
inline void pbChmod(char *path)
{
	_chmod(path, PB_FILE_MODE);
}


inline int PbCopyFile(char *fromFn, char *toFn, int maxSize)
{
	FILE *fs;
	int res;
	FILE *ft;
	long siz;
	char *b;
	int r;
	int w;

	fs = fopen(fromFn, "rb");
	res = 0;
	if ( fs )
	{
		ft = fopen(toFn, "wb");
		if ( ft )
		{
			fseek(fs, 0, SEEK_END);
			siz = ftell(fs);
			if ( siz > 0 && ( !maxSize || siz < maxSize ) )
			{
				b = new char[siz];
				if ( b )
				{
					fseek(fs, 0, SEEK_SET);
					r = fread(b, 1, siz, fs);
					w = fwrite(b, 1, r, ft);
					delete b;
					if ( w == siz )
						res = 1;
				}
			}
			fclose(ft);
		}
		fclose(fs);
	}
	return res;
}


inline void stPbSv::getBasePath(char *path)
{
	if ( !m_GameQuery )
		return;
	m_GameQuery(103, strcpy(path, "fs_basepath"));
}

inline void stPbSv::copyIfNotExists(char *fn, char *basepath)
{
	char fromFn[511];
	char toFn[511];
	FILE *f;

	strcpy(toFn, m_cwd);
	strcat(toFn, fn);
	f = fopen(toFn, "rb");
	if ( f )
	{
		fclose(f);
	}
	else
	{
		strcpy(fromFn, basepath);
		strcat(fromFn, fn);
		PbCopyFile(fromFn, toFn, 0);
	}
}

inline void stPbSv::getHomePath()
{
	if ( !m_GameQuery )
		return;
	m_GameQuery(103, strcpy(m_cwd, "fs_homepath"));
	if ( !*m_cwd )
		_getcwd(m_cwd, 251);
	if ( *m_cwd && m_cwd[strlen(m_cwd) - 1] != *PB_SLASH )
		strcat(m_cwd, PB_SLASH);
	strcat(m_cwd, "pb" PB_SLASH);
}

inline char *stPbSv::makefn(char *buf, char *fn)
{
	char basepath[260];

	if ( !*m_cwd )
	{
		getHomePath();
		getBasePath(basepath);
		if ( basepath[strlen(basepath) - 1] != *PB_SLASH )
			strcat(basepath, PB_SLASH);
		strcat(basepath, "pb" PB_SLASH);
		if ( stricmp(basepath, m_cwd) && *basepath && *m_cwd )
		{
			_mkdir(m_cwd);
			copyIfNotExists("pbsv" PB_DLL, basepath);
			copyIfNotExists("pbcl" PB_DLL, basepath);
			copyIfNotExists("pbag" PB_DLL, basepath);
		}
	}
	strcpy(buf, m_cwd);
	strcat(buf, fn);
	return buf;
}

inline void stPbSv::UnloadClientDll()
{
	if ( m_ClInstance )
		FreeLibrary(m_ClInstance);
	m_ClInstance = 0;
}

inline void stPbSv::UnloadAgentDll()
{
	m_Agent = 0;
	if ( m_AgInstance )
		FreeLibrary(m_AgInstance);
	m_AgInstance = 0;
}

inline void stPbSv::uninitialize()
{
	m_GameCommand = 0;
	m_GameQuery = 0;
	m_GameMsg = 0;
	m_SendToClient = 0;
}

inline void stPbSv::initialize()
{
	uninitialize();
	m_GameCommand = PbSvGameCommand;
	m_GameQuery = PbSvGameQuery;
	m_GameMsg = PbSvGameMsg;
	m_SendToClient = PbSvSendToClient;
	m_SendToAddrPort = PbSvSendToAddrPort;
}

inline void stPbSv::UnloadServerDll()
{
	m_Md5 = 0;
	m_ProcessPbEvents = 0;
	m_AddPbEvent = 0;
	m_PassConnectString = 0;
	m_AuthClient = 0;
	m_TrapConsole = 0;
	if ( m_SvInstance )
		FreeLibrary(m_SvInstance);
	m_SvInstance = 0;
}

inline char *stPbSv::LoadServerDll()
{
	char fn[512];
	char extrafn[512];
	FILE *f;
#ifndef DEDICATED
	char *loadFailure = "PB Error: Server DLL Load Failure";
#else
#define loadFailure "PB Error: Server DLL Load Failure"
#endif

	if ( m_SvInstance )
		return NULL;
	UnloadServerDll();
	f = fopen(makefn(fn, "pbsvnew" PB_DLL), "rb");
	if ( f )
	{
		fclose(f);
		pbChmod(makefn(fn, "pbsvold" PB_DLL));
		remove(makefn(fn, "pbsvold" PB_DLL));
		rename(makefn(fn, "pbsv" PB_DLL), makefn(extrafn, "pbsvold" PB_DLL));
		pbChmod(makefn(fn, "pbsv" PB_DLL));
		remove(makefn(fn, "pbsv" PB_DLL));
		rename(makefn(fn, "pbsvnew" PB_DLL), makefn(extrafn, "pbsv" PB_DLL));
	}
	m_SvInstance = LoadLibraryA(makefn(fn, "pbsv" PB_DLL));
	if ( !m_SvInstance )
		return loadFailure;
	m_ProcessPbEvents = (tdPbProcessPbEvents)GetProcAddress(m_SvInstance, "sa");
	m_AddPbEvent = (tdPbAddSvEvent)GetProcAddress(m_SvInstance, "sb");
	if ( !m_ProcessPbEvents || !m_AddPbEvent )
	{
		UnloadServerDll();
		return "PB Error: Server DLL Get Procedure Failure";
	}
	m_ReloadServer = 0;
	return NULL;
}

inline char *stPbSv::AddPbEvent(int type, int clientIndex, int datalen, char *data, int retry)
{
	if ( !m_GameCommand )
		return NULL;
	if ( m_ReloadServer || !m_SvInstance )
	{
		if ( m_SvInstance )
		{
			UnloadServerDll();
			return NULL;
		}
		char *res = LoadServerDll();
		if ( res )
		{
			if ( type == 0x71 || type == 0x72 )
				return NULL;
			return res;
		}
	}
	return m_AddPbEvent(this, type, clientIndex, datalen, data, retry);
}

inline char *stPbSv::ProcessPbEvents(int n)
{
	if ( !m_GameCommand )
		return NULL;
	if ( !m_SvInstance )
	{
		if ( m_ReloadServer )
			AddPbEvent(16, -1, 0, "", 0);
		return NULL;
	}
	if ( m_ReloadServer )
	{
		UnloadServerDll();
		return NULL;
	}
	return m_ProcessPbEvents(this, n);
}

inline stPbSv::stPbSv()
{
	m_svId = 0x357afe24;
	strcpy(m_msgPrefix, "PunkBuster Server");
	m_SvInstance = 0;
	m_ReloadServer = 1;
	uninitialize();
	m_Md5 = 0;
	m_AddPbEvent = 0;
	m_ProcessPbEvents = 0;
	m_SendToAddrPort = 0;
	m_PassConnectString = 0;
	m_AuthClient = 0;
	m_TrapConsole = 0;
}

inline stPbSv::~stPbSv()
{
	UnloadServerDll();
	UnloadClientDll();
	UnloadAgentDll();
}


stPbSv pbsv;

char *g_ConsoleCaptureBuf = 0;
long g_ConsoleCaptureBufLen = 0;

void PbSvAddEvent(int event, int clientIndex, int datalen, char *data)
{
	pbsv.AddPbEvent(event, clientIndex, datalen, data, 0);
}

// original name unknown
void PbSvEvent15(int clientIndex, char *a, char *b)
{
	char buf[2050];

	if ( strlen(a) + strlen(b) > 2048 )
		return;
	strcpy(buf, a);
	strcat(buf, " ");
	strcat(buf, b);
	PbSvAddEvent(15, clientIndex, strlen(buf), buf);
}

void PbServerInitialize()
{
	pbsv.initialize();
	PbSvAddEvent(16, -1, 0, "");
	if ( !pbsv.m_AddPbEvent )
		set_sv_punkbuster("0");
}

void PbServerProcessEvents()
{
	pbsv.ProcessPbEvents(0);
}

void PbServerForceProcess()
{
	pbsv.ProcessPbEvents(-1);
}

void PbServerCompleteCommand(char *buf, int buflen)
{
	pbsv.AddPbEvent(0x33, -1, buflen, buf, 0);
}

void PbPassConnectString(char *fromAddr, char *connectString)
{
	if ( !pbsv.m_PassConnectString )
		return;
	pbsv.m_PassConnectString(&pbsv, fromAddr, connectString);
}

char *PbAuthClient(char *fromAddr, int cl_pb, char *cl_guid)
{
	if ( !pbsv.m_AuthClient )
		return NULL;
	return pbsv.m_AuthClient(&pbsv, fromAddr, cl_pb, cl_guid);
}

// original name unknown
char *PbSvEvent71()
{
	return pbsv.AddPbEvent(0x71, -1, 0, 0, 0);
}

void EnablePbSv()
{
	pbsv.AddPbEvent(0x75, -1, 0, 0, 0);
}

void DisablePbSv()
{
	pbsv.AddPbEvent(0x76, -1, 0, 0, 0);
}

void PbClientTrapConsole(char *text, int len);
void PbCaptureConsoleOutput(char *msg, int msglen)
{
	int len;

#ifndef DEDICATED
	PbClientTrapConsole(msg, msglen);
#endif
	if ( pbsv.m_TrapConsole )
		pbsv.m_TrapConsole(&pbsv, msg, msglen);
	if ( !g_ConsoleCaptureBuf )
		return;
	len = strlen(g_ConsoleCaptureBuf);
	if ( len + (int)strlen(msg) >= g_ConsoleCaptureBufLen )
		return;
	strcpy(g_ConsoleCaptureBuf + len, msg);
}

char *PbSvGameCommand(char *Cmd, char *Result)
{
	if ( !stricmp(Cmd, "set_sv_punkbuster") )
	{
		set_sv_punkbuster(Result);
	}
	else if ( !stricmp(Cmd, "ConCapBufLen") )
	{
		g_ConsoleCaptureBufLen = (long)Result;
	}
	else if ( !stricmp(Cmd, "ConCapBuf") )
	{
		g_ConsoleCaptureBuf = Result;
	}
	else if ( !stricmp(Cmd, "Cmd_Exec") )
	{
		int pbCmd = !strnicmp(Result, "pb_", 3);
		Cmd_ExecuteString(Result);
		if ( pbCmd )
			PbServerForceProcess();
	}
	else
	{
		char *arg1 = Result;
		char *end;
		char hold;

		while ( *arg1 == ' ' )
			arg1++;
		while ( *arg1 && *arg1 != ' ' )
			arg1++;
		end = arg1;
		while ( *arg1 == ' ' )
			arg1++;
		if ( !stricmp(Cmd, "DropClient") )
		{
			PB_DropClient(atoi(Result), arg1);
		}
		else if ( !stricmp(Cmd, "Cvar_Set") || !stricmp(Cmd, "Dvar_Set") )
		{
			hold = *end;
			*end = 0;
			PBdvar_set(Result, arg1);
			*end = hold;
		}
	}
	return 0;
}

char *PbSvGameQuery(int Qtype, char *Data)
{
	int clientIndex;

	Data[255] = 0;
	switch ( Qtype )
	{
	case 101:
		itoa(Pb_Q_maxclients(), Data, 10);
		break;
	case 102:
		clientIndex = atoi(Data);
		if ( !Pb_Q_client(clientIndex, (Pb_Sv_Client_s *)Data) )
			return "PB Error: Query Failed";
		break;
	case 103:
		strncpy(Data, Dvar_GetVariantString(Data), 255);
		break;
	case 114:
		clientIndex = atoi(Data);
		if ( !Pb_Q_stats(clientIndex, Data) )
			return "PB Error: Query Failed";
		break;
	}
	return NULL;
}

char *PbSvGameMsg(char *Msg, int Type)
{
	if ( strnicmp(pbsv.m_msgPrefix, "[skipnotify]", 12) )
		PbMsgToScreen(pbsv.m_msgPrefix, Msg);
	else
		Com_Printf("%s: %s\n", pbsv.m_msgPrefix + 12, Msg);
	return 0;
}

char *PbSvSendToClient(int DataLen, char *Data, int clientIndex)
{
	SV_SendPbPacket(DataLen, Data, clientIndex);
	return 0;
}

char *PbSvSendToAddrPort(char *addr, unsigned short port, int DataLen, char *Data)
{
	Sys_PBSendUdpPacket(addr, port, DataLen, Data);
	return 0;
}

#ifndef DEDICATED
// original names unknown
void PbSvUnused1(void)
{
}

void PbSvUnused2(void)
{
}
#endif
