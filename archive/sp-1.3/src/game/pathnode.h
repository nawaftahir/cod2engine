#pragma once

// Path nodes, links and the node tree

struct pathlink_s
{
	float fDist;
	unsigned short nodeNum;
	byte disconnectCount;
	byte negotiationLink;
	byte ubBadPlaceCount[4];
};

enum nodeType
{
	NODE_BADNODE = 0,
	NODE_PATHNODE = 1,
	NODE_COVER_STAND = 2,
	NODE_COVER_CROUCH = 3,
	NODE_COVER_CROUCH_WINDOW = 4,
	NODE_COVER_PRONE = 5,
	NODE_COVER_RIGHT = 6,
	NODE_COVER_LEFT = 7,
	NODE_COVER_WIDE_RIGHT = 8,
	NODE_COVER_WIDE_LEFT = 9,
	NODE_CONCEALMENT_STAND = 10,
	NODE_CONCEALMENT_CROUCH = 11,
	NODE_CONCEALMENT_PRONE = 12,
	NODE_REACQUIRE = 13,
	NODE_BALCONY = 14,
	NODE_SCRIPTED = 15,
	NODE_NEGOTIATION_BEGIN = 16,
	NODE_NEGOTIATION_END = 17,
	NODE_TURRET = 18,
	NODE_NUMTYPES = 19
};

struct pathnode_constant_t
{
	nodeType type;
	unsigned short spawnflags;
	scr_string_t targetname;
	scr_string_t script_linkName;
	scr_string_t script_noteworthy;
	scr_string_t target;
	scr_string_t animscript;
	scr_func_t animscriptfunc;
	vec3_t vOrigin;
	float fAngle;
	vec2_t forward;
	float fRadius;
	short wOverlapNode[2];
	short wChainId;
	short wChainDepth;
	short wChainParent;
	short wTotalLinkCount;
	pathlink_t *Links;
};

struct pathnode_transient_t
{
	int iSearchFrame;
	pathnode_t *pNextOpen;
	pathnode_t *pPrevOpen;
	pathnode_t *pParent;
	float fCost;
	float fHeuristic;
	float costFactor;
};

struct pathnode_dynamic_t
{
	sentient_t *pOwner;
	int iFreeTime;
	int iValidTime[3];
	short wLinkCount;
	short wOverlapCount;
	int turretEntNumber;
};

struct pathnode_t
{
	pathnode_constant_t constant;
	pathnode_dynamic_t dynamic;
	pathnode_transient_t transient;
};

struct pathnode_tree_nodes_t
{
	int nodeCount;
	pathnode_t **nodes;
};

union pathnode_tree_info_t
{
	pathnode_tree_t *child[2];
	pathnode_tree_nodes_t s;
};

struct pathnode_tree_t
{
	int axis;
	vec_t dist;
	pathnode_tree_info_t u;
};

struct PathLinkInfo
{
	unsigned short from;
	unsigned short to;
	unsigned short prev;
	unsigned short next;
};

enum nearestNodeHeightCheck
{
	NEAREST_NODE_DO_HEIGHT_CHECK = 0,
	NEAREST_NODE_DONT_DO_HEIGHT_CHECK = 1
};

struct pathnodeRange_t
{
	float minSqDist;
	float fAngleMin;
	float fAngleMax;
	bool anyAngle;
};

struct pathlocal_t
{
	int iNodeCount;
	pathnode_t *Nodes;
	int iChainNodeCount;
	unsigned short *ChainNodes;
	unsigned short *ChainNodesRev;
	pathnode_tree_t *pNodeTree;
	struct {
		vec3_t origin;
		float maxDist;
		float maxDistSq;
		float maxHeightSq;
		int typeFlags;
		pathsort_t *nodes;
		int maxNodes;
		int nodeCount;
	} circle;
	PathLinkInfo *pathLinkInfoArray;
	byte *pPathVis;
};

#define PATH_MAX_NODES 0x2000
#define PATH_MAX_TOTAL_LINKS 0x80000

#define PNF_DONTLINK    0x1
#define PNF_NOTCHAIN    0x2
#define PNF_DONTSTAND   0x4
#define PNF_DONTCROUCH  0x8
#define PNF_DONTPRONE   0x10
#define PNF_PRIORITY    0x40
#define PNF_HASANGLES   0x8000

// all cover, conceal and turret nodes
#define NODE_MASK_COVER 0x41ffc

extern const char *nodeStringTable[];
extern ALIGNED(128) pathlocal_t g_path;

