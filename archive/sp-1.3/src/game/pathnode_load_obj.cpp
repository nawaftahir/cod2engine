#include "../qcommon/qcommon.h"
#include "../qcommon/cm_public.h"
#include "../script/script_public.h"
#include "../server/server.h"
#include "g_shared.h"
#include "g_local.h"
#include "pathnode.h"
#include "actor.h"
#include "actor_physics.h"

inline void YawVectors2D(const float yaw, vec2_t forward, vec2_t right)
{
	float angle = yaw * ((float)M_PI / 180.0f);
	float s;
	float c;

	FastSinCos(angle, &s, &c);
	if (forward)
	{
		forward[0] = c;
		forward[1] = s;
	}
	if (right)
	{
		right[0] = s;
		right[1] = -c;
	}
}

#define PATH_DATA_VERSION 8
#define LUMP_PATHCONNECTIONS 38
#define NODE_EXPAND_DIST 256.0f

#define MASK_NODE_SIGHT ( CONTENTS_SOLID | CONTENTS_FOILAGE | CONTENTS_SKY | CONTENTS_AI_NOSIGHT | CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_UNKNOWN | CONTENTS_BODY )

#define NODEOFS( x ) ( (int)&( ( (pathnode_t *)0 )->constant.x ) )

struct nodeLoadField_t
{
	const char *name;
	int ofs;
	fieldtype_t type;
};

struct nodespawn_t
{
	const char *name;
	nodeType type;
};

struct pathstatic_t
{
	pathnode_t *nodes;
	pathlink_t *pathLinks;
	int visBytes;
	byte *pathVis;
	unsigned short *chainNodes;
	unsigned short *chainNodesRev;
	pathnode_t **indirectNodes;
	int nodeTreeCount;
	pathnode_tree_t *nodeTree;
	const char *pathsError;
	byte *pathbuf;
};

static nodeLoadField_t fields[] =
{
	{ "targetname", NODEOFS( targetname ), F_STRING },
	{ "target", NODEOFS( target ), F_STRING },
	{ "animscript", NODEOFS( animscript ), F_STRING },
	{ "script_noteworthy", NODEOFS( script_noteworthy ), F_STRING },
	{ "origin", NODEOFS( vOrigin ), F_VECTOR },
	{ "angles", NODEOFS( fAngle ), F_VECTORHACK },
	{ "radius", NODEOFS( fRadius ), F_FLOAT },
	{ "spawnflags", NODEOFS( spawnflags ), F_SHORT },
	{ "type", NODEOFS( type ), F_INT },
	{ NULL }
};

// yaw from the node to the point the actor attacks from
static const float nodeAttackOffset[NODE_NUMTYPES] =
{
	0, 0, 0, 0, 0, 0,
	-90.0f, // cover right
	90.0f, // cover left
	-90.0f, // cover wide right
	90.0f, // cover wide left
};

// Original name unknown.
static const float nodeAttackDist = 44.0f;

static const nodespawn_t nodespawns[] =
{
	{ "node_pathnode", NODE_PATHNODE },
	{ "node_cover_stand", NODE_COVER_STAND },
	{ "node_cover_crouch", NODE_COVER_CROUCH },
	{ "node_cover_crouch_window", NODE_COVER_CROUCH_WINDOW },
	{ "node_cover_prone", NODE_COVER_PRONE },
	{ "node_cover_right", NODE_COVER_RIGHT },
	{ "node_cover_left", NODE_COVER_LEFT },
	{ "node_cover_wide_right", NODE_COVER_WIDE_RIGHT },
	{ "node_cover_wide_left", NODE_COVER_WIDE_LEFT },
	{ "node_concealment_stand", NODE_CONCEALMENT_STAND },
	{ "node_concealment_crouch", NODE_CONCEALMENT_CROUCH },
	{ "node_concealment_prone", NODE_CONCEALMENT_PRONE },
	{ "node_reacquire", NODE_REACQUIRE },
	{ "node_balcony", NODE_BALCONY },
	{ "node_scripted", NODE_SCRIPTED },
	{ "node_negotiation_begin", NODE_NEGOTIATION_BEGIN },
	{ "node_negotiation_end", NODE_NEGOTIATION_END },
	{ "node_turret", NODE_TURRET },
	{ NULL }
};

// spawnflags the mapper may not set on a node type
static const int nodeFlagsCleared[NODE_NUMTYPES] =
{
	0, // bad node
	0, // path
	PNF_DONTSTAND, // cover stand
	PNF_DONTCROUCH, // cover crouch
	PNF_DONTCROUCH, // cover crouch window
	PNF_DONTPRONE, // cover prone
	0, // cover right
	0, // cover left
	0, // cover wide right
	0, // cover wide left
	PNF_DONTSTAND, // conceal stand
	PNF_DONTCROUCH, // conceal crouch
	PNF_DONTPRONE, // conceal prone
	0, // reacquire
	PNF_DONTSTAND, // balcony
	0, // scripted
	PNF_DONTLINK, // begin
	PNF_DONTLINK, // end
	PNF_DONTCROUCH, // turret
};

static pathstatic_t pathstatic;
// Unused; original name unknown.
int marker_pathnode_load_obj;
static int g_nodeCount;

/*
No symbol names these functions, the names are ours: Path_StaticNodeCount, G_ParsePathnodeField, G_ParsePathnodeFields,
Path_SetError, Path_vtos, Path_IsNegotiationLink, Path_AllocTreeNode, Path_LoadPathData, Path_CanLink, Path_AddLink,
Path_GetNodeEyePos, Path_StaticVisEntry, Path_StaticExpandedVisEntry, Path_AnyNodeVisible, Path_BuildVis,
Path_WriteShort, Path_WriteInt.
*/

// Empty and unused; original name unknown.
void Path_Stub1(void)
{
}

// Empty and unused; original name unknown.
void Path_Stub2(void)
{
}

// Unused; original name unknown.
int Path_Stub3(float value)
{
	return *(int *)&value;
}

