/*
leakfile.c - Leak file generation

By Rose.
*/

#include "cod2map.h"


static int leakFileWritten = 0;

void LeakFile(tree_t *tree)
{
  FILE *fp;
  node_t *nd, *nextnode;
  portal_t *pp, *nextportal;
  int side, bestOcc, count;
  vec3_t mid;
  char filename[MAX_OS_PATH];

  if ( leakFileWritten )
    return;
  if ( !tree->outside_node.occupied )
    return;

  qprintf("--- LeakFile ---\n");
  leakFileWritten = 1;

  sprintf(filename, "%s.lin", source);
  fp = fopen(filename, "w");
  if ( !fp )
    Error("Couldn't open %s\n", filename);

  nd = &tree->outside_node;
  count = 0;
  while ( nd->occupied > 1 )
  {
    bestOcc = nd->occupied;
    nextnode = NULL;
    nextportal = NULL;
    for ( pp = nd->portals; pp; pp = pp->next[!side] )
    {
      side = (pp->nodes[0] == nd);
      if ( pp->nodes[side]->occupied && pp->nodes[side]->occupied < bestOcc )
      {
        nextnode = pp->nodes[side];
        nextportal = pp;
        bestOcc = nextnode->occupied;
      }
    }

#line 72
    AssertFatal( nextportal );
    AssertFatal( nextnode );

    nd = nextnode;
    WindingCenter(nextportal->winding, mid);
    fprintf(fp, "%f %f %f\n", mid[0], mid[1], mid[2]);
    count++;
  }

  GetVectorForKey(nd->occupant, "origin", mid);
  fprintf(fp, "%f %f %f\n", mid[0], mid[1], mid[2]);
  fclose(fp);

  printf("\n\n================================\n\nWROTE BSP LEAKFILE: %s\n\n================================\n\n", filename);
  qprintf("%5i point linefile\n", count + 1);
}

int FloodLeakPath_r(node_t *node, node_t *targetNode, int floodDist) // original name unknown
{
  node_t *n;
  portal_t *p;
  node_t *other;
  int side;

  for ( n = node; n->planenum != -1; n = n->children[1] )
  {
    if ( FloodLeakPath_r(n->children[0], targetNode, floodDist) )
      return 1;
  }

  if ( n->occupied != floodDist )
    return 0;

  for ( p = n->portals; p; p = p->next[side] )
  {
    side = (p->nodes[1] == n);
    if ( p->manualPortalFace )
      continue;

    other = p->nodes[!side];
    if ( other->opaque || other->occupied <= floodDist )
      continue;
    if ( WindingIsTiny(p->winding) )
      continue;

    other->occupied = floodDist + 1;
    if ( other == targetNode )
      return 1;
  }
  return 0;
}

void PortalLeakFile(tree_t *tree, portal_t *portal) // original name unknown
{
  FILE *fp;
  node_t *start, *target, *nextnode;
  portal_t *pp, *nextportal;
  int floodDist, side, count;
  vec3_t mid, point;
  char filename[MAX_OS_PATH];

  if ( leakFileWritten )
    return;

  start = portal->nodes[0];
  target = portal->nodes[1];

  leakFileWritten = 1;
  start->occupied = 0;
  floodDist = 0;
  while ( !FloodLeakPath_r(tree->headnode, target, floodDist) )
    floodDist++;

  sprintf(filename, "%s.lin", source);
  fp = fopen(filename, "w");
  if ( !fp )
    Error("Couldn't open %s\n", filename);

  WindingCenter(portal->winding, mid);
  VectorMA(mid, -LEAK_POINT_OFFSET, portal->plane, point);
  fprintf(fp, "%f %f %f\n", point[0], point[1], point[2]);
  count = 1;

  while ( target != start )
  {
    int nextOcc = target->occupied - 1;
    nextportal = NULL;
    nextnode = NULL;
    for ( pp = target->portals; pp; pp = pp->next[!side] )
    {
      side = (pp->nodes[0] == target);
      if ( !pp->manualPortalFace && pp->nodes[side]->occupied == nextOcc )
      {
        nextportal = pp;
        nextnode = pp->nodes[side];
      }
    }
#line 194
    AssertFatal( nextnode );
    AssertFatal( nextportal );

    target = nextnode;
    WindingIsTiny(nextportal->winding);
    WindingCenter(nextportal->winding, point);
    fprintf(fp, "%f %f %f\n", point[0], point[1], point[2]);
    count++;
  }

  VectorMA(mid, LEAK_POINT_OFFSET, portal->plane, point);
  fprintf(fp, "%f %f %f\n", point[0], point[1], point[2]);
  count++;
  fclose(fp);

  printf("\n\n================================\n\nWROTE PORTAL LEAKFILE: %s\n\n================================\n\n", filename);
  qprintf("%5i point linefile\n", count);
}
