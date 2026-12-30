#pragma once

// The path an actor follows

struct pathpoint_t
{
	vec3_t vOrigPoint;
	vec2_t fDir2D;
	vec_t fOrigLength;
	int iNodeNum;
};

struct path_t
{
	pathpoint_t pts[32];
	short wPathLen;
	short wOrigPathLen;
	short wDodgeCount;
	short wNegotiationStartNode;
	short lookaheadNextNode;
	short wDodgeEntity;
	vec3_t vFinalGoal;
	vec3_t lookaheadDir;
	vec2_t forwardLookaheadDir2D;
	float fLookaheadDist;
	float fLookaheadAmount;
	float fLookaheadDistToNextNode;
	int flags;
	int iPathTime;
	team_t eTeam;
	vec_t fCurrLength;
	vec3_t vCurrPoint;
	int iPathEndTime;
};

struct path_trim_t
{
	int iIndex;
	int iDelta;
};

struct pathsort_t
{
	pathnode_t *node;
	float metric;
};

void __fastcall Path_Clear(path_t *pPath);
void __fastcall Path_BeginTrim(path_t *pPath, path_trim_t *pTrim);
void __fastcall Path_Begin(path_t *pPath);
const bool __fastcall Path_Exists(const path_t *pPath);
const qboolean __fastcall Path_CompleteLookahead(const path_t *pPath);
const qboolean __fastcall Path_AttemptedCompleteLookahead(const path_t *pPath);
const qboolean __fastcall Path_UsesObstacleNegotiation(const path_t *pPath);
const qboolean __fastcall Path_AllowsObstacleNegotiation(const path_t *pPath);
void __fastcall Path_GetObstacleNegotiationScript(const path_t *pPath, scr_animscript_t *animscript);
bool __fastcall Path_NeedsReevaluation(const path_t *pPath);
qboolean __fastcall Path_DistanceGreaterThan(path_t *pPath, float fDist);
qboolean __fastcall Path_FailedLookahead(path_t *pPath);
bool __fastcall Path_WithinApproxDist(path_t *pPath, float checkDist);
int __fastcall Path_AllowedStancesForPath(path_t *pPath);
qboolean __fastcall Path_ContainsBadPlaceLink(path_t *pPath, team_t eTeam);
void __fastcall Path_DebugDraw(path_t *pPath, const float *vStartPos, qboolean bDrawLookahead);
qboolean __fastcall Path_ClipToGoal(path_t *pPath, const actor_goal_t *goal);
qboolean __fastcall Path_EncroachesPoint2D(path_t *pPath, const float *vStart, const float *vPoint, float fMinDistSqrd);
qboolean __fastcall Path_GetForwardStartPos(path_t *pPath, const float *vStartPos, float *vForwardStartPos);
qboolean __fastcall Path_TrimToSeePoint(path_t *pPath, path_trim_t *pTrim, actor_t *pActor, float fMaxDistSqrd, int iIgnoreEntityNum, const float *vPoint);
bool __fastcall Path_PredictionTrace(const float *vStartPos, const float *vEndPos, int entityIgnore, int mask, float *vTraceEndPos, float stepheight);
bool __fastcall Path_PredictionTraceCheckForEntities(const float *vStartPos, const float *vEndPos, const int *entities, int entityCount, int entityIgnore, int mask, float *vTraceEndPos);
qboolean Path_LookaheadPredictionTrace(path_t *pPath, const float *vStartPos, const float *vEndPos);
bool __fastcall Path_HasNegotiationNode(const path_t *path);
qboolean __fastcall Path_IsTrimmed(path_t *pPath);
void __fastcall Path_AddTrimmedAmount(path_t *pPath, const float *vStartPos);
qboolean __fastcall Path_MayFaceEnemy(path_t *pPath, float *vEnemyDir, float *vOrg);
bool __fastcall Path_AttemptDodge(path_t *pPath, const float *vOrg, const float *vDodgeStart, const float *vDodgeEnd, int startIndex, const int *entities, int entityCount, int entityIgnore, int mask, qboolean bCheckLookahead);
const pathnode_t *__fastcall Path_FindFacingNode(sentient_t *pSelf, sentient_t *pOther, sentient_info_t *pInfo);
const qboolean __fastcall Path_FindPathInCylinderNearNotCrossPlanes(path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, const actor_goal_t *goal, float fWithinDistSqrd, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathInCylinderNear(path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, const actor_goal_t *goal, float fWithinDistSqrd, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathFromAwayNotCrossPlanes(path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vAwayFromPos, float fDistAway, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathAwayNotCrossPlanes(path_t *pPath, team_t eTeam, const float *vStartPos, const float *vAwayFromPos, float fDistAway, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathFromAway(path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vAwayFromPos, float fDistAway, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathAway(path_t *pPath, team_t eTeam, const float *vStartPos, const float *vAwayFromPos, float fDistAway, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathFromToNotCrossPlanes(path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, pathnode_t *pNodeTo, const float *vGoalPos, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathFromNotCrossPlanes(path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vGoalPos, vec2_t *vNormal, float *fDist, int iPlaneCount, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPath(path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathFrom(path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, const float *vGoalPos, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathFromTo(path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, pathnode_t *pNodeTo, const float *vGoalPos, qboolean bAllowNegotiationLinks);
const qboolean __fastcall Path_FindPathWithWidth(path_t *pPath, team_t eTeam, const float *vStartPos, const float *vGoalPos, qboolean bAllowNegotiationLinks, float width, float *perp);
const qboolean __fastcall Path_FindPathFromToWithWidth(path_t *pPath, team_t eTeam, pathnode_t *pNodeFrom, const float *vStartPos, pathnode_t *pNodeTo, const float *vGoalPos, qboolean bAllowNegotiationLinks, float width, float *perp);
void __fastcall Path_UpdateLookahead(path_t *pPath, const float *vStartPos, qboolean bReduceLookaheadAmount, qboolean bTrimAmount);
pathnode_t *__fastcall Path_FindCloseNode(team_t eTeam, pathnode_t *pNodeFrom, const float *vGoalPos, qboolean bAllowNegotiationLinks);
