/*
portals.c — Portal generation, BSP tree, cell partitioning, PRT writing

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"

CellPortalLink_t *cellPortalTable[MAX_MAP_CELLS];

int   c_active_portals;
int   c_boundary;
int   c_boundary_sides;
int   c_areas;
int   c_floodedleafs;
int   c_inside;
int   c_outside;
int   c_peak_portals;
int   c_solid;
int   c_tinyportals;
int   debugPortals = 0;
char *g_scriptClassnames[7] =
{
  "info_vehicle_node",
  "info_vehicle_node_rotate",
  "script_model",
  "script_origin",
  "script_vehicle",
  "misc_prefab",
  "script_struct"
};
unsigned char  cellCullGroupBits[MAX_MAP_CELLS * MAX_MAP_CULLGROUPS / 8];


void AddPortalToNodes(portal_t *p, node_t *front, node_t *back);
void RemovePortalFromNode(portal_t *portal, node_t *l);
static int IsExcludedEntity(int unused, const char *classname);
static void AssignPortalBrushSides(bspbrush_t *brushList, tree_t *tree);
static int PortalizeNode(tree_t *tree, int skipBuild);
static int WriteBrushFace(float *verts, FILE *file, const char *material);


/*
================
AllocPortal

Allocates and zero-initializes a portal structure.
================
*/
portal_t *AllocPortal(void)
{
	portal_t	*p;
	
	if (numthreads == 1)
		c_active_portals++;
	if (c_active_portals > c_peak_portals)
		c_peak_portals = c_active_portals;
	
	p = malloc (sizeof(portal_t));
	memset (p, 0, sizeof(portal_t));
	
	return p;
}


/*
================
BaseWindingForNode

Creates a winding for a portal by clipping against adjacent planes.
Starts with a huge base winding (±131072 units) and clips it against all
brush sides that bound the node, producing a winding that fits the actual geometry.
================
*/
winding_t *BaseWindingForNode(node_t *node)
{
  node_t *walkNode;
  winding_t *w;
  plane_t *plane;
  vec3_t flippedNormal;

  w = BaseWindingForPlane(MAP_PLANE(node->planenum)->normal, MAP_PLANE(node->planenum)->dist);

  /* walk up parent chain, clipping base winding against each ancestor's plane */
  #define BASE_WINDING_EPSILON 0.001f
  for ( walkNode = node->parent; walkNode && w; walkNode = walkNode->parent )
  {
    plane = MAP_PLANE(walkNode->planenum);

    if ( walkNode->children[0] == node )
      ChopWindingInPlace(&w, plane->normal, plane->dist, BASE_WINDING_EPSILON);
    else
    {
      VectorSubtract(vec3_origin, plane->normal, flippedNormal);
      ChopWindingInPlace(&w, flippedNormal, -plane->dist, BASE_WINDING_EPSILON);
    }

    node = walkNode;
  }

  return w;
}


/*
================
MakeNodePortal

Creates a portal for a BSP node by clipping the base winding against
all existing portals. If the winding survives, links it to both children.
================
*/
void MakeNodePortal(node_t *node)
{
  winding_t *w;
  portal_t *p;
  portal_t *newPortal;
  float plane[4];
  int s;

  /* create base winding for this node's splitting plane */
  w = BaseWindingForNode(node);

  /* clip against each portal in the node's portal list */
  for ( p = node->portals; p && w; p = p->next[s] )
  {
    if ( p->nodes[0] == node )
    {
      /* front side — use plane directly */
      VectorCopy(p->plane, plane);
      s = 0;
      plane[3] = p->plane[3];
    }
    else if ( p->nodes[1] == node )
    {
      /* back side — flip the plane */
      s = 1;
      VectorSubtract(vec3_origin, p->plane, plane);
      plane[3] = -p->plane[3];
    }
    else
    {
      s = -1;
      plane[3] = 0.0;
      Error("CutNodePortals_r: mislinked portal");
    }

    ChopWindingInPlace(&w, plane, plane[3], ON_EPSILON);
  }

  if ( !w )
    return;

  if ( WindingIsTiny(w) )
  {
    ++c_tinyportals;
    FreeWinding(w);
    return;
  }

  /* allocate and initialize new portal */
  newPortal = AllocPortal();
  memcpy(newPortal, MAP_PLANE(node->planenum), sizeof(plane_t));
  newPortal->hint = node;
  newPortal->winding = w;

  AddPortalToNodes(newPortal, node->children[0], node->children[1]);
}


/*
================
SplitNodePortals

Distributes portals from a node to its front and back children.
For each portal on the node, clips it against the node's splitting plane.
The front winding goes to the front child, back winding to back child.
Tiny windings are discarded and counted. When both sides survive, a new
portal is allocated for the back side.
================
*/
void SplitNodePortals(node_t *node)
{
  portal_t *p, *next_portal, *new_portal;
  node_t *f, *b, *other_node;
  int side;
  float *plane;
  winding_t *frontwinding, *backwinding;

  plane = MAP_PLANE(node->planenum)->normal;
  f = node->children[0];
  b = node->children[1];

  for ( p = node->portals; p; p = next_portal )
  {
    /* determine which side of the portal this node is on */
    if ( p->nodes[0] == node )
      side = 0;
    else if ( p->nodes[1] == node )
      side = 1;
    else
    {
      side = -1;
      Error("SplitNodePortals: mislinked portal");
    }
    next_portal = p->next[side];
    other_node = p->nodes[!side];
    RemovePortalFromNode(p, p->nodes[0]);
    RemovePortalFromNode(p, p->nodes[1]);

    /* clip portal winding against the splitting plane */
    ClipWindingEpsilon(p->winding, plane, plane[3], PLANESIDE_EPSILON, &frontwinding, &backwinding, 0);

    /* discard tiny front winding */
    if ( frontwinding && WindingIsTiny(frontwinding) )
    {
      if ( !f->tinyportals )
        VectorCopy(frontwinding->p[0], f->referencepoint);
      ++f->tinyportals;
      if ( !other_node->tinyportals )
        VectorCopy(frontwinding->p[0], other_node->referencepoint);
      ++other_node->tinyportals;
      FreeWinding(frontwinding);
      frontwinding = NULL;
      ++c_tinyportals;
    }

    /* discard tiny back winding */
    if ( backwinding && WindingIsTiny(backwinding) )
    {
      if ( !b->tinyportals )
        VectorCopy(backwinding->p[0], b->referencepoint);
      ++b->tinyportals;
      if ( !other_node->tinyportals )
        VectorCopy(backwinding->p[0], other_node->referencepoint);
      ++other_node->tinyportals;
      FreeWinding(backwinding);
      backwinding = NULL;
      ++c_tinyportals;
    }

    if ( !frontwinding && !backwinding )
      continue;

    if ( !frontwinding )
    {
      /* only back survived */
      FreeWinding(backwinding);
      if ( side == 0 )
        AddPortalToNodes(p, b, other_node);
      else
        AddPortalToNodes(p, other_node, b);
      continue;
    }

    if ( !backwinding )
    {
      /* only front survived */
      FreeWinding(frontwinding);
      if ( side == 0 )
        AddPortalToNodes(p, f, other_node);
      else
        AddPortalToNodes(p, other_node, f);
      continue;
    }

    /* both sides survived — allocate new portal for back winding */
    new_portal = AllocPortal();
    memcpy(new_portal, p, sizeof(portal_t));
    new_portal->winding = backwinding;
    FreeWinding(p->winding);
    p->winding = frontwinding;

    if ( side == 0 )
    {
      AddPortalToNodes(p, f, other_node);
      AddPortalToNodes(new_portal, b, other_node);
    }
    else
    {
      AddPortalToNodes(p, other_node, f);
      AddPortalToNodes(new_portal, other_node, b);
    }
  }

  node->portals = NULL;
}


