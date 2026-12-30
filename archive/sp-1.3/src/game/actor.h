#pragma once

// AI enums, the state function table and actor_s

#include "actor_navigation.h"
#include "actor_physics.h"
#include "actor_suppression.h"
#include "actor_threat.h"

enum ai_state_e
{
	AIS_INVALID = 0,
	AIS_KEEPCURRENT = 0,
	AIS_SETABLE_FIRST = 1,
	AIS_EXPOSED = 1,
	AIS_DEFAULT = 1,
	AIS_TURRET = 2,
	AIS_GRENADE_RESPONSE = 3,
	AIS_BADPLACE_FLEE = 4,
	AIS_DEATH = 5,
	AIS_SETABLE_LAST = 5,
	AIS_PUSHABLE_FIRST = 6,
	AIS_PAIN = 6,
	AIS_SCRIPTEDANIM = 7,
	AIS_CUSTOMANIM = 8,
	AIS_NEGOTIATION = 9,
	AIS_PUSHABLE_LAST = 9,
	AIS_COUNT = 10
};
typedef enum ai_state_e ai_state_t;

enum ai_state_transition_t
{
	AIS_TRANSITION_CANONICAL = -1,
	AIS_TRANSITION_NONE = 0,
	AIS_TRANSITION_SET = 1,
	AIS_TRANSITION_PUSH = 2,
	AIS_TRANSITION_POP = 3
};

struct ai_transition_cmd_t
{
	ai_state_transition_t eTransition;
	ai_state_t eState;
};

enum ai_substate_e
{
	STATE_EXPOSED_COMBAT = 100,
	STATE_EXPOSED_NONCOMBAT = 101,
	STATE_EXPOSED_REACQUIRE_MOVE = 102,
	STATE_DEATH_PRECLEANUP = 200,
	STATE_DEATH_POSTCLEANUP = 201,
	STATE_GRENADE_FLEE = 300,
	STATE_GRENADE_TAKECOVER = 301,
	STATE_GRENADE_COWER = 302,
	STATE_GRENADE_COMBAT = 303,
	STATE_GRENADE_COVERATTACK = 304,
	STATE_GRENADE_ACQUIRE = 305,
	STATE_GRENADE_THROWBACK = 306
};
typedef enum ai_substate_e ai_substate_t;

enum ai_stance_e
{
	STANCE_BAD = 0,
	STANCE_STAND = 1,
	STANCE_CROUCH = 2,
	STANCE_PRONE = 4,
	STANCE_ANY = 7
};
typedef enum ai_stance_e ai_stance_t;

enum actor_think_result_t
{
	ACTOR_THINK_DONE = 0,
	ACTOR_THINK_REPEAT = 1,
	ACTOR_THINK_MOVE_TO_BODY_QUEUE = 2
};

struct ai_funcs_s
{
	bool (__fastcall *pfnStart)( actor_t *self, ai_state_t ePrevState );
	void (__fastcall *pfnFinish)( actor_t *self, ai_state_t eNextState );
	void (__fastcall *pfnSuspend)( actor_t *self, ai_state_t eNextState );
	bool (__fastcall *pfnResume)( actor_t *self, ai_state_t ePrevState );
	actor_think_result_t (__fastcall *pfnThink)( actor_t *self );
	void (__fastcall *pfnTouch)( actor_t *self, gentity_t *pOther );
	void (__fastcall *pfnPain)( actor_t *self, gentity_t *attacker, int iDamage, const float *vPoint, const int iMod, const float *vDir, int hitLoc );
};

struct vis_cache_s
{
	bool bVisible;
	int iLastUpdateTime;
	int iLastVisTime;
};

struct sentient_info_s
{
	vis_cache_t VisCache;
	int iLastAttackMeTime;
	int lastKnownPosTime;
	int attackTime;
	vec3_t vLastKnownPos;
	pathnode_t *pLastKnownNode;
	vec3_t vKnownFromPos;
	vec3_t engagementPoint;
	int engagementTime;
};

enum ai_animmode_t
{
	AI_ANIM_UNKNOWN = 0,
	AI_ANIM_MOVE_CODE = 1,
	AI_ANIM_USE_POS_DELTAS = 2,
	AI_ANIM_USE_ANGLE_DELTAS = 3,
	AI_ANIM_USE_BOTH_DELTAS = 4,
	AI_ANIM_USE_BOTH_DELTAS_NOCLIP = 5,
	AI_ANIM_USE_BOTH_DELTAS_NOGRAVITY = 6,
	AI_ANIM_USE_BOTH_DELTAS_ZONLY_PHYSICS = 7,
	AI_ANIM_NOPHYSICS = 8
};

