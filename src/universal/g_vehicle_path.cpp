#ifdef COD2RADIANT
#include "q_shared.h"
#include "assertive.h"
#include "../../radiant/qe3.h"
#include "../../radiant/PrefsDlg.h"
#include "../../radiant/refexport.h"
#include "g_vehicle_path.h"

extern "C" void Com_Printf( const char *fmt, ... );
#else
#include "../qcommon/qcommon.h"
#include "../game/g_shared.h"
#include "../game/g_local.h"
#endif

#define MAX_VEHICLE_NODES			1500
#define MAX_DRAW_PATH_STEPS			50000

#define MPH_TO_UNITS				17.6f

#define VEHICLE_FRAMETIME			0.05f

static ALIGNED(128) vehicle_node_t s_nodes[MAX_VEHICLE_NODES];
static short s_numNodes;

static qboolean s_newDebugLine = qtrue;

static vec3_t s_invalidAngles = { M_PI, M_PI, M_PI };

#ifndef COD2RADIANT
struct vn_field_t
{
	const char *name;
	int ofs;
	fieldtype_t type;
};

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
#endif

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

	if ( !(DotProduct(s_dir, dir) < 0.9999f) && !forceDraw )
	{
		VectorCopy(end, s_end);
		return;
	}

#ifdef COD2RADIANT
	GfxPointVertex verts[2];

	VectorCopy(s_start, verts[0].xyz);
	re.ColorToBytes(g_qeglobals.d_savedinfo.colors[10], verts[0].color);
	VectorCopy(s_end, verts[1].xyz);
	*(unsigned int *)verts[1].color = *(unsigned int *)verts[0].color;
	re.AddLines(1, 1, verts);
#else
	const vec4_t k_lineColor = { 1, 0, 0, 1 };

	G_DebugLine(s_start, s_end, k_lineColor, qtrue, 0);
#endif

	VectorCopy(start, s_start);
	VectorCopy(end, s_end);
	VectorCopy(dir, s_dir);
}

#ifdef COD2RADIANT
static void VP_DrawArrow( const vec3_t origin, const vec3_t angles )
{
	GfxPointVertex verts[12];
	vec3_t pts[5];
	vec3_t world[5];
	vec3_t mtx[4];
	unsigned int color;
	float size;
	int arrowSize;
	int vertCount;
	int i;

	arrowSize = g_PrefsDlg.m_nVehArrowSize;

	if ( arrowSize <= 0 )
	{
		return;
	}

	size = arrowSize;

	VectorSet(pts[0], 0.5f, 0, 0);
	VectorSet(pts[1], -0.5f, -0.4f, 0);
	VectorSet(pts[2], -0.5f, 0.4f, 0);
	VectorSet(pts[3], -0.5f, 0, 0.4f);
	VectorSet(pts[4], -0.5f, 0, 0);

	AnglesToAxis(angles, mtx);
	VectorCopy(origin, mtx[3]);

	for ( i = 0; i < 5; i++ )
	{
		VectorScale(pts[i], size, pts[i]);
		MatrixTransformVector43(pts[i], mtx, world[i]);
	}

	re.ColorToBytes(g_qeglobals.d_savedinfo.colors[10], &color);

	vertCount = 0;
	vertCount = R_Add3DLine(verts, world[0], world[1], &color, 1, vertCount, ARRAY_COUNT(verts));
	vertCount = R_Add3DLine(verts, world[1], world[2], &color, 1, vertCount, ARRAY_COUNT(verts));
	vertCount = R_Add3DLine(verts, world[2], world[0], &color, 1, vertCount, ARRAY_COUNT(verts));
	vertCount = R_Add3DLine(verts, world[3], world[4], &color, 1, vertCount, ARRAY_COUNT(verts));
	vertCount = R_Add3DLine(verts, world[4], origin, &color, 1, vertCount, ARRAY_COUNT(verts));
	vertCount = R_Add3DLine(verts, origin, world[3], &color, 1, vertCount, ARRAY_COUNT(verts));

#line 158
	iassert( vertCount == ARRAY_COUNT( verts ) );

	if ( vertCount )
	{
		re.AddLines(vertCount / 2, 1, verts);
	}
}
#else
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