// pathnode.cpp
void TurretNode_GetAngles(const pathnode_t *node, float *angleMin, float *angleMax);
void Path_GetType(pathnode_t *node, int offset);
void Scr_SetPathnodeField(int entnum, int offset);
void Scr_GetPathnodeField(int entnum, int offset);
int Path_ConvertNodeToIndex(const pathnode_t *node);
qboolean Path_IsDynamicBlockingEntity(gentity_t *ent);
void GScr_AddFieldsForPathnode();
pathnode_t *Scr_GetPathnode(unsigned int index);
bool Path_CompareNodesIncreasing( const pathsort_t &ps1, const pathsort_t &ps2 );
pathnode_t *Path_ConvertIndexToNode(int index);
int Path_NodeCount();
void Path_Init(qboolean restart);
qboolean Path_IsBadPlaceLink(int iNodeNumFrom, int iNodeNumTo, team_t eTeam);
void Path_InitPaths();
void Path_AttachSentientToChainNode(sentient_t *sentient, unsigned short targetname);
pathnode_t *Path_FirstNode(int iTypeFlags);
pathnode_t *Path_NextNode(pathnode_t *pPrevNode, int iTypeFlags);
void Path_DissociateSentient(sentient_t *sentient);
int Path_AllowedStancesForNode(pathnode_t *node);
const int Path_SaveIndex(pathnode_t *node);
pathnode_t *Path_LoadNode(int iIndex);
void Path_ConnectPathsForEntity(gentity_t *ent);
qboolean Path_IsNodeInArc(pathnode_t *pNode, const float *origin, float radius, float angle0, float angle1, float halfHeight);
int Path_NodesInCylinder(const float *origin, float maxDist, float maxHeight, pathsort_t *nodes, int maxNodes, int typeFlags);
void Path_DrawDebugFindPath(const float *vOrigin);
pathnode_t *Path_FindChainPos(const float *vOrigin, pathnode_t *pPrevChainPos);
void Path_DrawDebugNoLinks(const pathnode_t *node);
void Path_UpdateArcBadPlaceCount(badplace_arc_t *arc, int teamflags, int delta);
void Path_DrawDebugNode(const float *cameraPos, const pathnode_t *node);
void Path_DrawFriendlyChain();
void Scr_AddPathnode(pathnode_t *node);
void G_FreePathnodesScriptInfo();
qboolean Path_NodesVisible(const pathnode_t *pNode1, const pathnode_t *pNode2);
qboolean Path_ExpandedNodeVisible(const pathnode_t *pNode1, const pathnode_t *pNode2);
void G_DropPathnodesToFloor();
void Path_ClaimNode(pathnode_t *node, sentient_t *pClaimer);
void G_SpawnPathnodeDynamic();
void Path_MarkNodeInvalid(pathnode_t *node, team_t eTeam);
qboolean Path_CanClaimNode(const pathnode_t *node, sentient_t *claimer);
void Path_RelinquishNodeNow(sentient_t *pClaimer);
void Path_RelinquishNodeSoon(sentient_t *pClaimer);
void Path_Shutdown();
void Path_ForceClaimNode(pathnode_t *node, sentient_t *pClaimer);
pathnode_t *Path_NearestNodeNotCrossPlanes(const float *vOrigin, pathsort_t *nodes, int iTypeFlags, float fMaxDist, vec2_t *vNormal, float *fDist, int iPlaneCount, int *returnCount, nearestNodeHeightCheck heightCheck);
pathnode_t *Path_NearestNode(const float *vOrigin, pathsort_t *nodes, int iTypeFlags, float fMaxDist, int *returnCount, nearestNodeHeightCheck heightCheck);
void Path_DrawDebugNearestNode( const vec3_t vOrigin );
void Path_DisconnectPathsForEntity(gentity_t *ent);
void Path_AutoDisconnectPaths();
void Scr_GetNode();
void Scr_GetNodeArray();
void Scr_GetAllNodes();
void WriteEntityDisconnectedLinks(gentity_t *ent, SaveGame *save);
void ReadEntityDisconnectedLinks(gentity_t *ent, SaveGame *save);
void Path_DrawVisData();
void Path_DrawDebug();
void Scr_SetNodePriority();
void Scr_IsNodeOccupied();
void Scr_SetTurretNode();
void Scr_UnsetTurretNode();
pathnode_t *Path_ChooseChainPos(pathnode_t *pRefPos, int iFollowMin, int iFollowMax, actor_t *pClaimer, qboolean chainFallback);

// pathnode_load_obj.cpp
const char *G_PathsError();
pathnode_t *Path_CreateNodes();
void Path_InitStatic();
void Path_ShutdownStatic();
void Scr_FreePathnodeFields(pathnode_t *node);
void Path_SavePaths();
void G_SpawnPathnodeStatic(SpawnVar *spawnVar, const char *classname);
void Path_FindOverlappingNodes();
void Path_ConnectPaths(byte **pathVis, pathnode_tree_t **nodeTree);
void Path_LoadPaths(int *visBytes, byte **pathVis, int *nodeTreeCount, pathnode_tree_t **nodeTree);
int Path_BuildChains(unsigned short **chainNodes, unsigned short **chainNodesRev);

#define Path_IsCoverNode( node ) ( ( 1 << (node)->constant.type ) & NODE_MASK_COVER )

#define Path_IsValidClaimNode( node ) ( (node)->constant.spawnflags & PNF_HASANGLES )
