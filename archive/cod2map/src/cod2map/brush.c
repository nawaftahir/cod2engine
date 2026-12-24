/*
brush.c — Brush operations

Reconstructed from cod2map.exe by Rose.
*/

/* retail BrushVolume returns float; header says double */
#include "cod2map.h"

/* retail has its own stack-arg VectorCopy at 0x403d60 */

/* retail keeps this as a fixed array (absolute addresses), not a malloc'd pointer */
typedef struct
{
  vec3_t       xyz;
  unsigned int sideCount;
  int          sideBits[8];
  int          behindBits[8];
} BrushSidePoint_t;

int c_active_brushes;
int c_nodes;
int c_removedBrushSides; // name unknown

static int g_brushPoints[MAX_BRUSH_POINTS * BRUSH_POINT_STRIDE];



int CountBrushList(bspbrush_t *brushes);

bspbrush_t *AllocBrush(int numSides);

void FreeBrush(bspbrush_t *brush);

void FreeBrushList(bspbrush_t *brushes);

bspbrush_t *CopyBrush(bspbrush_t *srcBrush);

bspbrush_t *CopyCollisionBrush(bspbrush_t *srcBrush);

int BoundBrush(bspbrush_t *brush);

/* out-of-line header helpers, retail 0x403d60 / 0x403d80 (never called) */
static void PlaneProjectionAxes(const float *normal, int *axisI, int *axisJ);

static float SignedArea2D(const float *p0, const float *p1, const float *p2, int i, int j);

static void ReplacePointInWinding(winding_t *w, float *point, int i, int j, int index0, int index1);

static void AddPointToWinding(winding_t *w, float *newPoint, int i, int j);

/*
================
BrushVolume

Calculates the volume of a brush by summing tetrahedra.
================
*/

float BrushVolume(bspbrush_t *brush);

/*
================
WriteBspBrushMap

Writes a map file with the split BSP brushes.
================
*/

int WriteBspBrushMap(char *name, bspbrush_t *list);

tree_t *AllocTree();

node_t *AllocNode();

int WindingIsTiny(winding_t *w);

int WindingIsHuge(winding_t *w);

int BrushMostlyOnSide(bspbrush_t *brush, float *plane);

void SplitBrush(bspbrush_t *brush, int planeIdx, bspbrush_t **frontBrush, bspbrush_t **backBrush);

int TestBrushAgainstPlane(bspbrush_t *brush, float *normal, float dist, float epsilon);

static void CountPointsOnSides(int *totalPoints, int *soloPoints, int numSides, int numPoints);

static void CullSideFromPoints(int numPoints, int culledSideIndex, int *soloPoints, int *totalPoints, int numSides);

static int FindNextSoloSide(int numSides, int *soloPoints, int startSide);

static void AddBevelSideForNeighbor(int neighborSideIdx, bspbrush_t *refBrush, bspbrush_t *neighborBrush);

static void AddNeighborBevelsForBrushPair(bspbrush_t **brushPair);

static int BrushBoundsOverlap(bspbrush_t *b1, bspbrush_t *b2, float epsilon);

static int FindBrushNeighbors(entity_t *entity, bspbrush_t *refBrush, bspbrush_t **neighbors, int neighborLimit);

static float * ExpandPlaneForCapsule(float *srcPlane, float *destPlane, float sphereRadius, float capsuleHalfHeight);

int AddBrushPoint(bspbrush_t *brush, float capsuleRad, float capsuleHalf, int *planeIndices, float *point, int pointCount);

static int FindPointInBuffer(float *points, int numPoints, float *target);

int AddBrushPointCapsule(bspbrush_t *brush, float capsRadius, float capsHeight, int *planeIndices, float *point, int numPoints);

int BrushToPoints( bspbrush_t *brush, side_t *sides, int numSides, float capsuleRadius, float capsuleHalfHeight, int checkBevel, int (*addPointFn)(bspbrush_t *, float, float, int *, float *, int));

static int FilterPointsOnPlane(int numPoints, int targetPlaneIdx, BrushPoint_t *pointsBuffer, vec3_t *outputBuffer, int maxOutput);

static winding_t * GetWindingFromPoints(BrushPoint_t *pointBuffer, int planeIdx, int numPoints);

int CreateBrushWindings(bspbrush_t *brush);

static int FilterBrushIntoTree_r(bspbrush_t *brush, node_t *node);

void FilterDetailBrushesIntoTree(entity_t *entity, tree_t *tree);

void FilterStructuralBrushesIntoTree(entity_t *entity, tree_t *tree);

static int BrushPointsAllInsidePlanes(bspbrush_t *brush, int numPoints, float capsRadius, float capsHeight, vec3_t *pointsBuffer);

static int FilterBrushPointsAndTestBrushes(int sideIndex, int numPoints, float capsRadius, float capsHeight, bspbrush_t **neighbors, int numNeighbors);

int RemoveRedundantBrushPlanes(bspbrush_t *brush, bspbrush_t **neighbors, int numNeighbors, float capsRadius, float capsHeight, char passIndex, char *redundancyFlags);

void RemoveRedundantCollisionPlanes(bspbrush_t *brush, bspbrush_t **neighbors, int numNeighbors);

void AddBrushNeighborBevels(entity_t *entity, tree_t *tree);


static void AddPointToWinding(winding_t *w, float *newPoint, int i, int j);
static void CountPointsOnSides(int *totalPoints, int *soloPoints, int numSides, int numPoints);
static void CullSideFromPoints(int numPoints, int culledSideIndex, int *soloPoints, int *totalPoints, int numSides);
static int FindNextSoloSide(int numSides, int *soloPoints, int startSide);
static void AddNeighborBevelsForBrushPair(bspbrush_t **brushPair);
static int BrushBoundsOverlap(bspbrush_t *b1, bspbrush_t *b2, float epsilon);
static int FindBrushNeighbors(entity_t *entity, bspbrush_t *refBrush, bspbrush_t **neighbors, int neighborLimit);
int AddBrushPointCapsule(bspbrush_t *brush, float capsRadius, float capsHeight, int *planeIndices, float *point, int numPoints);
static int BrushToPoints( bspbrush_t *brush, side_t *sides, int numSides, float capsuleRadius, float capsuleHalfHeight, int checkBevel, int (*addPointFn)(bspbrush_t *, float, float, int *, float *, int));
static int FilterBrushPointsAndTestBrushes(int sideIndex, int numPoints, float capsRadius, float capsHeight, bspbrush_t **neighbors, int numNeighbors);

/*
================
CountBrushList

Counts the number of brushes in a linked list.
================
*/
int CountBrushList(bspbrush_t *brushes)
{
  int c;

  c = 0;
  for ( ; brushes; brushes = brushes->next )
    c++;
  return c;
}


/*
================
AllocBrush

Allocates a new brush with the given number of sides.
================
*/
bspbrush_t *AllocBrush(int numSides)
{
  bspbrush_t *brush;
  int size;

  size = sizeof(bspbrush_t) + sizeof(side_t) * numSides;
  brush = malloc(size);
  memset(brush, 0, size);
  brush->outputNumber = -1;
  if ( numthreads == 1 )
    ++c_active_brushes;
  return brush;
}


/*
================
FreeBrush

Frees a single brush and all its side windings.
If collision sides were separately allocated, frees those too.
================
*/
void FreeBrush(bspbrush_t *brush)
{
  int i;

  /* free side windings */
  for ( i = 0; i < brush->sideCount; i++ )
    if ( brush->sides[i].winding )
      FreeWinding(brush->sides[i].winding);

  /* free collision sides if separately allocated */
  if ( brush->collisionSides != brush->sides )
    free(brush->collisionSides);

  free(brush);
  if ( numthreads == 1 )
    c_active_brushes--;
}


/*
================
FreeBrushList

Frees a linked list of brushes.
================
*/
void FreeBrushList(bspbrush_t *brushes)
{
  bspbrush_t *next;

  for ( ; brushes; brushes = next )
  {
    next = brushes->next;
    FreeBrush(brushes);
  }
}