/*
==============
G_PathsError
==============
*/
const char *G_PathsError()
{
	return pathstatic.pathsError;
}

/*
==============
Path_CreateNodes
==============
*/
pathnode_t *Path_CreateNodes()
{
	memset( &pathstatic, 0, sizeof( pathstatic ) );
	pathstatic.nodes = (pathnode_t *)Hunk_Alloc( PATH_MAX_NODES * sizeof( pathnode_t ) );

	return pathstatic.nodes;
}

/*
==============
Path_InitStatic
==============
*/
void Path_InitStatic()
{
	g_nodeCount = 0;
}

/*
==============
Path_ShutdownStatic
==============
*/
void Path_ShutdownStatic()
{
	g_nodeCount = 0;

	if ( pathstatic.pathbuf )
	{
		Z_Free( pathstatic.pathbuf );
		pathstatic.pathbuf = NULL;
	}
}

/*
==============
Path_StaticNodeCount
==============
*/
int Path_StaticNodeCount()
{
	return g_nodeCount;
}

/*
==============
G_ParsePathnodeField
==============
*/
static void G_ParsePathnodeField( const char *key, const char *value, pathnode_t *node )
{
	nodeLoadField_t *f;
	unsigned short *str;
	vec3_t vec;

	for ( f = fields; f->name; f++ )
	{
		if ( I_stricmp( f->name, key ) )
		{
			continue;
		}

		switch ( f->type )
		{
		case F_STRING:
			str = (unsigned short *)( (byte *)node + f->ofs );

			if ( *str )
			{
				SL_RemoveRefToString( *str );
			}

			*str = 0;
			*(unsigned short *)( (byte *)node + f->ofs ) = G_NewString( value );
			break;

		case F_VECTOR:
			VectorClear( vec );
			sscanf( value, "%f %f %f", &vec[0], &vec[1], &vec[2] );
			( (float *)( (byte *)node + f->ofs ) )[0] = vec[0];
			( (float *)( (byte *)node + f->ofs ) )[1] = vec[1];
			( (float *)( (byte *)node + f->ofs ) )[2] = vec[2];
			break;

		case F_INT:
			*(int *)( (byte *)node + f->ofs ) = atoi( value );
			break;

		case F_SHORT:
			*(short *)( (byte *)node + f->ofs ) = atoi( value );
			break;

		case F_BYTE:
			*( (byte *)node + f->ofs ) = atoi( value );
			break;

		case F_FLOAT:
			*(float *)( (byte *)node + f->ofs ) = atof( value );
			break;

		case F_VECTORHACK:
			VectorClear( vec );
			sscanf( value, "%f %f %f", &vec[0], &vec[1], &vec[2] );
			*(float *)( (byte *)node + f->ofs ) = AngleNormalize360Accurate( vec[1] );
			break;
		}

		return;
	}
}

/*
==============
G_ParsePathnodeFields
==============
*/
static void G_ParsePathnodeFields( SpawnVar *spawnVar, pathnode_t *node )
{
	// tells whether the map sets "angles"
	node->constant.fAngle = -1.0f;

	for ( int i = 0; i < spawnVar->numSpawnVars; i++ )
	{
		G_ParsePathnodeField( spawnVar->spawnVars[i][0], spawnVar->spawnVars[i][1], node );
	}

	if ( node->constant.fAngle == -1.0f )
	{
		node->constant.fAngle = 0;
	}
	else
	{
		node->constant.spawnflags |= PNF_HASANGLES;
	}
}

/*
==============
SP_spawn_node
==============
*/
static void SP_spawn_node( SpawnVar *spawnVar, nodeType type )
{
	static int overCount = 0;
	pathnode_t *loadNode;
	vec3_t forward;

	if ( g_nodeCount >= PATH_MAX_NODES )
	{
		overCount++;
		Com_Printf( "PATH_MAX_NODES (%i) exceeded.  Nodecount: %d\n", PATH_MAX_NODES, overCount + g_nodeCount );
		return;
	}

	loadNode = &pathstatic.nodes[g_nodeCount];
	memset( loadNode, 0, sizeof( *loadNode ) );
	G_ParsePathnodeFields( spawnVar, loadNode );

	YawVectors( loadNode->constant.fAngle, forward, NULL );
	loadNode->constant.forward[0] = forward[0];
	loadNode->constant.forward[1] = forward[1];

	loadNode->constant.spawnflags &= ~nodeFlagsCleared[type];

	if ( !( ~loadNode->constant.spawnflags & ( PNF_DONTSTAND | PNF_DONTCROUCH | PNF_DONTPRONE ) ) )
	{
		Com_Printf( "^1node at %s has no allowed stances; allowing all instead\n", vtos( loadNode->constant.vOrigin ) );
		loadNode->constant.spawnflags &= ~( PNF_DONTSTAND | PNF_DONTCROUCH | PNF_DONTPRONE );
	}

	switch ( type )
	{
	case NODE_NEGOTIATION_BEGIN:
	case NODE_NEGOTIATION_END:
		loadNode->constant.spawnflags |= PNF_NOTCHAIN;
		break;

	case NODE_TURRET:
		loadNode->constant.spawnflags |= PNF_PRIORITY;
		break;
	}

	loadNode->constant.type = type;
	g_nodeCount++;
}

/*
==============
G_SpawnPathnodeStatic
==============
*/
void G_SpawnPathnodeStatic( SpawnVar *spawnVar, const char *classname )
{
	const nodespawn_t *ns;

	for ( ns = nodespawns; ns->name; ns++ )
	{
		if ( !strcmp( ns->name, classname ) )
		{
			SP_spawn_node( spawnVar, ns->type );
			return;
		}
	}

	Com_Error( ERR_DROP, "%s doesn't have a spawn function", classname );
}

/*
==============
Scr_FreePathnodeFields
==============
*/
void Scr_FreePathnodeFields( pathnode_t *node )
{
	for ( nodeLoadField_t *f = fields; f->name; f++ )
	{
		if ( f->type == F_STRING )
		{
			Scr_SetString( (unsigned short *)( (byte *)node + f->ofs ), 0 );
		}
	}
}

