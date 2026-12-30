#include "../qcommon/qcommon.h"
#include "../game/g_shared.h"
#include "../game/g_local.h"

#define MAX_VEHICLE_NODES			1500
#define MAX_DRAW_PATH_STEPS			50000

// Vehicle nodes hold miles per hour, the game uses units per second
#define MPH_TO_UNITS				17.6f

#define VEHICLE_FRAMETIME			0.05f

struct vn_field_t
{
	const char *name;
	int ofs;
	fieldtype_t type;
};

static ALIGNED(128) vehicle_node_t s_nodes[MAX_VEHICLE_NODES];
static short s_numNodes;

static qboolean s_newDebugLine = qtrue;

// Marks a rotated node without angles
static vec3_t s_invalidAngles = { M_PI, M_PI, M_PI };

#define VN_OFS( x ) ( (size_t)&( (vehicle_node_t *)0 )->x )

static vn_field_t vn_fields[] =
{
	{ "targetname", VN_OFS(name), F_STRING },
	{ "target", VN_OFS(target), F_STRING },
	{ "origin", VN_OFS(origin), F_VECTOR },
	{ "angles", VN_OFS(angles), F_VECTOR },
	{ "speed", VN_OFS(speed), F_FLOAT },
	{ "lookahead", VN_OFS(lookAhead), F_FLOAT },
	{ "script_noteworthy", VN_OFS(script_noteworthy), F_STRING },
	{ NULL, 0, F_INT }
};

/*
==============
VP_AddDebugLine
==============
*/
static void VP_AddDebugLine( const vec3_t start, const vec3_t end, qboolean forceDraw )
{
	static vec3_t s_start;
	static vec3_t s_end;
	static vec3_t s_dir;
	vec3_t dir;

	VectorSubtract(end, start, dir);
	Vec3Normalize(dir);

	if ( s_newDebugLine )
	{
		VectorCopy(start, s_start);
		VectorCopy(end, s_end);
		VectorCopy(dir, s_dir);
		s_newDebugLine = qfalse;
		return;
	}

	// Make the line longer as long as the path is straight
	if ( !(DotProduct(s_dir, dir) < 0.9999f) && !forceDraw )
	{
		VectorCopy(end, s_end);
		return;
	}

	const vec4_t k_lineColor = { 1, 0, 0, 1 };

	G_DebugLine(s_start, s_end, k_lineColor, qtrue, 0);

	VectorCopy(start, s_start);
	VectorCopy(end, s_end);
	VectorCopy(dir, s_dir);
}

/*
==============
VP_SetScriptVariable
==============
*/
static void VP_SetScriptVariable( const char *key, const char *value, vehicle_node_t *node )
{
	unsigned int index;
	int type;

	index = Scr_FindField(key, &type);

	if ( !index )
	{
		return;
	}

	switch ( type )
	{
	case VAR_STRING:
		Scr_AddString(value);
		break;

	case VAR_FLOAT:
		Scr_AddFloat(atof(value));
		break;

	case VAR_INTEGER:
		Scr_AddInt(atoi(value));
		break;

	default:
		return;
	}

	Scr_SetDynamicEntityField(node->index, CLASS_NUM_VEHICLENODE, index);
}

/*
==============
VP_ParseField
==============
*/
static void VP_ParseField( const char *key, const char *value, vehicle_node_t *node )
{
	vn_field_t *f;
	byte *b;
	vec3_t vec;

	b = (byte *)node;

	for ( f = vn_fields; f->name; f++ )
	{
		if ( I_stricmp(f->name, key) )
		{
			continue;
		}

		switch ( f->type )
		{
		case F_STRING:
			Scr_SetString((scr_string_t *)(b + f->ofs), 0);
			*(scr_string_t *)(b + f->ofs) = G_NewString(value);
			break;

		case F_VECTOR:
			VectorClear(vec);
			sscanf(value, "%f %f %f", &vec[0], &vec[1], &vec[2]);
			((float *)(b + f->ofs))[0] = vec[0];
			((float *)(b + f->ofs))[1] = vec[1];
			((float *)(b + f->ofs))[2] = vec[2];
			break;

		case F_INT:
			*(int *)(b + f->ofs) = atoi(value);
			break;

		case F_SHORT:
			*(short *)(b + f->ofs) = atoi(value);
			break;

		case F_BYTE:
			*(byte *)(b + f->ofs) = atoi(value);
			break;

		case F_FLOAT:
			*(float *)(b + f->ofs) = atof(value);
			break;

		case F_VECTORHACK:
			VectorClear(vec);
			sscanf(value, "%f %f %f", &vec[0], &vec[1], &vec[2]);
			*(float *)(b + f->ofs) = AngleNormalize360Accurate(vec[1]);
			break;
		}

		return;
	}

	VP_SetScriptVariable(key, value, node);
}