/*
================
CopyBrush

Creates a deep copy of a brush structure including all side windings.
================
*/
bspbrush_t *CopyBrush(bspbrush_t *brush)
{
  size_t brushSize;
  bspbrush_t *destBrush;
  int i;

#line 143
  Assert( brush->collisionSideCount == 0 );
#line 144
  Assert( brush->collisionSides == NULL );

  /* copy brush */
  brushSize = sizeof(bspbrush_t) + sizeof(side_t) * brush->sideCount;
  destBrush = malloc(brushSize);
  memset(destBrush, 0, brushSize);
  destBrush->outputNumber = -1;
  if ( numthreads == 1 )
    c_active_brushes++;
  memcpy(destBrush, brush, brushSize);

  /* copy side windings */
  for ( i = 0; i < brush->sideCount; i++ )
    if ( brush->sides[i].winding )
      destBrush->sides[i].winding = CopyWinding(brush->sides[i].winding);

  return destBrush;
}


/* never called in retail (CoD1 brush.c) */
/*
================
WriteBrushList
================
*/
static void WriteBrushList (char *name, bspbrush_t *brush, int onlyvis)
{
	int		i;
	side_t	*s;
	FILE	*f;

	qprintf ("writing %s\n", name);
	f = SafeOpenWrite (name);

	for ( ; brush ; brush=brush->next)
	{
		for (i=0 ; i<brush->sideCount ; i++)
		{
			s = &brush->sides[i];
			if (!s->winding)
				continue;
			if (onlyvis && !s->visible)
				continue;
			OutputWinding (brush->sides[i].winding, f);
		}
	}

	fclose (f);
}


/*
=============
PrintBrush
=============
*/
static void PrintBrush (bspbrush_t *brush)
{
	int		i;

	printf ("brush: %p\n", brush);
	for (i=0;i<brush->sideCount ; i++)
	{
		pw(brush->sides[i].winding);
		printf ("\n");
	}
}

/*
================
CopyCollisionBrush

Creates a deep copy of a brush's collision data (collision sides + windings).
================
*/
bspbrush_t *CopyCollisionBrush(bspbrush_t *brush)
{
  size_t brushSize;
  bspbrush_t *destBrush;
  int i;

#line 167
  Assert( brush->collisionSideCount != 0 );
#line 168
  Assert( brush->collisionSides != NULL );

  /* copy brush header */
  brushSize = sizeof(bspbrush_t) + sizeof(side_t) * brush->collisionSideCount;
  destBrush = malloc(brushSize);
  memset(destBrush, 0, brushSize);
  destBrush->outputNumber = -1;
  if ( numthreads == 1 )
    c_active_brushes++;
  memcpy(destBrush, brush, sizeof(bspbrush_t));

  /* copy collision sides */
  for ( i = 0; i < brush->collisionSideCount; i++ )
  {
    destBrush->sides[i] = brush->collisionSides[i];
    if ( brush->collisionSides[i].winding )
      destBrush->sides[i].winding = CopyWinding(brush->collisionSides[i].winding);
  }
  destBrush->sideCount = brush->collisionSideCount;
  return destBrush;
}


/*
================
BoundBrush

Sets the bounding box of a brush from all winding points.
Returns 1 if valid bounds, 0 if degenerate.
================
*/
int BoundBrush(bspbrush_t *brush)
{
  int i, j;
  winding_t *w;

  /* set bounds from winding points */
  ClearBounds(brush->mins, brush->maxs);
  for ( i = 0; i < brush->sideCount; i++ )
  {
    w = brush->sides[i].winding;
    if ( !w )
      continue;
    for ( j = 0; j < w->numpoints; j++ )
      AddPointToBounds(w->p[j], brush->mins, brush->maxs);
  }

  /* check for degenerate volume */
  for ( i = 0; i < 3; i++ )
  {
    if ( brush->mins[i] < MIN_WORLD_COORD || brush->maxs[i] > MAX_WORLD_COORD || brush->mins[i] >= brush->maxs[i] )
      return 0;
  }
  return 1;
}


/*
================
ExpandPlaneForCapsule

Copies a plane and expands its distance for capsule collision.
Adds sphereRadius + fabs(capsuleHalfHeight * normal.z) to dist.
================
*/
static float * ExpandPlaneForCapsule(float *srcPlane, float *destPlane, float sphereRadius, float capsuleHalfHeight)
{
  VectorCopy(srcPlane, destPlane);
  /* expand dist for capsule */
  destPlane[3] = (float)fabs(capsuleHalfHeight * srcPlane[2]) + srcPlane[3] + sphereRadius;
  return srcPlane;
}


/*
================
AddBrushPoint

Callback for BrushToPoints to add intersection points.
Called when a valid 3-plane intersection point is found. Checks if the point
lies inside all OTHER brush planes (not the 3 that formed it), then stores
the point in the global g_brushPoints buffer.
Point storage in g_brushPoints with stride 6:
  [0-2] = point xyz coordinates
  [3-5] = the 3 plane indices that form this vertex
Returns pointCount + 1 if point accepted, pointCount if rejected.
================
*/
int AddBrushPoint(bspbrush_t *brush, float capsuleRad, float capsuleHalf, int *planeIndices, float *point, int pointCount)
{
  bspbrush_t *b = brush;
  side_t *side;
  plane_t *plane;
  int i, offset;

  /* check point against all non-bevel brush planes */
  for (i = 0; i < b->sideCount; i++)
  {
    side = &b->sides[i];
    if (side->bevel)
      continue;
    /* skip the 3 planes that form this point */
    if (side->planenum == planeIndices[0] || side->planenum == planeIndices[1] || side->planenum == planeIndices[2])
      continue;
    plane = MAP_PLANE(side->planenum);
    if (Vec3Dot(point, plane->normal) - plane->dist > ON_EPSILON)
      return pointCount;  /* point outside this plane */
  }

  /* point passed all plane checks — add it */
  if (pointCount == MAX_BRUSH_POINTS)
    Error("More than %i points from plane intersections on %i-sided brush\n", MAX_BRUSH_POINTS, brush->sideCount);

  /* store point with stride 6: xyz + 3 plane indices */
  {
    typedef struct { float xyz[3]; int planes[3]; } BrushPoint24_t;
    ((BrushPoint24_t *)g_brushPoints)[pointCount].xyz[0] = point[0];
    ((BrushPoint24_t *)g_brushPoints)[pointCount].xyz[1] = point[1];
    ((BrushPoint24_t *)g_brushPoints)[pointCount].xyz[2] = point[2];
    ((BrushPoint24_t *)g_brushPoints)[pointCount].planes[0] = planeIndices[0];
    ((BrushPoint24_t *)g_brushPoints)[pointCount].planes[1] = planeIndices[1];
    ((BrushPoint24_t *)g_brushPoints)[pointCount].planes[2] = planeIndices[2];
  }

  return pointCount + 1;
}


/*
================
FindPointInBuffer

Searches the point buffer for an existing point matching the given coords.
Used to avoid duplicate points when building windings.
Iterates with BRUSH_POINT_STRIDE per entry.
Returns index of matching point, or numPts if not found.
================
*/
static int FindPointInBuffer(float *points, int numPoints, float *target)
{
  int i;

  for (i = 0; i < numPoints; i++)
  {
    if (Vec3Equal(target, points + i * BRUSH_POINT_STRIDE))
      break;
  }
  return i;
}


