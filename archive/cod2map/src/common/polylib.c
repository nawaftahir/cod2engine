/*
polylib.c — Winding and polygon operations

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"
typedef struct {
  int    numpoints;
  double p[4][3];
} double_winding_t;

void pw(winding_t *w);
int        c_active_windings;
int        c_peak_windings;
int        c_removed;
int        c_winding_allocs;
int        c_winding_points;


/* double precision winding (header padded to 8 bytes) */


void *AllocWindingDouble(int numPoints);


void FreeWindingDouble(double_winding_t *w);

void ChopWindingInPlaceDouble(double_winding_t **inout, float *normal, float dist, float epsilon);


void SnapWindingToPlane(winding_t *w, float *normal, float dist);


void SnapWindingToPlaneDouble(double_winding_t *w, float *normal, float dist);


int PointOnLine2D(const float *origin, const float *point, const float *end, float epsilon);

int WindingsEqual(winding_t *w1, winding_t *w2, float *normal, float epsilon);


int AnyPointsInsideWinding(const winding_t *w, const vec3_t normal, float dist, const vec3_t *pts, int pointCount);


/*
================
RemoveDuplicatePoints

Removes consecutive near-duplicate vertices from winding (within epsilon distance).
================
*/


double_winding_t *BaseWindingForPlaneDouble(float *normal, float dist);

winding_t *WindingFromDouble(double_winding_t *in);

void ClipWindingEpsilon( winding_t *inWinding, float *planeNormal, float planeDist, float epsilon, winding_t **outFront, winding_t **outBack, int keepOnPlane);


void pw(winding_t *w)
{
  int i;
  for ( i = 0; i < w->numpoints; i++ )
    printf("(%5.1f, %5.1f, %5.1f)\n", w->p[i][0], w->p[i][1], w->p[i][2]);
}


winding_t *AllocWinding(int points)
{
	winding_t	*w;
	int			s;

	if (numthreads == 1)
	{
		c_winding_allocs++;
		c_winding_points += points;
		c_active_windings++;
		if (c_active_windings > c_peak_windings)
			c_peak_windings = c_active_windings;
	}
	s = sizeof(float)*3*points + sizeof(int);
	w = malloc (s);
	memset (w, 0, s); 
	return w;
}


void *AllocWindingDouble(int numPoints)
{
  int size;
  void *w;

  if ( numthreads == 1 )
  {
    c_winding_allocs++;
    c_winding_points += numPoints;
    c_active_windings++;
    if ( c_active_windings > c_peak_windings )
      c_peak_windings = c_active_windings;
  }

  size = sizeof(double) + sizeof(double) * 3 * numPoints;
  w = malloc(size);
  memset(w, 0, size);
  return w;
}


void FreeWinding(winding_t *w)
{
	if (*(unsigned *)w == 0xdeaddead)
		Error ("FreeWinding: freed a freed winding");
	*(unsigned *)w = 0xdeaddead;

	if (numthreads == 1)
		c_active_windings--;
	free (w);
}


void FreeWindingDouble(double_winding_t *w)
{
  if ( w->numpoints == WINDING_FREED_SENTINEL )
    Error("FreeWinding: freed a freed winding");
  w->numpoints = WINDING_FREED_SENTINEL;

  if ( numthreads == 1 )
    c_active_windings--;

  free(w);
}


/*
================
RemoveColinearPoints

Removes colinear points from winding where adjacent edges have dot > 0.999.
================
*/
int RemoveColinearPoints(winding_t *w)
{
  int i, prevIdx, nextIdx;
  vec3_t edgeNext, edgePrev;
  int keptCount;
  vec3_t tmpPoints[MAX_POINTS_ON_WINDING];

  keptCount = 0;
  for ( i = 0; i < w->numpoints; i++ )
  {
    nextIdx = (i + 1) % w->numpoints;

    {
      const float *vp0 = w->p[i];
      const float *vp1 = w->p[nextIdx];
      VectorSubtract(vp1, vp0, edgeNext);
    }
    prevIdx = (i + w->numpoints - 1) % w->numpoints;
    {
      const float *vp0 = w->p[prevIdx];
      const float *vp1 = w->p[i];
      VectorSubtract(vp1, vp0, edgePrev);
    }
    Vec3Normalize(edgeNext);
    Vec3Normalize(edgePrev);

    /* keep points where edges aren't colinear */
    #define COLINEAR_DOT 0.999
    if ( Vec3Dot(edgePrev, edgeNext) < COLINEAR_DOT )
    {
      {
        const float *vp0 = w->p[i];
        VectorCopy(vp0, tmpPoints[keptCount]);
      }
      keptCount++;
    }
  }

  if ( keptCount != w->numpoints )
  {
    if ( numthreads == 1 )
      c_removed += w->numpoints - keptCount;
    w->numpoints = keptCount;
    memcpy(w->p, tmpPoints, keptCount * sizeof(vec3_t));
  }
  return keptCount;
}


/*
================
WindingPlane

Computes plane equation from winding's first 3 vertices.
================
*/
void WindingPlane(winding_t *w, float *normal, float *dist)
{
  vec3_t edge0, edge1;

  VectorSubtract(w->p[1], w->p[0], edge0);
  VectorSubtract(w->p[2], w->p[0], edge1);
  Vec3Cross(edge1, edge0, normal);
  Vec3Normalize(normal);
  *dist = Vec3Dot(normal, w->p[0]);
}