static void VP_ParseFields( vehicle_node_t *node )
{
	int i;

	for ( i = 0; i < level.spawnVar.numSpawnVars; i++ )
	{
		VP_ParseField(level.spawnVar.spawnVars[i][0], level.spawnVar.spawnVars[i][1], node);
	}
}

static void VP_ZeroNode( vehicle_node_t *node )
{
	node->name = 0;
	node->target = 0;
	node->script_noteworthy = 0;
}

void VP_ClearNode( vehicle_node_t *node )
{
	Scr_SetString(&node->name, 0);
	Scr_SetString(&node->target, 0);
	Scr_SetString(&node->script_noteworthy, 0);
}
#endif

static void VP_InitNode( vehicle_node_t *node, short nodeIdx )
{
#ifdef COD2RADIANT
	node->name = NULL;
	node->target = NULL;
	node->spawnflags = 0;
#else
	VP_ZeroNode(node);
#endif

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

static void VP_CopyNode( const vehicle_node_t *src, vehicle_node_t *dst )
{
#ifdef COD2RADIANT
	dst->name = src->name;
	dst->target = src->target;
	dst->spawnflags = src->spawnflags;
#else
	Scr_SetString(&dst->name, src->name);
	Scr_SetString(&dst->target, src->target);
	Scr_SetString(&dst->script_noteworthy, src->script_noteworthy);
#endif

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

#ifdef COD2RADIANT
static short VP_GetNodeIndex( const char *targetname, const float *origin )
#else
static short VP_GetNodeIndex( scr_string_t targetname, const float *origin )
#endif
{
	vehicle_node_t *node;
	short i;

	if ( !targetname )
	{
		return -1;
	}

	for ( i = 0; i < s_numNodes; i++ )
	{
		node = &s_nodes[i];

#ifdef COD2RADIANT
		if ( strcmp(node->name, targetname) )
#else
		if ( node->name != targetname )
#endif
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

#ifdef COD2RADIANT
static qboolean VP_IsNodeReachable( short from, short to )
{
	vehicle_node_t *node;
	short count;

	if ( from < 0 )
	{
		return qfalse;
	}

	if ( to < 0 )
	{
		return qfalse;
	}

	count = 0;
	node = &s_nodes[from];

	while ( count < s_numNodes )
	{
		count++;

		if ( node->nextIdx == to )
		{
			return qtrue;
		}

		if ( node->nextIdx < 0 || node->nextIdx == from )
		{
			break;
		}

		node = &s_nodes[node->nextIdx];
	}

	return qfalse;
}
#endif

static float VP_CalcNodeSpeed( short index )
{
	vehicle_node_t *node;
	vehicle_node_t *temp;
	float prevDist;
	float nextDist;
	float total;
	float prevValue;
	float nextValue;
	float frac;
	float value;
	short i;

	node = &s_nodes[index];

	if ( node->speed >= 0 )
	{
		return node->speed;
	}

	prevValue = nextValue = -1;
	prevDist = nextDist = 0;

	if ( node->prevIdx >= 0 )
	{
		i = 0;
		temp = &s_nodes[node->prevIdx];

		while ( i < s_numNodes )
		{
			i++;

			prevDist += temp->length;

			if ( temp->speed >= 0 )
			{
				prevValue = temp->speed;
				break;
			}

			if ( temp->prevIdx < 0 || temp->prevIdx == index )
			{
				break;
			}

			temp = &s_nodes[temp->prevIdx];
		}
	}

	temp = &s_nodes[index];

	i = 0;

	while ( i < s_numNodes )
	{
		i++;

		if ( temp->speed >= 0 )
		{
			nextValue = temp->speed;
			break;
		}

		if ( temp->nextIdx < 0 || temp->nextIdx == index )
		{
			break;
		}

		nextDist += temp->length;
		temp = &s_nodes[temp->nextIdx];
	}

	if ( prevValue < 0 && nextValue < 0 )
	{
		return 0;
	}

	if ( prevValue < 0 )
	{
		return nextValue;
	}

	if ( nextValue < 0 )
	{
		return prevValue;
	}

	total = prevDist + nextDist;

	if ( total <= 0 )
	{
		return 0;
	}

	frac = prevDist / total;

	value = (nextValue - prevValue) * frac + prevValue;

	return value;
}

static float VP_CalcNodeLookAhead( short index )
{
	vehicle_node_t *node;
	vehicle_node_t *temp;
	float prevDist;
	float nextDist;
	float total;
	float prevValue;
	float nextValue;
	float frac;
	float value;
	short count;

	node = &s_nodes[index];

	if ( node->lookAhead >= 0 )
	{
		return node->lookAhead;
	}

	prevValue = nextValue = -1;
	prevDist = nextDist = 0;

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
				prevValue = temp->lookAhead;
				break;
			}

			if ( temp->prevIdx < 0 || temp->prevIdx == index )
			{
				break;
			}

			temp = &s_nodes[temp->prevIdx];
		}
	}

	temp = &s_nodes[index];

	count = 0;

	while ( count < s_numNodes )
	{
		count++;

		if ( temp->lookAhead > 0 )
		{
			nextValue = temp->lookAhead;
			break;
		}

		if ( temp->nextIdx < 0 || temp->nextIdx == index )
		{
			break;
		}

		nextDist += temp->length;
		temp = &s_nodes[temp->nextIdx];
	}

	if ( prevValue < 0 && nextValue < 0 )
	{
		return 0;
	}

	if ( prevValue < 0 )
	{
		return nextValue;
	}

	if ( nextValue < 0 )
	{
		return prevValue;
	}

	total = prevDist + nextDist;

	if ( total <= 0 )
	{
		return 0;
	}

	frac = prevDist / total;

	value = (nextValue - prevValue) * frac + prevValue;

	return value;
}

static void VP_CalcNodeAngles( short index, vec3_t out )
{
	vehicle_node_t *node;
	vehicle_node_t *temp;
	vec3_t prevAngles;
	vec3_t nextAngles;
	float prevDist;
	float nextDist;
	float total;
	float frac;
#ifdef COD2RADIANT
	float target;
	int j;
#endif
	short i;

	node = &s_nodes[index];

	if ( !VectorCompare(node->angles, s_invalidAngles) )
	{
		VectorCopy(node->angles, out);
		return;
	}

	prevDist = nextDist = 0;
	VectorCopy(s_invalidAngles, prevAngles);
	VectorCopy(s_invalidAngles, nextAngles);

	if ( node->prevIdx >= 0 )
	{
		i = 0;
		temp = &s_nodes[node->prevIdx];

		while ( i < s_numNodes )
		{
			i++;

			prevDist += temp->length;

			if ( !VectorCompare(temp->angles, s_invalidAngles) )
			{
				VectorCopy(temp->angles, prevAngles);
				break;
			}

			if ( temp->prevIdx < 0 || temp->prevIdx == index )
			{
				break;
			}

			temp = &s_nodes[temp->prevIdx];
		}
	}

	temp = &s_nodes[index];

	i = 0;

	while ( i < s_numNodes )
	{
		i++;

		if ( !VectorCompare(temp->angles, s_invalidAngles) )
		{
			VectorCopy(temp->angles, nextAngles);
			break;
		}

		if ( temp->nextIdx < 0 || temp->nextIdx == index )
		{
			break;
		}

		nextDist += temp->length;
		temp = &s_nodes[temp->nextIdx];
	}

	if ( VectorCompare(prevAngles, s_invalidAngles) && VectorCompare(nextAngles, s_invalidAngles) )
	{
		VectorClear(out);
		return;
	}

	if ( VectorCompare(prevAngles, s_invalidAngles) )
	{
		VectorCopy(nextAngles, out);
		return;
	}

	if ( VectorCompare(nextAngles, s_invalidAngles) )
	{
		VectorCopy(prevAngles, out);
		return;
	}

	total = prevDist + nextDist;

	if ( total <= 0 )
	{
		VectorClear(out);
		return;
	}

	frac = prevDist / total;

#ifdef COD2RADIANT
	for ( j = 0; j < 3; j++ )
	{
		target = nextAngles[j];

		if ( target - prevAngles[j] > 180 )
		{
			target -= 360;
		}

		if ( target - prevAngles[j] < -180 )
		{
			target += 360;
		}

		target = (target - prevAngles[j]) * frac + prevAngles[j];
		out[j] = target;
	}
#else
	out[0] = LerpAngle(prevAngles[0], nextAngles[0], frac);
	out[1] = LerpAngle(prevAngles[1], nextAngles[1], frac);
	out[2] = LerpAngle(prevAngles[2], nextAngles[2], frac);
#endif
}

static float VP_GetSpeed( const vehicle_pathpos_t *pos )
{
	vehicle_node_t *node;
	vehicle_node_t *next;
	float value;

	node = &s_nodes[pos->nodeIdx];

	if ( node->nextIdx < 0 )
	{
		return node->speed;
	}

	next = &s_nodes[node->nextIdx];

	value = next->speed;
	value = (value - node->speed) * pos->frac + node->speed;

	return value;
}

static float VP_GetLookAhead( const vehicle_pathpos_t *pos )
{
	vehicle_node_t *node;
	vehicle_node_t *next;
	float value;

	node = &s_nodes[pos->nodeIdx];

	if ( node->nextIdx < 0 )
	{
		return node->lookAhead;
	}

	next = &s_nodes[node->nextIdx];

	value = next->lookAhead;
	value = (value - node->lookAhead) * pos->frac + node->lookAhead;

	return value;
}

static float VP_GetSlide( const vehicle_pathpos_t *pos )
{
	vehicle_node_t *node;
	vehicle_node_t *next;

	node = &s_nodes[pos->nodeIdx];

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
		return pos->frac;
	}

	if ( node->rotated && !next->rotated )
	{
		return 1.0f - pos->frac;
	}

	return 0;
}

