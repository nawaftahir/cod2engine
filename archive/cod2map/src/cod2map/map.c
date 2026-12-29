/*
map.c — Map file parser

Reconstructed from cod2map.exe by Rose.
*/

/* retail keeps these file-local (register args, local copies of the math helpers) */
#include "cod2map.h"
#include <windows.h>
#define SNAP_NORMAL_EPSILON 1e-7
#define SURF_IGNORE_MASK  (SURF_NODAMAGE|SURF_NOIMPACT|SURF_NOMARKS|SURF_NOLIGHTMAP|SURF_POINTLIGHT|SURF_NOSTEPS)
#define SURF_PORTAL_BRUSH (SURF_PORTAL|SURF_NONSOLID|SURF_NODRAW)
#define NUM_AXIAL_BEVELS   6
#define MAX_BUILD_SIDES    300
#define BEVEL_MIN_EDGE_LEN 0.5f
#define BEVEL_MAX_Z        0.866f   /* sin(60 deg) */
#define BEVEL_SNAP_DIST    0.001
#define CONTENTS_CLIP_MASK (CONTENTS_MISSILECLIP | CONTENTS_VEHICLECLIP | CONTENTS_AI_NOSIGHT | CONTENTS_CLIPSHOT | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP)
#define MIN_MODEL_SCALE 0.001f
#define DEFAULT_MODEL_SCALE 1.0f


/* unreferenced in retail (0x48b058) */
float UNNAMED_0048b058 = 0.9f;

/* q3map texture axes, unreferenced in retail */
vec3_t baseaxis[18] =
{
  { 0, 0, 1 }, { 1, 0, 0 }, { 0, -1, 0 },
  { 0, 0, -1 }, { 1, 0, 0 }, { 0, -1, 0 },
  { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, -1 },
  { -1, 0, 0 }, { 0, 1, 0 }, { 0, 0, -1 },
  { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, -1 },
  { 0, -1, 0 }, { 1, 0, 0 }, { 0, 0, -1 }
};

plane_t   mapplanes[MAX_MAP_PLANES];
plane_t  *planehash[PLANE_HASH_SIZE];
int       nummapplanes;
int       map_entity_num;
entity_t *mapent;
bspbrush_t  *buildBrush;
vec3_t    map_mins, map_maxs;
int       c_patches;
int       entitySourceBrushes;
int       c_boxbevels, c_edgebevels, c_areaportals, c_detail, c_structural;


static void LoadPrefab(const char *prefabName, const orientation_t *orient, float brushScale, int parentEntity);
static bspbrush_t *FinishBrush(const char *mapName);
static void ParseRawBrush(const char **parsePtr, const orientation_t *orient, float brushScale, const char *mapName);


#undef SnapVector
static int SnapVector(float *normal);
void SnapPlane(float *normal, float *dist);

/*
================
AdjustBrushesForOrigin

Adjusts brush planes and patch vertices for entity origin.
================
*/
static float Dot210(const float *a, const float *b)
{
  return a[2] * b[2] + a[1] * b[1] + a[0] * b[0];
}


int PlaneEqual(plane_t *p, vec3_t normal, float dist)
{
#if 1
	if (
	   fabs(p->normal[0] - normal[0]) < 0.0000001
	&& fabs(p->normal[1] - normal[1]) < 0.0000001
	&& fabs(p->normal[2] - normal[2]) < 0.0000001
	&& fabs(p->dist - dist) < 0.001 )
		return 1;
#else
	if (p->normal[0] == normal[0]
		&& p->normal[1] == normal[1]
		&& p->normal[2] == normal[2]
		&& p->dist == dist)
		return 1;
#endif
	return 0;
}


void AddPlaneToHash(plane_t *p)
{
  int hash;

  hash = (int)fabs(p->dist) / 8;
  hash &= (PLANE_HASH_SIZE - 1);
  p->hash_chain = planehash[hash];
  planehash[hash] = p;
}


/*
================
FindFloatPlane

Finds or creates a plane in the global plane table.
Uses a hash table for fast lookup.
================
*/
int FindFloatPlane(float *normal, float dist)
{
  int hashBase, hashOffset;
  plane_t *p;

  SnapPlane(normal, &dist);

  /* search hash table with linear probing (-1, 0, +1) */
  hashBase = ((int)fabs(dist) / PLANE_HASH_DIST_DIV) & (PLANE_HASH_SIZE - 1);
  for ( hashOffset = -1; hashOffset <= 1; hashOffset++ )
  {
    p = planehash[(hashOffset + hashBase) & (PLANE_HASH_SIZE - 1)];

    /* walk hash chain */
    for ( ; p; p = p->hash_chain )
    {
      if ( fabs(p->normal[0] - normal[0]) < SNAP_NORMAL_EPSILON
        && fabs(p->normal[1] - normal[1]) < SNAP_NORMAL_EPSILON
        && fabs(p->normal[2] - normal[2]) < SNAP_NORMAL_EPSILON
        && fabs(p->dist - dist) < PLANESIDE_EPSILON )
      {
        return (int)(p - mapplanes);
      }
    }
  }

  /* not found — create new */
  return CreateNewFloatPlane(normal, dist);
}


int MapPlaneFromPoints(float *p0, float *p1, float *p2)
{
  float d1[3], d2[3], n[3];
  float dist;

  VectorSubtract(p0, p1, d1);
  VectorSubtract(p2, p1, d2);
  Vec3Cross(d1, d2, n);
  Vec3Normalize(n);
  dist = Vec3Dot(n, p0);
  return FindFloatPlane(n, dist);
}


