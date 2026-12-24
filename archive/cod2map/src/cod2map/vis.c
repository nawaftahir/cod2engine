/*
vis.c — PVS visibility computation

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"
#include "vis.h"
#define	CONTINUOUS_EPSILON	0.005
#define WCONVEX_EPSILON		0.2


leaf_t    *faceleafs;
leaf_t    *leafs;
vportal_t *sorted_portals[MAX_SORTED_PORTALS];
vportal_t *faces;
vportal_t *portals;

int    testlevel = 2;
int    fastvis;
int    leafbytes;
int    leaflongs;
int    mergevis;
int    nopassagevis;
int    nosort;
int    numfaces;
int    numportals;
size_t portalbytes;
int    portalclusters;
int    saveprt;
int    totalvis;
int    portallongs;
char   inbase[32];
int    c_portaltest, c_portalpass, c_portalcheck;


winding_t *NewWinding (int points);
void CalcPortalVis (void);
static int CountActivePortals(void);
void WritePortals(char *name);

static __inline float Vec3Length(const float *v)
{
  return (float)sqrt(v[2] * v[2] + v[0] * v[0] + v[1] * v[1]);
}


/*
================
Winding_PlanesConcave

Tests if two windings would form a concave shape when merged
================
*/
int Winding_PlanesConcave(winding_t *w1, winding_t *w2,
							 vec3_t normal1, vec3_t normal2,
							 float dist1, float dist2)
{
	int i;

	if (!w1 || !w2) return 0;

	// check if one of the points of winding 1 is at the front of the plane of winding 2
	for (i = 0; i < w1->numpoints; i++)
	{
		if (Vec3Dot(normal2, w1->p[i]) - dist2 > WCONVEX_EPSILON) return 1;
	}
	// check if one of the points of winding 2 is at the front of the plane of winding 1
	for (i = 0; i < w2->numpoints; i++)
	{
		if (Vec3Dot(normal1, w2->p[i]) - dist1 > WCONVEX_EPSILON) return 1;
	}

	return 0;
}


/*
================
TryMergeLeaves

Attempts to merge two leaves if their portals don't form a concave shape.
Checks both leafs[] and faceleafs[] arrays (k=0: faceleafs, k=1: leafs).
================
*/
int TryMergeLeaves(int l1num, int l2num)
{
	int i, j, k, n, numportals;
	visPlane_t plane1, plane2;
	leaf_t *l1, *l2;
	vportal_t *p1, *p2;
	vportal_t *portals[MAX_PORTALS_ON_LEAF];

	for (k = 0; k < 2; k++)
	{
		if (k) l1 = &leafs[l1num];
		else l1 = &faceleafs[l1num];
		for (i = 0; i < l1->numportals; i++)
		{
			p1 = l1->portals[i];
			if (p1->leaf == l2num) continue;
			for (n = 0; n < 2; n++)
			{
				if (n) l2 = &leafs[l2num];
				else l2 = &faceleafs[l2num];
				for (j = 0; j < l2->numportals; j++)
				{
					p2 = l2->portals[j];
					if (p2->leaf == l1num) continue;
					//
					plane1 = p1->plane;
					plane2 = p2->plane;
					if (Winding_PlanesConcave(p1->winding, p2->winding, plane1.normal, plane2.normal, plane1.dist, plane2.dist))
						return 0;
				}
			}
		}
	}
	for (k = 0; k < 2; k++)
	{
		if (k)
		{
			l1 = &leafs[l1num];
			l2 = &leafs[l2num];
		}
		else
		{
			l1 = &faceleafs[l1num];
			l2 = &faceleafs[l2num];
		}
		numportals = 0;
		//the leaves can be merged now
		for (i = 0; i < l1->numportals; i++)
		{
			p1 = l1->portals[i];
			if (p1->leaf == l2num)
			{
				p1->removed = 1;
				continue;
			}
			portals[numportals++] = p1;
		}
		for (j = 0; j < l2->numportals; j++)
		{
			p2 = l2->portals[j];
			if (p2->leaf == l1num)
			{
				p2->removed = 1;
				continue;
			}
			portals[numportals++] = p2;
		}
		for (i = 0; i < numportals; i++)
		{
			l2->portals[i] = portals[i];
		}
		l2->numportals = numportals;
		l1->merged = l2num;
	}
	return 1;
}


