#include "g_local.h"
#include "savememory.h"
#include "savedevice.h"
#include "../universal/memfile.h"

extern int Com_RealTime( qtime_t *qtime );

#define SAVE_COMMIT_FORCE 2
#define SAVE_COMMIT_TO_DISK 6
#define SAVE_PLACEHOLDER 0x12345678

struct saveField_t
{
	int ofs;
	saveFieldtype_t type;
};

struct ignoreField_t
{
	int ofs;
	int len;
};

struct PersistentDataGlob
{
	byte *buffer;
	int size;
};

static ALIGNED(128) gclient_t tempClient;
static ALIGNED(128) byte clientBuf[2 * sizeof( gclient_t )];
static char g_pendingLoadName[64];
static PersistentDataGlob persistentDataGlob = { 0 };

#define ENTFIELD( x ) offsetof( gentity_t, x )
#define CLFIELD( x ) offsetof( gclient_t, x )
#define ACTORFIELD( x ) offsetof( actor_t, x )
#define SENTFIELD( x ) offsetof( sentient_t, x )
#define VEHFIELD( x ) offsetof( scr_vehicle_t, x )

static const saveField_t gentityFields[] =
{
	{ ENTFIELD( client ), SF_CLIENT },
	{ ENTFIELD( actor ), SF_ACTOR },
	{ ENTFIELD( sentient ), SF_SENTIENT },
	{ ENTFIELD( scr_vehicle ), SF_VEHICLE },
	{ ENTFIELD( pTurretInfo ), SF_TURRETINFO },
	{ ENTFIELD( classname ), SF_STRING },
	{ ENTFIELD( model ), SF_MODELBYTE },
	{ ENTFIELD( parent ), SF_ENTITY },
	{ ENTFIELD( target ), SF_STRING },
	{ ENTFIELD( targetname ), SF_STRING },
	{ ENTFIELD( chain ), SF_ENTITY },
	{ ENTFIELD( activator ), SF_ENTITY },
	{ ENTFIELD( script_linkName ), SF_STRING },
	{ ENTFIELD( script_noteworthy ), SF_STRING },
	{ ENTFIELD( attachModelNames[0] ), SF_MODELBYTE },
	{ ENTFIELD( attachModelNames[1] ), SF_MODELBYTE },
	{ ENTFIELD( attachModelNames[2] ), SF_MODELBYTE },
	{ ENTFIELD( attachModelNames[3] ), SF_MODELBYTE },
	{ ENTFIELD( attachModelNames[4] ), SF_MODELBYTE },
	{ ENTFIELD( attachModelNames[5] ), SF_MODELBYTE },
	{ ENTFIELD( attachModelNames[6] ), SF_MODELBYTE },
	{ ENTFIELD( attachTagNames[0] ), SF_STRING },
	{ ENTFIELD( attachTagNames[1] ), SF_STRING },
	{ ENTFIELD( attachTagNames[2] ), SF_STRING },
	{ ENTFIELD( attachTagNames[3] ), SF_STRING },
	{ ENTFIELD( attachTagNames[4] ), SF_STRING },
	{ ENTFIELD( attachTagNames[5] ), SF_STRING },
	{ ENTFIELD( attachTagNames[6] ), SF_STRING },
	{ ENTFIELD( pAnimTree ), SF_ANIMTREE },
	{ ENTFIELD( tagInfo ), SF_TYPE_TAG_INFO },
	{ ENTFIELD( scripted ), SF_TYPE_SCRIPTED },
	{ ENTFIELD( tagChildren ), SF_ENTITY },
	{ ENTFIELD( snd_wait.notifyString ), SF_STRING },
	{ ENTFIELD( lookAtText0 ), SF_STRING },
	{ ENTFIELD( lookAtText1 ), SF_STRING },
	{ 0, SF_NONE }
};

static const saveField_t gclientFields[] =
{
	{ CLFIELD( pHitHitEnt ), SF_ENTITY },
	{ CLFIELD( pLookatEnt ), SF_ENTITY },
	{ CLFIELD( ps.viewmodelIndex ), SF_MODELINT },
	{ 0, SF_NONE }
};

#define SENTIENTINFO( i ) { ACTORFIELD( sentientInfo[i].pLastKnownNode ), SF_PATHNODE }

static const saveField_t actorFields[] =
{
	{ ACTORFIELD( ent ), SF_ENTITY },
	{ ACTORFIELD( sentient ), SF_SENTIENT },
	{ ACTORFIELD( AnimScriptHandle ), SF_THREAD },
	{ ACTORFIELD( AnimScriptSpecific.name ), SF_STRING },
	{ ACTORFIELD( pAnimScriptFunc ), SF_ANIMSCRIPT },
	{ ACTORFIELD( pAttackScriptFunc ), SF_ANIMSCRIPT },
	{ ACTORFIELD( pPotentialReacquireNode[0] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[1] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[2] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[3] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[4] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[5] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[6] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[7] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[8] ), SF_PATHNODE },
	{ ACTORFIELD( pPotentialReacquireNode[9] ), SF_PATHNODE },
	SENTIENTINFO( 0 ),
	SENTIENTINFO( 1 ),
	SENTIENTINFO( 2 ),
	SENTIENTINFO( 3 ),
	SENTIENTINFO( 4 ),
	SENTIENTINFO( 5 ),
	SENTIENTINFO( 6 ),
	SENTIENTINFO( 7 ),
	SENTIENTINFO( 8 ),
	SENTIENTINFO( 9 ),
	SENTIENTINFO( 10 ),
	SENTIENTINFO( 11 ),
	SENTIENTINFO( 12 ),
	SENTIENTINFO( 13 ),
	SENTIENTINFO( 14 ),
	SENTIENTINFO( 15 ),
	SENTIENTINFO( 16 ),
	SENTIENTINFO( 17 ),
	SENTIENTINFO( 18 ),
	SENTIENTINFO( 19 ),
	SENTIENTINFO( 20 ),
	SENTIENTINFO( 21 ),
	SENTIENTINFO( 22 ),
	SENTIENTINFO( 23 ),
	SENTIENTINFO( 24 ),
	SENTIENTINFO( 25 ),
	SENTIENTINFO( 26 ),
	SENTIENTINFO( 27 ),
	SENTIENTINFO( 28 ),
	SENTIENTINFO( 29 ),
	SENTIENTINFO( 30 ),
	SENTIENTINFO( 31 ),
	SENTIENTINFO( 32 ),
	{ ACTORFIELD( Suppressant[0].pSuppressor ), SF_SENTIENT },
	{ ACTORFIELD( Suppressant[1].pSuppressor ), SF_SENTIENT },
	{ ACTORFIELD( Suppressant[2].pSuppressor ), SF_SENTIENT },
	{ ACTORFIELD( Suppressant[3].pSuppressor ), SF_SENTIENT },
	{ ACTORFIELD( critSectName ), SF_STRING },
	{ ACTORFIELD( damageHitLoc ), SF_STRING },
	{ ACTORFIELD( damageWeapon ), SF_STRING },
	{ ACTORFIELD( properName ), SF_STRING },
	{ ACTORFIELD( weaponName ), SF_STRING },
	{ ACTORFIELD( pFavoriteEnemy ), SF_SENTIENT },
	{ ACTORFIELD( pGrenade ), SF_ENTITY },
	{ ACTORFIELD( GrenadeTossMethod ), SF_STRING },
	{ ACTORFIELD( pTurret ), SF_ENTITY },
	{ ACTORFIELD( scriptState ), SF_STRING },
	{ ACTORFIELD( lastScriptState ), SF_STRING },
	{ ACTORFIELD( stateChangeReason ), SF_STRING },
	{ ACTORFIELD( pCloseEnt ), SF_ENTITY },
	{ ACTORFIELD( pPileUpActor ), SF_ACTOR },
	{ ACTORFIELD( pPileUpEnt ), SF_ENTITY },
	{ ACTORFIELD( anim_pose ), SF_STRING },
	{ ACTORFIELD( codeGoal.volume ), SF_ENTITY },
	{ ACTORFIELD( scriptGoalEnt ), SF_ENTITY },
	{ ACTORFIELD( scriptGoal.volume ), SF_ENTITY },
	{ ACTORFIELD( pDesiredChainPos ), SF_PATHNODE },
	{ 0, SF_NONE }
};

static const saveField_t sentientFields[] =
{
	{ SENTFIELD( ent ), SF_ENTITY },
	{ SENTFIELD( enemy ), SF_SENTIENT },
	{ SENTFIELD( pClaimedNode ), SF_PATHNODE },
	{ SENTFIELD( pActualChainPos ), SF_PATHNODE },
	{ SENTFIELD( pNearestNode ), SF_PATHNODE },
	{ SENTFIELD( attacker ), SF_ENTITY },
	{ 0, SF_NONE }
};

static const saveField_t pathnodeFields[] =
{
	{ offsetof( pathnode_dynamic_t, pOwner ), SF_SENTIENT },
	{ 0, SF_NONE }
};

static const saveField_t badplaceFields[] =
{
	{ offsetof( badplace_t, name ), SF_STRING },
	{ 0, SF_NONE }
};

static const ignoreField_t gentityIgnoreFields[] =
{
	{ 0, 0 }
};

static const ignoreField_t gclientIgnoreFields[] =
{
	{ 0, 0 }
};

static const ignoreField_t gentityPersFields[] =
{
	{ ENTFIELD( health ), sizeof( int ) },
	{ ENTFIELD( maxHealth ), sizeof( int ) },
	{ 0, 0 }
};

static const ignoreField_t gclientPersFields[] =
{
	{ CLFIELD( ps.stats ), sizeof( ((gclient_t *)0)->ps.stats ) },
	{ 0, 0 }
};

static const saveField_t tagInfoFields[] =
{
	{ offsetof( tagInfo_t, parent ), SF_ENTITY },
	{ offsetof( tagInfo_t, next ), SF_ENTITY },
	{ offsetof( tagInfo_t, name ), SF_STRING },
	{ 0, SF_NONE }
};

static const saveField_t animscriptedFields[] =
{
	{ 0, SF_NONE }
};

