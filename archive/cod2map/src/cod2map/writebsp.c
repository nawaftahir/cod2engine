/*
writebsp.c — BSP file writing and emission

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"

void EmitLeaf(node_t *node);
void EmitBrushes(bspbrush_t *brushes);


void SetModelNumbers(void);

void ProcessCoronaLights(void);

int BeginBSPFile(void);


int BeginModel(void);

void Vec3Mid(const vec3_t a, const vec3_t b, vec3_t out);

void EmitPlanes(void);


void EndBSPFile(void);

void EndModel(node_t *headnode);


/*
================
EmitMaterial

Emits a BSP material/shader entry. Searches existing materials for a match
by name and surface flags; if not found, adds a new entry to the material table.
================
*/
int EmitMaterial(const char *materialName, int surfaceFlags)
{
  int i;

  if ( !materialName )
    materialName = "noshader";

  /* search for existing material with matching name and flags */
  for ( i = 0; i < numShaders; i++ )
  {
    if ( !I_stricmp(materialName, dshaders[i].material) && surfaceFlags == dshaders[i].contentFlags )
      return i;
  }

  /* not found - add new material entry */
  if ( i == MAX_MAP_MATERIALS )
    Error("MAX_MAP_MATERIALS");
  ++numShaders;
  strcpy(dshaders[i].material, materialName);
  strlwr(dshaders[i].material);
  dshaders[i].surfaceFlags = LoadMaterial(materialName)->surfaceFlags;
  dshaders[i].contentFlags = surfaceFlags;
  return i;
}


/*
================
RemapNodePlanes

Remaps BSP node plane indices through the planeMap lookup table.
After unused planes are stripped, node plane numbers must be updated
to reference the new compacted plane array.
================
*/
void EmitPlanes(void)
{
  int *planeMap;
  plane_t *mp;
  dplane_t *dp;
  int i;

  planeMap = malloc(sizeof(int) * nummapplanes);
  mp = mapplanes;

  for ( i = 0; i < nummapplanes; i++, mp++ )
  {
    if ( !mapplanes[i].flags )
    {
      planeMap[i] = -1;
    }
    else
    {
      planeMap[i] = numplanes;
      dp = &dplanes[numplanes];
      VectorCopy(mp->normal, dp->normal);
      dp->dist = mp->dist;
      numplanes++;
    }
  }

  RemapNodePlanes(planeMap);
  RemapBrushSidePlanes(planeMap);
  RemapPortalPlanes(planeMap);
  RemapOccluderPlanes(planeMap);
  free(planeMap);
}


/*
================
EmitCollisionAABBs_r
================
*/
int EmitCollisionAABBs_r( CmCollideBox_t *nodeList )
{
  CmCollideBox_t *node;
  DiskCollAabbTree *aabb, *firstAabb;
  int count;

  node = nodeList;
  firstAabb = &collisionAabbs[collisionAabbCount];
  count = 0;

  /* first pass: emit AABB records for all nodes in the linked list */
  for ( ; node; node = node->next, count++ )
  {
    if ( collisionAabbCount == MAX_MAP_COLLISION_AABBS )
      Error( "MAX_MAP_COLLISIONAABBS (%i) exceeded", MAX_MAP_COLLISION_AABBS );

    aabb = &collisionAabbs[collisionAabbCount];

    /* center = (mins + maxs) * 0.5, halfSize = maxs - center */
    aabb->origin[0] = (node->mins[0] + node->maxs[0]) * 0.5f;
    aabb->origin[1] = (node->mins[1] + node->maxs[1]) * 0.5f;
    aabb->origin[2] = (node->mins[2] + node->maxs[2]) * 0.5f;
    VectorSubtract(node->maxs, aabb->origin, aabb->halfSize);

    collisionAabbCount++;
  }

  /* second pass: fill in child links for each AABB */
  aabb = firstAabb;
  for ( ; nodeList; nodeList = nodeList->next, aabb++ )
  {
    if ( nodeList->child )
    {
      /* internal node: recurse into children */
      aabb->u.firstChildIndex = collisionAabbCount;
      aabb->childCount = EmitCollisionAABBs_r( nodeList->child );
      aabb->materialIndex = collisionAabbs[aabb->u.firstChildIndex].materialIndex;
    }
    else
    {
      /* leaf node: reference brush partition and material */
      mapDrawSurface_t *ds;
      aabb->u.partitionIndex = nodeList->partition->emitIndex;
      aabb->childCount = 0;
      ds = nodeList->partition->triArray->ds;
      aabb->materialIndex = EmitMaterial( ds->mtlTex->name, ds->surfaceFlags );
    }
  }

  return count;
}