/*
================
MergeLeaves

Iteratively merges leaf pairs through non-hint portals until no more merges possible
================
*/
void MergeLeaves(void)
{
	int i, j, nummerges, totalnummerges;
	leaf_t *leaf;
	vportal_t *p;

	totalnummerges = 0;
	do
	{
		nummerges = 0;
		for (i = 0; i < portalclusters; i++)
		{
			leaf = &leafs[i];
			//if this leaf is merged already
			if (leaf->merged >= 0)
				continue;
			//
			for (j = 0; j < leaf->numportals; j++)
			{
				p = leaf->portals[j];
				//
				if (p->removed)
					continue;
				if (TryMergeLeaves(i, p->leaf))
				{
					UpdatePortals();
					nummerges++;
					break;
				}
			}
		}
		totalnummerges += nummerges;
	} while (nummerges);
	_printf("%6d leaves merged\n", totalnummerges);
}


/*
================
TryMergeWinding

Tries to merge two coplanar windings sharing a common edge into one convex winding
================
*/
winding_t *TryMergeWinding(winding_t *f1, winding_t *f2, float *planenormal)
{
  #define CONTINUOUS_EPSILON 0.005
  #define VERTEX_MATCH_EPSILON 0.1
  float *p1, *p2, *p3, *p4, *back;
  winding_t *newf;
  int keep1, keep2;
  int i, j, k, l;
  vec3_t normal, delta;
  float dot;

  /* find a common edge */
  p1 = p2 = NULL;
  j = 0;
  for ( i = 0; i < f1->numpoints; i++ )
  {
    p1 = f1->p[i];
    p2 = f1->p[(i + 1) % f1->numpoints];
    for ( j = 0; j < f2->numpoints; j++ )
    {
      p3 = f2->p[j];
      p4 = f2->p[(j + 1) % f2->numpoints];
      for ( k = 0; k < 3; k++ )
      {
        if ( fabs(p1[k] - p4[k]) > VERTEX_MATCH_EPSILON )
          break;
        if ( fabs(p2[k] - p3[k]) > VERTEX_MATCH_EPSILON )
          break;
      }
      if ( k == 3 )
        break;
    }
    if ( j < f2->numpoints )
      break;
  }
  if ( i == f1->numpoints )
    return NULL;

  /* check slope of connected lines — if colinear, the point can be removed */
  back = f1->p[(i + f1->numpoints - 1) % f1->numpoints];
  VectorSubtract(p1, back, delta);
  Vec3Cross(planenormal, delta, normal);
  Vec3Normalize(normal);

  back = f2->p[(j + 2) % f2->numpoints];
  VectorSubtract(back, p1, delta);
  dot = Vec3Dot(delta, normal);
  if ( dot > CONTINUOUS_EPSILON )
    return NULL;
  keep1 = dot < -CONTINUOUS_EPSILON;

  back = f1->p[(i + 2) % f1->numpoints];
  VectorSubtract(back, p2, delta);
  Vec3Cross(planenormal, delta, normal);
  Vec3Normalize(normal);

  back = f2->p[(j + f2->numpoints - 1) % f2->numpoints];
  VectorSubtract(back, p2, delta);
  dot = Vec3Dot(delta, normal);
  if ( dot > CONTINUOUS_EPSILON )
    return NULL;
  keep2 = dot < -CONTINUOUS_EPSILON;

  /* build the new polygon */
  newf = NewWinding(f1->numpoints + f2->numpoints);

  /* copy first polygon */
  for ( k = (i + 1) % f1->numpoints; k != i; k = (k + 1) % f1->numpoints )
  {
    if ( k == (i + 1) % f1->numpoints && !keep2 )
      continue;
    VectorCopy(f1->p[k], newf->p[newf->numpoints]);
    newf->numpoints++;
  }

  /* copy second polygon */
  for ( l = (j + 1) % f2->numpoints; l != j; l = (l + 1) % f2->numpoints )
  {
    if ( l == (j + 1) % f2->numpoints && !keep1 )
      continue;
    VectorCopy(f2->p[l], newf->p[newf->numpoints]);
    newf->numpoints++;
  }

  return newf;
  #undef CONTINUOUS_EPSILON
  #undef VERTEX_MATCH_EPSILON
}