/*
================
MakeTreePortals_r

Recursively validates BSP node bounding boxes. Warns if a node
has no volume (mins >= maxs) or unbounded volume (beyond map limits).
Then creates portals and splits them, recursing into children.
================
*/
void MakeTreePortals_r(node_t *node)
{
  node_t *n;
  int i;

  for ( n = node; ; n = n->children[1] )
  {
    CalcNodeBounds(n);

    if ( n->mins[0] >= n->maxs[0] )
    {
      _printf("WARNING: node without a volume\n");
      _printf("node has %d tiny portals\n", n->tinyportals);
      _printf("node reference point %1.2f %1.2f %1.2f\n",
        n->referencepoint[0], n->referencepoint[1], n->referencepoint[2]);
    }

    /* check if node extends beyond map bounds */
    for ( i = 0; i < 3; i++ )
    {
      if ( n->mins[i] < MIN_WORLD_COORD || n->maxs[i] > MAX_WORLD_COORD )
      {
        _printf("WARNING: node with unbounded volume\n");
        break;
      }
    }

    if ( n->planenum == PLANENUM_LEAF )
      break;

    MakeNodePortal(n);
    SplitNodePortals(n);
    MakeTreePortals_r(n->children[0]);
  }
}


/*
================
MakeTreePortals

Main BSP tree construction entry point. Builds the BSP tree
by recursively splitting the brush list, then validates node volumes.
================
*/
void MakeTreePortals(tree_t *tree)
{
	qprintf( "----- MakeTreePortals -----\n");
	MakeHeadnodePortals (tree);
	MakeTreePortals_r (tree->headnode);
	qprintf("%6d tiny portals\n", c_tinyportals);
}


/*
================
PlaceOccupant

Walks the BSP tree from headnode to find the leaf containing origin,
then flood-fills through portals if the leaf is not opaque.
================
*/
int PlaceOccupant(node_t *headnode, float *origin, entity_t *occupant)
{
	node_t	*node;
	float	d;
	plane_t	*plane;

	// find the leaf to start in
	node = headnode;
	while (node->planenum != PLANENUM_LEAF)
	{
		plane = &mapplanes[node->planenum];
		d = Vec3Dot (origin, plane->normal) - plane->dist;
		if (d >= 0)
			node = node->children[0];
		else
			node = node->children[1];
	}

	if ( node->opaque )
		return 0;
	node->occupant = occupant;

	FloodPortals_r (node, 1);

	return 1;
}


/*
================
FloodEntities

Validates the BSP tree by checking if entities are reachable from valid space.
Iterates through all non-worldspawn entities, tests if they're in open space.
Returns 1 if valid (no leaks), 0 if invalid.
================
*/
int FloodEntities(tree_t *tree)
{
  int i;
  entity_t *e;
  const char *classname;
  vec3_t origin;
  node_t *headnode;
  int inside;

  headnode = tree->headnode;
  qprintf("--- FloodEntities ---\n");

  tree->outside_node.occupied = 0;
  inside = 0;
  c_floodedleafs = 0;

  /* skip worldspawn (entity 0) */
  for ( i = 1; i < num_entities; i++ )
  {
    e = &entities[i];
    GetVectorForKey(e, "origin", origin);

    if ( Vec3Compare(origin, vec3_origin) )
      continue;

    classname = ValueForKey(e, "classname");
    if ( IsExcludedEntity(0, classname) )
      continue;

    /* offset test point slightly above floor */
    origin[2] += 1.0f;

    if ( PlaceOccupant(headnode, origin, e) )
      inside = 1;
  }

  qprintf("%5i flooded leafs\n", c_floodedleafs);

  if ( !inside )
  {
    qprintf("no entities in open -- no filling\n");
    return 0;
  }

  if ( tree->outside_node.occupied )
  {
    qprintf("entity reached from outside -- no filling\n");
    if ( tree->outside_node.occupied )
      return 0;
  }

  return 1;
}


/*
================
FreePortal

Frees portal winding and portal memory.
================
*/
void FreePortal(portal_t *p)
{
	if (p->winding)
		FreeWinding (p->winding);
	if (numthreads == 1)
		c_active_portals--;
	free (p);
}


/*
================
Portal_Passable

Returns true if portal connects two non-opaque leaves.
================
*/
int Portal_Passable(portal_t *p)
{
  if ( !p->hint )
    return 0;
  if ( p->nodes[0]->planenum != PLANENUM_LEAF || p->nodes[1]->planenum != PLANENUM_LEAF )
    Error("Portal_EntityFlood: not a leaf");
  return !p->nodes[0]->opaque && !p->nodes[1]->opaque;
}


/*
================
AddPortalToNodes

Links a portal between two BSP nodes (front and back).
Inserts portal at head of each node's portal linked list.
================
*/
void AddPortalToNodes(portal_t *p, node_t *front, node_t *back)
{
  if ( p->nodes[0] || p->nodes[1] )
    Error("AddPortalToNode: allready included");

  p->nodes[0] = front;
  p->next[0] = front->portals;
  front->portals = p;

  p->nodes[1] = back;
  p->next[1] = back->portals;
  back->portals = p;
}


/*
================
RemovePortalFromNode

Unlinks a portal from a BSP node's portal list.
Walks the node's portal linked list to find and remove the portal.
================
*/
void RemovePortalFromNode(portal_t *portal, node_t *l)
{
  portal_t **pp, *t;

  /* remove reference to the current portal */
  pp = &l->portals;
  while ( 1 )
  {
    t = *pp;
    if ( !t )
      Error("RemovePortalFromNode: portal not in leaf");
    if ( t == portal )
      break;
    if ( t->nodes[0] == l )
      pp = &t->next[0];
    else if ( t->nodes[1] == l )
      pp = &t->next[1];
    else
      Error("RemovePortalFromNode: portal not bounding leaf");
  }

  if ( portal->nodes[0] == l )
  {
    *pp = portal->next[0];
    portal->nodes[0] = NULL;
  }
  else if ( portal->nodes[1] == l )
  {
    *pp = portal->next[1];
    portal->nodes[1] = NULL;
  }
}


