#include "g_local.h"

void Cmd_Echo_f();

/*
==================
CheatsOkInternal
==================
*/
static qboolean CheatsOkInternal( gentity_t *ent )
{
	if ( !g_cheats->current.boolean )
	{
		SV_GameSendServerCommand( ent - g_entities, va( "print \"GAME_CHEATSNOTENABLED\"" ) );
		return qfalse;
	}
	if ( ent->health <= 0 )
	{
		SV_GameSendServerCommand( ent - g_entities, va( "print \"GAME_MUSTBEALIVECOMMAND\"" ) );
		return qfalse;
	}
	return qtrue;
}

/*
==================
CheatsOk
==================
*/
qboolean CheatsOk( gentity_t *ent )
{
	return CheatsOkInternal( ent );
}

/*
==================
ConcatArgs
==================
*/
char *ConcatArgs( int start )
{
	int i, c, tlen;
	static char line[MAX_STRING_CHARS];
	int len;
	char arg[MAX_STRING_CHARS];

	len = 0;
	c = SV_Cmd_Argc();
	for ( i = start ; i < c ; i++ )
	{
		SV_Cmd_ArgvBuffer( i, arg, sizeof( arg ) );
		tlen = strlen( arg );
		if ( len + tlen >= MAX_STRING_CHARS - 1 )
		{
			break;
		}
		memcpy( line + len, arg, tlen );
		len += tlen;
		if ( i != c - 1 )
		{
			line[len] = ' ';
			len++;
		}
	}

	line[len] = 0;

	return line;
}

/*
==================
SanitizeString

Remove case and control characters
==================
*/
void SanitizeString( char *in, char *out )
{
	while ( *in )
	{
		if ( *in == 27 )
		{
			in += 2;		// skip color code
			continue;
		}
		if ( *in < 32 )
		{
			in++;
			continue;
		}
		*out++ = tolower( *in++ );
	}

	*out = 0;
}

/*
==================
G_setfog
==================
*/
void G_setfog( const char *fogstring )
{
	float fNear;
	float fFar;
	float fDensity;
	vec3_t clr;
	float time;

	SV_GameSendServerCommand( -1, va( "fog %s", fogstring ) );

	level.fFogOpaqueDist = FLT_MAX;
	level.fFogOpaqueDistSqrd = FLT_MAX;

	if ( sscanf( fogstring, "%f %f %f %f %f %f %f", &fNear, &fFar, &fDensity, &clr[0], &clr[1], &clr[2], &time ) != 7 )
		return;

	if ( fDensity >= 1.0f )
	{
		level.fFogOpaqueDist = ( fFar - fNear ) * 0.828f + fNear;
		level.fFogOpaqueDistSqrd = Square( level.fFogOpaqueDist );
	}
}

/*
=================
Cmd_Fogswitch_f
=================
*/
void Cmd_Fogswitch_f()
{
	G_setfog( ConcatArgs( 1 ) );
}

/*
=================
Cmd_SetSoundLength_f
=================
*/
void Cmd_SetSoundLength_f()
{
	char argv[256];
	int entnum;
	int msec;
	gentity_t *ent;

	if ( SV_Cmd_Argc() != 3 )
	{
		Com_Error( ERR_DROP, "\x15'sl' client command received with %i parameters instead of 2", SV_Cmd_Argc() );
		return;
	}

	SV_Cmd_ArgvBuffer( 1, argv, sizeof( argv ) );
	entnum = atoi( argv );
	SV_Cmd_ArgvBuffer( 2, argv, sizeof( argv ) );
	msec = atoi( argv );

	if ( entnum < 0 || entnum >= MAX_GENTITIES )
	{
		Com_Error( ERR_DROP, "\x15'sl' client command received with entnum %i", entnum );
		return;
	}

	if ( level.gentities[entnum].snd_wait.duration < msec )
		level.gentities[entnum].snd_wait.duration = msec;
}