/*
================
EmitLeaf
================
*/
void EmitLeaf( node_t *node )
{
  DiskLeaf *leaf_p;
  bspbrush_t *b;

  if ( numleafs >= MAX_MAP_LEAFS )
    Error( "MAX_MAP_LEAFS" );

  leaf_p = &dleafs[numleafs];
  numleafs++;
  leaf_p->cluster = node->cluster;
  leaf_p->area = node->area;
  leaf_p->cellNum = node->cellnum;
  leaf_p->firstLeafBrush = numleafbrushes;

  /* emit leaf brushes — skip detail brushes */
  for ( b = node->brushlist; b; b = b->next )
  {
    if ( b->detail || b->original->detail )
      continue;
    if ( numleafbrushes >= MAX_MAP_LEAFBRUSHES )
      Error( "MAX_MAP_LEAFBRUSHES" );
    dleafbrushes[numleafbrushes++] = b->original->bspBrushIdx;
  }
  leaf_p->numLeafBrushes = numleafbrushes - leaf_p->firstLeafBrush;

  /* emit collision AABBs for non-opaque leaves */
  if ( node->opaque )
  {
    leaf_p->firstCollAabbIndex = 0;
    leaf_p->collAabbCount = 0;
    return;
  }

  leaf_p->firstCollAabbIndex = collisionAabbCount;
  leaf_p->collAabbCount = EmitCollisionAABBs_r( (CmCollideBox_t *)node->collideBoxList );
}


/*
================
EmitDrawNode_r
================
*/
int EmitDrawNode_r( node_t *node )
{
  dnode_t *n;
  int i;

  /* leaf node */
  if ( node->planenum == PLANENUM_LEAF )
  {
    EmitLeaf( node );
    return -numleafs;
  }

  /* emit internal node */
  if ( numnodes == MAX_MAP_NODES )
    Error( "MAX_MAP_NODES" );

  n = &dnodes[numnodes];
  numnodes++;

  /* bounding box — float to int truncation */
  n->mins[0] = (int)node->mins[0];
  n->mins[1] = (int)node->mins[1];
  n->mins[2] = (int)node->mins[2];
  n->maxs[0] = (int)node->maxs[0];
  n->maxs[1] = (int)node->maxs[1];
  n->maxs[2] = (int)node->maxs[2];

  if ( node->planenum & 1 )
    Error( "WriteDrawNodes_r: odd planenum" );
  n->planeNum = node->planenum;
  mapplanes[n->planeNum].flags = 1;

  /* recursively output children */
  for ( i = 0; i < 2; i++ )
  {
    if ( node->children[i]->planenum == PLANENUM_LEAF )
    {
      n->children[i] = -1 - numleafs;
      EmitLeaf( node->children[i] );
    }
    else
    {
      n->children[i] = numnodes;
      EmitDrawNode_r( node->children[i] );
    }
  }

  return n - dnodes;
}


void RemapNodePlanes(int *planeMap)
{
  int i;

  for ( i = 0; i < numnodes; i++ )
  {
    if ( dnodes[i].planeNum < 0 )
      continue;

#line 240
    Assert( dnodes[i].planeNum >= 0 && dnodes[i].planeNum < nummapplanes );
#line 241
    Assert( planeMap[dnodes[i].planeNum] >= 0 && planeMap[dnodes[i].planeNum] < numplanes );
    dnodes[i].planeNum = planeMap[dnodes[i].planeNum];
  }
}


/*
================
SetModelNumbers
================
*/
void SetModelNumbers(void)
{
	int		i;
	int		models;
	char	value[10];

	models = 1;
	for ( i=1 ; i<num_entities ; i++ ) {
		if ( entities[i].brushes || entities[i].patches ) {
			sprintf ( value, "*%i", models );
			models++;
			SetKeyValue (&entities[i], "model", value);
		}
	}

}


