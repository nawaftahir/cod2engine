#include "../qcommon/qcommon.h"
#include "com_sndalias.h"
#ifdef DEDICATED
#include "../unix/linux_local.h"

g_sa_type g_sa;

static inline int Com_SoundAliasRandom()
{
	g_sa.randSeed = g_sa.randSeed * 214013 + 2531011;
	return (g_sa.randSeed >> 16) & 0x7fff;
}
#else

static g_sa_type g_sa;

snd_alias_list_t *Com_FindSoundAlias( const char *name );
snd_alias_t *Com_PickSoundAliasFromList( snd_alias_list_t *aliasList );
void *Com_AllocSoundMemory( int size, const char *name, int type );

#ifndef COD2SP
enum snd_stopsounds_arg_t
{
	SND_STOP_ALL = 0
};
void SND_StopSounds( snd_stopsounds_arg_t which );
#endif
int SND_GetSoundFileSize( const void *pSoundFile );
extern const dvar_t *snd_errorOnMissing;

float GraphGetValueFromFraction( int knotCount, const float (*knots)[2], float fraction );

snd_alias_t *Com_PickSoundAlias( const char *aliasname )
{
	snd_alias_list_t *aliasList;

	aliasList = Com_FindSoundAlias(aliasname);
	return Com_PickSoundAliasFromList(aliasList);
}

float Com_GetVolumeFalloffCurveValue( SndCurve *volumeFalloffCurve, float fraction )
{
	return GraphGetValueFromFraction(volumeFalloffCurve->knotCount, volumeFalloffCurve->knots, fraction);
}

// original name unknown
int Com_GetVolumeFalloffCurveKnots( SndCurve *volumeFalloffCurve, vec2_t **knots )
{
	*knots = volumeFalloffCurve->knots;
	return volumeFalloffCurve->knotCount;
}

static void Com_LoadedSoundList( snd_alias_system_t system )
{
	int totalSize;
	snd_alias_t *head;
	int i;
	int j;
	int size;

	if ( !g_sa.initialized[system] )
	{
		return;
	}
	totalSize = 0;
	head = g_sa.aliasInfo[system].head;
	for ( i = 0; i < g_sa.aliasInfo[system].count; i++ )
	{
		if ( ((head[i].flags & 0x60) >> 5) != SAT_LOADED )
		{
			continue;
		}
		for ( j = 0; j < i; j++ )
		{
			if ( ((head[j].flags & 0x60) >> 5) == SAT_LOADED && head[j].soundFile->soundName == head[i].soundFile->soundName )
			{
				goto next;
			}
		}
		if ( head[i].soundFile->fileMem )
		{
			size = SND_GetSoundFileSize(head[i].soundFile->fileMem);
			totalSize += size;
			Com_Printf("%-64s %7.1f KB\n", head[i].soundFile->soundName, (float)size * 0.0009765625f);
		}
		else
		{
			Com_Printf("%-64s FAILED TO LOAD\n", head[i].soundFile->soundName);
		}
next:
		;
	}
	Com_Printf("\ntotal usage %7.3f MB\n", (float)totalSize * 0.00000095367431640625f);
}

static void Com_StreamedSoundList( snd_alias_system_t system )
{
	snd_alias_t *aliases;
	int i;
	int j;

	if ( !g_sa.initialized[system] )
	{
		return;
	}
	aliases = g_sa.aliasInfo[system].head;
	for ( i = 0; i < g_sa.aliasInfo[system].count; i++ )
	{
		if ( ((aliases[i].flags & 0x60) >> 5) != SAT_STREAMED )
		{
			continue;
		}
		for ( j = 0; j < i; j++ )
		{
			if ( ((aliases[j].flags & 0x60) >> 5) == SAT_STREAMED && aliases[j].soundFile->soundName == aliases[i].soundFile->soundName )
			{
				goto next;
			}
		}
		if ( aliases[i].soundFile->isStreamFound )
		{
			Com_Printf("%-64s\n", aliases[i].soundFile->soundName);
		}
		else
		{
			Com_Printf("%-64s FILE NOT FOUND\n", aliases[i].soundFile->soundName);
		}
next:
		;
	}
}

static void Com_SoundList_f()
{
	Com_Printf("\n________________________________________\ncurrently streamed menu sounds:\n");
	Com_StreamedSoundList(SASYS_UI);
	Com_Printf("\n________________________________________\ncurrently streamed in-game sounds:\n");
	Com_StreamedSoundList(SASYS_CGAME);
	Com_Printf("________________________________________\ncurrently loaded menu sounds:\n");
	Com_LoadedSoundList(SASYS_UI);
	Com_Printf("\n________________________________________\ncurrently loaded in-game sounds:\n");
	Com_LoadedSoundList(SASYS_CGAME);
	Com_Printf("\n");
}
#endif

