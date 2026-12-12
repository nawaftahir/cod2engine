#include "stdafx.h"
#include "q_shared.h"
#include "assertive.h"
#include "../../radiant/qe3.h"
#include "../../radiant/PrefsDlg.h"
#include "../../radiant/refexport.h"

// the 72-byte path node; layout from the node init/copy bodies
struct vp_node_t
{
	const char *targetname;
	const char *target;
	int spawnflags;
	short index;
	short pad;
	int rotated;
	float speed;
	float lookahead;
	float origin[3];
	float dir[3];
	float angles[3];
	float length;
	short next;
	short prev;
};

// the 200-byte follower state; the two nodes at +0x38 and +0x80 are the switch-node pair
struct vp_pos_t
{
	short nodeIdx;
	short endOfPath;
	float frac;
	float speed;
	float lookahead;
	float slide;
	float origin[3];
	float angles[3];
	float lookPos[3];
	vp_node_t switchNode[2];
};

char *ValueForKey(epair_t *&epairs, const char *key);
extern bool HasKey(entity_t *def, const char *key, int unused0);
void GetVectorForKey(entity_t *def, const char *key, float *out);
extern bool FilterBrush(brush_t *brush);
extern void Sys_Printf(const char *fmt, ...);


extern entityInst_t entityInsts;




#define VP_MAX_NODES 1500

static __declspec(align(128)) vp_node_t s_nodes[VP_MAX_NODES];	// 128-aligned in retail here and in CoD2SP_s.exe 1.0 (0x1c8ea80)
static short s_numNodes;
static int s_newDebugLine = 1;
static float s_invalidAngles[3] = { 3.1415927f, 3.1415927f, 3.1415927f };




int R_Add3DLine(GfxPointVertex *verts, const float *p1, const float *p2, const void *color, int width, int vertCount, int maxVertCount);
int G_VehUpdatePathPos(vp_pos_t *pos, int stopNode);
vp_pos_t *G_VehSetUpPathPos(vp_pos_t *pos, short nodeIdx);
extern "C" void Com_Printf(const char *fmt, ...);

#define vp_assert0(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 0, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }
#define vp_assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }

void VP_AddDebugLine(const float *from, const float *to, int forceFlush)
{
	vec3_t dir;
	GfxPointVertex verts[2];
	static float s_lastFrom[3], s_lastTo[3], s_lastDir[3];
	dir[0] = to[0] - from[0];
	dir[1] = to[1] - from[1];
	dir[2] = to[2] - from[2];
	Vec3Normalize(dir);

	if ( s_newDebugLine )
	{
		s_newDebugLine = 0;
	}
	else
	{
		if ( !( s_lastDir[2] * dir[2] + s_lastDir[1] * dir[1] + s_lastDir[0] * dir[0] < 0.9999f || forceFlush ) )
		{
			s_lastTo[0] = to[0];
			s_lastTo[1] = to[1];
			s_lastTo[2] = to[2];
			return;
		}

		verts[0].xyz[0] = s_lastFrom[0];
		verts[0].xyz[1] = s_lastFrom[1];
		verts[0].xyz[2] = s_lastFrom[2];
		re.ColorToBytes(g_qeglobals.d_savedinfo.colors[10], verts[0].color);
		verts[1].xyz[0] = s_lastTo[0];
		verts[1].xyz[1] = s_lastTo[1];
		verts[1].xyz[2] = s_lastTo[2];
		*(unsigned int *)verts[1].color = *(unsigned int *)verts[0].color;
		re.AddLines(1, 1, verts);
	}

	s_lastFrom[0] = from[0];
	s_lastFrom[1] = from[1];
	s_lastFrom[2] = from[2];
	s_lastTo[0] = to[0];
	s_lastTo[1] = to[1];
	s_lastTo[2] = to[2];
	s_lastDir[0] = dir[0];
	s_lastDir[1] = dir[1];
	s_lastDir[2] = dir[2];
}