/*
==============
Path_BuildChain_r
==============
*/
static void Path_BuildChain_r( pathnode_t *node, short wChainId, short wChainDepth )
{
	node->constant.wChainId = wChainId;
	node->constant.wChainDepth = wChainDepth;

	if ( !node->constant.target )
	{
		return;
	}

	for ( int i = 0; i < g_nodeCount; i++ )
	{
		if ( pathstatic.nodes[i].constant.targetname != node->constant.target )
		{
			continue;
		}

		if ( node == &pathstatic.nodes[i] )
		{
			Com_Error( ERR_DROP, "\x15" "node '%s' targets itself\n", SL_ConvertToString( node->constant.targetname ) );
		}

		if ( !( pathstatic.nodes[i].constant.spawnflags & PNF_NOTCHAIN ) )
		{
			Path_BuildChain_r( &pathstatic.nodes[i], wChainId, wChainDepth ? wChainDepth + 1 : 0 );
		}
	}
}

/*
==============
compare_pathnodes
==============
*/
static int compare_pathnodes( const void *pe1, const void *pe2 )
{
	const pathnode_t *pNode1 = &pathstatic.nodes[*(unsigned short *)pe1];
	const pathnode_t *pNode2 = &pathstatic.nodes[*(unsigned short *)pe2];
	short wDelta;

	wDelta = pNode2->constant.wChainId - pNode1->constant.wChainId;
	if ( wDelta )
	{
		return wDelta;
	}

	wDelta = pNode1->constant.wChainDepth - pNode2->constant.wChainDepth;
	if ( wDelta )
	{
		return wDelta;
	}

	wDelta = pNode1->constant.wChainParent - pNode2->constant.wChainParent;
	if ( wDelta )
	{
		return wDelta;
	}

	return pNode2->constant.type - pNode1->constant.type;
}

/*
==============
Path_SetError
==============
*/
static void Path_SetError( const char *error )
{
	if ( pathstatic.pathsError )
	{
		return;
	}

	pathstatic.pathsError = error;

	for ( int i = 0; i < g_nodeCount; i++ )
	{
		pathnode_t *node = &pathstatic.nodes[i];

		node->constant.wTotalLinkCount = 0;
		node->dynamic.wLinkCount = 0;
		node->constant.wOverlapNode[0] = -1;
		node->constant.wOverlapNode[1] = -1;
		node->constant.wChainParent = -1;
		node->constant.wChainId = 0;
		node->constant.wChainDepth = 0;
	}
}

/*
==============
Path_BuildChains
==============
*/
int Path_BuildChains( unsigned short **chainNodes, unsigned short **chainNodesRev )
{
	short i;
	short j;
	short wChainId;
	pathnode_t *node;
	pathnode_t *pNodeParent;
	int iBadNodeCount;

	if ( !pathstatic.chainNodes )
	{
		pathstatic.chainNodes = (unsigned short *)Hunk_Alloc( PATH_MAX_NODES * sizeof( unsigned short ) );
	}

	if ( !pathstatic.chainNodesRev )
	{
		pathstatic.chainNodesRev = (unsigned short *)Hunk_Alloc( PATH_MAX_NODES * sizeof( unsigned short ) );
	}

	for ( i = 0; i < g_nodeCount; i++ )
	{
		node = &pathstatic.nodes[i];
		node->constant.wChainParent = -1;

		if ( !node->constant.targetname || ( node->constant.spawnflags & PNF_NOTCHAIN ) )
		{
			continue;
		}

		for ( j = 0; j < g_nodeCount; j++ )
		{
			pNodeParent = &pathstatic.nodes[j];

			if ( pNodeParent->constant.target != node->constant.targetname )
			{
				continue;
			}

			if ( node->constant.wChainParent >= 0 )
			{
				Com_Error( ERR_DROP, "\x15" "multiple nodes target node with name '%s'\n", SL_ConvertToString( node->constant.targetname ) );
			}

			if ( i == j )
			{
				Com_Error( ERR_DROP, "\x15" "node with name '%s' targets itself\n", SL_ConvertToString( node->constant.targetname ) );
			}

			node->constant.wChainParent = j;
			pNodeParent->constant.wChainId = -1;
		}
	}

	for ( i = 0; i < g_nodeCount; i++ )
	{
		node = &pathstatic.nodes[i];

		for ( j = 0; node->constant.wChainParent >= 0 && j < g_nodeCount; j++ )
		{
			if ( node->constant.wChainParent == i )
			{
				Com_Error( ERR_DROP, "\x15" "found chain loop including node with name '%s'\n", SL_ConvertToString( node->constant.targetname ) );
			}

			node = &pathstatic.nodes[node->constant.wChainParent];
		}
	}

	wChainId = 1;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		node = &pathstatic.nodes[i];

		if ( node->constant.wChainId < 0 && node->constant.wChainParent < 0 )
		{
			if ( node->constant.spawnflags & PNF_NOTCHAIN )
			{
				Path_BuildChain_r( node, 0, 0 );
			}
			else
			{
				Path_BuildChain_r( node, wChainId, 1 );
				wChainId++;
			}
		}

		pathstatic.chainNodes[i] = i;
	}

	qsort( pathstatic.chainNodes, g_nodeCount, sizeof( unsigned short ), compare_pathnodes );

	for ( i = 0; i < g_nodeCount; i++ )
	{
		pathstatic.chainNodesRev[pathstatic.chainNodes[i]] = i;
	}

	iBadNodeCount = 0;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		node = &pathstatic.nodes[pathstatic.chainNodes[i]];

		if ( !node->constant.wChainId )
		{
			break;
		}

		if ( node->constant.type == NODE_BADNODE )
		{
			iBadNodeCount++;
			Com_Error( ERR_DROP, "\x15" "Error: bad node [%d] in friendly chain at (%g %g %g)\n", i, node->constant.vOrigin[0], node->constant.vOrigin[1], node->constant.vOrigin[2] );
		}
	}

	{
		int chainNodeCount = i;

		if ( iBadNodeCount )
		{
			Path_SetError( "\n\nBad node in friendly chain\n" );
		}

		*chainNodes = pathstatic.chainNodes;
		*chainNodesRev = pathstatic.chainNodesRev;

		return chainNodeCount;
	}
}