void PrintPortal(portal_t *p)
{
  int i;
  winding_t *w;

  w = p->winding;
  for ( i = 0; i < w->numpoints; i++ )
    _printf("(%5.0f,%5.0f,%5.0f)\n", w->p[i][0], w->p[i][1], w->p[i][2]);
}


/*
================
MakeHeadnodePortals

Creates the 6 axis-aligned bounding portals for the BSP tree.
Pads tree bounds by SIDESPACE (8.0), creates 6 portal planes (one per face
of the bounding box), then clips each portal winding against the other 5.

Local array layout (bplanes[54]):
  [0..41]  bplanes[6] — 7 floats each: normal[3], dist, pad[3]
  [42..47] portals[6] — portal pointers
  [48..50] bounds[0]  — padded mins[3]
  [51..53] bounds[1]  — padded maxs[3]
================
*/
void MakeHeadnodePortals(tree_t *tree)
{
  int i, j, n;
  portal_t *p;
  plane_t bplanes[6], *pl;
  portal_t *bportals[6];
  vec3_t bounds[2];
  node_t *node;

  node = tree->headnode;

  /* compute padded bounds */
  for ( i = 0; i < 3; i++ )
  {
    #define SIDESPACE 8.0f
    bounds[0][i] = tree->mins[i] - SIDESPACE;
    bounds[1][i] = tree->maxs[i] + SIDESPACE;
    if ( bounds[0][i] >= bounds[1][i] )
      Error("Backwards tree volume.\nThis usually means there are no structural brushes.\n");
  }

  /* initialize outside_node */
  tree->outside_node.planenum = PLANENUM_LEAF;
  tree->outside_node.brushlist = NULL;
  tree->outside_node.portals = NULL;
  tree->outside_node.opaque = 0;

  /* create 6 bounding portals (one per axis, two sides each) */
  for ( i = 0; i < 3; i++ )
  {
    for ( j = 0; j < 2; j++ )
    {
      n = j * 3 + i;

      p = AllocPortal();
      bportals[n] = p;

      pl = &bplanes[n];
      memset(pl, 0, sizeof(*pl));
      if ( j )
      {
        pl->normal[i] = -1;
        pl->dist = -bounds[j][i];
      }
      else
      {
        pl->normal[i] = 1;
        pl->dist = bounds[j][i];
      }
      *(plane_t *)p = *pl;
      p->winding = BaseWindingForPlane(pl->normal, pl->dist);
      AddPortalToNodes(p, node, &tree->outside_node);
    }
  }

  /* clip each portal winding against the other 5 bounding planes */
  for ( i = 0; i < FIRST_NON_BBOX_SIDE; i++ )
  {
    for ( j = 0; j < FIRST_NON_BBOX_SIDE; j++ )
    {
      if ( j != i )
        ChopWindingInPlace(&bportals[i]->winding, bplanes[j].normal, bplanes[j].dist, ON_EPSILON);
    }
  }
}


/*
================
CalcNodeBounds

Calculates bounding box for a BSP node from its portals.
Iterates through all portals connected to this node and expands the
node's bounding box to include all portal winding vertices.
================
*/
void CalcNodeBounds(node_t *node)
{
	portal_t	*p;
	int			s;
	int			i;

	// calc mins/maxs for both leafs and nodes
	ClearBounds (node->mins, node->maxs);
	for (p = node->portals ; p ; p = p->next[s])
	{
		s = (p->nodes[1] == node);
		for (i=0 ; i<p->winding->numpoints ; i++)
			AddPointToBounds (p->winding->p[i], node->mins, node->maxs);
	}
}


/*
================
FloodPortals_r

Recursively flood-fills through passable portals.
Marks each reachable leaf with an occupant distance value.
Skips already-occupied or opaque nodes.
================
*/
void FloodPortals_r(node_t *node, int dist)
{
	portal_t	*p;
	int			s;

	if ( node->occupied ) {
		return;
	}

	if ( node->opaque ) {
		return;
	}

	c_floodedleafs++;
	node->occupied = dist;

	for (p=node->portals ; p ; p = p->next[s]) {
		s = (p->nodes[1] == node);
		FloodPortals_r (p->nodes[!s], dist+1);
	}
}


/*
================
IsExcludedEntity

Checks if classname is in the flood-fill exclusion list.
================
*/
static int IsExcludedEntity(int unused, const char *classname)
{
  unsigned int i;

  for ( i = 0; i < NUM_SCRIPT_CLASSNAMES; i++ )
  {
    if ( !strcmp(classname, g_scriptClassnames[i]) )
      return 1;
  }
  return 0;
}


/*
================
FloodAreas_r

Recursively assigns area numbers through passable portals.
================
*/
void FloodAreas_r(node_t *node)
{
  portal_t *p;
  int s;

  if ( node->area != -1 || node->cluster == -1 )
    return;

  node->area = c_areas;

  for ( p = node->portals; p; p = p->next[s] )
  {
    s = (p->nodes[1] == node);

    if ( !p->hint )
      continue;

    /* hint portals connect areas — validate both sides are leaves */
    if ( p->nodes[0]->planenum != PLANENUM_LEAF || p->nodes[1]->planenum != PLANENUM_LEAF )
      Error("Portal_EntityFlood: not a leaf");

    if ( !p->nodes[0]->opaque && !p->nodes[1]->opaque )
      FloodAreas_r(p->nodes[!s]);
  }
}


/*
================
FindAreas_r

Traverses BSP tree and initiates area flood fills.
================
*/
void FindAreas_r(node_t *node)
{
  node_t *n;

  /* recurse down the tree to leaves */
  for ( n = node; n->planenum != PLANENUM_LEAF; n = n->children[1] )
    FindAreas_r(n->children[0]);

  /* start a new area flood from unassigned non-opaque leaves */
  if ( !n->opaque && n->area == -1 )
  {
    FloodAreas_r(n);
    ++c_areas;
  }
}


/*
================
CheckAreas_r

Warns about leaves with unassigned areas.
================
*/
void CheckAreas_r(node_t *node)
{
  node_t *n;

  /* recurse down to leaves */
  for ( n = node; n->planenum != PLANENUM_LEAF; n = n->children[1] )
    CheckAreas_r(n->children[0]);

  if ( !n->opaque && n->cluster != -1 && n->area == -1 )
    _printf("WARNING: cluster %d has area set to -1\n", n->cluster);
}


/*
================
FloodAreas

Finds and validates BSP areas via flood fill.
================
*/
void FloodAreas(tree_t *tree)
{
  qprintf("--- FloodAreas ---\n");
  FindAreas_r(tree->headnode);
  CheckAreas_r(tree->headnode);
  qprintf("%5i areas\n", c_areas);
}


