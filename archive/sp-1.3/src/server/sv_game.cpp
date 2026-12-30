#include "../qcommon/qcommon.h"
#include "../universal/com_sndalias.h"
#include "server.h"
#include "../zlib/zlib.h"

qboolean gameInitialized;

// the cache sits on a 128-byte boundary
static ALIGNED(128) char g_sv_skel_memory[MAX_GENTITIES * 256];
static char *g_sv_skel_memory_start;
#ifdef COD2SP
// Unused; original name unknown.
int marker_sv_game;
#endif // COD2SP

#define SKEL_MEM_ALIGNMENT 16

static int boxVerts[24][3] =
{
	{ 0, 0, 0 }, { 1, 0, 0 },
	{ 0, 0, 0 }, { 0, 1, 0 },
	{ 1, 1, 0 }, { 1, 0, 0 },
	{ 1, 1, 0 }, { 0, 1, 0 },
	{ 0, 0, 1 }, { 1, 0, 1 },
	{ 0, 0, 1 }, { 0, 1, 1 },
	{ 1, 1, 1 }, { 1, 0, 1 },
	{ 1, 1, 1 }, { 0, 1, 1 },
	{ 0, 0, 0 }, { 0, 0, 1 },
	{ 1, 0, 0 }, { 1, 0, 1 },
	{ 0, 1, 0 }, { 0, 1, 1 },
	{ 1, 1, 0 }, { 1, 1, 1 },
};

// these functions must be used instead of pointer arithmetic, because
// the game allocates gentities with private information after the server shared part
/*
===============
SV_NumForGentity
===============
*/
int SV_NumForGentity( gentity_t *ent )
{
	int num;

	num = ( (byte *)ent - (byte *)sv.gentities ) / sv.gentitySize;

	return num;
}

/*
===============
SV_GentityNum
===============
*/
gentity_t *SV_GentityNum( int num )
{
	gentity_t *ent;

	ent = ( gentity_t * )( (byte *)sv.gentities + sv.gentitySize * ( num ) );

	return ent;
}

/*
===============
SV_GameClientNum
===============
*/
playerState_t *SV_GameClientNum( int num )
{
	playerState_t   *ps;

	ps = ( playerState_t * )( (byte *)sv.gameClients + sv.gameClientSize * ( num ) );

	return ps;
}

/*
===============
SV_SvEntityForGentity
===============
*/
svEntity_t *SV_SvEntityForGentity( gentity_t *gEnt )
{
	if ( !gEnt || gEnt->s.number >= MAX_GENTITIES )
	{
		Com_Error( ERR_DROP, "\x15" "SV_SvEntityForGentity: bad gEnt" );
	}

	return &sv.svEntities[ gEnt->s.number ];
}

/*
===============
SV_GEntityForSvEntity
===============
*/
gentity_t *SV_GEntityForSvEntity( svEntity_t *svEnt )
{
	int num;

	num = svEnt - sv.svEntities;
	return SV_GentityNum( num );
}

/*
===============
SV_GameSendServerCommand
===============
*/
void SV_GameSendServerCommand( int clientNum, const char *text )
{
	if ( clientNum == -1 )
	{
		SV_SendServerCommand( NULL, "%s", text );
	}
	else
	{
		if ( clientNum < 0 || clientNum >= 1 )
		{
			return;
		}
		SV_SendServerCommand( svs.clients + clientNum, "%s", text );
	}
}

/*
===============
SV_SetBrushModel
===============
*/
void SV_SetBrushModel( gentity_t *ent )
{
	vec3_t mins;
	vec3_t maxs;

	assert(ent->r.inuse);
	CM_ModelBounds(ent->s.index.brushmodel, mins, maxs);
	VectorCopy(mins, ent->r.mins);
	VectorCopy(maxs, ent->r.maxs);
	ent->r.bmodel = qtrue;

	ent->r.contents = -1;     // we don't know exactly what is in the brushes

	SV_LinkEntity(ent);       // FIXME: remove
}