/*
================
WindingPlaneAverage

Computes polygon normal and dist using Newell's method (sum of cross products).
More robust than WindingPlane for non-planar inputs. Returns 0 if degenerate.
================
*/
int WindingPlaneAverage(int numPoints, float *points, float *normal, float *dist)
{
  vec3_t cross, edge0, edge1;
  vec3_t *p;
  int i;

  p = (vec3_t *)points;
  normal[0] = 0;
  normal[1] = 0;
  normal[2] = 0;

  /* Newell's method: sum cross products of edges from p[0] */
  for ( i = 2; i < numPoints; i++ )
  {
    const float *p0 = p[i - 1];
    const float *p1 = p[i];
    VectorSubtract(p0, p[0], edge0);
    VectorSubtract(p1, p[0], edge1);
    Vec3Cross(edge1, edge0, cross);
    VectorAdd(normal, cross, normal);
  }

  if ( 0.0f == Vec3Normalize(normal) )
    return 0;

  *dist = Vec3Dot(p[0], normal);
  return 1;
}


/*
================
WindingArea

Computes surface area of winding using triangle fan from vertex 0.
================
*/
double WindingArea(winding_t *w)
{
  vec3_t e0, e1, cross;
  float total;
  int i;

  total = 0.0f;
  for ( i = 2; i < w->numpoints; i++ )
  {
    VectorSubtract(w->p[i - 1], w->p[0], e0);
    VectorSubtract(w->p[i], w->p[0], e1);
    Vec3Cross(e0, e1, cross);
    total += (float)VectorLength(cross) * 0.5f;
  }
  return total;
}


/*
================
WindingAreaWithKnownNormal

Computes signed area of winding projected onto a plane normal.
================
*/
float WindingAreaWithKnownNormal(winding_t *w, float *normal)
{
  vec3_t e0, e1, cross;
  float total;
  int i;

  total = 0.0f;
  for ( i = 2; i < w->numpoints; i++ )
  {
    VectorSubtract(w->p[i - 1], w->p[0], e0);
    VectorSubtract(w->p[i], w->p[0], e1);
    Vec3Cross(e1, e0, cross);
    total += cross[2] * normal[2] + cross[1] * normal[1] + cross[0] * normal[0];
  }
  return total * 0.5f;
}


/*
================
WindingBounds

Computes bounding box (mins/maxs) of a winding.
================
*/
void WindingBounds(winding_t *w, float *mins, float *maxs)
{
  int i;
  float *p;

#line 242
  Assert( w );
#line 243
  Assert( w->numpoints > 0 );

  /* seed from first point, expand with remaining */
  VectorCopy(w->p[0], mins);
  VectorCopy(w->p[0], maxs);
  for ( i = 1; i < w->numpoints; i++ )
  {
    p = w->p[i];
    if ( mins[0] > p[0] )
      mins[0] = p[0];
    else if ( maxs[0] < p[0] )
      maxs[0] = p[0];
    if ( mins[1] > p[1] )
      mins[1] = p[1];
    else if ( maxs[1] < p[1] )
      maxs[1] = p[1];
    if ( mins[2] > p[2] )
      mins[2] = p[2];
    else if ( maxs[2] < p[2] )
      maxs[2] = p[2];
  }
}


/*
================
WindingCenter

Computes centroid (average of all vertices) of a winding.
================
*/
void WindingCenter(winding_t *w, float *center)
{
  float scale;
  int i;

  VectorCopy(vec3_origin, center);
  for ( i = 0; i < w->numpoints; i++ )
    {
      const float *vp0 = w->p[i];
      VectorAdd(center, vp0, center);
    }

  scale = 1.0f / w->numpoints;
  VectorScale(center, scale, center);
}


/*
================
BaseWindingForPlane

Creates a huge axis-aligned winding polygon for a plane.
Projects a large rectangle onto the plane using up/right vectors.
================
*/
winding_t *BaseWindingForPlane(float *normal, float dist)
{
  int i, x;
  float max, v;
  vec3_t org, vright, vup;
  winding_t *w;

  /* find the major axis */
  max = -BOGUS_RANGE;
  x = -1;
  for ( i = 0; i < 3; i++ )
  {
    v = fabs(normal[i]);
    if ( v > max )
    {
      x = i;
      max = v;
    }
  }
  if ( x == -1 )
    Error("BaseWindingForPlane: no axis found");

  VectorCopy(vec3_origin, vup);
  switch ( x )
  {
  case 0:
  case 1:
    vup[2] = 1;
    break;
  case 2:
    vup[0] = 1;
    break;
  }

  v = Vec3Dot(vup, normal);
  VectorMA(vup, -v, normal, vup);
  Vec3Normalize(vup);

  VectorScale(normal, dist, org);
  Vec3Cross(vup, normal, vright);

  VectorScale(vup, MAX_WORLD_COORD, vup);
  VectorScale(vright, MAX_WORLD_COORD, vright);

  /* project a really big axis aligned box onto the plane */
  w = AllocWinding(4);

  VectorSubtract(org, vright, w->p[0]);
  VectorAdd(w->p[0], vup, w->p[0]);

  VectorAdd(org, vright, w->p[1]);
  VectorAdd(w->p[1], vup, w->p[1]);

  VectorAdd(org, vright, w->p[2]);
  VectorSubtract(w->p[2], vup, w->p[2]);

  VectorSubtract(org, vright, w->p[3]);
  VectorSubtract(w->p[3], vup, w->p[3]);

  w->numpoints = 4;

  return w;
}


/* 2D dot product */
winding_t *CopyWinding(winding_t *w)
{
  winding_t *copy;

  copy = AllocWinding(w->numpoints);
  memcpy(copy, w, sizeof(int) + sizeof(vec3_t) * w->numpoints);
  return copy;
}