/*
================
AddBrushPointCapsule

Callback for BrushToPoints with capsule collision support.
Similar to AddBrushPoint but includes capsule radius/height expansion.
Stores point in g_brushPoints with BRUSH_POINT_STRIDE per entry:
  [0-2]   = point xyz
  [3]     = unused
  [4-19]  = per-side data (dot products, flags, etc.)
Returns new point count, or numPoints if point rejected.
================
*/
int AddBrushPointCapsule(bspbrush_t *brush, float capsRadius, float capsHeight, int *planeIndices, float *point, int numPoints)
{
  float expandedRadius;
  float expandedZ;
  int existingIdx;
  BrushSidePoint_t *pointEntry;
  int bitMask;
  int arrayIndex;
  int sideIndex;
  side_t *side;
  float expandedPlane[4];
  float dot;

  if (numPoints == MAX_BRUSH_POINTS)
    Error("More than %i points from plane intersections on %i-sided brush\n", MAX_BRUSH_POINTS, brush->sideCount);

  /* bounds check: point must be within expanded brush bounds */
  expandedRadius = capsRadius + ON_EPSILON;
  expandedZ = (capsRadius + ON_EPSILON) + capsHeight;
  if (brush->mins[0] - expandedRadius > point[0]
    || expandedRadius + brush->maxs[0] < point[0]
    || brush->mins[1] - expandedRadius > point[1]
    || expandedRadius + brush->maxs[1] < point[1]
    || brush->mins[2] - expandedZ > point[2]
    || expandedZ + brush->maxs[2] < point[2])
  {
    return numPoints;
  }

  /* check if point already exists in buffer */
  existingIdx = FindPointInBuffer((float *)g_brushPoints, numPoints, point);
  pointEntry = &((BrushSidePoint_t *)g_brushPoints)[existingIdx];
  if (existingIdx < numPoints)
    return numPoints;  /* duplicate point */

  /* new point — initialize entry */
  memset(pointEntry, 0, sizeof(*pointEntry));
  VectorCopy(point, pointEntry->xyz);

  numPoints++;

  /* classify point against each brush side (expanded for capsule) */
  arrayIndex = 0;
  bitMask = 1;
  for (sideIndex = 0; sideIndex < brush->sideCount; sideIndex++)
  {
    side = &brush->sides[sideIndex];

    /* skip the 3 planes that form this point */
    if (side->planenum != planeIndices[0] && side->planenum != planeIndices[1] && side->planenum != planeIndices[2])
    {
      ExpandPlaneForCapsule(MAP_PLANE(side->planenum)->normal, expandedPlane, capsRadius, capsHeight);
      dot = (float)(Vec3Dot(point, expandedPlane) - expandedPlane[3]);
#line 316
      Assert( arrayIndex == (sideIndex >> 5) );
      Assert( bitMask == (1 << (sideIndex & 31)) );
      if (dot > ON_EPSILON)
      {
        if (!(pointEntry->sideBits[arrayIndex] & bitMask))
        {
          pointEntry->sideBits[arrayIndex] |= bitMask;      /* mark as in front of plane */
          pointEntry->sideCount++;  /* increment side count */
        }
      }
      else if (dot < -ON_EPSILON)
      {
        pointEntry->behindBits[arrayIndex] |= bitMask;  /* mark as behind plane */
      }
    }

    bitMask <<= 1;
    if (!bitMask)  /* overflow — move to next bitmask word */
    {
      bitMask = 1;
      ++arrayIndex;
    }
  }
  return numPoints;
}


/*
================
BrushToPoints

Converts a brush (defined by planes) into a set of vertex points by finding
all valid intersections of 3 planes. This is the core algorithm for building
brush geometry.
For each combination of 3 non-parallel planes:
  1. Compute intersection point (IntersectPlanes)
  2. Verify point is inside all other planes
  3. Call callback to store the point
Returns number of valid points found.
================
*/
static int BrushToPoints(
        bspbrush_t *brush,
        side_t *sides,
        int numSides,
        float capsuleRadius,
        float capsuleOffsetZ,
        int checkBevel,
        int (*addPointFn)(bspbrush_t *, float, float, int *, float *, int))
{
  float planes[3][4];
  vec3_t point;
  float *planePtrs[3];
  int planeNums[3];
  int numPoints;
  int index[3];

#line 355
  Assert( &mapplanes[0].normal[3] == &mapplanes[0].dist );
  Assert( capsuleRadius >= 0.0f );
#line 357
  Assert( capsuleOffsetZ >= 0.0f );

  planePtrs[0] = planes[0];
  planePtrs[1] = planes[1];
  planePtrs[2] = planes[2];
  numPoints = 0;

  /* intersect every triple of brush sides */
  for ( index[0] = 0; index[0] < numSides - 2; index[0]++ )
  {
    if ( checkBevel && sides[index[0]].bevel )
      continue;

    planeNums[0] = sides[index[0]].planenum;
    ExpandPlaneForCapsule(MAP_PLANE(planeNums[0])->normal, planes[0], capsuleRadius, capsuleOffsetZ);

    for ( index[1] = index[0] + 1; index[1] < numSides - 1; index[1]++ )
    {
      if ( checkBevel && sides[index[1]].bevel )
        continue;

      planeNums[1] = sides[index[1]].planenum;
      if ( planeNums[1] == planeNums[0] )
        continue;
      ExpandPlaneForCapsule(MAP_PLANE(planeNums[1])->normal, planes[1], capsuleRadius, capsuleOffsetZ);

      for ( index[2] = index[1] + 1; index[2] < numSides; index[2]++ )
      {
        if ( checkBevel && sides[index[2]].bevel )
          continue;

        planeNums[2] = sides[index[2]].planenum;
        if ( planeNums[2] == planeNums[1] || planeNums[2] == planeNums[0] )
          continue;
        ExpandPlaneForCapsule(MAP_PLANE(planeNums[2])->normal, planes[2], capsuleRadius, capsuleOffsetZ);

        if ( IntersectPlanes(planePtrs, point) )
        {
          SnapPointToIntersectingPlanes(planePtrs, point, SNAP_GRID_SIZE, SNAP_EPSILON);
          numPoints = addPointFn(brush, capsuleRadius, capsuleOffsetZ, planeNums, point, numPoints);
        }
      }
    }
  }

  return numPoints;
}


static int PointListContains(vec3_t *points, int numPoints, const float *point)
{
  int i;

  for ( i = 0; i < numPoints; i++ )
  {
    if ( Vec3CompareEpsilon(points[i], point, ON_EPSILON) )
      return 1;
  }
  return 0;
}


/*
================
FilterPointsOnPlane

Filters brush vertex points to find those that lie on a specific plane.
A point lies on a plane if one of its 3 generating plane indices matches.

Point buffer layout (per point, 6 ints):
  [0-2] = xyz coordinates (3 floats)
  [3-5] = plane indices that form this vertex (3 ints)
================
*/
static int FilterPointsOnPlane(int numPoints, int targetPlaneIdx, BrushPoint_t *pointsBuffer, vec3_t *outputBuffer, int maxOutput)
{
  int currentOutput;
  int i, j;
  int isDuplicate;

  currentOutput = 0;
  for ( i = 0; i < numPoints; i++ )
  {
    /* check if this point was formed by the target plane */
    if ( targetPlaneIdx != pointsBuffer[i].planeIndices[0] &&
         targetPlaneIdx != pointsBuffer[i].planeIndices[1] &&
         targetPlaneIdx != pointsBuffer[i].planeIndices[2] )
      continue;

    /* check for duplicate points in output */
    isDuplicate = PointListContains(outputBuffer, currentOutput, pointsBuffer[i].xyz);
    if ( isDuplicate )
      continue;

    /* add point to output */
    if ( currentOutput == maxOutput )
      Error("Winding point limit (%i) exceeded on brush face", maxOutput);

    VectorCopy(pointsBuffer[i].xyz, outputBuffer[currentOutput]);
    currentOutput++;
  }

  return currentOutput;
}


/* retail 0x403db0: projection axes of a plane normal (inlined where used) */
static void PlaneProjectionAxes(const float *normal, int *axisI, int *axisJ)
{
  int major;

  major = 0;
  if ( fabs(normal[0]) < fabs(normal[1]) )
    major = 1;
  if ( fabs(normal[major]) < fabs(normal[2]) )
    major = 2;
  *axisI = ~major & 1;
  *axisJ = ~major & 2;
}


/* retail 0x403e00: signed 2D area of three points (inlined where used) */
static float SignedArea2D(const float *p0, const float *p1, const float *p2, int i, int j)
{
  return (p0[i] - p2[i]) * p1[j] + (p1[i] - p0[i]) * p2[j] + (p2[i] - p1[i]) * p0[j];
}


