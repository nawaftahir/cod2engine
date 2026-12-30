#include "cg_local.h"
#include <stdlib.h>

extern dvar_t *cg_viewsize;
extern const dvar_t *cl_freemove;
extern const dvar_t *cg_paused;

extern void Cmd_ArgvBuffer(int arg, char *buf, int bufSize);
extern void Dvar_SetInt(dvar_t *dvar, int value);
extern void Com_Printf(const char *fmt, ...);
extern int Cmd_Argc(void);
extern void CG_SetShellShockParmsFromDvars(shellshock_parms_t *parms);
extern int CG_LoadShellShockDvars(const char *name);
extern qboolean CG_SaveShellShockDvars(const char *name);
extern float floorf(float x);
extern const char *CG_Argv(int arg);
extern "C" int I_stricmp(const char *s1, const char *s2);
extern void CL_AddCgameCommand(const char *cmdName);
extern void CG_Fade(int r, int g, int b, int a, int time, int duration);
extern const char *SEH_LocalizeTextMessage(const char *pszInputBuffer, const char *pszMessageType, msgLocErrType_t errType);

static void CG_SizeUp_f(void);
static void CG_SizeDown_f(void);
static void CG_Viewpos_f(void);
void CG_ScoresUp_f(void);
void CG_ScoresDown_f(void);
void CG_TestGun_f(void);
void CG_TestModel_f(void);
static void CG_Fade_f(void);
void CG_PrevWeapon_f(void);
void CG_NextWeapon_f(void);
void CG_WeaponSlot_f(void);
void CG_FxSetTestPosition(void);
void CG_FxTest(void);
void CG_FxRestart(void);
static void CG_ShellShock_f(void);
static void CG_ShellShock_Load_f(void);
static void CG_ShellShock_Save_f(void);
static void CG_Noclip_f(void);
static void CG_UFO_f(void);
qboolean CG_ConsoleCommand(void);
void CG_InitConsoleCommands(void);

static void CG_SizeUp_f(void)
{
    dvar_t *dvar = cg_viewsize;
    int val = dvar->current.integer;

    Dvar_SetInt(dvar, val + 10);
}

static void CG_SizeDown_f(void)
{
    dvar_t *dvar = cg_viewsize;
    int val = dvar->current.integer;

    Dvar_SetInt(dvar, val - 10);
}

static void CG_Viewpos_f(void)
{

    Com_Printf("(%i %i %i) : %i\n",
               (int)cg->refdef.vieworg[0],
               (int)cg->refdef.vieworg[1],
               (int)cg->refdef.vieworg[2],
               (int)cg->refdefViewAngles[1]);
}

void CG_ScoresUp_f(void)
{
    if (!cg->showScores)
        return;

    cg->showScores = 0;
    cg->scoreFadeTime = cg->time;
}

void CG_ScoresDown_f(void)
{
    if (cg->showScores)
        return;

    cg->showScores = 1;
    cg->scoreFadeTime = cg->time;
}

static void CG_Fade_f(void)
{
    int r;
    int g;
    int b;
    int a;

    if (Cmd_Argc() < 6)
        return;

    r = atoi(CG_Argv(1));
    g = atoi(CG_Argv(2));
    b = atoi(CG_Argv(3));
    a = atoi(CG_Argv(4));

    CG_Fade(r, g, b, a, cg->time, atoi(CG_Argv(5)) * 1000);
}

static void CG_ShellShock_f(void)
{
    char arg[256];
    int argc;
    int msec;

    argc = Cmd_Argc();

    switch (argc) {
    case 2:
        break;
    case 3:
        Cmd_ArgvBuffer(2, arg, 256);
        if (!CG_LoadShellShockDvars(arg))
            return;
        break;
    default:
        Com_Printf("USAGE: cg_shellshock <duration> <filename?>\n");
        return;
    }

    Cmd_ArgvBuffer(1, arg, 256);
    msec = I_fround((float)atof(arg) * 1000.0f);

    CG_SetShellShockParmsFromDvars(cgs->shellshockParms);

    cg->testShock.time = cg->time;
    cg->testShock.duration = msec;
}