double_winding_t *BaseWindingForPlaneDouble(float *normal, float dist)
{
  int i, x;
  float max, v;
  vec3_t org, vright, vup;
  double_winding_t *w;

  max = -BOGUS_RANGE;
  x = -1;
  for ( i = 0; i < 3; i++ )
  {
    v = fabs(normal[i]);
    if ( v > max )
    {
      x = i;
      max = v;
    }
  }
  if ( x == -1 )
    Error("BaseWindingForPlane: no axis found");

  VectorCopy(vec3_origin, vup);
  switch ( x )
  {
  case 0:
  case 1:
    vup[2] = 1;
    break;
  case 2:
    vup[0] = 1;
    break;
  }

  v = Vec3Dot(vup, normal);
  VectorMA(vup, -v, normal, vup);
  Vec3Normalize(vup);

  VectorScale(normal, dist, org);
  Vec3Cross(vup, normal, vright);

  VectorScale(vup, MAX_WORLD_COORD, vup);
  VectorScale(vright, MAX_WORLD_COORD, vright);

  w = AllocWindingDouble(4);

  w->p[0][0] = org[0] - vright[0] + vup[0];
  w->p[0][1] = org[1] - vright[1] + vup[1];
  w->p[0][2] = org[2] - vright[2] + vup[2];
  w->p[1][0] = org[0] + vright[0] + vup[0];
  w->p[1][1] = org[1] + vright[1] + vup[1];
  w->p[1][2] = org[2] + vright[2] + vup[2];
  w->p[2][0] = org[0] + vright[0] - vup[0];
  w->p[2][1] = org[1] + vright[1] - vup[1];
  w->p[2][2] = org[2] + vright[2] - vup[2];
  w->p[3][0] = org[0] - vright[0] - vup[0];
  w->p[3][1] = org[1] - vright[1] - vup[1];
  w->p[3][2] = org[2] - vright[2] - vup[2];

  w->numpoints = 4;
  return w;
}


winding_t *ReverseWinding(winding_t *w)
{
	int			i;
	winding_t	*c;

	c = AllocWinding (w->numpoints);
	for (i=0 ; i<w->numpoints ; i++)
	{
		VectorCopy (w->p[w->numpoints-1-i], c->p[i]);
	}
	c->numpoints = w->numpoints;
	return c;
}


winding_t *WindingFromDouble(double_winding_t *in)
{
  winding_t *out;
  int i, num;

  out = AllocWinding(in->numpoints);
  num = 0;
  for ( i = 0; i < in->numpoints; i++ )
  {
    out->p[num][0] = in->p[i][0];
    out->p[num][1] = in->p[i][1];
    out->p[num][2] = in->p[i][2];
    if ( num && Vec3Equal(out->p[num], out->p[num - 1]) )
      continue;
    num++;
  }
  while ( num > 0 && Vec3Equal(out->p[num - 1], out->p[0]) )
    num--;
  if ( num < 3 )
  {
    FreeWinding(out);
    return NULL;
  }
  out->numpoints = num;
  return out;
}


/*
================
ClipWindingEpsilon

Clips a winding polygon against a plane, producing front and back pieces.
Core BSP function that splits polygons during Binary Space Partitioning.
================
*/
void ClipWindingEpsilon(
    winding_t *in,
    float *normal,
    float planeDist,
    float epsilon,
    winding_t **front,
    winding_t **back,
    int keepOnPlane)
{
  int numPoints, i;
  double dot;
  winding_t *f, *b;
  int maxPts;
  double dists[MAX_CLIP_POINTS];
  int sides[MAX_CLIP_POINTS];
  int counts[4];
  vec3_t mid;
  float *p2;
  float axialSnapValue;
  int axialPlaneAxis;
  int exactAxialPlane;

  /* parameter validation */
#line 515
  Assert( in );
#line 516
  Assert( normal );
#line 517
  Assert( Vec3LengthSq( normal ) > 0 );
#line 518
  Assert( front );
#line 519
  Assert( back );

  /* classify each vertex */
  numPoints = in->numpoints;
  counts[0] = 0;
  counts[1] = 0;
  counts[2] = 0;

  for ( i = 0; i < numPoints; i++ )
  {
    dot = Vec3Dot(in->p[i], normal);
    dot -= planeDist;
    dists[i] = dot;
    if ( dot > epsilon )
      sides[i] = SIDE_FRONT;
    else if ( dot < -epsilon )
      sides[i] = SIDE_BACK;
    else
      sides[i] = SIDE_ON;
    counts[sides[i]]++;
  }

  /* wrap around for edge processing */
  sides[i] = sides[0];
  dists[i] = dists[0];

  /* handle trivial cases */
  *front = 0;
  *back = 0;

  if ( !counts[SIDE_FRONT] )
  {
    /* entirely behind — copy to back */
    *back = CopyWinding(in);

    /* keepOnPlane: all ON vertices go to front too */
    if ( keepOnPlane && !counts[SIDE_BACK] )
      *front = CopyWinding(in);

    return;
  }

  if ( !counts[SIDE_BACK] )
  {
    /* entirely in front */
    *front = CopyWinding(in);
    return;
  }

  /* detect exact axial plane for intersection snapping */
  exactAxialPlane = 1;
  axialPlaneAxis = -1;
  axialSnapValue = 0;
  for ( i = 0; i < 3; i++ )
  {
    if ( normal[i] == 1.0f )
    {
      axialPlaneAxis = i;
      axialSnapValue = planeDist;
    }
    else if ( normal[i] == -1.0f )
    {
      axialPlaneAxis = i;
      axialSnapValue = -planeDist;
    }
    else if ( normal[i] != 0.0f )
    {
      exactAxialPlane = 0;
      break;
    }
  }
#line 581
  AssertVar( !exactAxialPlane || (axialPlaneAxis >= 0 && axialPlaneAxis < 3), axialPlaneAxis, "%i" );

  /* build front and back windings */
  maxPts = in->numpoints + 4;
  f = AllocWinding(maxPts);
  b = AllocWinding(maxPts);

  for ( i = 0; i < in->numpoints; i++ )
  {
    if ( sides[i] == SIDE_ON )
    {
      VectorCopy(in->p[i], f->p[f->numpoints]);
      f->numpoints++;
      VectorCopy(in->p[i], b->p[b->numpoints]);
      b->numpoints++;
      continue;
    }

    if ( sides[i] == SIDE_FRONT )
    {
      VectorCopy(in->p[i], f->p[f->numpoints]);
      f->numpoints++;
    }
    if ( sides[i] == SIDE_BACK )
    {
      VectorCopy(in->p[i], b->p[b->numpoints]);
      b->numpoints++;
    }

    if ( sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i] )
      continue;

    /* generate a split point */
    p2 = in->p[(i + 1) % in->numpoints];
    mid[0] = (p2[0] * dists[i] - in->p[i][0] * dists[i + 1]) / (dists[i] - dists[i + 1]);
    mid[1] = (p2[1] * dists[i] - in->p[i][1] * dists[i + 1]) / (dists[i] - dists[i + 1]);
    mid[2] = (p2[2] * dists[i] - in->p[i][2] * dists[i + 1]) / (dists[i] - dists[i + 1]);
    if ( exactAxialPlane )
      mid[axialPlaneAxis] = axialSnapValue;

    VectorCopy(mid, f->p[f->numpoints]);
      f->numpoints++;
    VectorCopy(mid, b->p[b->numpoints]);
      b->numpoints++;
  }

  /* validate */