enum ai_teammove_t
{
	AI_TEAMMOVE_TRAVEL = 0,
	AI_TEAMMOVE_WAIT = 1,
	AI_TEAMMOVE_SLOW_DOWN = 2
};

enum ai_orient_mode_t
{
	AI_ORIENT_INVALID = 0,
	AI_ORIENT_DONT_CHANGE = 1,
	AI_ORIENT_TO_MOTION = 2,
	AI_ORIENT_TO_ENEMY = 3,
	AI_ORIENT_TO_ENEMY_OR_MOTION = 4,
	AI_ORIENT_TO_ENEMY_OR_MOTION_SIDESTEP = 5,
	AI_ORIENT_TO_GOAL = 6,
	AI_ORIENT_COUNT = 7
};

struct ai_orient_t
{
	ai_orient_mode_t eMode;
	float fDesiredLookPitch;
	float fDesiredLookYaw;
	float fDesiredBodyYaw;
};

enum ai_traverse_mode_t
{
	AI_TRAVERSE_INVALID = 0,
	AI_TRAVERSE_GRAVITY = 1,
	AI_TRAVERSE_NOGRAVITY = 2,
	AI_TRAVERSE_NOCLIP = 3,
	AI_TRAVERSE_COUNT = 4
};

struct actor_goal_s
{
	vec3_t pos;
	float radius;
	float height;
	gentity_t *volume;
};

enum aiGoalSources
{
	AI_GOAL_SRC_SCRIPT_GOAL = 0,
	AI_GOAL_SRC_SCRIPT_ENTITY_GOAL = 1,
	AI_GOAL_SRC_FRIENDLY_CHAIN = 2,
	AI_GOAL_SRC_ENEMY = 3
};

