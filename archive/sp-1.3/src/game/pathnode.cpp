#include "../qcommon/qcommon.h"
#include "../script/script_public.h"
#include "../server/server.h"
#include "g_shared.h"
#include "g_local.h"
#include "pathnode.h"
#include "actor.h"
#include "actor_badplace.h"
#include "actor_navigation.h"
#include "sentient.h"
#include "savememory.h"

#include <algorithm>

/*
Original names unknown, these are descriptive:
NodeTypeCanHavePriority, Path_ReadOnly, Path_NonNegativeFloat, G_SetPathnodeScriptVariable,
GScr_SetDynamicPathnodeField, G_ParsePathnodeScriptField, G_ParsePathnodeScriptFields, node_droptofloor,
NodeVisCacheEntry, ExpandedNodeVisCacheEntry, Path_InitLinkCounts, Path_InitLinkInfoArray,
Path_FindNodeOfType, Path_GetNodeOrigin, Path_GetNodeAngles, Path_ConnectPath, Path_DisconnectPath
*/

#define PATHNODE_CLASSNUM 2
#define PATH_MAX_DISCONNECTS 0x800
#define PATH_MAX_NEAREST 64

#define NODE_INVALID_TIME 5000
#define NODE_RELINQUISH_TIME 5000
#define NODE_CLAIMED 0x7fffffff

#define MASK_NODE_DROP ( CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_MONSTERCLIP | CONTENTS_UNKNOWN )

#define NODEOFS( x ) ( (int)&( ( (pathnode_t *)0 )->constant.x ) )

struct nodeField_t
{
	const char *name;
	int ofs;
	fieldtype_t type;
	void (*getter)( pathnode_t *node, int offset );
};

struct NodeTypeToName
{
	nodeType type;
	const char *name;
};

const char *nodeStringTable[NODE_NUMTYPES] =
{
	"BAD NODE",
	"Path",
	"Cover Stand",
	"Cover Crouch",
	"Cover Crouch Window",
	"Cover Prone",
	"Cover Right",
	"Cover Left",
	"Cover Wide Right",
	"Cover Wide Left",
	"Conceal Stand",
	"Conceal Crouch",
	"Conceal Prone",
	"Reacquire",
	"Balcony",
	"Scripted",
	"Begin",
	"End",
	"Turret"
};


static const vec4_t nodeColorTable[NODE_NUMTYPES] =
{
	{ 1, 0, 0, 1 },
	{ 1, 0, 1, 1 },
	{ 0, 0.54f, 0.66f, 1 },
	{ 0, 0.93f, 0.72f, 1 },
	{ 0, 0.7f, 0.5f, 1 },
	{ 0, 0.6f, 0.46f, 1 },
	{ 0.85f, 0.85f, 0.1f, 1 },
	{ 1, 0.7f, 0, 1 },
	{ 0.75f, 0.75f, 0, 1 },
	{ 0.75f, 0.53f, 0.38f, 1 },
	{ 0, 0, 1, 1 },
	{ 0, 0, 0.75f, 1 },
	{ 0, 0, 0.5f, 1 },
	{ 0.52f, 0.52f, 0.6f, 1 },
	{ 0.5f, 0.5f, 0, 1 },
	{ 0.72f, 0.72f, 0.83f, 1 },
	{ 0.5f, 0.6f, 0.5f, 1 },
	{ 0.6f, 0.5f, 0.5f, 1 },
	{ 0, 0.93f, 0.72f, 1 }
};

static nodeField_t fields[] =
{
	{ "targetname", NODEOFS( targetname ), F_STRING },
	{ "target", NODEOFS( target ), F_STRING },
	{ "animscript", NODEOFS( animscript ), F_STRING },
	{ "script_linkname", NODEOFS( script_linkName ), F_STRING },
	{ "script_noteworthy", NODEOFS( script_noteworthy ), F_STRING },
	{ "origin", NODEOFS( vOrigin ), F_VECTOR },
	{ "angles", NODEOFS( fAngle ), F_VECTORHACK },
	{ "radius", NODEOFS( fRadius ), F_FLOAT },
	{ "spawnflags", NODEOFS( spawnflags ), F_SHORT },
	{ "type", NODEOFS( type ), F_INT, Path_GetType },
	{ NULL }
};

static NodeTypeToName priorityAllowedNodes[] =
{
	{ NODE_TURRET, "NODE_TURRET" },
	{ NODE_COVER_STAND, "NODE_COVER_STAND" },
	{ NODE_COVER_CROUCH, "NODE_COVER_CROUCH" },
	{ NODE_COVER_PRONE, "NODE_COVER_PRONE" },
	{ NODE_CONCEALMENT_STAND, "NODE_CONCEALMENT_STAND" },
	{ NODE_CONCEALMENT_CROUCH, "NODE_CONCEALMENT_CROUCH" },
	{ NODE_CONCEALMENT_PRONE, "NODE_CONCEALMENT_PRONE" },
	{ NODE_COVER_RIGHT, "NODE_COVER_RIGHT" },
	{ NODE_COVER_LEFT, "NODE_COVER_LEFT" }
};

static const vec3_t disconnectMins = { -15, -15, 18 };
static const vec3_t disconnectMaxs = { 15, 15, 72 };
static const float NODE_DROP_DIST = 256.0f;
extern const float path_unusedFloat64;
const float path_unusedFloat64 = 64.0f;

ALIGNED(128) pathlocal_t g_path;
static path_t *debugPath;
// Unused; original name unknown.
int marker_pathnode;

extern void CL_GetViewPos( vec3_t pos );
static void Path_RelinquishNode( sentient_t *claimer, int timeUntilRelinquished );

/*
==============
NodeTypeCanHavePriority
==============
*/
static bool NodeTypeCanHavePriority( nodeType type )
{
	int i;

	for ( i = 0; i < ARRAY_COUNT( priorityAllowedNodes ); i++ )
	{
		if ( type == priorityAllowedNodes[i].type )
		{
			return true;
		}
	}

	return false;
}

/*
==============
Scr_SetNodePriority
==============
*/
void Scr_SetNodePriority()
{
	pathnode_t *node;
	int enable;
	int i;

	if ( Scr_GetNumParam() != 2 )
	{
		Scr_Error( "Illegal call to setnodepriority" );
		return;
	}

	node = Scr_GetPathnode( 0 );
	enable = Scr_GetInt( 1 );

	if ( !NodeTypeCanHavePriority( node->constant.type ) )
	{
		Scr_Error( "Cannot enable disable priority for this node type. Priority can only be set for :" );

		for ( i = 0; i < ARRAY_COUNT( priorityAllowedNodes ); i++ )
		{
			Scr_Error( priorityAllowedNodes[i].name );
		}
	}

	if ( enable )
	{
		node->constant.spawnflags |= PNF_PRIORITY;
	}
	else
	{
		node->constant.spawnflags &= ~PNF_PRIORITY;
	}
}

/*
==============
Scr_IsNodeOccupied
==============
*/
void Scr_IsNodeOccupied()
{
	pathnode_t *node;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error( "illegal call to isnodeoccupied()" );
		return;
	}

	node = Scr_GetPathnode( 0 );
	Scr_AddBool( level.time <= node->dynamic.iFreeTime );
}

/*
==============
Scr_SetTurretNode
==============
*/
void Scr_SetTurretNode()
{
	pathnode_t *node;
	gentity_t *ent;

	if ( Scr_GetNumParam() != 2 )
	{
		Scr_Error( "Wrong number of arguments to setturretnode" );
		return;
	}

	node = Scr_GetPathnode( 0 );

	if ( node->constant.type != NODE_TURRET )
	{
		Scr_Error( "Can only set arc angle for node_turret" );
		return;
	}

	ent = Scr_GetEntity( 1 );

	if ( !ent->pTurretInfo )
	{
		Scr_Error( "Entity is not a turret" );
	}

	node->dynamic.turretEntNumber = ent->s.number;
}

/*
==============
Scr_UnsetTurretNode
==============
*/
void Scr_UnsetTurretNode()
{
	pathnode_t *node;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error( " USAGE : Must have a node_turret as a parameter." );
		return;
	}

	node = Scr_GetPathnode( 0 );

	if ( node->constant.type != NODE_TURRET )
	{
		Scr_Error( "Can only do this call for node_turret" );
		return;
	}

	node->dynamic.turretEntNumber = -1;
}

/*
==============
TurretNode_GetAngles
==============
*/
void TurretNode_GetAngles( const pathnode_t *node, float *angleMin, float *angleMax )
{
	gentity_t *ent;

	if ( node->dynamic.turretEntNumber < 0 )
	{
		*angleMin = 315;
		*angleMax = 45;
		return;
	}

	ent = &g_entities[node->dynamic.turretEntNumber];
	*angleMin = AngleNormalize360( ent->pTurretInfo->arcmin[1] );
	*angleMax = AngleNormalize360( ent->pTurretInfo->arcmax[1] );
}

/*
==============
TurretNode_HasTurret
==============
*/
bool TurretNode_HasTurret( const pathnode_t *node )
{
	if ( node->dynamic.turretEntNumber < 0 )
	{
		return false;
	}

	return g_entities[node->dynamic.turretEntNumber].pTurretInfo != NULL;
}

/*
==============
Path_ReadOnly
==============
*/
static void Path_ReadOnly( int offset )
{
	Scr_Error( va( "pathnode property '%s' is read-only", fields[offset].name ) );
}

/*
==============
Path_NonNegativeFloat
==============
*/
void Path_NonNegativeFloat( pathnode_t *node, int offset )
{
	float value;

	value = Scr_GetFloat( 0 );

	if ( value < 0 )
	{
		value = 0;

		if ( node->constant.targetname )
		{
			Scr_Error( va( "pathnode property '%s' must be non-negative\n", fields[offset].name ) );
		}
		else
		{
			// Original bug: the two messages are swapped, so the name is always NULL here
			Scr_Error( va( "pathnode property '%s' must be non-negative for pathnode '%s'\n", fields[offset].name, SL_ConvertToString( node->constant.targetname ) ) );
		}
	}

	*(float *)( (byte *)node + fields[offset].ofs ) = value;
}

/*
==============
Path_GetType
==============
*/
void Path_GetType( pathnode_t *node, int offset )
{
	Scr_AddString( nodeStringTable[node->constant.type] );
}

/*
==============
Scr_SetPathnodeField
==============
*/
void Scr_SetPathnodeField( int entnum, int offset )
{
	Path_ReadOnly( offset );
}

/*
==============
Scr_GetPathnodeField
==============
*/
void Scr_GetPathnodeField( int entnum, int offset )
{
	nodeField_t *f;
	pathnode_t *node;

	f = &fields[offset];
	node = &g_path.Nodes[entnum];

	if ( f->getter )
	{
		f->getter( node, offset );
	}
	else
	{
		Scr_GetGenericField( (byte *)node, f->type, f->ofs );
	}
}

/*
==============
GScr_SetDynamicPathnodeField
==============
*/
static void GScr_SetDynamicPathnodeField( pathnode_t *node, unsigned int index );

/*
==============
G_SetPathnodeScriptVariable
==============
*/
static void G_SetPathnodeScriptVariable( const char *key, const char *value, pathnode_t *node )
{
	unsigned int index;
	int type;

	index = Scr_FindField( key, &type );

	if ( !index )
	{
		return;
	}

	switch ( type )
	{
	case VAR_STRING:
		Scr_AddString( value );
		break;
	case VAR_FLOAT:
		Scr_AddFloat( atof( value ) );
		break;
	case VAR_INTEGER:
		Scr_AddInt( atoi( value ) );
		break;
	default:
		return;
	}

	GScr_SetDynamicPathnodeField( node, index );
}

/*
==============
GScr_SetDynamicPathnodeField
==============
*/
static void GScr_SetDynamicPathnodeField( pathnode_t *node, unsigned int index )
{
	Scr_SetDynamicEntityField( node - g_path.Nodes, PATHNODE_CLASSNUM, index );
}

/*
==============
G_ParsePathnodeScriptField
==============
*/
static void G_ParsePathnodeScriptField( const char *key, const char *value, pathnode_t *node )
{
	nodeField_t *f;

	for ( f = fields; f->name; f++ )
	{
		if ( !I_stricmp( f->name, key ) )
		{
			return;
		}
	}

	G_SetPathnodeScriptVariable( key, value, node );
}

