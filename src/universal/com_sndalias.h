#pragma once

enum snd_alias_system_t
{
	SASYS_UI = 0,
	SASYS_CGAME = 1,
	SASYS_GAME = 2,
	SASYS_COUNT = 3
};

enum snd_alias_type_t
{
	SAT_UNKNOWN = 0,
	SAT_LOADED = 1,
	SAT_STREAMED = 2,
	SAT_PRIMED = 3,
	SAT_COUNT = 4
};

enum snd_alias_members_t
{
	SA_INVALID = 0,
	SA_NAME = 1,
	SA_SEQUENCE = 2,
	SA_FILE = 3,
	SA_SUBTITLE = 4,
	SA_VOL_MIN = 5,
	SA_VOL_MAX = 6,
	SA_VOL_MOD = 7,
	SA_PITCH_MIN = 8,
	SA_PITCH_MAX = 9,
	SA_DIST_MIN = 10,
	SA_DIST_MAX = 11,
	SA_CHANNEL = 12,
	SA_TYPE = 13,
	SA_LOOP = 14,
	SA_PROBABILITY = 15,
	SA_LOADSPEC = 16,
	SA_MASTERSLAVE = 17,
	SA_SECONDARYALIASNAME = 18,
	SA_VOLUMEFALLOFFCURVE = 19,
	SA_STARTDELAY = 20,
	SA_SPEAKERMAP = 21,
	SA_REVERB = 22,
	SA_LFEPERCENTAGE = 23,
	SA_NUMFIELDS = 24
};

#define SND_CHANNEL_COUNT 11
#define MAX_VOLUMEFALLOFFCURVES 16
#define MAX_SNDCURVE_KNOTS 8
#define MAX_VOLUMEMODGROUPS 32

struct SndCurve
{
	const char *filename;
	int knotCount;
	float knots[MAX_SNDCURVE_KNOTS][2];
};

struct SoundFile
{
	const char *soundName;
	void *fileMem;
	byte isStreamFound;
	int type;
};

struct SoundFileInfo
{
	int count;
	SoundFile *files;
};

struct snd_alias_t
{
	const char *pszAliasName;
	const char *pszSubtitle;
	const char *pszSecondaryAliasName;
	SoundFile *soundFile;
	int iSequence;
	float fVolMin;
	float fVolMax;
	float fPitchMin;
	float fPitchMax;
	float fDistMin;
	float fDistMax;
	int flags;
	float fSlavePercentage;
	float fProbability;
	float fLfePercentage;
	int startDelay;
	SndCurve *volumeFalloffCurve;
};

struct snd_alias_build_t
{
	char szSourceFile[64];
	char szAliasName[64];
	char szSecondaryAliasName[64];
	char *subtitleText;
	int iSequence;
	char szSoundFile[64];
	SoundFile *permSoundFile;
	float fVolMin;
	float fVolMax;
	float fVolMod;
	float fPitchMin;
	float fPitchMax;
	float fDistMin;
	float fDistMax;
	int iChannel;
	int eType;
	SndCurve *volumeFalloffCurve;
	float fSlavePercentage;
	float fProbability;
	float fLfePercentage;
	int startDelay;
	bool bLooping;
	bool bMaster;
	bool bSlave;
	bool bFullDryLevel;
	bool bNoWetLevel;
	bool error;
	byte keep;
	snd_alias_build_t *pSameSoundFile;
	snd_alias_build_t *pNext;
};

struct g_sa_type
{
	byte initialized[SASYS_COUNT];
	int randSeed;
	snd_alias_list_t *pHash[1024];
	snd_alias_list_t aliasInfo[SASYS_COUNT];
	SoundFileInfo soundFileInfo[SASYS_COUNT];
	char szLoadSpec[64];
	bool curvesInitialized;
	SndCurve volumeFalloffCurves[MAX_VOLUMEFALLOFFCURVES];
	char volumeFalloffCurveNames[MAX_VOLUMEFALLOFFCURVES][64];
};

extern g_sa_type g_sa;

snd_alias_list_t *Com_FindSoundAlias( const char *name );
bool Com_AddAliasList( const char *name, snd_alias_list_t *aliasList );
void Com_LoadSoundAliases( const char *loadspec, const char *loadspecCurGame, snd_alias_system_t system );
void Com_UnloadSoundAliases( snd_alias_system_t system );
snd_alias_t *Com_PickSoundAliasFromList( snd_alias_list_t *aliasList );
snd_alias_t *Com_PickSoundAlias( const char *aliasname );
SndCurve *Com_RegisterSoundAliasVolumeFalloffCurve( const char *filename, const char *sourceFile );
SndCurve *Com_GetDefaultSoundAliasVolumeFalloffCurve();
void *Com_AllocateTempSoundMemory( int size, const char *name );
void *Com_AllocSoundMemory( int size, const char *name, int type );

void Com_InitSoundAlias();
void Com_LoadSoundAliasFile( const char *loadspec, const char *loadspecCurGame, const char *sourceFile );
void Com_MakeSoundAliasesPermanent( snd_alias_list_t *aliasInfo, SoundFileInfo *soundFileInfo );
bool Com_LoadVolumeFalloffCurve( const char *name, SndCurve *curve );
void Com_InitDefaultSoundAliasVolumeFalloffCurve( SndCurve *sndCurve );
int Com_LoadSoundAliasSounds( SoundFileInfo *soundFileInfo );