void VP_DrawArrow(const float *origin, const float *angles)
{
	int arrowSize = g_PrefsDlg.m_nVehArrowSize;
	float size;
	float pts[5][3];
	float mtx[4][3];
	float world[5][3];
	unsigned int color;
	GfxPointVertex verts[12];
	int vertCount;
	int i;

	if ( arrowSize <= 0 )
		return;

	size = (float)arrowSize;

	pts[0][0] = 0.5f;
	pts[0][1] = 0.0f;
	pts[0][2] = 0.0f;
	pts[1][0] = -0.5f;
	pts[1][1] = -0.40000001f;
	pts[1][2] = 0.0f;
	pts[2][0] = -0.5f;
	pts[2][1] = 0.40000001f;
	pts[2][2] = 0.0f;
	pts[3][0] = -0.5f;
	pts[3][1] = 0.0f;
	pts[3][2] = 0.40000001f;
	pts[4][0] = -0.5f;
	pts[4][1] = 0.0f;
	pts[4][2] = 0.0f;

	AnglesToAxis(angles, (vec3_t *)mtx);
	mtx[3][0] = origin[0];
	mtx[3][1] = origin[1];
	mtx[3][2] = origin[2];

	for ( i = 0; i < 5; i++ )
	{
		pts[i][0] = size * pts[i][0];
		pts[i][1] = pts[i][1] * size;
		pts[i][2] = size * pts[i][2];
		MatrixTransformVector43(pts[i], mtx, world[i]);
	}

	re.ColorToBytes(g_qeglobals.d_savedinfo.colors[10], &color);

	vertCount = 0;
	vertCount = R_Add3DLine(verts, world[0], world[1], &color, 1, vertCount, 12);
	vertCount = R_Add3DLine(verts, world[1], world[2], &color, 1, vertCount, 12);
	vertCount = R_Add3DLine(verts, world[2], world[0], &color, 1, vertCount, 12);
	vertCount = R_Add3DLine(verts, world[3], world[4], &color, 1, vertCount, 12);
	vertCount = R_Add3DLine(verts, world[4], origin, &color, 1, vertCount, 12);
	vertCount = R_Add3DLine(verts, origin, world[3], &color, 1, vertCount, 12);

#line 158
	vp_assert1( vertCount == ARRAY_COUNT( verts ) );

	if ( vertCount )
		re.AddLines(vertCount / 2, 1, verts);
}

void VP_InitNode(vp_node_t *node, short index)
{
	node->targetname = 0;
	node->target = 0;
	node->spawnflags = 0;
	node->index = index;
	node->rotated = 0;
	node->speed = -1.0f;
	node->lookahead = -1.0f;
	VectorClear(node->origin);
	VectorClear(node->dir);
	VectorCopy(s_invalidAngles, node->angles);
	node->length = 0.0f;
	node->next = -1;
	node->prev = -1;
}

void VP_CopyNode(const vp_node_t *src, vp_node_t *dst)
{
	dst->targetname = src->targetname;
	dst->target = src->target;
	dst->spawnflags = src->spawnflags;
	dst->index = src->index;
	dst->rotated = src->rotated;
	dst->speed = src->speed;
	dst->lookahead = src->lookahead;
	VectorCopy(src->origin, dst->origin);
	VectorCopy(src->dir, dst->dir);
	VectorCopy(src->angles, dst->angles);
	dst->length = src->length;
	dst->next = src->next;
	dst->prev = src->prev;
}

short VP_GetNodeIndex(const char *targetname, const float *origin)
{
	if ( !targetname )
		return -1;

	for ( short i = 0; i < s_numNodes; i++ )
	{
		vp_node_t *node = &s_nodes[i];
		if ( !strcmp(node->targetname, targetname)
			&& ( !origin || ( node->origin[0] == origin[0] && node->origin[1] == origin[1] && node->origin[2] == origin[2] ) ) )
			return i;
	}
	return -1;
}