/*
=================
Cmd_Give_f
=================
*/
void Cmd_Give_f( gentity_t *ent )
{
	char *name;
	char *amt;
	gitem_t *it;
	int weapIndex;
	qboolean give_all;
	gentity_t *it_ent;
	int amount;
	int oldWeapon;

	if ( !CheatsOk( ent ) )
	{
		return;
	}

	amt = ConcatArgs(2);
	amount = atoi(amt);
	name = ConcatArgs(1);

	if ( !name || !strlen(name) )
	{
		return;
	}

	// give all?
	if ( !I_stricmp(name, "all") )
	{
		give_all = qtrue;
	}
	else
	{
		give_all = qfalse;
	}

	// give health
	if ( give_all || !I_strnicmp(name, "health", 6) )
	{
		if ( amount )
		{
			ent->health += amount;
		}
		else
		{
			ent->client->ps.stats[STAT_MAX_HEALTH] = g_player_maxhealth->current.integer;
			ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
		}

		if ( !give_all )
		{
			return;
		}
	}
	// give weapons
	if ( give_all || !I_stricmp(name, "weapons") )
	{
		CL_IgnorePrecacheErrors();
		level.initializing = qtrue;

		oldWeapon = ent->client->ps.weaponslots[SLOT_PRIMARYB];

		BG_TakePlayerWeapon(&ent->client->ps, ent->client->ps.weaponslots[SLOT_PRIMARY]);
		BG_TakePlayerWeapon(&ent->client->ps, ent->client->ps.weaponslots[SLOT_PRIMARYB]);

		for ( weapIndex = 1; weapIndex <= BG_GetNumWeapons(); weapIndex++ )
		{
			if ( BG_DoesWeaponRequireSlot(weapIndex) )
			{
				if ( weapIndex > oldWeapon && BG_IsAnyEmptyPrimaryWeaponSlot(&ent->client->ps) )
				{
					G_GivePlayerWeapon(&ent->client->ps, weapIndex);
				}
			}
			else
			{
				G_GivePlayerWeapon(&ent->client->ps, weapIndex);
			}
		}

		for ( weapIndex = 1; BG_IsAnyEmptyPrimaryWeaponSlot(&ent->client->ps) && weapIndex <= BG_GetNumWeapons(); weapIndex++ )
		{
			if ( BG_DoesWeaponRequireSlot(weapIndex) )
			{
				G_GivePlayerWeapon(&ent->client->ps, weapIndex);
			}
		}

		level.initializing = qfalse;

		if ( !give_all )
		{
			return;
		}
	}
	// give ammo
	if ( give_all || !I_strnicmp(name, "ammo", 4) )
	{
		if ( amount )
		{
			if ( ent->client->ps.weapon )
			{
				Add_Ammo(ent, ent->client->ps.weapon, amount, qtrue);
			}
		}
		else
		{
			for ( weapIndex = 1; weapIndex <= BG_GetNumWeapons(); weapIndex++ )
			{
				Add_Ammo(ent, weapIndex, 998, qtrue);
			}
		}

		if ( !give_all )
		{
			return;
		}
	}
	// give allammo
	if ( !I_strnicmp(name, "allammo", 7) && amount )
	{
		for ( weapIndex = 1; weapIndex <= BG_GetNumWeapons(); weapIndex++ )
		{
			Add_Ammo(ent, weapIndex, amount, qtrue);
		}

		if ( !give_all )
		{
			return;
		}
	}
	// give item
	if ( !give_all )
	{
		it = G_FindItem(name);

		if ( !it )
		{
			return;
		}

		level.initializing = qtrue;

		it_ent = G_Spawn();
		VectorCopy(ent->r.currentOrigin, it_ent->r.currentOrigin);

		G_GetItemClassname(it, &it_ent->classname);
		G_SpawnItem(it_ent, it);

		it_ent->active = qtrue;
		Touch_Item(it_ent, ent, qtrue);
		it_ent->active = qfalse;

		if ( it_ent->r.inuse )
		{
			G_FreeEntity(it_ent);
		}

		level.initializing = qfalse;
	}
}