static void VP_GetAngles( const vehicle_pathpos_t *pos, vec3_t angles )
{
	vehicle_node_t *node;
	vehicle_node_t *nextNode;
	vec3_t from;
	vec3_t to;
	int i;

	node = &s_nodes[pos->nodeIdx];

	if ( node->nextIdx < 0 )
	{
		if ( node->rotated )
		{
			VectorCopy(node->angles, angles);
		}

		return;
	}

	nextNode = &s_nodes[node->nextIdx];

	if ( !node->rotated && !nextNode->rotated )
	{
		return;
	}

	if ( node->rotated && nextNode->rotated )
	{
		VectorCopy(node->angles, from);
		VectorCopy(nextNode->angles, to);
	}
	else if ( !node->rotated && nextNode->rotated )
	{
		VectorCopy(angles, from);
		VectorCopy(nextNode->angles, to);
	}
	else
	{
		VectorCopy(node->angles, from);
		VectorCopy(angles, to);
	}

	for ( i = 0; i < 3; i++ )
	{
		angles[i] = LerpAngle(from[i], to[i], pos->frac);
		angles[i] = AngleNormalize180(angles[i]);
	}
}

static void VP_GetLookAheadXYZ( const vehicle_pathpos_t *pos, vec3_t result )
{
	vehicle_node_t *node;
	float dist;
	short count;

	node = &s_nodes[pos->nodeIdx];
#ifdef COD2RADIANT
	dist = pos->lookAhead * pos->speed;
	dist = node->length * pos->frac + dist;
#else
	dist = node->length * pos->frac + pos->lookAhead * pos->speed;
#endif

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

static qboolean VP_UpdatePathPos( vehicle_pathpos_t *pos, const vec3_t dir, short stopNode )
{
	vehicle_node_t *node;
	vehicle_node_t *next;
	vec3_t delta;
	float back;
	float ahead;
	float frac;
	short nodeIdx;
	short nextIdx;
	short i;
	qboolean hitStop;

	nodeIdx = pos->nodeIdx;
	node = &s_nodes[nodeIdx];
	frac = pos->frac;
	hitStop = qfalse;

	i = 0;

	while ( i < s_numNodes )
	{
		i++;

		node = &s_nodes[nodeIdx];

		if ( nodeIdx == stopNode )
		{
			hitStop = qtrue;
		}

		nextIdx = node->nextIdx;

		if ( nextIdx < 0 || node->length == 0 )
		{
			frac = 0;
			break;
		}

		next = &s_nodes[nextIdx];

		VectorSubtract(pos->origin, node->origin, delta);
		back = DotProduct(dir, delta);
		VectorSubtract(next->origin, pos->origin, delta);
		ahead = DotProduct(dir, delta);

		if ( back == 0 && ahead == 0 )
		{
			frac = 0;
			break;
		}

		if ( back < 0 || ahead < 0 )
		{
			nodeIdx = nextIdx;
			continue;
		}

		frac = back / (back + ahead);
		break;
	}

	pos->nodeIdx = nodeIdx;
	pos->endOfPath = node->nextIdx < 0;
	pos->frac = frac;
	pos->speed = VP_GetSpeed(pos);
	pos->lookAhead = VP_GetLookAhead(pos);
	pos->slide = VP_GetSlide(pos);

	return hitStop;
}

static void VP_BeginSwitchNode( const vehicle_pathpos_t *pos )
{
	short slot;

	slot = VP_GetNodeIndex(pos->switchNode[0].name, NULL);

	if ( slot >= 0 )
	{
		VP_CopyNode(&pos->switchNode[0], &s_nodes[slot]);
	}
}

static void VP_EndSwitchNode( const vehicle_pathpos_t *pos )
{
	short slot;

	slot = VP_GetNodeIndex(pos->switchNode[0].name, NULL);

	if ( slot >= 0 )
	{
		VP_CopyNode(&pos->switchNode[1], &s_nodes[slot]);
	}
}

static void VP_DrawPath( const vehicle_pathpos_t *vpp )
{
	vehicle_pathpos_t prev;
	vehicle_pathpos_t cur;
	qboolean done;
	qboolean hitStop;
	int count;
	short stopNode;
#ifdef COD2RADIANT
	int elapsed;
	int maxTime;

	elapsed = 0;
	maxTime = g_PrefsDlg.m_nVehArrowTime;

	if ( maxTime < 0 )
	{
		maxTime = 0;
	}
#else
	vehicle_node_t *node;
	vec3_t mins;
	vec3_t maxs;
#endif

	prev = *vpp;
	count = 0;
	done = qfalse;
	stopNode = -1;
	cur = *vpp;
	s_newDebugLine = qtrue;

	while ( !done )
	{
		count++;

		if ( count > MAX_DRAW_PATH_STEPS )
		{
			Com_Printf("WARNING: Invalid vehicle path.  Possible infinite loop\n");
			break;
		}

		if ( prev.nodeIdx != vpp->nodeIdx )
		{
			stopNode = vpp->nodeIdx;
		}

		prev = cur;
		hitStop = G_VehUpdatePathPos(&cur, stopNode);

		if ( cur.endOfPath || hitStop )
		{
			done = qtrue;
		}

		VP_AddDebugLine(prev.origin, cur.origin, done);

#ifdef COD2RADIANT
		if ( elapsed > maxTime )
		{
			VP_DrawArrow(cur.origin, cur.angles);
			elapsed = 0;
		}
		else
		{
			elapsed += 50;
		}
#endif
	}

#ifndef COD2RADIANT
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
#endif
}

void G_InitVehiclePaths()
{
	s_numNodes = 0;
}

void G_FreeVehiclePaths()
{
#ifndef COD2RADIANT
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
#endif

	s_numNodes = 0;
}

#ifndef COD2RADIANT
void G_FreeVehiclePathsScriptInfo()
{
	short i;

	for ( i = 0; i < s_numNodes; i++ )
	{
		Scr_FreeEntityNum(s_nodes[i].index, CLASS_NUM_VEHICLENODE);
	}
}
#endif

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
#ifdef COD2RADIANT
			if ( i != j && !strcmp(node->name, s_nodes[j].target) )
#else
			if ( i != j && node->name == s_nodes[j].target )
#endif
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

#ifndef COD2RADIANT
		if ( node->speed < 0 )
		{
			Com_Error(ERR_DROP, "\x15" "Vehicle path node at( %f, %f, %f ) has negative speed\n", node->origin[0], node->origin[1], node->origin[2]);
		}
#endif

		if ( node->rotated )
		{
			VP_CalcNodeAngles(i, node->angles);
		}

		node->angles[0] = AngleNormalize180(node->angles[0]);
		node->angles[1] = AngleNormalize180(node->angles[1]);
		node->angles[2] = AngleNormalize180(node->angles[2]);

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

void G_DrawVehiclePaths()
{
#ifdef COD2RADIANT
	vehicle_pathpos_t pos;
	vehicle_node_t *node;
	brush_t *brush;
	entityInst_t *ent;
	eclass_t *eclass;
	const char *value;
	short nodeIdx;
	short i;

	if ( g_qeglobals.d_savedinfo.exclude & 4 )
	{
		return;
	}

	if ( selected_brushes.next == &selected_brushes )
	{
		return;
	}

	brush = selected_brushes.prev;

#line 1276
	assert( brush );
	assert( brush->owner );
	assert( brush->owner->def == brush->def->owner );

	eclass = brush->owner->def->eclass;

	if ( !eclass->fixedsize || (stricmp(eclass->name, "info_vehicle_node") && stricmp(eclass->name, "info_vehicle_node_rotate")) )
	{
		return;
	}

	s_numNodes = 0;

	for ( ent = entityInsts.next; ent != &entityInsts; ent = ent->next )
	{
		eclass = ent->def->eclass;

		if ( !eclass->fixedsize || (stricmp(eclass->name, "info_vehicle_node") && stricmp(eclass->name, "info_vehicle_node_rotate")) )
		{
			continue;
		}

		if ( FilterBrush(ent->brushes.ownerNext) )
		{
			continue;
		}

		if ( s_numNodes >= MAX_VEHICLE_NODES )
		{
			Sys_Printf("Warning: Max vehicle Nodes hit [%d]\n", MAX_VEHICLE_NODES);
			break;
		}

		node = &s_nodes[s_numNodes];
		VP_InitNode(node, s_numNodes);

		if ( !stricmp(eclass->name, "info_vehicle_node_rotate") )
		{
			node->rotated = qtrue;
		}

		node->name = ValueForKey(ent->def->epairs, "targetname");
		node->target = ValueForKey(ent->def->epairs, "target");
		node->spawnflags = atoi(ValueForKey(ent->def->epairs, "spawnflags")) & 1;

		if ( !node->name || !node->name[0] )
		{
			continue;
		}

		value = ValueForKey(ent->def->epairs, "speed");

		if ( value && value[0] )
		{
			node->speed = atof(value) * MPH_TO_UNITS;
		}

		value = ValueForKey(ent->def->epairs, "lookahead");

		if ( value && value[0] )
		{
			node->lookAhead = atof(value);
		}

		VectorCopy(ent->def->origin, node->origin);

		if ( HasKey(ent->def, "angles", 0) )
		{
			GetVectorForKey(ent->def, "angles", node->angles);
		}

		s_numNodes++;
	}

	G_SetupVehiclePaths();

	nodeIdx = VP_GetNodeIndex(ValueForKey(brush->owner->def->epairs, "targetname"), brush->owner->def->origin);

	if ( nodeIdx < 0 )
	{
		return;
	}

	for ( i = 0; i < s_numNodes; i++ )
	{
		if ( !s_nodes[i].spawnflags )
		{
			continue;
		}

		if ( i == nodeIdx || VP_IsNodeReachable(i, nodeIdx) )
		{
			G_VehSetUpPathPos(&pos, i);
			VP_DrawPath(&pos);
		}
	}
#else
	vehicle_pathpos_t pos;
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

		VP_ZeroNode(&pos.switchNode[0]);
		VP_ZeroNode(&pos.switchNode[1]);
		G_VehSetUpPathPos(&pos, i);
		VP_DrawPath(&pos);
		return;
	}
#endif
}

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