static const saveField_t vehicleFields[] =
{
	{ VEHFIELD( pathPos.switchNode[0].name ), SF_STRING },
	{ VEHFIELD( pathPos.switchNode[0].target ), SF_STRING },
	{ VEHFIELD( pathPos.switchNode[0].script_noteworthy ), SF_STRING },
	{ VEHFIELD( pathPos.switchNode[1].name ), SF_STRING },
	{ VEHFIELD( pathPos.switchNode[1].target ), SF_STRING },
	{ VEHFIELD( pathPos.switchNode[1].script_noteworthy ), SF_STRING },
	{ VEHFIELD( lookAtText0 ), SF_STRING },
	{ VEHFIELD( lookAtText1 ), SF_STRING },
	{ 0, SF_NONE }
};

static const saveField_t turretFields[] =
{
	{ offsetof( TurretInfo, target ), SF_ENTITY },
	{ offsetof( TurretInfo, manualTarget ), SF_ENTITY },
	{ offsetof( TurretInfo, detachSentient ), SF_SENTIENT },
	{ 0, SF_NONE }
};

static void Scr_FreeFields( const saveField_t *fields, byte *base )
{
	const saveField_t *field;

	for ( field = fields; field->type; field++ )
	{
		switch ( field->type )
		{
		case SF_STRING:
			Scr_SetString( (scr_string_t *)(base + field->ofs), 0 );
			break;
		default:
			break;
		}
	}
}

void Scr_FreeEntityFields( gentity_t *ent )
{
	Scr_FreeFields( gentityFields, (byte *)ent );
}

void Scr_FreeActorFields( actor_t *pActor )
{
	Scr_FreeFields( actorFields, (byte *)pActor );
}

void Scr_FreeSentientFields( sentient_t *sentient )
{
	Scr_FreeFields( sentientFields, (byte *)sentient );
}

void G_SaveError( errorParm_t code, const char *fmt, ... )
{
	va_list argptr;
	char unlocalizedError[512];

	va_start( argptr, fmt );
	_vsnprintf( unlocalizedError, sizeof( unlocalizedError ), fmt, argptr );
	va_end( argptr );
	unlocalizedError[sizeof( unlocalizedError ) - 1] = 0;

	Com_Error( code, unlocalizedError );
}

static void WriteCStyleString( const char *psz, int maxlen, SaveGame *save )
{
	int len;
	byte lenByte;
	unsigned short lenShort;

	len = strlen( psz );
	if ( maxlen <= 256 )
	{
		lenByte = len;
		SaveMemory_SaveWrite( &lenByte, sizeof( lenByte ), save );
	}
	else
	{
		lenShort = len;
		SaveMemory_SaveWrite( &lenShort, sizeof( lenShort ), save );
	}
	SaveMemory_SaveWrite( psz, len, save );
}

static void ReadCStyleString( char *psz, int maxlen, SaveGame *save )
{
	int len;
	byte lenByte;
	unsigned short lenShort;

	if ( maxlen <= 256 )
	{
		SaveMemory_LoadRead( &lenByte, sizeof( lenByte ), save );
		len = lenByte;
	}
	else
	{
		SaveMemory_LoadRead( &lenShort, sizeof( lenShort ), save );
		len = lenShort;
	}
	if ( len >= maxlen )
		Com_Error( ERR_DROP, "GAME_ERR_SAVEGAME_BAD" );
	SaveMemory_LoadRead( psz, len, save );
	psz[len] = 0;
}

static void WriteWeaponIndex( int weapon, SaveGame *save )
{
	if ( weapon )
		WriteCStyleString( BG_GetWeaponDef( weapon )->szInternalName, 256, save );
	else
		WriteCStyleString( "", 256, save );
}

static int ReadWeaponIndex( SaveGame *save )
{
	char name[256];

	ReadCStyleString( name, sizeof( name ), save );
	if ( !name[0] )
		return 0;
	return G_GetWeaponIndexForName( name );
}

static void WriteItemIndex( int iIndex, SaveGame *save )
{
	const gitem_t *pItem;

	if ( iIndex )
	{
		pItem = &bg_itemlist[iIndex];
		if ( pItem->giType == IT_WEAPON )
			WriteWeaponIndex( iIndex, save );
		else
			WriteCStyleString( pItem->pickup_name, 256, save );
	}
	else
	{
		WriteCStyleString( "", 256, save );
	}
}

static int ReadItemIndex( SaveGame *save )
{
	char szName[256];
	const gitem_t *pItem;

	ReadCStyleString( szName, sizeof( szName ), save );
	if ( !szName[0] )
		return 0;
	pItem = G_FindItem( szName );
	if ( !pItem )
		return 0;
	return pItem - bg_itemlist;
}

static void WriteVehicleIndex( short index, SaveGame *save )
{
	WriteCStyleString( G_GetVehicleInfoName( index ), 256, save );
}

static int ReadVehicleIndex( SaveGame *save )
{
	char name[256];

	ReadCStyleString( name, sizeof( name ), save );
	return G_GetVehicleInfoIndex( name );
}

void WriteField1( const saveField_t *field, const byte *base, byte *original )
{
	void *p;
	int len;
	int index;
	XAnim_s *anims;

	p = (void *)(base + field->ofs);
	switch ( field->type )
	{
	case SF_STRING:
		if ( *(scr_string_t *)p )
		{
			len = strlen( SL_ConvertToString( *(scr_string_t *)p ) ) + 1;
		}
		else
		{
			len = 0;
		}
		if ( len > 65535 )
			Com_Error( ERR_DROP, "\x15WriteField1: string length %i > 65535", len );
		*(unsigned short *)p = len;
		break;

	case SF_ENTITY:
		if ( !*(gentity_t **)p )
		{
			index = 0;
		}
		else
		{
			index = *(gentity_t **)p - g_entities + 1;
		}
		if ( index > MAX_GENTITIES || index < 0 )
			Com_Error( ERR_DROP, "\x15WriteField1: entity out of range (%i)", index );
		*(int *)p = index;
		break;

	case SF_CLIENT:
		if ( !*(gclient_t **)p )
		{
			index = 0;
		}
		else
		{
			index = *(gclient_t **)p - level.clients + 1;
		}
		if ( index > 1 || index < 0 )
			Com_Error( ERR_DROP, "\x15WriteField1: client out of range (%i)", index );
		*(int *)p = index;
		break;

	case SF_ACTOR:
		if ( !*(actor_t **)p )
		{
			index = 0;
		}
		else
		{
			index = *(actor_t **)p - level.actors + 1;
		}
		if ( index > 32 || index < 0 )
			Com_Error( ERR_DROP, "\x15WriteField1: actor out of range (%i)", index );
		*(int *)p = index;
		break;

	case SF_SENTIENT:
		if ( !*(sentient_t **)p )
		{
			index = 0;
		}
		else
		{
			index = *(sentient_t **)p - level.sentients + 1;
		}
		if ( index > 33 || index < 0 )
			Com_Error( ERR_DROP, "\x15WriteField1: sentient out of range (%i)", index );
		*(int *)p = index;
		break;

	case SF_VEHICLE:
		if ( !*(scr_vehicle_t **)p )
		{
			index = 0;
		}
		else
		{
			index = *(scr_vehicle_t **)p - level.vehicles + 1;
		}
		if ( index > 64 || index < 0 )
			Com_Error( ERR_DROP, "\x15WriteField1: vehicle out of range (%i)", index );
		*(int *)p = index;
		break;

	case SF_TURRETINFO:
		if ( !*(TurretInfo **)p )
		{
			index = 0;
		}
		else
		{
			index = *(TurretInfo **)p - level.turrets + 1;
		}
		if ( (unsigned int)index > MAX_TURRETS )
			Com_Error( ERR_DROP, "\x15WriteField1: turret out of range (%i)", index );
		*(int *)p = index;
		break;

	case SF_THREAD:
		*(scr_thread_t *)p = Scr_ConvertThreadToSave( *(scr_thread_t *)p );
		break;

	case SF_ANIMSCRIPT:
		if ( !*(scr_animscript_t **)p )
		{
			index = 0;
		}
		else if ( *(scr_animscript_t **)p == &((actor_t *)original)->AnimScriptSpecific )
		{
			index = -1;
		}
		else
		{
			index = *(scr_animscript_t **)p - (scr_animscript_t *)&g_scr_data.anim + 1;
		}
		*(int *)p = index;
		break;

	case SF_PATHNODE:
		*(int *)p = Path_SaveIndex( *(pathnode_t **)p );
		break;

	case SF_ANIMTREE:
		if ( *(XAnimTree_s **)p )
		{
			anims = XAnimGetAnims( *(XAnimTree_s **)p );
			*(int *)p = Scr_GetAnimsIndex( anims );
		}
		else
		{
			*(int *)p = 0;
		}
		break;

	case SF_TYPE_TAG_INFO:
		*(int *)p = *(void **)p != NULL;
		break;

	case SF_TYPE_SCRIPTED:
		*(int *)p = *(void **)p != NULL;
		break;

	case SF_MODELBYTE:
	case SF_MODELINT:
		break;

	default:
		Com_Error( ERR_DROP, "\x15WriteField1: unknown field type" );
	}
}

static void G_WriteStruct( const saveField_t *fields, byte *original, const byte *source, int sourcesize, byte *buf, int bufsize, SaveGame *save );
static void G_ReadStruct( const saveField_t *fields, const ignoreField_t *ignoreFields, byte *dest, int size, byte *buf, int bufsize, byte *temp, int tempsize, SaveGame *save );

void WriteField2( const saveField_t *field, byte *base, SaveGame *save )
{
	void *p;

	p = base + field->ofs;
	switch ( field->type )
	{
	case SF_STRING:
		if ( *(scr_string_t *)p )
		{
			int len = strlen( SL_ConvertToString( *(scr_string_t *)p ) ) + 1;
			SaveMemory_SaveWrite( SL_ConvertToString( *(scr_string_t *)p ), len, save );
		}
		break;

	case SF_TYPE_TAG_INFO:
		if ( *(tagInfo_t **)p )
		{
			tagInfo_t temp;
			byte buf[2 * sizeof( tagInfo_t )];

			temp = **(tagInfo_t **)p;
			G_WriteStruct( tagInfoFields, *(byte **)p, (byte *)&temp, sizeof( temp ), buf, sizeof( buf ), save );
		}
		break;

	case SF_TYPE_SCRIPTED:
		if ( *(animscripted_t **)p )
		{
			animscripted_t temp;
			byte buf[2 * sizeof( animscripted_t )];

			temp = **(animscripted_t **)p;
			G_WriteStruct( animscriptedFields, *(byte **)p, (byte *)&temp, sizeof( temp ), buf, sizeof( buf ), save );
		}
		break;
	}
}