/*
==============
G_ParsePathnodeScriptFields
==============
*/
static void G_ParsePathnodeScriptFields( pathnode_t *node )
{
	int i;

	for ( i = 0; i < level.spawnVar.numSpawnVars; i++ )
	{
		G_ParsePathnodeScriptField( level.spawnVar.spawnVars[i][0], level.spawnVar.spawnVars[i][1], node );
	}
}

/*
==============
node_droptofloor
==============
*/
static void node_droptofloor( pathnode_t *node )
{
	trace_t trace;
	vec3_t vOrigin;
	vec3_t dropMins;
	vec3_t dropMaxs;
	vec3_t startpos;
	vec3_t endpos;

	VectorCopy( node->constant.vOrigin, vOrigin );
	VectorSet( endpos, vOrigin[0], vOrigin[1], vOrigin[2] - NODE_DROP_DIST );
	VectorSet( startpos, vOrigin[0], vOrigin[1], vOrigin[2] + 1 );
	VectorSet( dropMins, -15, -15, 0 );
	VectorSet( dropMaxs, 15, 15, 30 );

	SV_Trace( &trace, startpos, dropMins, dropMaxs, endpos, ENTITYNUM_NONE, MASK_NODE_DROP, qfalse, NULL, qfalse );

	if ( trace.startsolid || trace.allsolid )
	{
		Com_Printf( "^3WARNING: Pathnode (%s) at (%g %g %g) is in solid\n", nodeStringTable[node->constant.type], vOrigin[0], vOrigin[1], vOrigin[2] );
		node->constant.type = NODE_BADNODE;
		return;
	}

	if ( trace.fraction == 1.0f )
	{
		Com_Printf( "^3WARNING: Pathnode (%s) at (%g %g %g) is floating\n", nodeStringTable[node->constant.type], vOrigin[0], vOrigin[1], vOrigin[2] );
		node->constant.type = NODE_BADNODE;
		return;
	}

	Vec3Lerp( startpos, endpos, trace.fraction, startpos );
	SV_Trace( &trace, startpos, actorMins, actorMaxs, startpos, ENTITYNUM_NONE, MASK_NODE_DROP, qfalse, NULL, qfalse );

	if ( trace.startsolid || trace.allsolid )
	{
		Com_Printf( "^3WARNING: Pathnode (%s) at (%g %g %g) is in solid\n", nodeStringTable[node->constant.type], vOrigin[0], vOrigin[1], vOrigin[2] );
		node->constant.type = NODE_BADNODE;
		return;
	}

	VectorCopy( startpos, node->constant.vOrigin );
}

/*
==============
G_DropPathnodesToFloor
==============
*/
void G_DropPathnodesToFloor()
{
	int i;
	int oldContents[MAX_GENTITIES];
	gentity_t *ent;

	for ( i = 0; i < level.num_entities; i++ )
	{
		ent = &level.gentities[i];

		if ( !ent->r.inuse )
		{
			continue;
		}

		oldContents[i] = ent->r.contents;

		if ( Path_IsDynamicBlockingEntity( ent ) )
		{
			ent->r.contents = 0;
		}
	}

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		node_droptofloor( &g_path.Nodes[i] );
	}

	for ( i = 0; i < level.num_entities; i++ )
	{
		ent = &level.gentities[i];

		if ( ent->r.inuse )
		{
			ent->r.contents = oldContents[i];
		}
	}
}

/*
==============
G_SpawnPathnodeDynamic
==============
*/
void G_SpawnPathnodeDynamic()
{
	static int overCount = 0;
	pathnode_t *loadNode;
	vec3_t forward;
	const char *animscript;

	if ( !g_spawnai->current.boolean )
	{
		return;
	}

	if ( g_path.iNodeCount >= PATH_MAX_NODES )
	{
		overCount++;
		Com_Printf( "PATH_MAX_NODES (%i) exceeded.  Nodecount: %d\n", PATH_MAX_NODES, overCount + g_path.iNodeCount );
		return;
	}

	loadNode = &g_path.Nodes[g_path.iNodeCount];
	g_path.iNodeCount++;
	memset( &loadNode->transient, 0, sizeof( loadNode->transient ) );
	G_ParsePathnodeScriptFields( loadNode );
	YawVectors( loadNode->constant.fAngle, forward, NULL );
	Vector2Copy( forward, loadNode->constant.forward );

	switch ( loadNode->constant.type )
	{
	case NODE_NEGOTIATION_BEGIN:
		if ( !loadNode->constant.animscript )
		{
			Com_Printf( "^3WARNING: Pathnode (%s) at (%g %g %g) has no animscript specified\n", nodeStringTable[NODE_NEGOTIATION_BEGIN], loadNode->constant.vOrigin[0], loadNode->constant.vOrigin[1], loadNode->constant.vOrigin[2] );
			loadNode->constant.type = NODE_BADNODE;
			break;
		}

		animscript = SL_ConvertToString( loadNode->constant.animscript );
		loadNode->constant.animscriptfunc = (int)Hunk_FindDataForFile( 1, animscript );

		if ( !loadNode->constant.animscriptfunc )
		{
			Com_Printf( "^3WARNING: Pathnode (%s) at (%g %g %g) cannot find animscript '%s'\n", nodeStringTable[NODE_NEGOTIATION_BEGIN], loadNode->constant.vOrigin[0], loadNode->constant.vOrigin[1], loadNode->constant.vOrigin[2], animscript );
			loadNode->constant.type = NODE_BADNODE;
		}

		break;
	case NODE_TURRET:
		loadNode->dynamic.turretEntNumber = -1;
		break;
	}
}

/*
==============
GScr_AddFieldsForPathnode
==============
*/
void GScr_AddFieldsForPathnode()
{
	nodeField_t *f;

	for ( f = fields; f->name; f++ )
	{
		Scr_AddClassField( PATHNODE_CLASSNUM, f->name, (unsigned short)( f - fields ) );
	}
}

/*
==============
Scr_FreePathnode
==============
*/
static void Scr_FreePathnode( pathnode_t *node )
{
	Scr_FreePathnodeFields( node );
	Scr_FreeEntityNum( node - g_path.Nodes, PATHNODE_CLASSNUM );
}

/*
==============
Scr_AddPathnode
==============
*/
void Scr_AddPathnode( pathnode_t *node )
{
	Scr_AddEntityNum( node - g_path.Nodes, PATHNODE_CLASSNUM );
}

/*
==============
Scr_GetNode
==============
*/
void Scr_GetNode()
{
	nodeField_t *f;
	pathnode_t *node;
	const char *key;
	unsigned int value;
	unsigned int name;
	int offset;
	pathnode_t *pResult;

	name = Scr_GetConstString( 0 );
	key = Scr_GetString( 1 );
	offset = Scr_GetOffset( PATHNODE_CLASSNUM, key );

	if ( offset < 0 )
	{
		return;
	}

	f = &fields[offset];

	if ( f->type != F_STRING )
	{
		Scr_ParamError( 1, "key is not internally a string" );
	}

	pResult = NULL;

	node = g_path.Nodes;
	if ( g_path.Nodes < &g_path.Nodes[g_path.iNodeCount] )
	{
		do
		{
			value = *(scr_string_t *)( (byte *)node + f->ofs );

			if ( value && value == name )
			{
				if ( pResult )
				{
					Scr_Error( "getnode used with more than one node" );
				}

				pResult = node;
			}

			node++;
		} while ( node < &g_path.Nodes[g_path.iNodeCount] );
	}

	if ( pResult )
	{
		Scr_AddPathnode( pResult );
	}
}

/*
==============
Scr_GetNodeArray
==============
*/
void Scr_GetNodeArray()
{
	nodeField_t *f;
	pathnode_t *node;
	const char *key;
	unsigned int value;
	unsigned int name;
	int offset;

	name = Scr_GetConstString( 0 );
	key = Scr_GetString( 1 );
	offset = Scr_GetOffset( PATHNODE_CLASSNUM, key );

	if ( offset < 0 )
	{
		Scr_ParamError( 1, va( "key '%s' does not internally belong to nodes", key ) );
	}

	f = &fields[offset];

	if ( f->type != F_STRING )
	{
		Scr_ParamError( 1, "key is not internally a string" );
	}

	Scr_MakeArray();

	node = g_path.Nodes;
	if ( g_path.Nodes < &g_path.Nodes[g_path.iNodeCount] )
	{
		do
		{
			value = *(scr_string_t *)( (byte *)node + f->ofs );

			if ( value && value == name )
			{
				Scr_AddPathnode( node );
				Scr_AddArray();
			}

			node++;
		} while ( node < &g_path.Nodes[g_path.iNodeCount] );
	}
}

/*
==============
Scr_GetAllNodes
==============
*/
void Scr_GetAllNodes()
{
	int i;

	Scr_MakeArray();

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		Scr_AddPathnode( &g_path.Nodes[i] );
		Scr_AddArray();
	}
}

/*
==============
Scr_GetPathnode
==============
*/
pathnode_t *Scr_GetPathnode( unsigned int index )
{
	scr_entref_t entref;

	entref = Scr_GetEntityRef( index );

	if ( entref.classnum == PATHNODE_CLASSNUM )
	{
		return &g_path.Nodes[entref.entnum];
	}

	Scr_ParamError( index, "not a pathnode" );
	return NULL;
}

/*
==============
G_FreePathnodesScriptInfo
==============
*/
void G_FreePathnodesScriptInfo()
{
	pathnode_t *node;

	Path_ShutdownBadPlaces();

	node = g_path.Nodes;
	if ( g_path.Nodes < &g_path.Nodes[g_path.iNodeCount] )
	{
		do
		{
			Scr_FreeEntityNum( node - g_path.Nodes, PATHNODE_CLASSNUM );
			node++;
		} while ( node < &g_path.Nodes[g_path.iNodeCount] );
	}
}

/*
==============
Path_CompareNodesIncreasing
==============
*/
bool Path_CompareNodesIncreasing( const pathsort_t &ps1, const pathsort_t &ps2 )
{
	// nodes without links go last
	if ( !ps1.node->dynamic.wLinkCount )
	{
		if ( ps2.node->dynamic.wLinkCount )
		{
			return false;
		}
	}
	else if ( !ps2.node->dynamic.wLinkCount )
	{
		return true;
	}

	return ps1.metric < ps2.metric;
}

/*
==============
Path_ConvertNodeToIndex
==============
*/
int Path_ConvertNodeToIndex( const pathnode_t *node )
{
	return node - g_path.Nodes;
}

/*
==============
Path_ConvertIndexToNode
==============
*/
pathnode_t *Path_ConvertIndexToNode( int index )
{
	return &g_path.Nodes[index];
}

/*
==============
Path_NodeCount
==============
*/
int Path_NodeCount()
{
	return g_path.iNodeCount;
}

/*
==============
Path_Init
==============
*/
void Path_Init( qboolean restart )
{
	Path_InitStatic();

	if ( restart )
	{
		g_path.iNodeCount = 0;
	}
	else
	{
		memset( &g_path, 0, sizeof( g_path ) );
		g_path.Nodes = Path_CreateNodes();
	}

	debugPath = NULL;
	Path_InitBadPlaces();
}

/*
==============
Path_Shutdown
==============
*/
void Path_Shutdown()
{
	pathnode_t *node;

	Path_ShutdownBadPlaces();

	node = g_path.Nodes;
	if ( g_path.Nodes < &g_path.Nodes[g_path.iNodeCount] )
	{
		do
		{
			Scr_FreePathnode( node );
			node++;
		} while ( node < &g_path.Nodes[g_path.iNodeCount] );
	}

	g_path.iNodeCount = 0;

	if ( debugPath )
	{
		Z_Free( debugPath );
		debugPath = NULL;
	}

	Path_ShutdownStatic();
}

/*
==============
NodeVisCacheEntry
==============
*/
static int NodeVisCacheEntry( int iNodeNum1, int iNodeNum2 )
{
	return iNodeNum1 * g_path.iNodeCount + iNodeNum2;
}

/*
==============
ExpandedNodeVisCacheEntry
==============
*/
static int ExpandedNodeVisCacheEntry( int iNodeNum1, int iNodeNum2 )
{
	return ( iNodeNum1 - 1 ) * g_path.iNodeCount + iNodeNum2;
}

