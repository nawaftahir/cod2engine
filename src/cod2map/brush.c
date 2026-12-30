/*
brush.c - Brush operations

By Rose.
*/


#include "cod2map.h"




typedef struct
{
  vec3_t       xyz;
  unsigned int sideCount;
  int          sideBits[8];
  int          behindBits[8];
} BrushSidePoint_t;

int c_active_brushes;
int c_nodes;
int c_removedBrushSides; // original name unknown

static int g_brushPoints[MAX_BRUSH_POINTS * BRUSH_POINT_STRIDE];



int CountBrushList(bspbrush_t *brushes);

bspbrush_t *AllocBrush(int numSides);

void FreeBrush(bspbrush_t *brush);

void FreeBrushList(bspbrush_t *brushes);

bspbrush_t *CopyBrush(bspbrush_t *srcBrush);

bspbrush_t *CopyCollisionBrush(bspbrush_t *srcBrush);

int BoundBrush(bspbrush_t *brush);


static void PlaneProjectionAxes(const float *normal, int *axisI, int *axisJ);

static float SignedArea2D(const float *p0, const float *p1, const float *p2, int i, int j);

static void ReplacePointInWinding(winding_t *w, float *point, int i, int j, int index0, int index1);

static void AddPointToWinding(winding_t *w, float *newPoint, int i, int j);

float BrushVolume(bspbrush_t *brush);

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

int CountBrushList(bspbrush_t *brushes)
{
  int c;

  c = 0;
  for ( ; brushes; brushes = brushes->next )
    c++;
  return c;
}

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

void FreeBrush(bspbrush_t *brush)
{
  int i;

  for ( i = 0; i < brush->sideCount; i++ )
    if ( brush->sides[i].winding )
      FreeWinding(brush->sides[i].winding);

  if ( brush->collisionSides != brush->sides )
    free(brush->collisionSides);

  free(brush);
  if ( numthreads == 1 )
    c_active_brushes--;
}

void FreeBrushList(bspbrush_t *brushes)
{
  bspbrush_t *next;

  for ( ; brushes; brushes = next )
  {
    next = brushes->next;
    FreeBrush(brushes);
  }
}

bspbrush_t *CopyBrush(bspbrush_t *brush)
{
  size_t brushSize;
  bspbrush_t *destBrush;
  int i;

#line 143
  Assert( brush->collisionSideCount == 0 );
  Assert( brush->collisionSides == NULL );

  brushSize = sizeof(bspbrush_t) + sizeof(side_t) * brush->sideCount;
  destBrush = malloc(brushSize);
  memset(destBrush, 0, brushSize);
  destBrush->outputNumber = -1;
  if ( numthreads == 1 )
    c_active_brushes++;
  memcpy(destBrush, brush, brushSize);

  for ( i = 0; i < brush->sideCount; i++ )
    if ( brush->sides[i].winding )
      destBrush->sides[i].winding = CopyWinding(brush->sides[i].winding);

  return destBrush;
}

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

bspbrush_t *CopyCollisionBrush(bspbrush_t *brush) // original name unknown
{
  size_t brushSize;
  bspbrush_t *destBrush;
  int i;

#line 167
  Assert( brush->collisionSideCount != 0 );
  Assert( brush->collisionSides != NULL );

  brushSize = sizeof(bspbrush_t) + sizeof(side_t) * brush->collisionSideCount;
  destBrush = malloc(brushSize);
  memset(destBrush, 0, brushSize);
  destBrush->outputNumber = -1;
  if ( numthreads == 1 )
    c_active_brushes++;
  memcpy(destBrush, brush, sizeof(bspbrush_t));

  for ( i = 0; i < brush->collisionSideCount; i++ )
  {
    destBrush->sides[i] = brush->collisionSides[i];
    if ( brush->collisionSides[i].winding )
      destBrush->sides[i].winding = CopyWinding(brush->collisionSides[i].winding);
  }
  destBrush->sideCount = brush->collisionSideCount;
  return destBrush;
}