/*
================
ReplacePointInWinding

Replaces a point in a winding polygon based on axis comparison.
Used by AddPointToWinding when the new point lies on an edge.
================
*/
static void ReplacePointInWinding(winding_t *w, float *point, int i, int j, int index0, int index1)
{
  int axis;
  float d0;
  float d1;

#line 462
  Assert( w->p[index0][i] != w->p[index1][i] || w->p[index0][j] != w->p[index1][j] );

  d0 = w->p[index1][i] - w->p[index0][i];
  d1 = w->p[index1][j] - w->p[index0][j];
  if ( fabs(d0) >= fabs(d1) )
    axis = i;
  else
  {
    axis = j;
    d0 = d1;
  }

  if ( d0 > 0.0f )
  {
#line 479
    Assert( w->p[index0][axis] < w->p[index1][axis] );
    if ( point[axis] < w->p[index0][axis] )
      VectorCopy(point, w->p[index0]);
    else if ( point[axis] > w->p[index1][axis] )
      VectorCopy(point, w->p[index1]);
  }
  else
  {
#line 487
    Assert( w->p[index0][axis] > w->p[index1][axis] );
    if ( point[axis] > w->p[index0][axis] )
      VectorCopy(point, w->p[index0]);
    else if ( point[axis] < w->p[index1][axis] )
      VectorCopy(point, w->p[index1]);
  }
}


/*
================
AddPointToWinding

Inserts a new point into a winding polygon in the correct sorted position.
Uses 2D signed area to find the best insertion edge.
================
*/
static void AddPointToWinding(winding_t *w, float *newPoint, int i, int j)
{
  int bestIndex;
  int k, prev;
  float best, area;

  bestIndex = -1;
  best = FLT_MAX;
  for ( k = 0, prev = w->numpoints - 1; k < w->numpoints; prev = k++ )
  {
    float *p0 = w->p[k];
    float *p1 = w->p[prev];
    area = SignedArea2D(p0, p1, newPoint, j, i);
    if ( best > area )
    {
      best = area;
      bestIndex = k;
    }
  }
#line 516
  Assert( bestIndex >= 0 );

  if ( best >= -0.001f )
  {
    if ( best <= 0.001f )
      ReplacePointInWinding(w, newPoint, i, j, (bestIndex + w->numpoints - 1) % w->numpoints, bestIndex);
  }
  else
  {
    memmove(w->p[bestIndex + 1], w->p[bestIndex], (w->numpoints - bestIndex) * sizeof(vec3_t));
    VectorCopy(newPoint, w->p[bestIndex]);
    w->numpoints++;
  }
}


/*
================
GetWindingFromPoints

Creates a winding polygon from brush vertex points for a specific plane.

Process:
  1. Filter points that lie on this plane (FilterPointsOnPlane)
  2. Allocate winding for the filtered points
  3. Add points to winding in sorted order (AddPointToWinding)
  4. Check if winding is non-degenerate (WindingLargestTriangleArea)
  5. Ensure winding orientation matches plane normal (reverse if needed)
================
*/
static winding_t * GetWindingFromPoints(BrushPoint_t *pointBuffer, int planeIdx, int numPoints)
{
  plane_t *plane;
  int sortByX, sortAxis2;
  winding_t *w;
  vec3_t filteredPoints[MAX_POINTS_ON_WINDING];
  vec4_t computedNormal;
  int triVertex0, triVertex1, triVertex2;
  int filteredCount;
  int i;

  /* filter points that lie on this plane */
  filteredCount = FilterPointsOnPlane(numPoints, planeIdx, pointBuffer, filteredPoints, MAX_POINTS_ON_WINDING);
  if ( filteredCount < 3 )
    return NULL;

  /* get plane normal and determine sort axes */
  PlaneProjectionAxes(mapplanes[planeIdx].normal, &sortByX, &sortAxis2);
  plane = MAP_PLANE(planeIdx);

  /* allocate w */
  w = AllocWinding(filteredCount);
#line 550
  AssertFatal( w->numpoints == 0 );

  /* copy first 2 points */
  VectorCopy(filteredPoints[0], w->p[0]);
  VectorCopy(filteredPoints[1], w->p[1]);
  w->numpoints = 2;

  /* add remaining points in sorted order */
  for ( i = 2; i < filteredCount; i++ )
    AddPointToWinding(w, filteredPoints[i], sortByX, sortAxis2);

  /* check if w is non-degenerate */
  if ( WindingLargestTriangleArea(w, plane->normal, &triVertex0, &triVertex1, &triVertex2) < 0.001f )
  {
    FreeWinding(w);
    return NULL;
  }

  /* check orientation — reverse if computed normal opposes plane normal */
  PlaneFromPoints(computedNormal, w->p[triVertex0], w->p[triVertex1], w->p[triVertex2]);

  if ( Vec3Dot(computedNormal, plane->normal) < 0.0f )
  {
    winding_t *reversed = ReverseWinding(w);
    FreeWinding(w);
    w = reversed;
  }

  return w;
}


/*
================
CreateBrushWindings

Processes a brush and creates windings for all sides.
This is the main entry point for brush geometry processing.

Process:
  1. Call BrushToPoints to compute all vertex points from plane intersections
  2. If fewer than 4 points, brush is degenerate - return 0
  3. For each non-beveled side:
     a. Create winding from points (GetWindingFromPoints)
     b. Store winding in side
     c. Verify winding lies on plane (CheckWindingInPlane)
  4. Add brush to BSP tree (BoundBrush)
================
*/
int CreateBrushWindings(bspbrush_t *brush)
{
  int numPoints;
  winding_t *w;
  int sideIndex;

  /* compute all vertex points from plane intersections */
  numPoints = BrushToPoints(brush, brush->sides, brush->sideCount, 0.0f, 0.0f, qtrue, AddBrushPoint);

  /* degenerate brush - fewer than 4 points */
  if ( numPoints < MIN_BRUSH_POINTS )
  {
    return 0;
  }

  /* walk the list of brush sides */
  for ( sideIndex = 0; sideIndex < brush->sideCount; ++sideIndex )
  {
#line 589
    Assert( brush->sides[sideIndex].winding == NULL );
    /* skip bevel sides */
    if ( !brush->sides[sideIndex].bevel )
    {
      /* create winding from computed points */
      brush->sides[sideIndex].winding = GetWindingFromPoints((BrushPoint_t *)g_brushPoints, brush->sides[sideIndex].planenum, numPoints);
      CheckWindingInPlane(brush->sides[sideIndex].winding, mapplanes[brush->sides[sideIndex].planenum].normal, mapplanes[brush->sides[sideIndex].planenum].dist);
    }
  }

  /* find brush bounds */
  return BoundBrush(brush);
}


/*
================
FilterBrushIntoTree_r

Recursively filters a brush into BSP tree. At each internal node,
the brush is split by the node's plane and the resulting pieces
are filtered into the appropriate child nodes.
At leaf nodes (planeNum == -1), the brush is added to the leaf's brush list.
================
*/
static int FilterBrushIntoTree_r(bspbrush_t *brush, node_t *node)
{
  bspbrush_t *front, *back;
  int c;

  if ( !brush )
    return 0;

  /* add it to the leaf list */
  if ( node->planenum == PLANENUM_LEAF )
  {
    brush->next = node->brushlist;
    node->brushlist = brush;

    if ( !brush->opaque )
    {
      if ( brush->hasPortals )
        node->opaque = 1;
    }
    return 1;
  }

  /* split it by the node plane */
  SplitBrush(brush, node->planenum, &front, &back);
  FreeBrush(brush);

  c = 0;
  c += FilterBrushIntoTree_r(front, node->children[0]);
  c += FilterBrushIntoTree_r(back, node->children[1]);

  return c;
}


/*
================
FilterDetailBrushesIntoTree

Fragments all detail brushes into the structural BSP leafs.
================
*/
void FilterDetailBrushesIntoTree(entity_t *entity, tree_t *tree)
{
  bspbrush_t *b;
  int c_unique;
  int c_clusters;
  bspbrush_t *newb;
  int r;
  int sideIdx;
  side_t *sides;

  qprintf("----- FilterDetailBrushesIntoTree -----\n");
  b = entity->brushes;
  c_unique = 0;
  for ( c_clusters = 0; b; b = b->next )
  {
    if ( b->opaque )  /* detail brush */
    {
      ++c_unique;
      newb = CopyBrush(b);
      r = FilterBrushIntoTree_r(newb, tree->headnode);
      c_clusters += r;
      /* mark visible sides if brush reached any leaves */
      if ( r )
      {
        sides = b->sides;
        for ( sideIdx = 0; sideIdx < b->sideCount; ++sideIdx )
        {
          if ( sides[sideIdx].winding )
            sides[sideIdx].visible = 1;
        }
      }
    }
  }
  qprintf("%5i detail brushes\n", c_unique);
  return qprintf("%5i cluster references\n", c_clusters);
}