void ReadField( const saveField_t *field, byte *base, byte *original, SaveGame *save )
{
	void *p;
	int len;
	int index;

	p = base + field->ofs;
	switch ( field->type )
	{
	case SF_STRING:
		len = *(unsigned short *)p;
		if ( !len )
		{
			*(scr_string_t *)p = 0;
		}
		else
		{
			const char *s = (const char *)SaveMemory_ReserveForDirectRead( len, save );
			*(scr_string_t *)p = SL_GetString( s, 0 );
		}
		break;

	case SF_ENTITY:
		index = *(int *)p;
		if ( index > MAX_GENTITIES || index < 0 )
			Com_Error( ERR_DROP, "\x15ReadField: entity out of range (%i)", index );
		if ( index )
			*(gentity_t **)p = &g_entities[index - 1];
		else
			*(gentity_t **)p = NULL;
		break;

	case SF_CLIENT:
		index = *(int *)p;
		if ( index > 1 || index < 0 )
			Com_Error( ERR_DROP, "\x15ReadField: client out of range (%i)", index );
		if ( index )
			*(gclient_t **)p = &level.clients[index - 1];
		else
			*(gclient_t **)p = NULL;
		break;

	case SF_ACTOR:
		index = *(int *)p;
		if ( index > 32 || index < 0 )
			Com_Error( ERR_DROP, "\x15ReadField: actor out of range (%i)", index );
		if ( index )
			*(actor_t **)p = &level.actors[index - 1];
		else
			*(actor_t **)p = NULL;
		break;

	case SF_SENTIENT:
		index = *(int *)p;
		if ( index > 33 || index < 0 )
			Com_Error( ERR_DROP, "\x15ReadField: sentient out of range (%i)", index );
		if ( index )
			*(sentient_t **)p = &level.sentients[index - 1];
		else
			*(sentient_t **)p = NULL;
		break;

	case SF_VEHICLE:
		index = *(int *)p;
		if ( index > 64 || index < 0 )
			Com_Error( ERR_DROP, "\x15ReadField: vehicle out of range (%i)", index );
		if ( index )
			*(scr_vehicle_t **)p = &level.vehicles[index - 1];
		else
			*(scr_vehicle_t **)p = NULL;
		break;

	case SF_TURRETINFO:
		index = *(int *)p;
		if ( (unsigned int)index > 64 )
			Com_Error( ERR_DROP, "\x15ReadField: turret out of range (%i)", index );
		if ( index )
			*(TurretInfo **)p = &level.turrets[index - 1];
		else
			*(TurretInfo **)p = NULL;
		break;

	case SF_THREAD:
		*(scr_thread_t *)p = Scr_ConvertThreadFromLoad( *(scr_thread_t *)p );
		break;

	case SF_ANIMSCRIPT:
		index = *(int *)p;
		if ( index > (int)(sizeof( g_scr_data.anim ) / sizeof( scr_animscript_t )) || index < -1 )
			Com_Error( ERR_DROP, "\x15ReadField: animscript out of range (%i)", index );
		if ( index == 0 )
			*(scr_animscript_t **)p = NULL;
		else if ( index == -1 )
			*(scr_animscript_t **)p = &((actor_t *)original)->AnimScriptSpecific;
		else
			*(scr_animscript_t **)p = (scr_animscript_t *)&g_scr_data.anim + index - 1;
		break;

	case SF_PATHNODE:
		*(pathnode_t **)p = Path_LoadNode( *(int *)p );
		break;

	case SF_ANIMTREE:
		index = *(int *)p;
		if ( index )
			*(XAnimTree_s **)p = Com_XAnimCreateSmallTree( Scr_GetAnims( index ) );
		else
			*(XAnimTree_s **)p = NULL;
		break;

	case SF_TYPE_TAG_INFO:
		if ( *(int *)p )
		{
			tagInfo_t temp;
			byte buf[2 * sizeof( tagInfo_t )];

			*(void **)p = MT_Alloc( sizeof( tagInfo_t ), 0 );
			G_ReadStruct( tagInfoFields, NULL, *(byte **)p, sizeof( tagInfo_t ), buf, sizeof( buf ), (byte *)&temp, sizeof( temp ), save );
		}
		break;

	case SF_TYPE_SCRIPTED:
		if ( *(int *)p )
		{
			animscripted_t temp;
			byte buf[2 * sizeof( animscripted_t )];

			*(void **)p = MT_Alloc( sizeof( animscripted_t ), 0 );
			G_ReadStruct( animscriptedFields, NULL, *(byte **)p, sizeof( animscripted_t ), buf, sizeof( buf ), (byte *)&temp, sizeof( temp ), save );
		}
		break;

	case SF_MODELBYTE:
		*(byte *)p = level.modelMap[*(byte *)p];
		break;

	case SF_MODELINT:
		*(int *)p = level.modelMap[*(int *)p];
		break;

	default:
		Com_Error( ERR_DROP, "\x15ReadField: unknown field type" );
	}
}

static int G_Save_Encode( const byte *raw, byte *out, int rawsize, int outsize )
{
	int rawcount;
	int outcount;
	int mode;
	const byte *start;
	byte count;

	rawcount = 0;
	outcount = 0;
	while ( rawcount < rawsize )
	{
		start = &raw[rawcount];
		mode = raw[rawcount] != 0;
		count = 0;
		while ( rawcount < rawsize && (raw[rawcount] != 0) == mode && count < 127 )
		{
			rawcount++;
			count++;
		}

		out[outcount] = count;
		if ( !mode )
		{
			out[outcount] = count | 0x80;
			outcount++;
		}
		else
		{
			outcount++;
			memcpy( &out[outcount], start, count );
			outcount += count;
		}
	}
	return outcount;
}

// Original name unknown.
static void G_WriteEncoded( const byte *source, byte *buf, int sourcesize, int bufsize, SaveGame *save )
{
	int length;

	length = G_Save_Encode( source, buf, sourcesize, bufsize );
	SaveMemory_SaveWrite( &length, sizeof( length ), save );
	SaveMemory_SaveWrite( buf, length, save );
}

static void G_WriteStruct( const saveField_t *fields, byte *original, const byte *source, int sourcesize, byte *buf, int bufsize, SaveGame *save )
{
	const saveField_t *field;

	for ( field = fields; field->type; field++ )
		WriteField1( field, source, original );

	G_WriteEncoded( source, buf, sourcesize, bufsize, save );

	for ( field = fields; field->type; field++ )
		WriteField2( field, original, save );
}

void G_Save_Decode( byte *in, int insize, byte *out, int outsize )
{
	int incount;
	int outcount;
	byte count;

	incount = 0;
	outcount = 0;
	while ( incount < insize )
	{
		if ( incount + 1 > insize )
			Com_Error( ERR_DROP, "\x15G_Save_Decode: read overrun" );
		count = in[incount++];
		if ( count & 0x80 )
		{
			count &= ~0x80;
			if ( outcount + count > outsize )
				Com_Error( ERR_DROP, "\x15G_Save_Decode: read overrun" );
			memset( &out[outcount], 0, count );
			outcount += count;
		}
		else
		{
			if ( outcount + count > outsize || incount + count > insize )
				Com_Error( ERR_DROP, "\x15G_Save_Decode: read overrun" );
			memcpy( &out[outcount], &in[incount], count );
			incount += count;
			outcount += count;
		}
	}
}

// Original name unknown.
static void G_ReadEncoded( byte *buf, int bufsize, byte *dest, int size, SaveGame *save )
{
	int decodedSize;

	SaveMemory_LoadRead( &decodedSize, sizeof( decodedSize ), save );
	if ( decodedSize > bufsize )
		Com_Error( ERR_DROP, "\x15G_LoadGame: encoded chunk is greater than buffer" );
	SaveMemory_LoadRead( buf, decodedSize, save );
	G_Save_Decode( buf, decodedSize, dest, size );
}

static void G_ReadStruct( const saveField_t *fields, const ignoreField_t *ignoreFields, byte *dest, int size, byte *buf, int bufsize, byte *temp, int tempsize, SaveGame *save )
{
	const saveField_t *field;
	const ignoreField_t *ifield;

	G_ReadEncoded( buf, bufsize, temp, tempsize, save );

	for ( field = fields; field->type; field++ )
		ReadField( field, temp, dest, save );

	if ( ignoreFields )
	{
		for ( ifield = ignoreFields; ifield->len; ifield++ )
			memcpy( temp + ifield->ofs, dest + ifield->ofs, ifield->len );
	}

	memcpy( dest, temp, size );
}

void WriteClient( gclient_t *cl, SaveGame *save )
{
	tempClient = *cl;

	memset( tempClient.ps.events, 0, sizeof( tempClient.ps.events ) );
	memset( tempClient.ps.eventParms, 0, sizeof( tempClient.ps.eventParms ) );
	tempClient.ps.eventSequence = 0;
	tempClient.ps.oldEventSequence = 0;
	tempClient.ps.entityEventSequence = 0;

	G_WriteStruct( gclientFields, (byte *)cl, (byte *)&tempClient, sizeof( tempClient ), clientBuf, sizeof( clientBuf ), save );

	SaveMemory_SaveWrite( &cl->pers.cmd.buttons, sizeof( cl->pers.cmd.buttons ), save );
	WriteWeaponIndex( cl->pers.cmd.weapon, save );
	WriteWeaponIndex( cl->pers.cmd.offHandIndex, save );
	SaveMemory_SaveWrite( &legacyHacks->cl_stance, sizeof( legacyHacks->cl_stance ), save );
}