/*
================
FillOutside_r

Recursively marks unoccupied leaves as opaque (solid).
Traverses BSP tree, counts inside/outside/solid leaves.
================
*/
void FillOutside_r(node_t *node)
{
  node_t *n;

  /* recurse down to leaves */
  for ( n = node; n->planenum != PLANENUM_LEAF; n = n->children[1] )
    FillOutside_r(n->children[0]);

  if ( !n->occupied )
  {
    if ( !n->opaque )
    {
      /* mark unoccupied non-opaque leaves as solid */
      ++c_outside;
      n->opaque = 1;
    }
    else
    {
      ++c_solid;
    }
  }
  else
  {
    ++c_inside;
  }
}


/*
================
FillOutside

Fills outside space and prints fill statistics.
Resets counters, flood-fills the tree, then reports counts.
================
*/
void FillOutside(node_t *headnode)
{
	c_outside = 0;
	c_inside = 0;
	c_solid = 0;
	qprintf ("--- FillOutside ---\n");
	FillOutside_r (headnode);
	qprintf ("%5i solid leafs\n", c_solid);
	qprintf ("%5i leafs filled\n", c_outside);
	qprintf ("%5i inside leafs\n", c_inside);
}


/*
================
PortalWarning

Prints warning with portal centroid position and brush info.
================
*/
static void PortalWarning(winding_t *w, bspbrush_t *brush, const char *message)
{
  vec3_t center;
  int i;
  float scale;

  /* compute winding centroid */
  center[0] = 0;
  center[1] = 0;
  center[2] = 0;
  for ( i = 0; i < w->numpoints; i++ )
    VectorAdd(w->p[i], center, center);

  scale = 1.0f / w->numpoints;
  VectorScale(center, scale, center);

  _printf(
           "WARNING: portal at (%.0f %.0f %.0f) map %s entity %i brush %i %s\n",
           center[0], center[1], center[2],
           brush->mapName, brush->entityNum, brush->brushNum,
           message);
}


/*
================
SnapNormal

Snaps normal components to 0/1/-1 within epsilon, then normalizes.
================
*/
#define SNAP_COMPONENT(i) \
  if ( normal[i] < NORMAL_EPSILON && normal[i] > -NORMAL_EPSILON ) \
    normal[i] = 0.0f; \
  else if ( normal[i] > 1.0f - NORMAL_EPSILON ) \
    normal[i] = 1.0f; \
  else if ( normal[i] < -1.0f + NORMAL_EPSILON ) \
    normal[i] = -1.0f;

static void SnapNormal(float *normal)
{
  SNAP_COMPONENT(0)
  SNAP_COMPONENT(1)
  SNAP_COMPONENT(2)
  Vec3Normalize(normal);
}


/*
================
AssignPortalFace

Clips portal against brush face edge planes and assigns to face.
================
*/
void AssignPortalFace(portal_t *portal, winding_t *brushFace, bspbrush_t *realPortalBrush, side_t *realPortalFace)
{
  portal_t *newPortal;
  int i;
  int prevIdx;
  vec4_t edgePlane;
  vec3_t edgeDir;
  winding_t *front, *backWinding;

#line 912
  Assert( realPortalFace );
#line 913
  Assert( realPortalBrush );

  if ( portal->manualPortalFace )
  {
    if ( portal->manualPortalFace == realPortalFace )
    {
#line 919
      Assert( portal->manualPortalBrush == realPortalBrush );
    }
    else
    {
      PortalWarning(realPortalFace->winding, realPortalBrush, "first overlapping portal");
      PortalWarning(portal->manualPortalFace->winding, portal->manualPortalBrush, "second overlapping portal");
    }
    return;
  }

#line 939
  Assert( portal->manualPortalFace == NULL );
  Assert( portal->manualPortalBrush == NULL );

  prevIdx = brushFace->numpoints - 1;
  for ( i = 0; i < brushFace->numpoints; i++ )
  {
    VectorSubtract(brushFace->p[i], brushFace->p[prevIdx], edgeDir);

    if ( !(Vec3Dot(edgeDir, edgeDir) < ON_EPSILON) )
    {
      Vec3Cross((float *)portal, edgeDir, edgePlane);
      Vec3Normalize(edgePlane);
      SnapNormal(edgePlane);
      edgePlane[3] = Vec3Dot(edgePlane, brushFace->p[i]);
      ClipWindingEpsilon(portal->winding, edgePlane, edgePlane[3], ON_EPSILON, &front, &backWinding, 0);

      if ( !backWinding )
      {
#line 957
        Assert( front );
        FreeWinding(front);
      }
      else
      {
        if ( front )
        {
          newPortal = AllocPortal();
          *(plane_t *)newPortal = *(plane_t *)portal;
          newPortal->hint = portal->hint;
          newPortal->winding = front;
          newPortal->manualPortalFace = NULL;
          newPortal->manualPortalBrush = NULL;
          AddPortalToNodes(newPortal, portal->nodes[0], portal->nodes[1]);
        }
        FreeWinding(portal->winding);
        portal->winding = backWinding;
      }
    }
    prevIdx = i;
  }

  portal->manualPortalFace = realPortalFace;
  portal->manualPortalBrush = realPortalBrush;
  realPortalFace->compileFlags = 0;
}


/*
================
AssignPortalBrushSide_r

Recursively walks BSP tree to clip and assign portal to brush face.
================
*/
void AssignPortalBrushSide_r(side_t *face, bspbrush_t *brush, float (*sidePlanes)[4], node_t *node, tree_t *tree)
{
  portal_t *p;
  winding_t *w;
  plane_t *plane;
  int side, i, j, planeSide;

  if ( node->planenum != PLANENUM_LEAF )
  {
    plane = MAP_PLANE(node->planenum);
    planeSide = WindingOnPlaneSide(face->winding, plane->normal, plane->dist);
    if ( planeSide != SIDE_BACK )
      AssignPortalBrushSide_r(face, brush, sidePlanes, node->children[0], tree);
    if ( planeSide != SIDE_FRONT )
      AssignPortalBrushSide_r(face, brush, sidePlanes, node->children[1], tree);
    return;
  }

  if ( node->opaque )
    return;

  plane = MAP_PLANE(face->planenum);

  for ( p = node->portals; p; p = p->next[side] )
  {
    side = (p->nodes[1] == node);

    if ( p->nodes[0]->opaque || p->nodes[1]->opaque )
      continue;
    if ( WindingOnPlaneSide(p->winding, plane->normal, plane->dist) != SIDE_ON )
      continue;

    w = CopyWinding(p->winding);

    for ( i = 0; i < face->visibleHull->numpoints && w; i++ )
      ChopWindingInPlace(&w, sidePlanes[i], sidePlanes[i][3], ON_EPSILON);

    if ( w )
    {
      for ( j = 0; j < w->numpoints; j++ )
        SnapPointToPlanes(sidePlanes[0], face->visibleHull->numpoints, w->p[j], 1.0f, ON_EPSILON);

      AssignPortalFace(p, w, brush, face);
      FreeWinding(w);
    }
  }
}