void SetBrushContents(bspbrush_t *b)
{
  side_t *side;
  int contentFlags, allContentFlags;
  unsigned int surfaceFlags, allSurfaceFlags;
  int mixed, i;

  /* initialize from first side */
  side = &b->sides[0];
  contentFlags = side->contentFlags;
  b->contentShader = side->shaderInfo->name;
  mixed = 0;
  allContentFlags = side->contentFlags;
  surfaceFlags = side->smoothAngleAsInt;
  allSurfaceFlags = surfaceFlags;
  b->isOccluder = 0;

  /* accumulate flags from remaining sides
     NOTE: surfaceFlags are read from smoothAngleAsInt (offset [88]) because
     during parse init, surfaceFlags are stored in the smoothAngle union field.
     The actual surfaceFlags field at [92] is not yet populated at this point. */
  for ( i = 1; i < b->sideCount; i++ )
  {
    side = &b->sides[i];
    if ( !side->shaderInfo )
      continue;
    if ( side->contentFlags != contentFlags )
      mixed = 1;
    allSurfaceFlags |= side->smoothAngleAsInt;
    allContentFlags |= side->contentFlags;
    b->isOccluder |= side->shaderInfo->unused80;
  }
  surfaceFlags = allSurfaceFlags;

  if ( mixed )
    qprintf("Map %s, Entity %i, Brush %i: mixed face contents\n", b->mapName, b->entityNum, b->brushNum);

  /* check for detail & structural */
  if ( (contentFlags & CONTENTS_DETAIL) && (contentFlags & CONTENTS_STRUCTURAL) )
  {
    _printf("Entity %i, Brush %i: mixed CONTENTS_DETAIL and CONTENTS_STRUCTURAL\n",
      num_entities - 1, entitySourceBrushes);
    contentFlags &= ~CONTENTS_DETAIL;
  }

  if ( fulldetail )
    contentFlags &= ~CONTENTS_DETAIL;

  /* all translucent brushes that aren't structural become detail */
  if ( (contentFlags & CONTENTS_TRANSLUCENT) && !(contentFlags & CONTENTS_STRUCTURAL) )
    contentFlags |= CONTENTS_DETAIL;

  if ( allContentFlags & CONTENTS_MANTLE )
    contentFlags |= CONTENTS_MANTLE;

  /* detail or structural */
  if ( contentFlags & CONTENTS_DETAIL )
  {
    ++c_detail;
    b->opaque = 1;
  }
  else
  {
    ++c_structural;
    b->opaque = 0;
  }

  b->forceVisible = (int)(surfaceFlags & 0x80000000) != 0;
  if ( contentFlags & CONTENTS_TRANSLUCENT )
    b->hasPortals = 0;
  else
    b->hasPortals = 1;

  /* determine detail level */
  b->detail = 0;
  if ( contentFlags & CONTENTS_NONCOLLIDING )
  {
    b->detail = 1;
  }
  else if ( b->hasPortals )
  {
    /* structural brush — detail stays 0 */
  }
  else if ( (surfaceFlags & ~SURF_IGNORE_MASK) == SURF_PORTAL_BRUSH )
  {
    b->detail = 1;
  }
  else if ( b->isOccluder )
  {
    b->detail = 1;
  }

  b->contentFlags = contentFlags;
}


/*
================
RemoveSidesWithoutWindings

Removes sides that have no winding and packs the rest to the front.
================
*/
void RemoveSidesWithoutWindings()
{
  int dst, src;

  dst = 0;

  for ( src = 0; src < buildBrush->sideCount; src++ )
  {
    if ( !buildBrush->sides[src].winding )
      continue;
    if ( dst != src )
      memcpy(&buildBrush->sides[dst], &buildBrush->sides[src], sizeof(side_t));
    dst++;
  }

  buildBrush->sideCount = dst;
}


/*
================
BestSideMaterialForNormal

Finds best-matching material for a given normal direction.
================
*/
static shaderInfo_t *BestSideMaterialForNormal(float *normal)
{
  float bestDot;
  shaderInfo_t *best;
  float dot;
  int i;

  /* find side whose plane normal best matches the input normal */
  bestDot = 0.0f;
  best = NULL;

  for ( i = 0; i < buildBrush->sideCount; i++ )
  {
    if ( !buildBrush->sides[i].shaderInfo )
      continue;

    dot = Vec3Dot(MAP_PLANE(buildBrush->sides[i].planenum)->normal, normal);
    if ( bestDot < dot )
    {
      best = buildBrush->sides[i].shaderInfo;
      bestDot = dot;
    }
  }
  return best;
}


void AddEdgeBevels()
{
  side_t *side;
  winding_t *w;
  vec3_t edgeDir, normal;
  float *p, dist;
  int i, dir;
  int e[2];

  /* the first six sides are the axial bevels */
  for ( i = NUM_AXIAL_BEVELS; i < buildBrush->sideCount; i++ )
  {
    w = buildBrush->sides[i].winding;
    if ( !w )
      continue;

    e[0] = w->numpoints - 1;
    for ( e[1] = 0; e[1] < w->numpoints; e[0] = e[1], e[1]++ )
    {
      VectorSubtract(w->p[e[1]], w->p[e[0]], edgeDir);
      if ( (float)Vec3Normalize(edgeDir) < BEVEL_MIN_EDGE_LEN )
        continue;
      if ( SnapVector(edgeDir) )
        continue;
      if ( edgeDir[2] > BEVEL_MAX_Z || edgeDir[2] < -BEVEL_MAX_Z )
        continue;

      Perp2D(edgeDir, normal);
      Vec3Normalize(normal);

      /* try both directions */
      for ( dir = 0; dir < 2; dir++ )
      {
        VectorNegate(normal, normal);
        p = w->p[e[0]];
        dist = Vec3Dot(p, normal);
        SnapVector(normal);
        if ( fabs(dist - Q_round(dist)) < BEVEL_SNAP_DIST )
          dist = Q_round(dist);

        if ( TestBrushAgainstPlane(buildBrush, normal, dist, 0.5f) != 1 )
          continue;

        if ( buildBrush->sideCount == MAX_BUILD_SIDES )
          Error("MAX_BUILD_SIDES");
        side = &buildBrush->sides[buildBrush->sideCount];
        buildBrush->sideCount++;
        memset(side, 0, sizeof(*side));
        side->planenum = FindFloatPlane(normal, dist);
        side->contentFlags = buildBrush->sides[0].contentFlags;
        side->bevel = 1;
        side->shaderInfo = BestSideMaterialForNormal(normal);
        c_edgebevels++;
      }
    }
  }
}


/*
================
AddBrushBevels

Adds axial bevel planes to brush.
================
*/
void AddBrushBevels()
{
  int axis, dir;
  int i, order;
  side_t sidetemp;
  side_t *s;
  vec3_t normal;
  float dist;

  /* add the axial planes */
  order = 0;
  for ( axis = 0; axis < 3; axis++ )
  {
    for ( dir = -1; dir <= 1; dir += 2, order++ )
    {
      /* see if the plane is already present */
      for ( i = 0, s = buildBrush->sides; i < buildBrush->sideCount; i++, s++ )
      {
        if ( MAP_PLANE(s->planenum)->normal[axis] == dir )
          break;
      }

      if ( i == buildBrush->sideCount )
      {
        /* add a new side */
        if ( buildBrush->sideCount == MAX_BUILD_SIDES )
          Error("MAX_BUILD_SIDES");
        memset(s, 0, sizeof(*s));
        normal[0] = 0;
        normal[1] = 0;
        normal[2] = 0;
        normal[axis] = dir;
        if ( dir == 1 )
          dist = buildBrush->maxs[axis];
        else
          dist = -buildBrush->mins[axis];
        buildBrush->sideCount++;
        s->planenum = FindFloatPlane(normal, dist);
        s->contentFlags = buildBrush->sides[0].contentFlags;
        s->bevel = 1;
        s->shaderInfo = BestSideMaterialForNormal(normal);
        c_boxbevels++;
      }

      /* if the plane is not in it canonical order, swap it */
      if ( i != order )
      {
        sidetemp = buildBrush->sides[order];
        buildBrush->sides[order] = buildBrush->sides[i];
        buildBrush->sides[i] = sidetemp;
      }
    }
  }

  AddEdgeBevels();
}


