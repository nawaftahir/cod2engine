#include "ui_local.h"

extern dvar_t *Dvar_RegisterInt(const char *dvarName, int value, int min, int max, unsigned short flags);
extern dvar_t *Dvar_RegisterString(const char *dvarName, const char *value, unsigned short flags);
extern void Dvar_SetIntByName(const char *name, int value);

static const dvar_t *mis_none;
static const dvar_t *mis_01;
static const dvar_t *mis_02;
static const dvar_t *mis_03;
static const dvar_t *mis_04;
static const dvar_t *mis_05;
static const dvar_t *mis_06;
static const dvar_t *mis_07;
static const dvar_t *mis_08;
static const dvar_t *mis_09;
static const dvar_t *mis_10;
static const dvar_t *mis_difficulty;

void Campaign_RegisterDvars(void)
{
    mis_none = Dvar_RegisterInt("mis_none", 0, 0, 0, 0x1001);
    mis_01 = Dvar_RegisterInt("mis_01", 0, 0, 20, 0x1001);
    mis_02 = Dvar_RegisterInt("mis_02", 0, 0, 20, 0x1001);
    mis_03 = Dvar_RegisterInt("mis_03", 0, 0, 20, 0x1001);
    mis_04 = Dvar_RegisterInt("mis_04", 0, 0, 20, 0x1001);
    mis_05 = Dvar_RegisterInt("mis_05", 0, 0, 20, 0x1001);
    mis_06 = Dvar_RegisterInt("mis_06", 0, 0, 20, 0x1001);
    mis_07 = Dvar_RegisterInt("mis_07", 0, 0, 20, 0x1001);
    mis_08 = Dvar_RegisterInt("mis_08", 0, 0, 20, 0x1001);
    mis_09 = Dvar_RegisterInt("mis_09", 0, 0, 20, 0x1001);
    mis_10 = Dvar_RegisterInt("mis_10", 0, 0, 20, 0x1001);
    mis_difficulty = Dvar_RegisterString("mis_difficulty", "00000000000000000000000000000000000000000000000000", 0x1001);
}

void Campaign_UnlockAll(void)
{
    if (mis_01->current.integer < 9)
        Dvar_SetIntByName("mis_01", 9);
    if (mis_02->current.integer < 9)
        Dvar_SetIntByName("mis_02", 9);
    if (mis_03->current.integer < 9)
        Dvar_SetIntByName("mis_03", 9);
    if (mis_04->current.integer < 9)
        Dvar_SetIntByName("mis_04", 9);
    if (mis_05->current.integer < 9)
        Dvar_SetIntByName("mis_05", 9);
    if (mis_06->current.integer < 9)
        Dvar_SetIntByName("mis_06", 9);
    if (mis_07->current.integer < 9)
        Dvar_SetIntByName("mis_07", 9);
    if (mis_08->current.integer < 9)
        Dvar_SetIntByName("mis_08", 9);
    if (mis_09->current.integer < 9)
        Dvar_SetIntByName("mis_09", 9);
    if (mis_10->current.integer < 9)
        Dvar_SetIntByName("mis_10", 9);
}