/*
================
MergeLeafPortals

Merges coplanar portal windings that lead to the same leaf within each cluster
================
*/
void MergeLeafPortals( void )
{
  int i, j, k, nummerges;
  leaf_t *leaf;
  vportal_t *p1, *p2;
  winding_t *w;

  nummerges = 0;
  for ( i = 0; i < portalclusters; i++ )
  {
    leaf = &leafs[i];
    if ( leaf->merged >= 0 )
      continue;
    for ( j = 0; j < leaf->numportals; j++ )
    {
      p1 = leaf->portals[j];
      if ( p1->removed )
        continue;
      for ( k = j + 1; k < leaf->numportals; k++ )
      {
        p2 = leaf->portals[k];
        if ( p2->removed )
          continue;
        if ( p1->leaf == p2->leaf )
        {
          w = TryMergeWinding( p1->winding, p2->winding, p1->plane.normal );
          if ( w )
          {
            FreeWinding( p1->winding );
            p1->winding = w;
            SetPortalSphere( p1 );
            p2->removed = 1;
            nummerges++;
            i--;
            break;
          }
        }
      }
      if ( k < leaf->numportals )
        break;
    }
  }
  _printf( "%6d portals merged\n", nummerges );
}


/*
================
LoadPortals

Reads .d3dprt portal file, builds forward and backward portal structures and face portals
================
*/
void LoadPortals( char *portalFile )
{
  int i, j, k, numpoints;
  unsigned int leafnums[2];
  vportal_t *p;
  leaf_t *l;
  winding_t *w;
  visPlane_t plane;
  double v[3];
  char magic[80];
  FILE *f;

  if ( !strcmp( portalFile, "-" ) )
    f = stdin;
  else
  {
    f = fopen( portalFile, "r" );
    if ( !f )
      Error( "LoadPortals: couldn't read %s\n", portalFile );
  }

  if ( fscanf( f, "%79s\n%i\n%i\n%i\n", magic, &portalclusters, &numportals, &numfaces ) != 4 )
    Error( "LoadPortals: failed to read header" );
  if ( strcmp( magic, "PRT1" ) )
    Error( "LoadPortals: not a portal file" );

  _printf( "%6i portalclusters\n", portalclusters );
  _printf( "%6i numportals\n", numportals );
  _printf( "%6i numfaces\n", numfaces );

  leafbytes = ((portalclusters + 63) & ~63) >> 3;
  leaflongs = leafbytes / sizeof(long);
  portalbytes = ((numportals * 2 + 63) & ~63) >> 3;
  portallongs = (int)(portalbytes / sizeof(uint32_t));

  /* each file portal is split into two memory portals (forward + back) */
  portals = malloc( 2 * numportals * sizeof(vportal_t) );
  memset( portals, 0, 2 * numportals * sizeof(vportal_t) );

  leafs = malloc( sizeof(leaf_t) * portalclusters );
  memset( leafs, 0, sizeof(leaf_t) * portalclusters );
  for ( i = 0; i < portalclusters; i++ )
    leafs[i].merged = -1;

  numVisBytes = portalclusters * leafbytes + offsetof(BspVisibility_t, data);
  ((int *)visBytes)[0] = portalclusters;
  ((int *)visBytes)[1] = leafbytes;

  /* read portals */
  for ( i = 0, p = portals; i < numportals; i++ )
  {
    if ( fscanf( f, "%i %i %i ", &numpoints, &leafnums[0], &leafnums[1] ) != 3 )
      Error( "LoadPortals: reading portal %i", i );
    if ( numpoints > MAX_POINTS_ON_WINDING )
      Error( "LoadPortals: portal %i has too many points", i );
    if ( leafnums[0] > (unsigned int)portalclusters || leafnums[1] > (unsigned int)portalclusters )
      Error( "LoadPortals: reading portal %i", i );

    w = NewWinding( numpoints );
    p->winding = w;
    w->numpoints = numpoints;

    /* scanf into double, then assign to float — same as q3map2 */
    for ( j = 0; j < numpoints; j++ )
    {
      if ( fscanf( f, "(%lf %lf %lf ) ", &v[0], &v[1], &v[2] ) != 3 )
        Error( "LoadPortals: reading portal %i", i );
      for ( k = 0; k < 3; k++ )
        w->p[j][k] = (float)v[k];
    }
    fscanf( f, "\n" );
    PlaneFromWinding (w, &plane);

    /* create forward portal */
    l = &leafs[leafnums[0]];
    if ( l->numportals == MAX_PORTALS_ON_LEAF )
      Error( "Leaf with too many portals" );
    l->portals[l->numportals] = p;
    l->numportals++;

    p->num = i + 1;
    p->winding = w;
    VectorSubtract(vec3_origin, plane.normal, p->plane.normal);
    p->plane.dist = -plane.dist;
    p->leaf = leafnums[1];
    SetPortalSphere( p );
    p++;

    /* create backwards portal */
    l = &leafs[leafnums[1]];
    if ( l->numportals == MAX_PORTALS_ON_LEAF )
      Error( "Leaf with too many portals" );
    l->portals[l->numportals] = p;
    l->numportals++;

    p->num = i + 1;
    p->winding = NewWinding( w->numpoints );
    p->winding->numpoints = w->numpoints;
    for ( j = 0; j < w->numpoints; j++ )
      VectorCopy( w->p[w->numpoints - 1 - j], p->winding->p[j] );

    p->plane = plane;
    p->leaf = leafnums[0];
    SetPortalSphere( p );
    p++;
  }

  /* load face portals */
  faces = malloc( 2 * numfaces * sizeof(vportal_t) );
  memset( faces, 0, 2 * numfaces * sizeof(vportal_t) );
  faceleafs = malloc( sizeof(leaf_t) * portalclusters );
  memset( faceleafs, 0, sizeof(leaf_t) * portalclusters );

  for ( i = 0, p = faces; i < numfaces; i++ )
  {
    if ( fscanf( f, "%i %i ", &numpoints, &leafnums[0] ) != 2 )
      Error( "LoadPortals: reading portal %i", i );

    w = NewWinding( numpoints );
    p->winding = w;
    w->numpoints = numpoints;

    for ( j = 0; j < numpoints; j++ )
    {
      if ( fscanf( f, "(%lf %lf %lf ) ", &v[0], &v[1], &v[2] ) != 3 )
        Error( "LoadPortals: reading portal %i", i );
      for ( k = 0; k < 3; k++ )
        w->p[j][k] = (float)v[k];
    }
    fscanf( f, "\n" );
    PlaneFromWinding (w, &plane);

    l = &faceleafs[leafnums[0]];
    l->merged = -1;
    if ( l->numportals == MAX_PORTALS_ON_LEAF )
      Error( "Leaf with too many faces" );
    l->portals[l->numportals] = p;
    l->numportals++;

    p->num = i + 1;
    p->winding = w;
    VectorSubtract(vec3_origin, plane.normal, p->plane.normal);
    p->plane.dist = -plane.dist;
    p->leaf = -1;
    SetPortalSphere( p );
    p++;
  }

  fclose( f );
}