/*
=================
Cmd_Take_f
=================
*/
void Cmd_Take_f( gentity_t *ent )
{
	char *name;
	char *amt;
	int weapIndex;
	qboolean take_all;
	int amount;

	if ( !CheatsOk( ent ) )
	{
		return;
	}

	amt = ConcatArgs(2);
	amount = atoi(amt);
	name = ConcatArgs(1);

	if ( !name || !strlen(name) )
	{
		return;
	}

	// take all?
	if ( !I_stricmp(name, "all") )
	{
		take_all = qtrue;
	}
	else
	{
		take_all = qfalse;
	}

	// take health
	if ( take_all || !I_strnicmp(name, "health", 6) )
	{
		if ( amount )
		{
			ent->health -= amount;

			if ( ent->health < 1 )
			{
				ent->health = 1;
			}
		}
		else
		{
			ent->health = 1;
		}

		if ( !take_all )
		{
			return;
		}
	}
	// take weapons
	if ( take_all || !I_stricmp(name, "weapons") )
	{
		for ( weapIndex = 1; weapIndex <= BG_GetNumWeapons(); weapIndex++ )
		{
			BG_TakePlayerWeapon(&ent->client->ps, weapIndex);

			ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)] = 0;
			ent->client->ps.ammoclip[BG_ClipForWeapon(weapIndex)] = 0;
		}

		if ( ent->client->ps.weapon )
		{
			ent->client->ps.weapon = WP_NONE;
			G_SelectWeaponIndex(ent - g_entities, WP_NONE);
		}

		if ( !take_all )
		{
			return;
		}
	}
	// take ammo
	if ( take_all || !I_strnicmp(name, "ammo", 4) )
	{
		if ( amount )
		{
			if ( ent->client->ps.weapon )
			{
				weapIndex = ent->client->ps.weapon;
				ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)] -= amount;

				if ( ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)] < 0 )
				{
					ent->client->ps.ammoclip[BG_ClipForWeapon(weapIndex)] += ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)];
					ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)] = 0;

					if ( ent->client->ps.ammoclip[BG_ClipForWeapon(weapIndex)] < 0 )
					{
						ent->client->ps.ammoclip[BG_ClipForWeapon(weapIndex)] = 0;
					}
				}
			}
		}
		else
		{
			for ( weapIndex = 1; weapIndex <= BG_GetNumWeapons(); weapIndex++ )
			{
				ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)] = 0;
				ent->client->ps.ammoclip[BG_ClipForWeapon(weapIndex)] = 0;
			}
		}

		if ( !take_all )
		{
			return;
		}
	}
	// take allammo
	if ( !I_strnicmp(name, "allammo", 7) && amount )
	{
		for ( weapIndex = 1; weapIndex <= BG_GetNumWeapons(); weapIndex++ )
		{
			ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)] -= amount;

			if ( ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)] < 0 )
			{
				ent->client->ps.ammoclip[BG_ClipForWeapon(weapIndex)] += ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)];
				ent->client->ps.ammo[BG_AmmoForWeapon(weapIndex)] = 0;

				if ( ent->client->ps.ammoclip[BG_ClipForWeapon(weapIndex)] < 0 )
				{
					ent->client->ps.ammoclip[BG_ClipForWeapon(weapIndex)] = 0;
				}
			}
		}

		if ( !take_all )
		{
			return;
		}
	}
}

/*
==================
Cmd_God_f

Sets client to godmode

argv(0) god
==================
*/
void Cmd_God_f( gentity_t *ent )
{
	const char *msg;

	if ( !CheatsOk( ent ) )
	{
		return;
	}

	ent->flags ^= FL_GODMODE;
	msg = ( ent->flags & FL_GODMODE ) ? "GAME_GODMODE_ON" : "GAME_GODMODE_OFF";

	SV_GameSendServerCommand( ent - g_entities, va( "print \"%s\"", msg ) );
}

/*
==================
Cmd_DemiGod_f
==================
*/
void Cmd_DemiGod_f( gentity_t *ent )
{
	const char *msg;

	if ( !CheatsOk( ent ) )
	{
		return;
	}

	ent->flags ^= FL_DEMI_GODMODE;
	msg = ( ent->flags & FL_DEMI_GODMODE ) ? "GAME_DEMI_GODMODE_ON" : "GAME_DEMI_GODMODE_OFF";

	SV_GameSendServerCommand( ent - g_entities, va( "print \"%s\"", msg ) );
}

/*
==================
Cmd_Notarget_f

Sets client to notarget

argv(0) notarget
==================
*/
void Cmd_Notarget_f( gentity_t *ent )
{
	const char *msg;

	if ( !CheatsOk( ent ) )
	{
		return;
	}

	ent->flags ^= FL_NOTARGET;
	if ( !( ent->flags & FL_NOTARGET ) )
		msg = "GAME_NOTARGETOFF";
	else
		msg = "GAME_NOTARGETON";

	SV_GameSendServerCommand( ent - g_entities, va( "print \"%s\"", msg ) );
}