/*
================
FilterStructuralBrushesIntoTree

Iterates through all brushes in the entity and filters structural brushes
(opaque == 0) into the BSP tree. Detail brushes are skipped.

For each structural brush:
1. Copy the brush (since filtering may split it)
2. Call FilterBrushIntoTree_r to distribute through BSP
3. Mark brush sides that have windings as visible
================
*/
void FilterStructuralBrushesIntoTree(entity_t *entity, tree_t *tree)
{
  bspbrush_t *b;
  int brushCount;
  int fragmentCount;
  bspbrush_t *brushCopy;
  int filterResult;
  int sideIdx;
  side_t *sides;

  qprintf("----- FilterStructuralBrushesIntoTree -----\n");
  b = entity->brushes;
  brushCount = 0;

  for ( fragmentCount = 0; b; b = b->next )
  {
    /* only process structural brushes (opaque == 0) */
    if ( !b->opaque )
    {
      ++brushCount;

      brushCopy = CopyBrush(b);
      filterResult = FilterBrushIntoTree_r(brushCopy, tree->headnode);
      fragmentCount += filterResult;

      /* if brush reached any leaves, mark sides as visible */
      if ( filterResult )
      {
        sides = b->sides;
        for ( sideIdx = 0; sideIdx < b->sideCount; ++sideIdx )
        {
          if ( sides[sideIdx].winding )
            sides[sideIdx].visible = 1;
        }
      }
    }
  }

  qprintf("%5i structural brushes\n", brushCount);
  return qprintf("%5i cluster references\n", fragmentCount);
}


float BrushVolume(bspbrush_t *brush)
{
	int			i;
	winding_t	*w;
	vec3_t		corner;
	float		d, area, volume;
	plane_t		*plane;

	if (!brush)
		return 0;

	// grab the first valid point as the corner

	w = NULL;
	for (i=0 ; i<brush->sideCount ; i++)
	{
		w = brush->sides[i].winding;
		if (w)
			break;
	}
	if (!w)
		return 0;
	VectorCopy (w->p[0], corner);

	// make tetrahedrons to all other faces

	volume = 0;
	for ( ; i<brush->sideCount ; i++)
	{
		w = brush->sides[i].winding;
		if (!w)
			continue;
		plane = &mapplanes[brush->sides[i].planenum];
		d = -(Vec3Dot (corner, plane->normal) - plane->dist);
		area = WindingArea (w);
		volume += d*area;
	}

	volume /= 3;
	return volume;
}


int WriteBspBrushMap(char *name, bspbrush_t *list)
{
  FILE *f;
  side_t *s;
  int i;
  winding_t *w;

  /* note it */
  _printf("writing %s\n", name);

  /* open the map file */
  f = fopen(name, "wb");
  if ( !f )
    Error("Can't write %s\b", name);

  fprintf(f, "{\n\"classname\" \"worldspawn\"\n");

  for ( ; list; list = list->next )
  {
    fprintf(f, "{\n");
    for ( i = 0, s = list->sides; i < list->sideCount; i++, s++ )
    {
      w = BaseWindingForPlane(MAP_PLANE(s->planenum)->normal, MAP_PLANE(s->planenum)->dist);
      fprintf(f, "( %i %i %i ) ", (int)w->p[0][0], (int)w->p[0][1], (int)w->p[0][2]);
      fprintf(f, "( %i %i %i ) ", (int)w->p[1][0], (int)w->p[1][1], (int)w->p[1][2]);
      fprintf(f, "( %i %i %i ) ", (int)w->p[2][0], (int)w->p[2][1], (int)w->p[2][2]);
      fprintf(f, "%s 0 0 0 1 1\n", s->shaderInfo->name);
      FreeWinding(w);
    }
    fprintf(f, "}\n");
  }
  fprintf(f, "}\n");

  return fclose(f);
}


/*
================
AllocTree

Allocates and initializes a BSP tree structure.
================
*/
tree_t *AllocTree()
{
  tree_t *tree;

  tree = malloc(sizeof(*tree));
  memset(tree, 0, sizeof(*tree));
  ClearBounds(tree->mins, tree->maxs);

  return tree;
}


/*
================
AllocNode

Allocates and zero-initializes a BSP node.
================
*/
node_t *AllocNode()
{
  node_t *node;

  node = malloc(sizeof(*node));
  memset(node, 0, sizeof(*node));

  return node;
}


/*
================
WindingIsTiny

Tests if a winding would be crunched out of existence by vertex snapping.
Returns 1 (true) if fewer than 3 edges have length > EDGE_LENGTH (0.2).
================
*/
int WindingIsTiny(winding_t *w)
{
  int i, j;
  vec_t len;
  vec3_t delta;
  int edges;

  edges = 0;
  for ( i = 0; i < w->numpoints; i++ )
  {
    j = i == w->numpoints - 1 ? 0 : i + 1;
    VectorSubtract(w->p[j], w->p[i], delta);
    len = (vec_t)VectorLength(delta);
    if ( len > EDGE_LENGTH )
    {
      if ( ++edges == 3 )
        return 0;
    }
  }
  return 1;
}


/*
================
WindingIsHuge

Returns true if the winding still has one of the points
from basewinding for plane (outside MIN/MAX_WORLD_COORD).
================
*/
int WindingIsHuge(winding_t *w)
{
  int i, j;

  for ( i = 0; i < w->numpoints; i++ )
  {
    for ( j = 0; j < 3; j++ )
      if ( w->p[i][j] <= MIN_WORLD_COORD || w->p[i][j] >= MAX_WORLD_COORD )
        return 1;
  }
  return 0;
}


/*
================
BrushMostlyOnSide

Determines which side of a plane a brush is mostly on.
Returns 1 (front) or 2 (back).
================
*/
int BrushMostlyOnSide(bspbrush_t *brush, float *plane)
{
  int i, j;
  winding_t *w;
  vec_t d, max;
  int side;

  max = 0;
  side = PSIDE_FRONT;
  for ( i = 0; i < brush->sideCount; i++ )
  {
    w = brush->sides[i].winding;
    if ( !w )
      continue;
    for ( j = 0; j < w->numpoints; j++ )
    {
      float *p = w->p[j];
      d = p[0] * plane[0] + p[2] * plane[2] + p[1] * plane[1] - plane[3];
      if ( d > max )
      {
        max = d;
        side = PSIDE_FRONT;
      }
      if ( -d > max )
      {
        max = -d;
        side = PSIDE_BACK;
      }
    }
  }
  return side;
}