/*
==============
VP_ParseFields
==============
*/
static void VP_ParseFields( vehicle_node_t *node )
{
	int i;

	for ( i = 0; i < level.spawnVar.numSpawnVars; i++ )
	{
		VP_ParseField(level.spawnVar.spawnVars[i][0], level.spawnVar.spawnVars[i][1], node);
	}
}

/*
==============
VP_ZeroNode
==============
*/
static void VP_ZeroNode( vehicle_node_t *node )
{
	node->name = 0;
	node->target = 0;
	node->script_noteworthy = 0;
}

/*
==============
VP_ClearNode
==============
*/
void VP_ClearNode( vehicle_node_t *node )
{
	Scr_SetString(&node->name, 0);
	Scr_SetString(&node->target, 0);
	Scr_SetString(&node->script_noteworthy, 0);
}

/*
==============
VP_InitNode
==============
*/
static void VP_InitNode( vehicle_node_t *node, short nodeIdx )
{
	VP_ZeroNode(node);

	node->index = nodeIdx;
	node->rotated = qfalse;
	node->speed = -1;
	node->lookAhead = -1;
	VectorClear(node->origin);
	VectorClear(node->dir);
	VectorCopy(s_invalidAngles, node->angles);
	node->length = 0;
	node->nextIdx = -1;
	node->prevIdx = -1;
}

/*
==============
VP_CopyNode
==============
*/
static void VP_CopyNode( const vehicle_node_t *src, vehicle_node_t *dst )
{
	Scr_SetString(&dst->name, src->name);
	Scr_SetString(&dst->target, src->target);
	Scr_SetString(&dst->script_noteworthy, src->script_noteworthy);

	dst->index = src->index;
	dst->rotated = src->rotated;
	dst->speed = src->speed;
	dst->lookAhead = src->lookAhead;
	VectorCopy(src->origin, dst->origin);
	VectorCopy(src->dir, dst->dir);
	VectorCopy(src->angles, dst->angles);
	dst->length = src->length;
	dst->nextIdx = src->nextIdx;
	dst->prevIdx = src->prevIdx;
}

/*
==============
VP_GetNodeIndex
==============
*/
static short VP_GetNodeIndex( scr_string_t name, const float *origin )
{
	vehicle_node_t *node;
	short i;

	if ( !name )
	{
		return -1;
	}

	for ( i = 0; i < s_numNodes; i++ )
	{
		node = &s_nodes[i];

		if ( node->name != name )
		{
			continue;
		}

		if ( !origin || VectorCompare(node->origin, origin) )
		{
			return i;
		}
	}

	return -1;
}

/*
==============
VP_CalcNodeSpeed
==============
*/
static float VP_CalcNodeSpeed( short nodeIdx )
{
	vehicle_node_t *node;
	vehicle_node_t *temp;
	float prevDist;
	float nextDist;
	float totalDist;
	float prevSpeed;
	float nextSpeed;
	float frac;
	short count;

	node = &s_nodes[nodeIdx];

	if ( node->speed >= 0 )
	{
		return node->speed;
	}

	nextDist = 0;
	prevDist = 0;
	nextSpeed = -1;
	prevSpeed = -1;

	if ( node->prevIdx >= 0 )
	{
		count = 0;
		temp = &s_nodes[node->prevIdx];

		while ( count < s_numNodes )
		{
			count++;

			prevDist += temp->length;

			if ( temp->speed >= 0 )
			{
				prevSpeed = temp->speed;
				break;
			}

			if ( temp->prevIdx < 0 || temp->prevIdx == nodeIdx )
			{
				break;
			}

			temp = &s_nodes[temp->prevIdx];
		}
	}

	temp = &s_nodes[nodeIdx];

	count = 0;

	while ( count < s_numNodes )
	{
		count++;

		if ( temp->speed >= 0 )
		{
			nextSpeed = temp->speed;
			break;
		}

		if ( temp->nextIdx < 0 || temp->nextIdx == nodeIdx )
		{
			break;
		}

		nextDist += temp->length;
		temp = &s_nodes[temp->nextIdx];
	}

	if ( prevSpeed < 0 && nextSpeed < 0 )
	{
		return 0;
	}

	if ( prevSpeed < 0 )
	{
		return nextSpeed;
	}

	if ( nextSpeed < 0 )
	{
		return prevSpeed;
	}

	totalDist = prevDist + nextDist;

	if ( totalDist <= 0 )
	{
		return 0;
	}

	frac = prevDist / totalDist;

	return (nextSpeed - prevSpeed) * frac + prevSpeed;
}