/*
===============
SV_EntityContact
===============
*/
qboolean SV_EntityContact( const vec3_t mins, const vec3_t maxs, const gentity_t *gEnt )
{
	unsigned int model;
	vec2_t center;
	float dist;
	float distSq;
	trace_t trace;

	if ( gEnt->r.svFlags & ( SVF_CYLINDER | SVF_DISK ) )
	{
		if ( gEnt->r.svFlags & SVF_CYLINDER )
		{
			assert(gEnt->r.mins[2] == 0);

			if ( maxs[2] <= gEnt->r.currentOrigin[2] )
			{
				return qfalse;
			}

			if ( mins[2] >= gEnt->r.currentOrigin[2] + gEnt->r.maxs[2] )
			{
				return qfalse;
			}

			Vector2Add(mins, maxs, center);
			Vec2Scale(center, 0.5, center);

			dist = gEnt->r.maxs[0] + (maxs[0] - center[0]);
			distSq = Square(dist);

			return Vec2DistanceSq(gEnt->r.currentOrigin, center) < distSq;
		}
		else
		{
			assert(gEnt->r.svFlags & SVF_DISK);

			Vector2Add(mins, maxs, center);
			Vec2Scale(center, 0.5, center);

			dist = gEnt->r.maxs[0] + (maxs[0] - center[0]) - 64;
			distSq = Square(dist);

			return Vec2DistanceSq(gEnt->r.currentOrigin, center) >= distSq;
		}
	}

	model = SV_ClipHandleForEntity(gEnt);
	CM_TransformedBoxTraceExternal(&trace, vec3_origin, vec3_origin, mins, maxs, model, -1, gEnt->r.currentOrigin, gEnt->r.currentAngles);

	return trace.startsolid;
}

/*
===============
SV_GetServerinfo
===============
*/
void SV_GetServerinfo( char *buffer, int bufferSize )
{
	if ( bufferSize < 1 )
	{
		Com_Error(ERR_DROP, "\x15" "SV_GetServerinfo: bufferSize == %i", bufferSize);
	}

	I_strncpyz(buffer, Dvar_InfoString(DVAR_SERVERINFO), bufferSize);
}

/*
===============
SV_Hunk_AllocInternal
===============
*/
void* SV_Hunk_AllocInternal( int size )
{
	if ( sv.state != SS_LOADING )
		Com_Error( ERR_DROP, "\x15Hunk_Alloc can only be called in G_InitGame and the first few frames of G_RunFrame\n" );

	return Hunk_Alloc(size);
}

/*
===============
SV_Hunk_AllocAlignInternal
===============
*/
void* SV_Hunk_AllocAlignInternal( int size, int aligment )
{
	if ( sv.state != SS_LOADING )
		Com_Error( ERR_DROP, "\x15Hunk_AllocAlign can only be called in G_InitGame and the first few frames of G_RunFrame\n" );

	return Hunk_AllocAlignInternal(size, aligment);
}

/*
===============
SV_Hunk_AllocateTempMemoryInternal
===============
*/
void* SV_Hunk_AllocateTempMemoryInternal( int size )
{
	return Hunk_AllocateTempMemory(size);
}

/*
===============
SV_Hunk_FreeTempMemoryInternal
===============
*/
void SV_Hunk_FreeTempMemoryInternal( void *buf )
{
	Hunk_FreeTempMemory(buf);
}

/*
===============
SV_LocateGameData
===============
*/
void SV_LocateGameData( gentity_t *gEnts, int numGEntities, int sizeofGEntity_t, playerState_t *clients, int sizeofGameClient )
{
	sv.gentities = gEnts;
	sv.gentitySize = sizeofGEntity_t;
	sv.num_entities = numGEntities;

	sv.gameClients = clients;
	sv.gameClientSize = sizeofGameClient;
}