/* TOOL_ORIGIN already defined in cod2map.h */

static bspbrush_t *FinishBrush(const char *mapName)
{
  int i;
  bspbrush_t *copy;

  /* create winding polygons for each brush side */
  if ( !CreateBrushWindings(buildBrush) )
    return NULL;

  /* clip brushes become detail */
  if ( buildBrush->contentFlags & CONTENTS_CLIP_MASK )
  {
    buildBrush->opaque = 1;
    ++c_detail;
  }

  /* origin brush — compute entity origin from brush center */
  if ( ((shaderInfo_t *)buildBrush->contentShader)->toolFlagsWord & TOOL_ORIGIN )
  {
    if ( num_entities == 1 )
    {
      _printf("Entity %i, Brush %i: origin brushes not allowed in world\n", 0, entitySourceBrushes);
    }
    else
    {
      vec3_t origin;
      char buf[32];

      VectorAdd(buildBrush->mins, buildBrush->maxs, origin);
      VectorScale(origin, 0.5f, origin);

      sprintf(buf, "%i %i %i", (int)origin[0], (int)origin[1], (int)origin[2]);
      SetKeyValue(&entities[num_entities - 1], "origin", buf);

      VectorCopy(origin, entities[num_entities - 1].origin);
    }
    return NULL;
  }

  /* normal brush — compact, bevel, copy, link into entity */
  RemoveSidesWithoutWindings();
  AddBrushBevels();

  copy = CopyBrush(buildBrush);

  /* free original buildBrush windings */
  for ( i = 0; i < buildBrush->sideCount; i++ )
  {
    if ( buildBrush->sides[i].winding )
    {
      FreeWinding(buildBrush->sides[i].winding);
      buildBrush->sides[i].winding = NULL;
    }
  }

  copy->entityNum = map_entity_num - 1;
  copy->brushNum = entitySourceBrushes;
  copy->mapName = mapName;
  copy->original = copy;

  copy->next = mapent->brushes;
  mapent->brushes = copy;

  return copy;
}


/*
================
ParseBrushSideTexture

Parses material name and texture coordinates for a brush side.
================
*/
static shaderInfo_t *ParseBrushSideTexture(const char **parsePtr, const char *mapName, float *rawPlane, const orientation_t *orient, float brushScale, float texScaleFactor, float *texVecs)
{
  char *materialName;
  shaderInfo_t *si;
  float texBuf[2][4];
  float texOffset[2], texScale[2];
  float texRotation, texAngle;

  Com_SetSpaceDelimited(1);
  materialName = Com_ParseOnLine(parsePtr);
  Com_SetSpaceDelimited(0);
  si = LoadMaterial(materialName);

  texScale[0] = Com_ParseFloatOnLine(parsePtr);
  texScale[1] = Com_ParseFloatOnLine(parsePtr);
  texOffset[0] = Com_ParseFloatOnLine(parsePtr);
  texOffset[1] = Com_ParseFloatOnLine(parsePtr);
  texRotation = Com_ParseFloatOnLine(parsePtr);
  texAngle = Com_ParseFloatOnLine(parsePtr);

  if ( texScale[0] == 0 || texScale[1] == 0 )
    Error("Map %s, Entity %i, Brush %i:  Material with 0 texture scale.\nOpen and re-save '%s' from Radiant to fix this.", mapName, map_entity_num - 1, entitySourceBrushes, mapName);

  BuildTextureVecs(rawPlane, texScale, texOffset, texRotation, texAngle, texBuf[0]);

  texBuf[0][3] = -texBuf[0][3];
  ScaledOrientationPlaneToWorldPlane(orient, brushScale, texBuf[0], texVecs);
  VectorScale4(texVecs, texScaleFactor / brushScale, texVecs);
  texVecs[3] = -texVecs[3];

  texBuf[1][3] = -texBuf[1][3];
  ScaledOrientationPlaneToWorldPlane(orient, brushScale, texBuf[1], texVecs + 4);
  texVecs[7] = -texVecs[7];
  VectorScale4(texVecs + 4, texScaleFactor / brushScale, texVecs + 4);

  return si;
}


/*
================
SetBrushContents

Sets content/surface flags for a brush by examining all sides.
================
*/


/* file-local copies of the math helpers (retail keeps them out of line here) */
#undef VectorNegate
#undef VectorAdd
#undef VectorScale


/*
================
AddEdgeBevels

Adds bevel planes for non-axial edges of brush sides.
Called from AddBrushBevels after axial bevels are added.
================
*/


/*
================
FinishBrush

Adds a completed brush to the world/entity brush list.
================
*/


/* never called in retail, but baseaxis is still in its data */
#define TEXTURE_SCALE_EPSILON 0.000001f

/*
=============
TextureAxisFromPlane
=============
*/
static void TextureAxisFromPlane( plane_t *pln, vec3_t xv, vec3_t yv )
{
	int		bestaxis;
	float	dot,best;
	int		i;
	
	best = 0;
	bestaxis = 0;
	
	for (i=0 ; i<6 ; i++)
	{
		dot = Vec3Dot (pln->normal, baseaxis[i*3]);
		if (dot > best)
		{
			best = dot;
			bestaxis = i;
		}
	}
	
	VectorCopy (baseaxis[bestaxis*3+1], xv);
	VectorCopy (baseaxis[bestaxis*3+2], yv);
}

