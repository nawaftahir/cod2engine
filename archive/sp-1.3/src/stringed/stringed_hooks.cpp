#include "../qcommon/qcommon.h"
#include "../stringed/stringed_public.h"

int FS_LanguageHasAssets( int iLanguage );
const char *SE_GetString( const char *psPackageAndStringReference );
const char *SE_LoadLanguage( bool forceEnglish );
void SE_Init();
void SE_ShutDown();


static languageInfo_t g_languages[MAX_LANGUAGES] =
{
	{ "english", 0 },
	{ "french", 0 },
	{ "german", 0 },
	{ "italian", 0 },
	{ "spanish", 0 },
	{ "british", 0 },
	{ "russian", 0 },
	{ "polish", 0 },
	{ "korean", 0 },
	{ "taiwanese", 0 },
	{ "japanese", 0 },
	{ "chinese", 0 },
	{ "thai", 0 },
	{ "leet", 0 },
	{ "czech", 0 }
};

dvar_t *loc_language;
dvar_t *loc_forceEnglish;
dvar_t *loc_translate;
dvar_t *loc_warnings;
dvar_t *loc_warningsAsErrors;
static int g_currentAsian;

// Original name and purpose unknown; unreferenced.
const int stringedHooksUnused = 2;

int SEH_StringEd_SetLanguageStrings( int iLanguage );
int Language_IsAsian();

void SEH_UpdateCurrentLanguage()
{
	switch ( loc_language->current.integer )
	{
	case LANGUAGE_KOREAN:
	case LANGUAGE_TAIWANESE:
	case LANGUAGE_JAPANESE:
	case LANGUAGE_CHINESE:
	case LANGUAGE_THAI:
		g_currentAsian = 1;
		break;
	default:
		g_currentAsian = 0;
		break;
	}
}

int SEH_GetCurrentLanguage()
{
	return loc_language->current.integer;
}

void SEH_InitLanguage()
{
	loc_language = Dvar_RegisterInt("loc_language", 0, 0, MAX_LANGUAGES - 1, DVAR_ARCHIVE | DVAR_LATCH | DVAR_CHANGEABLE_RESET);
	loc_forceEnglish = Dvar_RegisterBool("loc_forceEnglish", false, DVAR_ARCHIVE | DVAR_LATCH | DVAR_CHANGEABLE_RESET);
	loc_translate = Dvar_RegisterBool("loc_translate", true, DVAR_LATCH | DVAR_CHANGEABLE_RESET);
	loc_warnings = Dvar_RegisterBool("loc_warnings", false, DVAR_CHANGEABLE_RESET);
	loc_warningsAsErrors = Dvar_RegisterBool("loc_warningsAsErrors", false, DVAR_CHANGEABLE_RESET);
	SEH_UpdateCurrentLanguage();
}

void SEH_UpdateLanguageInfo()
{
	int i;
	int iNumLanguages;

	Dvar_RegisterInt(loc_language->name, 0, 0, MAX_LANGUAGES - 1, DVAR_ARCHIVE | DVAR_LATCH | DVAR_CHANGEABLE_RESET);
	Dvar_RegisterBool(loc_forceEnglish->name, false, DVAR_ARCHIVE | DVAR_LATCH | DVAR_CHANGEABLE_RESET);
	SEH_UpdateCurrentLanguage();
	iNumLanguages = 0;
	for ( i = 0; i < MAX_LANGUAGES; i++ )
	{
		if ( FS_LanguageHasAssets(i) )
		{
			g_languages[i].bPresent = 1;
			iNumLanguages++;
		}
		else
		{
			g_languages[i].bPresent = 0;
		}
	}
	if ( iNumLanguages < 1 )
		Com_Printf("^1ERROR: No languages available because no localized assets were found\n");
	if ( SEH_StringEd_SetLanguageStrings(loc_language->current.integer) )
		return;
	for ( i = 0; i < MAX_LANGUAGES; i++ )
	{
		Dvar_SetInt(loc_language, i);
		SEH_UpdateCurrentLanguage();
		if ( SEH_StringEd_SetLanguageStrings(i) )
			return;
	}
	Dvar_SetInt(loc_language, 0);
	SEH_UpdateCurrentLanguage();
}