void ReadClient( gclient_t *client, int size, SaveGame *save )
{
	G_ReadStruct( gclientFields, gclientIgnoreFields, (byte *)client, size, clientBuf, sizeof( clientBuf ), (byte *)&tempClient, sizeof( tempClient ), save );

	SaveMemory_LoadRead( &client->pers.cmd.buttons, sizeof( client->pers.cmd.buttons ), save );
	client->pers.cmd.weapon = ReadWeaponIndex( save );
	client->pers.cmd.offHandIndex = ReadWeaponIndex( save );
	SV_SetUsercmdButtonsWeapons( client->pers.cmd.buttons, client->pers.cmd.weapon, client->pers.cmd.offHandIndex );
	SaveMemory_LoadRead( &legacyHacks->cl_stance, sizeof( legacyHacks->cl_stance ), save );
}

static void WriteEntity( gentity_t *ent, SaveGame *save )
{
	gentity_t temp;
	byte entityBuf[2 * sizeof( gentity_t )];

	temp = *ent;
	G_WriteStruct( gentityFields, (byte *)ent, (byte *)&temp, sizeof( temp ), entityBuf, sizeof( entityBuf ), save );
	if ( ent->s.weapon )
		WriteWeaponIndex( ent->s.weapon, save );
	WriteEntityDisconnectedLinks( ent, save );
	CG_SaveEntity( ent->s.number, save );
}

static void ReadEntity( gentity_t *ent, int size, SaveGame *save )
{
	gentity_t temp;
	byte entityBuf[2 * sizeof( gentity_t )];

	G_ReadStruct( gentityFields, gentityIgnoreFields, (byte *)ent, size, entityBuf, sizeof( entityBuf ), (byte *)&temp, sizeof( temp ), save );
	if ( ent->s.weapon )
		ent->s.weapon = ReadWeaponIndex( save );
	ReadEntityDisconnectedLinks( ent, save );
	CG_LoadEntity( ent->s.number, save );
}

static void WriteActorPotentialCoverNodes( actor_t *pActor, SaveGame *save )
{
	int coverNodeIndex;
	int nodeIndex;

	SaveMemory_SaveWrite( &pActor->iPotentialCoverNodeCount, sizeof( pActor->iPotentialCoverNodeCount ), save );
	for ( coverNodeIndex = 0; coverNodeIndex < pActor->iPotentialCoverNodeCount; coverNodeIndex++ )
	{
		nodeIndex = Path_SaveIndex( pActor->pPotentialCoverNode[coverNodeIndex] );
		SaveMemory_SaveWrite( &nodeIndex, sizeof( nodeIndex ), save );
	}
}

static void ReadActorPotentialCoverNodes( actor_t *pActor, SaveGame *save )
{
	int coverNodeIndex;
	int nodeIndex;

	SaveMemory_LoadRead( &pActor->iPotentialCoverNodeCount, sizeof( pActor->iPotentialCoverNodeCount ), save );
	for ( coverNodeIndex = 0; coverNodeIndex < pActor->iPotentialCoverNodeCount; coverNodeIndex++ )
	{
		SaveMemory_LoadRead( &nodeIndex, sizeof( nodeIndex ), save );
		pActor->pPotentialCoverNode[coverNodeIndex] = Path_LoadNode( nodeIndex );
	}
}

static void WriteActor( actor_t *pActor, SaveGame *save )
{
	actor_t workActor;
	byte actorBuf[2 * sizeof( actor_t )];

	SaveMemory_SaveWrite( &pActor->inuse, sizeof( pActor->inuse ), save );
	if ( !pActor->inuse )
		return;

	workActor = *pActor;
	memset( workActor.pPotentialCoverNode, 0, sizeof( workActor.pPotentialCoverNode ) );
	G_WriteStruct( actorFields, (byte *)pActor, (byte *)&workActor, sizeof( workActor ), actorBuf, sizeof( actorBuf ), save );
	WriteActorPotentialCoverNodes( pActor, save );
}

static void ReadActor( actor_t *pActor, int size, SaveGame *save )
{
	actor_t workActor;
	byte actorBuf[2 * sizeof( actor_t )];

	SaveMemory_LoadRead( &pActor->inuse, sizeof( pActor->inuse ), save );
	if ( !pActor->inuse )
		return;

	G_ReadStruct( actorFields, NULL, (byte *)pActor, size, actorBuf, sizeof( actorBuf ), (byte *)&workActor, sizeof( workActor ), save );
	ReadActorPotentialCoverNodes( pActor, save );
	pActor->pszDebugInfo = "";
}

static void WriteSentient( sentient_t *sentient, SaveGame *save )
{
	sentient_t workSentient;
	byte sentientBuf[2 * sizeof( sentient_t )];

	SaveMemory_SaveWrite( &sentient->inuse, sizeof( sentient->inuse ), save );
	if ( !sentient->inuse )
		return;

	workSentient = *sentient;
	G_WriteStruct( sentientFields, (byte *)sentient, (byte *)&workSentient, sizeof( workSentient ), sentientBuf, sizeof( sentientBuf ), save );
}

static void ReadSentient( sentient_t *sentient, int size, SaveGame *save )
{
	sentient_t workSentient;
	byte sentientBuf[2 * sizeof( sentient_t )];

	SaveMemory_LoadRead( &sentient->inuse, sizeof( sentient->inuse ), save );
	if ( !sentient->inuse )
		return;

	G_ReadStruct( sentientFields, NULL, (byte *)sentient, size, sentientBuf, sizeof( sentientBuf ), (byte *)&workSentient, sizeof( workSentient ), save );
}

static void WriteVehicle( scr_vehicle_t *pVehicle, SaveGame *save )
{
	scr_vehicle_t work;
	byte buf[2 * sizeof( scr_vehicle_t )];
	qboolean bInUse;

	work = *pVehicle;
	bInUse = pVehicle->entNum != ENTITYNUM_NONE;
	SaveMemory_SaveWrite( &bInUse, sizeof( bInUse ), save );
	if ( !bInUse )
		return;

	G_WriteStruct( vehicleFields, (byte *)pVehicle, (byte *)&work, sizeof( work ), buf, sizeof( buf ), save );
	WriteVehicleIndex( pVehicle->infoIdx, save );
}

static void ReadVehicle( scr_vehicle_t *pVehicle, int size, SaveGame *save )
{
	scr_vehicle_t work;
	byte buf[2 * sizeof( scr_vehicle_t )];
	qboolean bInUse = qfalse;

	SaveMemory_LoadRead( &bInUse, sizeof( bInUse ), save );
	if ( !bInUse )
		return;

	G_ReadStruct( vehicleFields, NULL, (byte *)pVehicle, sizeof( *pVehicle ), buf, sizeof( buf ), (byte *)&work, sizeof( work ), save );
	pVehicle->infoIdx = ReadVehicleIndex( save );
}

static void WriteTurretInfo( TurretInfo *pTurretInfo, SaveGame *save )
{
	TurretInfo work;
	byte buf[2 * sizeof( TurretInfo )];
	qboolean bInUse;

	work = *pTurretInfo;
	bInUse = pTurretInfo->inuse;
	SaveMemory_SaveWrite( &bInUse, sizeof( bInUse ), save );
	if ( !bInUse )
		return;

	G_WriteStruct( turretFields, (byte *)pTurretInfo, (byte *)&work, sizeof( work ), buf, sizeof( buf ), save );
}

static void ReadTurretInfo( TurretInfo *pTurretInfo, int size, SaveGame *save )
{
	TurretInfo work;
	byte buf[2 * sizeof( TurretInfo )];
	qboolean bInUse = qfalse;

	SaveMemory_LoadRead( &bInUse, sizeof( bInUse ), save );
	if ( !bInUse )
		return;

	G_ReadStruct( turretFields, NULL, (byte *)pTurretInfo, sizeof( *pTurretInfo ), buf, sizeof( buf ), (byte *)&work, sizeof( work ), save );
}

void WritePathNodes( SaveGame *save )
{
	pathnode_t *node;
	pathnode_dynamic_t work;
	byte nodeBuf[2 * sizeof( pathnode_dynamic_t )];
	int i;
	int index;

	for ( node = Path_FirstNode( -1 ); node; node = Path_NextNode( node, -1 ) )
	{
		work = node->dynamic;
		G_WriteStruct( pathnodeFields, (byte *)&node->dynamic, (byte *)&work, sizeof( work ), nodeBuf, sizeof( nodeBuf ), save );

		if ( node->dynamic.wLinkCount != node->constant.wTotalLinkCount )
		{
			for ( i = 0; i < node->dynamic.wLinkCount; i++ )
			{
				index = node->constant.Links[i].nodeNum;
				SaveMemory_SaveWrite( &index, sizeof( index ), save );
			}
		}
	}
}

void ReadPathNodes( SaveGame *save )
{
	pathnode_t *node;
	pathnode_dynamic_t work;
	byte nodeBuf[2 * sizeof( pathnode_dynamic_t )];
	pathlink_t link;
	int i;
	int j;
	int index;

	for ( node = Path_FirstNode( -1 ); node; node = Path_NextNode( node, -1 ) )
	{
		G_ReadStruct( pathnodeFields, NULL, (byte *)&node->dynamic, sizeof( node->dynamic ), nodeBuf, sizeof( nodeBuf ), (byte *)&work, sizeof( work ), save );

		if ( node->dynamic.wLinkCount != node->constant.wTotalLinkCount )
		{
			for ( i = 0; i < node->dynamic.wLinkCount; i++ )
			{
				SaveMemory_LoadRead( &index, sizeof( index ), save );
				for ( j = node->constant.wTotalLinkCount - 1; node->constant.Links[j].nodeNum != index; j-- )
					;
				link = node->constant.Links[j];
				node->constant.Links[j] = node->constant.Links[i];
				node->constant.Links[i] = link;
			}
		}
	}
}

static void WriteBadPlaces( SaveGame *save )
{
	badplace_t work;
	byte placeBuf[2 * sizeof( badplace_t )];
	badplace_t *badplace;
	int i;

	for ( i = 0, badplace = g_badplaces; i < 32; i++, badplace++ )
	{
		work = *badplace;
		G_WriteStruct( badplaceFields, (byte *)badplace, (byte *)&work, sizeof( work ), placeBuf, sizeof( placeBuf ), save );
	}
}