/*
================
AssignPortalBrushSides

Builds edge side planes for brush faces and assigns portals via BSP walk.
================
*/
#define Vec3Dot(a, b) Vec3Dot(a, b)
#define min(a, b) ((a) < (b) ? (a) : (b))
static void AssignPortalBrushSides(bspbrush_t *brushList, tree_t *tree)
{
  bspbrush_t *b;
  side_t *s;
  winding_t *w;
  int i, j, k, next;
  float sidePlanes[MAX_POINTS_ON_WINDING][4];
  vec3_t dir;
  float *pn;

  for ( b = brushList; b; b = b->next )
  {
    for ( i = 0; i < b->sideCount; i++ )
    {
      s = &b->sides[i];
      if ( !(s->smoothAngleAsInt & 0x80000000) )
        continue;
      w = s->visibleHull;
      if ( !w )
        continue;

      for ( j = 0; j < w->numpoints; j++ )
      {
        next = (j + 1) % w->numpoints;
        pn = w->p[next];
        VectorSubtract(pn, w->p[j], dir);
        Vec3Cross(dir, MAP_PLANE(s->planenum)->normal, sidePlanes[j]);
        Vec3Normalize(sidePlanes[j]);
        sidePlanes[j][3] = Vec3Dot(w->p[j], sidePlanes[j]);

        for ( k = 0; k < w->numpoints; k++ )
        {
#line 1077
          Assert( Vec3Dot( sidePlanes[j], w->p[k] ) - sidePlanes[j][3] > min( -EQUAL_EPSILON, -0.000001f * fabs( sidePlanes[j][3] ) ) );
        }
      }

      s->compileFlags = 1;
      AssignPortalBrushSide_r(s, b, sidePlanes, tree->headnode, tree);
      if ( s->compileFlags )
        PortalWarning(s->visibleHull, b, "is not at a BSP split, is floating, or is next to a solid brush");

      s->value = 0;
      s->culled = 0;
      s->ownerBrush = b;
    }
  }
}


#undef Vec3Dot
#undef min

/*
================
InitNodeCells_r

Recursively initializes BSP tree nodes with cell numbers.
Sets occupied to INT_MAX and cellnum to CELLNUM_OPAQUE or CELLNUM_UNKNOWN.
================
*/
void InitNodeCells_r(node_t *node)
{
  node->cellnum = node->opaque ? CELLNUM_OPAQUE : CELLNUM_UNKNOWN;
  node->occupied = INT_MAX;

  if ( node->planenum != PLANENUM_LEAF )
  {
#line 1104
    Assert( node->children[0]->parent == node );
#line 1105
    Assert( node->children[1]->parent == node );
    InitNodeCells_r(node->children[0]);
    InitNodeCells_r(node->children[1]);
  }
}


/*
================
FloodOutsideCells_r

Recursively flood-fills BSP tree to mark opaque leaves.
Marks each reachable non-opaque leaf as opaque and sets cellnum to -1.
Walks through portals to reach neighboring leaves.
================
*/
void FloodOutsideCells_r(node_t *node)
{
  portal_t *p;
  int s;

  if ( node->cellnum == CELLNUM_OPAQUE || node->opaque )
    return;

  node->opaque = 1;
  node->cellnum = CELLNUM_OPAQUE;

  for ( p = node->portals; p; p = p->next[s] )
  {
    s = (p->nodes[1] == node);
    if ( !p->manualPortalFace )
      FloodOutsideCells_r(p->nodes[!s]);
  }
}


/*
================
FloodCell_r

Recursively assigns cell numbers to leaves via portal flood fill.
Assigns the current cell number to each reachable leaf and expands the cell's
bounding box. Detects leaks when a portal connects back to the same cell.
================
*/
#define EXPAND_CELL(i) \
  if ( dcells[node->cellnum].mins[i] > node->mins[i] ) \
    dcells[node->cellnum].mins[i] = node->mins[i]; \
  if ( dcells[node->cellnum].maxs[i] < node->maxs[i] ) \
    dcells[node->cellnum].maxs[i] = node->maxs[i];

void FloodCell_r(node_t *node, int depth, tree_t *tree)
{
  portal_t *p;
  int side;

  if ( node->cellnum == numCells || node->opaque )
    return;

#line 1152
  Assert( node->cellnum == CELLNUM_UNKNOWN );
  node->cellnum = numCells;

  EXPAND_CELL(0)
  EXPAND_CELL(1)
  EXPAND_CELL(2)

  for ( p = node->portals; p; p = p->next[side] )
  {
    side = (p->nodes[1] == node);
    if ( WindingIsTiny(p->winding) )
      continue;

    if ( !p->manualPortalFace )
      FloodCell_r(p->nodes[!side], depth + 1, tree);
    else if ( p->nodes[!side]->cellnum == node->cellnum )
      PortalLeakFile(tree, p);
  }
}


/*
================
AssignBspCells

Partitions BSP tree leaves into numbered cells.
Traverses to leaf nodes; when finding an unassigned (CELLNUM_UNKNOWN),
non-opaque leaf, starts a new cell and flood-fills via FloodCell_r.
================
*/
void AssignBspCells(node_t *node, tree_t *tree)
{
  node_t *n;

  /* recurse down to leaves */
  for ( n = node; n->planenum != PLANENUM_LEAF; n = n->children[1] )
    AssignBspCells(n->children[0], tree);

  /* start a new cell from unassigned non-opaque leaves */
  if ( n->cellnum == CELLNUM_UNKNOWN && !n->opaque )
  {
    ClearBounds(dcells[numCells].mins, dcells[numCells].maxs);
    FloodCell_r(n, 1, tree);
    numCells++;
  }
}


/*
================
IgnoreSameCellPortals_r

Walks BSP tree and checks portal cell connections.
For each non-opaque leaf, asserts cellnum is assigned, then checks portals
for cross-cell connections and issues warnings.
================
*/
void IgnoreSameCellPortals_r(node_t *node)
{
  portal_t *p;
  int side;

  /* recurse down to leaves */
  for ( ; node->planenum != PLANENUM_LEAF; node = node->children[1] )
    IgnoreSameCellPortals_r(node->children[0]);

  if ( node->opaque )
    return;

#line 1222
  Assert( node->cellnum != CELLNUM_UNKNOWN );
  for ( p = node->portals; p; p = p->next[side] )
  {
    side = (p->nodes[1] == node);

    /* warn about portals connecting same cell through a face */
    if ( p->manualPortalFace && p->nodes[0]->cellnum == p->nodes[1]->cellnum && !p->manualPortalFace->compileFlags )
    {
      p->manualPortalFace->compileFlags = 1;
      PortalWarning(p->manualPortalFace->visibleHull, p->manualPortalBrush, "has the same cell on both sides, portal ignored");
    }
  }
}