/*
================
VisMain

Vis stage entry point: parses args, loads BSP and portals, runs visibility computation
================
*/
int VisMain( int argc, char **argv )
{
  int i, j, activePortals;
  double startTime;
  char prtPath[MAX_OS_PATH];
  char bspPath[MAX_OS_PATH];

  _printf( "---- vis ----\n" );

  /* process arguments */
  verbose = 0;
  for ( i = 1; i < argc; i++ )
  {
    if ( !strcmp( argv[i], "-threads" ) )
    {
      numthreads = atoi( argv[i + 1] );
      i++;
    }
    else if ( !strcmp( argv[i], "-threads" ) )
    {
      numthreads = atoi( argv[i + 1] );
      i++;
    }
    else if ( !strcmp( argv[i], "-fast" ) )
    {
      _printf( "fastvis = true\n" );
      fastvis = 1;
    }
    else if ( !strcmp( argv[i], "-merge" ) )
    {
      _printf( "merge = true\n" );
      mergevis = 1;
    }
    else if ( !strcmp( argv[i], "-nopassage" ) )
    {
      _printf( "nopassage = true\n" );
      nopassagevis = 1;
    }
    else if ( !strcmp( argv[i], "-level" ) )
    {
      testlevel = atoi( argv[i + 1] );
      _printf( "testlevel = %index\n", testlevel );
      i++;
    }
    else if ( !strcmp( argv[i], "-v" ) )
    {
      _printf( "verbose = true\n" );
      verbose = 1;
    }
    else if ( !strcmp( argv[i], "-nosort" ) )
    {
      _printf( "nosort = true\n" );
      nosort = 1;
    }
    else if ( !strcmp( argv[i], "-saveprt" ) )
    {
      _printf( "saveprt = true\n" );
      saveprt = 1;
    }
    else if ( !strcmp( argv[i], "-tmpin" ) )
    {
      strcpy( inbase, "/tmp" );
    }
    else if ( !stricmp( argv[i], "-platform" ) )
    {
      SetTargetPlatformByName( argv[++i] );
    }
    else
    {
      if ( *argv[i] != '-' )
        break;
      Error( "Unknown option \"%s\"", argv[i] );
    }
  }
  if ( i != argc - 1 )
    Error( "usage: vis [-threads #] [-level 0-4] [-fast] [-v] bspfile" );
  if ( !ValidatePlatformSet() )
    exit( 0 );

  BSP_SetTargetPlatform();
  startTime = I_FloatTime();
  ThreadSetDefault();
  CreatePathFromMaps( argv[i] );
  FS_Startup_Simple();

  /* load the BSP */
  sprintf( bspPath, "%s%s", inbase, ExpandArg( argv[i] ) );
  StripExtension( bspPath );
  strcat( bspPath, GetBSPFileExtension() );
  _printf( "reading %s\n", bspPath );
  LoadBSPFile( bspPath );
  ParseEntities();

  /* load the portal file */
  sprintf( prtPath, "%s%s", inbase, ExpandArg( argv[i] ) );
  StripExtension( prtPath );
  strcat( prtPath, GetPRTFileExtension() );
  _printf( "reading %s\n", prtPath );
  LoadPortals( prtPath );

  if ( mergevis )
  {
    MergeLeaves();
    MergeLeafPortals();
  }

  /* count active portals */
  activePortals = CountActivePortals();
  _printf( "visdatasize:%i\n", numVisBytes );
  if ( numVisBytes > MAX_MAP_VISIBILITY )
    Error( "MAX_MAP_VISIBILITY (%i) exceeded\n", MAX_MAP_VISIBILITY );

  CalcVis();

  /* write output */
  _printf( "writing %s\n", bspPath );
#line 1162
  Assert( targetPlatform );
  WriteBSPFile( bspPath, targetPlatform->bigEndian );
  _printf( "%5.2f seconds elapsed\n", I_FloatTime() - startTime );
  return 0;
}


