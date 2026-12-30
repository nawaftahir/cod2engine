#include "../qcommon/qcommon.h"
#include "server.h"

void SV_DirectConnect( void )
{
	client_t *cl;
	gentity_t *ent;

	Com_DPrintf( "SVC_DirectConnect ()\n" );

	cl = svs.clients;
	memset( cl, 0, sizeof( *cl ) );

	ent = SV_GentityNum( 0 );
	cl->gentity = ent;
	cl->netchan.outgoingSequence = 1;
	SV_InitReliableCommandsForClient( cl );
	cl->state = CS_CONNECTED;
	cl->lastUsercmd.serverTime = G_GetTime();
}

void SV_SendClientGameState( client_t *client )
{
	CL_ParseGamestate( sv.configstrings );
}

void SV_SendGameState( void )
{
	SV_SendClientGameState( svs.clients );
}

/*
==================
SV_ClientEnterWorld
==================
*/
void SV_ClientEnterWorld( client_t *client )
{
	gentity_t *ent;

	ClientConnect( 0 );

	// set up the entity for the client
	ent = SV_GentityNum( client - svs.clients );
	client->gentity = ent;
}

float SV_FX_GetVisibility( const float *start, const float *end )
{
	return FX_GetServerVisibility( start, end );
}

void SV_ExecuteClientCommand( const char *s )
{
	ClientCommand( 0, s );
}

void SV_ClientThink( usercmd_t *cmd )
{
	svs.clients->lastUsercmd = *cmd;
	ClientThink( 0 );
}

entityState_t *SV_GetEntityState( int entnum )
{
	return &SV_GentityNum( entnum )->s;
}

void SV_TrackPlayerDied( void )
{
	svs.playerDeaths++;
}

void SV_AddToPlayerScore( int amount )
{
	svs.playerScore += amount;
}
