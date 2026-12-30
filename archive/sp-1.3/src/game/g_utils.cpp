#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "g_local.h"

#define MAXCHOICES 32
#define DEMO_FRAMETIME 50

const char *entityTypeNames[15] =
{
	"ET_GENERAL",
	"ET_PLAYER",
	"ET_ITEM",
	"ET_MISSILE",
	"ET_INVISIBLE",
	"ET_SCRIPTMOVER",
	"ET_SOUND_BLEND",
	"ET_LOOP_FX",
	"ET_MG42",
	"ET_ACTOR",
	"ET_ACTOR_SPAWNER",
	"ET_ACTOR_CORPSE",
	"ET_VEHICLE",
	"ET_VEHICLE_CORPSE",
	"ET_VEHICLE_COLLMAP",
};

static unsigned int holdrand = 0x89ABCDEF;
static XModel *cached_models[MAX_MODELS];
#ifdef COD2SP
// Unused; original name unknown.
int guUnref1, guUnref31;
#endif // COD2SP

void G_UpdateTagInfoOfChildren( gentity_t *parent, qboolean bHasDObj );
void G_SafeDObjFree( gentity_t *ent );

/*
================
G_FindConfigstringIndex
================
*/
int G_FindConfigstringIndex( const char *name, int start, int max, qboolean create, const char *errormsg )
{
	int i;
	const char *s;

	if ( !name || !name[0] )
	{
		return 0;
	}

	for ( i = 1 ; i < max ; i++ )
	{
		s = SV_GetConfigstringConst( start + i );
		if ( !s[0] )
		{
			break;
		}
		if ( !strcasecmp( s, name ) )
		{
			return i;
		}
	}

	if ( !create )
	{
		if ( errormsg )
		{
			Scr_Error(va("%s \"%s\" not precached", errormsg, name));
		}

		return 0;
	}

	if ( i == max )
	{
		Com_Error(ERR_DROP, va("\x15" "G_FindConfigstringIndex: overflow (%d): '%s'", start, name));
	}

	SV_SetConfigstring( start + i, name );

	return i;
}

/*
================
G_LocalizedStringIndex
================
*/
int G_LocalizedStringIndex( const char *string )
{
	assert(string);
	if ( !string[0] )
	{
		return 0;
	}

	return G_FindConfigstringIndex( string, CS_LOCALIZED_STRINGS, MAX_LOCALIZED_STRINGS, level.initializing, "localized string" );
}

/*
================
G_MaterialIndex
================
*/
int G_MaterialIndex( const char *name )
{
	char shaderName[MAX_QPATH];

	strcpy(shaderName, name);
	I_strlwr(shaderName);

	return G_FindConfigstringIndex( shaderName, CS_SHADERS, MAX_SHADERS, level.initializing, "material" );
}

/*
================
G_SetModelIndex
================
*/
void G_SetModelIndex( int modelIndex, const char *name )
{
	cached_models[modelIndex] = SV_XModelGet(name);
	SV_SetConfigstring( CS_MODELS + modelIndex, name );
}

/*
================
G_ModelIndex
================
*/
int G_ModelIndex( const char *name )
{
	int i;
	const char *s;

	if ( !name[0] )
	{
		return 0;
	}

	for ( i = 1; i < MAX_MODELS; i++ )
	{
		s = SV_GetConfigstringConst( CS_MODELS + i );

		if ( !s[0] )
		{
			break;
		}

		if ( !strcasecmp(s, name) )
		{
			return i;
		}
	}

	if ( !level.initializing )
	{
		Scr_Error(va("model '%s' not precached", name));
	}

	if ( i == MAX_MODELS )
	{
		Com_Error(ERR_DROP, "\x15" "G_ModelIndex: overflow");
	}

	G_SetModelIndex(i, name);

	return i;
}

/*
=================
G_GetModel
=================
*/
XModel* G_GetModel( int index )
{
	assert(index > 0 && index < MAX_MODELS);
	return cached_models[index];
}

/*
================
G_XModelBad
================
*/
int G_XModelBad( int index )
{
	assert(index);
	return XModelBad( G_GetModel(index) );
}

/*
===============
G_ModelName
===============
*/
const char* G_ModelName( int index )
{
	assert((unsigned)index < MAX_MODELS);
	return SV_GetConfigstringConst( CS_MODELS + index );
}

/*
================
G_EffectIndex
================
*/
int G_EffectIndex( const char *name )
{
	return G_FindConfigstringIndex( name, CS_EFFECT_NAMES, MAX_EFFECT_NAMES, level.initializing, "effect" );
}

/*
================
G_ShellShockIndex
================
*/
int G_ShellShockIndex( const char *name )
{
	return G_FindConfigstringIndex( name, CS_SHELLSHOCKS, MAX_SHELLSHOCKS, qtrue, NULL );
}

SoundAlias G_SoundAliasIndexTransientAdvance( SoundAlias aliasIndex, int offset )
{
	SoundAlias aliasIndexWrapped;

	aliasIndexWrapped = aliasIndex + offset;

	if ( aliasIndexWrapped >= 2 * MAX_SOUNDALIASES )
	{
		aliasIndexWrapped -= MAX_SOUNDALIASES;
	}

	return aliasIndexWrapped;
}

/*
================
G_SoundAliasIndexTransient
================
*/
SoundAlias G_SoundAliasIndexTransient( const char *name )
{
	SoundAlias aliasIndex;
	const char *cs;

	if ( !name[0] )
	{
		return 0;
	}

	for ( aliasIndex = level.soundAliasFirst; aliasIndex != level.soundAliasLast; aliasIndex = G_SoundAliasIndexTransientAdvance(aliasIndex, 1) )
	{
		cs = SV_GetConfigstringConst( CS_SOUND_ALIASES + aliasIndex );

		if ( !I_stricmp(cs, name) )
		{
			return aliasIndex;
		}
	}

	if ( G_SoundAliasIndexTransientAdvance(level.soundAliasLast, MAX_SOUNDALIASES / 2) == level.soundAliasFirst )
	{
		level.soundAliasFirst = G_SoundAliasIndexTransientAdvance(level.soundAliasFirst, 1);
	}

	level.soundAliasLast = G_SoundAliasIndexTransientAdvance(level.soundAliasLast, 1);
	SV_SetConfigstring( CS_SOUND_ALIASES + aliasIndex, name );

	return aliasIndex;
}

/*
================
G_SoundAliasIndexPermanent
================
*/
SoundAlias G_SoundAliasIndexPermanent( const char *name )
{
	return G_FindConfigstringIndex( name, CS_SOUND_ALIASES, MAX_SOUNDALIASES, qtrue, NULL );
}