/*
==============
Path_vtos
==============
*/
static const char *Path_vtos( const vec3_t v )
{
	static char str[8][64];
	static int index;
	char *s;

	s = str[index];
	index = ( index + 1 ) & 7;
	Com_sprintf( s, sizeof( str[0] ), "(%f %f %f)", v[0], v[1], v[2] );

	return s;
}

/*
==============
Path_FindOverlappingNodes
==============
*/
void Path_FindOverlappingNodes()
{
	int i;
	int j;
	int iErrorCount;
	float distSq;
	pathnode_t *node;
	pathnode_t *otherNode;
	vec3_t delta;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		pathstatic.nodes[i].constant.wOverlapNode[0] = -1;
		pathstatic.nodes[i].constant.wOverlapNode[1] = -1;
	}

	iErrorCount = 0;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		node = &pathstatic.nodes[i];

		for ( j = 0; j < i; j++ )
		{
			otherNode = &pathstatic.nodes[j];
			VectorSubtract( node->constant.vOrigin, otherNode->constant.vOrigin, delta );
			distSq = Vec2LengthSq( delta );

			if ( distSq > 31 * 31 )
			{
				continue;
			}

			if ( delta[2] < -73 || delta[2] > 73 )
			{
				continue;
			}

			if ( distSq < 1 && !( ( node->constant.spawnflags | otherNode->constant.spawnflags ) & PNF_DONTLINK ) )
			{
				Com_Printf( "ERROR:  Duplicate linking nodes at %f %f %f.  Removed dupe node or set DONTLINK.\n", node->constant.vOrigin[0], node->constant.vOrigin[1], node->constant.vOrigin[2] );
				iErrorCount++;
			}

			if ( node->constant.wOverlapNode[0] < 0 )
			{
				node->constant.wOverlapNode[0] = j;
			}
			else if ( node->constant.wOverlapNode[1] < 0 )
			{
				node->constant.wOverlapNode[1] = j;
			}
			else
			{
				Com_Printf( "WARNING: node at %s overlaps more than 2 other nodes %s %s %s\n",
					Path_vtos( node->constant.vOrigin ),
					Path_vtos( pathstatic.nodes[node->constant.wOverlapNode[0]].constant.vOrigin ),
					Path_vtos( pathstatic.nodes[node->constant.wOverlapNode[1]].constant.vOrigin ),
					Path_vtos( otherNode->constant.vOrigin ) );
				iErrorCount++;
			}

			if ( otherNode->constant.wOverlapNode[0] < 0 )
			{
				otherNode->constant.wOverlapNode[0] = i;
			}
			else if ( otherNode->constant.wOverlapNode[1] < 0 )
			{
				otherNode->constant.wOverlapNode[1] = i;
			}
			else
			{
				Com_Printf( "WARNING: node at %s overlaps more than 2 other nodes %s %s %s\n",
					Path_vtos( otherNode->constant.vOrigin ),
					Path_vtos( pathstatic.nodes[otherNode->constant.wOverlapNode[0]].constant.vOrigin ),
					Path_vtos( pathstatic.nodes[otherNode->constant.wOverlapNode[1]].constant.vOrigin ),
					Path_vtos( node->constant.vOrigin ) );
				iErrorCount++;
			}
		}
	}

	if ( iErrorCount )
	{
		Path_SetError( "\n\nDuplicate/overlap node errors.  Check log for list to fix.\n" );
	}
}

/*
==============
Path_IsNegotiationLink
==============
*/
static qboolean Path_IsNegotiationLink( const pathnode_t *pNodeFrom, const pathnode_t *pNodeTo )
{
	return pNodeFrom->constant.type == NODE_NEGOTIATION_BEGIN && pNodeTo->constant.type == NODE_NEGOTIATION_END && pNodeFrom->constant.target == pNodeTo->constant.targetname;
}

/*
==============
Path_AllocTreeNode
==============
*/
static pathnode_tree_t *Path_AllocTreeNode()
{
	pathstatic.nodeTreeCount++;
	return (pathnode_tree_t *)Hunk_AllocAlignInternal( sizeof( pathnode_tree_t ), 4 );
}

/*
==============
Path_BuildNodeBsp_r
==============
*/
static pathnode_tree_t *Path_BuildNodeBsp_r( pathnode_t **nodes, int numNodes )
{
	int i;
	vec2_t mins;
	vec2_t maxs;
	pathnode_tree_t *tree;
	pathnode_tree_t *child[2];
	pathnode_t *swap;
	int axis;
	int left;
	int right;
	float dist;

	if ( numNodes < 4 )
	{
		tree = Path_AllocTreeNode();
		tree->axis = -1;
		tree->u.s.nodeCount = numNodes;
		tree->u.s.nodes = nodes;

		return tree;
	}

	mins[0] = maxs[0] = nodes[0]->constant.vOrigin[0];
	mins[1] = maxs[1] = nodes[0]->constant.vOrigin[1];

	for ( i = 1; i < numNodes; i++ )
	{
		if ( mins[0] > nodes[i]->constant.vOrigin[0] )
		{
			mins[0] = nodes[i]->constant.vOrigin[0];
		}
		else if ( maxs[0] < nodes[i]->constant.vOrigin[0] )
		{
			maxs[0] = nodes[i]->constant.vOrigin[0];
		}

		if ( mins[1] > nodes[i]->constant.vOrigin[1] )
		{
			mins[1] = nodes[i]->constant.vOrigin[1];
		}
		else if ( maxs[1] < nodes[i]->constant.vOrigin[1] )
		{
			maxs[1] = nodes[i]->constant.vOrigin[1];
		}
	}

	axis = maxs[1] - mins[1] > maxs[0] - mins[0];

	if ( maxs[axis] - mins[axis] <= 192.0f )
	{
		tree = Path_AllocTreeNode();
		tree->axis = -1;
		tree->u.s.nodeCount = numNodes;
		tree->u.s.nodes = nodes;

		return tree;
	}

	dist = ( maxs[axis] + mins[axis] ) * 0.5f;
	left = 0;
	right = numNodes - 1;

	for ( ;; )
	{
		while ( nodes[left]->constant.vOrigin[axis] < dist )
		{
			left++;
		}

		while ( nodes[right]->constant.vOrigin[axis] > dist )
		{
			right--;
		}

		if ( left >= right )
		{
			break;
		}

		swap = nodes[left];
		nodes[left] = nodes[right];
		nodes[right] = swap;
		left++;
		right--;
	}

	// balance the nodes that lie on the plane
	while ( left * 2 < numNodes && nodes[left]->constant.vOrigin[axis] == dist )
	{
		left++;
	}

	while ( left * 2 > numNodes && nodes[left - 1]->constant.vOrigin[axis] == dist )
	{
		left--;
	}

	child[0] = Path_BuildNodeBsp_r( nodes, left );
	child[1] = Path_BuildNodeBsp_r( nodes + left, numNodes - left );

	tree = Path_AllocTreeNode();
	tree->axis = axis;
	tree->dist = dist;
	tree->u.child[0] = child[0];
	tree->u.child[1] = child[1];

	return tree;
}