#line 629
  AssertMsg( f->numpoints <= maxPts, va("%i > %i", f->numpoints, maxPts) );
#line 630
  AssertMsg( b->numpoints <= maxPts, va("%i > %i", b->numpoints, maxPts) );
#line 631
  AssertVar( f->numpoints <= MAX_POINTS_ON_WINDING, f->numpoints, "%i" );
  AssertVar( b->numpoints <= MAX_POINTS_ON_WINDING, b->numpoints, "%i" );

  /* return results */
  *front = f;
  *back = b;
}


/* length in xy; original name unknown, the header copy of VectorLength2D sits elsewhere */
float VectorLength2D(const float *v)
{
  return sqrt(v[0] * v[0] + v[1] * v[1]);
}


/* 2D length */
void ChopWindingInPlace(winding_t **inout, float *normal, float dist, float epsilon)
{
  winding_t *in;
  float dists[MAX_CLIP_POINTS];
  int sides[MAX_CLIP_POINTS];
  int counts[3];
  float dot;
  int i, j;
  float *p1, *p2;
  float mid[3];
  winding_t *f;
  int maxpts;

  in = *inout;
  counts[0] = counts[1] = counts[2] = 0;

  for ( i = 0; i < in->numpoints; i++ )
  {
    p1 = in->p[i];
    dot = p1[0] * normal[0] + p1[2] * normal[2] + p1[1] * normal[1] - dist;
    dists[i] = dot;
    if ( dot > epsilon )
      sides[i] = SIDE_FRONT;
    else if ( dot < -epsilon )
      sides[i] = SIDE_BACK;
    else
      sides[i] = SIDE_ON;
    counts[sides[i]]++;
  }
  sides[i] = sides[0];
  dists[i] = dists[0];

  if ( !counts[0] )
  {
    FreeWinding(in);
    *inout = NULL;
    return;
  }
  if ( !counts[1] )
    return;

  maxpts = in->numpoints + 4;
  f = AllocWinding(maxpts);

  for ( i = 0; i < in->numpoints; i++ )
  {
    p1 = in->p[i];

    if ( sides[i] == SIDE_ON )
    {
      VectorCopy(p1, f->p[f->numpoints]);
      f->numpoints++;
      continue;
    }

    if ( sides[i] == SIDE_FRONT )
    {
      VectorCopy(p1, f->p[f->numpoints]);
      f->numpoints++;
    }

    if ( sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i] )
      continue;

    p2 = in->p[(i + 1) % in->numpoints];

    for ( j = 0; j < 3; j++ )
    {
      if ( normal[j] == 1 )
        mid[j] = dist;
      else if ( normal[j] == -1 )
        mid[j] = -dist;
      else
        mid[j] = (p2[j] * dists[i] - p1[j] * dists[i + 1]) / (dists[i] - dists[i + 1]);
    }

    VectorCopy(mid, f->p[f->numpoints]);
    f->numpoints++;
  }

  if ( f->numpoints > maxpts )
    Error("ClipWinding: points exceeded estimate");
  if ( f->numpoints > MAX_POINTS_ON_WINDING )
    Error("ClipWinding: MAX_POINTS_ON_WINDING");

  FreeWinding(in);
  *inout = f;
}