struct actor_s
{
	gentity_t *ent;
	sentient_t *sentient;
	ai_state_t eState[5];
	int iStateLevel;
	int iStateTime;
	int preThinkTime;
	ai_substate_t eSubState;
	int lastCoverTime;
	ai_transition_cmd_t StateTransitions[11];
	int iTransitionCount;
	ai_state_t eSimulatedState[5];
	int iSimulatedStateLevel;
	int iPainTime;
	int iCritSectTime;
	scr_string_t critSectName;
	qboolean bAllowDeath;
	qboolean bDelayedDeath;
	float accuracy;
	float accuracyStationaryMod;
	unsigned int missCount;
	unsigned int hitCount;
	float debugLastAccuracy;
	int lastShotTime;
	scr_string_t properName;
	scr_string_t weaponName;
	int iTraceCount;
	float fLookPitch;
	float fLookYaw;
	vec3_t vLookForward;
	vec3_t vLookRight;
	vec3_t vLookUp;
	ai_orient_t CodeOrient;
	ai_orient_t ScriptOrient;
	float fDesiredBodyYaw;
	int desiredBodyYawTime;
	int faceEnemyStartTime;
	int faceEnemyEndTime;
	unsigned short aimLow;
	unsigned short aimLevel;
	unsigned short aimHigh;
	unsigned short shootLow;
	unsigned short shootLevel;
	unsigned short shootHigh;
	unsigned short animProneLow;
	unsigned short animProneLevel;
	unsigned short animProneHigh;
	scr_string_t anim_pose;
	float fInvProneAnimLowPitch;
	float fInvProneAnimHighPitch;
	float fProneLastDiff;
	qboolean bProneOK;
	actor_prone_info_t ProneInfo;
	int iEyeInfoTime;
	vec3_t vEyePos;
	vec3_t vEyeDir;
	int iMuzzleInfoTime;
	vec3_t vMuzzlePos;
	vec3_t vMuzzleDir;
	qboolean bDoLookAt;
	vec3_t vLookAtPos;
	float fLookAtTurnAngle;
	float fLookAtTurnSpeed;
	float fLookAtTurnAccel;
	qboolean bLookAtSetup;
	float fLookAtAnimYawLimit;
	float fLookAtYawLimit;
	unsigned short animLookAtStraight;
	unsigned short animLookAtLeft;
	unsigned short animLookAtRight;
	int iLookAtBlendEndTime;
	float fLookAtAnimBlendRate;
	float fLookAtLimitBlendRate;
	int iDamageTaken;
	int iDamageYaw;
	vec3_t damageDir;
	scr_string_t damageHitLoc;
	scr_string_t damageWeapon;
	ai_stance_t eAllowedStances;
	scr_thread_t AnimScriptHandle;
	scr_animscript_t *pAnimScriptFunc;
	scr_animscript_t AnimScriptSpecific;
	ai_traverse_mode_t eTraverseMode;
	byte moveMode;
	ai_animmode_t eAnimMode;
	ai_animmode_t eScriptSetAnimMode;
	bool bUseGoalWeight;
	actor_physics_t Physics;
	path_t Path;
	float fWalkDist;
	path_trim_t TrimInfo;
	int iFollowMin;
	int iFollowMax;
	float fInterval;
	int iTeamMoveWaitTime;
	int iTeamMoveDodgeTime;
	actor_t *pPileUpActor;
	gentity_t *pPileUpEnt;
	float fGoalAngles;
	qboolean bDontAvoidPlayer;
	short chainFallback;
	bool holdGround;
	float sideMove;
	byte keepClaimedNode;
	byte keepClaimedNodeInGoal;
	int mayMoveTime;
	actor_goal_t codeGoal;
	aiGoalSources codeGoalSrc;
	actor_goal_t scriptGoal;
	gentity_t *scriptGoalEnt;
	float pathEnemyLookahead;
	float pathEnemyFightDist;
	bool useEnemyGoal;
	pathnode_t *pDesiredChainPos;
	qboolean bPacifist;
	int iPacifistWait;
	pathnode_t *pPotentialCoverNode[1000];
	int iPotentialCoverNodeCount;
	pathnode_t *pPotentialReacquireNode[10];
	int iPotentialReacquireNodeCount;
	scr_animscript_t *pAttackScriptFunc;
	float fovDot;
	float fMaxSightDistSqrd;
	sentient_info_t sentientInfo[33];
	sentient_t *pFavoriteEnemy;
	vec3_t lastEnemySightPos;
	bool lastEnemySightPosValid;
	int faceLikelyEnemyPathTime;
	ai_suppression_t Suppressant[4];
	int iSuppressionWait;
	potential_threat_t potentialThreat;
	float grenadeAwareness;
	gentity_t *pGrenade;
	int iGrenadeWeaponIndex;
	scr_string_t GrenadeTossMethod;
	qboolean bGrenadeTossValid;
	qboolean bGrenadeTargetValid;
	int iGrenadeAmmo;
	vec3_t vGrenadeTossPos;
	vec3_t vGrenadeTargetPos;
	vec3_t vGrenadeTossVel;
	vec3_t vRefPos;
	float fRefDistSqrd;
	bool inuse;
	gentity_t *pTurret;
	unsigned short turretAnim;
	byte turretAnimSet;
	byte useable;
	qboolean bDropWeapon;
	qboolean bDrawOnCompass;
	int iUseHintString;
	qboolean isInBadPlace;
	float badPlaceAwareness;
	vec3_t goodShootPos;
	int goodShootPosValid;
	scr_string_t scriptState;
	scr_string_t lastScriptState;
	scr_string_t stateChangeReason;
	gentity_t *pCloseEnt;
	int moveHistoryIndex;
	vec2_t moveHistory[10];
	const char *pszDebugInfo;
};

struct team_move_context_t
{
	actor_t *self;
	vec2_t vVelSelf;
	vec3_t vOrgSelf;
	vec2_t vVelDirSelf;
	float fVelSelfSqrd;
	float fDeltaCorrection;
	float fIntervalSqrd;
	float fWalkIntervalSqrd;
	float fMaxIntervalSqrd;
	qboolean bFailedLookahead;
	float fDodgePosDeltaLengthSqrd;
	int dodgeEntities[33];
	int dodgeEntityCount;
	sentient_t *pDodgeOther;
	bool bPileUp;
	float fSlowDownPosDeltaLengthSqrd;
	sentient_t *pSlowDownOther;
	vec2_t vVelSlowDownOther;
};

enum enumForceSpawn
{
	CHECK_SPAWN,
	FORCE_SPAWN
};