/*
================
SplitBrush

Splits a brush by a plane into front and back brushes.
================
*/
void SplitBrush(bspbrush_t *brush, int planeIdx, bspbrush_t **frontBrush, bspbrush_t **backBrush)
{
  bspbrush_t *b[2];
  int i, j;
  winding_t *w, *cw[2], *midwinding;
  float *plane;
  plane_t *plane2;
  side_t *s, *cs;
  float d, d_front, d_back;
  size_t newBrushSize;
  bspbrush_t *nb;

  *backBrush = NULL;
  *frontBrush = NULL;
  plane = MAP_PLANE(planeIdx)->normal;

  /* check all points */
  d_front = d_back = 0;
  for ( i = 0; i < brush->sideCount; i++ )
  {
    w = brush->sides[i].winding;
    if ( !w )
      continue;
    for ( j = 0; j < w->numpoints; j++ )
    {
      float *p = w->p[j];
      d = p[0] * plane[0] + p[1] * plane[1] + p[2] * plane[2] - plane[3];
      if ( d > 0 && d > d_front )
        d_front = d;
      if ( d < 0 && d < d_back )
        d_back = d;
    }
  }

  if ( d_front < 0.1 )
  {
    /* only on back */
    *backBrush = CopyBrush(brush);
    return;
  }
  if ( d_back > -0.1 )
  {
    /* only on front */
    *frontBrush = CopyBrush(brush);
    return;
  }

  /* create a new winding from the split plane */
  w = BaseWindingForPlane((float *)plane, plane[3]);
  for ( i = 0; i < brush->sideCount && w; i++ )
  {
    plane2 = MAP_PLANE(brush->sides[i].planenum ^ 1);
    ChopWindingInPlace(&w, plane2->normal, plane2->dist, 0.0);
  }

  if ( !w || WindingIsTiny(w) )
  {
    /* the brush isn't really split */
    int side = BrushMostlyOnSide(brush, plane);
    if ( side == PSIDE_FRONT )
      *frontBrush = CopyBrush(brush);
    if ( side == PSIDE_BACK )
      *backBrush = CopyBrush(brush);
    return;
  }

  if ( WindingIsHuge(w) )
    qprintf("WARNING: huge winding\n");
  midwinding = w;

  /* split it for real */
  for ( i = 0; i < 2; i++ )
  {
    b[i] = AllocBrush(brush->sideCount + 1);
    memcpy(b[i], brush, sizeof(bspbrush_t));
    b[i]->sideCount = 0;
    b[i]->next = NULL;
    b[i]->original = brush->original;
  }

  /* split all the current windings */
  for ( i = 0; i < brush->sideCount; i++ )
  {
    s = &brush->sides[i];
    w = s->winding;
    if ( !w )
      continue;
    ClipWindingEpsilon(w, (float *)plane, plane[3], 0.0, &cw[0], &cw[1], 0);
    for ( j = 0; j < 2; j++ )
    {
      if ( !cw[j] )
        continue;
      cs = &b[j]->sides[b[j]->sideCount];
      b[j]->sideCount++;
      memcpy(cs, s, sizeof(side_t));
      cs->winding = cw[j];
    }
  }

  /* see if we have valid polygons on both sides */
  for ( i = 0; i < 2; i++ )
  {
    BoundBrush(b[i]);
    for ( j = 0; j < 3; j++ )
    {
      if ( b[i]->mins[j] < MIN_WORLD_COORD || b[i]->maxs[j] > MAX_WORLD_COORD )
      {
        qprintf("bogus brush after clip\n");
        break;
      }
    }
    if ( b[i]->sideCount < 3 || j < 3 )
    {
      FreeBrush(b[i]);
      b[i] = NULL;
    }
  }

  if ( !(b[0] && b[1]) )
  {
    if ( !b[0] && !b[1] )
      qprintf("split removed brush\n");
    else
      qprintf("split not on both sides\n");
    if ( b[0] )
    {
      FreeBrush(b[0]);
      *frontBrush = CopyBrush(brush);
    }
    if ( b[1] )
    {
      FreeBrush(b[1]);
      *backBrush = CopyBrush(brush);
    }
    return;
  }

  /* add the midwinding to both sides */
  for ( i = 0; i < 2; i++ )
  {
    cs = &b[i]->sides[b[i]->sideCount];
    b[i]->sideCount++;
    cs->planenum = planeIdx ^ i ^ 1;
    cs->shaderInfo = NULL;
    cs->materialName = NULL;
    if ( i == 0 )
      cs->winding = CopyWinding(midwinding);
    else
      cs->winding = midwinding;
  }

  /* check for tiny volumes */
  for ( i = 0; i < 2; i++ )
  {
    if ( BrushVolume(b[i]) < 1.0 )
    {
      FreeBrush(b[i]);
      b[i] = NULL;
    }
  }

  *frontBrush = b[0];
  *backBrush = b[1];
}


/*
================
TestBrushAgainstPlane

Tests which side of a plane a brush lies on.
Returns: 0 = front, 1 = back, 2 = on-plane, 3 = spanning.
================
*/
int TestBrushAgainstPlane(bspbrush_t *brush, float *normal, float dist, float epsilon)
{
  int i, j;
  winding_t *w;
  float d;
  int anyFront, anyBack;
  int allOnPlane;

  anyFront = 0;
  anyBack = 0;

  for ( i = 0; i < brush->sideCount; i++ )
  {
    w = brush->sides[i].winding;
    if ( !w )
      continue;

#line 1151
    Assert( w->numpoints );
    allOnPlane = 1;
    /* classify each point against the plane */
    for ( j = 0; j < w->numpoints; j++ )
    {
      d = Vec3Dot(w->p[j], normal) - dist;
      if ( d > epsilon )
      {
        if ( anyBack )
          return 3;
        anyFront = 1;
        allOnPlane = 0;
      }
      else if ( d < -epsilon )
      {
        if ( anyFront )
          return 3;
        anyBack = 1;
        allOnPlane = 0;
      }
    }
    if ( allOnPlane )
      return 2;
  }

  /* assert: at least one side should be front or back */
#line 1176
  AssertVar( anyFront || anyBack, brush->sideCount, "%i" );
  return anyFront == 0;
}


/*
================
BrushPointsAllInsidePlanes

Tests if all given points lie inside (or on) all non-bevel planes
of a brush, expanded for capsule collision.
Returns 1 if all points are inside, 0 if any point is outside.
================
*/
static int BrushPointsAllInsidePlanes(bspbrush_t *brush, int numPoints, float capsRadius, float capsHeight, vec3_t *pointsBuffer)
{
  float expandedPlane[4];
  int i, j;

  for ( i = 0; i < brush->sideCount; i++ )
  {
    if ( brush->sides[i].bevel )
      continue;

    ExpandPlaneForCapsule(MAP_PLANE(brush->sides[i].planenum)->normal, expandedPlane, capsRadius, capsHeight);

    /* check each point against this plane */
    for ( j = 0; j < numPoints; j++ )
    {
      if ( Vec3Dot(pointsBuffer[j], expandedPlane) - expandedPlane[3] > ON_EPSILON )
        return 0;  /* point outside this plane */
    }
  }

  return 1;  /* all points inside all planes */
}


/*
================
FilterBrushPointsAndTestBrushes

Filters brush points that are relevant to a specific side (sideIndex),
then tests if ANY neighbor brush fully contains all those points.
Returns 1 if a neighbor contains all filtered points (side is redundant).
================
*/
static int FilterBrushPointsAndTestBrushes(int sideIndex, int numPoints, float capsRadius, float capsHeight, bspbrush_t **neighbors, int numNeighbors)
{
  vec3_t newBrushPts[MAX_BRUSH_POINTS];
  unsigned int newBrushPtCount;
  int sideBit, sideWord;
  int i;

  sideWord = sideIndex >> 5;
  sideBit = 1 << (sideIndex & 31);
  newBrushPtCount = 0;

  /* keep the points that lie on this side only */
  for ( i = 0; i < numPoints; i++ )
  {
    if ( ((BrushSidePoint_t *)g_brushPoints)[i].behindBits[sideWord] & sideBit )
      continue;
    if ( ((BrushSidePoint_t *)g_brushPoints)[i].sideCount > 1 )
      continue;
    if ( ((BrushSidePoint_t *)g_brushPoints)[i].sideCount && !(((BrushSidePoint_t *)g_brushPoints)[i].sideBits[sideWord] & sideBit) )
      continue;

#line 1232
    Assert( newBrushPtCount < ARRAY_COUNT( newBrushPts ) );
    VectorCopy(((BrushSidePoint_t *)g_brushPoints)[i].xyz, newBrushPts[newBrushPtCount]);
    newBrushPtCount++;
  }

  /* the side is redundant if a neighbor brush contains all of them */
  for ( i = 0; i < numNeighbors; i++ )
  {
    if ( BrushPointsAllInsidePlanes(neighbors[i], newBrushPtCount, capsRadius, capsHeight, newBrushPts) )
      return 1;
  }
  return 0;
}