void ChopWindingInPlaceDouble(double_winding_t **inout, float *normal, float dist, float epsilon)
{
  double_winding_t *in;
  double dists[MAX_CLIP_POINTS];
  int sides[MAX_CLIP_POINTS];
  int counts[3];
  double dot;
  int i, j;
  double *p1, *p2;
  double mid[3];
  double_winding_t *f;
  int maxpts;

  in = *inout;
  counts[0] = counts[1] = counts[2] = 0;

  for ( i = 0; i < in->numpoints; i++ )
  {
    dot = in->p[i][0] * normal[0] + in->p[i][1] * normal[1] + in->p[i][2] * normal[2];
    dot -= dist;
    dists[i] = dot;
    if ( dot > epsilon )
      sides[i] = SIDE_FRONT;
    else if ( dot < -epsilon )
      sides[i] = SIDE_BACK;
    else
      sides[i] = SIDE_ON;
    counts[sides[i]]++;
  }
  sides[i] = sides[0];
  dists[i] = dists[0];

  if ( !counts[0] )
  {
    FreeWindingDouble(in);
    *inout = NULL;
    return;
  }
  if ( !counts[1] )
    return;

  maxpts = in->numpoints + 4;
  f = AllocWindingDouble(maxpts);

  for ( i = 0; i < in->numpoints; i++ )
  {
    p1 = in->p[i];

    if ( sides[i] == SIDE_ON )
    {
      f->p[f->numpoints][0] = p1[0];
      f->p[f->numpoints][1] = p1[1];
      f->p[f->numpoints][2] = p1[2];
      f->numpoints++;
      continue;
    }

    if ( sides[i] == SIDE_FRONT )
    {
      f->p[f->numpoints][0] = p1[0];
      f->p[f->numpoints][1] = p1[1];
      f->p[f->numpoints][2] = p1[2];
      f->numpoints++;
    }

    if ( sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i] )
      continue;

    p2 = in->p[(i + 1) % in->numpoints];

    for ( j = 0; j < 3; j++ )
    {
      if ( normal[j] == 1 )
        mid[j] = dist;
      else if ( normal[j] == -1 )
        mid[j] = -dist;
      else
        mid[j] = (p2[j] * dists[i] - p1[j] * dists[i + 1]) / (dists[i] - dists[i + 1]);
    }

    f->p[f->numpoints][0] = mid[0];
    f->p[f->numpoints][1] = mid[1];
    f->p[f->numpoints][2] = mid[2];
    f->numpoints++;
  }

  if ( f->numpoints > maxpts )
    Error("ClipWinding: points exceeded estimate");
  if ( f->numpoints > MAX_POINTS_ON_WINDING )
    Error("ClipWinding: MAX_POINTS_ON_WINDING");

  FreeWindingDouble(in);
  *inout = f;
}


/* keeps the front piece of in, frees in */
winding_t *ChopWinding(winding_t *in, float *normal, float dist)
{
  winding_t *f, *b;

  ClipWindingEpsilon(in, normal, dist, ON_EPSILON, &f, &b, 0);
  FreeWinding(in);
  if ( b )
    FreeWinding(b);
  return f;
}


/*
================
CheckWinding

Debug validation function for windings (dead code in original — never called).
Checks: point count >= 3, area > 1.0, vertex range < 131072, vertices on plane,
no duplicate points, convexity. Calls Com_Error on any failure.
================
*/
void CheckWinding(winding_t *w)
{
  int numPts;
  int i, j, nextIdx;
  vec3_t edge, edgeNormal, normal;
  float edgeLen, area, dist, planeDist, edgePlaneDist;
  float *p1, *p2;

  if ( w->numpoints < 3 )
    Error("CheckWinding: %i points", w->numpoints);

  area = WindingArea(w);
  if ( area < 1.0f )
    Error("CheckWinding: %f area", area);

  WindingPlane(w, normal, &planeDist);

  for ( i = 0; i < w->numpoints; i++ )
  {
    p1 = w->p[i];

    /* check vertex range */
    for ( j = 0; j < 3; j++ )
    {
      if ( p1[j] > MAX_WORLD_COORD || p1[j] < MIN_WORLD_COORD )
        Error("CheckFace: BUGUS_RANGE: %f", (double)p1[j]);
    }

    /* check vertex on plane */
    nextIdx = (i + 1 == w->numpoints) ? 0 : i + 1;
    dist = Vec3Dot(p1, normal) - planeDist;
    if ( dist < -ON_EPSILON || dist > ON_EPSILON )
      Error("CheckWinding: point off plane");

    /* check no duplicate points */
    p2 = w->p[nextIdx];
    VectorSubtract(p2, p1, edge);
    edgeLen = (float)sqrt(Vec3Dot(edge, edge));
    if ( edgeLen < ON_EPSILON )
      Error("CheckWinding: degenerate edge");

    /* check convexity */
    Vec3Cross(normal, edge, edgeNormal);
    Vec3Normalize(edgeNormal);
    edgePlaneDist = Vec3Dot(p1, edgeNormal) + ON_EPSILON;
    for ( j = 0; j < w->numpoints; j++ )
    {
      if ( j == i )
        continue;
      p2 = w->p[j];
      if ( Vec3Dot(p2, edgeNormal) > edgePlaneDist )
        Error("CheckWinding: non-convex");
    }
  }
}


/*
================
WindingPlaneDistExtent

Computes min/max signed distance of winding vertices from a plane.
================
*/
void WindingPlaneDistExtent(winding_t *w, float *normal, float dist, float *outMinDist, float *outMaxDist)
{
  int i;
  float d;
  float *p;

  *outMinDist = FLT_MAX;
  *outMaxDist = -FLT_MAX;

  for ( i = 0; i < w->numpoints; i++ )
  {
    p = w->p[i];
    d = Vec3Dot(p, normal) - dist;
    if ( d < *outMinDist )
      *outMinDist = d;
    if ( *outMaxDist < d )
      *outMaxDist = d;
  }
}


