#pragma once

void Registry_SetApp(CWinApp *pApp);
void Registry_GetFloat(const char *name, float *value);
extern const char *const g_regBgColorR;
extern const char *const g_regBgColorG;
extern const char *const g_regBgColorB;
void Registry_GetString(const char *name, CString *value);
void Registry_SetString(const char *name, const char *value);
void Registry_GetBool(const char *name, char *value);
extern const char *const g_regDrawAxes;
extern const char *const g_regDrawWindVector;
extern const char *const g_regDrawRoom;
extern const char *const g_regDrawWireframe;
void Registry_GetInt(const char *name, int *value);
void Registry_GetUInt(const char *name, unsigned int *value);
void Registry_GetLong(const char *name, long *value);
void Registry_SetBool(const char *name, char value);
void Registry_SetInt(const char *name, int value);
void Registry_SetFloat(const char *name, float value);
extern const char *const g_regEffectTextured;
extern const char *const g_regEffectWireframe;