int BoundBrush(bspbrush_t *brush)
{
  int i, j;
  winding_t *w;

  ClearBounds(brush->mins, brush->maxs);
  for ( i = 0; i < brush->sideCount; i++ )
  {
    w = brush->sides[i].winding;
    if ( !w )
      continue;
    for ( j = 0; j < w->numpoints; j++ )
      AddPointToBounds(w->p[j], brush->mins, brush->maxs);
  }

  for ( i = 0; i < 3; i++ )
  {
    if ( brush->mins[i] < MIN_WORLD_COORD || brush->maxs[i] > MAX_WORLD_COORD || brush->mins[i] >= brush->maxs[i] )
      return 0;
  }
  return 1;
}

static float * ExpandPlaneForCapsule(float *srcPlane, float *destPlane, float sphereRadius, float capsuleHalfHeight) // original name unknown
{
  VectorCopy(srcPlane, destPlane);
  destPlane[3] = (float)fabs(capsuleHalfHeight * srcPlane[2]) + srcPlane[3] + sphereRadius;
  return srcPlane;
}

int AddBrushPoint(bspbrush_t *brush, float capsuleRad, float capsuleHalf, int *planeIndices, float *point, int pointCount) // original name unknown
{
  bspbrush_t *b = brush;
  side_t *side;
  plane_t *plane;
  int i, offset;

  for (i = 0; i < b->sideCount; i++)
  {
    side = &b->sides[i];
    if (side->bevel)
      continue;
    if (side->planenum == planeIndices[0] || side->planenum == planeIndices[1] || side->planenum == planeIndices[2])
      continue;
    plane = MAP_PLANE(side->planenum);
    if (Vec3Dot(point, plane->normal) - plane->dist > ON_EPSILON)
      return pointCount;
  }

  if (pointCount == MAX_BRUSH_POINTS)
    Error("More than %i points from plane intersections on %i-sided brush\n", MAX_BRUSH_POINTS, brush->sideCount);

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

static int FindPointInBuffer(float *points, int numPoints, float *target) // original name unknown
{
  int i;

  for (i = 0; i < numPoints; i++)
  {
    if (Vec3CompareEpsilon(target, points + i * BRUSH_POINT_STRIDE))
      break;
  }
  return i;
}

int AddBrushPointCapsule(bspbrush_t *brush, float capsRadius, float capsHeight, int *planeIndices, float *point, int numPoints) // original name unknown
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

  existingIdx = FindPointInBuffer((float *)g_brushPoints, numPoints, point);
  pointEntry = &((BrushSidePoint_t *)g_brushPoints)[existingIdx];
  if (existingIdx < numPoints)
    return numPoints;

  memset(pointEntry, 0, sizeof(*pointEntry));
  VectorCopy(point, pointEntry->xyz);

  numPoints++;

  arrayIndex = 0;
  bitMask = 1;
  for (sideIndex = 0; sideIndex < brush->sideCount; sideIndex++)
  {
    side = &brush->sides[sideIndex];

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
          pointEntry->sideBits[arrayIndex] |= bitMask;
          pointEntry->sideCount++;
        }
      }
      else if (dot < -ON_EPSILON)
      {
        pointEntry->behindBits[arrayIndex] |= bitMask;
      }
    }

    bitMask <<= 1;
    if (!bitMask)
    {
      bitMask = 1;
      ++arrayIndex;
    }
  }
  return numPoints;
}

static int BrushToPoints( // original name unknown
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
  Assert( capsuleOffsetZ >= 0.0f );

  planePtrs[0] = planes[0];
  planePtrs[1] = planes[1];
  planePtrs[2] = planes[2];
  numPoints = 0;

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


static int PointListContains(vec3_t *points, int numPoints, const float *point) // original name unknown
{
  int i;

  for ( i = 0; i < numPoints; i++ )
  {
    if ( Vec3CompareCustomEpsilon(points[i], point, ON_EPSILON) )
      return 1;
  }
  return 0;
}

static int FilterPointsOnPlane(int numPoints, int targetPlaneIdx, BrushPoint_t *pointsBuffer, vec3_t *outputBuffer, int maxOutput) // original name unknown
{
  int currentOutput;
  int i, j;
  int isDuplicate;

  currentOutput = 0;
  for ( i = 0; i < numPoints; i++ )
  {
    if ( targetPlaneIdx != pointsBuffer[i].planeIndices[0] &&
         targetPlaneIdx != pointsBuffer[i].planeIndices[1] &&
         targetPlaneIdx != pointsBuffer[i].planeIndices[2] )
      continue;

    isDuplicate = PointListContains(outputBuffer, currentOutput, pointsBuffer[i].xyz);
    if ( isDuplicate )
      continue;

    if ( currentOutput == maxOutput )
      Error("Winding point limit (%i) exceeded on brush face", maxOutput);

    VectorCopy(pointsBuffer[i].xyz, outputBuffer[currentOutput]);
    currentOutput++;
  }

  return currentOutput;
}

static void PlaneProjectionAxes(const float *normal, int *axisI, int *axisJ) // original name unknown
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

static float SignedArea2D(const float *p0, const float *p1, const float *p2, int i, int j) // original name unknown
{
  return (p0[i] - p2[i]) * p1[j] + (p1[i] - p0[i]) * p2[j] + (p2[i] - p1[i]) * p0[j];
}

static void ReplacePointInWinding(winding_t *w, float *point, int i, int j, int index0, int index1) // original name unknown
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
    Assert( w->p[index0][axis] > w->p[index1][axis] );
    if ( point[axis] > w->p[index0][axis] )
      VectorCopy(point, w->p[index0]);
    else if ( point[axis] < w->p[index1][axis] )
      VectorCopy(point, w->p[index1]);
  }
}