static void Path_BuildVis( byte *vis, int visBytes );

/*
==============
Path_MakePathDataPermanent
==============
*/
static void Path_MakePathDataPermanent( pathlink_t *LinksBuffer, int iTotalLinks, byte *pVis, int iVisBytes )
{
	byte *visbuf;
	int i;
	int iAccountedLinks;

	iTotalLinks *= sizeof( pathlink_t );

	if ( !pathstatic.pathLinks )
	{
		pathstatic.pathLinks = (pathlink_t *)Hunk_Alloc( iTotalLinks );
	}

	memcpy( pathstatic.pathLinks, LinksBuffer, iTotalLinks );
	iAccountedLinks = 0;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		if ( pathstatic.nodes[i].constant.wTotalLinkCount )
		{
			pathstatic.nodes[i].constant.Links = &pathstatic.pathLinks[iAccountedLinks];
			iAccountedLinks += pathstatic.nodes[i].constant.wTotalLinkCount;
		}
	}

	if ( !pVis )
	{
		iVisBytes = ( g_nodeCount * ( g_nodeCount - 1 ) + 7 ) / 8;
		visbuf = (byte *)Z_Malloc( iVisBytes );
		Path_BuildVis( visbuf, iVisBytes );
		pVis = visbuf;
	}
	else
	{
		visbuf = NULL;
	}

	if ( !pathstatic.pathVis )
	{
		pathstatic.visBytes = iVisBytes;
		pathstatic.pathVis = (byte *)Hunk_Alloc( iVisBytes );
	}

	memcpy( pathstatic.pathVis, pVis, iVisBytes );

	if ( visbuf )
	{
		Z_Free( visbuf );
	}

	if ( !pathstatic.indirectNodes )
	{
		pathstatic.indirectNodes = (pathnode_t **)Hunk_Alloc( g_nodeCount * sizeof( pathnode_t * ) );

		for ( i = 0; i < g_nodeCount; i++ )
		{
			pathstatic.indirectNodes[i] = &pathstatic.nodes[i];
		}

		pathstatic.nodeTree = Path_BuildNodeBsp_r( pathstatic.indirectNodes, g_nodeCount );
	}
}

/*
==============
Path_LoadPathData
==============
*/
static qboolean Path_LoadPathData()
{
	byte *lump;
	const byte *data;
	pathlink_t *LinksBuffer;
	pathlink_t *pLink;
	pathnode_t *pNodeFrom;
	byte *visbuf;
	int visBytes;
	int iTotalLinks;
	int version;
	int nodeCount;
	byte count;
	int i;
	int j;

	if ( !g_nodeCount )
	{
		return qtrue;
	}

	if ( !CM_LoadLump( LUMP_PATHCONNECTIONS, &lump ) )
	{
		return qfalse;
	}

	data = lump;
	version = XModelDataReadInt( &data );

	if ( version != PATH_DATA_VERSION )
	{
		CM_FreeLump();
		return qfalse;
	}

	nodeCount = XModelDataReadShort( &data );

	if ( g_nodeCount != nodeCount )
	{
		Com_Error( ERR_DROP, "\x15" "Path node count mismatch in bsp file. Recompile the map to fix." );
	}

	LinksBuffer = (pathlink_t *)Z_MallocInternal( PATH_MAX_TOTAL_LINKS * sizeof( pathlink_t ) );
	iTotalLinks = 0;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		pNodeFrom = &pathstatic.nodes[i];
		pNodeFrom->constant.wTotalLinkCount = XModelDataReadShort( &data );

		for ( j = 0; j < pNodeFrom->constant.wTotalLinkCount; j++ )
		{
			pLink = &LinksBuffer[iTotalLinks + j];
			pLink->nodeNum = XModelDataReadUnsignedShort( &data );
			pLink->fDist = XModelDataReadFloat( &data );
			pLink->disconnectCount = 0;
			pLink->negotiationLink = Path_IsNegotiationLink( pNodeFrom, &pathstatic.nodes[pLink->nodeNum] );
		}

		iTotalLinks += pNodeFrom->constant.wTotalLinkCount;
	}

	visBytes = ( g_nodeCount * ( g_nodeCount - 1 ) + 7 ) / 8;
	i = 0;
	visbuf = (byte *)Z_Malloc( visBytes );

	// see Path_SavePaths for the run lengths

	while ( i < visBytes )
	{
		count = *data++;

		if ( count & 0x80 )
		{
			j = (byte)~count;

			do
			{
				visbuf[i++] = *data++;
			} while ( --j );
		}
		else
		{
			j = count;
			memset( &visbuf[i], 0, j );
			i += j;
			visbuf[i++] = *data++;
		}
	}

	Path_MakePathDataPermanent( LinksBuffer, iTotalLinks, visbuf, visBytes );
	Z_Free( visbuf );
	Z_Free( LinksBuffer );
	CM_FreeLump();

	return qtrue;
}