/*
==============
VP_CalcNodeLookAhead
==============
*/
static float VP_CalcNodeLookAhead( short nodeIdx )
{
	vehicle_node_t *node;
	vehicle_node_t *temp;
	float prevDist;
	float nextDist;
	float totalDist;
	float prevLook;
	float nextLook;
	float frac;
	short count;

	node = &s_nodes[nodeIdx];

	if ( node->lookAhead >= 0 )
	{
		return node->lookAhead;
	}

	nextDist = 0;
	prevDist = 0;
	nextLook = -1;
	prevLook = -1;

	if ( node->prevIdx >= 0 )
	{
		count = 0;
		temp = &s_nodes[node->prevIdx];

		while ( count < s_numNodes )
		{
			count++;

			prevDist += temp->length;

			if ( temp->lookAhead > 0 )
			{
				prevLook = temp->lookAhead;
				break;
			}

			if ( temp->prevIdx < 0 || temp->prevIdx == nodeIdx )
			{
				break;
			}

			temp = &s_nodes[temp->prevIdx];
		}
	}

	temp = &s_nodes[nodeIdx];

	count = 0;

	while ( count < s_numNodes )
	{
		count++;

		if ( temp->lookAhead > 0 )
		{
			nextLook = temp->lookAhead;
			break;
		}

		if ( temp->nextIdx < 0 || temp->nextIdx == nodeIdx )
		{
			break;
		}

		nextDist += temp->length;
		temp = &s_nodes[temp->nextIdx];
	}

	if ( prevLook < 0 && nextLook < 0 )
	{
		return 0;
	}

	if ( prevLook < 0 )
	{
		return nextLook;
	}

	if ( nextLook < 0 )
	{
		return prevLook;
	}

	totalDist = prevDist + nextDist;

	if ( totalDist <= 0 )
	{
		return 0;
	}

	frac = prevDist / totalDist;

	return (nextLook - prevLook) * frac + prevLook;
}

/*
==============
VP_CalcNodeAngles
==============
*/
static void VP_CalcNodeAngles( short nodeIdx, vec3_t angles )
{
	vehicle_node_t *node;
	vehicle_node_t *temp;
	vec3_t prevAngles;
	vec3_t nextAngles;
	float prevDist;
	float nextDist;
	float totalDist;
	float frac;
	short count;

	node = &s_nodes[nodeIdx];

	if ( !VectorCompare(node->angles, s_invalidAngles) )
	{
		VectorCopy(node->angles, angles);
		return;
	}

#ifdef COD2SP
	nextDist = 0;
	prevDist = 0;
#else // !COD2SP
	prevDist = 0;
	nextDist = 0;
	totalDist = 0;
#endif // COD2SP
	VectorCopy(s_invalidAngles, prevAngles);
	VectorCopy(s_invalidAngles, nextAngles);

	if ( node->prevIdx >= 0 )
	{
		count = 0;
		temp = &s_nodes[node->prevIdx];

		while ( count < s_numNodes )
		{
			count++;

#ifdef COD2SP
			prevDist += temp->length;
#else // !COD2SP
			totalDist += temp->length;
#endif // COD2SP

			if ( !VectorCompare(temp->angles, s_invalidAngles) )
			{
				VectorCopy(temp->angles, prevAngles);
				break;
			}

			if ( temp->prevIdx < 0 || temp->prevIdx == nodeIdx )
			{
				break;
			}

			temp = &s_nodes[temp->prevIdx];
		}

#ifndef COD2SP
		prevDist = totalDist;
#endif // COD2SP
	}

	temp = &s_nodes[nodeIdx];

	count = 0;

	while ( count < s_numNodes )
	{
		count++;

		if ( !VectorCompare(temp->angles, s_invalidAngles) )
		{
			VectorCopy(temp->angles, nextAngles);
			break;
		}

		if ( temp->nextIdx < 0 || temp->nextIdx == nodeIdx )
		{
			break;
		}

		nextDist += temp->length;
		temp = &s_nodes[temp->nextIdx];
	}

	if ( VectorCompare(prevAngles, s_invalidAngles) && VectorCompare(nextAngles, s_invalidAngles) )
	{
		VectorClear(angles);
		return;
	}

	if ( VectorCompare(prevAngles, s_invalidAngles) )
	{
		VectorCopy(nextAngles, angles);
		return;
	}

	if ( VectorCompare(nextAngles, s_invalidAngles) )
	{
		VectorCopy(prevAngles, angles);
		return;
	}

#ifdef COD2SP
	totalDist = prevDist + nextDist;
#else // !COD2SP
	totalDist += nextDist;
#endif // COD2SP

	if ( totalDist <= 0 )
	{
		VectorClear(angles);
		return;
	}

	frac = prevDist / totalDist;

	angles[0] = LerpAngle(prevAngles[0], nextAngles[0], frac);
	angles[1] = LerpAngle(prevAngles[1], nextAngles[1], frac);
	angles[2] = LerpAngle(prevAngles[2], nextAngles[2], frac);
}

