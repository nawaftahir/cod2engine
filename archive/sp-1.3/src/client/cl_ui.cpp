#include "client.h"

extern clientActive_t * const cl;
extern clientStatic_t cls;

extern int SND_PlayLocalSoundAlias(snd_alias_list_t *aliasList, snd_alias_system_t channel);
extern int SND_PlayLocalSoundAliasByName(const char *aliasname, snd_alias_system_t channel);
extern void Com_LoadSoundAliases(const char *zone, const char *spec, snd_alias_system_t flags);
extern void Com_UnloadSoundAliases(snd_alias_system_t system);
extern void UI_Init(void);
extern void UI_Shutdown(void);
extern void UI_Component_Init(void);
extern char *Key_KeynumToString(int keynum, int translate);
extern char *Key_GetBinding(int keynum);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);

void Key_KeynumToStringBuf(int keynum, char *buf, int buflen)
{
    I_strncpyz(buf, Key_KeynumToString(keynum, 1), buflen);
}

void Key_GetBindingBuf(int keynum, char *buf, int buflen)
{
    const char *value;

    value = Key_GetBinding(keynum);
    if (value)
        I_strncpyz(buf, value, buflen);
    else
        *buf = 0;
}

int Key_GetCatcher(void)
{
    return cl->keyCatchers;
}

void Key_SetCatcher(int catcher)
{
    cl->keyCatchers = catcher;
    if (!(cl->keyCatchers & 8))
        cl->displayHUDWithKeycatchUI = 0;
}

int UI_PlayLocalSoundAlias(snd_alias_list_t *aliasList)
{
    return SND_PlayLocalSoundAlias(aliasList, SASYS_UI);
}

int UI_PlayLocalSoundAliasByName(const char *aliasname)
{
    return SND_PlayLocalSoundAliasByName(aliasname, SASYS_UI);
}

qboolean CL_ShutdownUI(void)
{
    if (!cls.uiStarted)
        return 0;

    Com_UnloadSoundAliases(SASYS_UI);

    cl->keyCatchers &= ~8;
    cl->displayHUDWithKeycatchUI = 0;

    UI_Shutdown();
    cls.uiStarted = 0;
    return 1;
}

void CL_InitUI(void)
{
    cls.uiStarted = 1;
    UI_Init();
    if (cls.uiStarted)
        UI_Component_Init();
}

void UI_LoadSoundAliases(void)
{
    Com_LoadSoundAliases("menu", "all_sp", SASYS_UI);
}

// empty and unreferenced; name unknown
void UI_Stub1(void)
{
}