/*
=================
QuakeTextureVecs

Creates world-to-texture mapping vecs for crappy quake plane arrangements
=================
*/
static void QuakeTextureVecs( plane_t *plane, float shift[2], float rotate,
  float scale[2], float mappingVecs[2][4] )
{
 
	vec3_t	vecs[2];
	int		sv, tv;
	float	ang, sinv, cosv;
	float	ns, nt;
	int		i, j;

	TextureAxisFromPlane(plane, vecs[0], vecs[1]);

	if (!scale[0])
		scale[0] = 1;
	if (!scale[1])
		scale[1] = 1;

	// rotate axis
	if (rotate == 0)
		{ sinv = 0 ; cosv = 1; }
	else if (rotate == 90)
		{ sinv = 1 ; cosv = 0; }
	else if (rotate == 180)
		{ sinv = 0 ; cosv = -1; }
	else if (rotate == 270)
		{ sinv = -1 ; cosv = 0; }
	else
	{	
		ang = rotate / 180 * Q_PI;
		sinv = sin(ang);
		cosv = cos(ang);
	}

	if (vecs[0][0])
		sv = 0;
	else if (vecs[0][1])
		sv = 1;
	else
		sv = 2;
				
	if (vecs[1][0])
		tv = 0;
	else if (vecs[1][1])
		tv = 1;
	else
		tv = 2;
					
	for (i=0 ; i<2 ; i++) {
		ns = cosv * vecs[i][sv] - sinv * vecs[i][tv];
		nt = sinv * vecs[i][sv] +  cosv * vecs[i][tv];
		vecs[i][sv] = ns;
		vecs[i][tv] = nt;
	}

	for (i=0 ; i<2 ; i++)
		for (j=0 ; j<3 ; j++)
			mappingVecs[i][j] = vecs[i][j] / scale[i];

	mappingVecs[0][3] = shift[0];
	mappingVecs[1][3] = shift[1];
}

/*
================
ParseRawBrush

Parses brush geometry from .map file.
================
*/

static void ParseRawBrush(const char **parsePtr, const orientation_t *orient, float brushScale, const char *mapName)
{
  side_t *side;
  vec3_t planePoints[3];
  float transformedPlane[4], rawPlane[4];
  const char *token;
  int contents, toolFlags;

#line 795
  Assert( brushScale * brushScale > EQUAL_EPSILON * EQUAL_EPSILON );

  buildBrush->sideCount = 0;
  buildBrush->opaque = 0;

  contents = ParseContentsFlags(parsePtr);
  toolFlags = ParseToolFlags(parsePtr);

  while ( 1 )
  {
    token = Com_Parse(parsePtr);
    if ( !*token )
      break;
    if ( !strcmp(token, "}") )
      break;
    Com_UngetToken();

    if ( buildBrush->sideCount == MAX_BUILD_SIDES )
      Error("MAX_BUILD_SIDES (%i) -- brush too complex", MAX_BUILD_SIDES);

    side = &buildBrush->sides[buildBrush->sideCount];
    memset(side, 0, sizeof(*side));
    buildBrush->sideCount++;

    /* three points on the plane */
    Com_Parse1DMatrix(parsePtr, 3, planePoints[0]);
    Com_Parse1DMatrix(parsePtr, 3, planePoints[1]);
    Com_Parse1DMatrix(parsePtr, 3, planePoints[2]);

    PlaneFromPoints(rawPlane, planePoints[0], planePoints[1], planePoints[2]);
    ScaledOrientationPlaneToWorldPlane(orient, brushScale, rawPlane, transformedPlane);
    side->planenum = FindFloatPlane(transformedPlane, transformedPlane[3]);

    /* texture layer, then lightmap layer */
    side->shaderInfo = ParseBrushSideTexture(parsePtr, mapName, rawPlane, orient, brushScale, 1.0f, side->texVecs[0]);
    side->materialName = (const char *)ParseBrushSideTexture(parsePtr, mapName, rawPlane, orient, brushScale, sampleScale, side->lmTexVecs[0]);

    side->contentFlags = side->shaderInfo->contentFlags;
    if ( contents & CONTENTS_DETAIL )
      side->contentFlags |= CONTENTS_DETAIL;
    if ( contents & CONTENTS_NONCOLLIDING )
      side->contentFlags |= CONTENTS_NONCOLLIDING;
    if ( contents & (CONTENTS_CLIPSHOT | CONTENTS_MISSILECLIP) )
      side->contentFlags &= ~(CONTENTS_DETAIL | CONTENTS_SOLID);
    if ( contents & CONTENTS_CLIPSHOT )
      side->contentFlags |= CONTENTS_CLIPSHOT;
    if ( contents & CONTENTS_MISSILECLIP )
      side->contentFlags |= CONTENTS_MISSILECLIP;

    side->smoothAngleAsInt = side->shaderInfo->surfaceFlags;
    side->surfaceFlags = side->shaderInfo->toolFlagsWord;
    side->surfaceFlags |= toolFlags;
  }
}


/*
================
RemoveDuplicateBrushPlanes

Validates brush sides, removes duplicates, checks for opposite planes.
Returns 1 if brush is valid, 0 if invalid (has opposite planes).
================
*/
int RemoveDuplicateBrushPlanes(bspbrush_t *b)
{
  int i, j, k;
  side_t *sides;

  sides = b->sides;

  for ( i = 1; i < b->sideCount; i++ )
  {
    if ( sides[i].planenum == -1 )
    {
      _printf("Map %s, Entity %i, Brush %i: degenerate plane\n",
        b->mapName, b->entityNum, b->brushNum);
      for ( k = i + 1; k < b->sideCount; k++ )
        sides[k - 1] = sides[k];
      b->sideCount--;
      i--;
      continue;
    }

    for ( j = 0; j < i; j++ )
    {
      if ( sides[i].planenum == sides[j].planenum )
      {
        _printf("Map %s, Entity %i, Brush %i: duplicate plane\n",
          b->mapName, b->entityNum, b->brushNum);
        for ( k = i + 1; k < b->sideCount; k++ )
          sides[k - 1] = sides[k];
        b->sideCount--;
        i--;
        break;
      }
      if ( sides[i].planenum == (sides[j].planenum ^ 1) )
      {
        _printf("Map %s, Entity %i, Brush %i: mirrored plane\n",
          b->mapName, b->entityNum, b->brushNum);
        return 0;
      }
    }
  }

  return 1;
}


/*
================
ParseBrush

Finalizes brush after parsing: validates sides, creates windings, adds to entity.
================
*/
static void ParseBrush(const char **parsePtr, const orientation_t *orient, const char *name, float brushScale)
{
  ParseRawBrush(parsePtr, orient, brushScale, name);

  buildBrush->parentBrush = -1;
  buildBrush->siblingBrush = -1;
  buildBrush->entityNum = map_entity_num - 1;
  buildBrush->brushNum = entitySourceBrushes;
  buildBrush->mapName = name;

  if ( RemoveDuplicateBrushPlanes(buildBrush) )
  {
    SetBrushContents(buildBrush);

    if ( nodetail && (buildBrush->contentFlags & CONTENTS_DETAIL)
      || nowater && (buildBrush->contentFlags & CONTENTS_WATER) )
      FreeBrush(buildBrush);
    else
      FinishBrush(name);
  }
}