/*
================
NewWinding
================
*/
winding_t *NewWinding (int points)
{
	winding_t	*w;
	int			size;
	
	if (points > MAX_POINTS_ON_WINDING)
		Error ("NewWinding: %i points", points);
	
	size = (int)((winding_t *)0)->p[points];
	w = malloc (size);
	memset (w, 0, size);
	
	return w;
}


/*
================
prl
================
*/
typedef struct { float v[4]; } VisPlane4_t;

void prl(leaf_t *l);


void prl(leaf_t *l)
{
	int			i;
	vportal_t	*p;
	visPlane_t		pl;
	
	for (i=0 ; i<l->numportals ; i++)
	{
		p = l->portals[i];
		pl = p->plane;
		_printf ("portal %4i to leaf %4i : %7.1f : (%4.1f, %4.1f, %4.1f)\n",(int)(p-portals),p->leaf,pl.dist, pl.normal[0], pl.normal[1], pl.normal[2]);
	}
}


/*
================
PComp

qsort comparator: sorts portals by nummightsee ascending
================
*/
int PComp(const void *a, const void *b)
{
	if ( (*(vportal_t **)a)->nummightsee == (*(vportal_t **)b)->nummightsee)
		return 0;
	if ( (*(vportal_t **)a)->nummightsee < (*(vportal_t **)b)->nummightsee)
		return -1;
	return 1;
}