/*
==============
Path_NodesInCylinder_r
==============
*/
static void Path_NodesInCylinder_r( pathnode_tree_t *tree )
{
	pathnode_t *node;
	float distSq;
	float dx;
	float dy;
	float dz;
	int i;

	while ( tree->axis >= 0 )
	{
		const vec_t dist = g_path.circle.origin[tree->axis] - tree->dist;

		if ( dist <= g_path.circle.maxDist )
		{
			Path_NodesInCylinder_r( tree->u.child[0] );
		}

		if ( dist >= -g_path.circle.maxDist )
		{
			tree = tree->u.child[1];
			continue;
		}

		return;
	}

	{
		pathnode_t **nodes = tree->u.s.nodes;
		for ( i = 0; i < tree->u.s.nodeCount; i++ )
		{
			dx = nodes[i]->constant.vOrigin[0] - g_path.circle.origin[0];
			dy = nodes[i]->constant.vOrigin[1] - g_path.circle.origin[1];
			distSq = dx * dx + dy * dy;

			if ( distSq <= g_path.circle.maxDistSq )
			{
				node = nodes[i];
				if ( ( g_path.circle.typeFlags & ( 1 << node->constant.type ) )
					&& ( !( node->constant.spawnflags & PNF_DONTLINK ) || ( g_path.circle.typeFlags & ( 1 << NODE_BADNODE ) ) ) )
				{
					dz = node->constant.vOrigin[2] - g_path.circle.origin[2];

					if ( dz * dz > g_path.circle.maxHeightSq )
					{
						continue;
					}
					else
					{
						if ( g_path.circle.nodeCount == g_path.circle.maxNodes )
						{
							return;
						}

						g_path.circle.nodes[g_path.circle.nodeCount].node = node;
						g_path.circle.nodes[g_path.circle.nodeCount].metric = distSq;
						g_path.circle.nodeCount++;
					}
				}
			}
		}
	}
}

/*
==============
Path_NodesInCylinder
==============
*/
int Path_NodesInCylinder( const vec3_t origin, float maxDist, float maxHeight, pathsort_t *nodes, int maxNodes, int typeFlags )
{
	if ( !g_path.pNodeTree )
	{
		return 0;
	}

	VectorCopy( origin, g_path.circle.origin );
	g_path.circle.maxDist = maxDist;
	g_path.circle.maxDistSq = maxDist * maxDist;
	g_path.circle.maxHeightSq = maxHeight * maxHeight;
	g_path.circle.typeFlags = typeFlags;
	g_path.circle.nodes = nodes;
	g_path.circle.maxNodes = maxNodes;
	g_path.circle.nodeCount = 0;
	Path_NodesInCylinder_r( g_path.pNodeTree );

	return g_path.circle.nodeCount;
}

/*
==============
Path_NodesInRadius
==============
*/
int Path_NodesInRadius( const vec3_t origin, float maxDist, pathsort_t *nodes, int maxNodes, int typeFlags )
{
	return Path_NodesInCylinder( origin, maxDist, 1000000000.0f, nodes, maxNodes, typeFlags );
}

/*
==============
Path_IsDynamicBlockingEntity
==============
*/
qboolean Path_IsDynamicBlockingEntity( gentity_t *ent )
{
	return ent->flags & FL_DYNAMICPATH;
}

/*
==============
Path_IsBadPlaceLink
==============
*/
qboolean Path_IsBadPlaceLink( int iNodeNumFrom, int iNodeNumTo, team_t eTeam )
{
	pathnode_t *pFrom;
	int i;

	pFrom = &g_path.Nodes[iNodeNumFrom];

	for ( i = 0; i < pFrom->constant.wTotalLinkCount; i++ )
	{
		if ( pFrom->constant.Links[i].nodeNum == iNodeNumTo )
		{
			return pFrom->constant.Links[i].ubBadPlaceCount[eTeam] != 0;
		}
	}

	return qfalse;
}

/*
==============
Path_InitLinkCounts
==============
*/
static void Path_InitLinkCounts()
{
	int i;
	int j;
	int k;

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		g_path.Nodes[i].dynamic.wLinkCount = g_path.Nodes[i].constant.wTotalLinkCount;

		for ( j = 0; j < g_path.Nodes[i].constant.wTotalLinkCount; j++ )
		{
			for ( k = 0; k < ARRAY_COUNT( g_path.Nodes[i].constant.Links[j].ubBadPlaceCount ); k++ )
			{
				g_path.Nodes[i].constant.Links[j].ubBadPlaceCount[k] = 0;
			}
		}
	}
}

/*
==============
Path_InitLinkInfoArray
==============
*/
static void Path_InitLinkInfoArray()
{
	int i;

	if ( !g_path.pathLinkInfoArray )
	{
		g_path.pathLinkInfoArray = (PathLinkInfo *)SV_Hunk_AllocInternal( PATH_MAX_DISCONNECTS * sizeof( PathLinkInfo ) );
	}

	for ( i = 0; i < PATH_MAX_DISCONNECTS; i++ )
	{
		g_path.pathLinkInfoArray[i].prev = i ? i - 1 : PATH_MAX_DISCONNECTS - 1;
		g_path.pathLinkInfoArray[i].next = i != PATH_MAX_DISCONNECTS - 1 ? i + 1 : 0;
	}
}

/*
==============
Path_AutoDisconnectPaths
==============
*/
void Path_AutoDisconnectPaths()
{
	int i;
	gentity_t *ent;

	for ( i = 0; i < level.num_entities; i++ )
	{
		ent = &level.gentities[i];

		if ( !ent->r.inuse )
		{
			continue;
		}

		if ( Path_IsDynamicBlockingEntity( ent ) && ( ent->flags & FL_AUTO_BLOCKPATHS ) )
		{
			Path_DisconnectPathsForEntity( ent );
		}
	}
}

/*
==============
Path_InitPaths
==============
*/
void Path_InitPaths()
{
	g_path.iChainNodeCount = Path_BuildChains( &g_path.ChainNodes, &g_path.ChainNodesRev );

	if ( g_connectpaths->current.integer )
	{
		if ( level.loading == LOADING_SAVEGAME )
		{
			Com_Error( ERR_DROP, "Attempting to load save game when g_connectpaths is set" );
		}

		Path_ConnectPaths( &g_path.pPathVis, &g_path.pNodeTree );
		Path_SavePaths();

		if ( g_connectpaths->current.integer == 2 )
		{
			Cbuf_ExecuteText( EXEC_APPEND, "quit\n" );
		}
		else
		{
			Dvar_SetInt( g_connectpaths, 0 );
		}
	}
	else
	{
		Path_LoadPaths( NULL, &g_path.pPathVis, NULL, &g_path.pNodeTree );
	}

	Path_InitLinkCounts();
	Path_InitLinkInfoArray();
	Path_FindOverlappingNodes();
}

/*
==============
Path_DrawDebugNoLinks
==============
*/
void Path_DrawDebugNoLinks( const pathnode_t *node )
{
	static const vec3_t vLineDelta[2] =
	{
		{ 0.8660254f, 0.5f, 0.0f },
		{ -0.5f, 0.8660254f, 0.0f }
	};
	static const float fHalfLength = 8.0f;
	vec3_t vOrigin;
	vec3_t vStart;
	vec3_t vEnd;

	VectorCopy( node->constant.vOrigin, vOrigin );
	vOrigin[2] += 1.0f;

	VectorMA( vOrigin, fHalfLength, vLineDelta[0], vStart );
	VectorMA( vOrigin, -fHalfLength, vLineDelta[0], vEnd );
	G_DebugLine( vStart, vEnd, colorRed, qfalse, 0 );

	VectorMA( vOrigin, fHalfLength, vLineDelta[1], vStart );
	VectorMA( vOrigin, -fHalfLength, vLineDelta[1], vEnd );
	G_DebugLine( vStart, vEnd, colorRed, qfalse, 0 );
}

/*
==============
Path_DrawDebugLink
==============
*/
static void Path_DrawDebugLink( const pathnode_t *node, int i, bool bShowAll )
{
	const pathlink_t *pLink;
	pathnode_t *pOtherNode;
	int j;
	int k;
	vec3_t vSelfOrg;
	vec3_t vOtherOrg;
	vec3_t vMid;
	vec3_t vTop;
	vec3_t vBot;
	vec3_t vDir;
	int linkCount;
	int iBadDirs;
	const float *color;

	pLink = &node->constant.Links[i];
	pOtherNode = &g_path.Nodes[pLink->nodeNum];
	VectorCopy( node->constant.vOrigin, vSelfOrg );
	vSelfOrg[2] += 16;
	VectorCopy( pOtherNode->constant.vOrigin, vOtherOrg );
	vOtherOrg[2] += 16;
	linkCount = bShowAll ? pOtherNode->constant.wTotalLinkCount : pOtherNode->dynamic.wLinkCount;

	for ( j = 0; j < linkCount; j++ )
	{
		if ( &g_path.Nodes[pOtherNode->constant.Links[j].nodeNum] == node )
		{
			// draw a two way link only once
			if ( node - pOtherNode <= 0 )
			{
				return;
			}

			iBadDirs = 0;

			for ( k = ARRAY_COUNT( pLink->ubBadPlaceCount ) - 1; k >= 0; k-- )
			{
				if ( node->constant.Links[i].ubBadPlaceCount[k] )
				{
					iBadDirs |= 1;
					break;
				}
			}

			for ( k = ARRAY_COUNT( pLink->ubBadPlaceCount ) - 1; k >= 0; k-- )
			{
				if ( pOtherNode->constant.Links[j].ubBadPlaceCount[k] )
				{
					iBadDirs |= 2;
					break;
				}
			}

			G_DebugLine( vSelfOrg, vOtherOrg, !iBadDirs ? colorCyan : iBadDirs == 3 ? colorYellow : colorBlue, qtrue, 0 );

			if ( iBadDirs == 1 || iBadDirs == 2 )
			{
				VectorAdd( vSelfOrg, vOtherOrg, vMid );
				VectorScale( vMid, 0.5f, vMid );
				VectorSubtract( vSelfOrg, vOtherOrg, vDir );
				Vec3Normalize( vDir );

				if ( iBadDirs == 1 )
				{
					VectorNegate( vDir, vDir );
				}

				VectorMA( vMid, 8, vDir, vTop );
				VectorCopy( vTop, vBot );
				vTop[2] += 8;
				vBot[2] -= 8;
				G_DebugLine( vTop, vMid, colorBlue, qtrue, 0 );
				G_DebugLine( vBot, vMid, colorBlue, qtrue, 0 );
			}
			return;
		}
	}

	// one way link
	for ( k = ARRAY_COUNT( pLink->ubBadPlaceCount ) - 1; k >= 0; k-- )
	{
		if ( node->constant.Links[i].ubBadPlaceCount[k] )
		{
			break;
		}
	}

	if ( k < 0 )
	{
		color = colorRed;
	}
	else
	{
		color = colorMagenta;
	}

	G_DebugLine( vSelfOrg, vOtherOrg, color, qtrue, 0 );

	VectorAdd( vSelfOrg, vOtherOrg, vMid );
	VectorScale( vMid, 0.5f, vMid );
	VectorSubtract( vSelfOrg, vOtherOrg, vDir );
	Vec3Normalize( vDir );
	VectorMA( vMid, 8, vDir, vTop );
	VectorCopy( vTop, vBot );
	vTop[2] += 8;
	vBot[2] -= 8;
	G_DebugLine( vTop, vMid, colorRed, qfalse, 0 );
	G_DebugLine( vBot, vMid, colorRed, qfalse, 0 );
}