/*
================
ProcessCoronaLights

Auto-configure corona light z-cutoff values.

Corona lights are glowing effects around light sources. This function finds
corona entities that don't have zcutoff/zfadeout set, then looks for nearby
misc_model entities (within 8 units) that are hanging lights. If found,
it automatically sets the z-cutoff values for proper rendering.

This prevents coronas from being visible through floors/ceilings by
fading them out when viewed from above/below.
================
*/
void ProcessCoronaLights(void)
{
  int i, j;
  entity_t *ent, *other;
  const char *name;

  for ( i = 1; i < num_entities; i++ )
  {
    j = 1;
    ent = &entities[i];
    name = ValueForKey(ent, "classname");
    if ( I_stricmp(name, "corona") )
      continue;

    name = ValueForKey(ent, "zcutoff");
    if ( name && *name )
      continue;

    /* find nearby misc_model that is a hanging light */
    for ( ; j < num_entities; j++ )
    {
      other = &entities[j];
      name = ValueForKey(other, "classname");
      if ( I_stricmp(name, "misc_model") )
        continue;
      if ( Vec3Distance(ent->origin, other->origin) > 8.0f )
        continue;

      name = ValueForKey(other, "model");
      if ( !I_stricmp(name, "xmodel/hangingutillight")
        || !I_stricmp(name, "xmodel/light_ind_ceiling2on") )
      {
        SetKeyValue(ent, "zcutoff", "-0.15");
        SetKeyValue(ent, "zfadeout", "-0.25");
      }
      break;
    }
  }
}


/*
================
BeginBSPFile

Initialize visibility/BSP counters.
Resets global counters used during BSP generation before processing begins.
Called after map entities are loaded, before BSP tree building.
================
*/
int BeginBSPFile(void)
{
	// these values may actually be initialized
	// if the file existed when loaded, so clear them explicitly
	nummodels = 0;
	numnodes = 0;
	numbrushsides = 0;
	numleafsurfaces = 0;
	numleafbrushes = 0;

	// leave leaf 0 as an error, because leafs are referenced as
	// negative number nodes
	numleafs = 1;
}


/*
================
EndBSPFile
================
*/
void EndBSPFile(void)
{
  char *ext;
  char path[MAX_OS_PATH];

  EmitPlanes();
  UnparseEntities();
  Tris_ReorderDrawVerts();
  ext = GetBSPFileExtension();
  sprintf(path, "%s%s", source, ext);
  _printf("Writing %s\n", path);
#line 361
  Assert( targetPlatform );
  WriteBSPFile(path, targetPlatform->bigEndian);
}


/*
================
RemapBrushSidePlanes

Remaps brush cp plane indices through the planeMap lookup table.
After unused planes are stripped, brush cp plane numbers must be
updated to reference the new compacted plane array.
================
*/
void RemapBrushSidePlanes( int *planeMap )
{
  dbrushside_t *cp;
  int i, j;

#line 380
  Assert( planeMap );

  cp = dbrushsides;

  for ( i = 0; i < numbrushes; i++ )
  {
    /* skip first 6 axial sides (store float dist, not plane index) */
    cp += FIRST_NON_BBOX_SIDE;

    /* remap plane indices for non-axial sides */
    for ( j = FIRST_NON_BBOX_SIDE; j < dbrushes[i].numSides; cp++, j++ )
    {
#line 389
      Assert( cp->u.planeNum >= 0 && cp->u.planeNum < nummapplanes );
#line 390
      Assert( planeMap[cp->u.planeNum] >= 0 && planeMap[cp->u.planeNum] < numplanes );
      cp->u.planeNum = planeMap[cp->u.planeNum];
    }
  }
}