/*
==============
VP_GetSpeed
==============
*/
static float VP_GetSpeed( const vehicle_pathpos_t *vpp )
{
	vehicle_node_t *node;
	vehicle_node_t *next;

	node = &s_nodes[vpp->nodeIdx];

	if ( node->nextIdx < 0 )
	{
		return node->speed;
	}

	next = &s_nodes[node->nextIdx];

	return (next->speed - node->speed) * vpp->frac + node->speed;
}

/*
==============
VP_GetLookAhead
==============
*/
static float VP_GetLookAhead( const vehicle_pathpos_t *vpp )
{
	vehicle_node_t *node;
	vehicle_node_t *next;

	node = &s_nodes[vpp->nodeIdx];

	if ( node->nextIdx < 0 )
	{
		return node->lookAhead;
	}

	next = &s_nodes[node->nextIdx];

	return (next->lookAhead - node->lookAhead) * vpp->frac + node->lookAhead;
}

/*
==============
VP_GetSlide
==============
*/
static float VP_GetSlide( const vehicle_pathpos_t *vpp )
{
	vehicle_node_t *node;
	vehicle_node_t *next;

	node = &s_nodes[vpp->nodeIdx];

	if ( node->nextIdx < 0 )
	{
		return node->rotated ? 1.0f : 0.0f;
	}

	next = &s_nodes[node->nextIdx];

	if ( node->rotated && next->rotated )
	{
		return 1;
	}

	if ( !node->rotated && next->rotated )
	{
		return vpp->frac;
	}

	if ( node->rotated && !next->rotated )
	{
		return 1.0f - vpp->frac;
	}

	return 0;
}

/*
==============
VP_GetAngles
==============
*/
static void VP_GetAngles( const vehicle_pathpos_t *vpp, vec3_t angles )
{
	vehicle_node_t *node;
	vehicle_node_t *next;
	vec3_t a1;
	vec3_t a2;
	int i;

	node = &s_nodes[vpp->nodeIdx];

	if ( node->nextIdx < 0 )
	{
		if ( node->rotated )
		{
			VectorCopy(node->angles, angles);
		}

		return;
	}

	next = &s_nodes[node->nextIdx];

	if ( !node->rotated && !next->rotated )
	{
		return;
	}

	if ( node->rotated && next->rotated )
	{
		VectorCopy(node->angles, a1);
		VectorCopy(next->angles, a2);
	}
	else if ( !node->rotated && next->rotated )
	{
		VectorCopy(angles, a1);
		VectorCopy(next->angles, a2);
	}
	else
	{
		VectorCopy(node->angles, a1);
		VectorCopy(angles, a2);
	}

	for ( i = 0; i < 3; i++ )
	{
		angles[i] = LerpAngle(a1[i], a2[i], vpp->frac);
		angles[i] = AngleNormalize180(angles[i]);
	}
}

/*
==============
VP_GetLookAheadXYZ
==============
*/
static void VP_GetLookAheadXYZ( const vehicle_pathpos_t *vpp, vec3_t result )
{
	vehicle_node_t *node;
	float dist;
	short count;

	node = &s_nodes[vpp->nodeIdx];
	dist = node->length * vpp->frac + vpp->lookAhead * vpp->speed;

	count = 0;

	while ( count < s_numNodes )
	{
		count++;

		if ( node->nextIdx < 0 || node->length == 0 )
		{
			dist = 0;
			break;
		}

		if ( dist < node->length )
		{
			break;
		}

		dist -= node->length;
		node = &s_nodes[node->nextIdx];
	}

	VectorMA(node->origin, dist, node->dir, result);
}