/*
==============
Path_LoadPaths
==============
*/
void Path_LoadPaths( int *visBytes, byte **pathVis, int *nodeTreeCount, pathnode_tree_t **nodeTree )
{
	if ( !Path_LoadPathData() )
	{
		Path_SetError( "\n\nMap does not have paths generated.\nRun the game with \"g_connectpaths 1\" to generate paths.\nRun the game with \"g_connectpaths 2\" to generate paths and auto quit.\n" );
	}

	if ( visBytes )
	{
		*visBytes = pathstatic.visBytes;
	}

	*pathVis = pathstatic.pathVis;

	if ( nodeTreeCount )
	{
		*nodeTreeCount = pathstatic.nodeTreeCount;
	}

	*nodeTree = pathstatic.nodeTree;
}

/*
==============
Path_CanLink
==============
*/
static qboolean Path_CanLink( const pathnode_t *pNodeFrom, const pathnode_t *pNodeTo, float *fDist, qboolean *negotiationLink )
{
	actor_physics_t phys;
	vec3_t vDelta;
	vec2_t vMoveDir;
	float fDistSqrd = 0;
	int i;

	if ( Path_IsNegotiationLink( pNodeFrom, pNodeTo ) )
	{
		*negotiationLink = qtrue;
		*fDist = 15;
		return qtrue;
	}

	VectorSubtract( pNodeTo->constant.vOrigin, pNodeFrom->constant.vOrigin, vDelta );

	if ( vDelta[2] < -128 || vDelta[2] > 128 )
	{
		return qfalse;
	}

	if ( Vec2LengthSq( vDelta ) > 256 * 256 )
	{
		return qfalse;
	}

	vMoveDir[0] = pNodeTo->constant.vOrigin[0] - pNodeFrom->constant.vOrigin[0];
	vMoveDir[1] = pNodeTo->constant.vOrigin[1] - pNodeFrom->constant.vOrigin[1];
	*fDist = Vec2Normalize( vMoveDir );
	*negotiationLink = qfalse;

	// walk an actor from one node to the other
	VectorCopy( pNodeFrom->constant.vOrigin, phys.vOrigin );
	VectorClear( phys.vVelocity );
	phys.groundEntNum = ENTITYNUM_WORLD;
	phys.vWishDelta[0] = vMoveDir[0] * 4;
	phys.vWishDelta[1] = vMoveDir[1] * 4;
	phys.vWishDelta[2] = 0;
	phys.bIsAlive = qtrue;
	phys.iEntNum = ENTITYNUM_NONE;
	phys.ePhysicsType = AIPHYS_NORMAL_ABSOLUTE;
	phys.fGravity = g_gravity->current.decimal;
	phys.iMsec = 50;
	VectorSet( phys.vMins, -15.5f, -15.5f, 0 );
	phys.vMaxs[2] = 72;
	phys.vMaxs[0] = 15.5f;
	phys.vMaxs[1] = 15.5f;
	phys.iTraceMask = MASK_ACTORSOLID;

	for ( i = 0; i < 96; i++ )
	{
		fDistSqrd = Vec2DistanceSq( phys.vOrigin, pNodeTo->constant.vOrigin );

		if ( fDistSqrd > 4 * 4 )
		{
			if ( !Actor_Physics( &phys ) || phys.iHitEntnum != ENTITYNUM_NONE )
			{
				return qfalse;
			}
		}
		else
		{
			fDistSqrd = sqrtf( fDistSqrd );
			Vec2Scale( vMoveDir, fDistSqrd, phys.vWishDelta );

			if ( !Actor_Physics( &phys ) || phys.iHitEntnum != ENTITYNUM_NONE )
			{
				return qfalse;
			}

			return fabs( phys.vOrigin[2] - pNodeTo->constant.vOrigin[2] ) <= 18;
		}
	}

	return qfalse;
}

/*
==============
Path_AddLink
==============
*/
static void Path_AddLink( pathnode_t *pNodeFrom, const pathnode_t *pNodeTo, pathlink_t *pLinks, int iMaxLinks )
{
	float fDist;
	qboolean negotiationLink;
	pathlink_t *pLink;

	if ( !Path_CanLink( pNodeFrom, pNodeTo, &fDist, &negotiationLink ) )
	{
		return;
	}

	if ( pNodeFrom->constant.wTotalLinkCount >= iMaxLinks )
	{
		Com_Error( ERR_DROP, "\x15" "PATH_MAX_TOTAL_LINKS (%i) exceeded", PATH_MAX_TOTAL_LINKS );
	}

	pLink = &pLinks[pNodeFrom->constant.wTotalLinkCount];
	pNodeFrom->constant.wTotalLinkCount++;
	pLink->nodeNum = pNodeTo - pathstatic.nodes;
	pLink->fDist = fDist;
	pLink->disconnectCount = 0;
	pLink->negotiationLink = negotiationLink;
}

/*
==============
Path_GetNodeEyePos
==============
*/
static void Path_GetNodeEyePos( const pathnode_t *node, vec3_t eyePos )
{
	if ( Path_IsCoverNode( node ) && ( node->constant.spawnflags & PNF_HASANGLES ) && nodeAttackOffset[node->constant.type] != 0 )
	{
		float s;
		float c;

		FastSinCos( ( node->constant.fAngle + nodeAttackOffset[node->constant.type] ) * ( (float)M_PI / 180.0f ), &s, &c );
		eyePos[0] = node->constant.vOrigin[0] + c * nodeAttackDist;
		eyePos[1] = node->constant.vOrigin[1] + s * nodeAttackDist;
		eyePos[2] = node->constant.vOrigin[2] + ACTOR_EYE_OFFSET;
	}
	else
	{
		eyePos[0] = node->constant.vOrigin[0];
		eyePos[1] = node->constant.vOrigin[1];
		eyePos[2] = node->constant.vOrigin[2] + ACTOR_EYE_OFFSET;
	}
}