/*
================
G_SetClientDemoTime
================
*/
void G_SetClientDemoTime( int time )
{
	level.framenum = time / DEMO_FRAMETIME;
	level.previousTime = time - DEMO_FRAMETIME < 0 ? 0 : time - DEMO_FRAMETIME;
	level.time = time;
	level.runFrameState = 0;
}

/*
================
G_SetClientDemoServerSnapTime
================
*/
void G_SetClientDemoServerSnapTime( int time )
{
	level.snapTime = time;
}

/*
================
G_ClearDemoEntities
================
*/
void G_ClearDemoEntities()
{
	int entnum;
	gentity_t *ent;
	XAnimTree_s *tree;

	if ( g_entities[0].r.inuse )
	{
		G_FreeEntities();
		memset( g_entities, 0, level.num_entities * sizeof( g_entities[0] ) );
		return;
	}

	for ( entnum = 0, ent = level.gentities; entnum < level.num_entities; entnum++, ent++ )
	{
		if ( !ent->r.inuse )
		{
			continue;
		}

		tree = SV_DObjGetTree(ent);

		if ( tree )
		{
			XAnimClearTree(tree);
		}

		Com_SafeServerDObjFree(ent->s.number);

		if ( ent->pAnimTree )
		{
			Com_XAnimFreeSmallTree(ent->pAnimTree);
			ent->pAnimTree = NULL;
		}

		if ( ent->actor )
		{
			Actor_Free(ent->actor);
		}

		if ( ent->scr_vehicle )
		{
			ent->scr_vehicle->entNum = ENTITYNUM_NONE;
			ent->scr_vehicle->idleSndEnt = ENTITYNUM_NONE;
			ent->scr_vehicle->engineSndEnt = ENTITYNUM_NONE;
			ent->scr_vehicle = NULL;
		}

		if ( ent->pTurretInfo )
		{
			G_FreeTurret(ent);
		}

		ent->r.inuse = qfalse;
	}
}

/*
================
G_UpdateDemoEntity
================
*/
void G_UpdateDemoEntity( entityState_t *es )
{
	gentity_t *ent;
	int entnum;
	int specialIndex;

	entnum = es->number;

	if ( entnum >= level.num_entities )
	{
		level.num_entities = entnum + 1;
	}

	specialIndex = level.specialIndex[entnum];
	ent = &g_entities[entnum];
	ent->r.inuse = qtrue;

	switch ( ent->s.eType )
	{
	case ET_ACTOR:
		ent->sentient = Sentient_Alloc();
		ent->sentient->ent = ent;
		ent->actor = &level.actors[specialIndex];
		memset( ent->actor, 0, sizeof( *ent->actor ) );
		ent->actor->inuse = qtrue;
		ent->actor->ent = ent;
		ent->actor->sentient = ent->sentient;
		break;

	case ET_ACTOR_CORPSE:
		g_scr_data.actorCorpseInfo[specialIndex - MAX_ACTORS].entnum = entnum;
		break;

	case ET_VEHICLE:
		ent->scr_vehicle = &level.vehicles[specialIndex];
		ent->scr_vehicle->entNum = entnum;
		break;
	}
}

/*
================
G_GetEntAnimTreeId
================
*/
int G_GetEntAnimTreeId( int entnum )
{
	gentity_t *ent;

	ent = &g_entities[entnum];

	switch ( ent->s.eType )
	{
	case ET_ACTOR:
		return ent->actor - level.actors;

	case ET_ACTOR_CORPSE:
		return G_GetActorCorpseIndex(ent);

	default:
		return Scr_GetAnimsIndex( XAnimGetAnims(ent->pAnimTree) );
	}
}

/*
================
G_GetEntAnimTreeForId
================
*/
XAnimTree_s *G_GetEntAnimTreeForId( int entnum, int id )
{
	gentity_t *ent;

	ent = &g_entities[entnum];

	switch ( ent->s.eType )
	{
	case ET_ACTOR:
		return G_GetActorAnimTree(&level.actors[id]);

	case ET_ACTOR_CORPSE:
		return G_GetActorCorpseIndexAnimTree(id);

	default:
		if ( ent->pAnimTree && Scr_GetAnimsIndex( XAnimGetAnims(ent->pAnimTree) ) != id )
		{
			XAnimClearTree(ent->pAnimTree);
			Com_XAnimFreeSmallTree(ent->pAnimTree);
			ent->pAnimTree = NULL;
		}

		if ( !ent->pAnimTree )
		{
			ent->pAnimTree = Com_XAnimCreateSmallTree( Scr_GetAnims(id) );
		}

		return ent->pAnimTree;
	}
}

void G_ShutdownClientDemo()
{
	int entnum;

	for ( entnum = 0; entnum < level.num_entities; entnum++ )
	{
		if ( g_entities[entnum].pAnimTree )
		{
			XAnimClearTree(g_entities[entnum].pAnimTree);
			Com_XAnimFreeSmallTree(g_entities[entnum].pAnimTree);
			g_entities[entnum].pAnimTree = NULL;
		}
	}
}

/*
================
G_GetEntAnimTree
================
*/
XAnimTree_s *G_GetEntAnimTree( gentity_t *ent )
{
	switch ( ent->s.eType )
	{
	case ET_ACTOR:
		return G_GetActorAnimTree(ent->actor);

	case ET_ACTOR_CORPSE:
		return G_GetActorCorpseAnimTree(ent);

	default:
		return ent->pAnimTree;
	}
}

void G_UpdateTags( gentity_t *ent, qboolean bHasDObj )
{
	if ( ent->scr_vehicle )
	{
		G_UpdateVehicleTags(ent);
	}

	G_UpdateTagInfoOfChildren(ent, bHasDObj);
}