int Com_HashAliasName( const char *name )
{
	int hash;

	hash = 0;
	while ( *name )
	{
		hash = hash * 31337 + tolower(*name);
		name++;
	}
	return hash & 0x3ff;
}

snd_alias_list_t *Com_FindSoundAlias( const char *name )
{
	int iHash;
	snd_alias_list_t *alias;

	if ( !name )
	{
		return NULL;
	}

	iHash = Com_HashAliasName(name);

	for ( alias = g_sa.pHash[iHash]; alias; alias = alias->pHashNext )
	{
		if ( !I_stricmp(name, alias->aliasName) )
		{
			return alias;
		}
	}

	return NULL;
}

int SND_GetAliasOffset( const snd_alias_t *alias )
{
	snd_alias_list_t *aliasList;
	snd_alias_t *aliasOffset;
	int i;

	aliasList = Com_FindSoundAlias(alias->pszAliasName);
	aliasOffset = aliasList->head;
	for ( i = 0; i < aliasList->count; i++ )
	{
		if ( aliasOffset == alias )
		{
			return i;
		}
		aliasOffset++;
	}
	return 0;
}

snd_alias_t *SND_GetAliasWithOffset( const char *name, int offset )
{
	snd_alias_list_t *aliasList;
	snd_alias_t *alias;
	int i;

	aliasList = Com_FindSoundAlias(name);
	alias = aliasList->head;
	for ( i = 0; i < aliasList->count; i++ )
	{
		if ( i == offset )
		{
			return alias;
		}
		alias++;
	}
	if ( aliasList->count )
	{
		return aliasList->head;
	}
	Com_Error(ERR_DROP, "SND_GetAliasWithOffset: could not find sound alias '%s' with offset %d", name, offset);
	return NULL;
}

bool Com_AddAliasList( const char *name, snd_alias_list_t *aliasList )
{
	int iHash;
	snd_alias_list_t *alias;

	iHash = Com_HashAliasName(name);
	for ( alias = g_sa.pHash[iHash]; alias; alias = alias->pHashNext )
	{
		if ( !I_stricmp(name, alias->aliasName) )
		{
			return false;
		}
	}
	aliasList->pHashNext = g_sa.pHash[iHash];
	g_sa.pHash[iHash] = aliasList;
	return true;
}

void Com_DuplicateSoundAlias( const snd_alias_list_t *aliasCopy, const char *name )
{
	int iHash;
	snd_alias_list_t *aliasList;
	const char *aliasName;
	char *nameCopy;

	iHash = Com_HashAliasName(name);
	for ( aliasList = g_sa.pHash[iHash]; aliasList; aliasList = aliasList->pHashNext )
	{
		if ( I_stricmp(name, aliasList->aliasName) )
		{
			continue;
		}
		aliasName = aliasList->aliasName;
		*aliasList = *aliasCopy;
		aliasList->aliasName = aliasName;
		return;
	}
	aliasList = (snd_alias_list_t *)Com_AllocSoundMemory(sizeof(snd_alias_list_t), "Com_DuplicateSoundAlias", 13);
	*aliasList = *aliasCopy;
	nameCopy = (char *)Com_AllocSoundMemory(strlen(name) + 1, "Com_DuplicateSoundAlias", 13);
	strcpy(nameCopy, name);
	aliasList->aliasName = nameCopy;
	aliasList->pHashNext = g_sa.pHash[iHash];
	g_sa.pHash[iHash] = aliasList;
}

const char *Com_GetSoundFileName( const snd_alias_t *pAlias )
{
	return pAlias->soundFile->soundName;
}

void *Com_GetSoundFileMem( const snd_alias_t *pAlias )
{
	return pAlias->soundFile->fileMem;
}

#ifndef DEDICATED
void Com_UnloadSoundAliasSounds( snd_alias_system_t system )
{
	snd_alias_t *aliases;
	int i;
	int j;

	SND_StopSounds(SND_STOP_ALL);
	aliases = g_sa.aliasInfo[system].head;
	for ( i = 0; i < g_sa.aliasInfo[system].count; i++ )
	{
		if ( ((aliases[i].flags >> 5) & 3) != SAT_LOADED && ((aliases[i].flags >> 5) & 3) != SAT_PRIMED )
		{
			continue;
		}
		for ( j = 0; j < i; j++ )
		{
			if ( aliases[j].soundFile->soundName == aliases[i].soundFile->soundName && ((aliases[j].flags >> 5) & 3) == ((aliases[i].flags >> 5) & 3) )
			{
				break;
			}
		}
		aliases[i].soundFile->fileMem = NULL;
	}
}