static void CG_ShellShock_Load_f(void)
{
    char name[64];

    if (Cmd_Argc() != 2) {
        Com_Printf("USAGE: cg_shellshock_load <name>\n");
        return;
    }

    Cmd_ArgvBuffer(1, name, 64);
    CG_LoadShellShockDvars(name);
}

static void CG_ShellShock_Save_f(void)
{
    char name[64];

    if (Cmd_Argc() != 2) {
        Com_Printf("USAGE: cg_shellshock_save <name>\n");
        return;
    }

    Cmd_ArgvBuffer(1, name, 64);
    CG_SaveShellShockDvars(name);
}

static void CG_Noclip_f(void)
{
    int value;
    const char *msg;

    if (cl_freemove->current.integer == 1) {
        value = 0;
        msg = "GAME_NOCLIPOFF";
        if (cg_paused->current.integer == 2)
            Dvar_SetInt((dvar_t *)cg_paused, 1);
    } else {
        value = 1;
        msg = "GAME_NOCLIPON";
    }

    Dvar_SetInt((dvar_t *)cl_freemove, value);
    Com_Printf("%s\n", SEH_LocalizeTextMessage(msg, "noclip print", LOCMSG_SAFE));
}

static void CG_UFO_f(void)
{
    int value;
    const char *msg;

    if (cl_freemove->current.integer == 2) {
        value = 0;
        msg = "GAME_UFOOFF";
        if (cg_paused->current.integer == 2)
            Dvar_SetInt((dvar_t *)cg_paused, 1);
    } else {
        value = 2;
        msg = "GAME_UFOON";
    }

    Dvar_SetInt((dvar_t *)cl_freemove, value);
    Com_Printf("%s\n", SEH_LocalizeTextMessage(msg, "ufo print", LOCMSG_SAFE));
}

static const consoleCommand_t commandsList[] = {
    { "testgun", CG_TestGun_f },
    { "testmodel", CG_TestModel_f },
    { "viewpos", CG_Viewpos_f },
    { "+scores", CG_ScoresDown_f },
    { "-scores", CG_ScoresUp_f },
    { "sizeup", CG_SizeUp_f },
    { "sizedown", CG_SizeDown_f },
    { "weapnext", CG_NextWeapon_f },
    { "weapprev", CG_PrevWeapon_f },
    { "weaponslot", CG_WeaponSlot_f },
    { "fade", CG_Fade_f },
    { "fxSetTestPosition", CG_FxSetTestPosition },
    { "fxTest", CG_FxTest },
    { "fxRestart", CG_FxRestart },
    { "cg_shellshock", CG_ShellShock_f },
    { "cg_shellshock_load", CG_ShellShock_Load_f },
    { "cg_shellshock_save", CG_ShellShock_Save_f },
    { "cg_noclip", CG_Noclip_f },
    { "cg_ufo", CG_UFO_f },
    { NULL, NULL }
};

qboolean CG_ConsoleCommand(void)
{
    const char *cmd;
    int i;

    cmd = CG_Argv(0);
    for (i = 0; commandsList[i].cmd; i++) {
        if (!I_stricmp(cmd, commandsList[i].cmd)) {
            commandsList[i].function();
            return 1;
        }
    }

    return 0;
}

void CG_InitConsoleCommands(void)
{
    int i;

    for (i = 0; commandsList[i].cmd; i++)
        CL_AddCgameCommand(commandsList[i].cmd);

    CL_AddCgameCommand("kill");
    CL_AddCgameCommand("give");
    CL_AddCgameCommand("take");
    CL_AddCgameCommand("god");
    CL_AddCgameCommand("demigod");
    CL_AddCgameCommand("notarget");
    CL_AddCgameCommand("noclip");
    CL_AddCgameCommand("ufo");
    CL_AddCgameCommand("levelshot");
    CL_AddCgameCommand("setviewpos");
    CL_AddCgameCommand("jumptonode");
    CL_AddCgameCommand("stats");
    CL_AddCgameCommand("echo");
    CL_AddCgameCommand("printentities");
}
