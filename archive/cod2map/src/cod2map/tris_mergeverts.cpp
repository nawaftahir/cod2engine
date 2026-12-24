/*
tris_mergeverts.cpp — Vertex merging and index mapping
*/

#include "cod2map.h"
#include "tris.h"

extern "C" {

static int g_vertexHashTable[VERTEX_HASH_TABLE_SIZE];


static char LoopMatches(int startA, int startB, int *indices, int ptCount, int length);


static int HashVertCell(int x, int y, int z);
static float *VertAtIndex(float *baseVert, int vertStride, int index);
static float *NextVert(float *vert, int vertStride);
static int FindLoops( int *loopLength, int ptCount, int *indices, int *loopStart, int loopLimit );


int HashVert(float x, float y, float z)
{
  int ix = I_fround(x);
  int iy = I_fround(y);
  int iz = I_fround(z);

  return HashVertCell(ix, iy, iz);
}


int *BuildMergeMap( float *baseVert, int coordCount, unsigned int vertStride, int vertCount, float epsilon )
{
  int *indexMap, *hashNext;
  float *vert, *otherVert;
  int i, j, bucket;
  int minCell[3], maxCell[3];
  int ix, iy, iz;

#line 77
  AssertVar( epsilon < 0.5f, epsilon, "%g" );
#line 79
  Assert( baseVert );
#line 80
  AssertVar( coordCount == 2 || coordCount == 3, coordCount, "%i" );
#line 81
  AssertVar( vertStride >= sizeof( baseVert[0] ) * coordCount, vertStride, "%i" );
#line 82
  AssertVar( vertCount >= 0, vertCount, "%i" );

  memset( g_vertexHashTable, -1, sizeof(g_vertexHashTable) );
  indexMap = new int[vertCount];
  hashNext = new int[vertCount];

  vert = baseVert;
  for ( i = 0; i < vertCount; i++ )
  {
    if ( coordCount == 3 )
      bucket = HashVert( vert[0], vert[1], vert[2] );
    else
      bucket = HashVert( vert[0], vert[1], 0.0f );

    hashNext[i] = g_vertexHashTable[bucket];
    g_vertexHashTable[bucket] = i;
    indexMap[i] = i;

    minCell[0] = I_fround( vert[0] - epsilon );
    maxCell[0] = I_fround( vert[0] + epsilon );
    minCell[1] = I_fround( vert[1] - epsilon );
    maxCell[1] = I_fround( vert[1] + epsilon );
    if ( coordCount == 3 )
    {
      minCell[2] = I_fround( vert[2] - epsilon );
      maxCell[2] = I_fround( vert[2] + epsilon );
    }
    else
    {
      minCell[2] = 0;
      maxCell[2] = 0;
    }

    for ( iz = minCell[2]; iz <= maxCell[2]; iz++ )
    {
      for ( iy = minCell[1]; iy <= maxCell[1]; iy++ )
      {
        for ( ix = minCell[0]; ix <= maxCell[0]; ix++ )
        {
          bucket = HashVertCell(ix, iy, iz);
          j = g_vertexHashTable[bucket];
          if ( j == i )
            j = hashNext[j];
          for ( ; j >= 0; j = hashNext[j] )
          {
            otherVert = VertAtIndex(baseVert, vertStride, j);
            if ( VecNCompareCustomEpsilon( otherVert, vert, epsilon, coordCount ) )
              indexMap[i] = indexMap[j];
          }
        }
      }
    }

    vert = NextVert(vert, vertStride);
  }

  delete [] hashNext;
  return indexMap;
}


void ApplyMergeMap(float *baseVert, int vertStride, int vertCount, int startIndex, int *indexMap)
{
  vec3_t *posAccum;
  int *addendCount;
  float *vert;
  int curVertIndex, mapIdx;

  posAccum = new vec3_t[vertCount];
  memset(posAccum, 0, sizeof(posAccum[0]) * vertCount);
  addendCount = new int[vertCount];
  memset(addendCount, 0, sizeof(addendCount[0]) * vertCount);

  vert = VertAtIndex(baseVert, vertStride, startIndex);
  for ( curVertIndex = startIndex; curVertIndex < vertCount; curVertIndex++ )
  {
    mapIdx = indexMap[curVertIndex];
    VectorAdd( vert, posAccum[mapIdx], posAccum[mapIdx] );
    addendCount[mapIdx]++;
    vert = NextVert(vert, vertStride);
  }

  vert = VertAtIndex(baseVert, vertStride, startIndex);
  for ( curVertIndex = startIndex; curVertIndex < vertCount; curVertIndex++ )
  {
#line 181
    Assert( indexMap[curVertIndex] <= curVertIndex );

    if ( indexMap[curVertIndex] == curVertIndex )
    {
#line 184
      Assert( addendCount[curVertIndex] );
      VectorScale( posAccum[curVertIndex], 1.0f / addendCount[curVertIndex], posAccum[curVertIndex] );

      posAccum[curVertIndex][0] = I_fround(posAccum[curVertIndex][0] * 1024.0f) * (1.0f / 1024.0f);
      posAccum[curVertIndex][1] = I_fround(posAccum[curVertIndex][1] * 1024.0f) * (1.0f / 1024.0f);
      posAccum[curVertIndex][2] = I_fround(posAccum[curVertIndex][2] * 1024.0f) * (1.0f / 1024.0f);
    }

    VectorCopy( posAccum[indexMap[curVertIndex]], vert );
    vert = NextVert(vert, vertStride);
  }

  delete [] addendCount;
  delete [] posAccum;
}


int RemoveLoops( int ptCount, int *indices, intptr_t auxData, int auxElemSize, int *loopStarts, int *loopLengths, int loopCount )
{
  int i, j, start, len, remain;

  for ( i = 0; i < loopCount; i++ )
  {
    start = loopStarts[i];
    len = loopLengths[i];

    j = i + 1;
    while ( j < loopCount )
    {
      if ( len != loopLengths[j] )
      {
        j++;
        continue;
      }
      if ( !LoopMatches( start, loopStarts[j], indices, ptCount, len ) )
      {
        j++;
        continue;
      }

      if ( len + start > ptCount )
        start = loopStarts[j];
      remain = ptCount - ( start + len );
      memmove( &indices[start], &indices[start + len], sizeof(int) * remain );
      if ( auxElemSize )
        AuxDataMove( auxElemSize, (char *)auxData, start, len, ptCount - len );
      return ptCount - len;
    }
  }

  return ptCount;
}


static int RemoveDuplicateLoops( int ptCount, int *indices, char *auxData, int auxElemSize )
{
  int loopLengths[MAX_LOOPS];
  int loopStarts[MAX_LOOPS];
  int numLoops, newCount;

  if ( ptCount < 6 )
    return ptCount;

  for ( ;; )
  {
    numLoops = FindLoops( loopLengths, ptCount, indices, loopStarts, MAX_LOOPS );
    if ( numLoops <= 1 )
      return ptCount;
    newCount = RemoveLoops( ptCount, indices, (intptr_t)auxData, auxElemSize, loopStarts, loopLengths, numLoops );
    if ( newCount == ptCount )
      return ptCount;
    ptCount = newCount;
  }
}


int SnapAndMergeWinding( int firstVert, int ptCount, int *indexMap, int *outIndices, char *auxData, int auxElemSize )
{
  int *out = outIndices;
  int src, dst;

  while ( ptCount != 0 && indexMap[firstVert] == indexMap[firstVert + ptCount - 1] )
    ptCount--;

  out[0] = indexMap[firstVert];
  dst = 0;
  for ( src = 1; src < ptCount; src++ )
  {
    if ( indexMap[firstVert + src] == out[dst] )
      continue;
    dst++;
    out[dst] = indexMap[firstVert + src];
    if ( auxElemSize && src != dst )
      AuxDataCopy( auxElemSize, (char *)auxData, src, 1, (char *)auxData, dst );
  }

  dst = RemoveDuplicateIndices( dst + 1, out, auxData, auxElemSize );
  return RemoveDuplicateLoops( dst, out, auxData, auxElemSize );
}


static int HashVertCell(int x, int y, int z)
{
  return (VERT_HASH_PRIME_X * x - VERT_HASH_PRIME_Y * y - VERT_HASH_PRIME_Z * z) & (VERTEX_HASH_TABLE_SIZE - 1);
}

static float *VertAtIndex(float *baseVert, int vertStride, int index)
{
  return (float *)((char *)baseVert + index * vertStride);
}


static float *NextVert(float *vert, int vertStride)
{
  return (float *)((char *)vert + vertStride);
}


void FreeSurface(void *surf)
{
  delete [] (int *)surf;
}


static int FindLoopLength(int start, int *indices, int ptCount)
{
  int length;

#line 205
  Assert( indices[start] != indices[(start + 1) % ptCount] );
  int maxLen = ptCount / 2;
  for ( length = 2; length <= maxLen; length++ )
  {
    if ( indices[start] == indices[(start + length) % ptCount] )
      return length;
  }
  return 1;
}


/* empty in retail, original name unknown */
void UNNAMED_0043c0e0(void)
{
}


static int FindLoops( int *loopLength, int ptCount, int *indices, int *loopStart, int loopLimit )
{
  int loopCount;
  int i, length;

#line 248
  Assert( ptCount >= 3 );
#line 249
  Assert( indices );
#line 250
  Assert( loopStart );
#line 251
  Assert( loopLength );
#line 252
  AssertVar( loopLimit > 0, loopLimit, "%i" );

  loopCount = 0;
  for ( i = 0; i < ptCount; i++ )
  {
    length = FindLoopLength( i, indices, ptCount );
#line 259
    AssertFatalMsg( length >= 1 && length < ptCount, va("%i, %i", length, ptCount) );

    if ( length > 1 )
    {
      if ( loopCount == loopLimit )
        Error( "More than %i loops in a winding", loopLimit );
      loopStart[loopCount] = i;
      loopLength[loopCount] = length;
      loopCount++;
    }
  }

  return loopCount;
}


static char LoopMatches(int startA, int startB, int *indices, int ptCount, int length)
{
  int k;

  if ( indices[startA] != indices[startB] )
    return 0;

  for ( k = 1; k < length; k++ )
    if ( indices[(startA + k) % ptCount] != indices[(startB + k) % ptCount] )
      return 0;
  return 1;
}

} // extern "C"