/*
================
CountPointsOnSides

Counts how many brush points lie on each side (total and solo).
totalPoints[i] = total points touching side i
soloPoints[i]  = points touching ONLY side i (no other sides)
================
*/
static void CountPointsOnSides(int *totalPoints, int *soloPoints, int numSides, int numPoints)
{
  int ptIdx;
  int sideIdx;
  int *pointEntry;

  memset(soloPoints, 0, numSides * sizeof(int));
  memset(totalPoints, 0, numSides * sizeof(int));

  for (ptIdx = 0; ptIdx < numPoints; ptIdx++)
  {
    pointEntry = g_brushPoints + ptIdx * BRUSH_POINT_STRIDE + BRUSH_POINT_DATA_OFS;
    if (!*pointEntry)  /* point doesn't touch any side */
      continue;

    /* count which sides this point touches */
    for (sideIdx = 0; sideIdx < numSides; sideIdx++)
    {
      if (POINT_SIDE_WORD(pointEntry, sideIdx) & SIDE_BIT(sideIdx))
      {
        ++totalPoints[sideIdx];
        if (*pointEntry == 1)  /* point touches exactly one side (solo) */
        {
          ++soloPoints[sideIdx];
          break;
        }
      }
    }
  }
}


/*
================
CullSideFromPoints

Removes a side from all point entries in the point buffer
and updates the solo/total point counts accordingly.
When a point's side count drops to 1, increment soloPointsCulled for its remaining side.
When a point's side count drops to 0, decrement soloPointsCulled for the culled side.
================
*/
static void CullSideFromPoints(int numPoints, int culledSideIndex, int *soloPointsCulled, int *totalPointsCulled, int numSides)
{
  int sideBit;
  int *pointEntry;
  int bitmask;
  int remainingSide;
  int wordIdx;

  wordIdx = culledSideIndex >> 5;
  sideBit = SIDE_BIT(culledSideIndex);

  if ( numPoints > 0 )
  {
    for (pointEntry = g_brushPoints + BRUSH_POINT_DATA_OFS; numPoints > 0; numPoints--, pointEntry += BRUSH_POINT_STRIDE)
    {
      if (!*pointEntry)  /* point is inactive */
        continue;

      bitmask = pointEntry[wordIdx + 1];
      if (!(bitmask & sideBit))  /* point doesn't touch the culled side */
        continue;

      /* remove the culled side from this point */
      pointEntry[wordIdx + 1] = bitmask & ~sideBit;
      --*pointEntry;
      --totalPointsCulled[culledSideIndex];

      if (!*pointEntry)
      {
        /* point no longer touches any side — was solo on culled side */
        --soloPointsCulled[culledSideIndex];
        continue;
      }

      if (*pointEntry == 1)  /* point now touches exactly one side (became solo) */
      {
        /* find which side it now belongs to */
        for (remainingSide = 0; remainingSide < numSides; remainingSide++)
        {
          if (POINT_SIDE_WORD(pointEntry, remainingSide) & SIDE_BIT(remainingSide))
          {
            ++soloPointsCulled[remainingSide];
            break;
          }
        }
      }
    }
  }
#line 1317
  AssertFatal( soloPointsCulled[culledSideIndex] == 0 );
#line 1318
  AssertFatal( totalPointsCulled[culledSideIndex] == 0 );
}


/*
================
FindNextSoloSide

Finds the next side index (after startSide) that has solo points.
Returns -1 if no more sides with solo points exist.
================
*/
static int FindNextSoloSide(int numSides, int *soloPointsCulled, int startSide)
{
  int sideIndex;

  for (sideIndex = startSide + 1; sideIndex < numSides; sideIndex++)
  {
#line 1328
    Assert( soloPointsCulled[sideIndex] >= 0 );
    if (soloPointsCulled[sideIndex] > 0)
      return sideIndex;
  }
  return -1;
}


int RemoveRedundantBrushPlanes(bspbrush_t *brush, bspbrush_t **neighbors, int numNeighbors, float capsRadius, float capsHeight, char passIndex, char *redundancyFlags)
{
  int ptCount;
  int numSides;
  int sideIdx;
  int totalPoints[MAX_COLLISION_SIDES];
  int soloPoints[MAX_COLLISION_SIDES];
  int redundantCount;

  /* compute brush points with capsule expansion */
  ptCount = BrushToPoints(
         brush,
         brush->collisionSides,
         brush->collisionSideCount,
         capsRadius,
         capsHeight,
         qfalse,
         AddBrushPointCapsule);

  /* assert: need at least 4 points for a valid brush */
#line 1345
  AssertVar( ptCount >= 4, ptCount, "%i" );

  /* count how many points touch each side */
  numSides = brush->collisionSideCount;
  CountPointsOnSides(totalPoints, soloPoints, numSides, ptCount);

  /* iterate through sides that have solo points (starting after 6 bbox sides) */
  redundantCount = 0;
  for ( sideIdx = FindNextSoloSide(numSides, soloPoints, 5); sideIdx >= 0; sideIdx = FindNextSoloSide(brush->collisionSideCount, soloPoints, sideIdx) )
  {
    if ( redundancyFlags[sideIdx] != passIndex )
      continue;

    if ( !FilterBrushPointsAndTestBrushes(sideIdx, ptCount, capsRadius, capsHeight, neighbors, numNeighbors) )
      continue;

    /* side is redundant */
    redundantCount++;
    redundancyFlags[sideIdx]++;
    CullSideFromPoints(ptCount, sideIdx, soloPoints, totalPoints, brush->collisionSideCount);
    sideIdx = 5;  /* restart search from beginning */
  }

  return redundantCount;
}


/*
================
RemoveRedundantCollisionPlanes

Removes collision planes from a brush that are fully covered by
neighbor brushes. Runs up to 2 passes with different capsule sizes
(sphere-only and sphere+capsule). After marking redundant sides,
compacts the collision sides array by removing marked entries.
================
*/
static void RemoveRedundantCollisionPlanes(bspbrush_t *brush, bspbrush_t **neighbors, int numNeighbors)
{
  /* capsule size pairs: pass 0 = sphere-only, pass 1 = player capsule */
  float capsuleParams[2][2] = { { 0.0f, 0.0f }, { PLAYER_CAPSULE_RADIUS, PLAYER_CAPSULE_HALFHEIGHT } };
  char sideFlags[MAX_COLLISION_SIDES];
  int redundantCount;
  char numPasses;
  unsigned char passIdx;
  int usedSideIndex, sideIndex;

  memset(sideFlags, 0, brush->collisionSideCount);
  redundantCount = 0;
  numPasses = 0;

  for ( passIdx = 0; passIdx < 2; passIdx++ )
  {
    if ( !(brushMethod & (1 << passIdx)) )
      continue;

    redundantCount = RemoveRedundantBrushPlanes(brush, neighbors, numNeighbors,
               capsuleParams[passIdx][0], capsuleParams[passIdx][1], numPasses, sideFlags);
    if ( !redundantCount )
      return;
    numPasses++;
  }

  /* if collision sides are inline (same as brush sides), separate them */
  if ( brush->collisionSides == brush->sides )
  {
#line 1406
    AssertMsg( brush->collisionSideCount == brush->sideCount, va("%i != %i", brush->collisionSideCount, brush->sideCount) );
    brush->collisionSides = malloc(sizeof(side_t) * brush->collisionSideCount);
    memcpy(brush->collisionSides, brush->sides, sizeof(side_t) * brush->collisionSideCount);
  }

  /* compact: remove marked sides by shifting non-redundant ones down */
  usedSideIndex = FIRST_NON_BBOX_SIDE;
  for ( sideIndex = FIRST_NON_BBOX_SIDE; sideIndex < brush->collisionSideCount; sideIndex++ )
  {
    if ( sideFlags[sideIndex] == numPasses )
      continue;  /* redundant side */

    if ( usedSideIndex != sideIndex )
    {
#line 1418
      AssertFatal( brush->collisionSides != brush->sides );
#line 1419
      AssertFatal( usedSideIndex < sideIndex );
      brush->collisionSides[usedSideIndex] = brush->collisionSides[sideIndex];
    }
    usedSideIndex++;
  }

#line 1424
  AssertFatal( usedSideIndex == brush->collisionSideCount - redundantCount );
  brush->collisionSideCount -= redundantCount;
  c_removedBrushSides += redundantCount;
}