/*
===============
SV_GetUsercmd
===============
*/
void SV_GetUsercmd( int clientNum, usercmd_t *cmd )
{
	*cmd = svs.clients[clientNum].lastUsercmd;
}

/*
===============
SV_SetUsercmdButtonsWeapons
===============
*/
void SV_SetUsercmdButtonsWeapons( int buttons, int weapon, int offhand )
{
	CL_SetUsercmdButtonsWeapons( buttons, weapon, offhand );
}

/*
===============
SV_AllocXModelPrecache
===============
*/
void *SV_AllocXModelPrecache( int size )
{
	return Hunk_Alloc(size);
}

/*
===============
SV_AllocXModelPrecacheColl
===============
*/
void *SV_AllocXModelPrecacheColl( int size )
{
	return Hunk_Alloc(size);
}

/*
===============
SV_XModelGet
===============
*/
XModel* SV_XModelGet( const char *name )
{
	if ( !Com_ValidXModelName(name) )
		Com_Error(ERR_DROP, "\x15" "bad model name '%s'", name);

	return XModelPrecache(name + 7, SV_AllocXModelPrecache, SV_AllocXModelPrecacheColl);
}

/*
===============
SV_DObjDumpInfo
===============
*/
void SV_DObjDumpInfo( gentity_t *ent )
{
	DObj *obj;

	if ( !com_developer->current.integer )
	{
		return;
	}

	obj = Com_GetServerDObj(ent->s.number);

	if ( !obj )
		Com_Printf("no model.\n");
	else
		DObjDumpInfo(obj);
}

/*
===============
SV_ResetSkeletonCache
===============
*/
void SV_ResetSkeletonCache()
{
	if ( !++sv.skelTimeStamp )
		++sv.skelTimeStamp;

	g_sv_skel_memory_start = (char *)PADP(g_sv_skel_memory, SKEL_MEM_ALIGNMENT);
	sv.skelMemPos = 0;
}

/*
===============
SV_AllocSkelMemory
===============
*/
char* SV_AllocSkelMemory( unsigned int size )
{
	static int g_sv_skel_warn_count;
	char *pos;
	char *ret;

	size = PAD(size, SKEL_MEM_ALIGNMENT);

	while ( 1 )
	{
		pos = &g_sv_skel_memory_start[sv.skelMemPos];
		sv.skelMemPos += size;

		if ( sv.skelMemPos <= sizeof(g_sv_skel_memory) - SKEL_MEM_ALIGNMENT )
		{
			ret = pos;
			break;
		}

		if ( g_sv_skel_warn_count != sv.skelTimeStamp )
		{
			g_sv_skel_warn_count = sv.skelTimeStamp;
			Com_Printf("^3WARNING: SV_SKEL_MEMORY_SIZE exceeded\n");
		}

		SV_ResetSkeletonCache();
	}

	return ret;
}

/*
===============
SV_DObjCreateSkelForBone
===============
*/
int SV_DObjCreateSkelForBone( gentity_t *ent, int boneIndex )
{
	DObj *obj;
	int size;
	DSkel_t *buf;
	int result;

	obj = Com_GetServerDObj(ent->s.number);

	if ( DObjSkelExists(obj, sv.skelTimeStamp) )
	{
		result = DObjSkelIsBoneUpToDate(obj, boneIndex);
	}
	else
	{
		size = DObjGetAllocSkelSize(obj);
		buf = (DSkel_t *)SV_AllocSkelMemory(size);
		DObjCreateSkel(obj, buf, sv.skelTimeStamp);
		result = 0;
	}

	return result;
}