/*
=================
G_DObjUpdate
=================
*/
void G_DObjUpdate( gentity_t *ent )
{
	DObjModel_s dobjModels[DOBJ_MAX_SUBMODELS];
	XAnimTree_s *tree;
	int numModels;
	int modelIndex;
	int i;

	G_SafeDObjFree(ent);

	modelIndex = ent->model;

	if ( !modelIndex )
	{
		G_UpdateTags(ent, qfalse);
		return;
	}

	tree = G_GetEntAnimTree(ent);

	dobjModels->model = G_GetModel(modelIndex);
	dobjModels->boneName = 0;
	dobjModels->ignoreCollision = 0;

	numModels = 1;

	for ( i = 0; i < MAX_MODEL_ATTACHMENTS + 1; i++ )
	{
		modelIndex = ent->attachModelNames[i];

		if ( !modelIndex )
		{
			continue;
		}
		assert(numModels < DOBJ_MAX_SUBMODELS);

		dobjModels[numModels].model = G_GetModel(modelIndex);

		assert(dobjModels[numModels].model);
		assert(ent->attachTagNames[i]);

		dobjModels[numModels].boneName = SL_ConvertToString(ent->attachTagNames[i]);
		dobjModels[numModels].ignoreCollision = (ent->attachIgnoreCollision & (1 << i)) != 0;

		numModels++;
	}

	Com_ServerDObjCreate(dobjModels, numModels, tree, ent->s.number);

	G_UpdateTags(ent, qtrue);
}

/*
================
G_SetModel
================
*/
void G_SetModel( gentity_t *ent, const char *modelName )
{
	int modelIndex;

	if ( !modelName[0] )
	{
		ent->model = 0;
		return;
	}

	modelIndex = G_ModelIndex( modelName );
	ent->model = modelIndex;
}

/*
====================
G_OverrideModel
====================
*/
void G_OverrideModel( int modelindex, const char *defaultModelName )
{
	const char *modelName;
	XModel *originalModel;
	XModel *defaultModel;

	assert(modelindex);
	modelName = G_ModelName(modelindex);
	assert(modelName[0]);
	defaultModel = SV_XModelGet(defaultModelName);
	originalModel = SV_XModelGet(modelName);

	ReplaceXModel(originalModel, defaultModel);
}

/*
=================
G_EntAttach
=================
*/
qboolean G_EntAttach( gentity_t *ent, const char *modelName, unsigned int tagName, qboolean ignoreCollision )
{
	int i;
	int modelIndex;

	assert(tagName);
	assert(!G_EntDetach( ent, modelName, tagName ));

	for ( i = 0; i < MAX_MODEL_ATTACHMENTS + 1; i++ )
	{
		if ( ent->attachModelNames[i] )
		{
			continue;
		}

		assert(!ent->attachTagNames[i]);
		modelIndex = G_ModelIndex(modelName);
		ent->attachModelNames[i] = modelIndex;

		Scr_SetString(&ent->attachTagNames[i], tagName);
		assert(!(ent->attachIgnoreCollision & (1 << i)));

		if ( ignoreCollision )
		{
			ent->attachIgnoreCollision |= 1 << i;
		}

		G_DObjUpdate(ent);

		return qtrue;
	}

	return qfalse;
}

/*
=================
G_EntDetach
=================
*/
qboolean G_EntDetach( gentity_t *ent, const char *modelName, unsigned int tagName )
{
	int i;

	assert(tagName);

	for ( i = 0; i < MAX_MODEL_ATTACHMENTS + 1; i++ )
	{
		if ( ent->attachTagNames[i] != tagName )
		{
			continue;
		}
		else
		{
			if ( strcasecmp(G_ModelName(ent->attachModelNames[i]), modelName) )
			{
				continue;
			}

			ent->attachModelNames[i] = 0;
			Scr_SetString(&ent->attachTagNames[i], 0);

	for ( ; i < MAX_MODEL_ATTACHMENTS; i++ )
	{
		ent->attachModelNames[i] = ent->attachModelNames[ i + 1 ];
		ent->attachTagNames[i] = ent->attachTagNames[ i + 1 ];

		if ( ent->attachIgnoreCollision & ( 1 << ( i + 1 ) ) )
		{
			ent->attachIgnoreCollision = ent->attachIgnoreCollision | ( 1 << i );
		}
		else
		{
			ent->attachIgnoreCollision = ent->attachIgnoreCollision & ~( 1 << i );
		}
	}

	ent->attachModelNames[i] = 0;
	ent->attachTagNames[i] = 0;

	ent->attachIgnoreCollision &= ~( 1 << i );

			G_DObjUpdate(ent);

			return qtrue;
		}
	}

	return qfalse;
}

/*
=================
G_EntDetachAll
=================
*/
void G_EntDetachAll( gentity_t *ent )
{
	for ( int i = 0; i < MAX_MODEL_ATTACHMENTS + 1; i++ )
	{
		ent->attachModelNames[i] = 0;
		Scr_SetString(&ent->attachTagNames[i], 0);
	}

	ent->attachIgnoreCollision = 0;
	G_DObjUpdate(ent);
}

qboolean G_EntLinkToInternal( gentity_t *ent, gentity_t *parent, unsigned int tagName )
{
	tagInfo_s *tagInfo;
	gentity_t *checkEnt;
	vec3_t axis[4];
	int index;

	G_EntUnlink(ent);

	if ( tagName )
	{
		if ( !SV_DObjExists(parent) )
		{
			return qfalse;
		}

		index = SV_DObjGetBoneIndex(parent, tagName);

		if ( index < 0 )
		{
			return qfalse;
		}
	}
	else
	{
		index = -1;
	}

	for ( checkEnt = parent; ; checkEnt = checkEnt->tagInfo->parent )
	{
		if ( checkEnt == ent )
		{
			return qfalse;
		}

		if ( !checkEnt->tagInfo )
		{
			break;
		}
	}

	tagInfo = (tagInfo_s *)MT_Alloc(sizeof(*tagInfo), 16);

	tagInfo->parent = parent;
	tagInfo->name = 0;

	Scr_SetString(&tagInfo->name, tagName);

	tagInfo->next = parent->tagChildren;
	tagInfo->index = index;

	memset(tagInfo->axis, 0, sizeof(tagInfo->axis));

	parent->tagChildren = ent;
	ent->tagInfo = tagInfo;

	if ( ent->scripted )
	{
		G_CalcTagParentAxis(ent, axis);
		MatrixInverseOrthogonal43(axis, tagInfo->parentInvAxis);
	}
	else
	{
		memset(tagInfo->parentInvAxis, 0, sizeof(tagInfo->parentInvAxis));
	}

	return qtrue;
}

/*
=================
G_EntLinkTo
=================
*/
qboolean G_EntLinkTo( gentity_t *ent, gentity_t *parent, unsigned int tagName )
{
	if ( !G_EntLinkToInternal(ent, parent, tagName) )
	{
		return qfalse;
	}

	G_CalcTagAxis(ent, qfalse);
	return qtrue;
}