static void ReadBadPlaces( SaveGame *save )
{
	badplace_t work;
	byte placeBuf[2 * sizeof( badplace_t )];
	int i;

	for ( i = 0; i < ARRAY_COUNT( g_badplaces ); i++ )
	{
		G_ReadStruct( badplaceFields, NULL, (byte *)&g_badplaces[i], sizeof( badplace_t ), placeBuf, sizeof( placeBuf ), (byte *)&work, sizeof( work ), save );
		if ( g_badplaces[i].type )
			Path_UpdateBadPlaceCount( &g_badplaces[i], 1 );
	}
}

static const char *monthStr[12] =
{
	"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
};

const char *G_Save_DateStr()
{
	qtime_t tm;

	Com_RealTime( &tm );
	return va( "%s %i, %i", monthStr[tm.tm_mon], tm.tm_mday, tm.tm_year + 1900 );
}

static void G_SaveConfigstrings( int iFirst, int iCount, SaveGame *save )
{
	int i;
	char szString[1024];

	for ( i = 0; i < iCount; i++ )
	{
		SV_GetConfigstring( i + iFirst, szString, sizeof( szString ) );
		WriteCStyleString( szString, sizeof( szString ), save );
	}
}

static void G_LoadConfigstrings( int iFirst, int iCount, SaveGame *save )
{
	int i;
	char szString[1024];

	for ( i = 0; i < iCount; i++ )
	{
		ReadCStyleString( szString, sizeof( szString ), save );
		SV_SetConfigstring( i + iFirst, szString );
	}
}

static void G_LoadModelPrecacheList( SaveGame *save )
{
	int i;
	char szModel[1024];

	for ( i = 0; i < MAX_MODELS; i++ )
	{
		ReadCStyleString( szModel, sizeof( szModel ), save );
		level.modelMap[i] = szModel[0] ? G_ModelIndex( szModel ) : 0;
	}
}

static void G_ClearConfigstrings( int iFirst, int iCount )
{
	int i;

	for ( i = 0; i < iCount; i++ )
		SV_SetConfigstring( i + iFirst, "" );
}

void G_ClearAllConfigstrings()
{
	G_ClearConfigstrings( CS_EFFECT_NAMES, MAX_EFFECT_NAMES );
	G_ClearConfigstrings( CS_EFFECT_TAGS, MAX_EFFECT_TAGS );
	G_ClearConfigstrings( CS_SOUND_ALIASES, 512 );
	G_ClearConfigstrings( CS_SHADERS, 128 );
	G_ClearConfigstrings( CS_LOCALIZED_STRINGS, 512 );
	G_ClearConfigstrings( CS_AMBIENT, 1 );
	G_ClearConfigstrings( CS_OBJECTIVES, 16 );
	G_ClearConfigstrings( CS_CULLDIST, 1 );
	G_ClearConfigstrings( CS_SUNLIGHT, 1 );
}

static void G_SaveInitConfigstrings( SaveGame *save )
{
	G_SaveConfigstrings( CS_MODELS, MAX_MODELS, save );
	G_SaveConfigstrings( CS_EFFECT_NAMES, MAX_EFFECT_NAMES, save );
	G_SaveConfigstrings( CS_EFFECT_TAGS, MAX_EFFECT_TAGS, save );
	G_SaveConfigstrings( CS_SOUND_ALIASES, 512, save );
	G_SaveConfigstrings( CS_SHADERS, 128, save );
	G_SaveConfigstrings( CS_LOCALIZED_STRINGS, 512, save );
	G_SaveConfigstrings( CS_AMBIENT, 1, save );
	G_SaveConfigstrings( CS_CULLDIST, 1, save );
	G_SaveConfigstrings( CS_SUNLIGHT, 1, save );
}

static void G_LoadInitConfigstrings( SaveGame *save )
{
	G_LoadModelPrecacheList( save );
	G_LoadConfigstrings( CS_EFFECT_NAMES, MAX_EFFECT_NAMES, save );
	G_LoadConfigstrings( CS_EFFECT_TAGS, MAX_EFFECT_TAGS, save );
	G_LoadConfigstrings( CS_SOUND_ALIASES, 512, save );
	G_LoadConfigstrings( CS_SHADERS, 128, save );
	G_LoadConfigstrings( CS_LOCALIZED_STRINGS, 512, save );
	G_LoadConfigstrings( CS_AMBIENT, 1, save );
	G_LoadConfigstrings( CS_CULLDIST, 1, save );
	G_LoadConfigstrings( CS_SUNLIGHT, 1, save );
}

static void G_SaveItems( SaveGame *save )
{
	int count;
	int zero;
	int index;
	SaveMemoryAddress countPos;

	countPos = SaveMemory_GetCurrentAddress( save );
	count = 0;
	zero = 0;
	SaveMemory_SaveWrite( &zero, sizeof( zero ), save );
	for ( index = 1; index < bg_numItems; index++ )
	{
		if ( IsItemRegistered( index ) )
		{
			WriteItemIndex( index, save );
			count++;
		}
	}
	SaveMemory_WriteIntToAddress( count, countPos, save );
}

static void G_SaveWeaponCue( SaveGame *save )
{
	int i;
	int index;

	for ( i = 0; i < 32; i++ )
	{
		if ( !level.droppedWeaponCue[i] )
			index = 0;
		else
			index = level.droppedWeaponCue[i] - g_entities + 1;
		SaveMemory_SaveWrite( &index, sizeof( index ), save );
	}
}

static void G_LoadWeaponCue( SaveGame *save )
{
	int i;
	int index;

	for ( i = 0; i < 32; i++ )
	{
		SaveMemory_LoadRead( &index, sizeof( index ), save );
		if ( index > MAX_GENTITIES || index < 0 )
			Com_Error( ERR_DROP, "\x15G_LoadWeaponCue: entity out of range (%i)", index );
		if ( !index )
			level.droppedWeaponCue[i] = NULL;
		else
			level.droppedWeaponCue[i] = &g_entities[index - 1];
	}
}

static void G_SaveDvars( SaveGame *save )
{
	void *saveBuffer;
	int dvarSize;
	SaveMemoryAddress sizeAddress;

	sizeAddress = SaveMemory_GetCurrentAddress( save );
	dvarSize = Dvar_SerializeDvars( NULL, 0x400 );
	SaveMemory_SaveWrite( &dvarSize, sizeof( dvarSize ), save );
	saveBuffer = SaveMemory_ReserveForDirectWrite( dvarSize, save );
	dvarSize = Dvar_SerializeDvars( (char *)saveBuffer, 0x400 );
	SaveMemory_ReleaseFromDirectWrite( dvarSize, save );
	SaveMemory_WriteIntToAddress( dvarSize, sizeAddress, save );
}

static void G_LoadDvars( SaveGame *save )
{
	int dvarSize;

	SaveMemory_LoadRead( &dvarSize, sizeof( dvarSize ), save );
	Dvar_DeserializeDvars( (const char *)SaveMemory_ReserveForDirectRead( dvarSize, save ), dvarSize );
}

static void G_CheckEntityDefaultModel( gentity_t *ent )
{
	if ( ent->model && G_XModelBad( ent->model ) )
	{
		if ( ent->s.eType == ET_ACTOR || ent->s.eType == ET_ACTOR_CORPSE )
		{
			Com_Printf( "^3WARNING: actor model '%s' couldn't be found! switching to default actor model.\n", G_ModelName( ent->model ) );
			G_OverrideModel( ent->model, "xmodel/defaultactor" );
		}
	}
}

void G_CheckAllEntities()
{
	int i;
	gentity_t *ent;

	for ( i = 0, ent = g_entities; i < level.num_entities; i++, ent++ )
	{
		if ( ent->r.inuse )
			G_CheckEntityDefaultModel( ent );
	}
}

static void G_UpdateAllEntities()
{
	int i;
	gentity_t *ent;

	for ( i = 0, ent = g_entities; i < level.num_entities; i++, ent++ )
	{
		if ( !ent->r.inuse )
			continue;

		G_CheckEntityDefaultModel( ent );
		G_DObjUpdate( ent );
		if ( ent->r.linked )
			SV_LinkEntity( ent );
	}
}

static void G_SaveInitState( SaveGame *save )
{
	int numWeapons;
	int weapIndex;

	numWeapons = BG_GetNumWeapons();
	SaveMemory_SaveWrite( &numWeapons, sizeof( numWeapons ), save );
	for ( weapIndex = 1; weapIndex <= numWeapons; weapIndex++ )
		WriteCStyleString( BG_GetWeaponDef( weapIndex )->szInternalName, 256, save );

	G_SaveItems( save );
	G_SaveInitConfigstrings( save );
}

