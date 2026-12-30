#include "cod2map.h"

int   num_solidfaces;
int   num_visclusters;
int   num_visportals;
FILE *pf;

int WriteFloat(FILE *file, float value)
{
  float r = Q_round(value);
  if ( fabs(value - r) < PLANESIDE_EPSILON )
    return fprintf(file, "%i ", (int)Q_round(value));
  return fprintf(file, "%f ", value);
}

void WriteFaceFile_r(node_t *node)
{
	int			i, s;	
	portal_t	*p;
	winding_t	*w;

	// decision node
	if (node->planenum != PLANENUM_LEAF) {
		WriteFaceFile_r (node->children[0]);
		WriteFaceFile_r (node->children[1]);
		return;
	}
	
	if (node->opaque) {
		return;
	}

	for (p = node->portals ; p ; p=p->next[s])
	{
		w = p->winding;
		s = (p->nodes[1] == node);
		if (w)
		{
			if (Portal_Passable(p))
				continue;
			// write out to the file

			if (p->nodes[0] == node)
			{
				fprintf (pf,"%i %i ",w->numpoints, p->nodes[0]->cluster);
				for (i=0 ; i<w->numpoints ; i++)
				{
					fprintf (pf,"(");
					WriteFloat (pf, w->p[i][0]);
					WriteFloat (pf, w->p[i][1]);
					WriteFloat (pf, w->p[i][2]);
					fprintf (pf,") ");
				}
				fprintf (pf,"\n");
			}
			else
			{
				fprintf (pf,"%i %i ",w->numpoints, p->nodes[1]->cluster);
				for (i = w->numpoints-1; i >= 0; i--)
				{
					fprintf (pf,"(");
					WriteFloat (pf, w->p[i][0]);
					WriteFloat (pf, w->p[i][1]);
					WriteFloat (pf, w->p[i][2]);
					fprintf (pf,") ");
				}
				fprintf (pf,"\n");
			}
		}
	}
}

void NumberLeafs_r(node_t *node)
{
	portal_t	*p;

	if ( node->planenum != PLANENUM_LEAF ) {
		// decision node
		node->cluster = -99;
		NumberLeafs_r (node->children[0]);
		NumberLeafs_r (node->children[1]);
		return;
	}
	
	node->area = -1;

	if ( node->opaque ) {
		// solid block, viewpoint never inside
		node->cluster = -1;
		return;
	}

	node->cluster = num_visclusters;
	num_visclusters++;

	// count the portals
	for (p = node->portals ; p ; )
	{
		if (p->nodes[0] == node)		// only write out from first leaf
		{
			if (Portal_Passable(p))
				num_visportals++;
			else
				num_solidfaces++;
			p = p->next[0];
		}
		else
		{
			if (!Portal_Passable(p))
				num_solidfaces++;
			p = p->next[1];		
		}
	}
}

void NumberClusters(tree_t *tree)
{
  num_visclusters = 0;
  num_visportals = 0;
  num_solidfaces = 0;

  qprintf("--- NumberClusters ---\n");
  NumberLeafs_r(tree->headnode);
  qprintf("%5i visclusters\n", num_visclusters);
  qprintf("%5i visportals\n", num_visportals);
  qprintf("%5i solidfaces\n", num_solidfaces);
}

void WritePortalFile_r(node_t *node)
{
  portal_t *p;
  winding_t *w;
  vec3_t planeNormal;
  float planeDist;
  int i, s;

  if ( node->planenum != PLANENUM_LEAF )
  {
    WritePortalFile_r(node->children[0]);
    WritePortalFile_r(node->children[1]);
    return;
  }

  if ( node->opaque )
    return;

  for ( p = node->portals; p; p = p->next[s] )
  {
    s = (p->nodes[1] == node);
    w = p->winding;

    if ( !w || p->nodes[0] != node || !Portal_Passable(p) )
      continue;

    WindingPlane(w, planeNormal, &planeDist);
    #define PORTAL_PLANE_DOT 0.99
    if ( Vec3Dot(planeNormal, p->plane) < PORTAL_PLANE_DOT )
      fprintf(pf, "%i %i %i ", w->numpoints, p->nodes[1]->cluster, p->nodes[0]->cluster);
    else
      fprintf(pf, "%i %i %i ", w->numpoints, p->nodes[0]->cluster, p->nodes[1]->cluster);
    for ( i = 0; i < w->numpoints; i++ )
    {
      fprintf(pf, "(");
      WriteFloat(pf, w->p[i][0]);
      WriteFloat(pf, w->p[i][1]);
      WriteFloat(pf, w->p[i][2]);
      fprintf(pf, ") ");
    }
    fprintf(pf, "\n");
  }
}

int WritePortalFile(tree_t *tree)
{
  char *prtExt;
  char filepath[MAX_OS_PATH];

  qprintf("--- WritePortalFile ---\n");
  prtExt = GetPRTFileExtension();
  sprintf(filepath, "%s%s", source, prtExt);
  _printf("writing %s\n", filepath);

  pf = fopen(filepath, "w");
  if ( !pf )
    Error("Error opening %s", filepath);

  fprintf(pf, "%s\n", "PRT1");
  fprintf(pf, "%i\n", num_visclusters);
  fprintf(pf, "%i\n", num_visportals);
  fprintf(pf, "%i\n", num_solidfaces);

  WritePortalFile_r(tree->headnode);
  WriteFaceFile_r(tree->headnode);
  return fclose(pf);
}
