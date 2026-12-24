/*
surface.c — Draw surface management

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"


mapDrawSurface_t mapDrawSurfs[MAX_MAP_DRAW_SURFS];
int        numMapDrawSurfs;
FILE      *g_debugPolyFile = 0;
int        UNNAMED_151be08 = 0; /* not referenced in retail, original name unknown */


void SubdivideDrawSurf(mapDrawSurface_t *ds, winding_t *w, float subdivisions);


void ClipSidesIntoTree(entity_t *entity, tree_t *tree);

/*
================
AllocDrawSurf

Allocates a new draw surface from the global pool.
================
*/
mapDrawSurface_t *AllocDrawSurf(void)
{
  if ( numMapDrawSurfs >= MAX_MAP_DRAW_SURFS )
    Error("MAX_MAP_DRAW_SURFS");
  return &mapDrawSurfs[numMapDrawSurfs++];
}

/*
================
OpenDebugFile

Opens the debug polygon file for surface visualization.
================
*/
FILE *OpenDebugFile(void)
{
  char *extension;
  FILE *fileHandle;
  char filePath[MAX_OS_PATH_SHORT];

  extension = GetPolyFileExtension();
  sprintf(filePath, "%s%s", source, extension);
  fileHandle = fopen(filePath, "wt");
  g_debugPolyFile = fileHandle;
  return fileHandle;
}

/*
================
CloseDebugFile

Closes the debug polygon file.
================
*/
void CloseDebugFile(void)
{
  if ( g_debugPolyFile )
  {
    fclose(g_debugPolyFile);
    g_debugPolyFile = NULL;
  }
}

/*
================
WriteDebugSurfaceToFile

Writes draw surface triangles to the debug polygon file.
================
*/
void WriteDebugSurfaceToFile(TerrainNode_t *tn)
{
  shaderInfo_t *si;
  int i, index;

  if ( !g_debugPolyFile )
    return;

  si = tn->shaderInfo;
  for ( i = 0; i < tn->numIndexes; i++ )
  {
    /* write material header every 3 indices (one per triangle) */
    if ( i % 3 == 0 )
    {
      fprintf(g_debugPolyFile, "%s\n", si->name);
      fprintf(g_debugPolyFile, "3\n");
    }

    index = tn->indexes[i];
    fprintf(g_debugPolyFile, "( %g %g %g %g %g )\n",
            tn->verts[index].xyz[0], tn->verts[index].xyz[1], tn->verts[index].xyz[2],
            tn->verts[index].st[0], tn->verts[index].st[1]);
  }
}

/*
================
ClipSideIntoTree_r

Recursively filters a winding through the BSP tree, clipping against
node planes. At leaf nodes, checks winding validity against the side.
================
*/
void ClipSideIntoTree_r(winding_t *winding, side_t *side, node_t *node)
{
  winding_t *frontWinding, *backWinding;

  if ( !winding )
    return;

  if ( node->planenum != PLANENUM_LEAF )
  {
    /* side on same plane as node — goes entirely to front child */
    if ( side->planenum == node->planenum )
    {
      ClipSideIntoTree_r(winding, side, node->children[0]);
      return;
    }

    /* side on flipped plane — goes entirely to back child */
    if ( side->planenum == (node->planenum ^ 1) )
    {
      ClipSideIntoTree_r(winding, side, node->children[1]);
      return;
    }

    /* split winding by node plane, recurse both halves */
    {
      plane_t *plane = MAP_PLANE(node->planenum);
      ClipWindingEpsilon(winding, plane->normal, plane->dist, SNAP_GRID_SIZE, &frontWinding, &backWinding, 1);
    }
    FreeWinding(winding);
    ClipSideIntoTree_r(frontWinding, side, node->children[0]);
    ClipSideIntoTree_r(backWinding, side, node->children[1]);
  }
  else
  {
    /* at a leaf: add winding to side's visible hull if not opaque */
    if ( !node->opaque )
      AddWindingToConvexHull(winding, &side->visibleHull, MAP_PLANE(side->planenum)->normal);
    FreeWinding(winding);
  }
}