extern const float ACTOR_EYE_OFFSET;
extern const float ACTOR_ASSUMED_PATH_SPEED;
extern const int ACTOR_MAX_HEALTH;
extern const int ACTOR_TEAMMOVE_WAIT_TIME;
#define MAX_ACTORS 32
#define MAX_ACTOR_CORPSES 64
#define MAX_ACTOR_CLIENT_TREES 96

// what beginPrediction saves and endPrediction restores
struct actorBackup_s
{
	ai_animmode_t eAnimMode;
	ai_animmode_t eDesiredAnimMode;
	ai_animmode_t eScriptSetAnimMode;
	bool bUseGoalWeight;
	actor_physics_t Physics;
	ai_orient_t ScriptOrient;
	ai_orient_t CodeOrient;
	float fDesiredBodyYaw;
	vec3_t currentOrigin;
	vec3_t currentAngles;
	vec3_t vLookForward;
	vec3_t vLookRight;
	vec3_t vLookUp;
};

extern const vec3_t actorMins;
extern const vec3_t actorMaxs;
extern scr_anim_t g_animRoot;
extern const ai_funcs_t AIFuncTable[10];
extern char *ai_orient_mode_text[7];

// actor.cpp
void VisCache_Update(vis_cache_t *pCache, bool bVisible);
void Actor_ClearMoveHistory(actor_t *self);
void __fastcall Actor_SetGoalRadius(actor_goal_t *goal, float radius);
void __fastcall Actor_SetGoalHeight(actor_goal_t *goal, float height);
int G_GetActorCorpseIndex(gentity_t *ent);
void Actor_ClearPileUp(actor_t *self);
actor_t *Actor_FirstActor(int iTeamFlags);
actor_t *Actor_NextActor(actor_t *pPrevActor, int iTeamFlags);
void G_InitActors();
XAnimTree_s *G_GetActorCorpseIndexAnimTree(int index);
void Actor_FinishSpawning(actor_t *self);
void Actor_InitAnimScript(actor_t *self);
void Actor_DissociateEntity(actor_t *self, gentity_t *other);
void Actor_ClearKeepClaimedNode(actor_t *self);
void Actor_UpdateLastEnemySightPos(actor_t *self);
void Actor_PopState(actor_t *self);
bool Actor_PointAt(const float *vPoint, const float *vGoalPos);
bool Actor_PointAtGoal(const float *vPoint, const actor_goal_t *goal);
bool Actor_PointNearNode(const float *vPoint, const pathnode_t *node);
void Actor_CorpseThink(gentity_t *self);
void Actor_Touch(gentity_t *self, gentity_t *other, qboolean bTouched);
bool Actor_IsDying(const actor_t *self);
void __fastcall Actor_SetLookAngles(actor_t *self, float fPitch, float fYaw);
void Actor_GetEyeOffset(actor_t *self, float *vEyePosOut);
void actor_controller(const gentity_t *self, int *partBits);
bool __fastcall Actor_PointNearGoal(const float *vPoint, const actor_goal_t *goal, float buffer);
bool __fastcall Actor_KnowAboutEnemy(actor_t *self, qboolean hadPath);
bool __fastcall Actor_HasPath(actor_t *self);
void __fastcall Actor_ClearPath(actor_t *self);
void Actor_PredictAnim(actor_t *self);
void Actor_BeginTrimPath(actor_t *self);
qboolean Actor_TrimPathToAttack(actor_t *self);
void __fastcall Actor_SetDesiredBodyAngle(ai_orient_t *pOrient, float fAngle);
bool Actor_IsMoving(actor_t *self);
void Actor_SetOrientMode(actor_t *self, ai_orient_mode_t eMode);
int G_GetActorFriendlyIndex(int iEntNum);
void Actor_ClearScriptOrient(actor_t *self);
bool __fastcall Actor_IsInsideArc(actor_t *self, const float *origin, float radius, float angle0, float angle1, float halfHeight);
void Actor_SetSubState(actor_t *self, ai_substate_t eSubState);
void SentientInfo_Copy(sentient_info_t *pTo, const sentient_info_t *pFrom);
void Actor_GetDebugEyePosition(actor_t *self, float *vEyePosOut);
qboolean __fastcall Actor_GetMuzzleInfo(actor_t *self, float *vOrigin, float *vForward);
void Actor_UpdateLastKnownPos(actor_t *self, sentient_t *other);
void Actor_GetEyeDirection(actor_t *self, float *vEyeDir);
void Actor_GetEyePosition(actor_t *self, float *vEyePosOut);
void Actor_UpdateMoveHistory(actor_t *self);
void Actor_Free(actor_t *actor);
void Actor_UpdatePileUp(actor_t *self);
int G_GetFreeActorCorpseIndex();
void Actor_UpdateDesiredChainPos(actor_t *self);
void Actor_UpdateGoalPos(actor_t *self);
void ActorCorpse_Free(gentity_t *ent);
XAnimTree_s *G_GetActorCorpseAnimTree(gentity_t *ent);
void __fastcall Path_UpdateMovementDelta(actor_t *self, float fMoveDist);
bool Actor_InScriptedState(const actor_t *self);
qboolean Actor_droptofloor(gentity_t *ent);
void Actor_GetCorpseAngles(int iEntNum, int iClipMask, const float *vOrigin, float fYaw, float *pfCorpsePitch, float *pfCorpseRoll, float *pfCorpseHeight);
void Actor_OrientCorpseToGround(gentity_t *self, qboolean bLerp);
void Actor_SetState(actor_t *self, ai_state_t eState);
XAnimTree_s *G_GetActorAnimTree(actor_t *actor);
void Actor_BecomeCorpse(gentity_t *self);
void Actor_UpdateProneInformation(actor_t *self, qboolean bDoProneCheck);
int Actor_CheckArmor(actor_t *self, int damage, int dflags);
void Actor_EntInfo(gentity_t *self, float *source);
void Actor_DissociateSentient(actor_t *self, sentient_t *other, team_t eOtherTeam);
qboolean Actor_PushState(actor_t *self, ai_state_t eState);
void __fastcall Actor_SetDesiredAngles(ai_orient_t *pOrient, float fPitch, float fYaw);
void Actor_PreThink(actor_t *self);
void Actor_Die(gentity_t *self, gentity_t *pInflictor, gentity_t *pAttacker, int iDamage, int iMod, int iWeapon, const float *vDir, int hitLoc);
bool Actor_TryUseEnemyGoal(actor_t *self);
void Actor_CheckCollisions(actor_t *self);
qboolean Actor_AtClaimNode(actor_t *self);
void Actor_Pain(gentity_t *self, gentity_t *pAttacker, int iDamage, const float *vPoint, int iMod, const float *vDir, int hitLoc);
void Actor_FreeExpendable();
void Actor_FinishSpawningAll();
qboolean SP_actor(gentity_t *ent);
void Actor_FaceVector(ai_orient_t *pOrient, const float *v);
void Actor_FaceLikelyEnemyPath(actor_t *self, ai_orient_t *pOrient);
void Actor_FaceEnemy(actor_t *self, ai_orient_t *pOrient);
void Actor_DecideOrientation(actor_t *self);
void Actor_NodeClaimRevoked(actor_t *self, int invalidTime);
bool __fastcall Actor_FindPath(actor_t *self, float *vGoalPos, qboolean bAllowNegotiationLinks);
void __fastcall Actor_RecalcPath(actor_t *self);
void Actor_DoMove(actor_t *self);
bool __fastcall Actor_FindPathToNode(actor_t *self, pathnode_t *pGoalNode, qboolean bSuppressable);
bool __fastcall Actor_FindPathToSentient(actor_t *self, sentient_t *pGoalEnt, qboolean bSuppressable);
void __fastcall Actor_FindPathInGoalNear(actor_t *self, const float *vGoalPos, float fWithinDistSqrd);
void __fastcall Actor_FindPathAway(actor_t *self, const float *vBadPos, float fMinSafeDist, qboolean bSuppressable, qboolean bAllowNegotiationLinks);
void Actor_BadPlacesChanged();
void Actor_UpdateAnglesAndDelta(actor_t *self);
void Actor_PredictOriginAndAngles(actor_t *self);
void Actor_UpdateOriginAndAngles(actor_t *self);
void Actor_ClipPathToGoal(actor_t *self);
bool Actor_IsNearClaimedNode(actor_t *self);
void Actor_PostThink(actor_t *self);
void Actor_Think(gentity_t *self);
bool Actor_KeepClaimedNode(actor_t *self);
bool Actor_IsAtGoal(actor_t *self);
void Actor_FindPathToGoal(actor_t *self);