int VP_IsNodeReachable(short from, short to)
{
	short hops;
	short next;
	vp_node_t *node;

	if ( from < 0 )
		return 0;
	if ( to < 0 )
		return 0;

	hops = 0;
	node = &s_nodes[from];
	if ( s_numNodes <= 0 )
		return 0;

	for ( ;; )
	{
		next = node->next;
		hops++;
		if ( next == to )
			break;
		if ( next >= 0 && next != from )
		{
			node = &s_nodes[next];
			if ( hops < s_numNodes )
				continue;
		}
		return 0;
	}

	return 1;
}

float VP_CalcNodeSpeed(short index)
{
	vp_node_t *node = &s_nodes[index];
	if ( node->speed >= 0.0f )
		return node->speed;

	float prevDist, nextDist, prevValue, nextValue;
	prevValue = nextValue = -1.0f;
	prevDist = nextDist = 0.0f;
	short i;

	if ( node->prev >= 0 )
	{
		i = 0;
		vp_node_t *prev = &s_nodes[node->prev];
		while ( i < s_numNodes )
		{
			i++;
			prevDist += prev->length;
			if ( prev->speed >= 0.0f )
			{
				prevValue = prev->speed;
				break;
			}
			if ( prev->prev < 0 || prev->prev == index )
				break;
			prev = &s_nodes[prev->prev];
		}
	}

	node = &s_nodes[index];
	i = 0;
	while ( i < s_numNodes )
	{
		i++;
		if ( node->speed >= 0.0f )
		{
			nextValue = node->speed;
			break;
		}
		if ( node->next < 0 || node->next == index )
			break;
		nextDist += node->length;
		node = &s_nodes[node->next];
	}

	if ( prevValue < 0.0f && nextValue < 0.0f )
		return 0.0f;
	if ( prevValue < 0.0f )
		return nextValue;
	if ( nextValue < 0.0f )
		return prevValue;

	float total = nextDist + prevDist;
	if ( total <= 0.0f )
		return 0.0f;
	float frac = prevDist / total;
	float value = (nextValue - prevValue) * frac + prevValue;
	return value;
}

float VP_CalcNodeLookAhead(short index)
{
	vp_node_t *node = &s_nodes[index];
	if ( node->lookahead >= 0.0f )
		return node->lookahead;

	float prevDist, nextDist, prevValue, nextValue;
	prevValue = nextValue = -1.0f;
	prevDist = nextDist = 0.0f;
	short i;

	if ( node->prev >= 0 )
	{
		i = 0;
		vp_node_t *prev = &s_nodes[node->prev];
		while ( i < s_numNodes )
		{
			i++;
			prevDist += prev->length;
			if ( prev->lookahead > 0.0f )
			{
				prevValue = prev->lookahead;
				break;
			}
			if ( prev->prev < 0 || prev->prev == index )
				break;
			prev = &s_nodes[prev->prev];
		}
	}

	node = &s_nodes[index];
	i = 0;
	while ( i < s_numNodes )
	{
		i++;
		if ( node->lookahead > 0.0f )
		{
			nextValue = node->lookahead;
			break;
		}
		if ( node->next < 0 || node->next == index )
			break;
		nextDist += node->length;
		node = &s_nodes[node->next];
	}

	if ( prevValue < 0.0f && nextValue < 0.0f )
		return 0.0f;
	if ( prevValue < 0.0f )
		return nextValue;
	if ( nextValue < 0.0f )
		return prevValue;

	float total = nextDist + prevDist;
	if ( total <= 0.0f )
		return 0.0f;
	float frac = prevDist / total;
	float value = (nextValue - prevValue) * frac + prevValue;
	return value;
}

