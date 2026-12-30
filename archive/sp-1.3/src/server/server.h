#pragma once

#include "../qcommon/cmd.h"
#include "../qcommon/netchan.h"
#include "../qcommon/qcommon.h"
#include "../game/g_shared.h"
#include "../game/g_save.h"

struct SaveGame;

#define FRAME_MSEC 50
#define MAX_RELIABLE_BUFFER 8192
#define MAX_TOTAL_ENT_LEAFS 128
#define MAX_SNAPSHOT_ENTITIES 2048

enum
{
	CS_FREE,
	CS_CONNECTED
};

typedef struct
{
	int rover;
	int sequence;
	int sent;
} serverCommandsHeader_t;

typedef struct serverCommands_s
{
	serverCommandsHeader_t header;
	char buf[MAX_RELIABLE_BUFFER];
	int commands[MAX_RELIABLE_COMMANDS];
} serverCommands_t;

typedef struct client_s
{
	int state;
	serverCommands_t reliableCommands;
	usercmd_t lastUsercmd;
	gentity_t *gentity;
	playerState_t frames[1];
	netchan_t netchan;
} client_t;

typedef struct
{
	qboolean initialized;
	int snapFlagServerBit;
	client_t *clients;
	int numSnapshotEntities;
	int nextSnapshotEntities;
	netadr_t authorizeAddress;
	int playerDeaths;
	int playerScore;
} serverStatic_t;

extern ALIGNED(128) serverStatic_t svs;

typedef enum
{
	SS_DEAD,
	SS_LOADING,
	SS_GAME
} serverState_t;

typedef struct svEntity_s
{
	unsigned short worldSector;
	unsigned short nextEntityInWorldSector;
	int linkcontents;
	float linkmin[2];
	float linkmax[2];
} svEntity_t;

struct snapshotEntityNumbers_t
{
	int numSnapshotEntities;
	int snapshotEntities[MAX_SNAPSHOT_ENTITIES];
};

typedef struct
{
	serverState_t state;
	int timeResidual;
	bool clearTimeResidual;
	qboolean pendingSnapshot;
	qboolean inFrame;
	qboolean clientMessageTimeout;
	int partialFrametime;
	int nextFrameTime;
	struct cmodel_s *models[MAX_MODELS];
	unsigned short configstrings[MAX_CONFIGSTRINGS];
	svEntity_t svEntities[MAX_GENTITIES];
	const char *entityParsePoint;
	gentity_t *gentities;
	int gentitySize;
	int num_entities;
	playerState_t *gameClients;
	int gameClientSize;
	int checksum;
	int levelTime;
	int skelTimeStamp;
	int skelMemPos;
	int previousTime;
	int previousTimeIndex;
	int previousTotalTimes[10];
	int previousErrorTimes[10];
	snapshotEntityNumbers_t entityNumbers;
	char cmd[MAX_STRING_CHARS];
	char cmd2[MAX_STRING_CHARS];
	char cmd3[MAX_STRING_CHARS];
	char cmd4[MAX_STRING_CHARS];
} server_t;

extern ALIGNED(128) server_t sv;

#define MAX_PENDING_SAVES 3

struct PendingSaveList
{
	PendingSave pendingSaves[MAX_PENDING_SAVES];
	volatile int count;
	bool isAutoSaving;
};

extern int com_time;
extern qboolean com_inServerFrame;
extern qboolean gameInitialized;
extern qboolean sv_map_restart;
extern qboolean sv_loadScripts;

extern dvar_t *sv_mapname;
extern dvar_t *sv_lastSaveGame;
extern dvar_t *sv_saveOnStartMap;
extern dvar_t *sv_cheats;
extern dvar_t *sv_gameskill;
extern dvar_t *sv_player_maxhealth;
extern dvar_t *player_healthEasy;
extern dvar_t *player_healthMedium;
extern dvar_t *player_healthHard;
extern dvar_t *player_healthFu;
extern dvar_t *sv_player_deathInvulnerableTime;
extern dvar_t *sv_framerate_smoothing;
extern dvar_t *runForTime;

#include "../qcommon/cm_public.h"

// sv_init.cpp
bool SV_Loaded();
void SV_GetConfigstring( int index, char *buffer, int bufferSize );
const char* SV_GetConfigstringConst(int index);
void SV_InitReliableCommandsForClient(client_t *cl);
void SV_FreeReliableCommandsForClient(client_t *cl);
void SV_AddReliableCommand(client_t *cl, int index, const char *cmd);
void SV_SetExpectedHunkUsage(char *mapname);
void SV_StartMap(int randomSeed);
void SV_Settle();
void SV_Init();
void SV_SetConfigstring(int index, const char *val);
void SV_SpawnServer(const char *server, qboolean savegame);

// sv_main.cpp
void SV_DumpServerCommands(client_t *client);
int SV_AddPendingSave(const char *filename, const char *description, const char *screenshot, SaveType saveType, unsigned int commitLevel);
qboolean SV_ProcessPendingSaves();
void SV_ClearPendingSaves();
void SV_SetLastSaveName(const char *filename);
void SV_SaveServerCommands(SaveGame *save);
void SV_LoadServerCommands(SaveGame *save);
void SV_Vid_Restart();
void SV_Snd_Restart();
void SV_PreFrame();
ServerFrameSmoothStatus SV_RunFrame(ServerFrameExtent extent, int timeCap);
void SV_InitSnapshot();
int SV_GetPartialFrametime();
void SV_SendServerCommand(client_t *cl, const char *fmt, ...);
void SV_Frame(int msec);
qboolean SV_WaitServerSnapshot();
void SV_WaitServer();
void SV_SmoothFrame();