// actor_team_move.cpp
bool Actor_TeamMoveCalcMovementDir(team_move_context_t *context, ai_teammove_t *result);
void Actor_MoveAlongPathWithTeam(actor_t *self, unsigned char bRun, unsigned char bUseInterval, unsigned char bAllowGoalPileUp);

// actor_cover.cpp
pathnode_t *__fastcall Actor_Cover_GetCoverNode(actor_t *self);
void __fastcall Actor_DebugDrawNodesInVolume(actor_t *self);
const qboolean __fastcall Actor_Cover_PickAttackScript(actor_t *self, const pathnode_t *node, unsigned char checkEnemyRange, scr_animscript_t **pAttackScriptFunc);
bool __fastcall Actor_Cover_IsValidCover(actor_t *self, const pathnode_t *node);
float Actor_Cover_ScoreOnNodeAngle(actor_t *self, const pathnode_t *node);
pathnode_t *__fastcall Actor_Cover_FindCoverFromPoint(actor_t *self, const float *vPoint, float fMinSafeDist);
int __fastcall Actor_Cover_FindBestCoverList(actor_t *self, pathnode_t *ignoreNode, pathnode_t *preferNode, pathnode_t *betterThenNode, pathnode_t **bestNodes, int bestNodesInList);
void __fastcall Actor_Cover_FindCoverNode(actor_t *self);
pathnode_t *__fastcall Actor_Cover_FindBestCover(actor_t *self, pathnode_t *ignoreNode, pathnode_t *preferNode, pathnode_t *betterThenNode);
bool __fastcall Actor_Cover_UseCoverNode(actor_t *self, pathnode_t *node);