/*
==============
VP_UpdatePathPos
==============
*/
static qboolean VP_UpdatePathPos( vehicle_pathpos_t *vpp, const vec3_t dir, short testNode )
{
	vehicle_node_t *node;
	vehicle_node_t *next;
	vec3_t delta;
	float d1;
	float d2;
	float frac;
	short nodeIdx;
	short count;
	qboolean test;

	nodeIdx = vpp->nodeIdx;
	node = &s_nodes[nodeIdx];
	frac = vpp->frac;
	test = qfalse;

	count = 0;

	while ( count < s_numNodes )
	{
		count++;

		node = &s_nodes[nodeIdx];

		if ( nodeIdx == testNode )
		{
			test = qtrue;
		}

		if ( node->nextIdx < 0 || node->length == 0 )
		{
			frac = 0;
			break;
		}

		next = &s_nodes[node->nextIdx];

		VectorSubtract(vpp->origin, node->origin, delta);
		d1 = DotProduct(dir, delta);
		VectorSubtract(next->origin, vpp->origin, delta);
		d2 = DotProduct(dir, delta);

		if ( d1 == 0 && d2 == 0 )
		{
			frac = 0;
			break;
		}

		if ( !(d1 < 0) && !(d2 < 0) )
		{
			frac = d1 / (d1 + d2);
			break;
		}

		nodeIdx = node->nextIdx;
	}

	vpp->nodeIdx = nodeIdx;
	vpp->endOfPath = node->nextIdx < 0;
	vpp->frac = frac;
	vpp->speed = VP_GetSpeed(vpp);
	vpp->lookAhead = VP_GetLookAhead(vpp);
	vpp->slide = VP_GetSlide(vpp);

	return test;
}

/*
==============
VP_BeginSwitchNode
==============
*/
static void VP_BeginSwitchNode( const vehicle_pathpos_t *vpp )
{
	short nodeIdx;

	nodeIdx = VP_GetNodeIndex(vpp->switchNode[0].name, NULL);

	if ( nodeIdx >= 0 )
	{
		VP_CopyNode(&vpp->switchNode[0], &s_nodes[nodeIdx]);
	}
}

/*
==============
VP_EndSwitchNode
==============
*/
static void VP_EndSwitchNode( const vehicle_pathpos_t *vpp )
{
	short nodeIdx;

	nodeIdx = VP_GetNodeIndex(vpp->switchNode[0].name, NULL);

	if ( nodeIdx >= 0 )
	{
		VP_CopyNode(&vpp->switchNode[1], &s_nodes[nodeIdx]);
	}
}

/*
==============
VP_DrawPath
==============
*/
static void VP_DrawPath( const vehicle_pathpos_t *vpp )
{
	vehicle_pathpos_t prevVPP;
	vehicle_pathpos_t nextVPP;
	vehicle_node_t *node;
	qboolean done;
	qboolean looped;
	int count;
	short loopNode;
	vec3_t mins;
	vec3_t maxs;

	prevVPP = *vpp;
	count = 0;
	done = qfalse;
	loopNode = -1;
	nextVPP = *vpp;
	s_newDebugLine = qtrue;

	while ( !done )
	{
		count++;

		if ( count > MAX_DRAW_PATH_STEPS )
		{
			Com_Printf("WARNING: Invalid vehicle path.  Possible infinite loop\n");
			break;
		}

		if ( prevVPP.nodeIdx != vpp->nodeIdx )
		{
			loopNode = vpp->nodeIdx;
		}

		prevVPP = nextVPP;
		looped = G_VehUpdatePathPos(&nextVPP, loopNode);

		if ( nextVPP.endOfPath || looped )
		{
			done = qtrue;
		}

		VP_AddDebugLine(prevVPP.origin, nextVPP.origin, done);
	}

	const vec4_t k_boxColor1 = { 0, 1, 0, 1 };
	const vec4_t k_boxColor2 = { 0, 0, 1, 1 };

	node = &s_nodes[vpp->nodeIdx];
	count = 0;

	while ( count < s_numNodes )
	{
		count++;

		VectorSet(mins, -4, -4, -4);
		VectorSet(maxs, 4, 4, 4);

		if ( node == &s_nodes[vpp->nodeIdx] )
		{
			G_DebugBox(node->origin, mins, maxs, node->angles[1], k_boxColor1, qtrue, 0);
		}
		else
		{
			G_DebugBox(node->origin, mins, maxs, node->angles[1], k_boxColor2, qtrue, 0);
		}

		if ( node->nextIdx < 0 || node->nextIdx == vpp->nodeIdx )
		{
			break;
		}

		node = &s_nodes[node->nextIdx];
	}
}