// sv_game.cpp
gentity_t *SV_GentityNum( int num );
playerState_t *SV_GameClientNum( int num );
svEntity_t  *SV_SvEntityForGentity( gentity_t *gEnt );
void SV_GameSendServerCommand(int clientNum, const char *text);
void *SV_Hunk_AllocInternal(int size);
void SV_LocateGameData(gentity_s *gEnts, int numGEntities, int sizeofGEntity_t, playerState_s *clients, int sizeofGameClient);
void SV_GetUsercmd(int clientNum, usercmd_s *cmd);
void SV_SetUsercmdButtonsWeapons(int buttons, int weapon, int offhand);
void *SV_AllocXModelPrecache(int size);
void *SV_AllocXModelPrecacheColl(int size);
XModel* SV_XModelGet(const char *name);
void SV_DObjDumpInfo(gentity_s *ent);
void SV_ResetSkeletonCache();
int SV_DObjUpdateServerTime(gentity_s *ent, float dtime, int bNotify);
void SV_DObjInitServerTime(gentity_s *ent, float dtime);
void SV_DObjGetHierarchyBits(gentity_s *ent, int boneIndex, int *partBits);
void SV_DObjCalcAnim(gentity_s *ent, int *partBits);
void SV_DObjCalcSkel(gentity_s *ent, int *partBits);
int SV_DObjGetBoneIndex(const gentity_s *ent, unsigned int boneName);
DObjAnimMat* SV_DObjGetMatrixArray(gentity_s *ent);
void SV_DObjDisplayAnim(gentity_s *ent);
DObjAnimMat* SV_DObjGetRotTransArray(gentity_t *ent);
int SV_DObjSetRotTransIndex(const gentity_t *ent, int *partBits, int boneIndex);
void SV_DObjGetBounds(gentity_t *ent, float *mins, float *maxs);
XAnimTree_s* SV_DObjGetTree(gentity_s *ent);
void SV_ResetEntityParsePoint();
qboolean SV_DObjExists(gentity_s *ent);
void SV_SetWeaponInfoMemory();
void SV_FreeWeaponInfoMemory();
qboolean SV_GetEntityToken( char *buffer, int bufferSize );
void SV_SavePaths(byte *buf, int size);
int SV_CompressZLIB(void *dest, int *destLen, const void *src, int sourceLen);
void SV_CheckLoadLevel(SaveGame *save);
void SV_SetCheckSum(int checksum);
int SV_GetCheckSum();
const char *SV_Archived_Dvar_GetVariantString(const char *dvarName);
void SV_SetBrushModel(gentity_s *ent);
qboolean SV_EntityContact( const vec3_t mins, const vec3_t maxs, const gentity_t *gEnt );
void SV_XModelDebugBoxes(gentity_s *ent);
gentity_t *SV_GEntityForSvEntity( svEntity_t *svEnt );
void SV_InitGameProgs(int randomSeed, qboolean savegame, SaveGame **save);
void SV_RestartGameProgs(int randomSeed, qboolean savegame, SaveGame **save, qboolean loadScripts);
void SV_ShutdownGameProgs();
int SV_DObjCreateSkelForBone(gentity_s *ent, int boneIndex);
int SV_DObjCreateSkelForBones(gentity_s *ent, int *partBits);

// sv_world.cpp
clipHandle_t SV_ClipHandleForEntity( const gentity_t *ent );
void SV_UnlinkEntity( gentity_t *gEnt );
void SV_SightTrace(int *hitNum,const float *start, const float *mins, const float *maxs, const float *end, int passEntityNum0, int passEntityNum1, int contentmask);
void SV_Trace(trace_t *results, const float *start, const float *mins, const float *maxs, const float *end, int passEntityNum, int contentmask, int locational, unsigned char *priorityMap, int staticmodels);
int SV_TracePassed(const float *start, const float *mins, const float *maxs, const float *end, int passEntityNum0, int passEntityNum1, int contentmask, int locational, int staticmodels);
void SV_LinkEntity( gentity_t *gEnt );
void SV_ClipMoveToEntity(moveclip_t *clip, svEntity_t *check, trace_t *trace);
void SV_PointTraceToEntity(pointtrace_t *clip, svEntity_t *check, trace_t *trace);
int SV_ClipSightToEntity(sightclip_t *clip, svEntity_t *check);
int SV_PointSightTraceToEntity(sightpointtrace_t *clip, svEntity_t *check);
int SV_SightTraceToEntity( const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int entityNum, int contentmask );
int SV_PointContents(const vec3_t p, int passEntityNum, int contentmask);

// sv_client.cpp
void SV_DirectConnect();
void SV_SendClientGameState( client_t *client );
void SV_ClientEnterWorld(client_t *client);
float SV_FX_GetVisibility(const vec3_t start, const vec3_t end);
void SV_ExecuteClientCommand(const char *s);
void SV_ClientThink(usercmd_t *cmd);
entityState_t *SV_GetEntityState(int entnum);
void SV_TrackPlayerDied();
void SV_AddToPlayerScore(int amount);
void SV_SendGameState();

// sv_ccmds.cpp
void SV_SetValuesFromSkill();
bool ReadSaveHeader(const char *filename, SaveHeader *header);
void SV_ClearLoadGame();
void SV_NextLevel_f();
void SV_SaveGameLastCommit_f();
void SV_AddOperatorCommands(void);
void SV_RemoveOperatorCommands();
qboolean SV_CheckLoadGame();
void SV_LoadGame_f();
void SV_LoadGameContinue_f();
void SV_FastRestart_f();
void SV_MapRestart_f();

// sv_snapshot.cpp
void SV_SendClientMessages( void );