// actor_animscripted.cpp
bool __fastcall Actor_ScriptedAnim_Start(actor_t *self, ai_state_t ePrevState);
void __fastcall Actor_ScriptedAnim_Finish(actor_t *self, ai_state_t eNextState);
bool __fastcall Actor_CustomAnim_Start(actor_t *self, ai_state_t ePrevState);
actor_think_result_t __fastcall Actor_CustomAnim_Think(actor_t *self);
actor_think_result_t __fastcall Actor_ScriptedAnim_Think(actor_t *self);

// actor_negotiation.cpp
bool __fastcall Actor_Negotiation_Start(actor_t *pSelf, ai_state_t ePrevState);
actor_think_result_t __fastcall Actor_Negotiation_Think(actor_t *pSelf);

// actor_grenade.cpp
qboolean __fastcall Actor_Grenade_IsPointSafe(actor_t *self, const float *vPoint);
void __fastcall Actor_DissociateGrenade(gentity_t *pGrenade);
void __fastcall Actor_Grenade_Attach(actor_t *self);
bool __fastcall Actor_Grenade_Resume(actor_t *self, ai_state_t ePrevState);
void G_DrawGrenadeHints();
void SP_info_grenade_hint(gentity_t *ent);
qboolean __fastcall Actor_Grenade_IsSafeTarget(actor_t *self, const float *vTargetPos, int iWeapID);
qboolean __fastcall Actor_Grenade_CheckInfiniteEnergyToss(actor_t *self, const float *vFrom, const float *vLand, float *vVelOut);
qboolean __fastcall Actor_Grenade_CheckMaximumEnergyToss(actor_t *self, const float *vFrom, const float *vLand, qboolean bLob, float *vVelOut);
void __fastcall Actor_Grenade_Detach(actor_t *self);
void __fastcall Actor_Grenade_DropIfHeld(actor_t *self);
bool __fastcall Actor_Grenade_GetTossPositionsFromHints(const float *vFrom, const float *vTargetPos, unsigned int method, float *vLand);
void __fastcall Actor_Grenade_GetTossPositions(const float *vFrom, const float *vTargetPos, float *vLand, int grenadeWPID);
qboolean __fastcall Actor_Grenade_CheckGrenadeHintToss(actor_t *self, const float *vFrom, const float *vLand, float *vVelOut);
qboolean __fastcall Actor_Grenade_CheckMinimumEnergyToss(actor_t *self, const float *vFrom, const float *vLand, float *vVelOut);
qboolean __fastcall Actor_Grenade_CheckTossPos(actor_t *self, const float *vStandPos, const float *vOffset, const float *vTargetPos, unsigned int method, float *vPosOut, float *vVelOut, qboolean bRechecking);
qboolean __fastcall Actor_Grenade_CheckToss(actor_t *self, const float *vStandPos, const float *vOffset, unsigned int method, float *vPosOut, float *vVelOut, qboolean bRechecking);
void __fastcall Actor_Grenade_Finish(actor_t *self, ai_state_t eNextState);
void __fastcall Actor_Grenade_Suspend(actor_t *self, ai_state_t eNextState);
void __fastcall Actor_GrenadePing(actor_t *self, gentity_t *pGrenade);
actor_think_result_t __fastcall Actor_Grenade_Think(actor_t *self);
void __fastcall Actor_GrenadeBounced(gentity_t *pGrenade, gentity_t *pHitEnt);
bool __fastcall Actor_Grenade_Start(actor_t *self, ai_state_t ePrevState);