/*
================
EmitBrushes

Writes the brush list to BSP brush and brushside arrays.
For each brush, emits its material, side count, and per-side plane
distances with material indices. Collision sides (first 6) store
axial plane distances; additional sides store plane indices.
================
*/
void EmitBrushes( bspbrush_t *brushes )
{
  bspbrush_t *b;
  dbrush_t *db;
  dbrushside_t *cp;
  plane_t *plane;
  int firstSide, sideIdx, j, axialSign;


  for ( b = brushes; b; b = b->next )
  {
    /* skip detail brushes and brushes whose original is detail */
    if ( b->detail || b->original->detail )
      continue;

#line 416
    Assert( b->collisionSideCount >= 6 );

    if ( numbrushes == MAX_MAP_BRUSHES )
      Error( "MAX_MAP_BRUSHES" );

    b->bspBrushIdx = numbrushes;
    db = &dbrushes[numbrushes];
    numbrushes++;
    db->materialNum = EmitMaterial( b->contentShader, b->contentFlags );
    db->numSides = 0;
    firstSide = numbrushsides;

    for ( j = 0; j < b->collisionSideCount; j++ )
    {
      if ( numbrushsides == MAX_MAP_BRUSHSIDES )
        Error( "MAX_MAP_BRUSHSIDES " );

      cp = &dbrushsides[numbrushsides];
      sideIdx = numbrushsides - firstSide;
      plane = MAP_PLANE(b->collisionSides[j].planenum);
      db->numSides++;
      numbrushsides++;

      if ( sideIdx < FIRST_NON_BBOX_SIDE )
      {
        /* axial side: store the plane distance */
        axialSign = plane->normal[sideIdx >> 1] == (sideIdx & 1) ? 1 : -1;
        Assert( axialSign );
        if ( sideIdx & 1 )
          cp->u.bound = plane->dist;
        else
          cp->u.bound = -plane->dist;
      }
      else
      {
        plane->flags = 1;
        cp->u.planeNum = b->collisionSides[j].planenum;
      }

      cp->materialNum = EmitMaterial( b->collisionSides[j].shaderInfo->name, b->contentFlags );
    }

#line 455
    Assert( db->numSides >= 6 );
  }
}


/*
================
EmitPlanes

Emits used map planes to the BSP plane array, skipping unused planes.
Builds a planeMap lookup table to remap old plane indices to new
compacted indices, then remaps all node, brush side, leaf, and
collision node plane references.
================
*/
void Vec3Mid(const vec3_t a, const vec3_t b, vec3_t out)
{
  out[0] = (a[0] + b[0]) * 0.5f;
  out[1] = (a[1] + b[1]) * 0.5f;
  out[2] = (a[2] + b[2]) * 0.5f;
}


/*
================
BeginModel

Sets up a new BSP brush model. Computes bounding box from entity
brushes and patches, then records the model's first triSoup,
first collision AABB, and first brush indices.
================
*/
int BeginModel(void)
{
  dmodel_t *mod;
  entity_t *ent;
  bspbrush_t *br;
  Patch_t *p;
  int i;
  vec3_t mins, maxs;

  if ( nummodels == MAX_MAP_MODELS )
    Error("MAX_MAP_MODELS");

  mod = &dmodels[nummodels];
  ent = &entities[entity_num];
  ClearBounds(mins, maxs);

  /* bound the brushes */
  for ( br = ent->brushes; br; br = br->next )
  {
    if ( br->sideCount )
    {
      AddPointToBounds(br->mins, mins, maxs);
      AddPointToBounds(br->maxs, mins, maxs);
    }
  }

  /* bound the patches */
  for ( p = ent->patches; p; p = p->next )
  {
    for ( i = 0; i < p->width * p->height; i++ )
      AddPointToBounds(p->vertexData[i].xyz, mins, maxs);
  }

  /* store bounds and offsets into model record */
  VectorCopy(mins, mod->mins);
  VectorCopy(maxs, mod->maxs);
  mod->firstTriangle = numTriangleSurfaces;
  mod->firstSurface = collisionAabbCount;
  mod->firstBrush = numbrushes;
  return numbrushes;
}


/*
================
EndModel
================
*/
void EndModel(node_t *headnode)
{
  dmodel_t *mod;
  DiskLeaf *firstLeaf;

  qprintf("--- EndModel ---\n");

  EmitBrushes(entities[entity_num].brushes);

  firstLeaf = &dleafs[numleafs];
  mod = &dmodels[nummodels];

  EmitDrawNode_r(headnode);

  mod->numTriangles = numTriangleSurfaces - mod->firstTriangle;
  mod->numSurfaces = firstLeaf->collAabbCount;
  mod->numBrushes = numbrushes - mod->firstBrush;
  nummodels++;
}