/*
================
WindingOnPlaneSide

Returns which side of a plane the winding is on (FRONT=0/BACK=1/ON=2/CROSS=3).
================
*/
int WindingOnPlaneSide(winding_t *w, float *normal, float dist)
{
  int front, back;
  float d;
  int i;

  front = 0;
  back = 0;

  for ( i = 0; i < w->numpoints; i++ )
  {
    d = Vec3Dot(w->p[i], normal) - dist;
    if ( d < -ON_EPSILON )
    {
      if ( front )
        return 3;  /* SIDE_CROSS */
      back = 1;
    }
    else if ( d > ON_EPSILON )
    {
      if ( back )
        return 3;  /* SIDE_CROSS */
      front = 1;
    }
  }

  if ( back )
    return 1;  /* SIDE_BACK */
  if ( front )
    return 0;  /* SIDE_FRONT */
  return 2;    /* SIDE_ON */
}


/*
================
WindingIsOnPlane

Checks if ALL vertices of a winding are within epsilon of a plane.
Returns 1 if all vertices within epsilon, 0 if any vertex exceeds epsilon.
================
*/
int WindingIsOnPlane(winding_t *w, float *normal, float dist, float epsilon)
{
  float epsSq;
  float d;
  int i;
  float *p;

  epsSq = epsilon * epsilon;
  for ( i = 0; i < w->numpoints; i++ )
  {
    p = w->p[i];
    d = p[0] * normal[0] + p[2] * normal[2] + p[1] * normal[1] - dist;
    if ( d * d > epsSq )
      return 0;
  }
  return 1;
}


/*
================
SnapWindingToPlane

Snaps all winding vertices onto a plane and rounds to integer powers of 2.
================
*/
void SnapWindingToPlane(winding_t *w, float *normal, float dist)
{
  int i;
  float d;

#line 1011
  Assert( w );
#line 1012
  Assert( normal );

  for ( i = 0; i < w->numpoints; i++ )
  {
    d = Vec3Dot(w->p[i], normal) - dist;
    VectorMA(w->p[i], -d, normal, w->p[i]);

    w->p[i][0] = SnapFloatBits(w->p[i][0], 8, 12);
    w->p[i][1] = SnapFloatBits(w->p[i][1], 8, 12);
    w->p[i][2] = SnapFloatBits(w->p[i][2], 8, 12);
  }
}


/*
================
AddWindingToConvexHull

Adds winding points to a convex hull. Both the winding and hull
lie on the same plane.
================
*/
void AddWindingToConvexHull(winding_t *w, winding_t **hull, float *normal)
{
  float *p, *copy;
  vec3_t dir;
  float d;
  int i, j, k;
  int numHullPts, numNew;
  int hullSide[128];
  vec3_t hullPoints[128];
  vec3_t newHullPoints[128];
  vec3_t hullDirs[128];
  int outside;
  winding_t *result;

  if ( !*hull )
  {
    *hull = CopyWinding(w);
    return;
  }

  numHullPts = (*hull)->numpoints;
  memcpy(hullPoints, (*hull)->p, numHullPts * sizeof(vec3_t));

  for ( i = 0; i < w->numpoints; i++ )
  {
    p = w->p[i];

    /* build edge normals for current hull */
    for ( j = 0; j < numHullPts; j++ )
    {
      k = (j + 1) % numHullPts;
      copy = hullPoints[k];
      VectorSubtract(copy, hullPoints[j], dir);
      Vec3Normalize(dir);
      Vec3Cross(normal, dir, hullDirs[j]);
    }

    /* classify input point against each hull edge */
    outside = 0;
    for ( j = 0; j < numHullPts; j++ )
    {
      VectorSubtract(p, hullPoints[j], dir);
      d = Vec3Dot(dir, hullDirs[j]);
      if ( d >= ON_EPSILON )
        outside = 1;
      if ( d >= -ON_EPSILON )
        hullSide[j] = 1;
      else
        hullSide[j] = 0;
    }

    /* if point is inside the hull, skip it */
    if ( !outside )
      continue;

    /* find the back-to-front transition */
    for ( j = 0; j < numHullPts; j++ )
    {
      if ( !hullSide[j % numHullPts] && hullSide[(j + 1) % numHullPts] )
        break;
    }
    if ( j == numHullPts )
      continue;

    /* start new hull with the input point */
    VectorCopy(p, newHullPoints[0]);
    numNew = 1;

    /* copy hull points that aren't double-fronts (inside on both sides) */
    j = (j + 1) % numHullPts;
    for ( k = 0; k < numHullPts; k++ )
    {
      if ( hullSide[(j + k) % numHullPts] && hullSide[(j + k + 1) % numHullPts] )
        continue;
      copy = hullPoints[(j + k + 1) % numHullPts];
      VectorCopy(copy, newHullPoints[numNew]);
      numNew++;
    }

    numHullPts = numNew;
    memcpy(hullPoints, newHullPoints, numHullPts * sizeof(vec3_t));
  }

  /* replace the old hull with the merged result */
  FreeWinding(*hull);
  *hull = AllocWinding(numHullPts);
  (*hull)->numpoints = numHullPts;
  memcpy((*hull)->p, hullPoints, numHullPts * sizeof(vec3_t));
}