// actor_turret.cpp
bool __fastcall Actor_Turret_Start(actor_t *self, ai_state_t ePrevState);
bool Actor_IsUsingTurret(actor_t *self);
void __fastcall Actor_Turret_Touch(actor_t *self, gentity_t *pOther);
qboolean Actor_UseTurret(actor_t *self, gentity_t *pTurret);
void __fastcall Actor_Turret_Finish(actor_t *self, ai_state_t eNextState);
void __fastcall Actor_Turret_Suspend(actor_t *self, ai_state_t eNextState);
void Actor_StopUseTurret(actor_t *self);
actor_think_result_t __fastcall Actor_Turret_Think(actor_t *self);
void __fastcall Actor_Turret_Pain(actor_t *self, gentity_t *pAttacker, int iDamage, const float *vPoint, int iMod, const float *vDir, int hitLoc);

// actor_generic.cpp
void __fastcall Actor_Generic_Finish(actor_t *self, ai_state_t eNextState);
void __fastcall Actor_Generic_Suspend(actor_t *self, ai_state_t eNextState);
bool __fastcall Actor_Generic_Resume(actor_t *self, ai_state_t ePrevState);
void __fastcall Actor_Generic_Pain(actor_t *self, gentity_t *attacker, int iDamage, const float *vPoint, int iMod, const float *vDir, int hitLoc);
void __fastcall Actor_Generic_Touch(actor_t *self, gentity_t *pOther);

// actor_exposed.cpp
bool __fastcall Actor_Exposed_Start(actor_t *self, ai_state_t ePrevState);
void __fastcall Actor_Exposed_Finish(actor_t *self, ai_state_t eNextState);
void Actor_Exposed_FindReacquireNode(actor_t *self);
pathnode_t *Actor_Exposed_GetReacquireNode(actor_t *self);
void Actor_Exposed_FindReacquireDirectPath(actor_t *self);
void Actor_Exposed_FindReacquireProximatePath(actor_t *self);
bool Actor_Exposed_ReacquireMove(actor_t *self);
void __fastcall Actor_Exposed_Touch(actor_t *self, gentity_t *pOther);
bool Actor_Exposed_UseReacquireNode(actor_t *self, pathnode_t *pNode);
bool __fastcall Actor_Exposed_ReacquireStep(actor_t *self, float fDist);
bool __fastcall Actor_Exposed_Resume(actor_t *self, ai_state_t ePrevState);
actor_think_result_t __fastcall Actor_Exposed_Think(actor_t *self);

// actor_pain.cpp
bool __fastcall Actor_Pain_Start(actor_t *self, ai_state_t ePrevState);
void __fastcall Actor_Pain_Finish(actor_t *self, ai_state_t eNextState);
actor_think_result_t __fastcall Actor_Pain_Think(actor_t *self);

// actor_death.cpp
bool __fastcall Actor_Death_Start(actor_t *self, ai_state_t ePrevState);
actor_think_result_t __fastcall Actor_Death_Think(actor_t *self);

// actor_spawner.cpp
qboolean PointCouldSeeSpawn(const float *vEyePos, const float *vSpawnPos, int iIgnoreEnt1, int iIgnoreEnt2);
void G_DropActorSpawnersToFloor();
qboolean SP_actor_spawner(gentity_t *pEnt);
gentity_t *SpawnActor(gentity_t *ent, unsigned int targetname, enumForceSpawn forceSpawn);