/*
================
DrawSurfaceForSide

Creates a draw surface from a brush side, computing lightmap and
detail texture coordinates for each vertex from the side's tex vecs.
================
*/
mapDrawSurface_t *DrawSurfaceForSide(bspbrush_t *brush, side_t *side, winding_t *winding)
{
  mapDrawSurface_t *surf;
  MeshVert_t *mv;
  int i;
  float *lmS, *lmT;
  float minBounds[2], maxBounds[2];

  #define MAX_FACE_WINDING_POINTS 64
  if ( winding->numpoints > MAX_FACE_WINDING_POINTS )
    Error("DrawSurfaceForSide: w->numpoints = %i", winding->numpoints);

  surf = AllocDrawSurf();
  surf->entityNum = brush->entityNum;
  surf->brushNum = brush->brushNum;
  surf->mapName = brush->mapName;
  surf->mtlTex = side->shaderInfo;
  surf->materialName = side->materialName;
  surf->surfaceFlags = side->contentFlags;
  surf->contentFlags = side->surfaceFlags;
  surf->mapBrush = brush;
  surf->side = side;
  surf->fogNum = -1;
  surf->outputNumber = brush->outputNumber;

  /* allocate vertex buffer */
  surf->vertCount = winding->numpoints;
  surf->verts = malloc(surf->vertCount * sizeof(MeshVert_t));
  memset(surf->verts, 0, surf->vertCount * sizeof(MeshVert_t));

  minBounds[0] = minBounds[1] = BOUNDS_INIT_MAX;
  maxBounds[0] = maxBounds[1] = BOUNDS_INIT_MIN;

  /* compute vertex positions, normals, and texture coordinates */
  for ( i = 0; i < winding->numpoints; i++ )
  {
    mv = &surf->verts[i];
    VectorCopy(winding->p[i], mv->xyz);
    VectorCopy(MAP_PLANE(side->planenum)->normal, mv->normal);

    /* texture coords: dot(pos, texVec) + texVec[3] */
    mv->st[0] = Vec3Dot(side->texVecs[0], mv->xyz) + side->texVecs[0][3];
    mv->st[1] = Vec3Dot(side->texVecs[1], mv->xyz) + side->texVecs[1][3];
    AddPointToBounds2D(mv->st, minBounds, maxBounds);

    /* lightmap coords */
    lmS = side->lmTexVecs[0];
    mv->lightmap[0] = Vec3Dot(lmS, mv->xyz) + lmS[3];
    lmT = side->lmTexVecs[1];
    mv->lightmap[1] = Vec3Dot(lmT, mv->xyz) + lmT[3];
  }

  /* for global textures, center the texture coordinates */
  if ( surf->mtlTex->globalTexture )
  {
    minBounds[0] = (float)I_ffloor((minBounds[0] + maxBounds[0]) * 0.5f);
    minBounds[1] = (float)I_ffloor((minBounds[1] + maxBounds[1]) * 0.5f);

    for ( i = 0; i < winding->numpoints; i++ )
    {
      mv = &surf->verts[i];
      mv->st[0] -= minBounds[0];
      mv->st[1] -= minBounds[1];
    }
  }

  return surf;
}

/*
================
WriteDebugWindingToFile

Writes winding vertices with computed lightmap S/T coords to the debug polygon file.
================
*/
void WriteDebugWindingToFile(side_t *side, winding_t *winding)
{
  int i;

  if ( !g_debugPolyFile )
    return;

  fprintf(g_debugPolyFile, "%s\n", side->shaderInfo->name);
  fprintf(g_debugPolyFile, "%i\n", winding->numpoints);

  for ( i = 0; i < winding->numpoints; i++ )
  {
    float s, t;
    float *sVec, *tVec;
    vec3_t *points = winding->p;

    tVec = side->texVecs[1];
    t = Vec3Dot(winding->p[i], tVec) + tVec[3];
    sVec = side->texVecs[0];
    s = Vec3Dot(points[i], sVec) + sVec[3];
    fprintf(g_debugPolyFile, "( %g %g %g %g %g )\n", winding->p[i][0], winding->p[i][1], winding->p[i][2], s, t);
  }
}