/*
================
MoveBrushesToWorld

Finalizes an entity after parsing, linking its brushes and patches
into the global lists for BSP processing.
================
*/
void MoveBrushesToWorld(entity_t *ent, int parentEntity)
{
  bspbrush_t *b, *next;
  Patch_t *pm;

  /* move all brushes to worldspawn entity */
  for ( b = ent->brushes; b; b = next )
  {
    next = b->next;
    b->outputNumber = parentEntity;
    b->next = entities[0].brushes;
    entities[0].brushes = b;
  }
  ent->brushes = NULL;

  /* move all patches to worldspawn entity */
  pm = ent->patches;
  if ( pm )
  {
    for ( ; pm->next; pm = pm->next )
      pm->outputNumber = parentEntity;
    pm->outputNumber = parentEntity;
    pm->next = entities[0].patches;
    entities[0].patches = ent->patches;
    ent->patches = NULL;
  }
}


void AdjustBrushesForOrigin(entity_t *ent)
{
  bspbrush_t *b;
  side_t *side;
  float *plane;
  float newdist;
  Patch_t *pm;
  MeshVert_t *mv;
  int i, r;

#line 1005
  Assert( ent );
#line 1006
  Assert( ent->brushes || ent->patches );
  
  /* adjust brush planes for entity origin */
  for ( b = ent->brushes; b; b = b->next )
  {
    for ( i = 0; i < b->sideCount; i++ )
    {
      side = &b->sides[i];
      {
        newdist = mapplanes[side->planenum].dist - Vec3Dot(ent->origin, mapplanes[side->planenum].normal);
      }
      side->planenum = FindFloatPlane(mapplanes[side->planenum].normal, newdist);
      if ( side->winding )
      {
        FreeWinding(side->winding);
        side->winding = NULL;
      }
      side->texVecs[0][3] += Vec3Dot(side->texVecs[0], ent->origin);
      side->texVecs[1][3] += Vec3Dot(side->texVecs[1], ent->origin);
      side->lmTexVecs[0][3] += Vec3Dot(side->lmTexVecs[0], ent->origin);
      side->lmTexVecs[1][3] += Vec3Dot(side->lmTexVecs[1], ent->origin);
    }
    CreateBrushWindings(b);
  }
  
  /* adjust patch vertices for entity origin */
  for ( pm = ent->patches; pm; pm = pm->next )
  {
    mv = pm->vertexData;
    for ( i = 0; i < pm->width * pm->height; i++ )
    {
      float *xyz = (float *)((unsigned char *)pm->vertexData + i * sizeof(MeshVert_t));
      xyz[0] = xyz[0] - ent->origin[0];
      xyz[1] = xyz[1] - ent->origin[1];
      xyz[2] = xyz[2] - ent->origin[2];
    }
  }
}


/*
================
LoadPrefab

Loads and parses a prefab .map file.
================
*/
static void LoadPrefab(const char *prefabName, const orientation_t *or, float brushScale, int parentEntity)
{
  void *fileData;
  char filePath[MAX_OS_PATH];
  int len;

#line 1069
  Assert( prefabName );
  Assert( or );

  strcpy(filePath, ExpandPath(va("map_source\\%s", prefabName)));

  len = LoadFile(filePath, &fileData);
  if ( len < 0 )
  {
    printf("Prefab '%s' not found\n", prefabName);
    return;
  }

  ParseMapFile(filePath, strdup(prefabName), fileData, or, brushScale, parentEntity);
  free(fileData);
}


/*
================
CreateNewFloatPlane

Creates a new plane entry in mapplanes array, plus its back side (plane+1).
Returns the plane index (even number, back side is index+1).
================
*/
int CreateNewFloatPlane(float *normal, float dist)
{
  plane_t *p, *back, temp;
  int type, hash;

  if ( (float)sqrt(Vec3Dot(normal, normal)) < 0.5 )
  {
    _printf("FloatPlane: bad normal\n");
    return -1;
  }

  if ( nummapplanes + 2 > MAX_MAP_PLANES )
    Error("MAX_MAP_PLANES");

  p = MAP_PLANE(nummapplanes);

  /* set front plane */
  p->normal[0] = normal[0];
  p->normal[1] = normal[1];
  p->normal[2] = normal[2];
  p->dist = dist;

  /* determine plane type: 0=x, 1=y, 2=z axial, 3=non-axial */
  if ( p->normal[0] == 1.0 || p->normal[0] == -1.0 )
    type = 0;
  else if ( p->normal[1] == 1.0 || p->normal[1] == -1.0 )
    type = 1;
  else if ( p->normal[2] == 1.0 || p->normal[2] == -1.0 )
    type = 2;
  else
    type = 3;

  p->type = p[1].type = type;

  /* set back plane (negated normal and dist) */
  back = p + 1;
  VectorSubtract(vec3_origin, normal, back->normal);
  p[1].dist = -dist;

  nummapplanes += 2;

  /* always put axial planes facing positive first */
  if ( p->type < 3 && (p->normal[0] < 0.0f || p->normal[1] < 0.0f || p->normal[2] < 0.0f) )
  {
    /* flip front and back */
    temp = *p;
    *p = *back;
    { double d = fabs(p->dist);
    *back = temp;
    hash = ((int)d / PLANE_HASH_DIST_DIV) & (PLANE_HASH_SIZE - 1); }

    /* insert swapped planes into hash */
    p->hash_chain = planehash[hash];
    planehash[hash] = p;
    hash = ((int)fabs(back->dist) / PLANE_HASH_DIST_DIV) & (PLANE_HASH_SIZE - 1);
    back->hash_chain = planehash[hash];
    planehash[hash] = back;
    return nummapplanes - 1;
  }

  /* insert planes into hash */
  hash = ((int)fabs(p->dist) / PLANE_HASH_DIST_DIV) & (PLANE_HASH_SIZE - 1);
  p->hash_chain = planehash[hash];
  planehash[hash] = p;
  hash = ((int)fabs(back->dist) / PLANE_HASH_DIST_DIV) & (PLANE_HASH_SIZE - 1);
  back->hash_chain = planehash[hash];
  planehash[hash] = back;
  return nummapplanes - 2;
}