/*
==============
Path_DrawDebugNode
==============
*/
void Path_DrawDebugNode( const vec3_t cameraPos, const pathnode_t *node )
{
	vec3_t mins = { -16, -16, 0 };
	vec3_t maxs = { 16, 16, 16 };
	vec3_t org;
	gentity_t *player;
	float fScale;

	G_DebugBox( node->constant.vOrigin, mins, maxs, node->constant.fAngle, nodeColorTable[node->constant.type], qtrue, 0 );

	VectorAdd( node->constant.vOrigin, mins, mins );
	VectorAdd( node->constant.vOrigin, maxs, maxs );

	if ( node->constant.spawnflags & PNF_HASANGLES )
	{
		vec3_t end;
		float s;
		float c;
		const float radians = node->constant.fAngle * ( (float)M_PI / 180.0f );

		FastSinCos( radians, &s, &c );
		VectorAdd( maxs, mins, org );
		VectorScale( org, 0.5f, org );
		end[0] = c * 16 + org[0];
		end[1] = s * 16 + org[1];
		end[2] = org[2];
		G_DebugLine( org, end, nodeColorTable[node->constant.type], qtrue, 0 );
	}

	VectorCopy( node->constant.vOrigin, org );
	org[2] += 8;
	fScale = 1;
	player = G_Find( NULL, offsetof( gentity_t, classname ), scr_const.player );

	if ( player )
	{
		vec3_t delta;

		VectorSubtract( cameraPos, org, delta );
		delta[2] += player->client->ps.viewHeightCurrent;
		fScale = Vec3Length( delta ) / 450;
	}

	G_AddDebugString( org, colorYellow, fScale, nodeStringTable[node->constant.type] );
}

/*
==============
Path_DrawDebugNearestNode
==============
*/
void Path_DrawDebugNearestNode( const vec3_t vOrigin )
{
	const pathnode_t *node;
	pathsort_t nodes[PATH_MAX_NEAREST];
	float fMaxDist;
	int nodeCount;
	int i;

	fMaxDist = ai_showNodesDist->current.decimal;
	node = Path_NearestNodeNotCrossPlanes( vOrigin, nodes, -1, fMaxDist, NULL, NULL, 0, &nodeCount, NEAREST_NODE_DONT_DO_HEIGHT_CHECK );

	if ( !node )
	{
		G_DebugCircle( vOrigin, 192, colorRed, qtrue, qtrue, 0 );
		return;
	}

	if ( ai_showNearestNode->current.integer == 1 )
	{
		Path_DrawDebugNode( vOrigin, node );
		return;
	}

	for ( i = 0; i < nodeCount && i < ai_showNearestNode->current.integer; i++ )
	{
		Path_DrawDebugNode( vOrigin, nodes[i].node );
	}
}

/*
==============
Path_DrawDebugFindPath
==============
*/
void Path_DrawDebugFindPath( const vec3_t vOrigin )
{
	static vec3_t vGoalPos;
	static vec3_t vStartPos;
	static int iValidBits = 0;
	static float width = 0;
	static vec2_t perp;
	vec3_t p1;
	vec3_t p2;
	vec3_t startPos;
	int i;
	pathnode_t *node;
	vec2_t delta;

	if ( ai_debugFindPath->current.integer )
	{
		if ( ai_debugFindPath->current.integer == 1 || ai_debugFindPath->current.integer == 4 || ai_debugFindPath->current.integer == 5 )
		{
			VectorCopy( vOrigin, vStartPos );
			iValidBits |= 1;
		}
		else if ( ai_debugFindPath->current.integer == 2 )
		{
			VectorCopy( vOrigin, vGoalPos );
			iValidBits |= 2;
		}
		else if ( ai_debugFindPath->current.integer != 3 )
		{
			Dvar_SetInt( ai_debugFindPath, 0 );
			Com_Printf( "^51 continuously copies your position to path start\n"
				"2 continuously copies your position to path goal\n"
				"3 doesn't change path start or path goal, but will still find a path\n"
				"4 continuously moves through the path simulating AI movement\n"
				"5 continuously moves through the path simulating AI movement, but continuously recalculates the path\n"
				"0 resets start and end and disables path finding\n"
				"While there are valid start and goal positions, it will find and draw a path\n" );
		}

		if ( iValidBits != 3 || VectorCompare( vStartPos, vGoalPos ) )
		{
			return;
		}

		if ( !debugPath )
		{
			debugPath = (path_t *)Z_MallocInternal( sizeof( path_t ) );
			Path_Begin( debugPath );
			Path_FindPath( debugPath, TEAM_FREE, vStartPos, vGoalPos, qtrue );
		}

		if ( ai_debugFindPath->current.integer != 4 )
		{
			if ( !ai_debugFindPathDirect->current.boolean )
			{
				if ( !ai_debugFindPathLock->current.boolean )
				{
					width = ai_debugFindPathWidth->current.decimal;

					if ( width > 5000 )
					{
						width = 5000;
					}
					else if ( width < -5000 )
					{
						width = -5000;
					}

					delta[0] = vStartPos[0] - vGoalPos[0];
					delta[1] = vStartPos[1] - vGoalPos[1];
					Vec2Normalize( delta );
					perp[0] = -delta[1];
					perp[1] = delta[0];
				}

				startPos[2] = vGoalPos[2];
				startPos[0] = vStartPos[0];
				startPos[1] = vStartPos[1];
				G_DebugLine( startPos, vGoalPos, colorCyan, qfalse, 0 );
				p1[2] = startPos[2];
				p2[2] = startPos[2];
				p1[0] = ( startPos[0] - perp[1] * 5000 ) + perp[0] * width;
				p1[1] = ( startPos[1] + perp[0] * 5000 ) + perp[1] * width;
				p2[0] = ( startPos[0] + perp[1] * 5000 ) + perp[0] * width;
				p2[1] = ( startPos[1] - perp[0] * 5000 ) + perp[1] * width;
				G_DebugLine( p1, p2, colorCyan, qfalse, 0 );

				if ( !Path_FindPathWithWidth( debugPath, TEAM_FREE, vStartPos, vGoalPos, qtrue, width, perp ) || !Path_Exists( debugPath ) )
				{
					return;
				}
			}
			else
			{
				if ( !Path_FindPath( debugPath, TEAM_FREE, vStartPos, vGoalPos, qtrue ) || !Path_Exists( debugPath ) )
				{
					return;
				}
			}

			for ( i = 0; i < g_path.iNodeCount; i++ )
			{
				node = &g_path.Nodes[i];

				if ( node->transient.iSearchFrame == level.iSearchFrame )
				{
					G_AddDebugString( node->constant.vOrigin, colorWhite, 1, va( "%i", i ) );
				}
			}
		}

		if ( ai_debugFindPath->current.integer == 4 || ai_debugFindPath->current.integer == 5 )
		{
			Path_UpdateLookahead( debugPath, vStartPos, qfalse, qfalse );
			Path_DebugDraw( debugPath, vStartPos, qtrue );
		}
		else
		{
			Path_DebugDraw( debugPath, vStartPos, qfalse );
		}
	}
	else
	{
		iValidBits = 0;
	}
}

/*
==============
Path_DrawFriendlyChain
==============
*/
void Path_DrawFriendlyChain()
{
	const pathnode_t *node;
	gentity_t *player;
	int i;
	int curChainId = 0;
	vec3_t viewPos;
	vec3_t pos;
	actor_t *friendly;

	CL_GetViewPos( viewPos );
	player = G_Find( NULL, offsetof( gentity_t, classname ), scr_const.player );

	if ( !player )
	{
		return;
	}

	if ( ai_showFriendlyChains->current.integer == 2 )
	{
		node = Sentient_NearestNode( player->sentient );
	}
	else if ( ai_showFriendlyChains->current.integer == 1 )
	{
		node = player->sentient->pActualChainPos;
	}
	else
	{
		return;
	}

	if ( !node )
	{
		return;
	}

	curChainId = node->constant.wChainId;

	if ( !curChainId )
	{
		return;
	}

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		node = &g_path.Nodes[i];

		if ( node == player->sentient->pActualChainPos )
		{
			Path_DrawDebugNode( viewPos, node );
			G_AddDebugString( node->constant.vOrigin, colorWhite, 1, va( "CURRENT %i", node->constant.wChainDepth ) );

			if ( node->constant.fRadius != 0 )
			{
				G_DebugCircle( node->constant.vOrigin, node->constant.fRadius, colorWhite, qtrue, qtrue, 0 );
			}
		}
		else if ( node->constant.wChainId == curChainId )
		{
			Path_DrawDebugNode( viewPos, node );
			G_AddDebugString( node->constant.vOrigin, colorWhite, 1, va( "%i", node->constant.wChainDepth ) );

			if ( node->constant.fRadius != 0 )
			{
				G_DebugCircle( node->constant.vOrigin, node->constant.fRadius, colorWhite, qtrue, qtrue, 0 );
			}
		}
	}

	for ( friendly = Actor_FirstActor( 1 << TEAM_ALLIES ); friendly; friendly = Actor_NextActor( friendly, 1 << TEAM_ALLIES ) )
	{
		Actor_GetEyePosition( friendly, pos );

		if ( friendly->pDesiredChainPos )
		{
			G_DebugLine( pos, friendly->pDesiredChainPos->constant.vOrigin, colorCyan, qfalse, 0 );
		}
	}
}

/*
==============
Path_DrawVisData
==============
*/
void Path_DrawVisData()
{
	const pathnode_t *node;
	const pathnode_t *pSourceNode;
	gentity_t *player;
	vec3_t viewPos;
	vec2_t delta;
	int i;

	CL_GetViewPos( viewPos );
	player = G_Find( NULL, offsetof( gentity_t, classname ), scr_const.player );

	if ( !player )
	{
		return;
	}

	pSourceNode = Sentient_NearestNode( player->sentient );

	if ( !pSourceNode )
	{
		return;
	}

	Path_DrawDebugNode( viewPos, pSourceNode );

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		node = &g_path.Nodes[i];

		if ( node == pSourceNode )
		{
			continue;
		}

		if ( ai_showVisData->current.integer == 2 && !Path_IsCoverNode( node ) )
		{
			continue;
		}

		if ( Vec2Distance( pSourceNode->constant.vOrigin, node->constant.vOrigin ) > ai_showVisDataDist->current.decimal )
		{
			continue;
		}

		if ( Path_ExpandedNodeVisible( pSourceNode, node ) && Path_NodesVisible( pSourceNode, node ) )
		{
			Path_DrawDebugNode( viewPos, node );
			G_DebugLine( pSourceNode->constant.vOrigin, node->constant.vOrigin, colorGreen, qfalse, 0 );
		}
		else if ( Path_ExpandedNodeVisible( pSourceNode, node ) )
		{
			Path_DrawDebugNode( viewPos, node );
			G_DebugLine( pSourceNode->constant.vOrigin, node->constant.vOrigin, colorRed, qfalse, 0 );
		}
		else if ( Path_NodesVisible( pSourceNode, node ) )
		{
			Path_DrawDebugNode( viewPos, node );
			G_DebugLine( pSourceNode->constant.vOrigin, node->constant.vOrigin, colorYellow, qfalse, 0 );
		}
	}
}

/*
==============
Path_DrawDebug
==============
*/
void Path_DrawDebug()
{
	int i;
	int j;
	const pathnode_t *node;
	bool bShowAll;
	int linkCount;
	vec3_t viewPos;
	vec2_t delta;

	if ( !level.gentities[0].client )
	{
		return;
	}

	if ( ai_showNodes->current.integer )
	{
		CL_GetViewPos( viewPos );

		for ( i = 0; i < g_path.iNodeCount; i++ )
		{
			node = &g_path.Nodes[i];

			if ( ai_showNodesDist->current.decimal != 0 )
			{
				delta[0] = node->constant.vOrigin[0] - viewPos[0];
				delta[1] = node->constant.vOrigin[1] - viewPos[1];

				if ( Vec2LengthSq( delta ) > ai_showNodesDist->current.decimal * ai_showNodesDist->current.decimal )
				{
					continue;
				}
			}

			if ( ai_showNodes->current.integer == 2 || ai_showNodes->current.integer == 4 )
			{
				G_AddDebugString( node->constant.vOrigin, colorWhite, 1, va( "%i", i ) );
			}

			bShowAll = ai_showNodes->current.integer >= 3;
			linkCount = bShowAll ? node->constant.wTotalLinkCount : node->dynamic.wLinkCount;

			if ( !linkCount )
			{
				Path_DrawDebugNoLinks( node );
				continue;
			}

			for ( j = 0; j < linkCount; j++ )
			{
				Path_DrawDebugLink( node, j, bShowAll );
			}
		}
	}

	if ( ai_showNearestNode->current.integer )
	{
		CL_GetViewPos( viewPos );
		Path_DrawDebugNearestNode( viewPos );
	}

	if ( ai_debugFindPath->current.integer )
	{
		Path_DrawDebugFindPath( level.gentities[0].client->ps.origin );
	}

	if ( ai_showFriendlyChains->current.integer )
	{
		Path_DrawFriendlyChain();
	}

	if ( ai_showVisData->current.integer )
	{
		Path_DrawVisData();
	}
}