void SnapWindingToPlaneDouble(double_winding_t *w, float *normal, float dist)
{
  int i, j;
  double d, snapD, maxDist, offset;
  double snapped[3];

  for ( i = 0; i < w->numpoints; i++ )
  {
    d = w->p[i][0] * normal[0] + w->p[i][2] * normal[2] + w->p[i][1] * normal[1] - dist;
    for ( j = 0; j < 3; j++ )
    {
      double rounded = (double)I_fround((float)w->p[i][j]);
      if ( fabs(rounded - w->p[i][j]) <= 10 * 0.001f )
        snapped[j] = rounded;
      else
        snapped[j] = w->p[i][j];
    }
    snapD = snapped[0] * normal[0] + snapped[1] * normal[1] + snapped[2] * normal[2] - dist;
    offset = d;
    maxDist = (0.001f > fabs(d)) ? 0.001f : fabs(d);
    if ( fabs(snapD) <= maxDist )
    {
      offset = snapD;
      w->p[i][0] = snapped[0];
      w->p[i][1] = snapped[1];
      w->p[i][2] = snapped[2];
    }
    if ( offset > 0.001f )
    {
      w->p[i][0] -= normal[0] * offset;
      w->p[i][1] -= normal[1] * offset;
      w->p[i][2] -= normal[2] * offset;
    }
  }
}


/*
================
CheckWindingInPlane

Verifies all points of a winding lie on the given plane within tolerance.
================
*/
void CheckWindingInPlane(winding_t *w, float *normal, float dist)
{
  int i;
  float error;
  float *pt;

  if ( !w )
    return;

  for ( i = 0; i < w->numpoints; i++ )
  {
    pt = w->p[i];
    error = pt[0] * normal[0] + pt[2] * normal[2] + pt[1] * normal[1] - dist;
#line 1180
    AssertVar( fabs( error ) < (((0.1f) > (0.00001f * fabs( dist ))) ? (0.1f) : (0.00001f * fabs( dist ))), error, "%g" );
  }
}


/*
================
ColinearEdge

Checks if pointB is within tolerance distance of the line from pointA to lineEnd.
================
*/
int ColinearEdge(float *pointA, float *pointB, float *lineEnd, float tolerance)
{
  vec3_t toPoint;
  vec3_t dir;
  float d;
  vec3_t proj;
  vec3_t delta;

  VectorSubtract(pointB, pointA, toPoint);
  VectorSubtract(lineEnd, pointA, dir);

  d = Vec3Normalize(dir);
  if ( d == 0.0f )
    return 0;

  d = Vec3Dot(toPoint, dir);
  VectorScale(dir, d, proj);
  VectorSubtract(toPoint, proj, delta);
  if ( (float)sqrt(Vec3LengthSq(delta)) < tolerance )
    return 1;
  return 0;
}


int PointOnLine2D(const float *origin, const float *point, const float *end, float epsilon)
{
  vec3_t toPoint;
  vec3_t dir;
  float d;
  vec2_t proj;
  vec2_t delta;

  Vector2Subtract(point, origin, toPoint);
  Vector2Subtract(end, origin, dir);

  d = Vec2Normalize(dir);
  if ( d == 0.0f )
    return 0;

  d = Dot2Product(toPoint, dir);
  Vec2Scale(dir, d, dir);
  Vector2Subtract(toPoint, dir, delta);

  if ( VectorLength2D(delta) < epsilon )
    return 1;
  return 0;
}


/*
================
CheckPointsAgainstPlane

Returns 1 if all points are on the positive side of a plane (dist >= -epsilon).
================
*/
int CheckPointsAgainstPlane(vec3_t *points, int numPoints, float *normal, float dist, float epsilon)
{
  int i;

  for ( i = 0; i < numPoints; i++ )
  {
    float d = Vec3Dot(points[i], normal) - dist;
    if ( d < -epsilon )
      return 0;
  }
  return 1;
}


/*
================
CheckPointsAgainstPlaneReversed

Returns 1 if all points are on the negative side of a plane (dist <= epsilon).
================
*/
int CheckPointsAgainstPlaneReversed(vec3_t *points, int numPoints, float *normal, float dist, float epsilon)
{
  int i;
  float *pt;

  for ( i = 0; i < numPoints; i++ )
  {
    pt = points[i];
    if ( pt[0] * normal[0] + pt[2] * normal[2] + pt[1] * normal[1] - dist > epsilon )
      return 0;
  }
  return 1;
}


/*
================
CheckWindingSeparation

Tests if any edge plane of w can separate testW (SAT test).
Returns 1 if any edge separates, 0 otherwise.
================
*/
int CheckWindingSeparation(winding_t *w, winding_t *testW, float *normal, float epsilon)
{
  int i, nextIdx;
  vec3_t edgeDir;
  vec4_t edgePlane;

  for ( i = 0; i < w->numpoints; i++ )
  {
    nextIdx = (i + 1) % w->numpoints;
    VectorSubtract(w->p[nextIdx], w->p[i], edgeDir);
    Vec3Cross(normal, edgeDir, edgePlane);
    Vec3Normalize(edgePlane);
    edgePlane[3] = Vec3Dot(w->p[i], edgePlane);

    if ( CheckPointsAgainstPlane(testW->p, testW->numpoints, edgePlane, edgePlane[3], epsilon) )
      return 1;
  }
  return 0;
}


/*
================
CoplanarWindingsDisjoint

Tests mutual separation of two windings via edge plane checks.
Returns 1 if either winding has a separating edge plane.
================
*/
int CoplanarWindingsDisjoint(winding_t *w1, winding_t *w2, float *normal, float epsilon)
{
  if ( CheckWindingSeparation(w1, w2, normal, epsilon) || CheckWindingSeparation(w2, w1, normal, epsilon) )
    return 1;

  return 0;
}