/*
==============
G_InitVehiclePaths
==============
*/
void G_InitVehiclePaths()
{
	s_numNodes = 0;
}

/*
==============
G_FreeVehiclePaths
==============
*/
void G_FreeVehiclePaths()
{
	vehicle_node_t *node;
	short i;

	for ( i = 0; i < s_numNodes; i++ )
	{
		node = &s_nodes[i];

		Scr_FreeEntityNum(node->index, CLASS_NUM_VEHICLENODE);
		Scr_SetString(&node->name, 0);
		Scr_SetString(&node->target, 0);
		Scr_SetString(&node->script_noteworthy, 0);
	}

	s_numNodes = 0;
}

/*
==============
G_FreeVehiclePathsScriptInfo
==============
*/
void G_FreeVehiclePathsScriptInfo()
{
	short i;

	for ( i = 0; i < s_numNodes; i++ )
	{
		Scr_FreeEntityNum(s_nodes[i].index, CLASS_NUM_VEHICLENODE);
	}
}

/*
==============
G_SetupVehiclePaths
==============
*/
void G_SetupVehiclePaths()
{
	vehicle_node_t *node;
	short i;
	short j;

	for ( i = 0; i < s_numNodes; i++ )
	{
		node = &s_nodes[i];

		if ( node->target )
		{
			node->nextIdx = VP_GetNodeIndex(node->target, NULL);
		}

		for ( j = 0; j < s_numNodes; j++ )
		{
			if ( i != j && node->name == s_nodes[j].target )
			{
				node->prevIdx = j;
				break;
			}
		}

		if ( node->nextIdx == i )
		{
			node->nextIdx = -1;
		}

		if ( node->prevIdx == i )
		{
			node->prevIdx = -1;
		}
	}

	for ( i = 0; i < s_numNodes; i++ )
	{
		node = &s_nodes[i];

		if ( node->nextIdx < 0 )
		{
			continue;
		}

		VectorSubtract(s_nodes[node->nextIdx].origin, node->origin, node->dir);
		node->length = Vec3Normalize(node->dir);

		if ( !node->rotated )
		{
			vectoangles(node->dir, node->angles);
		}
	}

	for ( i = 0; i < s_numNodes; i++ )
	{
		node = &s_nodes[i];

		node->speed = VP_CalcNodeSpeed(i);
		node->lookAhead = VP_CalcNodeLookAhead(i);

		if ( node->speed < 0 )
		{
			Com_Error(ERR_DROP, "\x15" "Vehicle path node at( %f, %f, %f ) has negative speed\n", node->origin[0], node->origin[1], node->origin[2]);
		}

		if ( node->rotated )
		{
			VP_CalcNodeAngles(i, node->angles);
		}

		node->angles[0] = AngleNormalize180(node->angles[0]);
		node->angles[1] = AngleNormalize180(node->angles[1]);
		node->angles[2] = AngleNormalize180(node->angles[2]);

		// A vehicle can not leave a node without speed
		if ( node->speed <= 0 || node->lookAhead <= 0 )
		{
			node->nextIdx = -1;
		}

		if ( node->nextIdx < 0 )
		{
			if ( node->speed <= 0 )
			{
				node->speed = 1;
			}

			if ( node->lookAhead <= 0 )
			{
				node->lookAhead = 1;
			}
		}
	}
}

/*
==============
G_DrawVehiclePaths
==============
*/
void G_DrawVehiclePaths()
{
	vehicle_pathpos_t vpp;
	const char *name;
	short i;

	name = g_vehicleDrawPath->current.string;

	if ( !name[0] || name[0] == '0' )
	{
		return;
	}

	for ( i = 0; i < s_numNodes; i++ )
	{
		if ( strcmp(SL_ConvertToString(s_nodes[i].name), name) )
		{
			continue;
		}

		VP_ZeroNode(&vpp.switchNode[0]);
		VP_ZeroNode(&vpp.switchNode[1]);
		G_VehSetUpPathPos(&vpp, i);
		VP_DrawPath(&vpp);
		return;
	}
}

