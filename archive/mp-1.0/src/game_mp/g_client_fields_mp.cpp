#include "../qcommon/qcommon.h"
#include "../server_mp/server.h"
#include "g_shared.h"

extern const game_client_field_t g_client_fields[];

void ClientScr_ReadOnly( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetSessionTeam( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_GetSessionTeam( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetSessionState( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_GetSessionState( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetMaxHealth( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetScore( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetSpectatorClient( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetStatusIcon( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_GetStatusIcon( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetHeadIcon( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_GetHeadIcon( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetHeadIconTeam( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_GetHeadIconTeam( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetArchiveTime( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_GetArchiveTime( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_SetPSOffsetTime( gclient_t *pSelf, const game_client_field_t *pField );
void ClientScr_GetPSOffsetTime( gclient_t *pSelf, const game_client_field_t *pField );
void GScr_AddFieldsForClient();
void Scr_SetClientField( gclient_t *client, int offset );
void Scr_GetClientField( gclient_t *client, int offset );

void ClientScr_ReadOnly( gclient_t *pSelf, const game_client_field_t *pField )
{
	assert(pSelf);
	assert(pField);
	Scr_Error(va("player field %s is read-only", pField->name));
}

void ClientScr_SetSessionTeam( gclient_t *pSelf, const game_client_field_t *pField )
{
	unsigned short newTeam;

	assert(pSelf);
	newTeam = Scr_GetConstString(0);

	if ( newTeam == scr_const.axis )
	{
		pSelf->sess.cs.team = TEAM_AXIS;
	}
	else if ( newTeam == scr_const.allies )
	{
		pSelf->sess.cs.team = TEAM_ALLIES;
	}
	else if ( newTeam == scr_const.spectator )
	{
		pSelf->sess.cs.team = TEAM_SPECTATOR;
	}
	else if ( newTeam == scr_const.none )
	{
		pSelf->sess.cs.team = TEAM_FREE;
	}
	else
	{
		Scr_Error(va("'%s' is an illegal sessionteam string. Must be allies, axis, none, or spectator.", SL_ConvertToString(newTeam)));
	}

	assert(pSelf - level.clients < level.maxclients);

	ClientUserinfoChanged(pSelf - level.clients);
	CalculateRanks();
}

void ClientScr_GetSessionTeam( gclient_t *pSelf, const game_client_field_t *pField )
{
	assert(pSelf);

	switch ( pSelf->sess.cs.team )
	{
	case TEAM_ALLIES:
		Scr_AddConstString(scr_const.allies);
		break;
	case TEAM_AXIS:
		Scr_AddConstString(scr_const.axis);
		break;
	case TEAM_SPECTATOR:
		Scr_AddConstString(scr_const.spectator);
		break;
	case TEAM_FREE:
		Scr_AddConstString(scr_const.none);
		break;
	default:
		break;
	}
}

void ClientScr_SetSessionState( gclient_t *pSelf, const game_client_field_t *pField )
{
	unsigned short newState;

	assert(pSelf);
	assert(pSelf->sess.connected != CON_DISCONNECTED);

	newState = Scr_GetConstString(0);

	if ( newState == scr_const.playing )
	{
		pSelf->sess.sessionState = SESS_STATE_PLAYING;
	}
	else if ( newState == scr_const.dead )
	{
		pSelf->sess.sessionState = SESS_STATE_DEAD;
	}
	else if ( newState == scr_const.spectator )
	{
		pSelf->sess.sessionState = SESS_STATE_SPECTATOR;
	}
	else if ( newState == scr_const.intermission )
	{
		pSelf->ps.eFlags ^= EF_TELEPORT_BIT;
		pSelf->sess.sessionState = SESS_STATE_INTERMISSION;
	}
	else
	{
		Scr_Error(va("'%s' is an illegal sessionstate string. Must be playing, dead, spectator, or intermission.", SL_ConvertToString(newState)));
	}
}

void ClientScr_GetSessionState( gclient_t *pSelf, const game_client_field_t *pField )
{
	assert(pSelf);
	assert(pSelf->sess.connected != CON_DISCONNECTED);

	switch ( pSelf->sess.sessionState )
	{
	case SESS_STATE_PLAYING:
		Scr_AddConstString(scr_const.playing);
		break;
	case SESS_STATE_DEAD:
		Scr_AddConstString(scr_const.dead);
		break;
	case SESS_STATE_SPECTATOR:
		Scr_AddConstString(scr_const.spectator);
		break;
	case SESS_STATE_INTERMISSION:
		Scr_AddConstString(scr_const.intermission);
		break;
	default:
		break;
	}
}

void ClientScr_SetMaxHealth( gclient_t *pSelf, const game_client_field_t *pField )
{
	gentity_t *ent;

	assert(pSelf);
	pSelf->sess.maxHealth = Scr_GetInt(0);

	if ( pSelf->sess.maxHealth < 1 )
		pSelf->sess.maxHealth = 1;

	if ( pSelf->ps.stats[STAT_HEALTH] > pSelf->sess.maxHealth )
		pSelf->ps.stats[STAT_HEALTH] = pSelf->sess.maxHealth;

	ent = &g_entities[pSelf - level.clients];
	ent->health = pSelf->ps.stats[STAT_HEALTH];
	pSelf->ps.stats[STAT_MAX_HEALTH] = pSelf->sess.maxHealth;
}

void ClientScr_SetScore( gclient_t *pSelf, const game_client_field_t *pField )
{
	int score;

	assert(pSelf);
	score = Scr_GetInt(0);
	pSelf->sess.score = score;
	CalculateRanks();
}

void ClientScr_SetSpectatorClient( gclient_t *pSelf, const game_client_field_t *pField )
{
	int iNewSpectatorClient;

	assert(pSelf);
	iNewSpectatorClient = Scr_GetInt(0);

	if ( iNewSpectatorClient < -1 || iNewSpectatorClient >= MAX_CLIENTS )
		Scr_Error("spectatorclient can only be set to -1, or a valid client number");

	pSelf->sess.forceSpectatorClient = iNewSpectatorClient;
}

void ClientScr_SetStatusIcon( gclient_t *pSelf, const game_client_field_t *pField )
{
	const char *pszIcon;

	assert(pSelf);
	pszIcon = Scr_GetString(0);
	pSelf->sess.status_icon = GScr_GetStatusIconIndex(pszIcon);
}

void ClientScr_GetStatusIcon( gclient_t *pSelf, const game_client_field_t *pField )
{
	char szConfigString[MAX_STRING_CHARS];

	assert(pSelf);
	assert(pSelf->sess.status_icon >= 0 && pSelf->sess.status_icon <= MAX_STATUS_ICONS);

	if ( !pSelf->sess.status_icon )
	{
		Scr_AddString("");
		return;
	}

	SV_GetConfigstring(CS_STATUS_ICONS - 1 + pSelf->sess.status_icon, szConfigString, sizeof(szConfigString));
	Scr_AddString(szConfigString);
}

void ClientScr_SetHeadIcon( gclient_t *pSelf, const game_client_field_t *pField )
{
	const char *pszIcon;
	gentity_t *pEnt;

	assert(pSelf);
	assert(pSelf - level.clients >= 0 && pSelf - level.clients < level.maxclients);

	pEnt = &g_entities[pSelf - level.clients];
	pszIcon = Scr_GetString(0);
	pEnt->s.iHeadIcon = GScr_GetHeadIconIndex(pszIcon);
}

void ClientScr_GetHeadIcon( gclient_t *pSelf, const game_client_field_t *pField )
{
	gentity_t *ent;
	char szConfigString[MAX_STRING_CHARS];

	assert(pSelf);
	assert(pSelf - level.clients >= 0 && pSelf - level.clients < level.maxclients);

	ent = &g_entities[pSelf - level.clients];

	if ( !ent->s.iHeadIcon )
	{
		Scr_AddString("");
		return;
	}

	if ( ent->s.iHeadIcon <= MAX_HEADICONS )
	{
		SV_GetConfigstring(CS_HEAD_ICONS - 1 + ent->s.iHeadIcon, szConfigString, sizeof(szConfigString));
		Scr_AddString(szConfigString);
	}
}

void ClientScr_SetHeadIconTeam( gclient_t *pSelf, const game_client_field_t *pField )
{
	unsigned short sTeam;
	gentity_t *pEnt;

	assert(pSelf);
	assert(pSelf - level.clients >= 0 && pSelf - level.clients < level.maxclients);

	pEnt = &g_entities[pSelf - level.clients];
	sTeam = Scr_GetConstString(0);

	if ( sTeam == scr_const.none )
	{
		pEnt->s.iHeadIconTeam = TEAM_FREE;
	}
	else if ( sTeam == scr_const.allies )
	{
		pEnt->s.iHeadIconTeam = TEAM_ALLIES;
	}
	else if ( sTeam == scr_const.axis )
	{
		pEnt->s.iHeadIconTeam = TEAM_AXIS;
	}
	else if ( sTeam != scr_const.spectator )
	{
		pEnt->s.iHeadIconTeam = TEAM_SPECTATOR;
	}
	else
	{
		Scr_Error(va("'%s' is an illegal head icon team string. Must be none, allies, axis, or spectator.", SL_ConvertToString(sTeam)));
	}
}

void ClientScr_GetHeadIconTeam( gclient_t *pSelf, const game_client_field_t *pField )
{
	gentity_t *ent;

	assert(pSelf);
	assert(pSelf - level.clients >= 0 && pSelf - level.clients < level.maxclients);

	ent = &g_entities[pSelf - level.clients];

	switch ( ent->s.iHeadIconTeam )
	{
	case TEAM_AXIS:
		Scr_AddConstString(scr_const.axis);
		break;
	case TEAM_ALLIES:
		Scr_AddConstString(scr_const.allies);
		break;
	case TEAM_SPECTATOR:
		Scr_AddConstString(scr_const.spectator);
		break;
	default:
		Scr_AddConstString(scr_const.none);
		break;
	}
}

void ClientScr_SetArchiveTime( gclient_t *pSelf, const game_client_field_t *pField )
{
	assert(pSelf);
	pSelf->sess.archiveTime = (int)(Scr_GetFloat(0) * 1000.0f);
}

void ClientScr_GetArchiveTime( gclient_t *pSelf, const game_client_field_t *pField )
{
	assert(pSelf);
	Scr_AddFloat((float)pSelf->sess.archiveTime * 0.001f);
}

void ClientScr_SetPSOffsetTime( gclient_t *pSelf, const game_client_field_t *pField )
{
	assert(pSelf);
	pSelf->sess.psOffsetTime = Scr_GetInt(0);
}

void ClientScr_GetPSOffsetTime( gclient_t *pSelf, const game_client_field_t *pField )
{
	assert(pSelf);
	Scr_AddInt(pSelf->sess.archiveTime);
}

void GScr_AddFieldsForClient()
{
	const game_client_field_t *f;

	for ( f = g_client_fields; f->name; f++ )
	{
		assert(!((f - g_client_fields) & ENTFIELD_MASK));
		assert((f - g_client_fields) == (unsigned short)( f - g_client_fields ));

		Scr_AddClassField(CLASS_NUM_ENTITY, f->name, (unsigned short)((f - g_client_fields) | ENTFIELD_CLIENT));
	}
}

void Scr_SetClientField( gclient_t *client, int offset )
{
	const game_client_field_t *f;

	assert(client);
	assert(static_cast<unsigned int>( offset ) < ARRAY_COUNT( g_client_fields ) - 1);
	assert(offset >= 0);

	f = &g_client_fields[offset];

	if ( f->setter )
	{
		f->setter(client, f);
	}
	else
	{
		assert(f->ofs);
		Scr_SetGenericField((byte *)client, f->type, f->ofs);
	}
}

void Scr_GetClientField( gclient_t *client, int offset )
{
	const game_client_field_t *f;

	assert(client);
	assert(static_cast<unsigned int>( offset ) < ARRAY_COUNT( g_client_fields ) - 1);
	assert(offset >= 0);

	f = &g_client_fields[offset];

	if ( f->getter )
	{
		f->getter(client, f);
	}
	else
	{
		assert(f->ofs);
		Scr_GetGenericField((byte *)client, f->type, f->ofs);
	}
}


static const game_client_field_t g_client_fields[] =
{
	{ "name", CFOFS( sess.cs.name ), F_LSTRING, ClientScr_ReadOnly, NULL },
	{ "sessionteam", 0, F_STRING, ClientScr_SetSessionTeam, ClientScr_GetSessionTeam },
	{ "sessionstate", 0, F_STRING, ClientScr_SetSessionState, ClientScr_GetSessionState },
	{ "maxhealth", CFOFS( sess.maxHealth ), F_INT, ClientScr_SetMaxHealth, NULL },
	{ "score", CFOFS( sess.score ), F_INT, ClientScr_SetScore, NULL },
	{ "deaths", CFOFS( sess.deaths ), F_INT, NULL, NULL },
	{ "statusicon", 0, F_STRING, ClientScr_SetStatusIcon, ClientScr_GetStatusIcon },
	{ "headicon", 0, F_STRING, ClientScr_SetHeadIcon, ClientScr_GetHeadIcon },
	{ "headiconteam", 0, F_STRING, ClientScr_SetHeadIconTeam, ClientScr_GetHeadIconTeam },
	{ "spectatorclient", CFOFS( sess.forceSpectatorClient ), F_INT, ClientScr_SetSpectatorClient, NULL },
	{ "archivetime", CFOFS( sess.archiveTime ), F_FLOAT, ClientScr_SetArchiveTime, ClientScr_GetArchiveTime },
	{ "psoffsettime", CFOFS( sess.psOffsetTime ), F_INT, ClientScr_SetPSOffsetTime, ClientScr_GetPSOffsetTime },
	{ "pers", CFOFS( sess.scriptPersId ), F_OBJECT, ClientScr_ReadOnly, NULL },
	{ NULL, 0, F_INT, NULL, NULL }
};