/*
================
SortPortals

Populates sorted_portals[] and qsorts by nummightsee ascending
================
*/
void SortPortals(void)
{
	int		i;
	
	for (i=0 ; i<numportals*2 ; i++)
		sorted_portals[i] = &portals[i];

	if (nosort)
		return;
	qsort (sorted_portals, numportals*2, sizeof(sorted_portals[0]), PComp);
}


/*
================
LeafVectorFromPortalVector

Converts portal visibility bits to leaf visibility bits, resolving merged leaves
================
*/
int LeafVectorFromPortalVector(byte *portalbits, byte *leafbits)
{
	int			i, j, leafnum;
	vportal_t	*p;
	int			c_leafs;

	for (i=0 ; i<numportals*2 ; i++)
	{
		if (portalbits[i>>3] & (1<<(i&7)) )
		{
			p = portals+i;
			leafbits[p->leaf>>3] |= (1<<(p->leaf&7));
		}
	}

	for (j = 0; j < portalclusters; j++)
	{
		leafnum = j;
		while (leafs[leafnum].merged >= 0)
			leafnum = leafs[leafnum].merged;
		//if the merged leaf is visible then the original leaf is visible
		if (leafbits[leafnum>>3] & (1<<(leafnum&7)))
		{
			leafbits[j>>3] |= (1<<(j&7));
		}
	}

	c_leafs = CountBits (leafbits, portalclusters);

	return c_leafs;
}


/*
================
ClusterMerge

Merges the portal visibility for a leaf into the final leaf vis data
================
*/
void ClusterMerge(int leafnum)
{
  int mergedLeafnum;
  leaf_t *leaf;
  vportal_t *p;
  int i, j;
  int pidx;
  int numvis;
  byte uncompressed[MAX_MAP_LEAFS / 8];
  char portalvector[MAX_MAP_LEAFS / 8];

  /* resolve merged leaf chain */
  mergedLeafnum = leafnum;
  while ( leafs[mergedLeafnum].merged >= 0 )
    mergedLeafnum = leafs[mergedLeafnum].merged;

  memset(uncompressed, 0, portalbytes);
  leaf = &leafs[mergedLeafnum];

  /* OR together portalvis from all portals on this leaf */
  for ( i = 0; i < leaf->numportals; i++ )
  {
    p = leaf->portals[i];
    if ( p->removed )
      continue;
    if ( p->status != stat_done )
      Error("portal not done");

    for ( j = 0; j < portallongs; j++ )
      ((int *)uncompressed)[j] |= ((int *)p->portalvis)[j];

    /* mark this portal as visible */
    pidx = (int)(p - portals);
    ((byte *)uncompressed)[pidx >> 3] |= 1 << (pidx & 7);
  }

  /* convert portal vis to leaf vis */
  memset(portalvector, 0, leafbytes);
  portalvector[mergedLeafnum >> 3] |= 1 << (mergedLeafnum & 7);
  numvis = LeafVectorFromPortalVector((byte *)uncompressed, (byte *)portalvector) + 1;
  totalvis += numvis;
  qprintf("cluster %4i : %4i visible\n", leafnum, numvis);
  memcpy(((BspVisibility_t *)visBytes)->data + leafnum * leafbytes, portalvector, leafbytes);
}


