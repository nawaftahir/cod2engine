#ifdef COD2SP
#include "../client/client.h"
#elif !defined( DEDICATED )
#include "../client_mp/client_mp.h"
#else
struct Material;

struct statmonitor_s
{
	int endtime;
	Material *material;
};
typedef statmonitor_s statmonitor_t;
#endif
#include <string.h>

#define MAX_STATMON_ENTRIES 7

#ifndef DEDICATED
extern const dvar_t *com_statmon;
extern clientStatic_t cls;
extern refexport_t re;
extern int Sys_Milliseconds(void);
extern void Sys_EnterCriticalSection(int section);
extern void Sys_LeaveCriticalSection(int section);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
#endif

static statmonitor_t stats[MAX_STATMON_ENTRIES];
#ifdef COD2SP
// original name unknown
int smUnref1, marker_statmonitor;
#endif
static int statCount;

void StatMon_Warning(int type, int duration, const char *materialName)
{
#ifndef DEDICATED
	if (!com_statmon->current.enabled)
		return;

	if (type < 0 || type >= sizeof(stats) / sizeof(stats[0]))
		Com_Error(ERR_DROP, "\x15StatMon_UpdateEntry: invalid entry '%i'\n", type);

	Sys_EnterCriticalSection(3);
	stats[type].endtime = Sys_Milliseconds() + duration;

	if (!stats[type].material && cls.rendererStarted)
		stats[type].material = re.RegisterMaterial(materialName, 0x30, 1);

	if (type >= statCount)
		statCount = type + 1;

	Sys_LeaveCriticalSection(3);
#endif
}

void StatMon_Reset(void);

void StatMon_GetStatsArray(const statmonitor_t **array, int *count)
{
	*array = stats;
	*count = statCount;
}
void StatMon_Reset(void)
{
	memset(stats, 0, sizeof(stats));
	statCount = 0;
}