/*
================
ParseMapEntity

Parses a single entity from the map file.
================
*/
static int ParseMapEntity(const char **parsePtr, const orientation_t *orient, float brushScale, const char *mapName, int parentPrefab)
{
  char *token, *sub;
  epair_t *ep;
  const char *val;
  
  orientation_t entOrient;
  orientation_t childOrient;
  float entityAngles[3];

  token = Com_Parse(parsePtr);
  if ( !*token )
    return 0;

  if ( strcmp(token, "{") )
  {
    Error(
      "ParseEntity: { not found, found %s on line %d - last entity was at: <%4.2f, %4.2f, %4.2f>...",
      token,
      Com_GetCurrentParseLine(),
      entities[num_entities].origin[0],
      entities[num_entities].origin[1],
      entities[num_entities].origin[2]);
  }

  if ( num_entities == MAX_MAP_ENTITIES )
    Error("num_entities == MAX_MAP_ENTITIES");

  entitySourceBrushes = 0;
  mapent = &entities[num_entities];
  ++map_entity_num;
  ++num_entities;
  memset(mapent, 0, sizeof(entity_t));
  while ( 1 )
  {
    token = Com_Parse(parsePtr);
    if ( !*token )
      Error("ParseEntity: EOF without closing brace");
    if ( !strcmp(token, "}") )
      break;

    if ( !strcmp(token, "{") )
    {
      /* brush or patch primitive */
      sub = Com_Parse(parsePtr);
      if ( !*sub )
        break;
      if ( !strcmp(sub, "curve") )
      {
        ++c_patches;
        ParsePatch(parsePtr, 0, orient, brushScale, mapName);
        ++entitySourceBrushes;
      }
      else
      {
        if ( !strcmp(sub, "mesh") )
        {
          ++c_patches;
          ParsePatch(parsePtr, 1, orient, brushScale, mapName);
        }
        else
        {
          Com_UngetToken();
          ParseBrush(parsePtr, orient, mapName, brushScale);
        }
        ++entitySourceBrushes;
      }
    }
    else
    {
      /* key-value pair */
      ep = ParseEpair(token, parsePtr);
      ep->next = mapent->epairs;
      mapent->epairs = ep;
    }
  }
  
  /* adjust brushes/patches for entity origin */
  if ( mapent->origin[0] != 0.0f || mapent->origin[1] != 0.0f || mapent->origin[2] != 0.0f )
  {
    if ( mapent->brushes || mapent->patches )
      AdjustBrushesForOrigin(mapent);
    else
      Error(
        "Map %s, Entity %i, Brush 0, Origin %f %f %f: Model is an origin brush only",
        mapName, map_entity_num - 1,
        mapent->origin[0], mapent->origin[1], mapent->origin[2]);
  }

  /* compute child transform matrix */
  if ( mapent->brushes || mapent->patches || mapent->terrainList )
  {
    memcpy(&childOrient, orient, sizeof(childOrient));
  }
  else
  {
    GetVectorForKey(mapent, "origin", entOrient.origin);
    GetVectorForKey(mapent, "angles", entityAngles);
    AnglesToAxis(entityAngles, entOrient.axis);
    TransformPoint(&entOrient, orient, &childOrient);
    AxisToAngles(childOrient.axis, entityAngles);

    VectorCopy(childOrient.origin, mapent->origin);
    SetKeyValue(mapent, "origin",
      va("%g %g %g", mapent->origin[0], mapent->origin[1], mapent->origin[2]));

    if ( !Vec3Compare(entityAngles, vec3_origin) || *ValueForKey(mapent, "angles") )
    {
      /* +0.0f flushes negative zero (MSVC6 prints "0" for -0, modern prints "-0") */
      SetKeyValue(mapent, "angles",
        va("%g %g %g", entityAngles[0] + 0.0f, entityAngles[1] + 0.0f, entityAngles[2] + 0.0f));
    }
  }

  /* classify entity */
  val = ValueForKey(mapent, "classname");

  if ( !strcmp(val, "group_info") )
  {
    --num_entities;
    return 1;
  }
  if ( !strcmp(val, "func_group")
    || !strcmp(val, "worldspawn") && num_entities > 1 )
  {
    MoveBrushesToWorld(mapent, -1);
    --num_entities;
    return 1;
  }
  if ( !strcmp(val, "func_cullgroup") )
  {
    /* func_cullgroup */
    if ( numCullGroups >= MAX_MAP_CULLGROUPS )
      Error("MAX_MAP_CULLGROUPS (%i) exceeded\n", MAX_MAP_CULLGROUPS);
    MoveBrushesToWorld(mapent, numCullGroups);
    --num_entities;
    ++numCullGroups;
    return 1;
  }
  if ( !strcmp(val, "misc_prefab") )
  {
    val = ValueForKey(mapent, "model");
    if ( !*val )
      Error("misc_prefab at (%g %g %g) has no model",
        mapent->origin[0], mapent->origin[1], mapent->origin[2]);
    --num_entities;
    LoadPrefab(val, &childOrient, brushScale, num_entities);
  }
  if ( parentPrefab != NO_PARENT_PREFAB )
  {
    val = ValueForKey(mapent, "targetname");
    if ( !strncmp(val, "auto", 4) )
      SetKeyValue(mapent, "targetname", va("pf%i_%s", parentPrefab, val));
    val = ValueForKey(mapent, "target");
    if ( !strncmp(val, "auto", 4) )
      SetKeyValue(mapent, "target", va("pf%i_%s", parentPrefab, val));
    val = ValueForKey(mapent, "target");
    if ( !strncmp(val, "auto", 4) )
      SetKeyValue(mapent, "target", va("pf%i_%s", parentPrefab, val));
    val = ValueForKey(mapent, "script_exploder");
    if ( *val )
    {
      SetKeyValue(mapent, "script_exploder", va("%i%s", parentPrefab, val));
      return 1;
    }
  }
  return 1;
}


/*
================
ParseCollMapEntity

Parses a single entity from a collision map file.
================
*/
int ParseCollMapEntity(const char *modelName, const char **parsePtr, float *origin, float *angles, float modelScale)
{
  char *token, *sub;
  float fullTransform[12];

  token = Com_Parse(parsePtr);
  if ( !*token )
    return 0;
  if ( strcmp(token, "{") )
    Error("ParseCollMapEntity: { not found, found %s on line %d", token, Com_GetCurrentParseLine());

  if ( num_entities == MAX_MAP_ENTITIES )
    Error("num_entities == MAX_MAP_ENTITIES");

  entitySourceBrushes = 0;
  mapent = &entities[num_entities];
  memset(mapent, 0, sizeof(entity_t));

  /* build full transform: [0..2]=origin, [3..11]=rotation matrix */
  AnglesToAxis(angles, &fullTransform[3]);
  fullTransform[0] = origin[0];
  fullTransform[1] = origin[1];
  fullTransform[2] = origin[2];

  /* parse brushes */
  while ( 1 )
  {
    token = Com_Parse(parsePtr);
    if ( !*token )
      Error("ParseEntity: EOF without closing brace");
    if ( !strcmp(token, "}") )
      break;

    if ( !strcmp(token, "{") )
    {
      sub = Com_Parse(parsePtr);
      if ( !*sub )
        break;
      if ( !strcmp(sub, "curve") )
      {
        ++c_patches;
        Error("cannot have curves in collision maps");
      }
      else if ( !strcmp(sub, "mesh") )
      {
        ++c_patches;
        Error("cannot have patch terrain in collision maps");
      }
      else
      {
        Com_UngetToken();
        ParseBrush(parsePtr, fullTransform, modelName, modelScale);
      }
      ++entitySourceBrushes;
    }
    else
    {
      epair_t *ep = ParseEpair(token, parsePtr);
      ep->next = mapent->epairs;
      mapent->epairs = ep;
    }
  }

  MoveBrushesToWorld(mapent, -1);
  return 1;
}