int SEH_VerifyLanguageSelection( int iLanguageSelection )
{
	int i;

	if ( g_languages[iLanguageSelection].bPresent )
		return iLanguageSelection;
	for ( i = 0; i < MAX_LANGUAGES; i++ )
	{
		if ( g_languages[(iLanguageSelection + i) % MAX_LANGUAGES].bPresent )
			return (iLanguageSelection + i) % MAX_LANGUAGES;
	}
	return 0;
}
void SEH_Init_StringEd()
{
	SE_Init();
}
void SEH_Shutdown_StringEd()
{
	SE_ShutDown();
}

int SEH_StringEd_SetLanguageStrings( int iLanguage )
{
	const char *pszError;

	if ( !g_languages[iLanguage].bPresent )
		return 0;
	pszError = SE_LoadLanguage(loc_forceEnglish->current.boolean);
	if ( !pszError )
		return 1;
	if ( !fs_ignoreLocalized->current.boolean && loc_warnings->current.boolean )
	{
		if ( loc_warningsAsErrors->current.boolean )
			Com_Error(ERR_LOCALIZATION, "Could not load localization strings for %s: %s", SEH_GetLanguageName(iLanguage), pszError);
		else
			Com_Printf("^3WARNING: Could not load localization strings for %s: %s\n", SEH_GetLanguageName(iLanguage), pszError);
	}
	return 0;
}

const char *SEH_StringEd_GetString( const char *pszReference )
{
	if ( !loc_translate || !loc_translate->current.boolean )
		return pszReference;
	if ( !pszReference[0] || ( pszReference[0] && !pszReference[1] ) )
		return pszReference;
	return SE_GetString(pszReference);
}

const char *SEH_SafeTranslateString( const char *pszReference )
{
	static char szErrorString[1024];
	const char *pszTranslated;

	pszTranslated = SEH_StringEd_GetString(pszReference);
	if ( !pszTranslated )
	{
		if ( loc_warnings->current.boolean )
		{
			if ( loc_warningsAsErrors->current.boolean )
				Com_Error(ERR_LOCALIZATION, "Could not translate exe string \"%s\"", pszReference);
			else
				Com_Printf("^3WARNING: Could not translate exe string \"%s\"\n", pszReference);
			strcpy(szErrorString, "^1UNLOCALIZED(^7");
			I_strncat(szErrorString, sizeof(szErrorString), pszReference);
			I_strncat(szErrorString, sizeof(szErrorString), "^1)^7");
		}
		else
		{
			I_strncpyz(szErrorString, pszReference, sizeof(szErrorString));
		}
		pszTranslated = szErrorString;
	}
	return pszTranslated;
}

int SEH_GetLocalizedTokenReference( char *token, const char *reference, const char *messageType, msgLocErrType_t errType )
{
	const char *translation;

	translation = SEH_StringEd_GetString(reference);
	if ( !translation )
	{
		if ( loc_warnings && loc_warnings->current.boolean )
		{
			if ( loc_warningsAsErrors && loc_warningsAsErrors->current.boolean && errType != LOCMSG_NOERR )
				Com_Error(ERR_LOCALIZATION, "Could not translate part of %s: \"%s\"", messageType, reference);
			else
				Com_Printf("^3WARNING: Could not translate part of %s: \"%s\"\n", messageType, reference);
			translation = va("^1UNLOCALIZED(^7%s^1)^7", reference);
		}
		else
		{
			translation = va("%s", reference);
		}
		if ( errType == LOCMSG_NOERR )
			return 0;
	}
	strcpy(token, translation);
	return 1;
}