static void G_SaveMainState( bool savegame, SaveGame *save )
{
	gentity_t *ent;
	gclient_t *cl;
	MemoryFile *memFile;
	SaveMemoryAddress startBuf;
	SaveMemoryAddress endBuf;
	SaveMemoryAddress entSavePos;
	SaveMemoryAddress scrSavePos;
	SaveMemoryAddress scrByteCountAddress;
	int i;
	int intSave;
	int placeholder;

	memFile = SaveMemory_GetMemoryFile( save );
	placeholder = SAVE_PLACEHOLDER;
	startBuf = SaveMemory_GetCurrentAddress( save );
	entSavePos = SaveMemory_GetCurrentAddress( save );
	SaveMemory_SaveWrite( &placeholder, sizeof( placeholder ), save );
	scrSavePos = SaveMemory_GetCurrentAddress( save );
	SaveMemory_SaveWrite( &placeholder, sizeof( placeholder ), save );

	SaveMemory_SaveWrite( &level.time, sizeof( level.time ), save );
	SaveMemory_SaveWrite( &level.framenum, sizeof( level.framenum ), save );
	SaveMemory_SaveWrite( &level.framePos, sizeof( level.framePos ), save );
	SaveMemory_SaveWrite( &level.soundAliasFirst, sizeof( level.soundAliasFirst ), save );
	SaveMemory_SaveWrite( &level.soundAliasLast, sizeof( level.soundAliasLast ), save );
	SaveMemory_SaveWrite( &level.changelevel, sizeof( level.changelevel ), save );
	SaveMemory_SaveWrite( &level.exitTime, sizeof( level.exitTime ), save );
	SaveMemory_SaveWrite( &level.savePersist, sizeof( level.savePersist ), save );
	SaveMemory_SaveWrite( &level.bMissionSuccess, sizeof( level.bMissionSuccess ), save );
	SaveMemory_SaveWrite( &level.bMissionFailed, sizeof( level.bMissionFailed ), save );
	SaveMemory_SaveWrite( g_nextMap, sizeof( g_nextMap ), save );
	SaveMemory_SaveWrite( &level.bPlayerIgnoreRadiusDamageLatched, sizeof( level.bPlayerIgnoreRadiusDamageLatched ), save );

	G_SaveDvars( save );
	SaveMemory_SaveWrite( g_hudelems, MAX_HUDELEMENTS * sizeof( game_hudelem_t ), save );

	SaveMemory_SaveWrite( &level.fFogOpaqueDist, sizeof( level.fFogOpaqueDist ), save );
	SaveMemory_SaveWrite( &level.fFogOpaqueDistSqrd, sizeof( level.fFogOpaqueDistSqrd ), save );
	SaveMemory_SaveWrite( &level.bDrawCompassFriendlies, sizeof( level.bDrawCompassFriendlies ), save );

	SaveMemory_SaveWrite( &g_gameskill->current.integer, sizeof( int ), save );
	SaveMemory_SaveWrite( &g_player_maxhealth->current.integer, sizeof( int ), save );
	SaveMemory_SaveWrite( &g_player_deathInvulnerableTime->current.integer, sizeof( int ), save );

	Sentient_WriteGlob( save );
	CL_ArchiveClientState( memFile );

	endBuf = SaveMemory_GetCurrentAddress( save );
	SaveMemory_WriteIntToAddress( SaveMemory_GetBufferSize( startBuf, endBuf, save ), entSavePos, save );

	Scr_SavePre( 1 );

	WritePathNodes( save );
	WriteBadPlaces( save );

	SaveMemory_SaveWrite( &level.num_entities, sizeof( level.num_entities ), save );

	intSave = sizeof( gentity_t );
	SaveMemory_SaveWrite( &intSave, sizeof( intSave ), save );
	for ( i = 0; i < MAX_GENTITIES; i++ )
	{
		ent = &g_entities[i];
		if ( !ent->r.inuse )
			continue;
		SaveMemory_SaveWrite( &i, sizeof( i ), save );
		WriteEntity( ent, save );
	}
	i = -1;
	SaveMemory_SaveWrite( &i, sizeof( i ), save );

	intSave = sizeof( gclient_t );
	SaveMemory_SaveWrite( &intSave, sizeof( intSave ), save );
	for ( i = 0; i < 1; i++ )
	{
		cl = &level.clients[i];
		if ( cl->pers.connected != CON_CONNECTED )
			continue;
		SaveMemory_SaveWrite( &i, sizeof( i ), save );
		WriteClient( cl, save );
	}
	i = -1;
	SaveMemory_SaveWrite( &i, sizeof( i ), save );

	intSave = sizeof( actor_t );
	SaveMemory_SaveWrite( &intSave, sizeof( intSave ), save );
	for ( i = 0; i < 32; i++ )
		WriteActor( &level.actors[i], save );

	intSave = sizeof( sentient_t );
	SaveMemory_SaveWrite( &intSave, sizeof( intSave ), save );
	for ( i = 0; i < 33; i++ )
		WriteSentient( &level.sentients[i], save );

	intSave = sizeof( scr_vehicle_t );
	SaveMemory_SaveWrite( &intSave, sizeof( intSave ), save );
	for ( i = 0; i < 64; i++ )
		WriteVehicle( &level.vehicles[i], save );
	G_SaveVehicleInfo( save );

	intSave = sizeof( TurretInfo );
	SaveMemory_SaveWrite( &intSave, sizeof( intSave ), save );
	for ( i = 0; i < MAX_TURRETS; i++ )
		WriteTurretInfo( &level.turrets[i], save );

	for ( i = 0; i < 64; i++ )
	{
		SaveMemory_SaveWrite( &g_scr_data.actorCorpseInfo[i].entnum, sizeof( g_scr_data.actorCorpseInfo[i].entnum ), save );
		if ( g_scr_data.actorCorpseInfo[i].entnum != -1 )
			SaveMemory_SaveWrite( &g_scr_data.actorCorpseInfo[i].proneInfo, sizeof( g_scr_data.actorCorpseInfo[i].proneInfo ), save );
	}

	SaveMemory_SaveWrite( &level.pendingTriggerListSize, sizeof( level.pendingTriggerListSize ), save );
	SaveMemory_SaveWrite( level.pendingTriggerList, level.pendingTriggerListSize * sizeof( level.pendingTriggerList[0] ), save );

	G_SaveWeaponCue( save );
	CG_SaveWeaponInfo( save );
	CG_SaveViewInfo( save );
	CL_ArchiveServerCommands( memFile );
	SV_SaveServerCommands( save );
	G_SaveConfigstrings( CS_OBJECTIVES, 16, save );
	G_SaveConfigstrings( CS_HINTSTRINGS, MAX_HINTSTRINGS, save );

	endBuf = SaveMemory_GetCurrentAddress( save );
	SaveMemory_WriteIntToAddress( SaveMemory_GetBufferSize( startBuf, endBuf, save ), scrSavePos, save );

	scrByteCountAddress = SaveMemory_GetCurrentAddress( save );
	SaveMemory_SaveWrite( &placeholder, sizeof( placeholder ), save );
	Scr_SavePost( save );

	for ( i = 0; i < 32; i++ )
		XAnimSaveAnimTree( g_scr_data.actorXAnimTrees[i], memFile );
	for ( i = 0; i < 64; i++ )
		XAnimSaveAnimTree( g_scr_data.actorCorpseInfo[i].tree, memFile );
	for ( i = 0; i < MAX_GENTITIES; i++ )
	{
		ent = &g_entities[i];
		if ( ent->r.inuse && ent->pAnimTree )
			XAnimSaveAnimTree( ent->pAnimTree, memFile );
	}
	CG_SaveViewModelAnimTrees( save );

	Scr_SaveShutdown( savegame );

	SaveMemory_WriteIntToAddress( SaveMemory_GetBufferSize( endBuf, SaveMemory_GetCurrentAddress( save ), save ) - sizeof( int ), scrByteCountAddress, save );
}

static void G_SaveState( bool savegame, SaveGame *save )
{
	G_SaveInitState( save );
	G_SaveMainState( savegame, save );
}

static bool G_IsSavePossible( SaveType saveType )
{
	if ( saveType == SAVE_TYPE_INTERNAL || g_entities[0].health > 0 )
		return true;
	return false;
}

static bool G_WriteGame( const PendingSave *pendingSave, int checksum, SaveGame *save )
{
	char cleanUserName[64];

	Com_Printf( "G_WriteGame '%s' '%s'\n", pendingSave->filename, pendingSave->description );

	SaveMemory_InitializeGameSave( save );
	Scr_SaveSource( save );
	G_SaveState( true, save );

	if ( !BuildCleanSavePath( cleanUserName, sizeof( cleanUserName ), pendingSave->filename, pendingSave->saveType ) )
	{
		SaveMemory_RollbackSave( save );
		return false;
	}

	SaveMemory_CreateHeader( cleanUserName, pendingSave->description, pendingSave->screenShotName, checksum, false, pendingSave->saveType, pendingSave->saveId, save );
	SaveMemory_FinalizeSave( save );
	return true;
}

// Original name unknown.
static void G_WriteCurrentCommitToDisk()
{
	SaveGame *save;

	save = SaveMemory_GetLastCommittedSave();
	if ( save )
		SaveMemory_WriteSaveToDisk( save );
}

static void G_PrepareSaveMemoryForWrite( unsigned int commitLevel )
{
	SaveGame *save;

	save = SaveMemory_GetSaveHandle( SAVE_GAME_HANDLE );
	if ( SaveMemory_IsWaitingForCommit( save ) && g_entities[0].health > 0 && (commitLevel & SAVE_COMMIT_TO_DISK) )
	{
		SaveMemory_ForceCommitSave( save );
		G_WriteCurrentCommitToDisk();
	}
}

static qboolean G_ProcessCommitActions( const PendingSave *pendingSave, SaveGame *save )
{
	if ( pendingSave->commitLevel & SAVE_COMMIT_FORCE )
		SaveMemory_ForceCommitSave( save );
	if ( pendingSave->commitLevel & SAVE_COMMIT_TO_DISK )
		SaveMemory_WriteSaveToDisk( save );
	return qfalse;
}

qboolean G_SaveGame( const PendingSave *pendingSave, int checksum )
{
	SaveGame *save;

	if ( !G_IsSavePossible( pendingSave->saveType ) )
		return qfalse;

	G_PrepareSaveMemoryForWrite( pendingSave->commitLevel );

	save = SaveMemory_GetSaveHandle( SAVE_GAME_HANDLE );
	if ( G_WriteGame( pendingSave, checksum, save ) )
		return G_ProcessCommitActions( pendingSave, save );
	return qfalse;
}

bool G_CommitSavedGame( int saveId )
{
	SaveGame *save;

	save = SaveMemory_GetSaveHandle( SAVE_GAME_HANDLE );
	if ( SaveMemory_CommitSave( save, saveId ) )
	{
		SaveMemory_WriteSaveToDisk( save );
		return true;
	}
	return false;
}

static void G_LoadItems( SaveGame *save )
{
	int count;
	int index;

	SaveMemory_LoadRead( &count, sizeof( count ), save );
	while ( count > 0 )
	{
		index = ReadItemIndex( save );
		if ( index )
			RegisterItem( index, qtrue );
		count--;
	}
}

void G_SetPendingLoadName( const char *filename )
{
	I_strncpyz( g_pendingLoadName, filename, sizeof( g_pendingLoadName ) );
}