/*
================
LoadCollisionMap

Loads a collision map file for an xmodel/misc_model.
================
*/
static void LoadCollisionMap(char *collmapPath, const char *modelName, float *origin, float *angles, float modelScale)
{
  char *versionStr;
  void *fileData;
  const char *parsePtr;

  if ( LoadFile(collmapPath, &fileData) < 0 )
  {
    _printf("WARNING: No collision map file for misc_model \"%s\"\n", modelName);
    return;
  }
  Map_BeginParseSession(collmapPath);
  parsePtr = fileData;
  versionStr = Com_Parse(&parsePtr);
  if ( strcmp(versionStr, "iwmap") )
    Error("collmap '%s' is missing 'iwmap' version specification\n", collmapPath);
  versionStr = Com_Parse(&parsePtr);
  if ( atoi(versionStr) != IWMAP_VERSION )
    Error("collmap '%s' is version '%s'; should be version '%i'\n", collmapPath, versionStr, IWMAP_VERSION);
  while ( ParseCollMapEntity(modelName, &parsePtr, origin, angles, modelScale) )
    ;
  Map_EndParseSession();
  free(fileData);
}


/*
================
ProcessMiscModels

Loads collision maps for all misc_model entities.
================
*/

void ProcessMiscModels()
{
  entity_t *ent;
  const char *model;
  float entityAngles[3], entityOrigin[3];
  float scale;
  char collmapPath[MAX_OS_PATH], baseName[MAX_OS_PATH];
  int i;

  for ( i = 1; i < num_entities; i++ )
  {
    ent = &entities[i];
    if ( I_stricmp("misc_model", ValueForKey(ent, "classname")) )
      continue;

    model = ValueForKey(ent, "model");
    if ( !*model )
      continue;

    /* build collision map path from model name */
    ExtractFileName(model, baseName);
    sprintf(collmapPath, "%s/%s.map", ExpandPath("collmaps"), baseName);

    /* get entity transform */
    GetVectorForKey(ent, "origin", entityOrigin);
    GetVectorForKey(ent, "angles", entityAngles);
    scale = FloatForKey(ent, "modelscale");
    if ( scale <= MIN_MODEL_SCALE )
      scale = DEFAULT_MODEL_SCALE;

    LoadCollisionMap(collmapPath, model, entityOrigin, entityAngles, scale);
  }

}


/*
================
SnapVector

Snaps near-axial plane normals to exact axial (1,0,0), (0,1,0), (0,0,1).
================
*/

static int SnapVector(float *normal)
{
  int i;

  for ( i = 0; i < 3; i++ )
  {
    if ( fabs(normal[i] - 1.0f) < SNAP_NORMAL_EPSILON )
    {
      VectorClear(normal);
      normal[i] = 1.0f;
      return 1;
    }
    if ( fabs(normal[i] - -1.0f) < SNAP_NORMAL_EPSILON )
    {
      VectorClear(normal);
      normal[i] = -1.0f;
      return 1;
    }
  }
  return 0;
}


/*
================
ParseVehicleCollMap

Parses vehicle collision map entities.
================
*/
int ParseVehicleCollMap(const char **parsePtr, const char *vehicleName)
{
  char *token, *sub;
  orientation_t identity;

  /* validate iwmap header */
  token = Com_Parse(parsePtr);
  if ( strcmp(token, "iwmap") )
    Error("'%s' is missing 'iwmap' version specification\n", vehicleName);
  token = Com_Parse(parsePtr);
  if ( atoi(token) != IWMAP_VERSION )
    Error("'%s' is version '%s'; should be version '%i'\n", vehicleName, token, IWMAP_VERSION);

  /* parse opening brace */
  token = Com_Parse(parsePtr);
  if ( !*token )
    return 0;
  if ( strcmp(token, "{") )
    Error("ParseVehicleCollMap: { not found, found %s on line %d", token, Com_GetCurrentParseLine());

  if ( num_entities == MAX_MAP_ENTITIES )
    Error("num_entities == MAX_MAP_ENTITIES");

  entitySourceBrushes = 0;
  mapent = &entities[num_entities];
  memset(mapent, 0, sizeof(entity_t));
  ++map_entity_num;
  ++num_entities;

  /* identity transform: origin(0,0,0) + identity 3x3 rotation */
  identity.origin[0] = 0.0f;
  identity.origin[1] = 0.0f;
  identity.origin[2] = 0.0f;
  identity.axis[0][0] = 1.0f;
  identity.axis[0][1] = 0.0f;
  identity.axis[0][2] = 0.0f;
  identity.axis[1][0] = 0.0f;
  identity.axis[1][1] = 1.0f;
  identity.axis[1][2] = 0.0f;
  identity.axis[2][0] = 0.0f;
  identity.axis[2][1] = 0.0f;
  identity.axis[2][2] = 1.0f;

  /* parse brushes */
  while ( 1 )
  {
    token = Com_Parse(parsePtr);
    if ( !*token )
      Error("ParseVehicleCollMap: EOF without closing brace");
    if ( !strcmp(token, "}") )
      break;

    if ( !strcmp(token, "{") )
    {
      sub = Com_Parse(parsePtr);
      if ( !*sub )
        break;
      if ( !strcmp(sub, "curve") )
      {
        Error("cannot have curves in collision maps");
        ++entitySourceBrushes;
      }
      else
      {
        if ( !strcmp(sub, "mesh") )
          Error("cannot have patch terrain in collision maps");
        else
        {
          Com_UngetToken();
          ParseBrush(parsePtr, &identity, vehicleName, DEFAULT_MODEL_SCALE);
        }
        ++entitySourceBrushes;
      }
    }
    else
    {
      ParseEpair(token, parsePtr);
    }
  }

  SetKeyValue(&entities[num_entities - 1], "targetname", vehicleName);
  SetKeyValue(&entities[num_entities - 1], "classname", "script_vehicle_collmap");
  return 1;
}


