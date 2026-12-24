/*
tris_tjunc.c — T-junction fixing

Reconstructed from cod2map.exe by Rose.

Detects and fixes T-junctions in triangle winding edges. When a vertex
from one triangle lies on another triangle's edge, the edge must be split
to prevent rendering cracks. Uses spatial hashing for edge line lookup
and a sorted point list per edge line for insertion order.
*/

/* functions made static / reshaped here: keep the header prototypes out of the way */
#include "cod2map.h"
#include "tris.h"


extern "C" {


/* 0x13d413d8..0x14bb170c; name and count fields from the retail assert text */
static struct
{
  edgeLine_t  lines[MAX_TJUNC_EDGE_LINES];
  void            *spatialHash[TJUNC_SPATIAL_HASH_SLOTS];
  edgePoint_t     points[MAX_TJUNC_POINTS];
  int              auxElemSize;
  void            *auxBuffer;
  edgeLine_t *nodeHash[TJUNC_HASH_TABLE_SIZE];
  char             createNonAxial;
  int              lineCount;
  int              pointCount;
  float            mins[3];
  float            maxs[3];
  float            snapTolSq;
  float            hashTolSq;
} tjuncGlob;


int TjuncReset(void);
static void TJuncResetPoints(void);
static edgeLine_t *TjuncClampNode(int face, int s, int t);


static void TJunc_MergePoint(float *v, int flags, edgeLine_t *el, edgePoint_t *pt);


static void TJunc_InsertPoint(float *vertex, const void *auxData, float intercept, int flags, edgeLine_t *edgeLine);


static void TJunc_ClearHashes(void)
{
  if ( tjuncGlob.createNonAxial )
    memset(&tjuncGlob.spatialHash, 0, sizeof(tjuncGlob.spatialHash));
  memset(&tjuncGlob.nodeHash, 0, sizeof(tjuncGlob.nodeHash));
}


/*
================
TjuncReset

Resets T-junction globals: point count, edge lines, hash table
================
*/
int TjuncReset(void)
{
  tjuncGlob.lineCount = 0;
  tjuncGlob.pointCount = 0;
  TJunc_ClearHashes();
  return 0;
}


static void TJuncResetPoints(void)
{
  int i;

  for ( i = 0; i < tjuncGlob.lineCount; i++ )
  {
    tjuncGlob.lines[i].sentinel.next = &tjuncGlob.lines[i].sentinel;
    tjuncGlob.lines[i].sentinel.prev = &tjuncGlob.lines[i].sentinel;
  }
  tjuncGlob.pointCount = 0;
}


static void TJunc_MergePoint(float *v, int flags, edgeLine_t *el, edgePoint_t *pt)
{
  float existing[2], candidate[2];

  pt->flags |= flags;

  existing[0] = Vec3Dot(pt->pos, el->normalA) - el->distA;
  existing[1] = Vec3Dot(pt->pos, el->normalB) - el->distB;
  candidate[0] = Vec3Dot(el->normalA, v) - el->distA;
  candidate[1] = Vec3Dot(el->normalB, v) - el->distB;

  if ( Vec2Multiply(existing) > Vec2Multiply(candidate) )
    VectorCopy(v, pt->pos);
}


static void TJunc_InsertPoint(float *vertex, const void *auxData, float intercept, int flags, edgeLine_t *edgeLine)
{
  edgePoint_t *newPt, *scan;
  float diff;

  if ( tjuncGlob.pointCount == MAX_TJUNC_POINTS )
    Error("MAX_TJUNC_POINTS");

  newPt = &tjuncGlob.points[tjuncGlob.pointCount];
  newPt->intercept = intercept;
  VectorCopy(vertex, newPt->pos);
  newPt->auxData = NULL;
  newPt->flags = flags;

  for ( scan = edgeLine->sentinel.next; scan != &edgeLine->sentinel; scan = scan->next )
  {
    diff = scan->intercept - newPt->intercept;
    if ( diff * diff < edgeLine->tolerance )
    {
      if ( !tjuncGlob.auxElemSize || !memcmp(auxData, scan->auxData, tjuncGlob.auxElemSize) )
      {
        TJunc_MergePoint(vertex, flags, edgeLine, scan);
        return;
      }
    }
    if ( newPt->intercept < scan->intercept )
      break;
  }

  if ( tjuncGlob.auxElemSize )
  {
    newPt->auxData = (char *)tjuncGlob.auxBuffer + tjuncGlob.auxElemSize * tjuncGlob.pointCount;
    memcpy(newPt->auxData, auxData, tjuncGlob.auxElemSize);
  }
  tjuncGlob.pointCount++;

  newPt->prev = scan->prev;
  newPt->next = scan;
  scan->prev->next = newPt;
  scan->prev = newPt;
}


static void TJunc_ClassifyAndInsertEdge(float *vertA, float *vertB, edgeLine_t *el, const void *auxDataA, const void *auxDataB, float tolerance)
{
  float dot[2], delta;
  int dirFlags;

  dot[0] = Vec3Dot(el->edgeDir, vertA);
  dot[1] = Vec3Dot(el->edgeDir, vertB);
  delta = dot[1] - dot[0];

  if ( delta * delta < tolerance )
    dirFlags = 4;
  else
    dirFlags = delta < 0.0f ? 2 : 1;

  if ( el->tolerance > tolerance )
    el->tolerance = tolerance;
  TJunc_InsertPoint(vertA, auxDataA, dot[0], dirFlags, el);
  TJunc_InsertPoint(vertB, auxDataB, dot[1], dirFlags, el);
}


static float **TJunc_HashLookup(int axis, float *vertex)
{
  int ax0 = (~axis) & 1;
  int ax1 = (~axis) & 2;
  int col, row;

  col = I_ffloor((vertex[ax0] - tjuncGlob.mins[ax0]) / (tjuncGlob.maxs[ax0] - tjuncGlob.mins[ax0] + 1.0f) * 128.0f);
  if ( col < 0 ) col = 0; else if ( col > 127 ) col = 127;

  row = I_ffloor((vertex[ax1] - tjuncGlob.mins[ax1]) / (tjuncGlob.maxs[ax1] - tjuncGlob.mins[ax1] + 1.0f) * 128.0f);
  if ( row < 0 ) row = 0; else if ( row > 127 ) row = 127;

  return (float **)&tjuncGlob.spatialHash[col + 128 * (row + 128 * axis)];
}


static int TJunc_DirectionToHashKey(float *direction, int *outAxis, int *outS, int *outT)
{
  int result;
  float normCoordT;
  float normCoordS;
  int idx1;
  int idx2;

  result = Vec3MajorAxis(direction);
  idx1 = (~result) & 1;
  normCoordS = (direction[idx1] / direction[result] + 1.0f) * TJUNC_COORD_SCALE;
  *outS = I_ffloor(normCoordS);

  idx2 = (~result) & 2;
  normCoordT = (direction[idx2] / direction[result] + 1.0f) * TJUNC_COORD_SCALE;
  *outT = I_ffloor(normCoordT);
  *outAxis = result;

  return result;
}


void TJunc_AddEdgeLine(float *vertA, float *vertB, const void *auxDataA, const void *auxDataB, int hashAxis, float tolerance)
{
  edgeLine_t *el;
  vec3_t edgeDir;
  int hashT, hashS, hashAxisOut, hashIdx;

  if ( tjuncGlob.lineCount == MAX_TJUNC_EDGE_LINES )
    Error("MAX_EDGE_LINES");

  el = &tjuncGlob.lines[tjuncGlob.lineCount];
  VectorSubtract(vertB, vertA, edgeDir);
  if ( Vec3NormalizeTo(edgeDir, el->edgeDir) == 0.0f )
    return;

  VectorCopy(vertA, el->startVert);
  MakeNormalVectors(el->edgeDir, el->normalA, el->normalB);
  el->distA = Vec3Dot(el->normalA, vertA);
  el->distB = Vec3Dot(vertA, el->normalB);
  el->sentinel.prev = &el->sentinel;
  el->tolerance = tolerance;
  el->sentinel.next = &el->sentinel;

  TJunc_DirectionToHashKey(edgeDir, &hashAxisOut, &hashS, &hashT);
  hashS >>= 1;
  hashT >>= 1;
  hashIdx = hashS + 8 * (hashT + 8 * hashAxisOut);
  el->hashNext = tjuncGlob.nodeHash[hashIdx];
  tjuncGlob.nodeHash[hashIdx] = el;

  TJunc_ClassifyAndInsertEdge(vertA, vertB, el, auxDataA, auxDataB, tolerance);
  tjuncGlob.lineCount++;

  if ( hashAxis >= 0 )
  {
    float **bucket = TJunc_HashLookup(hashAxis, vertA);
    el->hashNext2 = (edgeLine_t *)*bucket;
    *bucket = (float *)el;
  }
}


/* Cube-face bucket lookup: s or t out of range wraps onto the adjacent face. */
static edgeLine_t *TjuncClampNode(int face, int s, int t)
{
  #define GRID_MAX 7
  #define GRID_SIZE 8

  while ( 1 )
  {
    if ( s == -1 )
    {
      if ( face == 0 )      { t = GRID_MAX - t; s = 0; face = 1; }
      else if ( face == 1 ) { t = GRID_MAX - t; s = 0; face = 0; }
      else                  { s = GRID_MAX - t; face = 1; t = 0; }
    }
    else if ( s == GRID_SIZE )
    {
      if ( face == 0 )      { s = GRID_MAX; face = 1; }
      else if ( face == 1 ) { s = GRID_MAX; face = 0; }
      else                  { s = t; face = 1; t = GRID_MAX; }
    }
    else if ( t == -1 )
    {
      if ( face == 0 )      { t = 0; s = GRID_MAX - s; face = 2; }
      else if ( face == 1 ) { t = GRID_MAX - s; s = 0; face = 2; }
      else                  { t = 0; s = GRID_MAX - s; face = 0; }
    }
    else if ( t == GRID_SIZE )
    {
      if ( face == 0 )      { t = GRID_MAX; face = 2; }
      else if ( face == 1 ) { t = s; s = GRID_MAX; face = 2; }
      else                  { t = GRID_MAX; face = 0; }
    }
    else
    {
      break;
    }
  }
#line 373
  AssertVar( face >= 0 && face < 3, face, "%i" );
#line 374
  AssertVar( s >= 0 && s < 8, s, "%i" );
#line 375
  AssertVar( t >= 0 && t < 8, t, "%i" );
  return tjuncGlob.nodeHash[GRID_SIZE * GRID_SIZE * face + GRID_SIZE * t + s];
  #undef GRID_MAX
  #undef GRID_SIZE
}


/* worst of the four squared distances, early out above best */
static float TJunc_DistToEdgeLine(edgeLine_t *el, float *v0, float *v1, float best)
{
  float dist[4];
  float d;
  float worst;

  d = Vec3Dot(el->normalA, v0) - el->distA;
  dist[0] = d * d;
  if ( dist[0] > best )
    return dist[0];

  d = Vec3Dot(el->normalB, v0) - el->distB;
  dist[1] = d * d;
  if ( dist[1] > best )
    return dist[1];

  d = Vec3Dot(v1, el->normalA) - el->distA;
  dist[2] = d * d;
  if ( dist[2] > best )
    return dist[2];

  d = Vec3Dot(el->normalB, v1) - el->distB;
  dist[3] = d * d;
  if ( dist[3] > best )
    return dist[3];

  worst = dist[0];
  if ( worst < dist[1] ) worst = dist[1];
  if ( worst < dist[2] ) worst = dist[2];
  if ( worst < dist[3] ) worst = dist[3];
  return worst;
}


static float TJunc_FindBestInBucket(float *v0, float *v1, int face, int s, int t, float epsilon, edgeLine_t **best)
{
  edgeLine_t *line;
  float error;

  for ( line = TjuncClampNode(face, s, t); line; line = line->hashNext )
  {
    error = TJunc_DistToEdgeLine(line, v0, v1, epsilon);
    if ( epsilon > error )
    {
      *best = line;
      epsilon = error;
    }
  }
  return epsilon;
}


static edgeLine_t *TJunc_FindEdgeLineByHash(float *v0, float *v1, float *direction, float epsilon)
{
  edgeLine_t *best;
  int face, s, t, ds, dt;

  TJunc_DirectionToHashKey(direction, &face, &s, &t);
  s = (s + 1) >> 1;
  t = (t + 1) >> 1;
  best = NULL;

  for ( dt = -1; dt != 1; dt++ )
  {
    for ( ds = -1; ds != 1; ds++ )
      epsilon = TJunc_FindBestInBucket(v0, v1, face, s + ds, t + dt, epsilon, &best);
  }
  return best;
}


static edgeLine_t *TJunc_FindEdgeLineBrute(float *v0, float *v1, float epsilon)
{
  edgeLine_t *best;
  float error;
  int i;

  best = NULL;
  for ( i = 0; i < tjuncGlob.lineCount; i++ )
  {
    error = TJunc_DistToEdgeLine(&tjuncGlob.lines[i], v0, v1, epsilon);
    if ( epsilon > error )
    {
      best = &tjuncGlob.lines[i];
      epsilon = error;
    }
  }
  return best;
}


static edgeLine_t *TJunc_FindMatchingEdgeLine(float *v0, float *v1, float *direction, float epsilon)
{
  if ( Vec3Dot(direction, direction) > tjuncGlob.hashTolSq )
    return TJunc_FindEdgeLineByHash(v0, v1, direction, epsilon);
  return TJunc_FindEdgeLineBrute(v0, v1, epsilon);
}


static edgeLine_t *TJunc_FindEdgeLineByIndex(float *v0, float *v1, int hashAxis, float epsilon)
{
  edgeLine_t *best;
  edgeLine_t **bucket;
  edgeLine_t *line;
  float error;

  best = NULL;
  bucket = (edgeLine_t **)TJunc_HashLookup(hashAxis, v0);
  for ( line = *bucket; line; line = line->hashNext2 )
  {
    error = TJunc_DistToEdgeLine(line, v0, v1, epsilon);
    if ( epsilon > error )
    {
      best = line;
      epsilon = error;
    }
  }
  return best;
}


static edgeLine_t *TJunc_FindEdge(float *v0, float *v1, int hashAxis, float *epsilonSq)
{
  vec3_t dir;
  float lengthSq, epsilon;

  VectorSubtract(v0, v1, dir);
  lengthSq = Vec3Dot(dir, dir);

  epsilon = tjuncGlob.snapTolSq;
  if ( tjuncGlob.snapTolSq > lengthSq * 0.25f )
    epsilon = lengthSq * 0.25f;

#line 495
  Assert( epsilonSq );
  *epsilonSq = epsilon;

  if ( hashAxis < 0 )
    return TJunc_FindMatchingEdgeLine(v0, v1, dir, epsilon);
  return TJunc_FindEdgeLineByIndex(v0, v1, hashAxis, epsilon);
}


static int TJunc_ClassifyEdgeAxis(float *v0, float *v1)
{
  vec3_t dir;
  float threshold;
  int flags;

  if ( !tjuncGlob.createNonAxial )
    return -1;

  VectorSubtract(v0, v1, dir);
  threshold = tjuncGlob.snapTolSq * 0.25f;

  flags = (dir[0] * dir[0] > threshold) ? 1 : 0;
  flags |= (dir[1] * dir[1] > threshold) ? 2 : 0;
  flags |= (dir[2] * dir[2] > threshold) ? 4 : 0;

  switch ( flags )
  {
    case 1: return 0;
    case 2: return 1;
    case 4: return 2;
    default: return -1;
  }
}


static void TJunc_AddEdge(float *v0, float *v1, const void *auxDataA, const void *auxDataB)
{
  edgeLine_t *line;
  float epsilon;
  int axis;

  axis = TJunc_ClassifyEdgeAxis(v0, v1);
  line = TJunc_FindEdge(v0, v1, axis, &epsilon);
  if ( !line )
    TJunc_AddEdgeLine(v0, v1, auxDataA, auxDataB, axis, epsilon);
  else
    TJunc_ClassifyAndInsertEdge(v0, v1, line, auxDataA, auxDataB, epsilon);
}


static void TJunc_ProcessWinding(WindingAuxPair_t *verts)
{
  winding_t *w;
  char *curAux, *prevAux;
  int i, prev;

#line 556
  Assert( verts );
#line 557
  Assert( verts->w );
#line 558
  Assert( verts->auxData || tjuncGlob.auxElemSize == 0 );

  w = verts->w;
  curAux = (char *)verts->auxData;
  prev = w->numpoints - 1;
  prevAux = (char *)verts->auxData + (w->numpoints - 1) * tjuncGlob.auxElemSize;
  for ( i = 0; i < w->numpoints; i++ )
  {
    TJunc_AddEdge(w->p[prev], w->p[i], prevAux, curAux);
    prevAux = curAux;
    curAux += tjuncGlob.auxElemSize;
    prev = i;
  }
}


void TJunc_ProcessSurface(TriSurf_t *surf)
{
  int i;

#line 576
  AssertMsg( surf->auxElemSize == tjuncGlob.auxElemSize || tjuncGlob.auxElemSize == 0, va("%i %i", surf->auxElemSize, tjuncGlob.auxElemSize) );

  TJunc_ProcessWinding((WindingAuxPair_t *)&surf->verts.w);
  for ( i = 0; i < surf->holeCount; i++ )
    TJunc_ProcessWinding(&surf->holes[i]);
}


static void TJunc_ProcessSurfaceList(TriSurf_t **surfs, int surfCount)
{
  int i;

  for ( i = 0; i < surfCount; i++ )
    TJunc_ProcessSurface(surfs[i]);
}


void FixSurfaceJunctions(WindingAuxPair_t *verts, int auxElemSize, float *surfPlane)
{
  winding_t *winding, *newWinding;
  edgeLine_t *edge;
  edgePoint_t *chainNode, *sentinel;
  float *curVert, *nextVert, *outVert;
  vec3_t outVertBuf[MAX_POINTS_ON_CONCAVE_WINDING];
  void *auxBlock;
  int srcIdx, j, edgeAxis;
  float epsilonOut, snapDist;
  float curIntercept, nextIntercept;
  float planeDist;

  auxBlock = auxElemSize ? operator new(auxElemSize * MAX_POINTS_ON_CONCAVE_WINDING) : NULL;
  winding = verts->w;
  j = 0;

  for ( srcIdx = 0; srcIdx < winding->numpoints; srcIdx++ )
  {
    curVert = winding->p[srcIdx];

    /* copy current vertex to output */
    if ( j == MAX_POINTS_ON_CONCAVE_WINDING )
      Error("MAX_POINTS_ON_CONCAVE_WINDING");
    outVert = outVertBuf[j];
    VectorCopy(curVert, outVert);
    if ( auxElemSize )
      AuxDataCopy(auxElemSize, (char *)verts->auxData, srcIdx, 1, (char *)auxBlock, j);
    j++;

    /* find edge line between this vertex and the next */
    nextVert = winding->p[(srcIdx + 1) % winding->numpoints];
    edgeAxis = TJunc_ClassifyEdgeAxis(curVert, nextVert);
    edge = TJunc_FindEdge(curVert, nextVert, edgeAxis, &epsilonOut);
    if ( !edge )
      continue;

    /* tighten tolerance and compute snap distance */
    if ( edge->tolerance > epsilonOut )
      edge->tolerance = epsilonOut;
    snapDist = (float)sqrt(edge->tolerance);

    /* project both endpoints onto the edge line */
    curIntercept = Vec3Dot(curVert, edge->edgeDir);
    nextIntercept = nextVert[0] * edge->edgeDir[0] + edge->edgeDir[1] * nextVert[1] + edge->edgeDir[2] * nextVert[2];

    /* walk the chain of junction points along this edge */
    chainNode = curIntercept < nextIntercept ? edge->sentinel.next : edge->sentinel.prev;
    sentinel = &edge->sentinel;

    while ( chainNode != sentinel )
    {
      if ( curIntercept < nextIntercept )
      {
        if ( nextIntercept - snapDist < chainNode->intercept )
          break;
      }
      else if ( nextIntercept + snapDist > chainNode->intercept )
        break;

      /* check if junction point is between the two vertices */
      if ( (curIntercept < nextIntercept && curIntercept + snapDist < chainNode->intercept)
        || (curIntercept > nextIntercept && curIntercept - snapDist > chainNode->intercept) )
      {
        /* check if junction point lies on the surface plane */
        planeDist = chainNode->pos[2] * surfPlane[2] + chainNode->pos[1] * surfPlane[1] + surfPlane[0] * chainNode->pos[0] - surfPlane[3];
        if ( planeDist > -snapDist && planeDist < snapDist )
        {
          if ( j == MAX_POINTS_ON_CONCAVE_WINDING )
            Error("MAX_POINTS_ON_CONCAVE_WINDING");
          outVert = outVertBuf[j];
          VectorCopy(chainNode->pos, outVert);
          if ( auxElemSize )
          {
            double frac = (chainNode->intercept - curIntercept) / (nextIntercept - curIntercept);
            g_lerpAuxDataCallback(
                (float *)((char *)verts->auxData + srcIdx * auxElemSize),
                (float *)((char *)verts->auxData + ((srcIdx + 1) % winding->numpoints) * auxElemSize),
                frac,
                (float *)((char *)auxBlock + j * auxElemSize)
            );
          }
          j++;
        }
      }
      chainNode = curIntercept < nextIntercept ? chainNode->next : chainNode->prev;
    }
  }

  /* replace winding if new vertices were added */
#line 689
  Assert( j >= verts->w->numpoints );
  if ( j > verts->w->numpoints )
  {
    FreeWinding(verts->w);
    newWinding = AllocWinding(j);
    verts->w = newWinding;
    newWinding->numpoints = j;
    memcpy(verts->w->p, outVertBuf, sizeof(vec3_t) * verts->w->numpoints);
    if ( auxElemSize )
    {
      operator delete(verts->auxData);
      verts->auxData = operator new(auxElemSize * j);
      memcpy(verts->auxData, auxBlock, auxElemSize * j);
    }
  }

  operator delete(auxBlock);
}


/* calls back with every junction point lying on the edge v0-v1 */
void TJunc_ForEachPointOnEdge(float *v0, float *v1, void (*callback)(float *, void *, int, int))
{
  edgeLine_t *line;
  edgePoint_t *pt;
  float epsilon, epsilonSq, d0, d1, limit;
  int axis;

  axis = TJunc_ClassifyEdgeAxis(v0, v1);
  line = TJunc_FindEdge(v0, v1, axis, &epsilonSq);
  if ( !line )
    return;

  if ( line->tolerance > epsilonSq )
    line->tolerance = epsilonSq;
  epsilon = sqrt(line->tolerance);

  d0 = Vec3Dot(line->edgeDir, v0);
  d1 = Vec3Dot(line->edgeDir, v1);

  if ( d0 < d1 )
  {
    for ( pt = line->sentinel.next; pt != &line->sentinel && pt->intercept <= d1 + epsilon; pt = pt->next )
    {
      if ( d0 - epsilon < pt->intercept )
        callback(pt->pos, pt->auxData, pt->flags, 1);
    }
  }
  else
  {
    for ( pt = line->sentinel.prev; pt != &line->sentinel && pt->intercept >= d1 - epsilon; pt = pt->prev )
    {
      if ( pt->intercept < d0 + epsilon )
        callback(pt->pos, pt->auxData, pt->flags, 2);
    }
  }
}


void TjuncFixSurfaceEdges(TriSurf_t *ts)
{
  int i;

  FixSurfaceJunctions((WindingAuxPair_t *)&ts->verts.w, ts->auxElemSize, ts->props->plane);
  for ( i = 0; i < ts->holeCount; i++ )
    FixSurfaceJunctions(&ts->holes[i], ts->auxElemSize, ts->props->plane);
}


void TjuncFixFaces(intptr_t *surfArray, int surfCount, TriSurf_t *extraSurf)
{
  int i;

#line 767
  Assert( tjuncGlob.lineCount == 0 );
#line 768
  Assert( tjuncGlob.pointCount == 0 );

  if ( extraSurf )
    TJunc_ProcessSurface(extraSurf);
  TJunc_ProcessSurfaceList((TriSurf_t **)surfArray, surfCount);

  TJuncResetPoints();

  if ( extraSurf )
    TJunc_ProcessSurface(extraSurf);
  TJunc_ProcessSurfaceList((TriSurf_t **)surfArray, surfCount);

  for ( i = 0; i < surfCount; i++ )
    TjuncFixSurfaceEdges((TriSurf_t *)surfArray[i]);

  TjuncReset();
}


static void RemoveDegenerateEdges(WindingAuxPair_t *verts, int auxElemSize)
{
  winding_t *w;
  char *auxData;
  int i, next;

#line 800
  Assert( verts );
#line 801
  Assert( verts->w );
#line 802
  Assert( verts->auxData || auxElemSize == 0 );

  w = verts->w;
  auxData = (char *)verts->auxData;
#line 807
  AssertVar( w->numpoints > 0 && w->numpoints < MAX_POINTS_ON_CONCAVE_WINDING, w->numpoints, "%i" );

  i = 0;
  while ( i < w->numpoints )
  {
    next = (i + 1) % w->numpoints;
    if ( Vec3Equal(w->p[i], w->p[next]) )
    {
      if ( next == 0 )
      {
        i--;
      }
      else
      {
        memmove(w->p[i], w->p[next], sizeof(vec3_t) * (w->numpoints - next));
        if ( auxElemSize )
          AuxDataMove(auxElemSize, auxData, i, next - i, w->numpoints - (next - i));
      }
      w->numpoints--;
    }
    else
    {
      i++;
    }
  }
}


void RemoveDegenerateEdgesForFace(TriSurf_t *ts)
{
  int i;

  RemoveDegenerateEdges((WindingAuxPair_t *)&ts->verts.w, ts->auxElemSize);
  for ( i = 0; i < ts->holeCount; i++ )
    RemoveDegenerateEdges(&ts->holes[i], ts->auxElemSize);
}


void TjuncProcessFace(TriSurf_t *surf)
{
  TjuncFixSurfaceEdges(surf);
  RemoveDegenerateEdgesForFace(surf);
}


static void TjuncOctreeProcess(float *boundsMin, float *boundsMax, void (*faceCallback)(TriSurf_t *))
{
  vec3_t mid;
  int limit, count;

  VectorSubtract(boundsMax, boundsMin, mid);
  if ( mid[0] >= 8.0f || mid[1] >= 8.0f || mid[2] >= 8.0f )
    limit = 256;
  else
    limit = 0x7fffffff;

  count = GridTree_CountIntersecting(boundsMin, boundsMax, limit);
  if ( count <= 1 )
    return;

  if ( count > limit )
  {
    vec3_t childMin, childMax;
    int i;

    VectorAdd(boundsMin, boundsMax, mid);
    VectorScale(mid, 0.5f, mid);

    for ( i = 0; i < 8; i++ )
    {
      if ( i & 1 ) { childMin[0] = boundsMin[0]; childMax[0] = mid[0]; }
      else         { childMin[0] = mid[0];       childMax[0] = boundsMax[0]; }
      if ( i & 2 ) { childMin[1] = boundsMin[1]; childMax[1] = mid[1]; }
      else         { childMin[1] = mid[1];       childMax[1] = boundsMax[1]; }
      if ( i & 4 ) { childMin[2] = boundsMin[2]; childMax[2] = mid[2]; }
      else         { childMin[2] = mid[2];       childMax[2] = boundsMax[2]; }
      TjuncOctreeProcess(childMin, childMax, faceCallback);
    }
  }
  else
  {
    GridTree_ForEach(boundsMin, boundsMax, TJunc_ProcessSurface);
    GridTree_ForEach(boundsMin, boundsMax, faceCallback);
    TjuncReset();
  }
}


void TJunc_AddSurfListToGrid(TriSurf_t *surfList)
{
  TriSurf_t *surf;

  for ( surf = surfList; surf; surf = surf->visGroupNext )
    GridTree_Insert(surf);
}


void TJunc_ProcessBrushList(TriSurf_t *brushList)
{
  TriSurf_t *brush;

  for ( brush = brushList; brush; brush = brush->visGroupNext )
  {
    if ( !brush->props->surfFlagBit7 )
      GridTree_Insert(brush);
  }
}


void TJunc_SetBounds(float *boundsMin, float *boundsMax)
{
  VectorCopy(boundsMin, tjuncGlob.mins);
  VectorCopy(boundsMax, tjuncGlob.maxs);
}


void TJunc_SetSnapTolerance(float tolerance)
{
  float big;

  tjuncGlob.snapTolSq = tolerance * tolerance;
  big = tolerance * 23.0f;
  tjuncGlob.hashTolSq = big * big;
}


char TJunc_SetCreateNonAxial( char enabled )
{
  tjuncGlob.createNonAxial = enabled;
  return enabled;
}


void TJunc_Init( int auxElemSize )
{
#line 972
  Assert( tjuncGlob.pointCount == 0 );

  if ( auxElemSize != tjuncGlob.auxElemSize )
  {
    tjuncGlob.auxElemSize = auxElemSize;
    operator delete(tjuncGlob.auxBuffer);

    if ( tjuncGlob.auxElemSize )
      tjuncGlob.auxBuffer = operator new(tjuncGlob.auxElemSize << 16);
    else
      tjuncGlob.auxBuffer = NULL;
  }
}


void TjuncFixAll(float *boundsMin, float *boundsMax)
{
  TjuncOctreeProcess(boundsMin, boundsMax, TjuncProcessFace);
}

} // extern "C"