/*
==============
G_VehInitPathPos
==============
*/
void G_VehInitPathPos( vehicle_pathpos_t *vpp )
{
	vpp->nodeIdx = -1;
	vpp->endOfPath = qfalse;
	vpp->frac = 0;
	vpp->speed = 0;
	vpp->lookAhead = 0;
	vpp->slide = 0;
	VectorClear(vpp->origin);
	VectorClear(vpp->angles);
	VectorClear(vpp->lookPos);

	VP_InitNode(&vpp->switchNode[0], -1);
	VP_InitNode(&vpp->switchNode[1], -1);
}

/*
==============
G_VehFreePathPos
==============
*/
void G_VehFreePathPos( vehicle_pathpos_t *vpp )
{
	VP_ClearNode(&vpp->switchNode[0]);
	VP_ClearNode(&vpp->switchNode[1]);
}

/*
==============
G_VehSetUpPathPos
==============
*/
void G_VehSetUpPathPos( vehicle_pathpos_t *vpp, short nodeIdx )
{
	vehicle_node_t *node;

	node = &s_nodes[nodeIdx];

	vpp->nodeIdx = nodeIdx;
	vpp->endOfPath = qfalse;
	vpp->frac = 0;
	vpp->speed = node->speed;
	vpp->lookAhead = node->lookAhead;
	vpp->slide = node->rotated ? 1.0f : 0.0f;
	VectorCopy(node->origin, vpp->origin);
	VectorCopy(node->angles, vpp->angles);
	VectorCopy(node->origin, vpp->lookPos);

	VP_InitNode(&vpp->switchNode[0], -1);
	VP_InitNode(&vpp->switchNode[1], -1);
}

/*
==============
G_VehUpdatePathPos
==============
*/
int G_VehUpdatePathPos( vehicle_pathpos_t *vpp, short testNode )
{
	vec3_t lookDir;
	float dist;
	qboolean test;

	test = qfalse;

	if ( vpp->endOfPath )
	{
		return qfalse;
	}

	VP_BeginSwitchNode(vpp);

	VP_GetLookAheadXYZ(vpp, vpp->lookPos);
	VectorSubtract(vpp->lookPos, vpp->origin, lookDir);

	if ( Vec3Normalize(lookDir) > 0 )
	{
		vectoangles(lookDir, vpp->angles);
		vpp->angles[0] = AngleNormalize180(vpp->angles[0]);
		vpp->angles[1] = AngleNormalize180(vpp->angles[1]);
		vpp->angles[2] = AngleNormalize180(vpp->angles[2]);

		dist = vpp->speed * VEHICLE_FRAMETIME;
		VectorMA(vpp->origin, dist, lookDir, vpp->origin);

		test = VP_UpdatePathPos(vpp, lookDir, testNode);
		VP_GetAngles(vpp, vpp->angles);
	}
	else
	{
		vpp->endOfPath = qtrue;
	}

	VP_EndSwitchNode(vpp);

	return test;
}

/*
==============
G_VehSetSwitchNode
==============
*/
void G_VehSetSwitchNode( vehicle_pathpos_t *vpp, short srcNodeIdx, short dstNodeIdx )
{
	vehicle_node_t *srcNode;

	VP_ClearNode(&vpp->switchNode[0]);
	VP_ClearNode(&vpp->switchNode[1]);
	VP_InitNode(&vpp->switchNode[0], -1);
	VP_InitNode(&vpp->switchNode[1], -1);

	if ( srcNodeIdx < 0 || dstNodeIdx < 0 )
	{
		return;
	}

	srcNode = &s_nodes[srcNodeIdx];

	// The first copy leads to the new node, the second one restores the old path
	VP_CopyNode(srcNode, &vpp->switchNode[0]);
	VP_CopyNode(srcNode, &vpp->switchNode[1]);

	vpp->switchNode[0].nextIdx = dstNodeIdx;
	VectorSubtract(s_nodes[dstNodeIdx].origin, srcNode->origin, vpp->switchNode[0].dir);
	vpp->switchNode[0].length = Vec3Normalize(vpp->switchNode[0].dir);
}