/*
==================
Cmd_Noclip_f
==================
*/
void Cmd_Noclip_f( gentity_t *ent )
{
	const char *msg;

	if ( !CheatsOk( ent ) )
	{
		return;
	}

	if ( ent->client->noclip )
	{
		msg = "GAME_NOCLIPOFF";
	}
	else
	{
		msg = "GAME_NOCLIPON";
	}
	ent->client->noclip = !ent->client->noclip;

	SV_GameSendServerCommand( ent - g_entities, va( "print \"%s\"", msg ) );
}

/*
==================
Cmd_UFO_f
==================
*/
void Cmd_UFO_f( gentity_t *ent )
{
	const char *msg;

	if ( !CheatsOk( ent ) )
	{
		return;
	}

	if ( ent->client->ufo )
	{
		msg = "GAME_UFOOFF";
	}
	else
	{
		msg = "GAME_UFOON";
	}
	ent->client->ufo = !ent->client->ufo;

	SV_GameSendServerCommand( ent - g_entities, va( "print \"%s\"", msg ) );
}

/*
=================
Cmd_Kill_f
=================
*/
void Cmd_Kill_f( gentity_t *ent )
{
	if ( g_reloading->current.integer )
		return;

	ent->flags &= ~( FL_GODMODE | FL_DEMI_GODMODE );
	ent->client->ps.stats[STAT_HEALTH] = ent->health = 0;

	player_die( ent, ent, ent, 100000, MOD_SUICIDE, WP_NONE, NULL, HITLOC_NONE );
}

/*
==================
Cmd_Where_f
==================
*/
void Cmd_Where_f( gentity_t *ent )
{
	if ( !ent->client )
		return;

	SV_GameSendServerCommand( ent - g_entities, va( "print \"\x15%s\"", vtos( ent->client->ps.origin ) ) );
}

/*
=================
Cmd_SetViewpos_f
=================
*/
void Cmd_SetViewpos_f( gentity_t *ent )
{
	vec3_t origin;
	vec3_t angles;
	char buffer[MAX_TOKEN_CHARS];
	int i;

	if ( !CheatsOkInternal( ent ) )
	{
		SV_GameSendServerCommand( ent - g_entities, "print \"GAME_CHEATSNOTENABLED\"" );
		return;
	}
	if ( SV_Cmd_Argc() != 5 )
	{
		SV_GameSendServerCommand( ent - g_entities, "print \"GAME_USAGE\x15: setviewpos x y z yaw\n\"" );
		return;
	}

	VectorClear( angles );
	for ( i = 0; i < 3; i++ )
	{
		SV_Cmd_ArgvBuffer( i + 1, buffer, sizeof( buffer ) );
		origin[i] = atof( buffer );
	}

	SV_Cmd_ArgvBuffer( 4, buffer, sizeof( buffer ) );
	angles[YAW] = atof( buffer );
	origin[2] -= ent->client->ps.viewHeightCurrent;

	TeleportPlayer( ent, origin, angles );
}

/*
=================
Cmd_JumpToNode_f
=================
*/
void Cmd_JumpToNode_f( gentity_t *ent )
{
	char buffer[MAX_TOKEN_CHARS];
	int nodenum;
	pathnode_t *pNode;
	vec3_t angles;

	if ( !CheatsOkInternal( ent ) )
	{
		SV_GameSendServerCommand( ent - g_entities, "print \"GAME_CHEATSNOTENABLED\"" );
		return;
	}
	if ( SV_Cmd_Argc() != 2 )
	{
		SV_GameSendServerCommand( ent - g_entities, "print \"GAME_USAGE\x15: jumptonode nodenum\n\"" );
		return;
	}

	SV_Cmd_ArgvBuffer( 1, buffer, sizeof( buffer ) );
	nodenum = atoi( buffer );
	if ( nodenum < 0 || nodenum >= Path_NodeCount() )
	{
		SV_GameSendServerCommand( ent - g_entities, va( "print \"\x15nodenum must be >= 0 and < %i\n\"", Path_NodeCount() ) );
		return;
	}

	pNode = Path_ConvertIndexToNode( nodenum );
	angles[PITCH] = 0;
	angles[YAW] = pNode->constant.fAngle;
	angles[ROLL] = 0;

	TeleportPlayer( ent, pNode->constant.vOrigin, angles );
}