/*
===============
SV_DObjCreateSkelForBones
===============
*/
int SV_DObjCreateSkelForBones( gentity_t *ent, int *partBits )
{
	DObj *obj;
	int size;
	DSkel_t *buf;
	int result;

	obj = Com_GetServerDObj(ent->s.number);

	if ( DObjSkelExists(obj, sv.skelTimeStamp) )
	{
		result = DObjSkelAreBonesUpToDate(obj, partBits);
	}
	else
	{
		size = DObjGetAllocSkelSize(obj);
		buf = (DSkel_t *)SV_AllocSkelMemory(size);
		DObjCreateSkel(obj, buf, sv.skelTimeStamp);
		result = 0;
	}

	return result;
}

/*
===============
SV_DObjUpdateServerTime
===============
*/
int SV_DObjUpdateServerTime( gentity_t *ent, float dtime, int bNotify )
{
	DObj *obj;
	int result;

	obj = Com_GetServerDObj(ent->s.number);

	if ( !obj )
	{
		result = 0;
	}
	else
	{
		result = DObjUpdateServerInfo(obj, dtime, bNotify);
	}

	return result;
}

/*
===============
SV_DObjInitServerTime
===============
*/
void SV_DObjInitServerTime( gentity_t *ent, float dtime )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);

	if ( !obj )
		return;

	DObjInitServerTime(obj, dtime);
}

/*
===============
SV_DObjGetHierarchyBits
===============
*/
void SV_DObjGetHierarchyBits( gentity_t *ent, int boneIndex, int *partBits )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	DObjGetHierarchyBits(obj, boneIndex, partBits);
}

/*
===============
SV_DObjCalcAnim
===============
*/
void SV_DObjCalcAnim( gentity_t *ent, int *partBits )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	DObjCalcAnim(obj, partBits);
}

/*
===============
SV_DObjCalcSkel
===============
*/
void SV_DObjCalcSkel( gentity_t *ent, int *partBits )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	DObjCalcSkel(obj, partBits);
}

/*
===============
SV_DObjNumBones
===============
*/
int SV_DObjNumBones( const gentity_t *ent )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	return DObjNumBones(obj);
}

/*
===============
SV_DObjGetBoneIndex
===============
*/
int SV_DObjGetBoneIndex( const gentity_t *ent, unsigned int boneName )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);

	if ( !obj )
	{
		return -1;
	}

	return DObjGetBoneIndex(obj, boneName);
}

/*
===============
SV_DObjGetMatrixArray
===============
*/
DObjAnimMat* SV_DObjGetMatrixArray( gentity_t *ent )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	return DObjGetRotTransArray(obj);
}

/*
===============
SV_DObjDisplayAnim
===============
*/
void SV_DObjDisplayAnim( gentity_t *ent )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);

	if ( !obj )
		return;

	DObjDisplayAnim(obj);
}

/*
===============
SV_DObjGetRotTransArray
===============
*/
DObjAnimMat* SV_DObjGetRotTransArray( gentity_t *ent )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	return DObjGetRotTransArray(obj);
}

/*
===============
SV_DObjSetRotTransIndex
===============
*/
int SV_DObjSetRotTransIndex( const gentity_t *ent, int *partBits, int boneIndex )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	return DObjSetRotTransIndex(obj, partBits, boneIndex);
}

/*
===============
SV_DObjSetControlRotTransIndex
===============
*/
int SV_DObjSetControlRotTransIndex( const gentity_t *ent, int *partBits, int boneIndex )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	return DObjSetControlRotTransIndex(obj, partBits, boneIndex);
}

/*
===============
SV_DObjGetBounds
===============
*/
void SV_DObjGetBounds( gentity_t *ent, vec3_t mins, vec3_t maxs )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);
	DObjGetBounds(obj, mins, maxs);
}

/*
===============
SV_DObjGetTree
===============
*/
XAnimTree_s* SV_DObjGetTree( gentity_t *ent )
{
	DObj *obj;

	obj = Com_GetServerDObj(ent->s.number);

	return obj ? DObjGetTree(obj) : NULL;
}

