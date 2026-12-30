#include "g_local.h"

/*
===================
Svcmd_EntityList_f
===================
*/
void Svcmd_EntityList_f()
{
	int e;
	gentity_t *check;

	check = g_entities + 1;
	for ( e = 1; e < level.num_entities; e++, check++ )
	{
		if ( !check->r.inuse )
			continue;

		Com_Printf( "%3i: ", e );
		Com_Printf( "'%s'", G_GetEntityTypeName( check ) );
		if ( check->classname )
			Com_Printf( ", '%s'", SL_ConvertToString( check->classname ) );
		Com_Printf( "\n" );
	}
}

/*
=================
ConsoleCommand
=================
*/
qboolean ConsoleCommand()
{
	char cmd[MAX_TOKEN_CHARS];

	SV_Cmd_ArgvBuffer( 0, cmd, sizeof( cmd ) );

	if ( I_stricmp( cmd, "entitylist" ) == 0 )
	{
		Svcmd_EntityList_f();
		return qtrue;
	}

	return qfalse;
}