/*
====================
G_EntLinkToWithOffset
====================
*/
qboolean G_EntLinkToWithOffset( gentity_t *ent, gentity_t *parent, unsigned int tagName, const float *originOffset, const float *anglesOffset )
{
	if ( !G_EntLinkToInternal(ent, parent, tagName) )
	{
		return qfalse;
	}

	tagInfo_s *tagInfo = ent->tagInfo;

	AnglesToAxis(anglesOffset, tagInfo->axis);
	VectorCopy(originOffset, tagInfo->axis[3]);

	return qtrue;
}

/*
====================
G_EntUnlink
====================
*/
void G_EntUnlink( gentity_t *ent )
{
	tagInfo_s *tagInfo;
	gentity_t *parent;
	gentity_t *next;
	gentity_t *prev;
	animscripted_t *scripted;
	vec3_t parentRelAxis[4];
	vec3_t axis[4];
	vec3_t tempAxis[4];
	vec3_t parentInvRelAxis[3];
	vec3_t viewAngles;

	tagInfo = ent->tagInfo;

	if ( !tagInfo )
	{
		return;
	}

	scripted = ent->scripted;

	if ( scripted )
	{
		G_CalcTagParentRelAxis(ent, parentRelAxis);
		MatrixTranspose(parentRelAxis, parentInvRelAxis);

		MatrixMultiply43(scripted->axis, parentRelAxis, axis);
		AxisCopy(axis, scripted->axis);
		VectorCopy(axis[3], scripted->axis[3]);

		VectorCopy(scripted->originError, tempAxis[3]);
		MatrixTransformVector(tempAxis[3], parentRelAxis, scripted->originError);

		AnglesToAxis(scripted->anglesError, tempAxis);
		MatrixMultiply(parentInvRelAxis, tempAxis, axis);
		MatrixMultiply(axis, parentRelAxis, tempAxis);
		AxisToSignedAngles(tempAxis, scripted->anglesError);
	}

	G_SetOrigin(ent, ent->r.currentOrigin);
	G_SetAngle(ent, ent->r.currentAngles);

	if ( ent->client )
	{
		VectorCopy(ent->client->ps.viewangles, viewAngles);
		viewAngles[2] = 0;

		SetClientViewAngle(ent, viewAngles);
	}

	parent = tagInfo->parent;
	assert(parent);
	prev = NULL;
	next = parent->tagChildren;

	while ( next != ent )
	{
		assert(next->tagInfo);
		prev = next;
		next = next->tagInfo->next;
		assert(next);
	}

	if ( prev )
		prev->tagInfo->next = tagInfo->next;
	else
		parent->tagChildren = tagInfo->next;

	ent->tagInfo = NULL;

	Scr_SetString(&tagInfo->name, 0);
	MT_Free(tagInfo, sizeof(*tagInfo));
}

/*
===============
G_EntIsLinkedTo
===============
*/
qboolean G_EntIsLinkedTo( gentity_t *ent, gentity_t *parent )
{
	return ent->tagInfo && ent->tagInfo->parent == parent;
}

/*
====================
G_UpdateTagInfo
====================
*/
void G_UpdateTagInfo( gentity_t *parent, qboolean bParentHasDObj )
{
	tagInfo_s *tagInfo = parent->tagInfo;
	assert(tagInfo);

	if ( tagInfo->name )
	{
		if ( bParentHasDObj )
		{
			tagInfo->index = SV_DObjGetBoneIndex(tagInfo->parent, tagInfo->name);

			if ( tagInfo->index >= 0 )
			{
				return;
			}
		}

		G_EntUnlink(parent);
	}
	else
	{
		tagInfo->index = -1;
	}
}

/*
====================
G_UpdateTagInfoOfChildren
====================
*/
void G_UpdateTagInfoOfChildren( gentity_t *parent, qboolean bHasDObj )
{
	gentity_s *ent, *next;

	for ( ent = parent->tagChildren; ent; ent = next )
	{
		next = ent->tagInfo->next;
		G_UpdateTagInfo(ent, bHasDObj);
	}
}

void G_CalcTagParentAxis( gentity_t *ent, vec3_t *parentAxis )
{
	tagInfo_s *tagInfo;
	gentity_t *parent;
	float tempAxis[4][3];
	float axis[3][3];
	DObjAnimMat *mat;

	tagInfo = ent->tagInfo;
	parent = tagInfo->parent;

	if ( tagInfo->index >= 0 )
	{
		AnglesToAxis(parent->r.currentAngles, tempAxis);
		VectorCopy(parent->r.currentOrigin, tempAxis[3]);

		G_DObjCalcBone(parent, tagInfo->index);

		mat = &SV_DObjGetMatrixArray(parent)[tagInfo->index];

		ConvertQuatToMat(mat, axis);

		MatrixMultiply(axis, tempAxis, parentAxis);
		parentAxis[3][0] = (mat->trans[2] * tempAxis[2][0] + mat->trans[1] * tempAxis[1][0]) + mat->trans[0] * tempAxis[0][0] + tempAxis[3][0];
		parentAxis[3][1] = (mat->trans[2] * tempAxis[2][1] + mat->trans[1] * tempAxis[1][1]) + mat->trans[0] * tempAxis[0][1] + tempAxis[3][1];
		parentAxis[3][2] = (mat->trans[2] * tempAxis[2][2] + mat->trans[1] * tempAxis[1][2]) + mat->trans[0] * tempAxis[0][2] + tempAxis[3][2];
	}
	else
	{
		AnglesToAxis(parent->r.currentAngles, parentAxis);
		VectorCopy(parent->r.currentOrigin, parentAxis[3]);
	}
}

/*
=================
G_CalcTagParentRelAxis
=================
*/
void G_CalcTagParentRelAxis( gentity_t *ent, vec3_t *parentRelAxis )
{
	vec3_t parentAxis[4];
	tagInfo_s *tagInfo;

	tagInfo = ent->tagInfo;
	assert(tagInfo);

	G_CalcTagParentAxis(ent, parentAxis);
	MatrixMultiply43(tagInfo->parentInvAxis, parentAxis, parentRelAxis);
}

/*
=================
G_CalcTagAxis
=================
*/
void G_CalcTagAxis( gentity_t *ent, qboolean bAnglesOnly )
{
	tagInfo_s *tagInfo;
	float axis[4][3];
	float parentAxis[4][3];
	float invParentAxis[4][3];
	G_CalcTagParentAxis(ent, parentAxis);
	AnglesToAxis(ent->r.currentAngles, axis);

	tagInfo = ent->tagInfo;
	assert(tagInfo);

	if ( bAnglesOnly )
	{
		MatrixTranspose(parentAxis, invParentAxis);
		MatrixMultiply(axis, invParentAxis, tagInfo->axis);
	}
	else
	{
		MatrixInverseOrthogonal43(parentAxis, invParentAxis);
		VectorCopy(ent->r.currentOrigin, axis[3]);
		MatrixMultiply43(axis, invParentAxis, tagInfo->axis);
	}
}

