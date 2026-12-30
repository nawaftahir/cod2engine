#include "g_local.h"

struct actor_fields_s;
typedef actor_fields_s actor_fields_t;

typedef void ( *ScriptCallbackActor )( actor_t *pSelf, const actor_fields_t *pField );

struct actor_fields_s
{
	const char *name;
	int ofs;
	fieldtype_t type;
	ScriptCallbackActor setter;
	ScriptCallbackActor getter;
};

static void ActorScr_Clamp_0_1( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_Clamp_0_Positive( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_ReadOnly( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_SetGoalRadius( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_SetGoalHeight( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_SetTime( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_GetTime( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_SetWeapon( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_GetWeapon( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_GetGroundType( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_SetAnimPos( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_SetLastEnemySightPos( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_GetLastEnemySightPos( actor_t *pSelf, const actor_fields_t *pField );
static void ActorScr_GetMoveMode( actor_t *pSelf, const actor_fields_t *pField );

static const actor_fields_t aifield_list = { NULL };
static const actor_fields_t aifield_delete = { NULL };

static const actor_fields_t aifields[] =
{
	{ "accuracy", offsetof( actor_t, accuracy ), F_FLOAT, ActorScr_Clamp_0_Positive, NULL },
	{ "accuracystationarymod", offsetof( actor_t, accuracyStationaryMod ), F_FLOAT, ActorScr_Clamp_0_Positive, NULL },
	{ "lookforward", offsetof( actor_t, vLookForward ), F_VECTOR, ActorScr_ReadOnly, NULL },
	{ "lookright", offsetof( actor_t, vLookRight ), F_VECTOR, ActorScr_ReadOnly, NULL },
	{ "lookup", offsetof( actor_t, vLookUp ), F_VECTOR, ActorScr_ReadOnly, NULL },
	{ "fovcosine", offsetof( actor_t, fovDot ), F_FLOAT, ActorScr_Clamp_0_1, NULL },
	{ "maxsightdistsqrd", offsetof( actor_t, fMaxSightDistSqrd ), F_FLOAT, NULL, NULL },
	{ "followmin", offsetof( actor_t, iFollowMin ), F_INT, NULL, NULL },
	{ "followmax", offsetof( actor_t, iFollowMax ), F_INT, NULL, NULL },
	{ "chainfallback", offsetof( actor_t, chainFallback ), F_SHORT, NULL, NULL },
	{ "interval", offsetof( actor_t, fInterval ), F_FLOAT, NULL, NULL },
	{ "damagetaken", offsetof( actor_t, iDamageTaken ), F_INT, ActorScr_ReadOnly, NULL },
	{ "damagedir", offsetof( actor_t, damageDir ), F_VECTOR, ActorScr_ReadOnly, NULL },
	{ "damageyaw", offsetof( actor_t, iDamageYaw ), F_INT, ActorScr_ReadOnly, NULL },
	{ "damagelocation", offsetof( actor_t, damageHitLoc ), F_STRING, ActorScr_ReadOnly, NULL },
	{ "damageweapon", offsetof( actor_t, damageWeapon ), F_STRING, ActorScr_ReadOnly, NULL },
	{ "proneok", offsetof( actor_t, bProneOK ), F_INT, ActorScr_ReadOnly, NULL },
	{ "walkdist", offsetof( actor_t, fWalkDist ), F_FLOAT, NULL, NULL },
	{ "desiredangle", offsetof( actor_t, fDesiredBodyYaw ), F_FLOAT, ActorScr_ReadOnly, NULL },
	{ "pacifist", offsetof( actor_t, bPacifist ), F_INT, NULL, NULL },
	{ "pacifistwait", offsetof( actor_t, iPacifistWait ), F_INT, ActorScr_SetTime, ActorScr_GetTime },
	{ "suppressionwait", offsetof( actor_t, iSuppressionWait ), F_INT, ActorScr_SetTime, ActorScr_GetTime },
	{ "name", offsetof( actor_t, properName ), F_STRING, NULL, NULL },
	{ "weapon", offsetof( actor_t, weaponName ), F_STRING, NULL, NULL },
	{ "dontavoidplayer", offsetof( actor_t, bDontAvoidPlayer ), F_INT, NULL, NULL },
	{ "grenadeawareness", offsetof( actor_t, grenadeAwareness ), F_FLOAT, ActorScr_Clamp_0_1, NULL },
	{ "grenade", offsetof( actor_t, pGrenade ), F_ENTITY, ActorScr_ReadOnly, NULL },
	{ "grenadeweapon", offsetof( actor_t, iGrenadeWeaponIndex ), F_INT, ActorScr_SetWeapon, ActorScr_GetWeapon },
	{ "grenadeammo", offsetof( actor_t, iGrenadeAmmo ), F_INT, NULL, NULL },
	{ "favoriteenemy", offsetof( actor_t, pFavoriteEnemy ), F_SENTIENT, NULL, NULL },
	{ "allowdeath", offsetof( actor_t, bAllowDeath ), F_INT, NULL, NULL },
	{ "useable", offsetof( actor_t, useable ), F_BYTE, NULL, NULL },
	{ "dropweapon", offsetof( actor_t, bDropWeapon ), F_INT, NULL, NULL },
	{ "drawoncompass", offsetof( actor_t, bDrawOnCompass ), F_INT, NULL, NULL },
	{ "scriptstate", offsetof( actor_t, scriptState ), F_STRING, ActorScr_ReadOnly, NULL },
	{ "lastscriptstate", offsetof( actor_t, lastScriptState ), F_STRING, ActorScr_ReadOnly, NULL },
	{ "statechangereason", offsetof( actor_t, stateChangeReason ), F_STRING, ActorScr_ReadOnly, NULL },
	{ "groundtype", offsetof( actor_t, Physics.iSurfaceType ), F_STRING, ActorScr_ReadOnly, ActorScr_GetGroundType },
	{ "anim_pose", offsetof( actor_t, anim_pose ), F_STRING, ActorScr_SetAnimPos, NULL },
	{ "goalradius", offsetof( actor_t, scriptGoal.radius ), F_FLOAT, ActorScr_SetGoalRadius, NULL },
	{ "goalheight", offsetof( actor_t, scriptGoal.height ), F_FLOAT, ActorScr_SetGoalHeight, NULL },
	{ "lastenemysightpos", offsetof( actor_t, lastEnemySightPos ), F_VECTOR, ActorScr_SetLastEnemySightPos, ActorScr_GetLastEnemySightPos },
	{ "pathenemylookahead", offsetof( actor_t, pathEnemyLookahead ), F_FLOAT, NULL, NULL },
	{ "pathenemyfightdist", offsetof( actor_t, pathEnemyFightDist ), F_FLOAT, NULL, NULL },
	{ "chainnode", offsetof( actor_t, pDesiredChainPos ), F_PATHNODE, ActorScr_ReadOnly, NULL },
	{ "movemode", offsetof( actor_t, moveMode ), F_STRING, ActorScr_ReadOnly, ActorScr_GetMoveMode },
	{ "keepclaimednode", offsetof( actor_t, keepClaimedNode ), F_BYTE, NULL, NULL },
	{ "keepclaimednodeingoal", offsetof( actor_t, keepClaimedNodeInGoal ), F_BYTE, NULL, NULL },
	{ "badplaceawareness", offsetof( actor_t, badPlaceAwareness ), F_FLOAT, ActorScr_Clamp_0_1, NULL },
	{ "goodshootpos", offsetof( actor_t, goodShootPos ), F_VECTOR, NULL, NULL },
	{ "goodshootposvalid", offsetof( actor_t, goodShootPosValid ), F_INT, NULL, NULL },
	{ NULL, 0, F_INT, NULL, NULL }
};

static const actor_fields_t sentientfields[] =
{
	{ "threatbias", offsetof( sentient_t, iThreatBias ), F_INT, NULL, NULL },
	{ "node", offsetof( sentient_t, pClaimedNode ), F_PATHNODE, ActorScr_ReadOnly, NULL },
	{ "enemy", offsetof( sentient_t, enemy ), F_SENTIENT, ActorScr_ReadOnly, NULL },
	{ "ignoreme", offsetof( sentient_t, bIgnoreMe ), F_BYTE, NULL, NULL },
	{ NULL, 0, F_INT, NULL, NULL }
};

static const actor_fields_t entfields[] =
{
	{ "health", offsetof( gentity_t, health ), F_INT, NULL, NULL },
	{ "maxhealth", offsetof( gentity_t, maxHealth ), F_INT, NULL, NULL },
	{ "targetname", offsetof( gentity_t, targetname ), F_STRING, NULL, NULL },
	{ "classname", offsetof( gentity_t, classname ), F_STRING, ActorScr_ReadOnly, NULL },
	{ "spawnflags", offsetof( gentity_t, spawnflags ), F_INT, NULL, NULL },
	{ "model", offsetof( gentity_t, model ), F_MODEL, ActorScr_ReadOnly, NULL },
	{ "takedamage", offsetof( gentity_t, takedamage ), F_INT, NULL, NULL },
	{ NULL, 0, F_INT, NULL, NULL }
};

static byte *BaseForFields( actor_t *actor, const actor_fields_t *fields )
{
	if ( fields == aifields )
	{
		return (byte *)actor;
	}

	if ( fields == sentientfields )
	{
		return (byte *)actor->sentient;
	}

	if ( fields == entfields )
	{
		return (byte *)actor->ent;
	}

	Com_Error( ERR_DROP, "\x15" "BaseForFields: invalid fields[]" );
	return NULL;
}

static const actor_fields_t *FindFieldForName( const actor_fields_t *fields, const char *pszFieldName )
{
	for ( int i = 0; fields[i].name; i++ )
	{
		if ( !I_stricmp( pszFieldName, fields[i].name ) )
		{
			return &fields[i];
		}
	}

	return NULL;
}

static void ActorScr_Clamp_0_1( actor_t *pSelf, const actor_fields_t *pField )
{
	float fValue;

	fValue = Scr_GetFloat( 0 );

	if ( fValue > 1.0f )
	{
		Scr_Error( va( "actor field %s clamped from %g to 1\n", pField->name, fValue ) );
		fValue = 1.0f;
	}
	else if ( fValue < 0.0f )
	{
		Scr_Error( va( "actor field %s clamped from %g to 0\n", pField->name, fValue ) );
		fValue = 0.0f;
	}

	*(float *)( (byte *)pSelf + pField->ofs ) = fValue;
}

static void ActorScr_Clamp_0_Positive( actor_t *pSelf, const actor_fields_t *pField )
{
	float value;

	value = Scr_GetFloat( 0 );

	if ( value < 0.0f )
	{
		Scr_Error( va( "actor field %s clamped from %g to 0\n", pField->name, value ) );
		value = 0.0f;
	}

	*(float *)( (byte *)pSelf + pField->ofs ) = value;
}

static void ActorScr_ReadOnly( actor_t *pSelf, const actor_fields_t *pField )
{
	Scr_Error( va( "actor field %s is read-only", pField->name ) );
}

static void ActorScr_SetGoalRadius( actor_t *pSelf, const actor_fields_t *pField )
{
	float radius;

	radius = Scr_GetFloat( 0 );

	if ( radius < 0.0f )
	{
		Scr_ParamError( 0, "radius must be >= 0" );
	}

	Actor_SetGoalRadius( &pSelf->scriptGoal, radius );
}

static void ActorScr_SetGoalHeight( actor_t *pSelf, const actor_fields_t *pField )
{
	Actor_SetGoalHeight( &pSelf->scriptGoal, Scr_GetFloat( 0 ) );
}

static void ActorScr_SetTime( actor_t *pSelf, const actor_fields_t *pField )
{
	*(int *)( (byte *)pSelf + pField->ofs ) = I_fround( Scr_GetFloat( 0 ) * 1000.0f );
}

static void ActorScr_GetTime( actor_t *pSelf, const actor_fields_t *pField )
{
	Scr_AddFloat( *(int *)( (byte *)pSelf + pField->ofs ) * 0.001f );
}

static void ActorScr_SetWeapon( actor_t *pSelf, const actor_fields_t *pField )
{
	const char *weapName;
	int weapIndex;

	weapName = Scr_GetString( 0 );
	weapIndex = G_GetWeaponIndexForName( weapName );

	if ( !weapIndex )
	{
		Scr_ParamError( 0, va( "Can't find weapon [%s].  It probably needs to be precached.", weapName ) );
	}

	*(int *)( (byte *)pSelf + pField->ofs ) = G_GetWeaponIndexForName( Scr_GetString( 0 ) );
}

static void ActorScr_GetWeapon( actor_t *pSelf, const actor_fields_t *pField )
{
	WeaponDef *weapDef;

	weapDef = BG_GetWeaponDef( *(int *)( (byte *)pSelf + pField->ofs ) );

	if ( weapDef )
	{
		Scr_AddString( weapDef->szInternalName );
	}
}

static void ActorScr_GetGroundType( actor_t *pSelf, const actor_fields_t *pField )
{
	if ( pSelf->Physics.iSurfaceType )
	{
		Scr_AddString( Com_SurfaceTypeToName( pSelf->Physics.iSurfaceType ) );
	}
}

static void ActorScr_SetAnimPos( actor_t *pSelf, const actor_fields_t *pField )
{
	unsigned int anim_pose;
	qboolean bGoalProne;

	anim_pose = Scr_GetConstString( 0 );
	bGoalProne = BG_ActorGoalIsProne( &pSelf->ProneInfo );

	if ( ( anim_pose == scr_const.prone ) == bGoalProne )
	{
		Scr_SetString( &pSelf->anim_pose, anim_pose );
	}
	else
	{
		Scr_ErrorWithDialogMessage( va( "entnum %d is attempting to change anim_pose from \"%s\" to \"%s\" but %s was not called",
			pSelf->ent->s.number, SL_ConvertToString( pSelf->anim_pose ), SL_ConvertToString( anim_pose ),
			bGoalProne ? "ExitProne" : "EnterProne" ), "" );
	}
}

static void ActorScr_SetLastEnemySightPos( actor_t *pSelf, const actor_fields_t *pField )
{
	if ( !Scr_GetType( 0 ) )
	{
		pSelf->lastEnemySightPosValid = false;
	}
	else
	{
		Scr_GetVector( 0, pSelf->lastEnemySightPos );
		pSelf->lastEnemySightPosValid = true;
	}
}

static void ActorScr_GetLastEnemySightPos( actor_t *pSelf, const actor_fields_t *pField )
{
	if ( pSelf->lastEnemySightPosValid )
	{
		Scr_AddVector( pSelf->lastEnemySightPos );
	}
}

static void ActorScr_GetMoveMode( actor_t *pSelf, const actor_fields_t *pField )
{
	switch ( pSelf->moveMode )
	{
	case 0:
		Scr_AddConstString( scr_const.stop );
		break;

	case 1:
		Scr_AddConstString( scr_const.stop_soon );
		break;

	case 2:
		Scr_AddConstString( scr_const.walk );
		break;

	case 3:
		Scr_AddConstString( scr_const.run );
		break;
	}
}

static void PrintFieldUsage( const actor_fields_t *fields )
{
	const char *pszType;

	for ( int i = 0; fields[i].name; i++ )
	{
		switch ( fields[i].type )
		{
		case F_INT:
			pszType = "int";
			break;

		case F_SHORT:
			pszType = "short";
			break;

		case F_BYTE:
			pszType = "byte";
			break;

		case F_FLOAT:
			pszType = "float";
			break;

		case F_VECTOR:
			pszType = "vector";
			break;

		case F_ENTITY:
			pszType = "entnum";
			break;

		case F_ACTOR:
			pszType = "actor";
			break;

		case F_SENTIENT:
			pszType = "sentient";
			break;

		case F_CLIENT:
			pszType = "clientnum";
			break;

		case F_PATHNODE:
			pszType = "pathnode";
			break;

		case F_STRING:
		case F_MODEL:
			pszType = "string";
			break;

		case F_ACTORGROUP:
			pszType = "actorgroup";
			break;

		default:
			continue;
		}

		Com_Printf( "^5  %-20s: %s\n", fields[i].name, pszType );
	}
}

static void Cmd_AI_PrintUsage()
{
	Com_Printf( "^5USAGE: ai (!)target field (value), or ai (!) target [list/delete]\n" );
	Com_Printf( "^5target can be an entity number, a targetname, an entity classname,\n    'all', 'axis', 'allies', or 'neutral'\n" );
	Com_Printf( "^5if ! immediately precedes target, it uses AI that don't match target\n" );
	Com_Printf( "^5field can be one of:\n" );
	PrintFieldUsage( aifields );
	PrintFieldUsage( sentientfields );
	PrintFieldUsage( entfields );
}

static void Cmd_AI_DisplayInfo( actor_t *actor )
{
	Com_Printf( "ent %i (%-7s) %-24s", actor->ent->s.number, Sentient_NameForTeam( actor->sentient->eTeam ),
		SL_ConvertToString( actor->ent->classname ) );

	if ( actor->ent->targetname )
	{
		Com_Printf( " targetname %s", SL_ConvertToString( actor->ent->targetname ) );
	}

	Com_Printf( "\n" );
}

static void Cmd_AI_Delete( actor_t *actor )
{
	G_FreeEntityDelay( actor->ent );
}

static void Cmd_AI_DisplayValue( actor_t *pSelf, byte *pBase, const actor_fields_t *pField )
{
	scr_string_t str;
	pathnode_t *pNode;
	int entnum;
	int selfEntNum;

	selfEntNum = pSelf->ent->s.number;

	if ( pField->getter == ActorScr_GetTime )
	{
		Com_Printf( "ent %i: %s = %g\n", selfEntNum, pField->name, *(int *)( pBase + pField->ofs ) * 0.001f );
		return;
	}

	switch ( pField->type )
	{
	case F_INT:
		Com_Printf( "ent %i: %s = %i\n", selfEntNum, pField->name, *(int *)( pBase + pField->ofs ) );
		break;

	case F_SHORT:
		Com_Printf( "ent %i: %s = %i\n", selfEntNum, pField->name, *(short *)( pBase + pField->ofs ) );
		break;

	case F_BYTE:
		Com_Printf( "ent %i: %s = %i\n", selfEntNum, pField->name, *( pBase + pField->ofs ) );
		break;

	case F_FLOAT:
		Com_Printf( "ent %i: %s = %g\n", selfEntNum, pField->name, *(float *)( pBase + pField->ofs ) );
		break;

	case F_STRING:
		str = *(scr_string_t *)( pBase + pField->ofs );
		Com_Printf( "ent %i: %s = %s\n", selfEntNum, pField->name, str ? SL_ConvertToString( str ) : "<undefined>" );
		break;

	case F_VECTOR:
		Com_Printf( "ent %i: %s = %g %g %g\n", selfEntNum, pField->name, ( (float *)( pBase + pField->ofs ) )[0],
			( (float *)( pBase + pField->ofs ) )[1], ( (float *)( pBase + pField->ofs ) )[2] );
		break;

	case F_ENTITY:
		if ( !*(gentity_t **)( pBase + pField->ofs ) )
		{
			Com_Printf( "ent %i: %s = (null)\n", selfEntNum, pField->name );
		}
		else
		{
			entnum = *(gentity_t **)( pBase + pField->ofs ) - level.gentities;
			str = level.gentities[entnum].targetname;
			Com_Printf( "ent %i: %s = %i (targetname %s)\n", selfEntNum, pField->name, entnum,
				str ? SL_ConvertToString( str ) : "<undefined>" );
		}
		break;

	case F_ACTOR:
		if ( !*(actor_t **)( pBase + pField->ofs ) )
		{
			Com_Printf( "ent %i: %s = (null)\n", selfEntNum, pField->name );
		}
		else
		{
			entnum = ( *(actor_t **)( pBase + pField->ofs ) )->ent->s.number;
			str = level.gentities[entnum].targetname;
			Com_Printf( "ent %i: %s = %i (targetname %s)\n", selfEntNum, pField->name, entnum,
				str ? SL_ConvertToString( str ) : "<undefined>" );
		}
		break;

	case F_SENTIENT:
		if ( !*(sentient_t **)( pBase + pField->ofs ) )
		{
			Com_Printf( "ent %i: %s = (null)\n", selfEntNum, pField->name );
		}
		else
		{
			entnum = ( *(sentient_t **)( pBase + pField->ofs ) )->ent->s.number;
			str = level.gentities[entnum].targetname;
			Com_Printf( "ent %i: %s = %i (targetname %s)\n", selfEntNum, pField->name, entnum,
				str ? SL_ConvertToString( str ) : "<undefined>" );
		}
		break;

	case F_CLIENT:
		Com_Printf( "ent %i: %s = client %i\n", selfEntNum, pField->name,
			*(gclient_t **)( pBase + pField->ofs ) - level.clients );
		break;

	case F_PATHNODE:
		pNode = *(pathnode_t **)( pBase + pField->ofs );

		if ( pNode )
		{
			Com_Printf( "ent %i: %s = node %i\n", selfEntNum, pField->name, Path_ConvertNodeToIndex( pNode ) );
		}
		else
		{
			Com_Printf( "ent %i: %s = (null)\n", selfEntNum, pField->name );
		}
		break;

	case F_MODEL:
		Com_Printf( "ent %i: %s = %s\n", selfEntNum, pField->name, G_ModelName( *( pBase + pField->ofs ) ) );
		break;

	case F_ACTORGROUP:
		break;
	}
}

static void Cmd_AI_SetValue( actor_t *pSelf, int argc, byte *pBase, const actor_fields_t *pField )
{
	int i;
	char arg[256];
	vec3_t v;

	if ( pField->setter == ActorScr_ReadOnly )
	{
		Com_Printf( "^1%s is read-only\n", pField->name );
		return;
	}

	if ( pField->setter == ActorScr_SetTime )
	{
		if ( argc != 4 )
		{
			Cmd_AI_PrintUsage();
			return;
		}

		SV_Cmd_ArgvBuffer( 3, arg, sizeof( arg ) );
		*(int *)( pBase + pField->ofs ) = I_fround( (float)atof( arg ) * 1000.0f );
		return;
	}

	// the original compares the getter here
	if ( pField->getter == ActorScr_SetGoalRadius )
	{
		if ( argc != 4 )
		{
			Cmd_AI_PrintUsage();
			return;
		}

		SV_Cmd_ArgvBuffer( 3, arg, sizeof( arg ) );
		Actor_SetGoalRadius( &pSelf->scriptGoal, (float)atof( arg ) );
		return;
	}

	switch ( pField->type )
	{
	case F_INT:
		if ( argc != 4 )
		{
			Cmd_AI_PrintUsage();
			return;
		}

		SV_Cmd_ArgvBuffer( 3, arg, sizeof( arg ) );
		*(int *)( pBase + pField->ofs ) = atoi( arg );
		break;

	case F_SHORT:
		if ( argc != 4 )
		{
			Cmd_AI_PrintUsage();
			return;
		}

		SV_Cmd_ArgvBuffer( 3, arg, sizeof( arg ) );
		*(short *)( pBase + pField->ofs ) = atoi( arg );
		break;

	case F_BYTE:
		if ( argc != 4 )
		{
			Cmd_AI_PrintUsage();
			return;
		}

		SV_Cmd_ArgvBuffer( 3, arg, sizeof( arg ) );
		*( pBase + pField->ofs ) = atoi( arg );
		break;

	case F_FLOAT:
		if ( argc != 4 )
		{
			Cmd_AI_PrintUsage();
			return;
		}

		SV_Cmd_ArgvBuffer( 3, arg, sizeof( arg ) );
		*(float *)( pBase + pField->ofs ) = atof( arg );
		break;

	case F_VECTOR:
		if ( argc != 6 )
		{
			Cmd_AI_PrintUsage();
			return;
		}

		for ( i = 0; i < 3; i++ )
		{
			SV_Cmd_ArgvBuffer( i + 3, arg, sizeof( arg ) );
			v[i] = atof( arg );
			( (float *)( pBase + pField->ofs ) )[i] = v[i];
		}
		break;

	case F_STRING:
	case F_ENTITY:
	case F_ACTOR:
	case F_SENTIENT:
	case F_CLIENT:
	case F_PATHNODE:
	case F_MODEL:
	case F_ACTORGROUP:
		Com_Printf( "cannot set from console\n" );
		break;
	}
}

static void Cmd_AI_Dispatch( int argc, actor_t *pSelf, const actor_fields_t *fields, const actor_fields_t *pField )
{
	if ( pField == &aifield_list )
	{
		Cmd_AI_DisplayInfo( pSelf );
	}
	else if ( pField == &aifield_delete )
	{
		Cmd_AI_Delete( pSelf );
	}
	else if ( argc == 3 )
	{
		Cmd_AI_DisplayValue( pSelf, BaseForFields( pSelf, fields ), pField );
	}
	else
	{
		Cmd_AI_SetValue( pSelf, argc, BaseForFields( pSelf, fields ), pField );
	}
}

static void Cmd_AI_EntityNumber( int argc, const char *pszEntity, const actor_fields_t *fields, const actor_fields_t *pField, qboolean bInvertSelection )
{
	int entnum;
	actor_t *actor;

	entnum = atoi( pszEntity );

	if ( bInvertSelection )
	{
		for ( actor = Actor_FirstActor( -1 ); actor; actor = Actor_NextActor( actor, -1 ) )
		{
			if ( actor->ent->s.number != entnum )
			{
				Cmd_AI_Dispatch( argc, actor, fields, pField );
			}
		}

		return;
	}

	if ( entnum < 0 || entnum >= MAX_GENTITIES )
	{
		Cmd_AI_PrintUsage();
		Com_Printf( "^1%i is not a valid entity number\n", entnum );
		return;
	}

	actor = level.gentities[entnum].actor;

	if ( !actor )
	{
		Cmd_AI_PrintUsage();
		Com_Printf( "^1entity number %i is not an actor\n", entnum );
		return;
	}

	Cmd_AI_Dispatch( argc, actor, fields, pField );
}

static void Cmd_AI_Team( int argc, int iTeamFlags, qboolean bInvertSelection, const actor_fields_t *fields, const actor_fields_t *pField )
{
	actor_t *actor;

	if ( bInvertSelection )
	{
		iTeamFlags = ~iTeamFlags;
	}

	for ( actor = Actor_FirstActor( iTeamFlags ); actor; actor = Actor_NextActor( actor, iTeamFlags ) )
	{
		Cmd_AI_Dispatch( argc, actor, fields, pField );
	}
}

static void Cmd_AI_Name( int argc, const char *pszName, const actor_fields_t *fields, const actor_fields_t *pField, qboolean bInvertSelection )
{
	int offset;
	scr_string_t name;
	actor_t *actor;

	if ( !strnicmp( pszName, "actor_", 6 ) )
	{
		offset = offsetof( gentity_t, classname );
	}
	else
	{
		offset = offsetof( gentity_t, targetname );
	}

	name = SL_GetString( pszName, 0 );

	for ( actor = Actor_FirstActor( -1 ); actor; actor = Actor_NextActor( actor, -1 ) )
	{
		if ( ( *(scr_string_t *)( (byte *)actor->ent + offset ) == name ) == !bInvertSelection )
		{
			Cmd_AI_Dispatch( argc, actor, fields, pField );
		}
	}

	Scr_SetString( &name, 0 );
}

void Cmd_AI_f()
{
	int argc;
	char *pszEntity;
	char szEntity[256];
	char szField[256];
	const actor_fields_t *fields;
	const actor_fields_t *pField;
	qboolean bInvertSelection;

	bInvertSelection = qfalse;
	argc = SV_Cmd_Argc();

	if ( argc < 3 )
	{
		Cmd_AI_PrintUsage();
		return;
	}

	SV_Cmd_ArgvBuffer( 2, szField, sizeof( szField ) );

	if ( !I_stricmp( szField, "list" ) )
	{
		pField = &aifield_list;
		fields = NULL;
	}
	else if ( !I_stricmp( szField, "delete" ) )
	{
		pField = &aifield_delete;
		fields = NULL;
	}
	else
	{
		fields = aifields;
		pField = FindFieldForName( fields, szField );

		if ( !pField )
		{
			fields = sentientfields;
			pField = FindFieldForName( fields, szField );
		}

		if ( !pField )
		{
			fields = entfields;
			pField = FindFieldForName( fields, szField );
		}

		if ( !pField )
		{
			Cmd_AI_PrintUsage();
			Com_Printf( "^1%s is not an actor or entity field\n", szField );
			return;
		}
	}

	SV_Cmd_ArgvBuffer( 1, szEntity, sizeof( szEntity ) );
	pszEntity = szEntity;

	if ( *pszEntity == '!' )
	{
		bInvertSelection = qtrue;
		pszEntity++;
	}

	if ( isdigit( *pszEntity ) )
	{
		Cmd_AI_EntityNumber( argc, pszEntity, fields, pField, bInvertSelection );
	}
	else if ( !I_stricmp( pszEntity, "all" ) )
	{
		Cmd_AI_Team( argc, -1, bInvertSelection, fields, pField );
	}
	else if ( !I_stricmp( pszEntity, "axis" ) )
	{
		Cmd_AI_Team( argc, 1 << TEAM_AXIS, bInvertSelection, fields, pField );
	}
	else if ( !I_stricmp( pszEntity, "allies" ) )
	{
		Cmd_AI_Team( argc, 1 << TEAM_ALLIES, bInvertSelection, fields, pField );
	}
	else if ( !I_stricmp( pszEntity, "neutral" ) )
	{
		Cmd_AI_Team( argc, 1 << TEAM_NEUTRAL, bInvertSelection, fields, pField );
	}
	else
	{
		Cmd_AI_Name( argc, pszEntity, fields, pField, bInvertSelection );
	}
}

void GScr_AddFieldsForActor()
{
	for ( const actor_fields_t *f = aifields; f->name; f++ )
	{
		Scr_AddClassField( CLASS_NUM_ENTITY, f->name, (unsigned short)( ( f - aifields ) | 0x8000 ) );
	}
}

void Scr_SetActorField( actor_t *actor, int offset )
{
	const actor_fields_t *f;

	f = &aifields[offset];

	if ( f->setter )
	{
		f->setter( actor, f );
	}
	else
	{
		Scr_SetGenericField( (byte *)actor, f->type, f->ofs );
	}
}

void Scr_GetActorField( actor_t *actor, int offset )
{
	const actor_fields_t *f;

	f = &aifields[offset];

	if ( f->getter )
	{
		f->getter( actor, f );
	}
	else
	{
		Scr_GetGenericField( (byte *)actor, f->type, f->ofs );
	}
}