#endif
void Com_InitCurves()
{
	char **fileList;
	int fileCount;
	int i;
	char *name;

	memset(g_sa.volumeFalloffCurves, 0, sizeof(g_sa.volumeFalloffCurves));
	Com_InitDefaultSoundAliasVolumeFalloffCurve(&g_sa.volumeFalloffCurves[0]);
	fileList = FS_ListFiles("soundaliases", "vfcurve", FS_LIST_PURE_ONLY, &fileCount, 10);
	if ( fileCount > MAX_VOLUMEFALLOFFCURVES - 1 )
	{
		Com_Error(ERR_DROP, "\x15Snd_Alias Curve initialization: '.vfcurve' file count (%d) exceeds maximum (%d)", fileCount, MAX_VOLUMEFALLOFFCURVES - 1);
	}
	for ( i = 0; i < fileCount; i++ )
	{
		name = g_sa.volumeFalloffCurveNames[i + 1];
		I_strncpyz(name, fileList[i], strlen(fileList[i]) - 7);
		if ( !Com_LoadVolumeFalloffCurve(name, &g_sa.volumeFalloffCurves[i + 1]) )
		{
			Com_Error(ERR_FATAL, "\x15" "Failed to load sndcurve file '%s'", fileList[i]);
		}
	}
	FS_FreeFileList(fileList, 10);
	g_sa.curvesInitialized = 1;
}

void Com_LoadSoundAliases( const char *loadspec, const char *loadspecCurGame, snd_alias_system_t system )
{
	char **fileList;
	int fileCount;
	int i;
	char mapName[64];
	int tempMemory;
	int missing;

#ifndef DEDICATED
	if ( !g_sa.curvesInitialized )
	{
		Com_InitCurves();
	}
#endif
#ifdef COD2SP
	if ( !strnicmp(loadspec, "maps/", 5) )
#else
	if ( !strnicmp(loadspec, "maps/mp/", 8) )
	{
		Com_StripExtension(loadspec + 8, mapName);
	}
	else if ( !strnicmp(loadspec, "maps/", 5) )
#endif
	{
		Com_StripExtension(loadspec + 5, mapName);
	}
	else
	{
		strcpy(mapName, loadspec);
	}
	strlwr(mapName);
	if ( system != SASYS_CGAME || !com_sv_running->current.enabled )
	{
		fileList = FS_ListFiles("soundaliases", "csv", FS_LIST_PURE_ONLY, &fileCount, 10);
		if ( !fileCount )
		{
			Com_Printf("WARNING: can't find any sound alias files (soundaliases/*.csv)\n");
			return;
		}
		tempMemory = Hunk_HideTempMemory();
		Com_InitSoundAlias();
		for ( i = 0; i < fileCount; i++ )
		{
			Com_LoadSoundAliasFile(mapName, loadspecCurGame, fileList[i]);
		}
		Com_MakeSoundAliasesPermanent(&g_sa.aliasInfo[system], &g_sa.soundFileInfo[system]);
		Hunk_ClearTempMemory();
		Hunk_ShowTempMemory(tempMemory);
		FS_FreeFileList(fileList, 10);
	}
	else
	{
		g_sa.aliasInfo[SASYS_CGAME] = g_sa.aliasInfo[SASYS_GAME];
		g_sa.soundFileInfo[SASYS_CGAME] = g_sa.soundFileInfo[SASYS_GAME];
	}
#ifdef DEDICATED
	g_sa.initialized[system] = 1;
#else
	if ( (system == SASYS_CGAME || system == SASYS_UI) && !g_sa.initialized[SASYS_CGAME] && !g_sa.initialized[SASYS_UI] )
	{
		Cmd_AddCommand("snd_list", Com_SoundList_f);
	}
	g_sa.initialized[system] = 1;
	if ( system == SASYS_UI || system == SASYS_CGAME )
	{
		missing = Com_LoadSoundAliasSounds(&g_sa.soundFileInfo[system]);
		if ( missing && snd_errorOnMissing->current.enabled )
		{
			Com_Error((errorParm_t)(system != SASYS_UI), va("\x15%i sound file(s) are missing or in a bad format\n", missing));
		}
	}
#endif
}