void VP_CalcNodeAngles(float *out, short index)
{
	vp_node_t *node = &s_nodes[index];
	if ( !VectorCompare(node->angles, s_invalidAngles) )
	{
		VectorCopy(node->angles, out);
		return;
	}

	vec3_t prevAngles;
	vec3_t nextAngles;
	float prevDist, nextDist;
	short i;
	prevDist = nextDist = 0.0f;
	VectorCopy(s_invalidAngles, prevAngles);
	VectorCopy(s_invalidAngles, nextAngles);

	if ( node->prev >= 0 )
	{
		i = 0;
		vp_node_t *prev = &s_nodes[node->prev];
		while ( i < s_numNodes )
		{
			i++;
			prevDist += prev->length;
			if ( !VectorCompare(prev->angles, s_invalidAngles) )
			{
				VectorCopy(prev->angles, prevAngles);
				break;
			}
			if ( prev->prev < 0 || prev->prev == index )
				break;
			prev = &s_nodes[prev->prev];
		}
	}

	node = &s_nodes[index];
	i = 0;
	while ( i < s_numNodes )
	{
		i++;
		if ( !VectorCompare(node->angles, s_invalidAngles) )
		{
			VectorCopy(node->angles, nextAngles);
			break;
		}
		if ( node->next < 0 || node->next == index )
			break;
		nextDist += node->length;
		node = &s_nodes[node->next];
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

	float total = nextDist + prevDist;
	if ( total <= 0.0f )
	{
		VectorClear(out);
		return;
	}
	float frac = prevDist / total;
	for ( int j = 0; j < 3; j++ )
	{
		float target = nextAngles[j];
		if ( target - prevAngles[j] > 180.0f )
			target -= 360.0f;
		if ( target - prevAngles[j] < -180.0f )
			target += 360.0f;
		target = (target - prevAngles[j]) * frac + prevAngles[j];
		out[j] = target;
	}
}

float VP_GetSpeed(const vp_pos_t *pos)
{
	vp_node_t *node = &s_nodes[pos->nodeIdx];
	short next = node->next;
	float value;

	if ( next < 0 )
		return node->speed;

	value = s_nodes[next].speed;
	value = ( value - node->speed ) * pos->frac + node->speed;
	return value;
}

float VP_GetLookAhead(const vp_pos_t *pos)
{
	vp_node_t *node = &s_nodes[pos->nodeIdx];
	short next = node->next;
	float value;

	if ( next < 0 )
		return node->lookahead;

	value = s_nodes[next].lookahead;
	value = ( value - node->lookahead ) * pos->frac + node->lookahead;
	return value;
}

float VP_GetSlide(const vp_pos_t *pos)
{
	vp_node_t *node = &s_nodes[pos->nodeIdx];
	if ( node->next < 0 )
		return node->rotated ? 1.0f : 0.0f;

	vp_node_t *next = &s_nodes[node->next];
	if ( node->rotated && next->rotated )
		return 1.0f;
	if ( !node->rotated && next->rotated )
		return pos->frac;
	if ( node->rotated && !next->rotated )
		return 1.0f - pos->frac;
	return 0.0f;
}

void VP_GetAngles(const vp_pos_t *pos, float *angles)
{
	vp_node_t *node = &s_nodes[pos->nodeIdx];
	short next = node->next;
	vp_node_t *nextNode;
	float from[3];
	float to[3];
	int i;

	if ( next < 0 )
	{
		if ( node->rotated )
		{
			angles[0] = node->angles[0];
			angles[1] = node->angles[1];
			angles[2] = node->angles[2];
		}
		return;
	}

	nextNode = &s_nodes[next];

	if ( !node->rotated && !nextNode->rotated )
		return;

	if ( node->rotated && nextNode->rotated )
	{
		from[0] = node->angles[0];
		from[1] = node->angles[1];
		from[2] = node->angles[2];
		to[0] = nextNode->angles[0];
		to[1] = nextNode->angles[1];
		to[2] = nextNode->angles[2];
	}
	else if ( !node->rotated && nextNode->rotated )
	{
		from[0] = angles[0];
		from[1] = angles[1];
		from[2] = angles[2];
		to[0] = nextNode->angles[0];
		to[1] = nextNode->angles[1];
		to[2] = nextNode->angles[2];
	}
	else
	{
		from[0] = node->angles[0];
		from[1] = node->angles[1];
		from[2] = node->angles[2];
		to[0] = angles[0];
		to[1] = angles[1];
		to[2] = angles[2];
	}

	for ( i = 0; i < 3; i++ )
	{
		angles[i] = LerpAngle(from[i], to[i], pos->frac);
		angles[i] = AngleNormalize180(angles[i]);
	}
}

void VP_GetLookAheadXYZ(const vp_pos_t *pos, float *out)
{
	short hops = 0;
	vp_node_t *node = &s_nodes[pos->nodeIdx];
	float dist = pos->lookahead * pos->speed;
	dist = node->length * pos->frac + dist;

	if ( s_numNodes > 0 )
	{
		for ( ;; )
		{
			short next = node->next;
			hops++;
			if ( next < 0 || node->length == 0.0f )
			{
				dist = 0.0f;
				break;
			}
			if ( dist < node->length )
				break;
			dist = dist - node->length;
			node = &s_nodes[next];
			if ( hops < s_numNodes )
				continue;
			break;
		}
	}

	out[0] = dist * node->dir[0] + node->origin[0];
	out[1] = dist * node->dir[1] + node->origin[1];
	out[2] = dist * node->dir[2] + node->origin[2];
}

int VP_UpdatePathPos(vp_pos_t *pos, const float *dir, short stopNode)
{
	short nodeIdx = pos->nodeIdx;
	vp_node_t *node = &s_nodes[nodeIdx];
	float frac = pos->frac;
	int hitStop = 0;

	short i = 0;
	while ( i < s_numNodes )
	{
		i++;
		node = &s_nodes[nodeIdx];
		if ( nodeIdx == stopNode )
			hitStop = 1;
		short nextIdx = node->next;
		if ( nextIdx < 0 || node->length == 0.0f )
		{
			frac = 0.0f;
			break;
		}

		vp_node_t *next = &s_nodes[nextIdx];
		vec3_t delta;
		VectorSubtract(pos->origin, node->origin, delta);
		float back = DotProduct(delta, dir);
		VectorSubtract(next->origin, pos->origin, delta);
		float ahead = DotProduct(delta, dir);

		if ( back == 0.0f && ahead == 0.0f )
		{
			frac = 0.0f;
			break;
		}
		if ( back < 0.0f || ahead < 0.0f )
		{
			nodeIdx = nextIdx;
			continue;
		}
		frac = back / (back + ahead);
		break;
	}

	pos->nodeIdx = nodeIdx;
	pos->endOfPath = node->next < 0;
	pos->frac = frac;
	pos->speed = VP_GetSpeed(pos);
	pos->lookahead = VP_GetLookAhead(pos);
	pos->slide = VP_GetSlide(pos);
	return hitStop;
}

void VP_BeginSwitchNode(vp_pos_t *pos)
{
	short slot = VP_GetNodeIndex(pos->switchNode[0].targetname, 0);

	if ( slot >= 0 )
		VP_CopyNode(&pos->switchNode[0], &s_nodes[slot]);
}

void VP_EndSwitchNode(vp_pos_t *pos)
{
	short slot = VP_GetNodeIndex(pos->switchNode[0].targetname, 0);

	if ( slot >= 0 )
		VP_CopyNode(&pos->switchNode[1], &s_nodes[slot]);
}

void VP_DrawPath(const vp_pos_t *start)
{
	vp_pos_t prev;
	vp_pos_t cur;
	int steps = 0;
	int elapsed = 0;
	int maxTime = g_PrefsDlg.m_nVehArrowTime;
	if ( maxTime < 0 )
		maxTime = 0;

	int done = 0;
	int stopNode = -1;
	prev = *start;
	cur = *start;
	s_newDebugLine = 1;

	while ( !done )
	{
		if ( ++steps > 50000 )
		{
			Com_Printf("WARNING: Invalid vehicle path.  Possible infinite loop\n");
			return;
		}
		int node = start->nodeIdx;
		if ( prev.nodeIdx != (short)node )
			stopNode = node;

		prev = cur;
		int hitStop = G_VehUpdatePathPos(&cur, stopNode);
		if ( cur.endOfPath || hitStop )
			done = 1;
		VP_AddDebugLine(prev.origin, cur.origin, done);

		if ( elapsed > maxTime )
		{
			VP_DrawArrow(cur.origin, cur.angles);
			elapsed = 0;
		}
		else
		{
			elapsed += 50;
		}
	}

}

void G_InitVehiclePaths()
{
	s_numNodes = 0;
}

void G_FreeVehiclePaths()
{
	s_numNodes = 0;
}

void G_SetupVehiclePaths()
{
	for ( short i = 0; i < s_numNodes; i++ )
	{
		vp_node_t *node = &s_nodes[i];
		if ( node->target )
			node->next = VP_GetNodeIndex(node->target, 0);
		for ( short j = 0; j < s_numNodes; j++ )
		{
			if ( i != j && !strcmp(node->targetname, s_nodes[j].target) )
			{
				node->prev = j;
				break;
			}
		}
		if ( node->next == i )
			node->next = -1;
		if ( node->prev == i )
			node->prev = -1;
	}

	for ( short i = 0; i < s_numNodes; i++ )
	{
		vp_node_t *node = &s_nodes[i];
		if ( node->next >= 0 )
		{
			const float *origin = s_nodes[node->next].origin;
			VectorSubtract(origin, node->origin, node->dir);
			node->length = Vec3Normalize(node->dir);
			if ( !node->rotated )
				vectoangles(node->dir, node->angles);
		}
	}

	for ( short i = 0; i < s_numNodes; i++ )
	{
		vp_node_t *node = &s_nodes[i];
		node->speed = VP_CalcNodeSpeed(i);
		node->lookahead = VP_CalcNodeLookAhead(i);
		if ( node->rotated )
			VP_CalcNodeAngles(node->angles, i);

		node->angles[0] = AngleNormalize180(node->angles[0]);
		node->angles[1] = AngleNormalize180(node->angles[1]);
		node->angles[2] = AngleNormalize180(node->angles[2]);

		if ( node->speed <= 0.0f || node->lookahead <= 0.0f )
			node->next = -1;
		if ( node->next < 0 )
		{
			if ( node->speed <= 0.0f )
				node->speed = 1.0f;
			if ( node->lookahead <= 0.0f )
				node->lookahead = 1.0f;
		}
	}
}

void G_DrawVehiclePaths()
{
	brush_t *brush;
	entityInst_t *ent;
	eclass_t *eclass;
	vp_node_t *node;
	vp_pos_t pos;
	short selNode;
	short i;

	if ( (g_qeglobals.d_savedinfo.exclude & 4) != 0 )
		return;
	if ( selected_brushes.next == &selected_brushes )
		return;

	brush = selected_brushes.prev;

#line 1276
	vp_assert0( brush );
	vp_assert0( brush->owner );
	vp_assert0( brush->owner->def == brush->def->owner );

	eclass = brush->owner->def->eclass;
	if ( !eclass->fixedsize || ( stricmp(eclass->name, "info_vehicle_node") && stricmp(eclass->name, "info_vehicle_node_rotate") ) )
		return;

	s_numNodes = 0;

	for ( ent = ((entityInst_t *)&entityInsts)->next; ent != (entityInst_t *)&entityInsts; ent = ent->next )
	{
		eclass = ent->def->eclass;
		if ( !eclass->fixedsize || ( stricmp(eclass->name, "info_vehicle_node") && stricmp(eclass->name, "info_vehicle_node_rotate") ) )
			continue;
		if ( FilterBrush(ent->brushes.ownerNext) )
			continue;

		if ( s_numNodes >= VP_MAX_NODES )
		{
			Sys_Printf("Warning: Max vehicle Nodes hit [%d]\n", VP_MAX_NODES);
			break;
		}

		node = &s_nodes[s_numNodes];
		VP_InitNode(node, s_numNodes);

		if ( !stricmp(eclass->name, "info_vehicle_node_rotate") )
			node->rotated = 1;

		node->targetname = ValueForKey(ent->def->epairs, "targetname");
		node->target = ValueForKey(ent->def->epairs, "target");
		node->spawnflags = atoi(ValueForKey(ent->def->epairs, "spawnflags")) & 1;

		if ( node->targetname && *node->targetname )
		{
			const char *value = ValueForKey(ent->def->epairs, "speed");

			if ( value && *value )
				node->speed = atof(value) * 17.6f;

			value = ValueForKey(ent->def->epairs, "lookahead");
			if ( value && *value )
				node->lookahead = (float)atof(value);

			VectorCopy(ent->def->origin, node->origin);
			if ( HasKey(ent->def, "angles", 0) )
				GetVectorForKey(ent->def, "angles", node->angles);
			s_numNodes++;
		}
	}

	G_SetupVehiclePaths();

	selNode = VP_GetNodeIndex(ValueForKey(brush->owner->def->epairs, "targetname"), brush->owner->def->origin);
	if ( selNode >= 0 )
	{
		for ( i = 0; i < s_numNodes; i++ )
		{
			if ( s_nodes[i].spawnflags )
			{
				if ( i == selNode || VP_IsNodeReachable(i, selNode) )
					VP_DrawPath(G_VehSetUpPathPos(&pos, i));
			}
		}
	}
}

void G_VehInitPathPos(vp_pos_t *pos)
{
	pos->nodeIdx = -1;
	pos->endOfPath = 0;
	pos->frac = 0.0f;
	pos->speed = 0.0f;
	pos->lookahead = 0.0f;
	pos->slide = 0.0f;
	VectorClear(pos->origin);
	VectorClear(pos->angles);
	VectorClear(pos->lookPos);
	VP_InitNode(&pos->switchNode[0], -1);
	VP_InitNode(&pos->switchNode[1], -1);
}

// Empty in retail.
extern "C" void G_VehFreePathPos() {}

vp_pos_t *G_VehSetUpPathPos(vp_pos_t *pos, short nodeIdx)
{
	vp_node_t *node = &s_nodes[nodeIdx];

	pos->nodeIdx = nodeIdx;
	pos->endOfPath = 0;
	pos->frac = 0.0f;
	pos->speed = node->speed;
	pos->lookahead = node->lookahead;
	pos->slide = node->rotated ? 1.0f : 0.0f;
	VectorCopy(node->origin, pos->origin);
	VectorCopy(node->angles, pos->angles);
	VectorCopy(node->origin, pos->lookPos);
	VP_InitNode(&pos->switchNode[0], -1);
	VP_InitNode(&pos->switchNode[1], -1);
	return pos;
}

int G_VehUpdatePathPos(vp_pos_t *pos, int stopNode)
{
	int result = 0;
	vec3_t vec;

	if ( pos->endOfPath )
		return 0;

	VP_BeginSwitchNode(pos);
	VP_GetLookAheadXYZ(pos, pos->lookPos);
	VectorSubtract(pos->lookPos, pos->origin, vec);
	float len = Vec3Normalize(vec);
	if ( len > 0.0f )
	{
		vectoangles(vec, pos->angles);
		pos->angles[0] = AngleNormalize180(pos->angles[0]);
		pos->angles[1] = AngleNormalize180(pos->angles[1]);
		pos->angles[2] = AngleNormalize180(pos->angles[2]);
		VectorMA(pos->origin, pos->speed * 0.05f, vec, pos->origin);
		result = VP_UpdatePathPos(pos, vec, (short)stopNode);
		VP_GetAngles(pos, pos->angles);
	}
	else
	{
		pos->endOfPath = 1;
	}

	VP_EndSwitchNode(pos);
	return result;
}

void G_VehSetSwitchNode(vp_pos_t *pos, short src, short dst)
{
	VP_InitNode(&pos->switchNode[0], -1);
	VP_InitNode(&pos->switchNode[1], -1);
	if ( src >= 0 && dst >= 0 )
	{
		vp_node_t *srcNode = &s_nodes[src];
		vp_node_t *dstNode = &s_nodes[dst];
		VP_CopyNode(srcNode, &pos->switchNode[0]);
		VP_CopyNode(srcNode, &pos->switchNode[1]);
		pos->switchNode[0].next = dst;
		VectorSubtract(dstNode->origin, srcNode->origin, pos->switchNode[0].dir);
		pos->switchNode[0].length = Vec3Normalize(pos->switchNode[0].dir);
	}
}
