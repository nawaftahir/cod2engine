#ifndef VIS_H
#define VIS_H

#define MAX_PORTALS 32768
#define SEPERATORCACHE
struct visPlane_s {
    vec3_t normal;
    float  dist;
};
typedef struct passage_s {
    struct passage_s *next;
    unsigned char     cansee[1];
} passage_t;

typedef struct {
    int            num;
    int            removed;
    visPlane_t plane;
    int            leaf;
    float          origin[3];
    float          radius;
    winding_t     *winding;
    vstatus_t      status;
    unsigned char *portalfront;
    unsigned char *portalflood;
    unsigned char *portalvis;
    int            nummightsee;
    passage_t     *passages;
} vportal_t;

typedef struct pstack_s {
    unsigned char    mightsee[4096];
    struct pstack_s *next;
    struct leaf_s   *leaf;
    vportal_t       *portal;
    winding_t       *source;
    winding_t       *pass;
    char             windings[3][VIS_WINDING_SLOT_SIZE];
    int              freewindings[3];
    visPlane_t portalplane;
    int              depth;
    visPlane_t seperators[2][MAX_SEPERATORS];
    int              numseperators[2];
} pstack_t;

typedef struct {
    vportal_t *base;
    int        c_chains;
    pstack_t   pstack_head;
} threaddata_t;

typedef struct leaf_s {
    int        numportals;
    int        merged;
    vportal_t *portals[MAX_PORTALS_ON_LEAF];
} leaf_t;

void SetPortalSphere(vportal_t *p);
void CheckStack(int leafNum, threaddata_t *thread);
winding_t *AllocStackWinding(pstack_t *stack);
void FreeStackWinding(winding_t *w, pstack_t *stack);
void RecursivePassageFlow(vportal_t *portal, threaddata_t *thread, pstack_t *prevstack);
winding_t *PassageChopWinding (winding_t *in, winding_t *out, visPlane_t *split);
int AddSeperators (winding_t *source, winding_t *pass, int flipclip, visPlane_t *seperators, int maxseperators);
leaf_t *SimpleFlood(vportal_t *src, int leafnum);
winding_t	*VisChopWinding (winding_t *in, pstack_t *stack, visPlane_t *split);
winding_t	*ClipToSeperators (winding_t *source, winding_t *pass, winding_t *target, int flipclip, pstack_t *stack);
void RecursiveLeafFlow (int leafnum, threaddata_t *thread, pstack_t *prevstack);
void RecursivePassagePortalFlow (vportal_t *portal, threaddata_t *thread, pstack_t *prevstack);
extern leaf_t    *leafs;
extern vportal_t *sorted_portals[MAX_SORTED_PORTALS];
extern vportal_t *portals;

#endif