const char *SEH_LocalizeTextMessage( const char *pszInputBuffer, const char *pszMessageType, msgLocErrType_t errType )
{
	static int iCurrString = 0;
	static char szStrings[2][1024];
	int i;
	int outputLen;
	size_t iTokenLen;
	char *pszString;
	char szTokenBuf[1024];
	char szInsertBuf[1024];
	const char *pszScanStart;
	const char *pszIn;
	int bLocOn;
	int bInsertEnabled;
	int iInsertLevel;
	int bLocSkipped;
	int insertIndex;
	int digit;

	iCurrString = ( iCurrString + 1 ) % 2;
	memset(szStrings[iCurrString], 0, sizeof(szStrings[0]));
	pszString = szStrings[iCurrString];
	outputLen = 0;
	bLocOn = 1;
	bInsertEnabled = 1;
	iInsertLevel = 0;
	insertIndex = 1;
	bLocSkipped = 0;
	pszScanStart = pszInputBuffer;
	pszIn = pszInputBuffer;
	while ( *pszScanStart )
	{
		if ( !*pszIn || *pszIn == 0x14 || *pszIn == 0x15 || *pszIn == 0x16 )
		{
			if ( pszIn > pszScanStart )
			{
				iTokenLen = pszIn - pszScanStart;
				I_strncpyz(szTokenBuf, pszScanStart, iTokenLen + 1);
				if ( bLocOn )
				{
					if ( !SEH_GetLocalizedTokenReference(szTokenBuf, szTokenBuf, pszMessageType, errType) )
						return NULL;
					iTokenLen = strlen(szTokenBuf);
				}
				if ( outputLen + iTokenLen >= sizeof(szStrings[0]) )
				{
					if ( loc_warnings && loc_warnings->current.boolean && loc_warningsAsErrors && loc_warningsAsErrors->current.boolean && errType != LOCMSG_NOERR )
						Com_Error(ERR_DROP, "%s too long when translated: \"%s\"", pszMessageType, pszInputBuffer);
					Com_Printf("%s too long when translated: \"%s\"\n", pszMessageType, pszInputBuffer);
				}
				for ( i = 0; i < (int)( iTokenLen - 2 ); i++ )
				{
					if ( !strncmp(&szTokenBuf[i], "&&", 2) && isdigit(szTokenBuf[i + 2]) )
					{
						if ( !bInsertEnabled )
						{
							szTokenBuf[i] = 0x16;
							bLocSkipped = 1;
						}
						else
						{
							iInsertLevel++;
						}
					}
				}
				if ( iInsertLevel > 0 && outputLen > 0 )
				{
					for ( i = 0; i < outputLen - 2; i++ )
					{
						if ( !strncmp(&pszString[i], "&&", 2) && isdigit(pszString[i + 2]) )
						{
							digit = pszString[i + 2] - '0';
							if ( !digit )
								Com_Printf("%s cannot have &&0 as conversion format: \"%s\"\n", pszMessageType, pszInputBuffer);
							if ( digit == insertIndex )
							{
								strcpy(szInsertBuf, &pszString[i + 3]);
								pszString[i] = 0;
								insertIndex++;
								break;
							}
						}
					}
					strcpy(&pszString[i], szTokenBuf);
					strcpy(&pszString[i + iTokenLen], szInsertBuf);
					outputLen -= 3;
					iInsertLevel--;
				}
				else
				{
					strcpy(&pszString[outputLen], szTokenBuf);
				}
				outputLen += iTokenLen;
			}
			bInsertEnabled = 1;
			if ( *pszIn == 0x14 )
			{
				bLocOn = 1;
				pszIn++;
			}
			else if ( *pszIn == 0x15 )
			{
				bLocOn = 0;
				pszIn++;
			}
			if ( *pszIn == 0x16 )
			{
				bInsertEnabled = 0;
				pszIn++;
			}
			pszScanStart = pszIn;
		}
		else
		{
			pszIn++;
		}
	}
	if ( bLocSkipped )
	{
		for ( i = 0; i < outputLen; i++ )
		{
			if ( pszString[i] == 0x16 )
				pszString[i] = '%';
		}
	}
	return pszString;
}

#define KSC5601_HANGUL_HIBYTE_START		0xB0	// range is...
#define KSC5601_HANGUL_HIBYTE_STOP		0xC8	// ... inclusive
#define KSC5601_HANGUL_LOBYTE_LOBOUND	0xA0	// range is...
#define KSC5601_HANGUL_LOBYTE_HIBOUND	0xFF	// ...bounding
#define KSC5601_HANGUL_CODES_PER_ROW	96		// 2 more than the number of glyphs

