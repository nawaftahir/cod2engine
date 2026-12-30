#ifndef PBSV_H
#define PBSV_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>

extern "C" int __cdecl _chmod(const char *path, int mode);

#define PB_SLASH "\\"
#define PB_DLL ".dll"
#define PB_FILE_MODE 0x180
#else
#include <strings.h>
#include <dlfcn.h>
#include <sys/stat.h>
#include <unistd.h>

#define PB_SLASH "/"
#define PB_DLL ".so"
#define PB_FILE_MODE 0777

typedef void *HMODULE;
#define LoadLibraryA(name) dlopen(name, RTLD_LAZY)
#define GetProcAddress dlsym
#define FreeLibrary dlclose
#define _chmod chmod
#define _getcwd getcwd
#define _mkdir(path) mkdir(path, 0777)
#define stricmp strcasecmp
#define strnicmp strncasecmp

inline char *itoa(int val, char *str, int radix)
{
	char buf[35];
	unsigned long u;
	unsigned long p;
	unsigned int d;

	if ( !str )
		return 0;
	strcpy(str, "0");
	if ( val && radix > 1 && radix <= 36 )
	{
		u = val;
		p = 34;
		buf[p] = 0;
		if ( val < 0 && radix == 10 )
			u = -val;
		while ( u )
		{
			d = u % radix;
			buf[--p] = d < 10 ? d + '0' : d + 'a' - 10;
			u /= radix;
		}
		if ( val < 0 && radix == 10 )
			buf[--p] = '-';
		strcpy(str, &buf[p]);
	}
	return str;
}
#endif

struct stPbSv;

typedef char *(*tdPbGameCommand)(char *, char *);
typedef char *(*tdPbGameQuery)(int, char *);
typedef char *(*tdPbGameMsg)(char *, int);
typedef char *(*tdPbSendToClient)(int, char *, int);
typedef char *(*tdPbAddSvEvent)(stPbSv *, int, int, int, char *, int);
typedef char *(*tdPbProcessPbEvents)(stPbSv *, int);
typedef char *(*tdPbSendToAddrPort)(char *, unsigned short, int, char *);
typedef char *(*tdPbPassConnectString)(stPbSv *, char *, char *);
typedef char *(*tdPbAuthClient)(stPbSv *, char *, int, char *);
typedef void (*tdPbTrapConsole)(stPbSv *, char *, int);

struct stPbSv
{
	unsigned long m_svId;
	void *m_Md5;
	HMODULE m_SvInstance;
	HMODULE m_ClInstance;
	HMODULE m_AgInstance;
	char m_msgPrefix[32];
	char m_cwd[257];
	int m_ReloadServer;
	tdPbGameCommand m_GameCommand;
	tdPbGameQuery m_GameQuery;
	tdPbGameMsg m_GameMsg;
	tdPbSendToClient m_SendToClient;
	tdPbAddSvEvent m_AddPbEvent;
	tdPbProcessPbEvents m_ProcessPbEvents;
	tdPbSendToAddrPort m_SendToAddrPort;
	tdPbPassConnectString m_PassConnectString;
	tdPbAuthClient m_AuthClient;
	tdPbTrapConsole m_TrapConsole;
	void *m_Agent;

	void getBasePath(char *path);
	void copyIfNotExists(char *fn, char *basepath);
	void getHomePath();
	char *makefn(char *buf, char *fn);
	void UnloadClientDll();
	void UnloadAgentDll();
	void uninitialize();
	void initialize();
	void UnloadServerDll();
	char *LoadServerDll();
	char *AddPbEvent(int type, int clientIndex, int datalen, char *data, int retry);
	char *ProcessPbEvents(int n);
	stPbSv();
	~stPbSv();
};

extern stPbSv pbsv;
#endif
