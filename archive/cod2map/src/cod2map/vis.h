// vis.h: types shared by vis.c and flow.c
#ifndef VIS_H
#define VIS_H

#define MAX_PORTALS 32768
#define SEPERATORCACHE
struct visPlane_s {
    vec3_t normal;
    float  dist;
};
typedef struct passage_s {
    struct passage_s *next;      /* [0] next passage in linked list */
    unsigned char     cansee[1]; /* [4] variable-length bitvector (visPortalLongs * 4 bytes) */
} passage_t;

/* vportal_t */
typedef struct {
    int            num;         /* [0]  portal number (1-based sequential ID) */
    int            removed;     /* [4]  1 if merged/removed, 0 if active */
    visPlane_t plane;    /* [8]  portal plane: normal[3] + dist */
    int            leaf;        /* [24] target leaf/cluster index */
    float          origin[3];   /* [28] bounding sphere center */
    float          radius;      /* [40] bounding sphere radius */
    winding_t     *winding;     /* [44] portal winding polygon */
    vstatus_t      status;      /* [48] vis computation status */
    unsigned char *portalfront; /* [52] bitvector: portals facing this one (preliminary) */
    unsigned char *portalflood; /* [56] bitvector: flood-reachable portals (intermediate) */
    unsigned char *portalvis;   /* [60] bitvector: final visible portals */
    int            nummightsee; /* [64] bit count in portalflood (for sort) */
    passage_t     *passages;    /* [68] linked list of precomputed passage separators */
} vportal_t;

/* pstack_t */
typedef struct pstack_s {
    unsigned char    mightsee[4096];                     /* [0]    vis portal might-see buffer */
    struct pstack_s *next;                               /* [4096] linked list to next stack */
    struct leaf_s   *leaf;                               /* [4100] leaf/cluster pointer */
    vportal_t       *portal;                             /* [4104] portal exiting (pass portal) */
    winding_t       *source;                             /* [4108] source winding */
    winding_t       *pass;                               /* [4112] pass winding */
    char             windings[3][VIS_WINDING_SLOT_SIZE]; /* [4116] winding storage (3 slots) */
    int              freewindings[3];                    /* [4560] winding slot free flags */
    visPlane_t portalplane;                     /* [4572] current portal plane */
    int              depth;                              /* [4588] recursion depth */
    visPlane_t seperators[2][MAX_SEPERATORS];   /* [4592] separator planes (2 sets of 64) */
    int              numseperators[2];                   /* [6640] separator plane counts */
} pstack_t;

/* threaddata_t */
typedef struct {
    vportal_t *base;        /* [0] base portal being computed */
    int        c_chains;    /* [4] chain counter */
    pstack_t   pstack_head; /* [8] root stack for recursion */
} threaddata_t;

/* leaf_t */
typedef struct leaf_s {
    int        numportals;                   /* [0] number of portals in this leaf */
    int        merged;                       /* [4] merged leaf index (-1 = not merged) */
    vportal_t *portals[MAX_PORTALS_ON_LEAF]; /* [8] portal pointers (128 entries) */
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