/*
==============
Path_IsNodeIndex
==============
*/
qboolean Path_IsNodeIndex( const pathnode_t *node, int index )
{
	int i;

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		if ( &g_path.Nodes[i] == node )
		{
			break;
		}
	}

	return i == index;
}

/*
==============
Path_NodesVisible
==============
*/
qboolean Path_NodesVisible( const pathnode_t *pNode1, const pathnode_t *pNode2 )
{
	int iNodeNum1;
	int iNodeNum2;
	int iEntry;

	iNodeNum1 = Path_ConvertNodeToIndex( pNode1 );
	iNodeNum2 = Path_ConvertNodeToIndex( pNode2 );

	if ( iNodeNum1 < iNodeNum2 )
	{
		iEntry = NodeVisCacheEntry( iNodeNum1, iNodeNum2 );
	}
	else if ( iNodeNum1 > iNodeNum2 )
	{
		iEntry = NodeVisCacheEntry( iNodeNum2, iNodeNum1 );
	}
	else
	{
		return qtrue;
	}

	return g_path.pPathVis && ( g_path.pPathVis[iEntry >> 3] & ( 1 << ( iEntry & 7 ) ) );
}

/*
==============
Path_ExpandedNodeVisible
==============
*/
qboolean Path_ExpandedNodeVisible( const pathnode_t *pNode1, const pathnode_t *pNode2 )
{
	int iNodeNum1;
	int iNodeNum2;
	int iEntry;

	iNodeNum1 = Path_ConvertNodeToIndex( pNode1 );
	iNodeNum2 = Path_ConvertNodeToIndex( pNode2 );

	if ( iNodeNum1 > iNodeNum2 )
	{
		iEntry = ExpandedNodeVisCacheEntry( iNodeNum1, iNodeNum2 );
	}
	else if ( iNodeNum1 < iNodeNum2 )
	{
		iEntry = ExpandedNodeVisCacheEntry( iNodeNum2, iNodeNum1 );
	}
	else
	{
		return qtrue;
	}

	return g_path.pPathVis && ( g_path.pPathVis[iEntry >> 3] & ( 1 << ( iEntry & 7 ) ) );
}

/*
==============
Path_NearestNode
==============
*/
pathnode_t *Path_NearestNode( const vec3_t vOrigin, pathsort_t *nodes, int iTypeFlags, float fMaxDist, int *returnCount, nearestNodeHeightCheck heightCheck )
{
	return Path_NearestNodeNotCrossPlanes( vOrigin, nodes, iTypeFlags, fMaxDist, NULL, NULL, 0, returnCount, heightCheck );
}

/*
==============
Path_NearestNodeNotCrossPlanes

The player box must reach the node, or stand in it.
Nodes without links and nodes behind a plane are the second choice.
==============
*/
pathnode_t *Path_NearestNodeNotCrossPlanes( const vec3_t vOrigin, pathsort_t *nodes, int iTypeFlags, float fMaxDist, vec2_t *vNormal, float *fDist, int iPlaneCount, int *returnCount, nearestNodeHeightCheck heightCheck )
{
	int i;
	int j;
	int hitNum;
	vec3_t origin;
	vec3_t mins;
	vec3_t maxs;
	int iNodeCount;
	int iFailedNodeCount;
	pathnode_t *failedNodes[PATH_MAX_NEAREST];
	pathnode_t *node;

	if ( heightCheck == NEAREST_NODE_DO_HEIGHT_CHECK )
	{
		VectorCopy( vOrigin, origin );
		origin[2] -= 120;
		iNodeCount = Path_NodesInCylinder( origin, fMaxDist, 184, nodes, PATH_MAX_NEAREST, iTypeFlags );
	}
	else
	{
		iNodeCount = Path_NodesInRadius( vOrigin, fMaxDist, nodes, PATH_MAX_NEAREST, iTypeFlags );
	}

	std::sort( nodes, nodes + iNodeCount, Path_CompareNodesIncreasing );

	VectorCopy( actorMins, mins );
	VectorCopy( actorMaxs, maxs );
	mins[2] += 17;
	iFailedNodeCount = 0;
	*returnCount = iNodeCount;

	for ( i = 0; i < iNodeCount; i++ )
	{
		node = nodes[i].node;

		if ( !node->dynamic.wLinkCount )
		{
			goto failed;
		}

		if ( node->constant.vOrigin[0] + actorMins[0] - 1 < vOrigin[0] && node->constant.vOrigin[0] + actorMaxs[0] + 1 > vOrigin[0]
			&& node->constant.vOrigin[1] + actorMins[1] - 1 < vOrigin[1] && node->constant.vOrigin[1] + actorMaxs[1] + 1 > vOrigin[1]
			&& node->constant.vOrigin[2] + actorMins[2] - 1 < vOrigin[2] && node->constant.vOrigin[2] + actorMaxs[2] + 1 > vOrigin[2] )
		{
			return node;
		}

		for ( j = 0; j < iPlaneCount; j++ )
		{
			if ( Dot2Product( node->constant.vOrigin, vNormal[j] ) > fDist[j] )
			{
				goto failed;
			}
		}

		hitNum = 0;
		SV_SightTrace( &hitNum, vOrigin, mins, maxs, node->constant.vOrigin, ENTITYNUM_NONE, ENTITYNUM_NONE, MASK_NODE_DROP );
		if ( !hitNum )
		{
			return node;
		}
		continue;

failed:
		failedNodes[iFailedNodeCount++] = node;
	}

	for ( i = 0; i < iFailedNodeCount; i++ )
	{
		hitNum = 0;
		SV_SightTrace( &hitNum, vOrigin, mins, maxs, failedNodes[i]->constant.vOrigin, ENTITYNUM_NONE, ENTITYNUM_NONE, MASK_NODE_DROP );
		if ( !hitNum )
		{
			return failedNodes[i];
		}
	}

	return NULL;
}

/*
==============
Path_FindChainPos
==============
*/
pathnode_t *Path_FindChainPos( const vec3_t vOrigin, pathnode_t *pPrevChainPos )
{
	int i;
	pathnode_t *node;
	pathnode_t *pBestNode;
	float fDistSqrd;
	float fMinDistSqrd;
	short wPrevChainId;

	pBestNode = NULL;
	wPrevChainId = pPrevChainPos ? pPrevChainPos->constant.wChainId : 0;
	fMinDistSqrd = FLT_MAX;

	for ( i = 0; i < g_path.iChainNodeCount; i++ )
	{
		vec3_t vDelta;
		node = &g_path.Nodes[g_path.ChainNodes[i]];
		VectorSubtract( node->constant.vOrigin, vOrigin, vDelta );
		if ( node->constant.wChainId != wPrevChainId )
		{
			continue;
		}

		fDistSqrd = Vec3LengthSq( vDelta );
		if ( fDistSqrd < fMinDistSqrd )
		{
			fMinDistSqrd = fDistSqrd;
			pBestNode = node;
		}
	}

	return pBestNode;
}

/*
==============
Path_UpdateBestChainNode

The deepest node wins; nodes of the same depth have the same chance.
==============
*/
static void Path_UpdateBestChainNode( pathnode_t *node, pathnode_t **ppBestNode, int *piFoundCount )
{
	if ( *ppBestNode )
	{
		if ( node->constant.wChainDepth == ( *ppBestNode )->constant.wChainDepth )
		{
			( *piFoundCount )++;
			if ( G_rand() * *piFoundCount > 0x7fff )
			{
				return;
			}
			*ppBestNode = node;
			return;
		}

		if ( node->constant.wChainDepth > ( *ppBestNode )->constant.wChainDepth )
		{
			*ppBestNode = node;
			*piFoundCount = 1;
		}
		return;
	}

	*ppBestNode = node;
	*piFoundCount = 1;
}

/*
==============
Path_CanSetDesiredChainPos

Only one actor of the team can want a chain node.
==============
*/
static bool Path_CanSetDesiredChainPos( actor_t *pClaimer, pathnode_t *node )
{
	actor_t *pActor;
	int iTeamFlags;

	iTeamFlags = ~( 1 << Sentient_EnemyTeam( pClaimer->sentient->eTeam ) );

	for ( pActor = Actor_FirstActor( iTeamFlags ); pActor; pActor = Actor_NextActor( pActor, iTeamFlags ) )
	{
		if ( pActor != pClaimer && pActor->pDesiredChainPos == node )
		{
			return false;
		}
	}

	return true;
}

/*
==============
Path_ChooseSubsequentChainNode_r
==============
*/
static pathnode_t *Path_ChooseSubsequentChainNode_r( int iDepthMin, int iDepthMax, pathnode_t *pNode, actor_t *pClaimer )
{
	int i;
	int iDepthStop;
	int iFoundCount;
	pathnode_t *node;
	pathnode_t *pNode2;
	pathnode_t *pBestNode;
	short wChainId;
	short wChainParent;

	wChainParent = Path_ConvertNodeToIndex( pNode );
	wChainId = pNode->constant.wChainId;
	iDepthStop = I_min( iDepthMax, pNode->constant.wChainDepth + 1 );
	iFoundCount = 0;
	pBestNode = NULL;

	for ( i = g_path.ChainNodesRev[wChainParent] + 1; i < g_path.iChainNodeCount; i++ )
	{
		node = &g_path.Nodes[g_path.ChainNodes[i]];
		if ( node->constant.wChainId != wChainId || node->constant.wChainDepth > iDepthStop )
		{
			break;
		}

		if ( node->constant.wChainParent != wChainParent )
		{
			continue;
		}

		if ( node->constant.wChainDepth < iDepthMax )
		{
			pNode2 = Path_ChooseSubsequentChainNode_r( iDepthMin, iDepthMax, node, pClaimer );
			if ( pNode2 )
			{
				Path_UpdateBestChainNode( pNode2, &pBestNode, &iFoundCount );
			}
		}

		if ( node->constant.wChainDepth == iDepthMax || ( !pBestNode && node->constant.wChainDepth >= iDepthMin ) )
		{
			if ( Path_CanClaimNode( node, pClaimer->sentient ) && Path_CanSetDesiredChainPos( pClaimer, node ) )
			{
				Path_UpdateBestChainNode( node, &pBestNode, &iFoundCount );
			}
		}
	}

	return pBestNode;
}

/*
==============
Path_ChooseAnyChainNodeIfDeadEnd

Retail bounds the loop with the node count, not with the chain node count.
==============
*/
static pathnode_t *Path_ChooseAnyChainNodeIfDeadEnd( int iDepthMin, int iDepthMax, pathnode_t *pNode, actor_t *pClaimer )
{
	int i;
	int iFoundCount;
	pathnode_t *node;
	pathnode_t *pBestNode;
	short wChainId;
	short wChainParent;

	wChainId = pNode->constant.wChainId;
	wChainParent = Path_ConvertNodeToIndex( pNode );
	iFoundCount = 0;
	pBestNode = NULL;

	for ( i = g_path.ChainNodesRev[wChainParent] + 1; i < g_path.iNodeCount; i++ )
	{
		node = &g_path.Nodes[g_path.ChainNodes[i]];
		if ( node->constant.wChainId != wChainId || node->constant.wChainDepth > iDepthMax )
		{
			break;
		}

		if ( node->constant.wChainParent == wChainParent )
		{
			return NULL;
		}

		if ( node->constant.wChainDepth >= iDepthMin && Path_CanClaimNode( node, pClaimer->sentient ) && Path_CanSetDesiredChainPos( pClaimer, node ) )
		{
			Path_UpdateBestChainNode( node, &pBestNode, &iFoundCount );
		}
	}

	return pBestNode;
}

/*
==============
Path_ChoosePreviousChainNode
==============
*/
static pathnode_t *Path_ChoosePreviousChainNode( int iDepthMin, int iDepthMax, pathnode_t *pNode, actor_t *pClaimer )
{
	while ( pNode->constant.wChainDepth > iDepthMax )
	{
		if ( pNode->constant.wChainParent < 0 )
		{
			return NULL;
		}
		pNode = &g_path.Nodes[pNode->constant.wChainParent];
	}

	while ( pNode->constant.wChainDepth >= iDepthMin )
	{
		if ( Path_CanClaimNode( pNode, pClaimer->sentient ) && Path_CanSetDesiredChainPos( pClaimer, pNode ) )
		{
			return pNode;
		}

		if ( pNode->constant.wChainParent < 0 )
		{
			return NULL;
		}
		pNode = &g_path.Nodes[pNode->constant.wChainParent];
	}

	return NULL;
}