void G_VehFreePathPos( vehicle_pathpos_t *vpp )
{
#ifndef COD2RADIANT
	VP_ClearNode(&vpp->switchNode[0]);
	VP_ClearNode(&vpp->switchNode[1]);
#endif
}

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

int G_VehUpdatePathPos( vehicle_pathpos_t *vpp, short testNode )
{
	vec3_t lookDir;
	float dist;
	qboolean result;

	result = qfalse;

	if ( vpp->endOfPath )
	{
		return qfalse;
	}

	VP_BeginSwitchNode(vpp);

	VP_GetLookAheadXYZ(vpp, vpp->lookPos);
	VectorSubtract(vpp->lookPos, vpp->origin, lookDir);

	dist = Vec3Normalize(lookDir);

	if ( dist > 0 )
	{
		vectoangles(lookDir, vpp->angles);
		vpp->angles[0] = AngleNormalize180(vpp->angles[0]);
		vpp->angles[1] = AngleNormalize180(vpp->angles[1]);
		vpp->angles[2] = AngleNormalize180(vpp->angles[2]);

		VectorMA(vpp->origin, vpp->speed * VEHICLE_FRAMETIME, lookDir, vpp->origin);

		result = VP_UpdatePathPos(vpp, lookDir, testNode);
		VP_GetAngles(vpp, vpp->angles);
	}
	else
	{
		vpp->endOfPath = qtrue;
	}

	VP_EndSwitchNode(vpp);

	return result;
}

