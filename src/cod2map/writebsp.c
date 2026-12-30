/*
writebsp.c - BSP file writing and emission

By Rose.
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

int EmitMaterial(const char *materialName, int surfaceFlags) // original name unknown
{
  int i;

  if ( !materialName )
    materialName = "noshader";

  for ( i = 0; i < numShaders; i++ )
  {
    if ( !I_stricmp(materialName, dshaders[i].material) && surfaceFlags == dshaders[i].contentFlags )
      return i;
  }

  if ( i == MAX_MAP_MATERIALS )
    Error("MAX_MAP_MATERIALS");
  ++numShaders;
  strcpy(dshaders[i].material, materialName);
  strlwr(dshaders[i].material);
  dshaders[i].surfaceFlags = LoadMaterial(materialName)->surfaceFlags;
  dshaders[i].contentFlags = surfaceFlags;
  return i;
}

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

int EmitCollisionAABBs_r( CmCollideBox_t *nodeList ) // original name unknown
{
  CmCollideBox_t *node;
  DiskCollAabbTree *aabb, *firstAabb;
  int count;

  node = nodeList;
  firstAabb = &collisionAabbs[collisionAabbCount];
  count = 0;

  for ( ; node; node = node->next, count++ )
  {
    if ( collisionAabbCount == MAX_MAP_COLLISION_AABBS )
      Error( "MAX_MAP_COLLISIONAABBS (%i) exceeded", MAX_MAP_COLLISION_AABBS );

    aabb = &collisionAabbs[collisionAabbCount];

    aabb->origin[0] = (node->mins[0] + node->maxs[0]) * 0.5f;
    aabb->origin[1] = (node->mins[1] + node->maxs[1]) * 0.5f;
    aabb->origin[2] = (node->mins[2] + node->maxs[2]) * 0.5f;
    VectorSubtract(node->maxs, aabb->origin, aabb->halfSize);

    collisionAabbCount++;
  }

  aabb = firstAabb;
  for ( ; nodeList; nodeList = nodeList->next, aabb++ )
  {
    if ( nodeList->child )
    {
      aabb->u.firstChildIndex = collisionAabbCount;
      aabb->childCount = EmitCollisionAABBs_r( nodeList->child );
      aabb->materialIndex = collisionAabbs[aabb->u.firstChildIndex].materialIndex;
    }
    else
    {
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

  for ( b = node->brushlist; b; b = b->next )
  {
    if ( b->detail || b->original->detail )
      continue;
    if ( numleafbrushes >= MAX_MAP_LEAFBRUSHES )
      Error( "MAX_MAP_LEAFBRUSHES" );
    dleafbrushes[numleafbrushes++] = b->original->bspBrushIdx;
  }
  leaf_p->numLeafBrushes = numleafbrushes - leaf_p->firstLeafBrush;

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

  if ( node->planenum == PLANENUM_LEAF )
  {
    EmitLeaf( node );
    return -numleafs;
  }

  if ( numnodes == MAX_MAP_NODES )
    Error( "MAX_MAP_NODES" );

  n = &dnodes[numnodes];
  numnodes++;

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


void RemapNodePlanes(int *planeMap) // original name unknown
{
  int i;

  for ( i = 0; i < numnodes; i++ )
  {
    if ( dnodes[i].planeNum < 0 )
      continue;

#line 240
    Assert( dnodes[i].planeNum >= 0 && dnodes[i].planeNum < nummapplanes );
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

void ProcessCoronaLights(void) // original name unknown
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

void RemapBrushSidePlanes( int *planeMap ) // original name unknown
{
  dbrushside_t *cp;
  int i, j;

#line 380
  Assert( planeMap );

  cp = dbrushsides;

  for ( i = 0; i < numbrushes; i++ )
  {
    cp += FIRST_NON_BBOX_SIDE;

    for ( j = FIRST_NON_BBOX_SIDE; j < dbrushes[i].numSides; cp++, j++ )
    {
#line 389
      Assert( cp->u.planeNum >= 0 && cp->u.planeNum < nummapplanes );
      Assert( planeMap[cp->u.planeNum] >= 0 && planeMap[cp->u.planeNum] < numplanes );
      cp->u.planeNum = planeMap[cp->u.planeNum];
    }
  }
}

void EmitBrushes( bspbrush_t *brushes )
{
  bspbrush_t *b;
  dbrush_t *db;
  dbrushside_t *cp;
  plane_t *plane;
  int firstSide, sideIdx, j, axialSign;


  for ( b = brushes; b; b = b->next )
  {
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

void Vec3Mid(const vec3_t a, const vec3_t b, vec3_t out) // original name unknown
{
  out[0] = (a[0] + b[0]) * 0.5f;
  out[1] = (a[1] + b[1]) * 0.5f;
  out[2] = (a[2] + b[2]) * 0.5f;
}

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

  for ( p = ent->patches; p; p = p->next )
  {
    for ( i = 0; i < p->width * p->height; i++ )
      AddPointToBounds(p->vertexData[i].xyz, mins, maxs);
  }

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