void CalcPortalVis (void)
{
#ifdef MREDEBUG
	_printf("%6d portals out of %d", 0, numportals*2);
	//get rid of the counter
	RunThreadsOnIndividual (numportals*2, 0, PortalFlow);
#else
	RunThreadsOnIndividual (numportals*2, 1, PortalFlow);
#endif

}


/*
================
CalcPassagePortalVis
================
*/
void CalcPassagePortalVis(void)
{
	PassageMemory();

#ifdef MREDEBUG
	_printf("%6d portals out of %d", 0, numportals*2);
	RunThreadsOnIndividual (numportals*2, 0, CreatePassages);
	_printf("\n");
	_printf("%6d portals out of %d", 0, numportals*2);
	RunThreadsOnIndividual (numportals*2, 0, PassagePortalFlow);
	_printf("\n");
#else
	RunThreadsOnIndividual (numportals*2, 1, CreatePassages);
	RunThreadsOnIndividual (numportals*2, 1, PassagePortalFlow);
#endif
}


/*
================
CalcFastVis

Fast vis: copies portalflood to portalvis and marks all portals as done
================
*/
void CalcFastVis(void)
{
	int		i;

	// fastvis just uses mightsee for a very loose bound
	for (i=0 ; i<numportals*2 ; i++)
	{
		portals[i].portalvis = portals[i].portalflood;
		portals[i].status = stat_done;
	}
}


/*
================
CalcVis

Main visibility computation orchestrator. Runs threaded passes then assembles leaf vis.
NOTE: Multi-threaded vis has benign data races (inherited from q3vis) — use -threads 1
for deterministic results.
================
*/
void CalcVis(void)
{
  int clusterIdx;

  /* pass 1: base portal vis — initial flood fill */
  RunThreadsOnIndividual(2 * numportals, 1, BasePortalVis);
  SortPortals();

  if ( fastvis )
  {
    CalcFastVis();
  }
  else if ( nopassagevis )
  {
    CalcPortalVis();
  }
  else
  {
    CalcPassagePortalVis();
  }
  _printf("creating leaf vis...\n");
  for ( clusterIdx = 0; clusterIdx < portalclusters; clusterIdx++ )
    ClusterMerge(clusterIdx);
  _printf("Average clusters visible: %i\n", totalvis / portalclusters);
}


/*
================
UpdatePortals

Fixes portal leaf references after leaf merges
================
*/
void UpdatePortals(void)
{
	int i;
	vportal_t *p;

	for (i = 0; i < numportals * 2; i++)
	{
		p = &portals[i];
		if (p->removed)
			continue;
		while(leafs[p->leaf].merged >= 0)
			p->leaf = leafs[p->leaf].merged;
	}
}


/*
================
CountActivePortals
================
*/
static int CountActivePortals(void)
{
  int i, n;

  n = 0;
  for ( i = 0; i < 2 * numportals; i++ )
  {
    if ( !portals[i].removed )
      n++;
  }
  _printf("%6d active portals\n", n);
  return n;
}