/*
==============
Path_StaticVisEntry
==============
*/
static int Path_StaticVisEntry( int iNodeNum1, int iNodeNum2 )
{
	return iNodeNum1 * g_nodeCount + iNodeNum2;
}

/*
==============
Path_StaticExpandedVisEntry
==============
*/
static int Path_StaticExpandedVisEntry( int iNodeNum1, int iNodeNum2 )
{
	return ( iNodeNum1 - 1 ) * g_nodeCount + iNodeNum2;
}

/*
==============
Path_GetExpandedNodeNums_r
==============
*/
static int Path_GetExpandedNodeNums_r( int iNodeNum, float fDistLeft, int *nodeNums, int iNodeCount )
{
	pathnode_t *node;
	int iNewNodeNum;
	int i;
	int j;

	node = &g_path.Nodes[iNodeNum];

	for ( i = 0; i < node->constant.wTotalLinkCount; i++ )
	{
		if ( node->constant.Links[i].fDist > fDistLeft )
		{
			continue;
		}

		iNewNodeNum = node->constant.Links[i].nodeNum;

		for ( j = 0; j < iNodeCount; j++ )
		{
			if ( nodeNums[j] == iNewNodeNum )
			{
				goto nextLink;
			}
		}

		nodeNums[iNodeCount] = iNewNodeNum;
		iNodeCount++;
		iNodeCount = Path_GetExpandedNodeNums_r( iNewNodeNum, fDistLeft - node->constant.Links[i].fDist, nodeNums, iNodeCount );
nextLink:
		;
	}

	return iNodeCount;
}

/*
==============
Path_AnyNodeVisible
==============
*/
static qboolean Path_AnyNodeVisible( const int *iNodeCounts, int (*nodeNums)[PATH_MAX_NODES], const byte *vis )
{
	int i;
	int j;
	int iEntry;

	for ( i = 0; i < iNodeCounts[0]; i++ )
	{
		for ( j = 0; j < iNodeCounts[1]; j++ )
		{
			if ( nodeNums[0][i] == nodeNums[1][j] )
			{
				return qtrue;
			}

			if ( nodeNums[0][i] < nodeNums[1][j] )
			{
				iEntry = Path_StaticVisEntry( nodeNums[0][i], nodeNums[1][j] );
			}
			else
			{
				iEntry = Path_StaticVisEntry( nodeNums[1][j], nodeNums[0][i] );
			}

			if ( vis[iEntry >> 3] & ( 1 << ( iEntry & 7 ) ) )
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}

/*
==============
Path_BuildVis
==============
*/
static void Path_BuildVis( byte *vis, int visBytes )
{
	vec3_t start;
	vec3_t end;
	int hitNum;
	int entry;
	int (*nodeNums)[PATH_MAX_NODES];
	int iNodeCounts[2];
	int count;
	int totalCount;
	int percent;
	int prevPercent;
	int i;
	int j;

	Com_Printf( "Building node vis...\n" );
	memset( vis, 0, visBytes );

	totalCount = g_nodeCount * 2;
	count = 0;
	prevPercent = 0;
	nodeNums = (int (*)[PATH_MAX_NODES])Hunk_AllocateTempMemory( 2 * PATH_MAX_NODES * sizeof( int ) );

	for ( i = 0; i < g_nodeCount; i++ )
	{
		Path_GetNodeEyePos( &pathstatic.nodes[i], start );

		for ( j = i + 1; j < g_nodeCount; j++ )
		{
			Path_GetNodeEyePos( &pathstatic.nodes[j], end );
			hitNum = CM_BoxSightTrace( 0, start, end, vec3_origin, vec3_origin, 0, MASK_NODE_SIGHT );

			if ( !hitNum )
			{
				entry = Path_StaticVisEntry( i, j );
				vis[entry >> 3] |= 1 << ( entry & 7 );
				entry = Path_StaticExpandedVisEntry( j, i );
				vis[entry >> 3] |= 1 << ( entry & 7 );
			}
		}

		count++;
		percent = count * 20 / totalCount * 5;

		if ( percent != prevPercent )
		{
			prevPercent = percent;
			Com_Printf( "%d%%\n", percent );
		}
	}

	for ( i = 0; i < g_nodeCount; i++ )
	{
		nodeNums[0][0] = i;
		iNodeCounts[0] = Path_GetExpandedNodeNums_r( i, NODE_EXPAND_DIST, nodeNums[0], 1 );

		for ( j = i + 1; j < g_nodeCount; j++ )
		{
			entry = Path_StaticExpandedVisEntry( j, i );

			if ( vis[entry >> 3] & ( 1 << ( entry & 7 ) ) )
			{
				continue;
			}

			nodeNums[1][0] = j;
			iNodeCounts[1] = Path_GetExpandedNodeNums_r( j, NODE_EXPAND_DIST, nodeNums[1], 1 );

			if ( Path_AnyNodeVisible( iNodeCounts, nodeNums, vis ) )
			{
				vis[entry >> 3] |= 1 << ( entry & 7 );
			}
		}

		count++;
		percent = count * 20 / totalCount * 5;

		if ( percent != prevPercent )
		{
			prevPercent = percent;
			Com_Printf( "%d%%\n", percent );
		}
	}

	Hunk_FreeTempMemory( nodeNums );
	Com_Printf( "Building node vis done.\n" );
}

/*
==============
Path_ConnectPaths
==============
*/
void Path_ConnectPaths( byte **pathVis, pathnode_tree_t **nodeTree )
{
	int i;
	int j;
	int iTotalLinks;
	pathnode_t *node;
	pathnode_t *pOtherNode;
	pathlink_t *LinksBuffer;
	gentity_t *ent;
	int count;
	int totalCount;
	int percent;
	int prevPercent;
	int *oldContents;

	Com_Printf( "Connecting paths...\n" );

	if ( pathstatic.pathLinks )
	{
		Com_Error( ERR_DROP, "\x15" "Cannot calculate paths on a map_restart if paths already exist" );
	}

	if ( g_nodeCount >= PATH_MAX_NODES )
	{
		Com_Error( ERR_DROP, "\x15" "PATH_MAX_NODES (%i) exceeded.  Check log for nodecount\n", PATH_MAX_NODES );
	}

	oldContents = (int *)Hunk_AllocateTempMemory( MAX_GENTITIES * sizeof( int ) );

	for ( i = 0; i < level.num_entities; i++ )
	{
		ent = &level.gentities[i];

		if ( !ent->r.inuse )
		{
			continue;
		}

		oldContents[i] = ent->r.contents;

		if ( ent->flags & FL_DYNAMICPATH )
		{
			ent->r.contents = 0;
		}
	}

	totalCount = 0;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		node = &pathstatic.nodes[i];

		if ( ( node->constant.spawnflags & PNF_DONTLINK ) || !node->constant.type )
		{
			continue;
		}

		totalCount++;
	}

	prevPercent = 0;
	count = 0;
	LinksBuffer = (pathlink_t *)Z_Malloc( PATH_MAX_TOTAL_LINKS * sizeof( pathlink_t ) );
	iTotalLinks = 0;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		node = &pathstatic.nodes[i];

		if ( ( node->constant.spawnflags & PNF_DONTLINK ) || !node->constant.type )
		{
			continue;
		}

		for ( j = 0; j < g_nodeCount; j++ )
		{
			pOtherNode = &pathstatic.nodes[j];

			if ( ( pOtherNode->constant.spawnflags & PNF_DONTLINK ) || !pOtherNode->constant.type || i == j )
			{
				continue;
			}

			Path_AddLink( node, pOtherNode, &LinksBuffer[iTotalLinks], PATH_MAX_TOTAL_LINKS - iTotalLinks );
		}

		iTotalLinks += node->constant.wTotalLinkCount;

		if ( !pathstatic.nodes[i].constant.wTotalLinkCount )
		{
			Com_Printf( "^1ERROR: Pathnode (%s) at (%g %g %g) has no connections leaving it\n", nodeStringTable[node->constant.type], node->constant.vOrigin[0], node->constant.vOrigin[1], node->constant.vOrigin[2] );
		}

		count++;
		percent = count * 20 / totalCount * 5;

		if ( percent != prevPercent )
		{
			prevPercent = percent;
			Com_Printf( "%d%%\n", percent );
		}
	}

	Com_Printf( "Connecting paths done.\n" );
	Path_MakePathDataPermanent( LinksBuffer, iTotalLinks, NULL, 0 );
	Z_Free( LinksBuffer );

	for ( i = 0; i < level.num_entities; i++ )
	{
		if ( level.gentities[i].r.inuse )
		{
			level.gentities[i].r.contents = oldContents[i];
		}
	}

	Hunk_FreeTempMemory( oldContents );

	*pathVis = pathstatic.pathVis;
	*nodeTree = pathstatic.nodeTree;
}

