/*
tree.c — BSP tree utilities

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"


/*
================
FreeTreePortals_r

Recursively frees all portals in the BSP tree
================
*/
void FreeTreePortals_r(node_t *node)
{
	portal_t	*p, *nextp;
	int			s;

	// free children
	if (node->planenum != PLANENUM_LEAF)
	{
		FreeTreePortals_r (node->children[0]);
		FreeTreePortals_r (node->children[1]);
	}

	// free portals
	for (p=node->portals ; p ; p=nextp)
	{
		s = (p->nodes[1] == node);
		nextp = p->next[s];

		RemovePortalFromNode (p, p->nodes[!s]);
		FreePortal (p);
	}
	node->portals = NULL;
}

/*
================
FreeTree_r

Recursively frees all BSP tree nodes
================
*/
void FreeTree_r(node_t *node)
{
	// free children
	if (node->planenum != PLANENUM_LEAF)
	{
		FreeTree_r (node->children[0]);
		FreeTree_r (node->children[1]);
	}

	// free bspbrushes
	FreeBrushList (node->brushlist);

	// free the node
	if (node->volume)
		FreeBrush (node->volume);

	if (numthreads == 1)
		c_nodes--;
	free (node);
}

/*
================
FreeTree

Frees entire BSP tree: portals, nodes, then tree struct

================
*/
void FreeTree(tree_t *tree)
{
  FreeTreePortals_r(tree->headnode);
  FreeTree_r(tree->headnode);
  free(tree);
}

/*
================
PrintTree_r

Recursively prints BSP tree structure for debugging
================
*/
void PrintTree_r(node_t *node, int depth)
{
	int		i;
	plane_t	*plane;
	bspbrush_t	*bb;

	for (i=0 ; i<depth ; i++)
		_printf ("  ");
	if (node->planenum == PLANENUM_LEAF)
	{
		if (!node->brushlist)
			_printf ("NULL\n");
		else
		{
			for (bb=node->brushlist ; bb ; bb=bb->next)
				_printf ("%i ", bb->original->brushNum);
			_printf ("\n");
		}
		return;
	}

	plane = &mapplanes[node->planenum];
	_printf ("#%i (%5.2f %5.2f %5.2f):%5.2f\n", node->planenum,
		plane->normal[0], plane->normal[1], plane->normal[2],
		plane->dist);
	PrintTree_r (node->children[0], depth+1);
	PrintTree_r (node->children[1], depth+1);
}

node_t *NodeForPoint(node_t *node, vec3_t origin)
{
	plane_t	*plane;
	float	d;

	while (node->planenum != PLANENUM_LEAF)
	{
		plane = &mapplanes[node->planenum];
		d = Vec3Dot (origin, plane->normal) - plane->dist;
		if (d >= 0)
			node = node->children[0];
		else
			node = node->children[1];
	}

	return node;
}