/*
=================
G_SetFixedLink
=================
*/
void G_SetFixedLink( gentity_t *ent, int eAngles )
{
	tagInfo_s *tagInfo;
	float axis[4][3];
	float parentAxis[4][3];

	G_CalcTagParentAxis(ent, parentAxis);

	tagInfo = ent->tagInfo;
	assert(tagInfo);

	switch ( eAngles )
	{
	case FIXED_LINK_ANGLES:
		MatrixMultiply43(tagInfo->axis, parentAxis, axis);
		VectorCopy(axis[3], ent->r.currentOrigin);
		AxisToAngles(axis, ent->r.currentAngles);
		break;

	case FIXED_LINK_ANGLES_YAW_ONLY:
		MatrixMultiply43(tagInfo->axis, parentAxis, axis);
		VectorCopy(axis[3], ent->r.currentOrigin);
		ent->r.currentAngles[1] = vectoyaw(axis[0]);
		break;

	case FIXED_LINK_ANGLES_NONE:
		MatrixTransformVector43(tagInfo->axis[3], parentAxis, axis[3]);
		VectorCopy(axis[3], ent->r.currentOrigin);
		break;
	}
}

/*
=================
G_SetPlayerFixedLink
=================
*/
void G_SetPlayerFixedLink( gentity_t *ent )
{
	vec3_t worldAxis[4];
	vec3_t linkAxis[3];
	vec4_t worldQuat;
	vec4_t deltaQuat;
	vec4_t linkQuat;
	vec3_t worldViewOff;
	vec3_t localViewOff;
	float frac;

	G_CalcTagParentAxis(ent, worldAxis);

	if ( !(ent->client->ps.pm_flags & 0x10000000) )
	{
		ConvertMatToQuat(worldAxis, worldQuat);

		if ( !ent->client->prevLinkAnglesSet )
		{
			ent->client->prevLinkAnglesSet = true;
			QuatInverse(worldQuat, ent->client->prevLinkedInvQuat);
			Vector4Set(deltaQuat, 0, 0, 0, 1);
		}
		else
		{
			QuatMultiply(ent->client->prevLinkedInvQuat, worldQuat, deltaQuat);
			QuatInverse(worldQuat, ent->client->prevLinkedInvQuat);

			frac = ent->client->linkAnglesFrac;
			deltaQuat[0] = (deltaQuat[0] - 0.0f) * frac + 0.0f;
			deltaQuat[1] = (deltaQuat[1] - 0.0f) * frac + 0.0f;
			deltaQuat[2] = (deltaQuat[2] - 0.0f) * frac + 0.0f;
			deltaQuat[3] = (deltaQuat[3] - 1.0f) * frac + 1.0f;
		}

		AnglesToAxis(ent->client->ps.linkAngles, linkAxis);
		ConvertMatToQuat(linkAxis, linkQuat);
		QuatMultiply(linkQuat, deltaQuat, worldQuat);
		QuatToAxis(worldQuat, linkAxis);
		AxisToAngles(linkAxis, ent->client->ps.linkAngles);
	}
	else
	{
		AxisToAngles(worldAxis, ent->client->ps.linkAngles);
	}

	VectorSet(localViewOff, 0, 0, ent->client->ps.viewHeightCurrent);

	MatrixTransformVector43(localViewOff, worldAxis, worldViewOff);
	worldViewOff[2] -= ent->client->ps.viewHeightCurrent;

	G_SetOrigin(ent, worldViewOff);
	ent->s.pos.trType = TR_INTERPOLATE;

	SV_LinkEntity(ent);
}

/*
=================
G_GeneralLink
=================
*/
void G_GeneralLink( gentity_t *ent )
{
	assert(ent->tagInfo);
	G_SetFixedLink(ent, FIXED_LINK_ANGLES);

	G_SetOrigin(ent, ent->r.currentOrigin);
	G_SetAngle(ent, ent->r.currentAngles);

	ent->s.pos.trType = TR_INTERPOLATE;
	ent->s.apos.trType = TR_INTERPOLATE;

	SV_LinkEntity(ent);
}

/*
====================
G_SafeDObjFree
====================
*/
void G_SafeDObjFree( gentity_t *ent )
{
	if ( ent->s.number == level.cachedTagMat.entnum )
	{
		level.cachedTagMat.entnum = ENTITYNUM_NONE;
	}

	Com_SafeServerDObjFree(ent->s.number);
}

/*
=================
G_DObjUpdateServerTime
=================
*/
int G_DObjUpdateServerTime( gentity_t *ent, qboolean bNotify )
{
	return SV_DObjUpdateServerTime(ent, 0.05f, bNotify);
}

/*
=================
G_DObjCalcPose
=================
*/
void G_DObjCalcPose( gentity_t *ent )
{
	fn_controller controller;
	int partBits[DOBJ_PART_BITS];

	memset(partBits, UCHAR_MAX, sizeof(partBits));

	if ( SV_DObjCreateSkelForBones(ent, partBits) )
	{
		return;
	}

	SV_DObjCalcAnim(ent, partBits);

	controller = entityHandlers[ent->handler].controller;

	if ( controller )
	{
		controller(ent, partBits);
	}

	SV_DObjCalcSkel(ent, partBits);
}

/*
=================
G_DObjCalcBone
=================
*/
void G_DObjCalcBone( gentity_t *ent, int boneIndex )
{
	fn_controller controller;
	int partBits[DOBJ_PART_BITS];

	if ( SV_DObjCreateSkelForBone(ent, boneIndex) )
	{
		return;
	}

	SV_DObjGetHierarchyBits(ent, boneIndex, partBits);
	SV_DObjCalcAnim(ent, partBits);

	controller = entityHandlers[ent->handler].controller;

	if ( controller )
	{
		controller(ent, partBits);
	}

	SV_DObjCalcSkel(ent, partBits);
}

/*
=================
G_DObjGetLocalBoneIndexMatrix
=================
*/
DObjAnimMat *G_DObjGetLocalBoneIndexMatrix( const gentity_t *ent, int boneIndex )
{
	DObjAnimMat *mat;

	G_DObjCalcBone((gentity_t *)ent, boneIndex);
	mat = SV_DObjGetMatrixArray((gentity_t *)ent);

	return &mat[boneIndex];
}