/*
================
AddBevelSideForNeighbor

Checks if a neighbor brush side should be added as a bevel plane
to the reference brush. If the neighbor's plane clips some winding
points of the ref brush (but doesn't fully contain them), adds
the plane as a new collision side.
================
*/
static void AddBevelSideForNeighbor(int neighborSideIdx, bspbrush_t *refBrush, bspbrush_t *neighborBrush)
{
  side_t *newSides;
  shaderInfo_t *shaderInfo;
  char *materialName;
  plane_t *plane;
  winding_t *w;
  int planenum, numpoints, onPlaneCount;
  int needsBevel;
  int i, j;
  float d;

  if ( refBrush->collisionSideCount == MAX_COLLISION_SIDES )
    return;

  planenum = neighborBrush->collisionSides[neighborSideIdx].planenum;
  shaderInfo = (shaderInfo_t *)neighborBrush->collisionSides[neighborSideIdx].shaderInfo;
  materialName = (char *)neighborBrush->collisionSides[neighborSideIdx].materialName;
  plane = MAP_PLANE(planenum);

  /* the neighbor's plane has to touch an edge of a side without cutting the brush */
  needsBevel = 0;
  for ( i = 0; i < refBrush->sideCount; i++ )
  {
    if ( (refBrush->sides[i].planenum ^ planenum) <= 1 )
      return;

    w = refBrush->sides[i].winding;
    if ( w )
    {
      numpoints = w->numpoints;
      onPlaneCount = 0;
      for ( j = 0; j < numpoints; j++ )
      {
        d = Vec3Dot(w->p[j], plane->normal) - plane->dist;
        if ( d > ON_EPSILON )
          return;
        if ( d > -ON_EPSILON )
          onPlaneCount++;
      }
      if ( onPlaneCount >= 2 )
      {
        if ( onPlaneCount == numpoints )
          return;
        needsBevel = 1;
      }
    }
  }
  if ( !needsBevel )
    return;

  newSides = (side_t *)malloc(sizeof(side_t) * (refBrush->collisionSideCount + 1));
  memcpy(newSides, refBrush->collisionSides, sizeof(side_t) * refBrush->collisionSideCount);
  if ( refBrush->collisionSides != refBrush->sides )
    free(refBrush->collisionSides);
  refBrush->collisionSides = newSides;

  memset(&refBrush->collisionSides[refBrush->collisionSideCount], 0, sizeof(side_t));
  refBrush->collisionSides[refBrush->collisionSideCount].planenum = planenum;
  refBrush->collisionSides[refBrush->collisionSideCount].shaderInfo = shaderInfo;
  refBrush->collisionSides[refBrush->collisionSideCount].materialName = materialName;
  refBrush->collisionSides[refBrush->collisionSideCount].bevel = 1;
  refBrush->collisionSideCount++;
}


/*
================
AddNeighborBevelsForBrushPair

Adds bevel sides between a pair of neighboring brushes.
Processes both directions: brush[0]->brush[1] and brush[1]->brush[0].
brushPair[0] and brushPair[1] are the two brush pointers.
================
*/
static void AddNeighborBevelsForBrushPair(bspbrush_t **brushPair)
{
  int dir;
  int sideIdx;

  /* process both directions: brush[0]→brush[1] then brush[1]→brush[0] */
  for (dir = 0; dir < 2; dir++)
  {
    /* skip 6 axial bbox sides */
    for (sideIdx = FIRST_NON_BBOX_SIDE; sideIdx < brushPair[dir]->collisionSideCount; sideIdx++)
      AddBevelSideForNeighbor(sideIdx, brushPair[1 - dir], brushPair[dir]);
  }
}


/*
================
BrushBoundsOverlap

Tests if two brush bounding boxes overlap within an epsilon tolerance.
================
*/
static int BrushBoundsOverlap(bspbrush_t *b1, bspbrush_t *b2, float epsilon)
{
  int axis;

  /* check overlap on each axis: b1.maxs[i]+eps >= b2.mins[i] && b2.maxs[i]+eps >= b1.mins[i] */
  for ( axis = 0; axis < 3; ++axis )
  {
    if ( b1->mins[axis] > epsilon + b2->maxs[axis] || b2->mins[axis] > epsilon + b1->maxs[axis] )
      return 0;
  }
  return 1;
}


/*
================
FindBrushNeighbors

Finds all brushes in the e that overlap with refBrush's bounds
and share the same content flags. Stores up to neighborLimit pointers.
================
*/
static int FindBrushNeighbors(entity_t *e, bspbrush_t *refBrush, bspbrush_t **neighbors, int neighborLimit)
{
  bspbrush_t *b;
  int neighborCount;

#line 1555
  Assert( refBrush );
#line 1556
  Assert( e );
#line 1557
  Assert( neighbors );
#line 1558
  Assert( neighborLimit > 0 );
  /* walk e brush list, collecting overlapping brushes */
  b = e->brushes;
  for ( neighborCount = 0; b; b = b->next )
  {
    /* same content flags, overlapping bounds, not the same brush */
    if ( b->contentFlags == refBrush->contentFlags && BrushBoundsOverlap(refBrush, b, -ON_EPSILON) && b != refBrush )
    {
#line 1571
      Assert( neighborCount < neighborLimit );
      neighbors[neighborCount++] = b;
      if ( neighborCount == neighborLimit )
        break;
    }
  }
  return neighborCount;
}


/*
================
AddBrushNeighborBevels

Adds neighbor bevel planes to each brush for collision optimization,
then removes redundant collision planes that are fully covered by neighbors.
================
*/
void AddBrushNeighborBevels(entity_t *entity, tree_t *tree)
{
  int numNeighbors;
  bspbrush_t *neighborBuffer[MAX_COLLISION_SIDES];
  double startTime, endTime;
  bspbrush_t *brushes[2];

  startTime = I_FloatTime();
  if ( !entity_num )
    printf("Adding brush neighbor bevels...\n");

  /* Phase 1: Add neighbor bevel planes to each brush */
  for ( brushes[1] = entity->brushes; brushes[1]; brushes[1] = brushes[1]->next )
  {
    /* init collision sides = brush sides (separated later if bevels are added) */
    brushes[1]->collisionSideCount = brushes[1]->sideCount;
    brushes[1]->collisionSides = brushes[1]->sides;

    if ( brushes[1]->detail )
      continue;

    for ( brushes[0] = entity->brushes; brushes[0] != brushes[1]; brushes[0] = brushes[0]->next )
    {
#line 1609
      Assert( brushes[0] );
      if ( !brushes[0]->detail && BrushBoundsOverlap(brushes[0], brushes[1], -ON_EPSILON) )
      {
        AddNeighborBevelsForBrushPair(brushes);
      }
    }
  }

  /* Phase 2: Remove redundant collision planes */
  if ( !entity_num )
    printf("Removing redundant brush collision planes...\n");

  for ( brushes[0] = entity->brushes; brushes[0]; brushes[0] = brushes[0]->next )
  {
#line 1625
    Assert( brushes[0]->collisionSideCount >= FIRST_NON_BBOX_SIDE );
    if ( brushes[0]->detail || brushes[0]->collisionSideCount == FIRST_NON_BBOX_SIDE )
      continue;

    numNeighbors = FindBrushNeighbors(entity, brushes[0], neighborBuffer, MAX_COLLISION_SIDES);
    if ( numNeighbors )
    {
      RemoveRedundantCollisionPlanes(brushes[0], neighborBuffer, numNeighbors);
#line 1636
      Assert( brushes[0]->collisionSideCount >= FIRST_NON_BBOX_SIDE );
    }
  }

  endTime = I_FloatTime();
  if ( !entity_num )
  {
    printf("removed %i brush sides\n", c_removedBrushSides);
    printf("elapsed time %.0f seconds\n", endTime - startTime);
  }
}


/*
================
RemoveRedundantBrushPlanes

Identifies and marks brush collision planes that are redundant
(their points are all contained by neighbor brushes).
Iterates through sides with solo points, testing each against neighbors.
Returns count of redundant planes removed.
================
*/