static void AddPointToWinding(winding_t *w, float *newPoint, int i, int j) // original name unknown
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

static winding_t * GetWindingFromPoints(BrushPoint_t *pointBuffer, int planeIdx, int numPoints) // original name unknown
{
  plane_t *plane;
  int sortByX, sortAxis2;
  winding_t *w;
  vec3_t filteredPoints[MAX_POINTS_ON_WINDING];
  vec4_t computedNormal;
  int triVertex0, triVertex1, triVertex2;
  int filteredCount;
  int i;

  filteredCount = FilterPointsOnPlane(numPoints, planeIdx, pointBuffer, filteredPoints, MAX_POINTS_ON_WINDING);
  if ( filteredCount < 3 )
    return NULL;

  PlaneProjectionAxes(mapplanes[planeIdx].normal, &sortByX, &sortAxis2);
  plane = MAP_PLANE(planeIdx);

  w = AllocWinding(filteredCount);
  AssertFatal( w->numpoints == 0 );

  VectorCopy(filteredPoints[0], w->p[0]);
  VectorCopy(filteredPoints[1], w->p[1]);
  w->numpoints = 2;

  for ( i = 2; i < filteredCount; i++ )
    AddPointToWinding(w, filteredPoints[i], sortByX, sortAxis2);

  if ( WindingLargestTriangleArea(w, plane->normal, &triVertex0, &triVertex1, &triVertex2) < 0.001f )
  {
    FreeWinding(w);
    return NULL;
  }

  PlaneFromPoints(computedNormal, w->p[triVertex0], w->p[triVertex1], w->p[triVertex2]);

  if ( Vec3Dot(computedNormal, plane->normal) < 0.0f )
  {
    winding_t *reversed = ReverseWinding(w);
    FreeWinding(w);
    w = reversed;
  }

  return w;
}