/*
=================
Cmd_InterruptCamera_f
=================
*/
void Cmd_InterruptCamera_f( gentity_t *ent )
{
}

/*
=================
Cmd_DropWeapon_f
=================
*/
void Cmd_DropWeapon_f( gentity_t *pSelf )
{
	if ( !CheatsOkInternal( pSelf ) )
		return;

	if ( Drop_Weapon( pSelf, pSelf->s.weapon, 0 ) )
		G_AddEvent( pSelf, EV_NOAMMO, 0 );
}

/*
=================
Cmd_MenuResponse_f
=================
*/
void Cmd_MenuResponse_f( gentity_t *pEnt )
{
	int iMenuIndex;
	char szMenuName[MAX_TOKEN_CHARS];
	char szResponse[MAX_TOKEN_CHARS];

	if ( SV_Cmd_Argc() != 3 )
	{
		szMenuName[0] = 0;
		strcpy( szResponse, "bad" );
	}
	else
	{
		SV_Cmd_ArgvBuffer( 1, szMenuName, sizeof( szMenuName ) );
		iMenuIndex = atoi( szMenuName );
		if ( iMenuIndex >= 0 && iMenuIndex < MAX_SCRIPT_MENUS )
			SV_GetConfigstring( iMenuIndex + CS_SCRIPT_MENUS, szMenuName, sizeof( szMenuName ) );

		SV_Cmd_ArgvBuffer( 2, szResponse, sizeof( szResponse ) );
	}

	Scr_AddString( szResponse );
	Scr_AddString( szMenuName );
	Scr_Notify( pEnt, scr_const.menuresponse, 2 );
}

/*
=================
Cmd_PrintEntities_f
=================
*/
void Cmd_PrintEntities_f()
{
	G_PrintEntities();
}

/*
=================
ClientCommand
=================
*/
void ClientCommand( int clientNum, const char *s )
{
	gentity_t *ent;
	char cmd[MAX_TOKEN_CHARS];

	ent = &g_entities[clientNum];

	SV_Cmd_TokenizeString( s );
	SV_Cmd_ArgvBuffer( 0, cmd, sizeof( cmd ) );

	if ( I_stricmp( cmd, "fogswitch" ) == 0 )
	{
		Cmd_Fogswitch_f();
		return;
	}

	if ( I_stricmp( cmd, "mr" ) == 0 )
	{
		Cmd_MenuResponse_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "sl" ) == 0 )
	{
		Cmd_SetSoundLength_f();
		return;
	}

	if ( I_stricmp( cmd, "give" ) == 0 )
	{
		Cmd_Give_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "take" ) == 0 )
	{
		Cmd_Take_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "god" ) == 0 )
	{
		Cmd_God_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "demigod" ) == 0 )
	{
		Cmd_DemiGod_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "notarget" ) == 0 )
	{
		Cmd_Notarget_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "noclip" ) == 0 )
	{
		Cmd_Noclip_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "ufo" ) == 0 )
	{
		Cmd_UFO_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "kill" ) == 0 )
	{
		Cmd_Kill_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "where" ) == 0 )
	{
		Cmd_Where_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "cameraInterrupt" ) == 0 )
	{
		Cmd_InterruptCamera_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "setviewpos" ) == 0 )
	{
		Cmd_SetViewpos_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "jumptonode" ) == 0 )
	{
		Cmd_JumpToNode_f( ent );
		return;
	}

	if ( I_stricmp( cmd, "ai" ) == 0 && CheatsOkInternal( ent ) )
	{
		Cmd_AI_f();
		return;
	}

	if ( I_stricmp( cmd, "echo" ) == 0 )
	{
		Cmd_Echo_f();
		return;
	}

	if ( I_stricmp( cmd, "printentities" ) == 0 )
	{
		Cmd_PrintEntities_f();
		return;
	}

	if ( I_stricmp( cmd, "dropweapon" ) == 0 )
	{
		Cmd_DropWeapon_f( ent );
		return;
	}

	SV_GameSendServerCommand( clientNum, va( "print \"GAME_UNKNOWNCLIENTCOMMAND\x15%s\"", cmd ) );
}