/*
================
AddLeafCellPortals_r

Builds per-cell portal connection lists.
For each non-opaque leaf, walks portals and builds a linked list of
portal connections per cell (stored in g_cellPortalLinks array).
================
*/
void AddLeafCellPortals_r(node_t *node)
{
  CellPortalLink_t *link, *newLink;
  portal_t *p;
  DiskGfxCell *cell;
  int side;

  /* recurse down to leaves */
  while ( node->planenum != PLANENUM_LEAF )
  {
    AddLeafCellPortals_r(node->children[0]);
    node = node->children[1];
  }

  if ( node->opaque )
    return;

#line 1261
  Assert( node->cellnum >= 0 );
  cell = &dcells[node->cellnum];

  for ( p = node->portals; p; p = p->next[side] )
  {
    side = (p->nodes[1] == node);

    if ( !p->manualPortalFace || p->manualPortalFace->compileFlags )
      continue;

    /* check if this portal connection already exists */
    for ( link = cellPortalTable[node->cellnum]; link; link = link->next )
    {
      if ( link->face == p->manualPortalFace )
        break;
    }

    if ( !link )
    {
      /* add new portal connection */
      newLink = malloc(sizeof(CellPortalLink_t));
      newLink->face = p->manualPortalFace;
      newLink->neighbor = p->nodes[!side];
      newLink->next = cellPortalTable[node->cellnum];
      cellPortalTable[node->cellnum] = newLink;
      ++cell->portalCount;
    }
  }
}


/*
================
AddOccluderEdge

Records an occluder edge between two adjacent face planes.
================
*/
static void AddOccluderEdge(DiskGfxOccluder *occluder, char planeIdx1, char planeIdx2)
{
  unsigned char planeIndex;
  int i;

  /* compute local plane index for this occluder */
  planeIndex = (unsigned char)(numOccluderPlanes - occluder->firstPlane - 1);
#line 1302
  AssertVar( planeIndex == numOccluderPlanes - occluder->firstPlane - 1, numOccluderPlanes - occluder->firstPlane - 1, "%i" );

  /* search existing edges for matching reverse pair */
  for ( i = occluder->firstEdge; i < numOccluderEdges; i++ )
  {
    if ( doccluderEdges[i].vertexIndex[0] == planeIdx2 && doccluderEdges[i].vertexIndex[1] == planeIdx1 )
    {
#line 1308
      Assert( doccluderEdges[i].planeIndex[1] == doccluderEdges[i].planeIndex[0] );
      doccluderEdges[i].planeIndex[1] = planeIndex;
#line 1310
      Assert( doccluderEdges[i].planeIndex[1] != doccluderEdges[i].planeIndex[0] );
      return;
    }
  }

  /* no match found — add new edge */
  doccluderEdges[numOccluderEdges].vertexIndex[0] = planeIdx1;
  doccluderEdges[numOccluderEdges].vertexIndex[1] = planeIdx2;
  doccluderEdges[numOccluderEdges].planeIndex[0] = planeIndex;
  doccluderEdges[numOccluderEdges].planeIndex[1] = planeIndex;
  numOccluderEdges++;
}


/*
================
EmitOccluders

Builds occluder data from entity brushes (planes, verts, edges, cell tests).
================
*/
void EmitOccluders(entity_t *entityData)
{
  bspbrush_t *brush;
  DiskGfxOccluder *occ;
  int i, j, k, vertIdx;
  char vertIndices[MAX_COLLISION_SIDES];
  cplane_t plane;
  vec3_t occMins[MAX_MAP_OCCLUDERS];
  vec3_t occMaxs[MAX_MAP_OCCLUDERS];

#line 1343
  Assert( entity_num == 0 );
  Assert( numOccluders == 0 );
  Assert( numOccluderIndexes == 0 );

  /* phase 1: build occluder planes, verts, and edges from brushes */
  for ( brush = entityData->brushes; brush; brush = brush->next )
  {
    if ( !brush->isOccluder )
      continue;

    if ( brush->sideCount > MAX_COLLISION_SIDES )
      Error("more than 256 faces on occluder map %s entity %i brush %in", brush->mapName, brush->entityNum, brush->brushNum);
    if ( numOccluders == MAX_MAP_OCCLUDERS )
      Error("MAX_MAP_OCCLUDERS");

    occ = &doccluders[numOccluders];
    ClearBounds(occMins[numOccluders], occMaxs[numOccluders]);
    occ->firstPlane = numOccluderPlanes;
    occ->firstEdge = numOccluderEdges;
    occ->firstPortalVertex = numPortalVerts;

    /* process each non-bevel face */
    for ( i = 0; i < brush->sideCount; i++ )
    {
      if ( brush->sides[i].bevel || !brush->sides[i].winding )
        continue;

      occluderPlanes[numOccluderPlanes] = brush->sides[i].planenum;
      numOccluderPlanes++;
      mapplanes[brush->sides[i].planenum].flags = 1;

      if ( brush->sides[i].winding->numpoints > MAX_COLLISION_SIDES )
        Error("more than 256 vertices on a face of occluder map %s entity %i brush %in",
                  brush->mapName, brush->entityNum, brush->brushNum);

      /* add unique vertices and build edges */
      for ( j = 0; j < brush->sides[i].winding->numpoints; j++ )
      {
        /* search for existing vertex */
        for ( vertIdx = occ->firstPortalVertex; vertIdx < numPortalVerts; vertIdx++ )
        {
          if ( Vec3Equal(dportalVerts[vertIdx], brush->sides[i].winding->p[j]) )
            goto foundVert;
        }

        {
          /* add new unique vertex */
          if ( numPortalVerts - occ->firstPortalVertex > MAX_COLLISION_SIDES - 1 )
            Error("more than 256 unique vertices in occluder map %s entity %i brush %i\n",
                      brush->mapName, brush->brushNum, brush->entityNum);
          VectorCopy(brush->sides[i].winding->p[j], dportalVerts[numPortalVerts]);
          AddPointToBounds(dportalVerts[numPortalVerts], occMins[numOccluders], occMaxs[numOccluders]);
          numPortalVerts++;
        }

foundVert:
        vertIndices[j] = vertIdx;
        if ( j > 0 )
          AddOccluderEdge(occ, vertIndices[j - 1], vertIdx);
      }

      /* close the edge loop */
      AddOccluderEdge(occ, vertIndices[brush->sides[i].winding->numpoints - 1], vertIndices[0]);
    }

    /* finalize occluder counts */
    occ->planeCount = numOccluderPlanes - occ->firstPlane;
    occ->edgeCount = numOccluderEdges - occ->firstEdge;
    occ->portalVertexCount = numPortalVerts - occ->firstPortalVertex;
    numOccluders++;

    /* verify all edges are matched */
    for ( k = occ->firstEdge; k < numOccluderEdges; k++ )
    {
      if ( doccluderEdges[k].planeIndex[0] == doccluderEdges[k].planeIndex[1] )
        Error("unmatched edge in occluder map %s entity %i brush %i\n", brush->mapName, brush->entityNum, brush->brushNum);
    }
  }

  /* phase 2: assign occluders to cells via AABB overlap + plane tests */
  for ( i = 0; i < numCells; i++ )
  {
    dcells[i].firstOccluder = numOccluderIndexes;

    for ( j = 0; j < numOccluders; j++ )
    {
      /* AABB overlap test */
      if ( occMins[j][0] >= dcells[i].maxs[0] )
        continue;
      if ( occMaxs[j][0] <= dcells[i].mins[0] )
        continue;
      if ( occMins[j][1] >= dcells[i].maxs[1] )
        continue;
      if ( occMaxs[j][1] <= dcells[i].mins[1] )
        continue;
      if ( occMins[j][2] >= dcells[i].maxs[2] )
        continue;
      if ( occMaxs[j][2] <= dcells[i].mins[2] )
        continue;

      /* plane-side test: skip if cell is fully in front of any occluder plane */
      occ = &doccluders[j];
      for ( k = occ->firstPlane; k < numOccluderPlanes; k++ )
      {
        int planeSlot = occluderPlanes[k];
        VectorCopy(mapplanes[planeSlot].normal, plane.normal);
        plane.dist = mapplanes[planeSlot].dist;
        SetPlaneSignbits(&plane);
        if ( BoxOnPlaneSide(dcells[i].mins, dcells[i].maxs, &plane) == 1 )
          goto nextOccluder;
      }

      /* cell overlaps all planes — add occluder to cell */
      {
        if ( numOccluderIndexes == MAX_MAP_OCCLUDER_INDEXES )
          Error("MAX_MAP_OCCLUDER_INDEXES");
        occluderIndexes[numOccluderIndexes] = j;
        numOccluderIndexes++;
      }
nextOccluder:
      ;
    }

    dcells[i].occluderCount = numOccluderIndexes - dcells[i].firstOccluder;
    if ( !dcells[i].occluderCount )
      dcells[i].firstOccluder = 0;
  }
}