/*
==============
Path_WriteShort
==============
*/
static byte *Path_WriteShort( byte *buf, short data )
{
	memcpy( buf, &data, sizeof( data ) );
	return buf + sizeof( data );
}

/*
==============
Path_WriteFloat
==============
*/
static byte *Path_WriteFloat( byte *buf, float data )
{
	*(int *)buf = *(int *)&data;
	buf += sizeof( float );
	return buf;
}

/*
==============
Path_SavePaths
==============
*/
void Path_SavePaths()
{
	int i;
	int j;
	int numpaths;
	int visBytes;
	pathnode_t *pNodeFrom;
	pathlink_t *pLink;
	byte *buf;

	if ( !g_nodeCount )
	{
		return;
	}

	Com_Printf( "Saving paths...\n" );
	numpaths = 0;

	for ( i = 0; i < g_nodeCount; i++ )
	{
		numpaths += pathstatic.nodes[i].constant.wTotalLinkCount;
	}

	visBytes = ( g_nodeCount * ( g_nodeCount - 1 ) + 7 ) / 8;
	pathstatic.pathbuf = (byte *)Z_Malloc( ( g_nodeCount + ( numpaths + 1 ) * 3 + visBytes ) * 2 );

	buf = pathstatic.pathbuf;
	*(int *)buf = PATH_DATA_VERSION;
	buf += sizeof( int );
	buf = Path_WriteShort( buf, g_nodeCount );

	for ( i = 0; i < g_nodeCount; i++ )
	{
		pNodeFrom = &pathstatic.nodes[i];
		buf = Path_WriteShort( buf, pNodeFrom->constant.wTotalLinkCount );

		for ( j = 0; j < pNodeFrom->constant.wTotalLinkCount; j++ )
		{
			pLink = &pNodeFrom->constant.Links[j];
			buf = Path_WriteShort( buf, pLink->nodeNum );
			buf = Path_WriteFloat( buf, pLink->fDist );
		}
	}

	// a run of zeros and the byte after it, or the inverted length of a literal run
	for ( i = 0; i < visBytes; )
	{
		if ( i + 1 < visBytes && !pathstatic.pathVis[i] )
		{
			for ( j = i + 1; j < visBytes - 1 && !pathstatic.pathVis[j] && j - i < 127; j++ )
			{
			}

			*buf++ = j - i;
			*buf++ = pathstatic.pathVis[j];
			i = j + 1;
		}
		else
		{
			for ( j = i + 1; j < visBytes && j - i < 127 && ( pathstatic.pathVis[j] || ( j + 1 != visBytes && j - i < 126 && pathstatic.pathVis[j + 1] ) ); j++ )
			{
			}

			*buf++ = ~( j - i );

			for ( ; i < j; i++ )
			{
				*buf++ = pathstatic.pathVis[i];
			}
		}
	}

	SV_SavePaths( (byte *)pathstatic.pathbuf, buf - pathstatic.pathbuf );
	Z_Free( pathstatic.pathbuf );
	pathstatic.pathbuf = NULL;
	Com_Printf( "Saving paths done.\n" );
}