/*
==============
Path_ChooseDesperationChainNode

Free node of the chain that is nearest to the depth range, outside of it.
==============
*/
static pathnode_t *Path_ChooseDesperationChainNode( int iDepthMin, int iDepthMax, pathnode_t *pRefPos, actor_t *pClaimer )
{
	int i;
	int iError;
	int iMinError;
	pathnode_t *node;
	pathnode_t *pBestNode;

	pBestNode = NULL;
	iMinError = 0x7fffffff;

	for ( i = g_path.ChainNodesRev[Path_ConvertNodeToIndex( pRefPos )]; i < g_path.iChainNodeCount; i++ )
	{
		node = &g_path.Nodes[g_path.ChainNodes[i]];
		if ( node->constant.wChainId != pRefPos->constant.wChainId )
		{
			break;
		}

		if ( node->constant.wChainDepth < iDepthMin )
		{
			iError = iDepthMin - node->constant.wChainDepth;
		}
		else if ( node->constant.wChainDepth > iDepthMax )
		{
			iError = node->constant.wChainDepth - iDepthMax;
		}
		else
		{
			continue;
		}

		if ( iError > iMinError )
		{
			continue;
		}

		if ( Path_CanClaimNode( node, pClaimer->sentient ) && Path_CanSetDesiredChainPos( pClaimer, node ) )
		{
			iMinError = iError;
			pBestNode = node;
			if ( iDepthMax < node->constant.wChainDepth )
			{
				break;
			}
		}
	}

	return pBestNode;
}

/*
==============
Path_ChooseDesperationNewChainNode

Same for an actor without a chain node: nodes inside the range count too, but the node must be free.
==============
*/
static pathnode_t *Path_ChooseDesperationNewChainNode( int iDepthMin, int iDepthMax, pathnode_t *pRefPos, actor_t *pClaimer )
{
	int i;
	int iError;
	int iMinError;
	pathnode_t *node;
	pathnode_t *pBestNode;

	pBestNode = NULL;
	iMinError = 0x7fffffff;

	for ( i = g_path.ChainNodesRev[Path_ConvertNodeToIndex( pRefPos )]; i < g_path.iChainNodeCount; i++ )
	{
		node = &g_path.Nodes[g_path.ChainNodes[i]];
		if ( node->constant.wChainId != pRefPos->constant.wChainId )
		{
			break;
		}

		if ( level.time > node->dynamic.iFreeTime )
		{
			continue;
		}

		if ( node->constant.wChainDepth < iDepthMin )
		{
			iError = iDepthMin - node->constant.wChainDepth;
		}
		else if ( node->constant.wChainDepth > iDepthMax )
		{
			iError = node->constant.wChainDepth - iDepthMax;
		}
		else
		{
			iError = 0;
		}

		if ( iError > iMinError )
		{
			continue;
		}

		if ( Path_CanClaimNode( node, pClaimer->sentient ) && Path_CanSetDesiredChainPos( pClaimer, node ) )
		{
			iMinError = iError;
			pBestNode = node;
			if ( iDepthMax < node->constant.wChainDepth )
			{
				break;
			}
		}
	}

	return pBestNode;
}

/*
==============
Path_ChooseChainPos
==============
*/
pathnode_t *Path_ChooseChainPos( pathnode_t *pRefPos, int iFollowMin, int iFollowMax, actor_t *pClaimer, qboolean chainFallback )
{
	pathnode_t *pDesired;
	pathnode_t *pNode;
	int iDepthMin;
	int iDepthMax;
	short wChainId;

	pDesired = pClaimer->pDesiredChainPos;
	wChainId = pRefPos->constant.wChainId;
	iDepthMin = pRefPos->constant.wChainDepth + iFollowMin;
	iDepthMax = pRefPos->constant.wChainDepth + iFollowMax;

	if ( pDesired && pDesired->constant.wChainId == wChainId )
	{
		if ( pDesired->constant.wChainDepth == iDepthMax )
		{
			return pDesired;
		}
		else if ( pDesired->constant.wChainDepth <= iDepthMax )
		{
			pNode = Path_ChooseSubsequentChainNode_r( iDepthMin, iDepthMax, pDesired, pClaimer );
			if ( pNode )
			{
				return pNode;
			}

			pNode = Path_ChooseAnyChainNodeIfDeadEnd( iDepthMin, iDepthMax, pDesired, pClaimer );
			if ( pNode )
			{
				return pNode;
			}

			if ( pDesired->constant.wChainDepth >= iDepthMin )
			{
				return pDesired;
			}
		}

		if ( !chainFallback )
		{
			return pDesired;
		}

		if ( pDesired->constant.wChainDepth >= iDepthMin )
		{
			pNode = Path_ChoosePreviousChainNode( iDepthMin, iDepthMax, pDesired, pClaimer );
			if ( pNode )
			{
				return pNode;
			}
		}
	}

	if ( iFollowMax > 0 )
	{
		pNode = Path_ChooseSubsequentChainNode_r( iDepthMin, iDepthMax, pRefPos, pClaimer );
		if ( pNode )
		{
			return pNode;
		}
	}

	if ( iFollowMin <= 0 )
	{
		pNode = Path_ChoosePreviousChainNode( iDepthMin, iDepthMax, pRefPos, pClaimer );
		if ( pNode )
		{
			return pNode;
		}
	}

	while ( pRefPos->constant.wChainParent >= 0 )
	{
		pRefPos = &g_path.Nodes[pRefPos->constant.wChainParent];
	}

	if ( pRefPos->constant.wChainDepth < iDepthMax )
	{
		pNode = Path_ChooseSubsequentChainNode_r( iDepthMin, iDepthMax, pRefPos, pClaimer );
		if ( pNode )
		{
			return pNode;
		}
	}

	if ( pDesired && pDesired->constant.wChainId == wChainId )
	{
		return pDesired;
	}

	pNode = Path_ChooseDesperationChainNode( iDepthMin, iDepthMax, pRefPos, pClaimer );
	if ( pNode )
	{
		return pNode;
	}

	if ( !pDesired )
	{
		return Path_ChooseDesperationNewChainNode( iDepthMin, iDepthMax, pRefPos, pClaimer );
	}

	return NULL;
}

/*
==============
Path_AttachSentientToChainNode
==============
*/
void Path_AttachSentientToChainNode( sentient_t *sentient, unsigned short targetname )
{
	int i;
	pathnode_t *node;

	if ( !g_spawnai->current.boolean )
	{
		return;
	}

	if ( sentient->pActualChainPos && sentient->pActualChainPos->constant.targetname == targetname )
	{
		return;
	}

	for ( i = 0; i < g_path.iChainNodeCount; i++ )
	{
		node = &g_path.Nodes[g_path.ChainNodes[i]];
		if ( node->constant.targetname == targetname )
		{
			sentient->pActualChainPos = node;
			return;
		}
	}

	for ( ; i < g_path.iNodeCount; i++ )
	{
		node = &g_path.Nodes[g_path.ChainNodes[i]];
		if ( node->constant.targetname == targetname )
		{
			Com_Error( ERR_DROP, "\x15" "Node '%s' is not part of a friendly chain\n", SL_ConvertToString( targetname ) );
		}
	}

	Com_Error( ERR_DROP, "\x15" "Friendly chain node '%s' does not exist\n", SL_ConvertToString( targetname ) );
}

/*
==============
Path_FirstNode
==============
*/
pathnode_t *Path_FirstNode( int iTypeFlags )
{
	int i;

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		if ( iTypeFlags & ( 1 << g_path.Nodes[i].constant.type ) )
		{
			return &g_path.Nodes[i];
		}
	}

	return NULL;
}

/*
==============
Path_NextNode
==============
*/
pathnode_t *Path_NextNode( pathnode_t *pPrevNode, int iTypeFlags )
{
	int i;

	for ( i = Path_ConvertNodeToIndex( pPrevNode ) + 1; i < g_path.iNodeCount; i++ )
	{
		if ( iTypeFlags & ( 1 << g_path.Nodes[i].constant.type ) )
		{
			return &g_path.Nodes[i];
		}
	}

	return NULL;
}

/*
==============
Path_GetNodeOwner

Owner of the node or of a node that overlaps it.
==============
*/
static sentient_t *Path_GetNodeOwner( const pathnode_t *node )
{
	pathnode_t *other;

	if ( node->dynamic.pOwner )
	{
		return node->dynamic.pOwner;
	}

	if ( node->constant.wOverlapNode[0] >= 0 )
	{
		other = &g_path.Nodes[node->constant.wOverlapNode[0]];
		if ( other->dynamic.pOwner )
		{
			return other->dynamic.pOwner;
		}

		if ( node->constant.wOverlapNode[1] >= 0 )
		{
			other = &g_path.Nodes[node->constant.wOverlapNode[1]];
			if ( other->dynamic.pOwner )
			{
				return other->dynamic.pOwner;
			}
		}
	}

	return NULL;
}

/*
==============
Path_CanStealPriorityNode
==============
*/
static qboolean Path_CanStealPriorityNode( const pathnode_t *node, sentient_t *claimer )
{
	sentient_t *owner;
	float ownerToNodeDistSq;
	float claimerToNodeDistSq;

	owner = Path_GetNodeOwner( node );
	if ( !owner )
	{
		return qtrue;
	}

	if ( node->dynamic.wOverlapCount > 1 )
	{
		return qfalse;
	}

	if ( !owner->ent->actor )
	{
		return qfalse;
	}

	if ( owner == claimer )
	{
		return qtrue;
	}

	if ( owner->eTeam != claimer->eTeam )
	{
		return qfalse;
	}

	if ( Actor_IsDying( owner->ent->actor ) )
	{
		return qtrue;
	}

	ownerToNodeDistSq = Vec2DistanceSq( owner->ent->r.currentOrigin, node->constant.vOrigin );
	if ( ownerToNodeDistSq < 15 * 15 )
	{
		return qfalse;
	}

	claimerToNodeDistSq = Vec2DistanceSq( claimer->ent->r.currentOrigin, node->constant.vOrigin );
	if ( claimerToNodeDistSq + 15 * 15 < ownerToNodeDistSq )
	{
		return qtrue;
	}
	else
	{
		return qfalse;
	}
}

/*
==============
Path_CanStealNode

A standing actor at the node may take it from an owner that is not there yet.
==============
*/
static bool Path_CanStealNode( const pathnode_t *node, sentient_t *claimer )
{
	sentient_t *owner;

	owner = Path_GetNodeOwner( node );
	if ( !owner )
	{
		return true;
	}

	if ( node->dynamic.wOverlapCount > 1 )
	{
		return false;
	}

	if ( !owner->ent->actor || !claimer->ent->actor )
	{
		return false;
	}

	if ( claimer->pClaimedNode )
	{
		return false;
	}

	if ( Actor_IsMoving( claimer->ent->actor ) )
	{
		return false;
	}

	if ( Actor_PointNearNode( claimer->ent->r.currentOrigin, node ) && !Actor_PointNearNode( owner->ent->r.currentOrigin, node ) )
	{
		return true;
	}

	return false;
}

/*
==============
Path_CanClaimNode
==============
*/
qboolean Path_CanClaimNode( const pathnode_t *node, sentient_t *claimer )
{
	if ( node->dynamic.pOwner == claimer )
	{
		return qtrue;
	}

	if ( level.time <= node->dynamic.iValidTime[claimer->eTeam - TEAM_AXIS] )
	{
		return qfalse;
	}

	if ( level.time > node->dynamic.iFreeTime )
	{
		return qtrue;
	}

	if ( node->dynamic.iFreeTime == NODE_CLAIMED && Path_CanStealNode( node, claimer ) )
	{
		Path_RelinquishNodeNow( Path_GetNodeOwner( node ) );
		return qtrue;
	}

	if ( ( node->constant.spawnflags & PNF_PRIORITY ) && Path_CanStealPriorityNode( node, claimer ) )
	{
		return qtrue;
	}

	return qfalse;
}