/* stand-in: retail keeps three unused assert flags here, from an unused function or from checks that are always true */
static void UNNAMED_PortalAsserts(const node_t *node)
{
  Assert( node );
  Assert( node );
  Assert( node );
}

/*
================
LeafBoundaryPlaneOrientation

Determines which side of a plane a portal is on (returns planeIdx or planeIdx^1).
================
*/
int LeafBoundaryPlaneOrientation(int planeIdx, node_t *node, float epsilon)
{
  portal_t *p;
  plane_t *plane;
  int i, side;
  float dot;

  plane = MAP_PLANE(planeIdx);
  for ( p = node->portals; p; p = p->next[side] )
  {
    side = p->nodes[1] == node;

    for ( i = 0; i < p->winding->numpoints; i++ )
    {
      dot = Vec3Dot(p->winding->p[i], plane->normal) - plane->dist;
      if ( dot < -epsilon )
        return planeIdx;
      if ( dot > epsilon )
        return planeIdx ^ 1;
    }
  }
  return -1;
}


/*
================
CellPortalPlaneForLeaf

Iteratively calls LeafBoundaryPlaneOrientation with decreasing epsilon until
a valid plane side is determined, or errors if epsilon becomes too small.
================
*/
static int CellPortalPlaneForLeaf(side_t *face, node_t *node)
{
  int planeIdx;
  int result;
  vec3_t center;
  float epsilon;

  planeIdx = face->planenum;

  #define SPLIT_EPSILON_INIT 0.125f
  #define SPLIT_EPSILON_MIN  0.0005f
  epsilon = SPLIT_EPSILON_INIT;
  do
  {
    result = LeafBoundaryPlaneOrientation(planeIdx, node, epsilon);
    if ( result != -1 )
      return result;

    epsilon *= 0.5f;
  } while ( epsilon > SPLIT_EPSILON_MIN );

  WindingCenter(face->winding, center);
  Error(
    "couldn't determine plane for portal; shouldn't happen unless there is a bsp leaf with no volume\n"
         "portal center = (%g %g %g)\n",
    center[0], center[1], center[2]);
  return -1;
}


/*
================
EmitCellPortals

Builds portal vertex/plane data and leaf brush lists for all cells.
================
*/
void EmitCellPortals(void)
{
  CellPortalLink_t *link;
  winding_t *w;
  int cellIdx, portalIdx, i;
  int planeResult, isFlipped;
  int bit, badPortals;

  numPortals = 0;
  numCullGroupIndexes = 0;
  badPortals = 0;

  for ( cellIdx = 0; cellIdx < numCells; cellIdx++ )
  {
    dcells[cellIdx].firstPortal = numPortals;

    /* build portal data from cell portal links */
    for ( link = cellPortalTable[cellIdx]; link; link = link->next )
    {
      w = link->face->visibleHull;
      RemoveColinearPoints(w);

      /* determine plane orientation */
      portalIdx = numPortals++;
      planeResult = CellPortalPlaneForLeaf(link->face, link->neighbor);
      planeResult ^= 1;
      dportals[portalIdx].planeIndex = planeResult;
      dportals[portalIdx].cellIndex = link->neighbor->cellnum;
      dportals[portalIdx].firstPortalVertex = numPortalVerts;
      dportals[portalIdx].portalVertexCount = w->numpoints;
      mapplanes[planeResult].flags = 1;

      if ( planeResult == link->face->planenum )
      {
        for ( i = 0; i < w->numpoints; i++ )
        {
          VectorCopy(w->p[i], dportalVerts[numPortalVerts]);
          numPortalVerts++;
        }
        isFlipped = 0;
      }
      else
      {
        for ( i = w->numpoints - 1; i >= 0; i-- )
        {
          VectorCopy(w->p[i], dportalVerts[numPortalVerts]);
          numPortalVerts++;
        }
        isFlipped = 1;
      }

      /* check for portal t-junctions: face->value counts front refs, face->culled counts back refs */
      if ( (&link->face->value)[isFlipped] == 1 && (&link->face->value)[isFlipped ^ 1] <= 1 )
      {
        PortalWarning(link->face->winding, link->face->ownerBrush, "sees into two cells (aka portal t-junction)");
        badPortals++;
      }
      (&link->face->value)[isFlipped]++;
    }

    /* build cull group index list for this cell */
    dcells[cellIdx].firstCullGroup = numCullGroupIndexes;
    dcells[cellIdx].cullGroupCount = 0;
    for ( i = 0; i < numCullGroups; i++ )
    {
      bit = (cellIdx << CELL_BITMAP_SHIFT) + i;
      if ( cellCullGroupBits[bit >> 3] & (1 << (bit & 7)) )
      {
        cullGroupIndexes[numCullGroupIndexes++] = i;
        dcells[cellIdx].cullGroupCount++;
      }
    }
  }

  if ( badPortals )
  {
    Error("aborting due to %i bad portals", badPortals);
  }
}


/*
================
EmitCellPortalsAndOccluders

Rebuilds BSP tree and generates leaf brush data for entity.
================
*/
void EmitCellPortalsAndOccluders(entity_t *entityData, node_t *node)
{
  memset(cellPortalTable, 0, sizeof(cellPortalTable));
  AddLeafCellPortals_r(node);
  EmitOccluders(entityData);
  EmitCellPortals();
}