void Com_UnloadSoundAliases( snd_alias_system_t system )
{
	if ( !g_sa.initialized[system] )
	{
		return;
	}
#ifndef DEDICATED
	if ( system != SASYS_GAME )
	{
		Com_UnloadSoundAliasSounds(system);
	}
#endif
	if ( g_sa.aliasInfo[system].head )
	{
		g_sa.aliasInfo[system].head = NULL;
		g_sa.aliasInfo[system].count = 0;
		memset(g_sa.pHash, 0, sizeof(g_sa.pHash));
	}
	g_sa.initialized[system] = 0;
#ifndef DEDICATED
	if ( (system == SASYS_CGAME || system == SASYS_UI) && !g_sa.initialized[SASYS_CGAME] && !g_sa.initialized[SASYS_UI] )
	{
		Cmd_RemoveCommand("snd_list");
	}
#endif
}

const char *Com_GetSoundAliasName( const char *name )
{
	snd_alias_list_t *aliasList;

	aliasList = Com_FindSoundAlias(name);
	if ( !aliasList )
	{
		return NULL;
	}
	return aliasList->aliasName;
}

int Com_GetSoundAliasSeed()
{
	return g_sa.randSeed;
}

void Com_SetSoundAliasSeed(int seed)
{
	g_sa.randSeed = seed;
}

#ifndef DEDICATED
static inline int Com_SoundAliasRandom()
{
	g_sa.randSeed = g_sa.randSeed * 214013 + 2531011;
	return (g_sa.randSeed >> 16) & 0x7fff;
}

#endif
snd_alias_t *Com_PickSoundAliasFromList( snd_alias_list_t *aliasList )
{
	snd_alias_t *head;
	snd_alias_t *alias;
	snd_alias_t *select;
	float totalProb;
	int iMaxSequence;
	int i;

	if ( !aliasList )
	{
		return NULL;
	}
	head = aliasList->head;
	select = head;
	totalProb = head->fProbability;
	iMaxSequence = head->iSequence;
	alias = head;
	i = 0;
	while ( ++i != aliasList->count )
	{
		alias++;
		totalProb += alias->fProbability;
#ifdef DEDICATED
		if ( Com_SoundAliasRandom() * totalProb < alias->fProbability * -2147483648.0f )
#else
		if ( Com_SoundAliasRandom() * totalProb < alias->fProbability * 32768.0f )
#endif
		{
			select = alias;
		}
		if ( iMaxSequence < alias->iSequence )
		{
			iMaxSequence = alias->iSequence;
		}
	}
	if ( aliasList->count > 2 && iMaxSequence == select->iSequence )
	{
		totalProb = 0;
		alias = head;
		for ( i = 0; i < aliasList->count; alias++, i++ )
		{
			if ( iMaxSequence == alias->iSequence )
			{
				continue;
			}
			totalProb += alias->fProbability;
#ifdef DEDICATED
			if ( Com_SoundAliasRandom() * totalProb < alias->fProbability * -2147483648.0f )
#else
			if ( Com_SoundAliasRandom() * totalProb < alias->fProbability * 32768.0f )
#endif
			{
				select = alias;
			}
		}
	}
	select->iSequence = iMaxSequence + 1;
	return select;
}

// original name unknown
snd_alias_t *Com_PickSoundAlias2( const char *aliasName )
{
	snd_alias_list_t *aliasList;

	aliasList = Com_FindSoundAlias(aliasName);
	return Com_PickSoundAliasFromList(aliasList);
}

SndCurve *Com_RegisterSoundAliasVolumeFalloffCurve( const char *filename, const char *sourceFile )
{
	int curveIndex;

#ifndef DEDICATED
	for ( curveIndex = 0; curveIndex < MAX_VOLUMEFALLOFFCURVES; curveIndex++ )
	{
		if ( g_sa.volumeFalloffCurves[curveIndex].filename && !stricmp(filename, g_sa.volumeFalloffCurves[curveIndex].filename) )
		{
			return &g_sa.volumeFalloffCurves[curveIndex];
		}
	}
	Com_Error(ERR_DROP, "\x15" "Sound alias file %s: Volume Falloff Curve '%s' not found.", sourceFile, filename);
#endif
	return NULL;
}

SndCurve *Com_GetDefaultSoundAliasVolumeFalloffCurve()
{
	return g_sa.volumeFalloffCurves;
}

void *Com_AllocateTempSoundMemory( int size, const char *name )
{
	return Hunk_AllocateTempMemoryInternal(size);
}

void *Com_AllocSoundMemory( int size, const char *name, int type )
{
	return Hunk_AllocInternal(size);
}