static inline bool Korean_ValidKSC5601Hangul( byte _iHi, byte _iLo )
{
	return ( _iHi >= KSC5601_HANGUL_HIBYTE_START &&
			_iHi <= KSC5601_HANGUL_HIBYTE_STOP &&
			_iLo > KSC5601_HANGUL_LOBYTE_LOBOUND &&
			_iLo < KSC5601_HANGUL_LOBYTE_HIBOUND );
}

static inline bool Korean_ValidKSC5601Hangul( unsigned int uiCode )
{
	return Korean_ValidKSC5601Hangul(uiCode >> 8, uiCode & 0xFF);
}

int Korean_CollapseKSC5601HangulCode( unsigned int uiCode )
{
	if ( Korean_ValidKSC5601Hangul(uiCode) )
	{
		uiCode -= ( KSC5601_HANGUL_HIBYTE_START * 256 ) + KSC5601_HANGUL_LOBYTE_LOBOUND;
		uiCode = ( ( uiCode >> 8 ) * KSC5601_HANGUL_CODES_PER_ROW ) + ( uiCode & 0xFF );
		return uiCode;
	}
	return 0;
}

#define BIG5_HIBYTE_START0		0xA1	// (misc chars + level 1 hanzi)
#define BIG5_HIBYTE_STOP0		0xC6
#define BIG5_HIBYTE_START1		0xC9	// (level 2 hanzi)
#define BIG5_HIBYTE_STOP1		0xF9
#define BIG5_LOBYTE_LOBOUND0	0x40
#define BIG5_LOBYTE_HIBOUND0	0x7E
#define BIG5_LOBYTE_LOBOUND1	0xA1
#define BIG5_LOBYTE_HIBOUND1	0xFE
#define BIG5_CODES_PER_ROW		160		// 3 more than the number of glyphs

bool Taiwanese_ValidBig5Code( unsigned int uiCode )
{
	const byte _iHi = ( uiCode >> 8 ) & 0xFF;
	if ( ( _iHi >= BIG5_HIBYTE_START0 && _iHi <= BIG5_HIBYTE_STOP0 )
		|| ( _iHi >= BIG5_HIBYTE_START1 && _iHi <= BIG5_HIBYTE_STOP1 ) )
	{
		const byte _iLo = uiCode & 0xFF;

		if ( ( _iLo >= BIG5_LOBYTE_LOBOUND0 && _iLo <= BIG5_LOBYTE_HIBOUND0 )
			|| ( _iLo >= BIG5_LOBYTE_LOBOUND1 && _iLo <= BIG5_LOBYTE_HIBOUND1 ) )
			return true;
	}
	return false;
}

// only call this when Taiwanese_ValidBig5Code() has already returned true
bool Taiwanese_IsTrailingPunctuation( unsigned int uiCode )
{
	// the first characters are all the basic punctuation
	if ( uiCode >= ( ( BIG5_HIBYTE_START0 << 8 ) | BIG5_LOBYTE_LOBOUND0 ) &&
		uiCode < ( ( BIG5_HIBYTE_START0 << 8 ) | BIG5_LOBYTE_LOBOUND0 ) + 20 )
		return true;
	return false;
}

int Taiwanese_CollapseBig5Code( unsigned int uiCode )
{
	if ( Taiwanese_ValidBig5Code(uiCode) )
	{
		uiCode -= ( BIG5_HIBYTE_START0 * 256 ) + BIG5_LOBYTE_LOBOUND0;
		if ( ( uiCode & 0xFF ) >= ( BIG5_LOBYTE_LOBOUND1 - 1 ) - BIG5_LOBYTE_LOBOUND0 )
			uiCode -= ( BIG5_LOBYTE_LOBOUND1 - 1 ) - 0x80;
		uiCode = ( ( uiCode >> 8 ) * BIG5_CODES_PER_ROW ) + ( uiCode & 0xFF );
		return uiCode;
	}
	return 0;
}

#define SHIFTJIS_HIBYTE_START0	0x81
#define SHIFTJIS_HIBYTE_STOP0	0x9F
#define SHIFTJIS_HIBYTE_START1	0xE0
#define SHIFTJIS_HIBYTE_STOP1	0xEF
#define SHIFTJIS_LOBYTE_START0	0x40
#define SHIFTJIS_LOBYTE_STOP0	0x7E
#define SHIFTJIS_LOBYTE_START1	0x80
#define SHIFTJIS_LOBYTE_STOP1	0xFC
#define SHIFTJIS_CODES_PER_ROW	( ( ( SHIFTJIS_LOBYTE_STOP0 - SHIFTJIS_LOBYTE_START0 ) + 1 ) + ( ( SHIFTJIS_LOBYTE_STOP1 - SHIFTJIS_LOBYTE_START1 ) + 1 ) )

