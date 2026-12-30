#include "stdafx.h"
#include "../src/universal/assertive.h"

#include "generic_stuff.h"

static CWinApp *sg_pApp;

void Registry_SetApp(CWinApp *pApp) // original name unknown
{
	sg_pApp = pApp;
}

void Registry_GetBool(const char *name, char *value) // original name unknown
{
#line 31
	assert(sg_pApp);

	*value = sg_pApp->GetProfileInt("Settings", name, *value != 0) != 0;
}


void Registry_GetInt(const char *name, int *value) // original name unknown
{
	assert(sg_pApp);

	*value = sg_pApp->GetProfileInt("Settings", name, *value);
}


void Registry_GetUInt(const char *name, unsigned int *value) // original name unknown
{
	assert(sg_pApp);

	*value = sg_pApp->GetProfileInt("Settings", name, *value);
}


void Registry_GetLong(const char *name, long *value) // original name unknown
{
	assert(sg_pApp);

	*value = sg_pApp->GetProfileInt("Settings", name, *value);
}


void Registry_GetFloat(const char *name, float *value) // original name unknown
{
	assert(sg_pApp);

	CString str = sg_pApp->GetProfileString("Settings", name, va("%.10g", *value));
	*value = (float)atof(str);
}



void Registry_GetString(const char *name, CString *value) // original name unknown
{
	assert(sg_pApp);

	*value = sg_pApp->GetProfileString("Settings", name, *value);
}


void Registry_SetBool(const char *name, char value) // original name unknown
{
	assert(sg_pApp);

	sg_pApp->WriteProfileInt("Settings", name, value != 0);
}


void Registry_SetInt(const char *name, int value) // original name unknown
{
	assert(sg_pApp);

	sg_pApp->WriteProfileInt("Settings", name, value);
}


void Registry_SetFloat(const char *name, float value) // original name unknown
{
	assert(sg_pApp);

	sg_pApp->WriteProfileString("Settings", name, va("%.10g", value));
}


void Registry_SetString(const char *name, const char *value) // original name unknown
{
	assert(sg_pApp);

	sg_pApp->WriteProfileString("Settings", name, value);
}

extern const char *const g_regSettings = "Settings";
extern const char *const g_regDrawAxes = "PseudoEngine DrawAxes";
extern const char *const g_regDrawWindVector = "PseudoEngine DrawWindVector";
extern const char *const g_regDrawRoom = "PseudoEngine DrawRoom";
extern const char *const g_regDrawWireframe = "PseudoEngine DrawWireframe";
extern const char *const g_regEffectTextured = "PseudoEngine EffectTextured";
extern const char *const g_regEffectWireframe = "PseudoEngine EffectWireframe";
extern const char *const g_regEffectOverdraw = "PseudoEngine EffectOverdraw";
extern const char *const g_regPlaySounds = "PseudoEngine PlaySounds";
extern const char *const g_regBgColorR = "BgColorR";
extern const char *const g_regBgColorG = "BgColorG";
extern const char *const g_regBgColorB = "BgColorB";