/*
==============
Path_ClaimNodeInternal
==============
*/
static void Path_ClaimNodeInternal( sentient_t *claimer, pathnode_t *node )
{
	claimer->pClaimedNode = node;
	claimer->banNodeTime = 0;
	Sentient_BanNearNodes( claimer );
}

/*
==============
Path_ClaimNode
==============
*/
void Path_ClaimNode( pathnode_t *node, sentient_t *pClaimer )
{
	pathnode_t *pOtherNode;

	node->dynamic.pOwner = pClaimer;
	node->dynamic.iFreeTime = NODE_CLAIMED;

	if ( node->constant.wOverlapNode[0] >= 0 )
	{
		pOtherNode = &g_path.Nodes[node->constant.wOverlapNode[0]];
		pOtherNode->dynamic.wOverlapCount++;
		pOtherNode->dynamic.pOwner = NULL;
		pOtherNode->dynamic.iFreeTime = NODE_CLAIMED;

		if ( node->constant.wOverlapNode[1] >= 0 )
		{
			pOtherNode = &g_path.Nodes[node->constant.wOverlapNode[1]];
			pOtherNode->dynamic.wOverlapCount++;
			pOtherNode->dynamic.pOwner = NULL;
			pOtherNode->dynamic.iFreeTime = NODE_CLAIMED;
		}
	}

	Path_ClaimNodeInternal( pClaimer, node );
}

/*
==============
Path_RevokeClaim
==============
*/
static void Path_RevokeClaim( pathnode_t *node, sentient_t *pNewClaimer )
{
	sentient_t *owner;

	owner = node->dynamic.pOwner;
	if ( owner && owner->ent && !owner->ent->actor )
	{
		return;
	}

	if ( node->dynamic.pOwner && node->dynamic.pOwner != pNewClaimer && node->dynamic.iFreeTime == NODE_CLAIMED )
	{
		Sentient_NodeClaimRevoked( node->dynamic.pOwner, node );
	}
}

/*
==============
Path_ForceClaimNode
==============
*/
void Path_ForceClaimNode( pathnode_t *node, sentient_t *pClaimer )
{
	if ( pClaimer->pClaimedNode && pClaimer->pClaimedNode != node )
	{
		Path_RelinquishNodeSoon( pClaimer );
	}

	if ( node->dynamic.pOwner == pClaimer )
	{
		if ( pClaimer->pClaimedNode != node )
		{
			Path_ClaimNode( node, pClaimer );
		}
		return;
	}

	Path_RevokeClaim( node, pClaimer );
	if ( node->constant.wOverlapNode[0] >= 0 )
	{
		Path_RevokeClaim( &g_path.Nodes[node->constant.wOverlapNode[0]], pClaimer );
		if ( node->constant.wOverlapNode[1] >= 0 )
		{
			Path_RevokeClaim( &g_path.Nodes[node->constant.wOverlapNode[1]], pClaimer );
		}
	}

	node->dynamic.pOwner = pClaimer;
	node->dynamic.iFreeTime = NODE_CLAIMED;

	if ( node->constant.wOverlapNode[0] >= 0 )
	{
		g_path.Nodes[node->constant.wOverlapNode[0]].dynamic.pOwner = NULL;
		g_path.Nodes[node->constant.wOverlapNode[0]].dynamic.iFreeTime = NODE_CLAIMED;
		g_path.Nodes[node->constant.wOverlapNode[0]].dynamic.wOverlapCount++;

		if ( node->constant.wOverlapNode[1] >= 0 )
		{
			g_path.Nodes[node->constant.wOverlapNode[1]].dynamic.pOwner = NULL;
			g_path.Nodes[node->constant.wOverlapNode[1]].dynamic.iFreeTime = NODE_CLAIMED;
			g_path.Nodes[node->constant.wOverlapNode[1]].dynamic.wOverlapCount++;
		}
	}

	Path_ClaimNodeInternal( pClaimer, node );
}

/*
==============
Path_RelinquishNodeNow
==============
*/
void Path_RelinquishNodeNow( sentient_t *pClaimer )
{
	Path_RelinquishNode( pClaimer, 0 );
}

/*
==============
Path_RelinquishNodeSoon
==============
*/
void Path_RelinquishNodeSoon( sentient_t *pClaimer )
{
	Path_RelinquishNode( pClaimer, NODE_RELINQUISH_TIME );
}

/*
==============
Path_RelinquishNode
==============
*/
static void Path_RelinquishNode( sentient_t *claimer, int timeUntilRelinquished )
{
	pathnode_t *node;
	pathnode_t *other;
	sentient_t *newOwner;
	int newFreeTime;

	node = claimer->pClaimedNode;
	claimer->pClaimedNode = NULL;
	claimer->bNearestNodeValid = 0;

	if ( timeUntilRelinquished <= 0 )
	{
		newFreeTime = 0;
		newOwner = NULL;
	}
	else
	{
		newFreeTime = level.time + timeUntilRelinquished;
		newOwner = claimer;
	}

	node->dynamic.iFreeTime = newFreeTime;
	node->dynamic.pOwner = newOwner;

	if ( node->constant.wOverlapNode[0] >= 0 )
	{
		other = &g_path.Nodes[node->constant.wOverlapNode[0]];
		other->dynamic.wOverlapCount--;
		if ( !other->dynamic.wOverlapCount )
		{
			other->dynamic.pOwner = newOwner;
			other->dynamic.iFreeTime = newFreeTime;
		}

		if ( node->constant.wOverlapNode[1] >= 0 )
		{
			other = &g_path.Nodes[node->constant.wOverlapNode[1]];
			other->dynamic.wOverlapCount--;
			if ( !other->dynamic.wOverlapCount )
			{
				other->dynamic.pOwner = newOwner;
				other->dynamic.iFreeTime = newFreeTime;
			}
		}
	}
}

/*
==============
Path_MarkNodeInvalid

The team can not claim the node for some seconds.
==============
*/
void Path_MarkNodeInvalid( pathnode_t *node, team_t eTeam )
{
	pathnode_t *other;

	if ( node->dynamic.pOwner && node->dynamic.pOwner->eTeam == eTeam )
	{
		if ( node->dynamic.pOwner->pClaimedNode )
		{
			Path_RelinquishNodeSoon( node->dynamic.pOwner );
		}
		node->dynamic.pOwner = NULL;
	}

	node->dynamic.iValidTime[eTeam - TEAM_AXIS] = level.time + NODE_INVALID_TIME;

	if ( node->dynamic.wOverlapCount )
	{
		return;
	}

	node->dynamic.iFreeTime = 0;

	if ( node->constant.wOverlapNode[0] >= 0 )
	{
		other = &g_path.Nodes[node->constant.wOverlapNode[0]];
		if ( !other->dynamic.wOverlapCount && other->dynamic.iFreeTime < NODE_CLAIMED )
		{
			if ( other->dynamic.pOwner && other->dynamic.pOwner->eTeam == eTeam )
			{
				other->dynamic.pOwner = NULL;
			}
			other->dynamic.iFreeTime = 0;
		}

		if ( node->constant.wOverlapNode[1] >= 0 )
		{
			other = &g_path.Nodes[node->constant.wOverlapNode[1]];
			if ( !other->dynamic.wOverlapCount && other->dynamic.iFreeTime < NODE_CLAIMED )
			{
				if ( other->dynamic.pOwner && other->dynamic.pOwner->eTeam == eTeam )
				{
					other->dynamic.pOwner = NULL;
				}
				other->dynamic.iFreeTime = 0;
			}
		}
	}
}

/*
==============
Path_DissociateSentient
==============
*/
void Path_DissociateSentient( sentient_t *sentient )
{
	int i;

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		if ( g_path.Nodes[i].dynamic.pOwner == sentient )
		{
			g_path.Nodes[i].dynamic.pOwner = NULL;
		}
	}
}

/*
==============
Path_AllowedStancesForNode

Bits: 1 stand, 2 crouch, 4 prone.
==============
*/
int Path_AllowedStancesForNode( pathnode_t *node )
{
	int eAllowedStances;

	eAllowedStances = 7;
	if ( node->constant.spawnflags & PNF_DONTSTAND )
	{
		eAllowedStances &= ~1;
	}
	if ( node->constant.spawnflags & PNF_DONTCROUCH )
	{
		eAllowedStances &= ~2;
	}
	if ( node->constant.spawnflags & PNF_DONTPRONE )
	{
		eAllowedStances &= ~4;
	}
	return eAllowedStances;
}

/*
==============
Path_FindNodeOfType

Index of the next node of the named type, -1 when there is none.
==============
*/
int Path_FindNodeOfType( int iStart, const char *pszType )
{
	int i;

	for ( i = iStart; i < g_path.iNodeCount; i++ )
	{
		if ( !I_stricmp( pszType, nodeStringTable[g_path.Nodes[i].constant.type] ) )
		{
			return i;
		}
	}

	return -1;
}

/*
==============
Path_GetNodeOrigin
==============
*/
void Path_GetNodeOrigin( int iIndex, vec3_t vOrigin )
{
	if ( iIndex >= 0 && iIndex < g_path.iNodeCount )
	{
		VectorCopy( g_path.Nodes[iIndex].constant.vOrigin, vOrigin );
	}
	else
	{
		VectorClear( vOrigin );
	}
}

/*
==============
Path_GetNodeAngles
==============
*/
void Path_GetNodeAngles( int iIndex, vec3_t vAngles )
{
	if ( iIndex >= 0 && iIndex < g_path.iNodeCount )
	{
		VectorClear( vAngles );
		vAngles[YAW] = g_path.Nodes[iIndex].constant.fAngle;
	}
	else
	{
		VectorClear( vAngles );
	}
}

/*
==============
Path_SaveIndex

0 is no node.
==============
*/
const int Path_SaveIndex( pathnode_t *node )
{
	if ( !node )
	{
		return 0;
	}

	return node + 1 - g_path.Nodes;
}

/*
==============
Path_LoadNode
==============
*/
pathnode_t *Path_LoadNode( int iIndex )
{
	if ( iIndex > g_path.iNodeCount || iIndex < 0 )
	{
		Com_Error( ERR_DROP, "\x15" "Path_LoadNode: node out of range (%i)", iIndex );
	}

	if ( !iIndex )
	{
		return NULL;
	}

	return &g_path.Nodes[iIndex - 1];
}

/*
==============
Path_DisconnectPath

Links that are in use come first in the list of the node.
==============
*/
static void Path_DisconnectPath( pathnode_t *node, pathlink_t *pLink )
{
	pathlink_t temp;

	pLink->disconnectCount++;
	if ( !pLink->disconnectCount )
	{
		Scr_Error( "too many disconnects on a single path link (overflow on disconnect count)" );
	}

	if ( pLink->disconnectCount > 1 )
	{
		return;
	}

	node->dynamic.wLinkCount--;
	temp = *pLink;
	*pLink = node->constant.Links[node->dynamic.wLinkCount];
	node->constant.Links[node->dynamic.wLinkCount] = temp;
}

/*
==============
Path_ConnectPath
==============
*/
static void Path_ConnectPath( pathnode_t *node, pathlink_t *pLink )
{
	pathlink_t temp;

	if ( --pLink->disconnectCount )
	{
		return;
	}

	temp = *pLink;
	*pLink = node->constant.Links[node->dynamic.wLinkCount];
	node->constant.Links[node->dynamic.wLinkCount] = temp;
	node->dynamic.wLinkCount++;
}

/*
==============
Path_ConnectPath
==============
*/
static void Path_ConnectPath( pathnode_t *node, int toNodeNum )
{
	int i;
	pathlink_t *pLink;

	for ( i = node->dynamic.wLinkCount; i < node->constant.wTotalLinkCount; i++ )
	{
		pLink = &node->constant.Links[i];

		if ( pLink->nodeNum == toNodeNum )
		{
			Path_ConnectPath( node, pLink );
			return;
		}
	}
}