bool Japanese_ValidShiftJISCode( byte _iHi, byte _iLo )
{
	if ( ( _iHi >= SHIFTJIS_HIBYTE_START0 && _iHi <= SHIFTJIS_HIBYTE_STOP0 )
		|| ( _iHi >= SHIFTJIS_HIBYTE_START1 && _iHi <= SHIFTJIS_HIBYTE_STOP1 ) )
	{
		if ( ( _iLo >= SHIFTJIS_LOBYTE_START0 && _iLo <= SHIFTJIS_LOBYTE_STOP0 )
			|| ( _iLo >= SHIFTJIS_LOBYTE_START1 && _iLo <= SHIFTJIS_LOBYTE_STOP1 ) )
			return true;
	}
	return false;
}

static inline bool Japanese_ValidShiftJISCode( unsigned int uiCode )
{
	return Japanese_ValidShiftJISCode(uiCode >> 8, uiCode & 0xFF);
}

// only call this when Japanese_ValidShiftJISCode() has already returned true
bool Japanese_IsTrailingPunctuation( unsigned int uiCode )
{
	if ( uiCode >= ( ( SHIFTJIS_HIBYTE_START0 << 8 ) | SHIFTJIS_LOBYTE_START0 ) &&
		uiCode < ( ( SHIFTJIS_HIBYTE_START0 << 8 ) | SHIFTJIS_LOBYTE_START0 ) + 18 )
		return true;
	return false;
}

int Japanese_CollapseShiftJISCode( unsigned int uiCode )
{
	if ( Japanese_ValidShiftJISCode(uiCode) )
	{
		uiCode -= ( SHIFTJIS_HIBYTE_START0 * 256 ) + SHIFTJIS_LOBYTE_START0;
		if ( ( uiCode & 0xFF ) >= SHIFTJIS_LOBYTE_START1 - SHIFTJIS_LOBYTE_START0 )
			uiCode -= ( SHIFTJIS_LOBYTE_START1 - SHIFTJIS_LOBYTE_STOP0 ) - 1;
		if ( ( ( uiCode >> 8 ) & 0xFF ) >= SHIFTJIS_HIBYTE_START1 - SHIFTJIS_HIBYTE_START0 )
			uiCode -= ( ( SHIFTJIS_HIBYTE_START1 - SHIFTJIS_HIBYTE_STOP0 ) - 1 ) << 8;
		uiCode = ( ( uiCode >> 8 ) * SHIFTJIS_CODES_PER_ROW ) + ( uiCode & 0xFF );
		return uiCode;
	}
	return 0;
}

#define GB_HIBYTE_START			0x81	// range is...
#define GB_HIBYTE_STOP			0xFE	// ... inclusive
#define GB_LOBYTE_LOBOUND		0x40	// range is...
#define GB_LOBYTE_HIBOUND		0xFF	// ...bounding
#define GB_CODES_PER_ROW		95		// 1 more than the number of glyphs

bool Chinese_ValidGBCode( byte _iHi, byte _iLo )
{
	return ( _iHi >= GB_HIBYTE_START &&
			_iHi <= GB_HIBYTE_STOP &&
			_iLo > GB_LOBYTE_LOBOUND &&
			_iLo < GB_LOBYTE_HIBOUND );
}

static inline bool Chinese_ValidGBCode( unsigned int uiCode )
{
	return Chinese_ValidGBCode(uiCode >> 8, uiCode & 0xFF);
}

// only call this when Chinese_ValidGBCode() has already returned true
bool Chinese_IsTrailingPunctuation( unsigned int uiCode )
{
	if ( uiCode > ( ( GB_HIBYTE_START << 8 ) | GB_LOBYTE_LOBOUND ) &&
		uiCode < ( ( GB_HIBYTE_START << 8 ) | GB_LOBYTE_LOBOUND ) + 14 )
		return true;
	return false;
}

