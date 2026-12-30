#pragma once

enum msgLocErrType_t
{
	LOCMSG_SAFE,
	LOCMSG_NOERR,
};

enum language_t
{
	LANGUAGE_ENGLISH,
	LANGUAGE_FRENCH,
	LANGUAGE_GERMAN,
	LANGUAGE_ITALIAN,
	LANGUAGE_SPANISH,
	LANGUAGE_BRITISH,
	LANGUAGE_RUSSIAN,
	LANGUAGE_POLISH,
	LANGUAGE_KOREAN,
	LANGUAGE_TAIWANESE,
	LANGUAGE_JAPANESE,
	LANGUAGE_CHINESE,
	LANGUAGE_THAI,
	LANGUAGE_LEET,
	LANGUAGE_CZECH,
	MAX_LANGUAGES,
};

struct languageInfo_t
{
	const char *pszName;
	int bPresent;
};

extern dvar_t* loc_language;
extern dvar_t* loc_forceEnglish;
extern dvar_t* loc_translate;
extern dvar_t* loc_warnings;
extern dvar_t* loc_warningsAsErrors;

qboolean SEH_GetLanguageIndexForName(const char* pszLanguageName, int *piLanguageIndex);
const char *SEH_GetLanguageName(const int iLanguage);
int SEH_GetCurrentLanguage();
#ifdef COD2SP
void SEH_UpdateCurrentLanguage();
#else
void SEH_UpdateCurrentLanguage(int langindex);
#endif
void SEH_InitLanguage();