/*
==============
SP_info_vehicle_node
==============
*/
void SP_info_vehicle_node( qboolean rotated )
{
	vehicle_node_t *node;

	if ( s_numNodes >= MAX_VEHICLE_NODES )
	{
		Com_Error(ERR_DROP, "\x15" "Hit max vehicle path node count [%d]\n", MAX_VEHICLE_NODES);
	}

	node = &s_nodes[s_numNodes];
	VP_InitNode(node, s_numNodes);
	s_numNodes++;

	VP_ParseFields(node);
	node->rotated = rotated;

	if ( !node->name )
	{
		Com_Error(ERR_DROP, "\x15" "Vehicle path node( %f, %f, %f ) found with no name\n", node->origin[0], node->origin[1], node->origin[2]);
	}

	if ( node->speed >= 0 )
	{
		node->speed *= MPH_TO_UNITS;
	}
}

/*
==============
GScr_GetVehicleNodeIndex
==============
*/
short GScr_GetVehicleNodeIndex( unsigned int index )
{
	scr_entref_t entref;

	entref = Scr_GetEntityRef(index);

	if ( entref.classnum == CLASS_NUM_VEHICLENODE )
	{
		return entref.entnum;
	}

	Scr_ParamError(index, "Not a vehicle node");
	return -1;
}

/*
==============
GScr_AddFieldsForVehicleNode
==============
*/
void GScr_AddFieldsForVehicleNode()
{
	vn_field_t *f;

	for ( f = vn_fields; f->name; f++ )
	{
		Scr_AddClassField(CLASS_NUM_VEHICLENODE, f->name, (unsigned short)(f - vn_fields));
	}
}

/*
==============
GScr_GetVehicleNodeField
==============
*/
void GScr_GetVehicleNodeField( int entnum, int offset )
{
	vn_field_t *f;

	f = &vn_fields[offset];
	Scr_GetGenericField((byte *)&s_nodes[entnum], f->type, f->ofs);
}

/*
==============
GScr_GetVehicleNode
==============
*/
void GScr_GetVehicleNode()
{
	vehicle_node_t *node;
	vehicle_node_t *result;
	vn_field_t *f;
	const char *key;
	unsigned int name;
	unsigned int value;
	int offset;
	short i;

	name = Scr_GetConstString(0);
	key = Scr_GetString(1);
	offset = Scr_GetOffset(CLASS_NUM_VEHICLENODE, key);

	if ( offset < 0 )
	{
		return;
	}

	f = &vn_fields[offset];

	if ( f->type != F_STRING )
	{
		Scr_ParamError(1, "key is not internally a string");
	}

	result = NULL;

	for ( i = 0; i < s_numNodes; i++ )
	{
		node = &s_nodes[i];
		value = *(scr_string_t *)((byte *)node + f->ofs);

		if ( !value || value != name )
		{
			continue;
		}

		if ( result )
		{
			Scr_Error("GetVehicleNode used with more than one node");
		}

		result = node;
	}

	if ( result )
	{
		Scr_AddEntityNum(result->index, CLASS_NUM_VEHICLENODE);
	}
}

/*
==============
GScr_GetVehicleNodeArray
==============
*/
void GScr_GetVehicleNodeArray()
{
	vehicle_node_t *node;
	vn_field_t *f;
	const char *key;
	unsigned int name;
	unsigned int value;
	int offset;
	int i;

	name = Scr_GetConstString(0);
	key = Scr_GetString(1);
	offset = Scr_GetOffset(CLASS_NUM_VEHICLENODE, key);

	if ( offset < 0 )
	{
		return;
	}

	f = &vn_fields[offset];

	if ( f->type != F_STRING )
	{
		Scr_ParamError(1, "key is not internally a string");
	}

	Scr_MakeArray();

	for ( i = 0; i < s_numNodes; i++ )
	{
		node = &s_nodes[i];
		value = *(scr_string_t *)((byte *)node + f->ofs);

		if ( !value || value != name )
		{
			continue;
		}

		Scr_AddEntityNum(node->index, CLASS_NUM_VEHICLENODE);
		Scr_AddArray();
	}
}

/*
==============
GScr_GetAllVehicleNodes
==============
*/
void GScr_GetAllVehicleNodes()
{
	short i;

	Scr_MakeArray();

	for ( i = 0; i < s_numNodes; i++ )
	{
		Scr_AddEntityNum(s_nodes[i].index, CLASS_NUM_VEHICLENODE);
		Scr_AddArray();
	}
}