/*
=================
G_DObjGetWorldBoneIndexMatrix
=================
*/
void G_DObjGetWorldBoneIndexMatrix( const gentity_t *ent, int boneIndex, vec3_t *tagMat )
{
	DObjAnimMat *mat;
	float ent_axis[4][3];
	vec3_t axis[3];

	mat = G_DObjGetLocalBoneIndexMatrix(ent, boneIndex);

	AnglesToAxis(ent->r.currentAngles, ent_axis);
	VectorCopy(ent->r.currentOrigin, ent_axis[3]);

	ConvertQuatToMat(mat, axis);

	MatrixMultiply(axis, ent_axis, tagMat);
	MatrixTransformVector43(mat->trans, ent_axis, tagMat[3]);
}

/*
=================
G_DObjGetWorldBoneIndexPos
=================
*/
void G_DObjGetWorldBoneIndexPos( const gentity_t *ent, int boneIndex, float *pos )
{
	DObjAnimMat *mat;
	float ent_axis[4][3];

	mat = G_DObjGetLocalBoneIndexMatrix(ent, boneIndex);

	AnglesToAxis(ent->r.currentAngles, ent_axis);
	VectorCopy(ent->r.currentOrigin, ent_axis[3]);
	MatrixTransformVector43(mat->trans, ent_axis, pos);
}

/*
=================
G_DObjGetLocalTagMatrix
=================
*/
DObjAnimMat *G_DObjGetLocalTagMatrix( const gentity_t *ent, unsigned int tagName )
{
	int boneIndex;

	boneIndex = SV_DObjGetBoneIndex(ent, tagName);

	if ( boneIndex < 0 )
	{
		return NULL;
	}

	return G_DObjGetLocalBoneIndexMatrix(ent, boneIndex);
}

/*
=================
G_DObjGetWorldTagMatrix
=================
*/
qboolean G_DObjGetWorldTagMatrix( const gentity_t *ent, unsigned int tagName, float tagMat[4][3] )
{
	int boneIndex;

	boneIndex = SV_DObjGetBoneIndex(ent, tagName);

	if ( boneIndex < 0 )
	{
		return qfalse;
	}

	G_DObjGetWorldBoneIndexMatrix(ent, boneIndex, tagMat);
	return qtrue;
}

/*
=================
G_DObjGetWorldTagPos
=================
*/
qboolean G_DObjGetWorldTagPos( const gentity_t *ent, unsigned int tagName, float *pos )
{
	DObjAnimMat *mat;
	int boneIndex;
	float ent_axis[4][3];

	boneIndex = SV_DObjGetBoneIndex(ent, tagName);

	if ( boneIndex < 0 )
	{
		return qfalse;
	}

	mat = G_DObjGetLocalBoneIndexMatrix(ent, boneIndex);

	AnglesToAxis(ent->r.currentAngles, ent_axis);
	VectorCopy(ent->r.currentOrigin, ent_axis[3]);
	MatrixTransformVector43(mat->trans, ent_axis, pos);

	return qtrue;
}

/*
=============
G_Find

Searches all active entities for the next one that holds
the matching string at fieldofs (use the FOFS() macro) in the structure.

Searches beginning at the entity after from, or the beginning if NULL
NULL will be returned if the end of the list is reached.

=============
*/
gentity_t *G_Find( gentity_t *from, int fieldofs, unsigned short match )
{
	unsigned short s;

	if ( !from )
	{
		from = g_entities;
	}
	else
	{
		from++;
	}

	for ( ; from < &g_entities[level.num_entities]; from++ )
	{
		if ( !from->r.inuse )
		{
			continue;
		}
		s = *( unsigned short * )( (byte *)from + fieldofs );
		if ( !s )
		{
			continue;
		}
		if ( s == match )
		{
			return from;
		}
	}

	return NULL;
}

/*
=============
G_PickTarget

Selects a random entity from among the targets
=============
*/
gentity_t *G_PickTarget( unsigned short targetname )
{
	gentity_t *ent = NULL;
	int num_choices = 0;
	gentity_t *choice[MAXCHOICES];

	if ( !targetname )
	{
		return NULL;
	}

	for ( ;; )
	{
		ent = G_Find( ent, FOFS( targetname ), targetname );

		if ( !ent )
		{
			break;
		}

		choice[num_choices++] = ent;

		if ( num_choices == MAXCHOICES )
		{
			break;
		}
	}

	if ( !num_choices )
	{
		Com_Printf( "G_PickTarget: target %s not found\n", SL_ConvertToString( targetname ) );
		return NULL;
	}

	return choice[G_rand() % num_choices];
}

/*
====================
G_InitGentity
====================
*/
void G_InitGentity( gentity_t *e )
{
	e->nextFree = 0;
	e->r.inuse = qtrue;

	Scr_SetString(&e->classname, scr_const.noclass);

	e->s.number = e - g_entities;
	e->r.ownerNum = ENTITYNUM_NONE;

	e->r.eventType = 0;
	e->r.eventTime = 0;
	e->angleLerpRate = 540.0f;
}

/*
=================
G_PrintEntities
=================
*/
void G_PrintEntities()
{
	int i;
	const char *classname;

	for ( i = 0; i < level.num_entities; i++ )
	{
		if ( g_entities[i].classname )
			classname = SL_ConvertToString(g_entities[i].classname);
		else
			classname = "";

		Com_Printf(
		    "%4i: '%s', origin: %f %f %f\n",
		    i,
		    classname,
		    g_entities[i].r.currentOrigin[0],
		    g_entities[i].r.currentOrigin[1],
		    g_entities[i].r.currentOrigin[2]);
	}
}

/*
=================
G_Spawn

Either finds a free entity, or allocates a new one.

  The slots from 0 to MAX_CLIENTS-1 are always reserved for clients, and will
never be used by anything else.
=================
*/
gentity_t* G_Spawn( void )
{
	gentity_t *e;

	e = level.firstFreeEnt;

	if ( !e )
	{
		if ( level.num_entities == ENTITYNUM_WORLD )
		{
			G_PrintEntities();
			Com_Error(ERR_DROP, "\x15" "G_Spawn: no free entities");
		}

		e = &level.gentities[level.num_entities];

		// open up a new slot
		level.num_entities++;

		// let the server system know that there are more entities
		SV_LocateGameData( level.gentities, level.num_entities, sizeof( gentity_t ),
		                   &level.clients[0].ps, sizeof( level.clients[0] ) );
	}
	else
	{
		level.firstFreeEnt = level.firstFreeEnt->nextFree;

		if ( !level.firstFreeEnt )
		{
			level.lastFreeEnt = NULL;
		}

		e->nextFree = NULL;
		// reuse this slot
	}

	G_InitGentity( e );
	return e;
}