/*
================
ProcessScriptVehicles

Loads collision maps for script_vehicle entities not already
provided by script_vehicle_collmap.
================
*/
void ProcessScriptVehicles()
{
  entity_t *ent;
  const char *model;
  void *fileData;
  const char *parsePtr;
  char collmapPath[MAX_OS_PATH], baseName[MAX_OS_PATH];
  int i, j;

  for ( i = 1; i < num_entities; i++ )
  {
    ent = &entities[i];
    if ( I_stricmp("script_vehicle", ValueForKey(ent, "classname")) )
      continue;

    model = ValueForKey(ent, "model");
    if ( !*model )
      continue;

    /* build collision map path */
    ExtractFileName(model, baseName);
    sprintf(collmapPath, "%s%s.map", ExpandPath("collmaps/"), baseName);

    /* check if a script_vehicle_collmap already provides collision */
    for ( j = 0; j < num_entities; j++ )
    {
      if ( i == j )
        continue;
      if ( !I_stricmp("script_vehicle_collmap", ValueForKey(&entities[j], "classname"))
        && !I_stricmp(model, ValueForKey(&entities[j], "targetname")) )
        break;
    }

    /* no existing collmap — load from file */
    if ( j == num_entities )
    {
      if ( LoadFile(collmapPath, &fileData) < 0 )
      {
        _printf("WARNING: No collision map file for script_vehicle \"%s\"\n", baseName);
      }
      else
      {
        Map_BeginParseSession(collmapPath);
        parsePtr = fileData;
        ParseVehicleCollMap(&parsePtr, model);
        Map_EndParseSession();
      }
    }
  }
}


/*
================
TestExpandBrushes

Expands brushes and writes expanded.map for testing.
================
*/
void TestExpandBrushes(void)
{
  bspbrush_t *src, *copy, *outList;
  plane_t *pl;
  float horzExpand, vertExpand, dist;
  int i;

  /* set expansion amounts based on test mode */
  if ( testExpand == 1 )
  {
    horzExpand = PLAYER_CAPSULE_RADIUS;
    vertExpand = PLAYER_CAPSULE_HALFHEIGHT;
  }
  else
  {
#line 1688
    AssertVar( testExpand == TEST_EXPAND_POINT, testExpand, "%i" );
    horzExpand = 0.0f;
    vertExpand = 0.0f;
  }

  /* copy all worldspawn brushes with expanded planes */
  outList = NULL;
  for ( src = entities[0].brushes; src; src = src->next )
  {
    copy = CopyCollisionBrush(src);
    copy->next = outList;
    outList = copy;

    /* expand each side's plane by capsule dimensions */
    for ( i = 0; i < copy->sideCount; i++ )
    {
      pl = &mapplanes[copy->sides[i].planenum];
      dist = fabs(vertExpand * pl->normal[2]) + pl->dist + horzExpand;
      copy->sides[i].planenum = FindFloatPlane(pl->normal, dist);
    }
  }

  WriteBspBrushMap("expanded.map", outList);
  Error("can't proceed after writing expanded.map");
}


/*
================
ParseMapFile

Parses the map file content, calling ParseMapEntity for each entity.
Expects "iwmap 4" header followed by entity blocks.
================
*/
void ParseMapFile(char *filename, char *filenameCopy, char *fileData, const orientation_t *orient, float brushScale, int parentPrefab)
{
  char *token, *parsePtr;
  int savedEntityCount;

  parsePtr = fileData;

  /* validate iwmap header */
  token = Com_Parse(&parsePtr);
  if ( strcmp(token, "iwmap") )
    Error("'%s' is missing 'iwmap' version specification\n", filename);
  token = Com_Parse(&parsePtr);
  if ( atoi(token) != IWMAP_VERSION )
    Error("'%s' is version '%s'; should be version '%i'\n", filename, token, IWMAP_VERSION);

  /* save and reset entity counter for nested prefab parsing */
  savedEntityCount = map_entity_num;
  map_entity_num = 0;

  /* parse entities until EOF */
  while ( ParseMapEntity(&parsePtr, orient, brushScale, filenameCopy, parentPrefab) )
    ;

  map_entity_num = savedEntityCount;
}


/*
================
LoadMapFile

Loads and parses a .map file, creating entities and brushes.
================
*/
void LoadMapFile(char *filename)
{
  bspbrush_t *b;
  char *filenameCopy;
  void *fileData;
  orientation_t identity;
  int brushCount;

  qprintf("--- LoadMapFile ---\n");
  _printf("Loading map file %s\n", filename);
  if ( LoadFile(filename, &fileData) < 0 )
    Error("file '%s' not found\n", filename);

  /* initialize parsing state */
  Map_BeginParseSession(filename);
  num_entities = 0;
  numMapDrawSurfs = 0;
  c_detail = 0;

  /* allocate the shared build brush */
  buildBrush = AllocBrush(MAX_BUILD_SIDES);

  /* identity transform: origin(0,0,0) + identity 3x3 rotation */
  identity.origin[0] = 0.0f;
  identity.origin[1] = 0.0f;
  identity.origin[2] = 0.0f;
  identity.axis[0][0] = 1.0f;
  identity.axis[0][1] = 0.0f;
  identity.axis[0][2] = 0.0f;
  identity.axis[1][0] = 0.0f;
  identity.axis[1][1] = 1.0f;
  identity.axis[1][2] = 0.0f;
  identity.axis[2][0] = 0.0f;
  identity.axis[2][1] = 0.0f;
  identity.axis[2][2] = 1.0f;

  /* parse the map file */
  ParseMapFile(filename, strdup(filename), fileData, &identity, 1.0f, NO_PARENT_PREFAB);

  /* process misc_model and script_vehicle entities */
  ProcessMiscModels();
  ProcessScriptVehicles();

  /* calculate world bounds from all brushes */
  ClearBounds(map_mins, map_maxs);
  for ( b = entities[0].brushes; b; b = b->next )
  {
    AddPointToBounds(b->mins, map_mins, map_maxs);
    AddPointToBounds(b->maxs, map_mins, map_maxs);
  }

  /* print summary statistics */
  brushCount = CountBrushList(entities[0].brushes);
  qprintf("%5i total world brushes\n", brushCount);
  qprintf("%5i detail brushes\n", c_detail);
  qprintf("%5i patches\n", c_patches);
  qprintf("%5i boxbevels\n", c_boxbevels);
  qprintf("%5i edgebevels\n", c_edgebevels);
  qprintf("%5i entities\n", num_entities);
  qprintf("%5i planes\n", nummapplanes);
  qprintf("%5i areaportals\n", c_areaportals);
  qprintf(
    "size: %5.0f,%5.0f,%5.0f to %5.0f,%5.0f,%5.0f\n",
    map_mins[0],
    map_mins[1],
    map_mins[2],
    map_maxs[0],
    map_maxs[1],
    map_maxs[2]);

  Map_EndParseSession();
}


void SnapPlane(float *normal, float *dist)
{
  SnapVector(normal);
  if ( fabs(*dist - Q_round(*dist)) < PLANESIDE_EPSILON )
    *dist = (float)Q_round(*dist);
}