/*
================
SubdivideDrawSurf

Recursively subdivides a face surface along axis-aligned planes
at subdivision boundaries, then creates draw surfaces for each piece.
================
*/
void SubdivideDrawSurf(mapDrawSurface_t *ds, winding_t *w, float subdivisions)
{
  int i;
  int axis;
  vec3_t bounds[2];
  int subFloor, subCeil;
  winding_t *frontWinding, *backWinding;
  mapDrawSurface_t *newds;

  if ( !w )
    return;

  if ( w->numpoints < 3 )
    Error("SubdivideDrawSurf: Bad w->numpoints");

  ClearBounds(bounds[0], bounds[1]);
  for ( i = 0; i < w->numpoints; i++ )
    AddPointToBounds(w->p[i], bounds[0], bounds[1]);

  for ( axis = 0; axis < 3; axis++ )
  {
    vec3_t planePoint = { 0, 0, 0 };
    vec3_t planeNormal = { 0, 0, 0 };
    float d;

    subFloor = floor(bounds[0][axis] / subdivisions) * subdivisions;
    subCeil = ceil(bounds[1][axis] / subdivisions) * subdivisions;

    planePoint[axis] = subFloor + subdivisions;
    planeNormal[axis] = -1;

    d = Vec3Dot(planePoint, planeNormal);

    /* subdivide if necessary */
    if ( subCeil - subFloor > subdivisions )
    {
      ClipWindingEpsilon(w, planeNormal, d, ON_EPSILON, &frontWinding, &backWinding, 0);

      /* the clip may not produce two polygons if it was epsilon close */
      if ( !frontWinding )
      {
        w = backWinding;
      }
      else if ( !backWinding )
      {
        w = frontWinding;
      }
      else
      {
        SubdivideDrawSurf(ds, frontWinding, subdivisions);
        SubdivideDrawSurf(ds, backWinding, subdivisions);
        return;
      }
    }
  }

  /* emit this polygon */
  CheckWindingInPlane(w, mapplanes[ds->side->planenum].normal, mapplanes[ds->side->planenum].dist);
  newds = DrawSurfaceForSide(ds->mapBrush, ds->side, w);
  newds->fogNum = ds->fogNum;
}

/*
================
WindingFromDrawSurf

Creates a winding from draw surface vertices, copying xyz positions.
================
*/
winding_t *WindingFromDrawSurf(mapDrawSurface_t *ds)
{
	winding_t	*w;
	int			i;

	w = AllocWinding( ds->vertCount );
	w->numpoints = ds->vertCount;
	for ( i = 0 ; i < ds->vertCount ; i++ ) {
		VectorCopy( ds->verts[i].xyz, w->p[i] );
	}
	return w;
}

/*
================
SubdivideDrawSurfs

Iterates draw surfaces for an entity, subdividing faces whose
material specifies a subdivision value.
================
*/
void SubdivideDrawSurfs(entity_t *entity, tree_t *tree)
{
  mapDrawSurface_t *surf;
  side_t *side;
  shaderInfo_t *si;
  winding_t *w;
  float subdivisions;
  int i, numSurfs;

  qprintf("----- SubdivideDrawSurfs -----\n");

  numSurfs = numMapDrawSurfs;
  for ( i = entity->firstDrawSurf; i < numSurfs; i++ )
  {
    surf = &mapDrawSurfs[i];
    side = surf->side;
    if ( !side )
      continue;

    si = side->shaderInfo;
    if ( !si || surf->mtlTex->noClip || si->noClip )
      continue;

    subdivisions = si->subdivisions;
    if ( subdivisions == 0.0f )
      continue;

    /* subdivide this face */
    w = WindingFromDrawSurf(surf);
    surf->vertCount = 0;
    SubdivideDrawSurf(surf, w, subdivisions);
  }
}

/*
================
ClipSidesIntoTree

Walks all brushes for an entity, filters each side's winding into the
BSP tree, then creates draw surfaces for visible sides.
================
*/
void ClipSidesIntoTree(entity_t *entity, tree_t *tree)
{
  bspbrush_t *b;
  side_t *side;
  winding_t *w, *hull;
  shaderInfo_t *si;
  int i;

  qprintf("----- ClipSidesIntoTree -----\n");

  for ( b = entity->brushes; b; b = b->next )
  {
    for ( i = 0; i < b->sideCount; i++ )
    {
      side = &b->sides[i];
      if ( !side->winding )
        continue;

      /* filter a copy of the winding through the BSP tree */
      w = CopyWinding(side->winding);
      side->visibleHull = NULL;
      ClipSideIntoTree_r(w, side, tree->headnode);

      hull = side->visibleHull;
      if ( !hull )
        continue;

      if ( !side->shaderInfo )
        continue;

      /* if material has noClip, use original winding instead of clipped hull */
      si = side->shaderInfo;
      if ( si->noClip )
        hull = side->winding;

      /* write debug output for nodraw visible surfaces */
      if ( (si->surfaceFlags & SURF_NODRAW) && !(si->surfaceFlags & SURF_NOCASTSHADOW) )
        WriteDebugWindingToFile(side, hull);

      if ( side->bevel )
        Error("monkey tried to create draw surface for brush bevel");

      CheckWindingInPlane(hull, MAP_PLANE(side->planenum)->normal, MAP_PLANE(side->planenum)->dist);
      DrawSurfaceForSide(b, side, hull);
    }
  }
}