void G_PreLoadGame( int checksum, qboolean *useLoadedSourceFiles, SaveGame **save )
{
	fileHandle_t fileHandle;
	const SaveHeader *header;

	if ( !SaveMemory_IsCommittedSaveAvailable( g_pendingLoadName, checksum ) )
	{
		fileHandle = SaveMemory_ReadLoadFromDevice( g_pendingLoadName, checksum, *useLoadedSourceFiles, save );
	}
	else
	{
		fileHandle = 0;
		*save = SaveMemory_GetLastCommittedSave();
	}

	header = SaveMemory_GetHeader( *save );
	if ( !header->demoPlayback )
		SV_SetLastSaveName( g_pendingLoadName );

	SaveMemory_InitializeLoad( *save );

	if ( !*useLoadedSourceFiles )
		goto loadSource;

	if ( header->isBadChecksum )
	{
		*useLoadedSourceFiles = qfalse;
		G_ClearLowHunk();
loadSource:
		Scr_LoadSource( *save, fileHandle );
	}
	else
	{
		Scr_SkipSource( *save, fileHandle );
	}

	if ( fileHandle )
	{
		if ( header->demoPlayback )
		{
			CloseDevice( fileHandle );
			Com_Error( ERR_DROP, "replays not supported" );
		}
		CloseDevice( fileHandle );
	}
}

qboolean G_LoadWeapons( SaveGame *save )
{
	int numWeapons;
	int weapIndex;
	char name[256];

	SaveMemory_LoadRead( &numWeapons, sizeof( numWeapons ), save );
	for ( weapIndex = 1; weapIndex <= numWeapons; weapIndex++ )
	{
		ReadCStyleString( name, sizeof( name ), save );
		if ( BG_GetWeaponIndexForName( name, G_RegisterWeapon ) != weapIndex )
		{
			Com_Printf( "Weapon index mismatch for '%s'\n", name );
			return qfalse;
		}
	}

	G_LoadItems( save );
	return qtrue;
}

void G_InitLoadGame( SaveGame *save )
{
	G_LoadInitConfigstrings( save );
}

static void G_LoadMainState( SaveGame *save )
{
	int i;
	int size;
	gentity_t *ent;
	gclient_t *cl;
	int entSavePos;
	int scrSavePos;
	MemoryFile *memFile;
	SaveMemoryAddress startBuf;
	SaveMemoryAddress animTreeSavePos;

	G_FreeEntities();
	HudElem_DestroyAll();
	G_FreePathnodesScriptInfo();
	G_FreeVehiclePathsScriptInfo();
	Scr_ShutdownSystem( 1, 1 );
	G_ClearPersistent();

	memFile = SaveMemory_GetMemoryFile( save );
	startBuf = SaveMemory_GetCurrentAddress( save );
	level.initializing = qtrue;

	SaveMemory_LoadRead( &entSavePos, sizeof( entSavePos ), save );
	SaveMemory_LoadRead( &scrSavePos, sizeof( scrSavePos ), save );

	SaveMemory_LoadRead( &level.time, sizeof( level.time ), save );
	SaveMemory_LoadRead( &level.framenum, sizeof( level.framenum ), save );
	SaveMemory_LoadRead( &level.framePos, sizeof( level.framePos ), save );
	SaveMemory_LoadRead( &level.soundAliasFirst, sizeof( level.soundAliasFirst ), save );
	SaveMemory_LoadRead( &level.soundAliasLast, sizeof( level.soundAliasLast ), save );
	SaveMemory_LoadRead( &level.changelevel, sizeof( level.changelevel ), save );
	SaveMemory_LoadRead( &level.exitTime, sizeof( level.exitTime ), save );
	SaveMemory_LoadRead( &level.savePersist, sizeof( level.savePersist ), save );
	SaveMemory_LoadRead( &level.bMissionSuccess, sizeof( level.bMissionSuccess ), save );
	SaveMemory_LoadRead( &level.bMissionFailed, sizeof( level.bMissionFailed ), save );
	SaveMemory_LoadRead( g_nextMap, sizeof( g_nextMap ), save );
	SaveMemory_LoadRead( &level.bPlayerIgnoreRadiusDamageLatched, sizeof( level.bPlayerIgnoreRadiusDamageLatched ), save );

	G_LoadDvars( save );
	SaveMemory_LoadRead( g_hudelems, MAX_HUDELEMENTS * sizeof( game_hudelem_t ), save );

	SaveMemory_LoadRead( &level.fFogOpaqueDist, sizeof( level.fFogOpaqueDist ), save );
	SaveMemory_LoadRead( &level.fFogOpaqueDistSqrd, sizeof( level.fFogOpaqueDistSqrd ), save );
	SaveMemory_LoadRead( &level.bDrawCompassFriendlies, sizeof( level.bDrawCompassFriendlies ), save );

	SaveMemory_LoadRead( &i, sizeof( i ), save );
	Dvar_SetInt( g_gameskill, i );
	SaveMemory_LoadRead( &i, sizeof( i ), save );
	Dvar_SetInt( g_player_maxhealth, i );
	SaveMemory_LoadRead( &i, sizeof( i ), save );
	Dvar_SetInt( g_player_deathInvulnerableTime, i );

	Sentient_ReadGlob( save );
	CL_ArchiveClientState( memFile );

	if ( SaveMemory_GetBufferSize( startBuf, SaveMemory_GetCurrentAddress( save ), save ) != entSavePos )
		Com_Error( ERR_DROP, "\x15G_LoadGame: read underrun" );

	SaveMemory_SetLoadPosition( save, startBuf + scrSavePos );
	Scr_LoadPre( 1, save );
	animTreeSavePos = SaveMemory_GetCurrentAddress( save );
	SaveMemory_SetLoadPosition( save, startBuf + entSavePos );

	ReadPathNodes( save );
	ReadBadPlaces( save );

	SaveMemory_LoadRead( &level.num_entities, sizeof( level.num_entities ), save );

	SaveMemory_LoadRead( &i, sizeof( i ), save );
	size = i;
	while ( 1 )
	{
		SaveMemory_LoadRead( &i, sizeof( i ), save );
		if ( i < 0 )
			break;
		if ( i >= MAX_GENTITIES )
			Com_Error( ERR_DROP, "\x15G_LoadGame: entitynum out of range (%i, MAX = %i)", i, MAX_GENTITIES );
		ReadEntity( &g_entities[i], size, save );
	}

	level.firstFreeEnt = NULL;
	level.lastFreeEnt = NULL;
	for ( i = 1; i < level.num_entities; i++ )
	{
		ent = &g_entities[i];
		if ( ent->r.inuse )
			continue;
		if ( level.lastFreeEnt )
			level.lastFreeEnt->nextFree = ent;
		else
			level.firstFreeEnt = ent;
		level.lastFreeEnt = ent;
		level.lastFreeEnt->nextFree = NULL;
	}

	SaveMemory_LoadRead( &i, sizeof( i ), save );
	size = i;
	while ( 1 )
	{
		SaveMemory_LoadRead( &i, sizeof( i ), save );
		if ( i < 0 )
			break;
		if ( i > 1 )
			Com_Error( ERR_DROP, "\x15G_LoadGame: clientnum out of range" );
		cl = &level.clients[i];
		if ( cl->pers.connected == CON_DISCONNECTED )
			Com_Error( ERR_DROP, "\x15G_LoadGame: client mis-match in savegame" );
		ReadClient( cl, size, save );
	}

	SaveMemory_LoadRead( &i, sizeof( i ), save );
	size = i;
	for ( i = 0; i < 32; i++ )
		ReadActor( &level.actors[i], size, save );

	SaveMemory_LoadRead( &i, sizeof( i ), save );
	size = i;
	for ( i = 0; i < 33; i++ )
		ReadSentient( &level.sentients[i], size, save );

	SaveMemory_LoadRead( &i, sizeof( i ), save );
	size = i;
	for ( i = 0; i < 64; i++ )
		ReadVehicle( &level.vehicles[i], size, save );
	G_LoadVehicleInfo( save );

	SaveMemory_LoadRead( &i, sizeof( i ), save );
	size = i;
	for ( i = 0; i < MAX_TURRETS; i++ )
		ReadTurretInfo( &level.turrets[i], size, save );

	for ( i = 0; i < 64; i++ )
	{
		SaveMemory_LoadRead( &g_scr_data.actorCorpseInfo[i].entnum, sizeof( g_scr_data.actorCorpseInfo[i].entnum ), save );
		if ( g_scr_data.actorCorpseInfo[i].entnum != -1 )
			SaveMemory_LoadRead( &g_scr_data.actorCorpseInfo[i].proneInfo, sizeof( g_scr_data.actorCorpseInfo[i].proneInfo ), save );
	}
	level.actorCorpseCount = 64;

	SaveMemory_LoadRead( &level.pendingTriggerListSize, sizeof( level.pendingTriggerListSize ), save );
	SaveMemory_LoadRead( level.pendingTriggerList, level.pendingTriggerListSize * sizeof( level.pendingTriggerList[0] ), save );

	G_LoadWeaponCue( save );
	CG_LoadWeaponInfo( save );
	CG_LoadViewInfo( save );
	CL_LoadServerCommands( save );
	SV_LoadServerCommands( save );
	G_LoadConfigstrings( CS_OBJECTIVES, 16, save );
	G_LoadConfigstrings( CS_HINTSTRINGS, MAX_HINTSTRINGS, save );

	SaveMemory_SetLoadPosition( save, animTreeSavePos );
	for ( i = 0; i < 32; i++ )
		XAnimLoadAnimTree( g_scr_data.actorXAnimTrees[i], memFile );
	for ( i = 0; i < 64; i++ )
		XAnimLoadAnimTree( g_scr_data.actorCorpseInfo[i].tree, memFile );
	for ( i = 0; i < MAX_GENTITIES; i++ )
	{
		ent = &g_entities[i];
		if ( ent->r.inuse && ent->pAnimTree )
			XAnimLoadAnimTree( ent->pAnimTree, memFile );
	}
	CG_LoadViewModelAnimTrees( save );

	if ( SaveMemory_GetRemainingLoadSize( save ) )
		Com_Error( ERR_DROP, "\x15G_LoadGame: read underrun" );

	Scr_LoadShutdown();

	SV_LocateGameData( level.gentities, level.num_entities, sizeof( gentity_t ), &level.clients->ps, sizeof( gclient_t ) );
	level.initializing = qfalse;
}