/*
===============
SV_XModelDebugBoxes
===============
*/
void SV_XModelDebugBoxes( gentity_s *ent )
{
	DObj_s *obj;
	DObjAnimMat *mat;
	XBoneInfo *boneInfoArray[128];
	XBoneInfo *boneInfo;
	vec3_t axis[3];
	float boneMat[4][3];
	vec4_t color;
	vec3_t org;
	vec3_t vec;
	vec3_t start;
	vec3_t end;
	int numModels;
	int modelIndex;
	int numBones;
	int localBoneIndex;
	int edge;
	const int *vert;

	obj = Com_GetServerDObj(ent->s.number);
	DObjGetBoneInfo(obj, boneInfoArray);
	mat = DObjGetRotTransArray(obj);

	color[0] = 1.0f;
	color[1] = 1.0f;
	color[2] = 1.0f;
	color[3] = 0.0f;

	AnglesToAxis(ent->r.currentAngles, axis);

	numModels = DObjGetNumModels(obj);

	for ( modelIndex = 0; modelIndex < numModels; modelIndex++ )
	{
		if ( DObjIgnoreCollision(obj, modelIndex) )
			continue;

		numBones = XModelNumBones(DObjGetModel(obj, modelIndex));

		for ( localBoneIndex = 0; localBoneIndex < numBones; localBoneIndex++, mat++ )
		{
			boneInfo = boneInfoArray[localBoneIndex];
			vert = boxVerts[0];
			ConvertQuatToMat(mat, boneMat);
			VectorCopy(mat->trans, boneMat[3]);

			for ( edge = 0; edge < 12; edge++ )
			{
				org[0] = boneInfo->bounds[vert[0]][0];
				org[1] = boneInfo->bounds[vert[1]][1];
				org[2] = boneInfo->bounds[vert[2]][2];
				vert += 3;
				MatrixTransformVector43(org, boneMat, vec);
				MatrixTransformVector(vec, axis, start);
				VectorAdd(start, ent->r.currentOrigin, start);

				org[0] = boneInfo->bounds[vert[0]][0];
				org[1] = boneInfo->bounds[vert[1]][1];
				org[2] = boneInfo->bounds[vert[2]][2];
				vert += 3;
				MatrixTransformVector43(org, boneMat, vec);
				MatrixTransformVector(vec, axis, end);
				VectorAdd(end, ent->r.currentOrigin, end);

				CL_AddDebugLine(start, end, color, 0, 0, 1);
			}
		}
	}
}

/*
===============
SV_ResetEntityParsePoint
===============
*/
void SV_ResetEntityParsePoint()
{
	sv.entityParsePoint = CM_EntityString();
}

/*
===============
SV_DObjExists
===============
*/
qboolean SV_DObjExists( gentity_t *ent )
{
	return Com_GetServerDObj(ent->s.number) != NULL;
}

/*
===============
SV_SetWeaponInfoMemory
===============
*/
void SV_SetWeaponInfoMemory()
{
	Com_SetWeaponInfoMemory(1);
}

/*
===============
SV_FreeWeaponInfoMemory
===============
*/
void SV_FreeWeaponInfoMemory()
{
	Com_FreeWeaponInfoMemory(1);
}

/*
===============
SV_GetEntityToken
===============
*/
qboolean SV_GetEntityToken( char *buffer, int bufferSize )
{
	const char *s;

	s = Com_Parse(&sv.entityParsePoint);
	I_strncpyz(buffer, s, bufferSize);

	return sv.entityParsePoint || *s;
}

/*
===============
SV_SavePaths
===============
*/
void SV_SavePaths( byte *buf, int size )
{
	CM_SaveLump( LUMP_PATHCONNECTIONS, buf, size, &sv.checksum );
}

/*
===============
SV_CompressZLIB
===============
*/
int SV_CompressZLIB( void *dest, int *destLen, const void *src, int sourceLen )
{
	return compress2( (Bytef *)dest, (uLongf *)destLen, (const Bytef *)src, sourceLen, Z_BEST_SPEED );
}