// actor_lookat.cpp
void Actor_InitLookAt(actor_t *self);
void Actor_SetLookAtAnimNodes(actor_t *self, unsigned short animStraight, unsigned short animLeft, unsigned short animRight);
void Actor_SetLookAt(actor_t *self, const float *vPosition, float fTurnAccel);
void Actor_StopLookAt(actor_t *self, float fTurnAccel);
void Actor_UpdateLookAt(actor_t *self);
void Actor_SetLookAtYawLimits(actor_t *self, float fAnimYawLimit, float fYawLimit, float fBlendTime);

// actor_senses.cpp
bool __fastcall Actor_CanShootFrom(actor_t *self, const float *vTarget, const float *vFrom);
bool __fastcall Actor_CanSeePointFrom(actor_t *self, const float *vStart, const float *vEnd, float fMaxDistSqrd, int ignoreEntityNum);
bool __fastcall Actor_CanSeePointEx(actor_t *self, const float *vPoint, float fovDot, float fMaxDistSqrd, int ignoreEntityNum);
bool __fastcall Actor_CanSeeEntityPoint(actor_t *self, const float *vPoint, const gentity_t *ent);
bool __fastcall Actor_CanSeeEntityEx(actor_t *self, const gentity_t *ent, float fovDot, float fMaxDistSqrd);
bool __fastcall Actor_CanSeeEntity(actor_t *self, const gentity_t *ent);
bool __fastcall Actor_CanSeeSentient(actor_t *self, sentient_t *sentient, int iMaxLatency);
bool __fastcall Actor_CanShootEnemy(actor_t *self);
bool __fastcall Actor_CanSeeEnemy(actor_t *self);
bool Actor_CanSeeEnemyViaClaimedNode( actor_t *self );
bool Actor_CanSeeEnemyExtended( actor_t *self, qboolean useClaimedNode );
void __fastcall Actor_UpdateSight(actor_t *self);

// actor_animapi.cpp
void Actor_InitAnim(actor_t *self);
const qboolean Actor_IsAnimScriptAlive(actor_t *self);
void Actor_KillAnimScript(actor_t *self);
scr_animscript_t *Actor_GetStopAnim(actor_t *self);
void __fastcall Actor_SetAnimScript(actor_t *self, scr_animscript_t *pAnimScriptFunc, unsigned char moveMode, ai_animmode_t animMode);
void Actor_AnimScripted(actor_t *self);
void __fastcall Actor_AnimSpecific(actor_t *self, scr_animscript_t *func, ai_animmode_t eAnimMode, bool bUseGoalWeight);
void Actor_AnimWalk(actor_t *self, scr_animscript_t *pAfterMoveAnimScriptFunc);
void Actor_AnimDeath(actor_t *self);
void Actor_AnimPain(actor_t *self);
void Actor_AnimCombat(actor_t *self);
void Actor_AnimRun(actor_t *self, scr_animscript_t *pAfterMoveAnimScriptFunc);
void Actor_AnimStop(actor_t *self, scr_animscript_t *pAnimScriptFunc);
void Actor_AnimTryWalk(actor_t *self);
void Actor_AnimTryRun(actor_t *self);

// actor_script_cmd.cpp
BuiltinMethod Actor_GetMethod(const char **pName);

// actor_aim.cpp
void Actor_ClampShot(actor_t *self, weaponParms *wp);
void Actor_HitSentient(weaponParms *wp, sentient_t *enemy, float accuracy);
void Actor_HitTarget(const weaponParms *wp, const float *target, float *forward);
void Actor_MissTarget(const weaponParms *wp, const float *target, float *forward);
void Actor_FillWeaponParms(actor_t *self, weaponParms *wp);
void Actor_Melee(actor_t *self);
float LateralMovementFactor(actor_t *self, sentient_t *enemy);
float Actor_GetAdjustedAccuracy(actor_t *self, sentient_t *enemy, float dist, WeaponDef *weapDef);
void Actor_Shoot(actor_t *self, float accuracyMod, vec3_t *posOverride, int lastShot);
float Sentient_GetScarinessForDistance(sentient_t *self, sentient_t *enemy, float fDist);

// actor_fields.cpp
void GScr_AddFieldsForActor();
void Scr_SetActorField(actor_t *actor, int offset);
void Scr_GetActorField(actor_t *actor, int offset);
void Cmd_AI_f();

#define Actor_GetTargetSentient( self ) ( (self)->sentient->enemy )