int CreateBrushWindings(bspbrush_t *brush)
{
  int numPoints;
  winding_t *w;
  int sideIndex;

  numPoints = BrushToPoints(brush, brush->sides, brush->sideCount, 0.0f, 0.0f, qtrue, AddBrushPoint);

  if ( numPoints < MIN_BRUSH_POINTS )
  {
    return 0;
  }

  for ( sideIndex = 0; sideIndex < brush->sideCount; ++sideIndex )
  {
#line 589
    Assert( brush->sides[sideIndex].winding == NULL );
    if ( !brush->sides[sideIndex].bevel )
    {
      brush->sides[sideIndex].winding = GetWindingFromPoints((BrushPoint_t *)g_brushPoints, brush->sides[sideIndex].planenum, numPoints);
      CheckWindingInPlane(brush->sides[sideIndex].winding, mapplanes[brush->sides[sideIndex].planenum].normal, mapplanes[brush->sides[sideIndex].planenum].dist);
    }
  }

  return BoundBrush(brush);
}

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
    if ( b->opaque )
    {
      ++c_unique;
      newb = CopyBrush(b);
      r = FilterBrushIntoTree_r(newb, tree->headnode);
      c_clusters += r;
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
    if ( !b->opaque )
    {
      ++brushCount;

      brushCopy = CopyBrush(b);
      filterResult = FilterBrushIntoTree_r(brushCopy, tree->headnode);
      fragmentCount += filterResult;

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

  _printf("writing %s\n", name);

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

tree_t *AllocTree()
{
  tree_t *tree;

  tree = malloc(sizeof(*tree));
  memset(tree, 0, sizeof(*tree));
  ClearBounds(tree->mins, tree->maxs);

  return tree;
}

node_t *AllocNode()
{
  node_t *node;

  node = malloc(sizeof(*node));
  memset(node, 0, sizeof(*node));

  return node;
}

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
    len = (vec_t)Vec3Length(delta);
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

int TestBrushAgainstPlane(bspbrush_t *brush, float *normal, float dist, float epsilon) // original name unknown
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

#line 1176
  AssertVar( anyFront || anyBack, brush->sideCount, "%i" );
  return anyFront == 0;
}

static int BrushPointsAllInsidePlanes(bspbrush_t *brush, int numPoints, float capsRadius, float capsHeight, vec3_t *pointsBuffer) // original name unknown
{
  float expandedPlane[4];
  int i, j;

  for ( i = 0; i < brush->sideCount; i++ )
  {
    if ( brush->sides[i].bevel )
      continue;

    ExpandPlaneForCapsule(MAP_PLANE(brush->sides[i].planenum)->normal, expandedPlane, capsRadius, capsHeight);

    for ( j = 0; j < numPoints; j++ )
    {
      if ( Vec3Dot(pointsBuffer[j], expandedPlane) - expandedPlane[3] > ON_EPSILON )
        return 0;
    }
  }

  return 1;
}

static int FilterBrushPointsAndTestBrushes(int sideIndex, int numPoints, float capsRadius, float capsHeight, bspbrush_t **neighbors, int numNeighbors) // original name unknown
{
  vec3_t newBrushPts[MAX_BRUSH_POINTS];
  unsigned int newBrushPtCount;
  int sideBit, sideWord;
  int i;

  sideWord = sideIndex >> 5;
  sideBit = 1 << (sideIndex & 31);
  newBrushPtCount = 0;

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

  for ( i = 0; i < numNeighbors; i++ )
  {
    if ( BrushPointsAllInsidePlanes(neighbors[i], newBrushPtCount, capsRadius, capsHeight, newBrushPts) )
      return 1;
  }
  return 0;
}

static void CountPointsOnSides(int *totalPoints, int *soloPoints, int numSides, int numPoints) // original name unknown
{
  int ptIdx;
  int sideIdx;
  int *pointEntry;

  memset(soloPoints, 0, numSides * sizeof(int));
  memset(totalPoints, 0, numSides * sizeof(int));

  for (ptIdx = 0; ptIdx < numPoints; ptIdx++)
  {
    pointEntry = g_brushPoints + ptIdx * BRUSH_POINT_STRIDE + BRUSH_POINT_DATA_OFS;
    if (!*pointEntry)
      continue;

    for (sideIdx = 0; sideIdx < numSides; sideIdx++)
    {
      if (POINT_SIDE_WORD(pointEntry, sideIdx) & SIDE_BIT(sideIdx))
      {
        ++totalPoints[sideIdx];
        if (*pointEntry == 1)
        {
          ++soloPoints[sideIdx];
          break;
        }
      }
    }
  }
}

static void CullSideFromPoints(int numPoints, int culledSideIndex, int *soloPointsCulled, int *totalPointsCulled, int numSides) // original name unknown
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
      if (!*pointEntry)
        continue;

      bitmask = pointEntry[wordIdx + 1];
      if (!(bitmask & sideBit))
        continue;

      pointEntry[wordIdx + 1] = bitmask & ~sideBit;
      --*pointEntry;
      --totalPointsCulled[culledSideIndex];

      if (!*pointEntry)
      {
        --soloPointsCulled[culledSideIndex];
        continue;
      }

      if (*pointEntry == 1)
      {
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
  AssertFatal( totalPointsCulled[culledSideIndex] == 0 );
}

static int FindNextSoloSide(int numSides, int *soloPointsCulled, int startSide) // original name unknown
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


int RemoveRedundantBrushPlanes(bspbrush_t *brush, bspbrush_t **neighbors, int numNeighbors, float capsRadius, float capsHeight, char passIndex, char *redundancyFlags) // original name unknown
{
  int ptCount;
  int numSides;
  int sideIdx;
  int totalPoints[MAX_COLLISION_SIDES];
  int soloPoints[MAX_COLLISION_SIDES];
  int redundantCount;

  ptCount = BrushToPoints(
         brush,
         brush->collisionSides,
         brush->collisionSideCount,
         capsRadius,
         capsHeight,
         qfalse,
         AddBrushPointCapsule);

#line 1345
  AssertVar( ptCount >= 4, ptCount, "%i" );

  numSides = brush->collisionSideCount;
  CountPointsOnSides(totalPoints, soloPoints, numSides, ptCount);

  redundantCount = 0;
  for ( sideIdx = FindNextSoloSide(numSides, soloPoints, 5); sideIdx >= 0; sideIdx = FindNextSoloSide(brush->collisionSideCount, soloPoints, sideIdx) )
  {
    if ( redundancyFlags[sideIdx] != passIndex )
      continue;

    if ( !FilterBrushPointsAndTestBrushes(sideIdx, ptCount, capsRadius, capsHeight, neighbors, numNeighbors) )
      continue;

    redundantCount++;
    redundancyFlags[sideIdx]++;
    CullSideFromPoints(ptCount, sideIdx, soloPoints, totalPoints, brush->collisionSideCount);
    sideIdx = 5;
  }

  return redundantCount;
}

static void RemoveRedundantCollisionPlanes(bspbrush_t *brush, bspbrush_t **neighbors, int numNeighbors) // original name unknown
{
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

  if ( brush->collisionSides == brush->sides )
  {
#line 1406
    AssertMsg( brush->collisionSideCount == brush->sideCount, va("%i != %i", brush->collisionSideCount, brush->sideCount) );
    brush->collisionSides = malloc(sizeof(side_t) * brush->collisionSideCount);
    memcpy(brush->collisionSides, brush->sides, sizeof(side_t) * brush->collisionSideCount);
  }

  usedSideIndex = FIRST_NON_BBOX_SIDE;
  for ( sideIndex = FIRST_NON_BBOX_SIDE; sideIndex < brush->collisionSideCount; sideIndex++ )
  {
    if ( sideFlags[sideIndex] == numPasses )
      continue;

    if ( usedSideIndex != sideIndex )
    {
#line 1418
      AssertFatal( brush->collisionSides != brush->sides );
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

static void AddBevelSideForNeighbor(int neighborSideIdx, bspbrush_t *refBrush, bspbrush_t *neighborBrush) // original name unknown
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

static void AddNeighborBevelsForBrushPair(bspbrush_t **brushPair) // original name unknown
{
  int dir;
  int sideIdx;

  for (dir = 0; dir < 2; dir++)
  {
    for (sideIdx = FIRST_NON_BBOX_SIDE; sideIdx < brushPair[dir]->collisionSideCount; sideIdx++)
      AddBevelSideForNeighbor(sideIdx, brushPair[1 - dir], brushPair[dir]);
  }
}

static int BrushBoundsOverlap(bspbrush_t *b1, bspbrush_t *b2, float epsilon) // original name unknown
{
  int axis;

  for ( axis = 0; axis < 3; ++axis )
  {
    if ( b1->mins[axis] > epsilon + b2->maxs[axis] || b2->mins[axis] > epsilon + b1->maxs[axis] )
      return 0;
  }
  return 1;
}

static int FindBrushNeighbors(entity_t *e, bspbrush_t *refBrush, bspbrush_t **neighbors, int neighborLimit) // original name unknown
{
  bspbrush_t *b;
  int neighborCount;

#line 1555
  Assert( refBrush );
  Assert( e );
  Assert( neighbors );
  Assert( neighborLimit > 0 );
  b = e->brushes;
  for ( neighborCount = 0; b; b = b->next )
  {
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

void AddBrushNeighborBevels(entity_t *entity, tree_t *tree) // original name unknown
{
  int numNeighbors;
  bspbrush_t *neighborBuffer[MAX_COLLISION_SIDES];
  double startTime, endTime;
  bspbrush_t *brushes[2];

  startTime = I_FloatTime();
  if ( !entity_num )
    printf("Adding brush neighbor bevels...\n");

  for ( brushes[1] = entity->brushes; brushes[1]; brushes[1] = brushes[1]->next )
  {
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