/*
===============
G_FreeEntityRefs
===============
*/
void G_FreeEntityRefs( gentity_t *ed )
{
	gentity_t *other;
	int i;
	TurretInfo *pTurretInfo;
	int entnum;
	actor_t *pActor;
	gclient_t *pClient;

	entnum = ed->s.number;

	for ( i = 0; i < level.num_entities; i++ )
	{
		other = &g_entities[i];

		if ( !other->r.inuse )
		{
			continue;
		}

		pTurretInfo = other->pTurretInfo;

		if ( pTurretInfo )
		{
			if ( pTurretInfo->manualTarget == ed )
			{
				pTurretInfo->manualTarget = NULL;
			}

			if ( pTurretInfo->target == ed )
			{
				pTurretInfo->target = NULL;
			}

			if ( pTurretInfo->detachSentient == ed->sentient )
			{
				pTurretInfo->detachSentient = NULL;
			}
		}

		if ( other->parent == ed )
		{
			other->parent = NULL;
		}

		if ( other->r.ownerNum == entnum )
		{
			other->r.ownerNum = ENTITYNUM_NONE;
		}

		if ( other->s.groundEntityNum == entnum )
		{
			other->s.groundEntityNum = ENTITYNUM_NONE;
		}
	}

	for ( i = 0; i < MAX_ACTORS; i++ )
	{
		pActor = &level.actors[i];

		if ( pActor->inuse && pActor->pPileUpEnt == ed )
		{
			Actor_ClearPileUp(pActor);
		}
	}

	if ( g_entities[0].r.inuse )
	{
		pClient = g_entities[0].client;

		if ( pClient->pLookatEnt == ed )
		{
			pClient->pLookatEnt = NULL;
		}

		if ( pClient->useHoldEntity == entnum )
		{
			pClient->useHoldEntity = ENTITYNUM_NONE;
		}

		if ( pClient->ps.cursorHintEntIndex == entnum )
		{
			pClient->ps.cursorHintEntIndex = ENTITYNUM_NONE;
		}
	}

	G_FreeVehicleRefs(ed);

	for ( i = 0; i < MAX_DROPPED_WEAPONS; i++ )
	{
		if ( level.droppedWeaponCue[i] == ed )
		{
			level.droppedWeaponCue[i] = NULL;
		}
	}
}

void G_EntUnlinkFree( gentity_t *ent )
{
	if ( ent->scripted )
	{
		MT_Free(ent->scripted, sizeof(*ent->scripted));
		ent->scripted = NULL;
	}

	G_EntUnlink(ent);
}

/*
=================
G_FreeEntity

Marks the entity as free
=================
*/
void G_FreeEntity( gentity_t *ed )
{
	int useCount;
	XAnimTree_s *tree;
	actor_t *pActor;

	if ( Path_IsDynamicBlockingEntity(ed) )
	{
		Path_ConnectPathsForEntity(ed);
	}

	G_EntUnlinkFree(ed);

	while ( ed->tagChildren )
	{
		G_EntUnlinkFree(ed->tagChildren);
	}

	SV_UnlinkEntity(ed); // unlink from world

	if ( ed->s.number == level.cachedTagMat.entnum )
	{
		level.cachedTagMat.entnum = ENTITYNUM_NONE;
	}

	tree = SV_DObjGetTree(ed);

	if ( tree )
	{
		XAnimClearTree(tree);
	}

	Com_SafeServerDObjFree(ed->s.number);

	if ( ed->pAnimTree )
	{
		Com_XAnimFreeSmallTree(ed->pAnimTree);
		ed->pAnimTree = NULL;
	}

	if ( ed->actor )
	{
		Actor_Free(ed->actor);
	}

	if ( ed->sentient )
	{
		Sentient_Free(ed->sentient);
	}
	else
	{
		G_FreeEntityRefs(ed);

		for ( pActor = Actor_FirstActor(-1); pActor; pActor = Actor_NextActor(pActor, -1) )
		{
			Actor_DissociateEntity(pActor, ed);
		}
	}

	if ( ed->s.eType == ET_ACTOR_CORPSE )
	{
		ActorCorpse_Free(ed);
	}

	if ( ed->pTurretInfo )
	{
		assert(ed->pTurretInfo->inuse);
		G_FreeTurret(ed);
		assert(ed->pTurretInfo == NULL);
	}

	if ( ed->scr_vehicle )
	{
		G_FreeVehicle(ed);
	}

	assert(ed->r.inuse);
	Scr_FreeEntity(ed);
	assert(ed->classname == 0);
	useCount = ed->s.useCount;

	memset( ed, 0, sizeof( *ed ) );

	if ( ed - level.gentities >= MAX_CLIENTS )
	{
		if ( level.lastFreeEnt )
		{
			level.lastFreeEnt->nextFree = ed;
		}
		else
		{
			level.firstFreeEnt = ed;
		}

		level.lastFreeEnt = ed;
		level.lastFreeEnt->nextFree = NULL;
	}

	ed->s.useCount = useCount + 1;
	assert(!ed->r.inuse);
}

/*
=================
G_FreeEntityDelay
=================
*/
void G_FreeEntityDelay( gentity_t *ed )
{
	assert(g_scr_data.delete_);
	scr_thread_t hThread = Scr_ExecEntThread(ed, g_scr_data.delete_, 0);
	Scr_FreeThread(hThread);
}

/*
=================
G_TempEntity

Spawns an event entity that will be auto-removed
=================
*/
gentity_t *G_TempEntity( const vec3_t origin, int event )
{
	gentity_t *e;
	vec3_t snapped;

	e = G_Spawn();
	e->s.eType = ET_EVENTS + event;

	Scr_SetString(&e->classname, scr_const.tempEntity);
	e->r.eventType = 1;
	e->r.eventTime = level.time;

	VectorCopy( origin, snapped );
	G_SetOrigin( e, snapped );

	// find cluster for PVS
	SV_LinkEntity( e );

	return e;
}

/*
===============
G_AddPredictableEvent

Use for non-pmove events that would also be predicted on the
client side: jumppads and item pickups
Adds an event+parm and twiddles the event counter
===============
*/
void G_AddPredictableEvent( gentity_t *ent, int event, int eventParm )
{
	if ( !ent->client )
	{
		return;
	}
	BG_AddPredictableEventToPlayerstate( event, eventParm, &ent->client->ps );
}