/*
==============
Path_DisconnectPath

Entry 0 of the info array is the head of the free list. The links of an entity make a ring.
==============
*/
static void Path_DisconnectPath( gentity_t *ent, pathnode_t *node, pathlink_t *pLink )
{
	PathLinkInfo *newInfo;
	unsigned short newInfoIndex;

	newInfoIndex = g_path.pathLinkInfoArray[0].next;
	if ( !newInfoIndex )
	{
		Com_Error( ERR_DROP, "\x15" "Max number of disconnected paths exceeded" );
	}

	newInfo = &g_path.pathLinkInfoArray[newInfoIndex];
	g_path.pathLinkInfoArray[0].next = newInfo->next;
	g_path.pathLinkInfoArray[newInfo->next].prev = 0;

	newInfo->from = Path_ConvertNodeToIndex( node );
	newInfo->to = pLink->nodeNum;

	if ( !ent->disconnectedLinks )
	{
		ent->disconnectedLinks = newInfoIndex;
		newInfo->next = newInfoIndex;
		newInfo->prev = newInfoIndex;
	}
	else
	{
		newInfo->prev = ent->disconnectedLinks;
		newInfo->next = g_path.pathLinkInfoArray[ent->disconnectedLinks].next;
		g_path.pathLinkInfoArray[newInfo->next].prev = newInfoIndex;
		g_path.pathLinkInfoArray[newInfo->prev].next = newInfoIndex;
	}

	Path_DisconnectPath( node, pLink );
}

/*
==============
Path_ConnectPathsForEntity
==============
*/
void Path_ConnectPathsForEntity( gentity_t *ent )
{
	unsigned short oldInfoIndex;
	unsigned short prev;
	PathLinkInfo *info;

	ent->flags |= FL_OBSTACLE;

	oldInfoIndex = ent->disconnectedLinks;
	if ( !oldInfoIndex )
	{
		return;
	}
	ent->disconnectedLinks = 0;

	// put the ring back in the free list
	g_path.pathLinkInfoArray[g_path.pathLinkInfoArray[oldInfoIndex].prev].next = 0;
	g_path.pathLinkInfoArray[g_path.pathLinkInfoArray[0].prev].next = oldInfoIndex;
	prev = g_path.pathLinkInfoArray[0].prev;
	g_path.pathLinkInfoArray[0].prev = g_path.pathLinkInfoArray[oldInfoIndex].prev;
	g_path.pathLinkInfoArray[oldInfoIndex].prev = prev;

	do
	{
		info = &g_path.pathLinkInfoArray[oldInfoIndex];
		Path_ConnectPath( &g_path.Nodes[info->from], info->to );
		oldInfoIndex = g_path.pathLinkInfoArray[oldInfoIndex].next;
	}
	while ( oldInfoIndex );
}

/*
==============
Path_DisconnectPathsForEntity

Disconnects every link that the entity blocks.
==============
*/
void Path_DisconnectPathsForEntity( gentity_t *ent )
{
	int i;
	int j;
	int entityNum;
	vec3_t start;
	pathnode_t *node;
	pathnode_t *other;
	pathlink_t *link;

	Path_ConnectPathsForEntity( ent );
	ent->flags &= ~FL_OBSTACLE;
	ent->iDisconnectTime = level.time;
	entityNum = ent->s.number;

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		node = &g_path.Nodes[i];
		VectorCopy( node->constant.vOrigin, start );

		for ( j = node->constant.wTotalLinkCount - 1; j >= 0; j-- )
		{
			link = &node->constant.Links[j];
			other = &g_path.Nodes[link->nodeNum];
			if ( SV_SightTraceToEntity( start, disconnectMins, disconnectMaxs, other->constant.vOrigin, entityNum, MASK_ACTORSOLID ) )
			{
				Path_DisconnectPath( ent, node, link );
			}
		}
	}
}

/*
==============
Path_UpdateBadPlaceCountForLink
==============
*/
static void Path_UpdateBadPlaceCountForLink( pathlink_t *pLink, int teamflags, int delta )
{
	int i;
	int iNewCount;

	for ( i = 0; i < ARRAY_COUNT( pLink->ubBadPlaceCount ); i++ )
	{
		if ( !( teamflags & ( 1 << i ) ) )
		{
			continue;
		}

		iNewCount = pLink->ubBadPlaceCount[i] + delta;
		if ( iNewCount < 0 )
		{
			Scr_Error( "Bad place underflow -- negative count" );
		}
		else if ( iNewCount > 255 )
		{
			Scr_Error( "Bad place overflow -- count exceeds 255" );
		}
		pLink->ubBadPlaceCount[i] = iNewCount;
	}
}

/*
==============
Path_UpdateArcBadPlaceCount

Adds delta to every link that goes into the arc or toward its center.
side0 and side1 are the planes of the arc sides; [2] is the plane distance.
==============
*/
void Path_UpdateArcBadPlaceCount( badplace_arc_t *arc, int teamflags, int delta )
{
	pathnode_t *node;
	pathnode_t *other;
	pathlink_t *pLink;
	float fRadiusSqrd;
	float fHeightSqrd;
	float fMaxRadiusSqrd;
	float fMaxHeightSqrd;
	float fPosDeltaSqrd;
	float fHeightDeltaSqrd;
	float fCentroidDeltaSqrd;
	float fOtherDeltaSqrd;
	int i;
	int j;
	float angle;
	float scale;
	qboolean bLess180;
	vec3_t centroid;
	vec3_t forward;
	vec3_t side0;
	vec3_t side1;
	vec3_t vPosDelta;
	vec3_t vOtherDelta;
	vec3_t vDir;
	vec2_t vCentroidDelta;
	vec2_t vOtherCentroidDelta;

	YawVectors( arc->angle0, NULL, side0 );
	YawVectors( arc->angle1, NULL, side1 );
	side0[0] = -side0[0];
	side0[1] = -side0[1];
	side0[2] = Dot2Product( side0, arc->origin );
	side1[2] = Dot2Product( side1, arc->origin );

	angle = arc->angle1 - arc->angle0;
	if ( angle < 0 )
	{
		angle += 360;
	}
	bLess180 = angle < 180;

	YawVectors( arc->angle0 + angle * 0.5f, forward, NULL );
	scale = arc->radius * ( (float)sin( angle * ( M_PI / 360 ) ) / angle * ( 240 / M_PI ) );
	centroid[0] = arc->origin[0] + forward[0] * scale;
	centroid[1] = arc->origin[1] + forward[1] * scale;

	fRadiusSqrd = I_square( arc->radius );
	fHeightSqrd = I_square( arc->halfheight );
	fMaxRadiusSqrd = I_square( arc->radius + 256 );
	fMaxHeightSqrd = I_square( arc->halfheight + 128 );

	for ( i = 0; i < g_path.iNodeCount; i++ )
	{
		node = &g_path.Nodes[i];
		VectorSubtract( node->constant.vOrigin, arc->origin, vPosDelta );
		fPosDeltaSqrd = Vec2Multiply( vPosDelta );
		if ( fPosDeltaSqrd >= fMaxRadiusSqrd )
		{
			continue;
		}
		fHeightDeltaSqrd = I_square( vPosDelta[2] );
		if ( fHeightDeltaSqrd >= fMaxHeightSqrd )
		{
			continue;
		}

		Vector2Subtract( centroid, node->constant.vOrigin, vCentroidDelta );
		fCentroidDeltaSqrd = Vec2Multiply( vCentroidDelta );

		for ( j = 0; j < node->constant.wTotalLinkCount; j++ )
		{
			pLink = &node->constant.Links[j];
			other = &g_path.Nodes[pLink->nodeNum];
			VectorSubtract( other->constant.vOrigin, arc->origin, vOtherDelta );
			fOtherDeltaSqrd = Vec2Multiply( vOtherDelta );

			// only links that go toward the center
			Vector2Subtract( centroid, other->constant.vOrigin, vOtherCentroidDelta );
			if ( Vec2Multiply( vOtherCentroidDelta ) > fCentroidDeltaSqrd )
			{
				continue;
			}

			if ( vPosDelta[2] >= arc->halfheight )
			{
				if ( vOtherDelta[2] >= arc->halfheight )
				{
					continue;
				}
			}
			else if ( vPosDelta[2] <= -arc->halfheight && vOtherDelta[2] <= -arc->halfheight )
			{
				continue;
			}

			// both ends outside: the link must cross the cylinder
			if ( fPosDeltaSqrd > fRadiusSqrd && fOtherDeltaSqrd > fRadiusSqrd )
			{
				VectorSubtract( other->constant.vOrigin, node->constant.vOrigin, vDir );
				const float fB = -Dot2Product( vDir, vPosDelta );
				if ( fB <= 0 )
				{
					continue;
				}

				const float fA = Vec2Multiply( vDir );
				const float fC = fPosDeltaSqrd - fRadiusSqrd;
				const float fDiscriminant = fB * fB - fC * fA;
				if ( fDiscriminant <= 0 )
				{
					continue;
				}

				const float fRoot = sqrt( fDiscriminant );
				const float t0 = ( fB - fRoot ) / fA;
				if ( t0 >= 1 )
				{
					continue;
				}

				const float fHeight0 = vDir[2] * t0 + vPosDelta[2];
				if ( I_square( fHeight0 ) > fHeightSqrd )
				{
					const float t1 = ( fRoot + fB ) / fA;
					if ( t1 >= 1 )
					{
						continue;
					}

					const float fHeight1 = t1 * vDir[2] + vPosDelta[2];
					if ( I_square( fHeight1 ) > fHeightSqrd && fHeight1 * fHeight0 >= 0 )
					{
						continue;
					}
				}
			}

			if ( arc->angle0 != 0 || arc->angle1 != 360 )
			{
				const float fDistNode0 = Dot2Product( side0, node->constant.vOrigin ) - side0[2];
				const float fDistNode1 = Dot2Product( side1, node->constant.vOrigin ) - side1[2];
				const float fDistOther0 = Dot2Product( side0, other->constant.vOrigin ) - side0[2];
				const float fDistOther1 = Dot2Product( side1, other->constant.vOrigin ) - side1[2];

				if ( bLess180 )
				{
					if ( fDistNode0 < 0 && fDistOther0 < 0 )
					{
						continue;
					}
					if ( fDistNode1 < 0 && fDistOther1 < 0 )
					{
						continue;
					}
				}
				else if ( fDistNode0 < 0 && fDistOther0 < 0 )
				{
					if ( fDistNode1 < 0 && fDistOther1 < 0 )
					{
						continue;
					}
				}
			}

			Path_UpdateBadPlaceCountForLink( pLink, teamflags, delta );
		}
	}
}

/*
==============
Path_IsNodeInArc
==============
*/
qboolean Path_IsNodeInArc( pathnode_t *pNode, const vec3_t origin, float radius, float angle0, float angle1, float halfHeight )
{
	return IsPosInsideArc( pNode->constant.vOrigin, 15, origin, radius, angle0, angle1, halfHeight );
}

/*
==============
WriteEntityDisconnectedLinks
==============
*/
void WriteEntityDisconnectedLinks( gentity_t *ent, SaveGame *save )
{
	int infoIndex;

	infoIndex = ent->disconnectedLinks;
	if ( !infoIndex )
	{
		return;
	}

	do
	{
		SaveMemory_SaveWrite( &g_path.pathLinkInfoArray[infoIndex], sizeof( PathLinkInfo ), save );
		infoIndex = g_path.pathLinkInfoArray[infoIndex].next;
	}
	while ( infoIndex != ent->disconnectedLinks );
}

/*
==============
ReadEntityDisconnectedLinks
==============
*/
void ReadEntityDisconnectedLinks( gentity_t *ent, SaveGame *save )
{
	int i;
	int infoIndex;
	pathnode_t *node;
	PathLinkInfo info;
	unsigned short prev;
	unsigned short next;

	infoIndex = ent->disconnectedLinks;
	if ( !infoIndex )
	{
		return;
	}

	do
	{
		SaveMemory_LoadRead( &info, sizeof( PathLinkInfo ), save );

		node = &g_path.Nodes[info.from];
		for ( i = node->constant.wTotalLinkCount - 1; node->constant.Links[i].nodeNum != info.to; i-- )
		{
		}
		node->constant.Links[i].disconnectCount++;

		// take the entry out of the free list
		prev = g_path.pathLinkInfoArray[infoIndex].prev;
		next = g_path.pathLinkInfoArray[infoIndex].next;
		g_path.pathLinkInfoArray[prev].next = next;
		g_path.pathLinkInfoArray[next].prev = prev;

		g_path.pathLinkInfoArray[infoIndex] = info;
		infoIndex = g_path.pathLinkInfoArray[infoIndex].next;
	}
	while ( infoIndex != ent->disconnectedLinks );
}