/*
================
CheckWindingContainment

Tests if inner winding is fully contained within outer winding.
Returns 1 if all inner points pass all edge plane tests (contained), 0 otherwise.
================
*/
int CheckWindingContainment(winding_t *outer, winding_t *inner, float *normal, float epsilon)
{
  int i, j;
  vec3_t edgeDir;
  vec4_t edgePlane;

  for ( i = 0; i < outer->numpoints; i++ )
  {
    j = (i + 1) % outer->numpoints;
    {
      const float *vp0 = outer->p[i];
      const float *vp1 = outer->p[j];
      VectorSubtract(vp1, vp0, edgeDir);
    }
    Vec3Cross(normal, edgeDir, edgePlane);
    Vec3Normalize(edgePlane);
    edgePlane[3] = Vec3Dot(outer->p[i], edgePlane);
    if ( !CheckPointsAgainstPlaneReversed(inner->p, inner->numpoints, edgePlane, edgePlane[3], epsilon) )
      return 0;
  }
  return 1;
}


int WindingsEqual(winding_t *w1, winding_t *w2, float *normal, float epsilon)
{
  return CheckWindingContainment(w1, w2, normal, epsilon) && CheckWindingContainment(w2, w1, normal, epsilon);
}


/*
================
WindingLargestTriangleArea

Finds the largest triangle that can be formed from winding vertices,
projected onto the given plane normal. Used to detect degenerate windings.
Returns area of the largest triangle (0 if degenerate).
================
*/
float WindingLargestTriangleArea(winding_t *w, float *planeNormal, int *outIdx0, int *outIdx1, int *outIdx2)
{
  vec3_t edge1, edge2, cross;
  float area;
  float bestArea;
  int i, j, k;
  float *pi, *pj, *pk;

  *outIdx0 = 0;
  *outIdx1 = 1;
  *outIdx2 = 2;
  bestArea = 0.0;

  /* try all triangle combinations to find largest projected area */
  for ( k = 2; k < w->numpoints; k++ )
  {
    for ( j = 1; j < k; j++ )
    {
      pk = w->p[k];
      pj = w->p[j];
      VectorSubtract(pk, pj, edge2);

      for ( i = 0; i < j; i++ )
      {
        pi = w->p[i];
        VectorSubtract(pi, pj, edge1);
        Vec3Cross(edge1, edge2, cross);

        /* project onto plane normal — |cross . normal| = 2 * projected area */
        area = fabs(Vec3Dot(cross, planeNormal));
        if ( area > bestArea )
        {
          bestArea = area;
          *outIdx0 = i;
          *outIdx1 = j;
          *outIdx2 = k;
        }
      }
    }
  }

  return bestArea;
}


int AnyPointsInsideWinding(const winding_t *w, const vec3_t normal, float dist, const vec3_t *pts, int pointCount)
{
  int i, j;
  int prev;
  int culledCount;
  vec4_t edgePlane;
  vec3_t edge;
  char culled[16384];

#line 1378
  AssertVar( pointCount <= ARRAY_COUNT( culled ), pointCount, "%i" );

  memset(culled, 0, pointCount);
  culledCount = 0;

  prev = w->numpoints - 1;
  for ( i = 0; i < w->numpoints; prev = i, i++ )
  {
    const float *p = w->p[i];
    const float *pp = w->p[prev];
    edge[0] = p[0] - pp[0];
    edge[1] = p[1] - pp[1];
    edge[2] = p[2] - pp[2];

    if ( edge[2] * edge[2] + edge[1] * edge[1] + edge[0] * edge[0] < 0.1f )
      continue;

    Vec3Cross(normal, edge, edgePlane);
    Vec3Normalize(edgePlane);
    edgePlane[3] = Vec3Dot(edgePlane, p);

    for ( j = 0; j < pointCount; j++ )
    {
      if ( !culled[j] )
      {
        const float *pt = pts[j];
        if ( Vec3Dot(edgePlane, pt) > edgePlane[3] + 0.1f )
        {
          culled[j] = 1;
          culledCount++;
          if ( culledCount == pointCount )
            return 0;
        }
      }
    }
  }
  return 1;
}


void RemoveDuplicatePoints(winding_t *w, float epsilon)
{
  int lastKeptPtIndex;
  float epsilonSq;
  int i;

#line 1418
  Assert( w );
#line 1419
  Assert( w->numpoints >= 3 );

  epsilonSq = epsilon * epsilon;

  /* remove trailing points that duplicate the first */
  while ( w->numpoints && Vec3DistanceSq(w->p[0], w->p[w->numpoints - 1]) <= epsilonSq )
    w->numpoints--;

  if ( w->numpoints < 3 )
  {
    w->numpoints = 0;
    return;
  }

  /* compact: remove consecutive near-duplicates */
  lastKeptPtIndex = 0;
  for ( i = 1; i < w->numpoints; i++ )
  {
    if ( Vec3DistanceSq(w->p[i], w->p[lastKeptPtIndex]) > epsilonSq )
    {
      lastKeptPtIndex++;
      VectorCopy(w->p[i], w->p[lastKeptPtIndex]);
    }
  }

#line 1440
  AssertFatalMsg( w->numpoints >= lastKeptPtIndex + 1, va("%i %i", w->numpoints, lastKeptPtIndex) );
  w->numpoints = lastKeptPtIndex + 1;
}