/*
===============
G_AddEvent

Adds an event+parm and twiddles the event counter
===============
*/
void G_AddEvent( gentity_t *ent, int event, int eventParm )
{
//	int		bits;

	assert(event);
	assert(event >= 0 && event < UCHAR_MAX);
	assert(eventParm >= 0 && eventParm < EVENT_PARM_MAX);
	assert(ent->s.eType < ET_EVENTS);

	// Ridah, use the sequential event list
	if ( ent->client )
	{
		// NERVE - SMF - commented in - externalEvents not being handled properly in Wolf right now
		ent->client->ps.events[ent->client->ps.eventSequence & ( MAX_EVENTS - 1 )] = (byte)event;
		ent->client->ps.eventParms[ent->client->ps.eventSequence & ( MAX_EVENTS - 1 )] = (EventParm)eventParm;
		ent->client->ps.eventSequence++;
		// -NERVE - SMF
	}
	else
	{
		// NERVE - SMF - commented in - externalEvents not being handled properly in Wolf right now
		ent->s.events[ent->s.eventSequence & ( MAX_EVENTS - 1 )] = (byte)event;
		ent->s.eventParms[ent->s.eventSequence & ( MAX_EVENTS - 1 )] = (EventParm)eventParm;
		ent->s.eventSequence++;
		// -NERVE - SMF
	}
	ent->r.eventTime = level.time;
}

/*
=================
G_RegisterSoundWait
=================
*/
static void G_RegisterSoundWait( gentity_t *ent, SoundAlias index, unsigned int notifyString, qboolean stoppable )
{
	scr_string_t notifyStringCopy;
	char oldAlias[1024];
	char newAlias[1024];

	notifyStringCopy = 0;
	Scr_SetString(&notifyStringCopy, notifyString);

	if ( ent->snd_wait.notifyString )
	{
		Scr_Notify(ent, ent->snd_wait.notifyString, 0);

		if ( !ent->snd_wait.stoppable || !stoppable )
		{
			SV_GetConfigstring( CS_SOUND_ALIASES + ent->snd_wait.index, oldAlias, sizeof( oldAlias ) );
			SV_GetConfigstring( CS_SOUND_ALIASES + index, newAlias, sizeof( newAlias ) );
			Scr_SetString(&notifyStringCopy, 0);
			Scr_Error(va("issued a second playsound with notification string before the first finished on entity %i classname %s targetname %s location %g %g %g old string %s alias %s at time %i new string %s alias %s at time %i\n",
			             ent->s.number, SL_ConvertToString(ent->classname),
			             ent->targetname ? SL_ConvertToString(ent->targetname) : "<undefined>",
			             ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2],
			             SL_ConvertToString(ent->snd_wait.notifyString), oldAlias, ent->snd_wait.basetime,
			             SL_ConvertToString(notifyStringCopy), newAlias, level.time));
		}
	}

	Scr_SetString(&ent->snd_wait.notifyString, notifyStringCopy);
	Scr_SetString(&notifyStringCopy, 0);

	ent->snd_wait.index = index;
	ent->snd_wait.basetime = level.time;
	ent->snd_wait.duration = -1;
	ent->snd_wait.stoppable = stoppable;
}

/*
=================
G_PlaySoundAliasAtPoint
=================
*/
void G_PlaySoundAliasAtPoint( vec3_t origin, SoundAlias index )
{
	gentity_t *ent;

	if ( index )
	{
		ent = G_TempEntity(origin, EV_SOUND_ALIAS);
		ent->s.eventParm = index;
	}
}

/*
================
G_PlaySoundAliasWithNotify
================
*/
void G_PlaySoundAliasWithNotify( gentity_t *ent, SoundAlias index, unsigned int notifyString, qboolean stoppable, int event, int notifyevent )
{
	if ( !index )
	{
		return;
	}

	if ( !notifyString )
	{
		G_AddEvent(ent, event, index);
	}
	else
	{
		G_AddEvent(ent, notifyevent, index);
		G_RegisterSoundWait(ent, index, notifyString, stoppable);
	}
}

/*
================
G_PlaySoundAlias
================
*/
void G_PlaySoundAlias( gentity_t *ent, SoundAlias index )
{
	G_PlaySoundAliasWithNotify(ent, index, 0, qfalse, EV_SOUND_ALIAS, EV_SOUND_ALIAS);
}

/*
================
G_SetOrigin

Sets the pos trajectory for a fixed position
================
*/
void G_SetOrigin( gentity_t *ent, const vec3_t origin )
{
	VectorCopy( origin, ent->s.pos.trBase );
	ent->s.pos.trType = TR_STATIONARY;
	ent->s.pos.trTime = 0;
	ent->s.pos.trDuration = 0;
	VectorClear( ent->s.pos.trDelta );

	VectorCopy( origin, ent->r.currentOrigin );
}

/*
==============
G_SetAngle
==============
*/
void G_SetAngle( gentity_t *ent, const vec3_t angle )
{
	VectorCopy( angle, ent->s.apos.trBase );
	ent->s.apos.trType = TR_STATIONARY;
	ent->s.apos.trTime = 0;
	ent->s.apos.trDuration = 0;
	VectorClear( ent->s.apos.trDelta );

	VectorCopy( angle, ent->r.currentAngles );
}

/*
====================
G_SetConstString
====================
*/
void G_SetConstString( unsigned short *to, const char *from )
{
	Scr_SetString(to, 0);
	*to = SL_GetString(from, 0);
}


/*
====================
G_GetEntityTypeName
====================
*/
const char *G_GetEntityTypeName( gentity_t *ent )
{
	return entityTypeNames[ent->s.eType];
}

/*
====================
G_srand
====================
*/
void G_srand( unsigned int seed )
{
	holdrand = seed;
}

/*
====================
G_GetRandomSeed
====================
*/
unsigned int G_GetRandomSeed()
{
	return holdrand;
}

/*
====================
G_rand
====================
*/
int G_rand()
{
	holdrand = holdrand * 214013 + 2531011;
	return holdrand >> 17;
}

/*
====================
G_flrand
====================
*/
float G_flrand( float min, float max )
{
	return ((G_rand() * (max - min)) / 32768.0f) + min;
}

/*
====================
G_irand
====================
*/
int G_irand( int min, int max )
{
	return (G_rand() * (max - min) >> 15) + min;
}

/*
====================
G_random
====================
*/
float G_random()
{
	int r = G_rand();

	return ( (float)r ) / 32768.0f;
}

/*
====================
G_crandom
====================
*/
float G_crandom()
{
	return 2.0f * G_random() - 1.0f;
}