void G_LoadGame( int checksum, SaveGame *save )
{
	int scr_checksum[3];
	int randomSeed;
	int saveChecksum;
	const SaveHeader *header;

	header = SaveMemory_GetHeader( save );
	if ( header->isUsingScriptChecksum )
	{
		Scr_GetChecksum( scr_checksum );
		if ( scr_checksum[0] != header->scrCheckSum[0] || scr_checksum[1] != header->scrCheckSum[1] || scr_checksum[2] != header->scrCheckSum[2] )
			Com_Error( ERR_DROP, "\x15G_LoadGame: savegame '%s' was saved with different script files\n%s", header->filename, header->buildNumber );
	}

	saveChecksum = SaveMemory_CalculateChecksum( save );
	if ( header->saveCheckSum != saveChecksum )
		G_SaveError( ERR_DROP, "\x15The save file has become corrupted.\n", header->buildNumber );

	G_LoadMainState( save );
	SaveMemory_FinalizeLoad( save );

	randomSeed = G_GetRandomSeed();
	CM_LinkWorld();
	G_UpdateAllEntities();
	G_srand( randomSeed );

	SV_GetUsercmd( 0, &level.clients->pers.cmd );
	UpdateClientDeltaAngles( level.clients );
}

qboolean G_LoadErrorCleanup()
{
	SaveGame *savegame;
	SaveGame *savedemo;

	savegame = SaveMemory_GetSaveHandle( SAVE_GAME_HANDLE );
	savedemo = SaveMemory_GetSaveHandle( SAVE_DEMO_HANDLE );
	if ( !SaveMemory_IsLoading( savegame ) && !SaveMemory_IsLoading( savedemo ) )
		return qfalse;

	Com_InitDObj();
	SaveMemory_CleanupSaveMemory();
	return qtrue;
}

void PersWriteClient( gclient_t *cl, SaveGame *save )
{
	const ignoreField_t *field;
	int i;
	int iCount;

	for ( field = gclientPersFields; field->len; field++ )
		SaveMemory_SaveWrite( (byte *)cl + field->ofs, field->len, save );

	WriteWeaponIndex( cl->ps.weapon, save );
	WriteWeaponIndex( cl->ps.offHandIndex, save );

	iCount = 0;
	for ( i = 1; i <= BG_GetNumWeapons(); i++ )
	{
		if ( Com_BitCheck( cl->ps.weapons, i ) )
			iCount++;
	}
	SaveMemory_SaveWrite( &iCount, sizeof( iCount ), save );
	for ( i = 1; i <= BG_GetNumWeapons(); i++ )
	{
		if ( Com_BitCheck( cl->ps.weapons, i ) )
			WriteWeaponIndex( i, save );
	}

	iCount = 0;
	for ( i = 1; i <= BG_GetNumWeapons(); i++ )
	{
		if ( Com_BitCheck( cl->ps.weaponrechamber, i ) )
			iCount++;
	}
	SaveMemory_SaveWrite( &iCount, sizeof( iCount ), save );
	for ( i = 1; i <= BG_GetNumWeapons(); i++ )
	{
		if ( Com_BitCheck( cl->ps.weaponrechamber, i ) )
			WriteWeaponIndex( i, save );
	}

	for ( i = 0; i < ARRAY_COUNT( cl->ps.weaponslots ); i++ )
		WriteWeaponIndex( cl->ps.weaponslots[i], save );

	for ( i = 1; i < BG_GetNumAmmoTypes(); i++ )
	{
		if ( cl->ps.ammo[i] )
		{
			SaveMemory_SaveWrite( &cl->ps.ammo[i], sizeof( cl->ps.ammo[i] ), save );
			WriteCStyleString( BG_GetAmmoTypeName( i ), 256, save );
		}
	}
	iCount = 0;
	SaveMemory_SaveWrite( &iCount, sizeof( iCount ), save );

	for ( i = 1; i < BG_GetNumAmmoClips(); i++ )
	{
		if ( cl->ps.ammoclip[i] )
		{
			SaveMemory_SaveWrite( &cl->ps.ammoclip[i], sizeof( cl->ps.ammoclip[i] ), save );
			WriteCStyleString( BG_GetAmmoClipName( i ), 256, save );
		}
	}
	iCount = 0;
	SaveMemory_SaveWrite( &iCount, sizeof( iCount ), save );
}

static void PersReadClient( gclient_t *cl, SaveGame *save )
{
	const ignoreField_t *field;
	char szString[256];
	int i;
	int iCount;
	int weapon;

	for ( field = gclientPersFields; field->len; field++ )
		SaveMemory_LoadRead( (byte *)cl + field->ofs, field->len, save );

	cl->ps.weapon = ReadWeaponIndex( save );
	cl->ps.offHandIndex = ReadWeaponIndex( save );
	G_SelectWeaponIndex( cl->ps.clientNum, cl->ps.weapon );
	G_SetEquippedOffHand( cl->ps.clientNum, cl->ps.offHandIndex );

	cl->ps.weapons[0] = 0;
	cl->ps.weapons[1] = 0;
	SaveMemory_LoadRead( &iCount, sizeof( iCount ), save );
	for ( i = 0; i < iCount; i++ )
	{
		weapon = ReadWeaponIndex( save );
		Com_BitSet( cl->ps.weapons, weapon );
		RegisterItem( weapon, qtrue );
	}

	cl->ps.weaponrechamber[0] = 0;
	cl->ps.weaponrechamber[1] = 0;
	SaveMemory_LoadRead( &iCount, sizeof( iCount ), save );
	for ( i = 0; i < iCount; i++ )
	{
		weapon = ReadWeaponIndex( save );
		Com_BitSet( cl->ps.weaponrechamber, weapon );
		RegisterItem( weapon, qtrue );
	}

	for ( i = 0; i < 8; i++ )
		cl->ps.weaponslots[i] = ReadWeaponIndex( save );

	for ( i = 0; i < BG_GetNumAmmoTypes(); i++ )
		cl->ps.ammo[i] = 0;
	while ( 1 )
	{
		SaveMemory_LoadRead( &iCount, sizeof( iCount ), save );
		if ( !iCount )
			break;
		ReadCStyleString( szString, sizeof( szString ), save );
		i = BG_GetAmmoTypeForName( szString );
		if ( i )
			cl->ps.ammo[i] = iCount;
	}

	for ( i = 0; i < BG_GetNumAmmoClips(); i++ )
		cl->ps.ammoclip[i] = 0;
	while ( 1 )
	{
		SaveMemory_LoadRead( &iCount, sizeof( iCount ), save );
		if ( !iCount )
			break;
		ReadCStyleString( szString, sizeof( szString ), save );
		i = BG_GetAmmoClipForName( szString );
		if ( i )
			cl->ps.ammoclip[i] = iCount;
	}
}

// Original name unknown.
static void PersWriteEntity( gentity_t *ent, SaveGame *save )
{
	const ignoreField_t *field;

	for ( field = gentityPersFields; field->len; field++ )
		SaveMemory_SaveWrite( (byte *)ent + field->ofs, field->len, save );
}

// Original name unknown.
static void PersReadEntity( gentity_t *ent, SaveGame *save )
{
	const ignoreField_t *field;

	for ( field = gentityPersFields; field->len; field++ )
		SaveMemory_LoadRead( (byte *)ent + field->ofs, field->len, save );
}

void G_ClearPersistent()
{
	if ( persistentDataGlob.buffer )
	{
		Z_Free( persistentDataGlob.buffer );
		persistentDataGlob.buffer = NULL;
		persistentDataGlob.size = 0;
	}
}

void G_SavePersistent( const char *nextmap )
{
	int persid;
	int saveByteCount;
	SaveMemoryAddress startBuf;
	SaveMemoryAddress endBuf;
	SaveGame *save;

	save = SaveMemory_GetSaveHandle( SAVE_PERSISTENT_HANDLE );
	SaveMemory_InitializeTempSave( save );
	startBuf = SaveMemory_GetCurrentAddress( save );

	SaveMemory_SaveWrite( nextmap, 64, save );

	persid = Sys_Milliseconds() + G_rand();
	SaveMemory_SaveWrite( &persid, sizeof( persid ), save );
	legacyHacks->persid = persid;

	PersWriteEntity( g_entities, save );
	PersWriteClient( level.clients, save );

	endBuf = SaveMemory_GetCurrentAddress( save );
	saveByteCount = SaveMemory_GetBufferSize( startBuf, endBuf, save );

	persistentDataGlob.buffer = (byte *)Z_Malloc( saveByteCount );
	memcpy( persistentDataGlob.buffer, SaveMemory_GetBodyBuffer( save ), saveByteCount );
	persistentDataGlob.size = saveByteCount;

	SaveMemory_FinalizeSave( save );
}

void G_LoadPersistent()
{
	char mapstr[64];
	int persid;
	SaveGame *save;

	if ( !persistentDataGlob.buffer )
		return;

	save = SaveMemory_GetSaveHandle( SAVE_PERSISTENT_HANDLE );
	SaveMemory_InitializeLoadFromBuffer( save, persistentDataGlob.buffer, persistentDataGlob.size );

	SaveMemory_LoadRead( mapstr, sizeof( mapstr ), save );
	if ( !I_stricmp( Dvar_GetString( "mapname" ), mapstr ) )
	{
		SaveMemory_LoadRead( &persid, sizeof( persid ), save );
		if ( persid == legacyHacks->persid )
		{
			PersReadEntity( g_entities, save );
			PersReadClient( level.clients, save );
			if ( SaveMemory_GetRemainingLoadSize( save ) )
				Com_Error( ERR_DROP, "\x15G_LoadPersistent: read underrun" );
		}
	}

	SaveMemory_FinalizeLoad( save );
	legacyHacks->persid = 0;
}
