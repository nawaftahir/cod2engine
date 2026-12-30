#include "../qcommon/qcommon.h"
#include "server.h"

/*
==================
SV_WriteSnapshotToClient
==================
*/
static void SV_WriteSnapshotToClient( client_t *client, msg_t *msg )
{
	playerState_t *ps;
	int i;

	ps = &client->frames[0];

	MSG_WriteByte( msg, svc_snapshot );

	// send over the current server time so the client can drift
	// its view of time to try to match
	MSG_WriteLong( msg, G_GetTime() );

	MSG_WriteByte( msg, svs.snapFlagServerBit );

	// delta encode the playerstate
	MSG_WriteDeltaPlayerstate( msg, ps );

	for ( i = 0; i < sv.entityNumbers.numSnapshotEntities; i++ )
		MSG_WriteBits( msg, sv.entityNumbers.snapshotEntities[i], GENTITYNUM_BITS );

	MSG_WriteBits( msg, ENTITYNUM_NONE, GENTITYNUM_BITS );
}

/*
==================
SV_UpdateServerCommandsToClient
==================
*/
static void SV_UpdateServerCommandsToClient( client_t *client )
{
	CL_ParseCommandString( &client->reliableCommands );
	client->reliableCommands.header.sent = client->reliableCommands.header.sequence;
	client->reliableCommands.header.rover = 0;
}

/*
===============
SV_AddEntToSnapshot
===============
*/
static void SV_AddEntToSnapshot( int entnum )
{
	sv.entityNumbers.snapshotEntities[sv.entityNumbers.numSnapshotEntities] = entnum;
	sv.entityNumbers.numSnapshotEntities++;
}

/*
===============
SV_AddEntitiesVisibleFromPoint
===============
*/
static void SV_AddEntitiesVisibleFromPoint( int clientNum )
{
	int entnum;
	gentity_t *ent;

	// during an error shutdown message we may need to transmit
	// the shutdown message after the server has shutdown, so
	// specfically check for it
	if ( !sv.state )
		return;

	for ( entnum = 0; entnum < sv.num_entities; entnum++ )
	{
		ent = SV_GentityNum( entnum );

		// never send entities that aren't linked in
		if ( !ent->r.linked )
			continue;

		// entities can be flagged to explicitly not be sent to the client
		if ( ent->r.svFlags & SVF_NOCLIENT )
			continue;

		// don't add ourselves, because this goes separately
		if ( entnum == clientNum )
			continue;

		SV_AddEntToSnapshot( entnum );
	}
}

/*
=============
SV_BuildClientSnapshot

Decides which entities are going to be visible to the client, and
copies off the playerstate and the entity numbers.
=============
*/
static void SV_BuildClientSnapshot( client_t *client )
{
	playerState_t *frame;
	int clientNum;

	if ( !client->gentity )
		return;

	// this is the frame we are creating
	frame = &client->frames[0];

	// clear everything in this snapshot
	sv.entityNumbers.numSnapshotEntities = 0;

	// grab the current playerState_t
	*frame = *SV_GameClientNum( client - svs.clients );

	// never send client's own entity, because it can
	// be regenerated from the playerstate
	clientNum = frame->clientNum;
	if ( clientNum < 0 || clientNum >= MAX_GENTITIES )
		Com_Error( ERR_DROP, "\x15" "SV_BuildClientSnapshot: bad gEnt" );

	SV_AddEntitiesVisibleFromPoint( clientNum );
}

/*
===============
SV_SendMessageToClient
===============
*/
static void SV_SendMessageToClient( msg_t *msg, client_t *client )
{
	int serverMessageSequence;

	MSG_WriteByte( msg, svc_EOF );

	serverMessageSequence = client->netchan.outgoingSequence;
	client->netchan.outgoingSequence++;

	CL_PacketEvent( msg, serverMessageSequence );
}

/*
=======================
SV_BuildAndSendClientSnapshot
=======================
*/
static void SV_BuildAndSendClientSnapshot( client_t *client )
{
	byte msg_buf[MAX_MSGLEN];
	msg_t msg;

	// build the snapshot
	SV_BuildClientSnapshot( client );

	MSG_Init( &msg, msg_buf, sizeof( msg_buf ) );

	// send over all the relevant entity and player state
	SV_WriteSnapshotToClient( client, &msg );

	// check for overflow
	if ( msg.overflowed )
		Com_Error( ERR_DROP, "\x15" "msg overflowed" );

	SV_SendMessageToClient( &msg, client );
}

/*
=======================
SV_SendClientMessages
=======================
*/
void SV_SendClientMessages( void )
{
	client_t *client;

	if ( CL_DemoPlaying() )
		return;

	G_SendClientMessages();

	client = svs.clients;
	SV_UpdateServerCommandsToClient( client );

	client = svs.clients;
	SV_BuildAndSendClientSnapshot( client );
}