static void SV_ShutdownGameVM( qboolean clearScripts );

/*
===============
SV_ShutdownGameProgs

Called every time a map changes
===============
*/
void SV_ShutdownGameProgs()
{
	Com_UnloadSoundAliases(SASYS_GAME);

	if ( !gameInitialized )
	{
		return;
	}

	SV_ShutdownGameVM(qtrue);
	SV_FreeWeaponInfoMemory();
	gameInitialized = qfalse;
}

/*
==================
SV_InitGameVM

Called for both a full init and a restart
==================
*/
static void SV_InitGameVM( int randomSeed, qboolean restart, qboolean savegame, SaveGame **save, qboolean loadScripts )
{
	FX_InitServer();
	SV_StartMap(randomSeed);

	// start the entity parsing at the beginning
	SV_ResetEntityParsePoint();

	Sys_LoadingKeepAlive();
	G_InitGame(randomSeed, restart, sv.checksum, loadScripts, savegame, save);
	Sys_LoadingKeepAlive();

	// run a few frames to allow everything to settle
	SV_Settle();

	SV_DirectConnect();
	CL_ConnectResponse();
	SV_ClientEnterWorld(svs.clients);

	if ( !restart || !*save )
	{
		SV_PreFrame();
		G_LoadLevel();
	}
}

/*
===============
SV_ShutdownGameVM
===============
*/
static void SV_ShutdownGameVM( qboolean clearScripts )
{
	int i;

	sv.state = SS_DEAD;
	G_ShutdownGame(clearScripts);

	for ( i = 0; i < 1; i++ )
	{
		svs.clients[i].gentity = NULL;
		Com_Memset(&svs.clients[i].reliableCommands.header, 0, sizeof(svs.clients[i].reliableCommands.header));
	}
}

/*
===================
SV_RestartGameProgs

Called on a map_restart, but not on a normal map change
===================
*/
void SV_RestartGameProgs( int randomSeed, qboolean savegame, SaveGame **save, qboolean loadScripts )
{
	SV_ShutdownGameVM(loadScripts);

	if ( loadScripts )
	{
		Com_SetScriptSettings();
	}

	com_fixedConsolePosition = 0;
	SV_InitGameVM(randomSeed, qtrue, savegame, save, loadScripts);
}

/*
===============
SV_InitGameProgs

Called on a normal map change, not on a map_restart
===============
*/
void SV_InitGameProgs( int randomSeed, qboolean savegame, SaveGame **save )
{
	gameInitialized = qtrue;
	SV_InitGameVM(randomSeed, qfalse, savegame, save, qtrue);
}

/*
====================
SV_GameCommand

See if the current console command is claimed by the game
====================
*/
qboolean SV_GameCommand( void )
{
	if ( sv.state != SS_GAME )
	{
		return qfalse;
	}

	return ConsoleCommand();
}

/*
===============
SV_CheckLoadLevel
===============
*/
void SV_CheckLoadLevel( SaveGame *save )
{
	G_CheckLoadGame(sv.checksum, save);

	com_time = G_GetTime();
	sv.timeResidual = FRAME_MSEC - 1;

	if ( CL_DemoPlaying() )
	{
		CL_ReadDemoMessagesUntilNextSnap();
	}
	else
	{
		SV_SendClientMessages();
	}
}

/*
===============
SV_SetCheckSum
===============
*/
void SV_SetCheckSum( int checksum )
{
	sv.checksum = checksum;
}

/*
===============
SV_GetCheckSum
===============
*/
int SV_GetCheckSum()
{
	return sv.checksum;
}

/*
===============
SV_Archived_Dvar_GetVariantString
===============
*/
const char *SV_Archived_Dvar_GetVariantString( const char *dvarName )
{
	return Dvar_GetVariantString(dvarName);
}