/*
================
WritePortals
================
*/
void WritePortals(char *name)
{
  FILE *f;
  int i, j, n;
  winding_t *w;

  f = fopen(name, "w");
  if ( !f )
    Error("Error opening %s", name);

  n = 0;
  for ( i = 0; i < 2 * numportals; i++ )
  {
    if ( !portals[i].removed )
      n++;
  }
  fprintf(f, "%s\n", "PRT1");
  fprintf(f, "%i\n", 0);
  fprintf(f, "%i\n", n);
  fprintf(f, "%i\n", 0);
  for ( i = 0; i < 2 * numportals; i++ )
  {
    if ( portals[i].removed )
      continue;
    w = portals[i].winding;
    fprintf(f, "%i %i %i ", w->numpoints, 0, 0);
    for ( j = 0; j < w->numpoints; j++ )
    {
      fprintf(f, "(");
      WriteFloat(f, w->p[j][0]);
      WriteFloat(f, w->p[j][1]);
      WriteFloat(f, w->p[j][2]);
      fprintf(f, ") ");
    }
    fprintf(f, "\n");
  }
  fclose(f);
}


/*
================
CalcPHS

Builds the Potentially Hearable Set from PVS data (dead code in original — never called).
For each cluster, OR's together the PVS rows of all clusters visible to it,
creating a transitive closure. Validates PVS bit indices.
================
*/
void CalcPHS(void)
{
  unsigned char uncompressed[1024 * 4];
  const unsigned char *scan;
  int i;
  int j;
  int k;
  int l;
  int index;
  unsigned int bitbyte;
  int count;
  const unsigned int *src;

  _printf("Building PHS...\n");

  count = 0;
  for ( i = 0; i < portalclusters; i++ )
  {
    scan = (const unsigned char *)visBytes + i * leafbytes;
    memcpy(uncompressed, scan, leafbytes);

    for ( j = 0; j < leafbytes; j++ )
    {
      bitbyte = scan[j];
      if ( !bitbyte )
        continue;

      for ( k = 0; k < 8; k++ )
      {
        if ( !((1 << k) & bitbyte) )
          continue;

        index = k + j * 8;
        if ( index >= portalclusters )
          Error("Bad bit in PVS");

        src = (const unsigned int *)((const unsigned char *)visBytes + index * leafbytes);
        for ( l = 0; l < leaflongs; l++ )
          ((unsigned int *)uncompressed)[l] |= src[l];
      }
    }

    for ( j = 0; j < portalclusters; j++ )
    {
      if ( uncompressed[j >> 3] & (1 << (j & 7)) )
        count++;
    }
  }

  _printf("Average clusters hearable: %i\n", count / portalclusters);
}


/*
================
PlaneFromWinding

Computes plane normal and dist from a winding's first three vertices
================
*/
void PlaneFromWinding(winding_t *w, float *plane)
{
  vec3_t v1, v2;

  VectorSubtract(w->p[2], w->p[1], v1);
  VectorSubtract(w->p[0], w->p[1], v2);
  Vec3Cross(v2, v1, plane);
  Vec3Normalize(plane);
  plane[3] = Vec3Dot(w->p[0], plane);
}


/*
================
SetPortalSphere

Computes bounding sphere (origin + radius) for a portal's winding
================
*/
void SetPortalSphere(vportal_t *p)
{
  int i;
  winding_t *w;
  vec3_t total;
  vec3_t dist;
  float r;
  float bestr;

  w = p->winding;
  VectorCopy(vec3_origin, total);

  for ( i = 0; i < w->numpoints; i++ )
    VectorAdd(total, w->p[i], total);

  for ( i = 0; i < 3; i++ )
    total[i] /= w->numpoints;

  bestr = 0;
  for ( i = 0; i < w->numpoints; i++ )
  {
    VectorSubtract(w->p[i], total, dist);
    r = (float)VectorLength(dist);
    if ( r > bestr )
      bestr = r;
  }

  VectorCopy(total, p->origin);
  p->radius = bestr;
}