int Chinese_CollapseGBCode( unsigned int uiCode )
{
	if ( Chinese_ValidGBCode(uiCode) )
	{
		uiCode -= ( GB_HIBYTE_START * 256 ) + GB_LOBYTE_LOBOUND;
		uiCode = ( ( uiCode >> 8 ) * GB_CODES_PER_ROW ) + ( uiCode & 0xFF );
		return uiCode;
	}
	return 0;
}

unsigned int SEH_ReadCharFromString( const char **ppsText, int *pbIsTrailingPunctuation )
{
	const unsigned char *str;
	unsigned int letter;

	str = (const unsigned char *)*ppsText;
	if ( Language_IsAsian() )
	{
		switch ( SEH_GetCurrentLanguage() )
		{
		case LANGUAGE_KOREAN:
			if ( Korean_ValidKSC5601Hangul(str[0], str[1]) )
			{
				letter = ( str[0] << 8 ) + str[1];
				*ppsText += 2;
				if ( pbIsTrailingPunctuation )
					*pbIsTrailingPunctuation = 0;
				return letter;
			}
			break;
		case LANGUAGE_TAIWANESE:
			if ( Taiwanese_ValidBig5Code(( str[0] << 8 ) + str[1]) )
			{
				letter = ( str[0] << 8 ) + str[1];
				*ppsText += 2;
				if ( pbIsTrailingPunctuation )
					*pbIsTrailingPunctuation = Taiwanese_IsTrailingPunctuation(letter);
				return letter;
			}
			break;
		case LANGUAGE_JAPANESE:
			if ( Japanese_ValidShiftJISCode(str[0], str[1]) )
			{
				letter = ( str[0] << 8 ) + str[1];
				*ppsText += 2;
				if ( pbIsTrailingPunctuation )
					*pbIsTrailingPunctuation = Japanese_IsTrailingPunctuation(letter);
				return letter;
			}
			break;
		case LANGUAGE_CHINESE:
			if ( Chinese_ValidGBCode(( str[0] << 8 ) + str[1]) )
			{
				letter = ( str[0] << 8 ) + str[1];
				*ppsText += 2;
				if ( pbIsTrailingPunctuation )
					*pbIsTrailingPunctuation = Chinese_IsTrailingPunctuation(letter) ? qtrue : qfalse;
				return letter;
			}
			break;
		}
	}
	letter = str[0];
	*ppsText += 1;
	if ( pbIsTrailingPunctuation )
		*pbIsTrailingPunctuation = letter == '!' || letter == '?' || letter == ',' || letter == '.' || letter == ';' || letter == ':';
	return letter;
}

int Language_IsAsian()
{
	return g_currentAsian;
}

// Original name unknown. False for the languages written without word spaces.
int SEH_LanguageUsesSpaces()
{
	switch ( SEH_GetCurrentLanguage() )
	{
	case LANGUAGE_TAIWANESE:
	case LANGUAGE_JAPANESE:
	case LANGUAGE_CHINESE:
		return 0;
	default:
		return 1;
	}
}

// Printable length, skipping color codes and line breaks.
int SEH_PrintStrlen( const char *string )
{
	int len;
	int letter;
	const char *str;

	if ( !string )
		return 0;
	len = 0;
	str = string;
	while ( *str )
	{
		letter = SEH_ReadCharFromString(&str, NULL);
		if ( letter == '^' && str && *str != '^' && *str >= '0' && *str <= '9' )
			str++;
		else if ( letter != '\n' && letter != '\r' )
			len++;
	}
	return len;
}

const char *SEH_GetLanguageName( const int iLanguage )
{
	if ( iLanguage < 0 || iLanguage >= MAX_LANGUAGES )
		return g_languages[0].pszName;
	return g_languages[iLanguage].pszName;
}

qboolean SEH_GetLanguageIndexForName( const char *pszLanguageName, int *piLanguageIndex )
{
	int i;

	for ( i = 0; i < MAX_LANGUAGES; i++ )
	{
		if ( !I_stricmp(pszLanguageName, g_languages[i].pszName) )
		{
			*piLanguageIndex = i;
			return qtrue;
		}
	}
	*piLanguageIndex = 0;
	return qfalse;
}