/*
================
RemapPortalPlanes

Remaps portal plane indices from map planes to BSP planes via planeMap.
================
*/
void RemapPortalPlanes(int *planeMap)
{
  int i;

#line 1631
  Assert( planeMap );

  for ( i = 0; i < numPortals; i++ )
  {
#line 1634
    Assert( dportals[i].planeIndex >= 0 && dportals[i].planeIndex < nummapplanes );
#line 1635
    Assert( planeMap[dportals[i].planeIndex] >= 0 && planeMap[dportals[i].planeIndex] < numplanes );
    dportals[i].planeIndex = planeMap[dportals[i].planeIndex];
  }
}


/*
================
RemapOccluderPlanes

Remaps occluder plane indices from map planes to BSP planes via planeMap.
================
*/
void RemapOccluderPlanes(int *planeMap)
{
  int i;

#line 1650
  Assert( planeMap );

  for ( i = 0; i < numOccluderPlanes; i++ )
  {
#line 1653
    Assert( occluderPlanes[i] >= 0 && occluderPlanes[i] < nummapplanes );
#line 1654
    Assert( planeMap[occluderPlanes[i]] >= 0 && planeMap[occluderPlanes[i]] < numplanes );
    occluderPlanes[i] = planeMap[occluderPlanes[i]];
  }
}


/*
================
PropagateCellNum_r

Recursively determines cell number for each BSP node.
If both children have the same cell, the node inherits it.
Otherwise, the node gets CELLNUM_UNKNOWN (-2).
================
*/
int PropagateCellNum_r(node_t *node)
{
  int c0, c1;

  if ( node->planenum != PLANENUM_LEAF )
  {
    c0 = PropagateCellNum_r(node->children[0]);
    c1 = PropagateCellNum_r(node->children[1]);
    if ( c0 == c1 )
      node->cellnum = c0;
    else
      node->cellnum = -2;
  }
  return node->cellnum;
}


/*
================
PortalizeNode

Main portal generation: init nodes, partition cells, validate tree.
================
*/
static int PortalizeNode(tree_t *tree, int skipBuild)
{
  numCells = 0;

  InitNodeCells_r(tree->headnode);

  if ( !skipBuild )
  {
    tree->outside_node.cellnum = CELLNUM_UNKNOWN;
    FloodOutsideCells_r(&tree->outside_node);
  }

  AssignBspCells(tree->headnode, tree);
  IgnoreSameCellPortals_r(tree->headnode);
  PropagateCellNum_r(tree->headnode);

  if ( !numCells )
    Error("no cells in map; map is probably empty or has no structural brushes\n");
  qprintf("%5i unique cells\n", numCells);
}


/*
================
WriteBrushFace

Writes 3 face points and material to .map file.
================
*/
static int WriteBrushFace(float *verts, FILE *file, const char *material)
{
  int i;

  /* write 3 face points */
  for ( i = 0; i < 3; i++ )
    fprintf(file, "( %g %g %g ) ", verts[i * 3 + 0], verts[i * 3 + 1], verts[i * 3 + 2]);

  return fprintf(file, "%s %i %i 0 0.25 0.25 0 0\n", material, rand() & PORTAL_RAND_MASK, rand() & PORTAL_RAND_MASK);
}


/*
================
WritePortalBrush

Writes a portal as a brush (front face + side faces + back face) to .map file.
================
*/
static int WritePortalBrush(winding_t *w, float *origin, FILE *file, const char *material)
{
  int i, nextIdx;
  float faceVerts[3][3];
  vec3_t normal;

  VectorCopy(origin, normal);
  fprintf(file, "{\n");

  /* front face: first 3 winding points in reverse order */
  VectorCopy(w->p[2], faceVerts[0]);
  VectorCopy(w->p[1], faceVerts[1]);
  VectorCopy(w->p[0], faceVerts[2]);
  WriteBrushFace((float *)faceVerts, file, material);

  /* side faces: each edge extruded toward origin */
  for ( i = 0; i < w->numpoints; i++ )
  {
    nextIdx = (i + 1) % w->numpoints;
    VectorCopy(w->p[i], faceVerts[0]);
    VectorCopy(w->p[nextIdx], faceVerts[1]);
    VectorAdd(w->p[i], normal, faceVerts[2]);
    WriteBrushFace((float *)faceVerts, file, "portal_nodraw");
  }

  /* back face: first 3 winding points offset by origin */
  VectorAdd(w->p[0], normal, faceVerts[0]);
  VectorAdd(w->p[1], normal, faceVerts[1]);
  VectorAdd(w->p[2], normal, faceVerts[2]);
  WriteBrushFace((float *)faceVerts, file, "portal_nodraw");

  return fprintf(file, "}\n");
}


/*
================
WritePortalBrushes_r

Recursively writes portal brushes for BSP tree to .map file.
Renamed to WritePortalBrushes_r to avoid conflict with WritePortalFile(int **).
================
*/
void WritePortalBrushes_r(node_t *node, FILE *file)
{
  node_t *n;
  portal_t *p;
  int side;
  const char *matName;

  /* recurse down to leaves */
  for ( n = node; n->planenum != PLANENUM_LEAF; n = n->children[1] )
    WritePortalBrushes_r(n->children[0], file);

  /* write each portal on side 0 (avoid double-writing) */
  for ( p = n->portals; p; p = p->next[side] )
  {
    side = (p->nodes[1] == n);
    if ( side )
      continue;

    /* choose material based on portal type */
    if ( p->manualPortalFace )
      matName = "portal";
    else if ( p->nodes[0]->opaque || p->nodes[1]->opaque )
      matName = "portal_debug_solid";
    else
      matName = "portal_debug_trans";

    WritePortalBrush(p->winding, p->plane, file, matName);
  }
}


/*
================
WritePortalMap

Writes _portals.map debug file with all portal brushes.
================
*/
static void WritePortalMap(tree_t *tree)
{
  FILE *file;
  char filepath[MAX_OS_PATH];

#line 1783
  Assert( tree );
  sprintf(filepath, "%s_portals.map", source);
  file = fopen(filepath, "w");
  if ( !file )
    return;

  fprintf(file, "iwmap %i\n{\n\"classname\" \"worldspawn\"\n", IWMAP_VERSION);
  WritePortalBrushes_r(tree->headnode, file);
  fprintf(file, "}\n");
  fclose(file);
}


/*
================
PortalizeWorld

Main entry point for portal generation in the BSP tree.
Builds side planes, partitions cells, optionally writes debug portal file.
================
*/
void PortalizeWorld(bspbrush_t *brushList, tree_t *tree, int skipBuild)
{
  qprintf("----- Building Portals and Cells -----\n");

  AssignPortalBrushSides(brushList, tree);
  PortalizeNode(tree, skipBuild);

  if ( debugPortals )
    WritePortalMap(tree);
}