void G_VehSetSwitchNode( vehicle_pathpos_t *vpp, short srcNodeIdx, short dstNodeIdx )
{
	vehicle_node_t *srcNode;

#ifndef COD2RADIANT
	VP_ClearNode(&vpp->switchNode[0]);
	VP_ClearNode(&vpp->switchNode[1]);
#endif
	VP_InitNode(&vpp->switchNode[0], -1);
	VP_InitNode(&vpp->switchNode[1], -1);

	if ( srcNodeIdx < 0 || dstNodeIdx < 0 )
	{
		return;
	}

	srcNode = &s_nodes[srcNodeIdx];

	VP_CopyNode(srcNode, &vpp->switchNode[0]);
	VP_CopyNode(srcNode, &vpp->switchNode[1]);

	vpp->switchNode[0].nextIdx = dstNodeIdx;
	VectorSubtract(s_nodes[dstNodeIdx].origin, srcNode->origin, vpp->switchNode[0].dir);
	vpp->switchNode[0].length = Vec3Normalize(vpp->switchNode[0].dir);
}

#ifndef COD2RADIANT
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

void GScr_AddFieldsForVehicleNode()
{
	vn_field_t *f;

	for ( f = vn_fields; f->name; f++ )
	{
		Scr_AddClassField(CLASS_NUM_VEHICLENODE, f->name, (unsigned short)(f - vn_fields));
	}
}

void GScr_GetVehicleNodeField( int entnum, int offset )
{
	vn_field_t *f;

	f = &vn_fields[offset];
	Scr_GetGenericField((byte *)&s_nodes[entnum], f->type, f->ofs);
}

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
#endif
