#include "cg_local.h"

extern const dvar_t *cg_nopredict;

extern void BG_EvaluateTrajectory(const trajectory_t *tr, int atTime, vec3_t result);
extern void BG_PlayerStateToEntityState(playerState_t *ps, entityState_t *s, int snap, byte handler);
extern void CG_PreControllers(centity_t *cent);
extern void CG_SetFrameInterpolation(void);
extern void CG_ExecuteNewServerCommands(int latestSequence);
extern void CG_CheckOpenWaitingScriptMenu(void);
extern void CG_BuildSolidList(void);
extern void CG_ClearSolidList(void);
extern void CG_TransitionPlayerState(playerState_t *ps, playerState_t *ops);
extern void CG_CheckEvents(centity_t *cent);
extern void CG_UpdateHandViewmodels(const char *handModel);
extern void CG_InitView(void);
extern void CL_ResetSkeletonCache(void);
extern void CL_GetSnapshot(snapshot_t *snapshot);
extern void CL_GetCurrentSnapshotNumber(int *snapshotNumber, int *serverTime);
extern const char *CL_GetConfigString(int index);
extern entityState_t *SV_GetEntityState(int entnum);
extern qboolean SV_WaitServerSnapshot(void);
extern void SND_SetListener(int entnum, const vec_t *origin, vec3_t *axis);
extern "C" void AnglesToAxis(const vec3_t angles, vec3_t axis[3]);
extern "C" void Com_Error(errorParm_t level, const char *fmt, ...);
extern XAnim_s *XAnimGetAnims(const XAnimTree_s *tree);
extern XAnimTree_s *Com_XAnimCreateSmallTree(XAnim_s *anims);
extern void Com_XAnimFreeSmallTree(XAnimTree_s *animtree);
extern XAnimTree_s *G_AllocAnimClientTree(void);
extern void G_FreeAnimClientTree(XAnimTree_s *tree);
extern void XAnimCloneClientAnimTree(const XAnimTree_s *from, XAnimTree_s *to);
extern XAnimTree_s *DObjGetTree(const DObj_s *obj);
extern void DObjTransfer(DObj_s *fromObj, DObj_s *toObj, float dtime);
extern DObj_s *Com_GetClientDObj(int handle, int localClientNum);
extern DObj_s *Com_GetClientDObjBuffered(int handle, int localClientNum);
extern DObj_s *Com_GetServerDObj(int handle);
extern bool Com_ServerDObjDirty(int handle);
extern void Com_ServerDObjClean(int handle);
extern void Com_DObjCloneToBuffer(int entnum, XAnimTree_s *tree);
extern void Com_DObjCloneFromBuffer(int entnum);
extern void Com_SafeClientDObjFree(int handle);

static bool g_clientDirty[2048];

static void CG_ResetEntity(centity_t *cent)
{
    if (cent->currentState.useCount != cent->nextState.useCount) {
        cent->previousEventSequence = 0;
        VectorClear(cent->lightingOrigin);
    }

    cent->currentState = cent->nextState;
    cent->bTrailMade = false;
    cent->cullIn = 0;
    BG_EvaluateTrajectory(&cent->nextState.pos, cg->time, cent->lerpOrigin);
    BG_EvaluateTrajectory(&cent->nextState.apos, cg->time, cent->lerpAngles);

    CG_PreControllers(cent);
}

void CG_SetInitialSnapshot(void)
{
    snapshot_t *snap;
    centity_t *cent;
    vec3_t origin;
    vec3_t axis[3];
    int num;

    snap = cg->nextSnap;
    cg->snap = cg->nextSnap;
    cg->loaded = 1;
    cg->clientNum = cg->snap->ps.clientNum;
    cg->time = cg->snap->serverTime;
    cg->oldTime = cg->time;

    VectorCopy(cg->snap->ps.origin, origin);
    origin[2] += cg->snap->ps.viewHeightCurrent;
    AnglesToAxis(cg->snap->ps.viewangles, axis);
    SND_SetListener(snap->ps.clientNum, origin, axis);

    CG_ClearSolidList();
    CG_InitView();
    cg->snap = NULL;

    for (num = 0; num < snap->numEntities; num++) {
        cent = &cg_entities[snap->entityNums[num]];
        cent->currentState.useCount = cent->nextState.useCount;
    }
}

static qboolean CG_DObjCloneToBuffer(entityState_t *es, const XAnimTree_s *serverTree)
{
    XAnimTree_s *tree;

    if (serverTree) {
        switch (es->eType) {
        case ET_ACTOR:
        case ET_ACTOR_CORPSE:
            tree = G_AllocAnimClientTree();
            if (!tree)
                return 0;
            break;
        default:
            tree = Com_XAnimCreateSmallTree(XAnimGetAnims(serverTree));
            break;
        }
        XAnimCloneClientAnimTree(serverTree, tree);
    } else {
        tree = NULL;
    }

    Com_DObjCloneToBuffer(es->number, tree);
    return 1;
}

static void CG_FreeTree(XAnimTree_s *tree, int eType)
{
    switch (eType) {
    case ET_ACTOR:
    case ET_ACTOR_CORPSE:
        G_FreeAnimClientTree(tree);
        break;
    default:
        Com_XAnimFreeSmallTree(tree);
        break;
    }
}

static void CG_UpdateSnapshotNum(void)
{
    int n;

    CL_GetCurrentSnapshotNumber(&n, &cg->latestSnapshotTime);
    if (n != cg->latestSnapshotNum) {
        if (n < cg->latestSnapshotNum)
            Com_Error(ERR_DROP, "\x15" "CG_ProcessSnapshots: n < cg->latestSnapshotNum");
        cg->latestSnapshotNum = n;
    }
}

static snapshot_t *CG_ReadNextSnapshot(void)
{
    snapshot_t *dest;

    if (cg->snap == &cg->activeSnapshots[0])
        dest = &cg->activeSnapshots[1];
    else
        dest = &cg->activeSnapshots[0];

    CL_GetSnapshot(dest);
    return dest;
}

static void CG_ServerDObjClean(int entnum)
{
    Com_ServerDObjClean(entnum);
    g_clientDirty[entnum] = true;
}

void CG_SetNextSnap(void);

void CG_CreateNextSnap(float dtime, qboolean readNext)
{
    int num;
    int entnum;
    centity_t *cent;
    entityState_t *es;
    snapshot_t *snap;
    snapshot_t *nextSnap;
    DObj_s *obj;
    DObj_s *serverObj;
    XAnimTree_s *serverTree;
    bool centInPrevSnapshot[2048];

    if (cg->createdNextSnap)
        CG_SetNextSnap();
    cg->createdNextSnap = 1;

    snap = cg->nextSnap;
    cg->snap = snap;
    if (snap) {
        for (num = 0; num < snap->numEntities; num++) {
            cent = &cg_entities[snap->entityNums[num]];
            cent->nextValid = false;
            cent->currentState = cent->nextState;
        }
        cent = &cg_entities[snap->ps.clientNum];
        cent->nextValid = false;
        cent->currentState = cent->nextState;
    }

    if (readNext) {
        CG_UpdateSnapshotNum();
        nextSnap = CG_ReadNextSnapshot();
    } else {
        nextSnap = NULL;
    }

    cg->nextSnap = nextSnap;
    if (nextSnap) {
        for (num = 0; num < nextSnap->numEntities; num++) {
            entnum = nextSnap->entityNums[num];
            cent = &cg_entities[entnum];
            cent->nextState = *SV_GetEntityState(entnum);
            cent->nextValid = true;
        }
        cent = &cg_entities[nextSnap->ps.clientNum];
        cent->nextState.number = nextSnap->ps.clientNum;
        BG_PlayerStateToEntityState(&nextSnap->ps, &cent->nextState, 0, 0);
        cent->nextValid = true;
    }

    memset(centInPrevSnapshot, 0, sizeof(centInPrevSnapshot));

    if (snap) {
        for (num = 0; num < snap->numEntities; num++) {
            entnum = snap->entityNums[num];
            centInPrevSnapshot[entnum] = true;
            if (!Com_ServerDObjDirty(entnum))
                continue;
            serverObj = Com_GetServerDObj(entnum);
            if (!serverObj) {
                CG_ServerDObjClean(entnum);
                continue;
            }
            serverTree = DObjGetTree(serverObj);
            if (CG_DObjCloneToBuffer(&cg_entities[entnum].nextState, serverTree))
                CG_ServerDObjClean(entnum);
        }
    }

    if (nextSnap) {
        for (num = 0; num < nextSnap->numEntities; num++) {
            entnum = nextSnap->entityNums[num];
            es = &cg_entities[entnum].nextState;
            serverObj = Com_GetServerDObj(entnum);
            if (!serverObj)
                continue;
            if (centInPrevSnapshot[entnum]) {
                if (!g_clientDirty[entnum])
                    obj = Com_GetClientDObj(entnum, 0);
                else
                    obj = Com_GetClientDObjBuffered(entnum, 0);
                if (obj)
                    DObjTransfer(serverObj, obj, dtime);
            } else if (CG_DObjCloneToBuffer(es, DObjGetTree(serverObj))) {
                CG_ServerDObjClean(entnum);
            }
        }
    }
}

void CG_SetNextSnap(void)
{
    int num;
    int entnum;
    centity_t *cent;
    XAnimTree_s *tree;
    DObj_s *obj;
    bool centInPrevSnapshot[2048];
    snapshot_t *snap;
    snapshot_t *nextSnap;

    cg->createdNextSnap = 0;
    memset(centInPrevSnapshot, 0, sizeof(centInPrevSnapshot));

    snap = cg->snap;
    if (cg->snap) {
        snapshot_t *s = cg->snap;
        for (num = 0; num < s->numEntities; num++) {
            entnum = s->entityNums[num];
            centInPrevSnapshot[entnum] = true;
            if (g_clientDirty[entnum]) {
                g_clientDirty[entnum] = false;
                obj = Com_GetClientDObj(entnum, 0);
                cent = &cg_entities[entnum];
                if (obj) {
                    tree = DObjGetTree(obj);
                    Com_SafeClientDObjFree(entnum);
                    if (tree)
                        CG_FreeTree(tree, cent->currentState.eType);
                }
                Com_DObjCloneFromBuffer(entnum);
            }
        }
    }

    nextSnap = cg->nextSnap;
    if (cg->nextSnap) {
        if (!snap) {
            snap = cg->nextSnap;
            cg->snap = cg->nextSnap;
        }
        CG_SetFrameInterpolation();
        snapshot_t *n = cg->nextSnap;

        for (num = 0; num < n->numEntities; num++) {
            entnum = n->entityNums[num];
            cent = &cg_entities[entnum];
            if (!centInPrevSnapshot[entnum]
                || ((cent->currentState.eFlags ^ cent->nextState.eFlags) & 2)
                || cent->currentState.useCount != cent->nextState.useCount) {
                CG_ResetEntity(cent);
            }

            if (centInPrevSnapshot[entnum]) {
                centInPrevSnapshot[entnum] = false;
            } else if (g_clientDirty[entnum]) {
                g_clientDirty[entnum] = false;
                Com_DObjCloneFromBuffer(entnum);
            }
        }

        cent = &cg_entities[nextSnap->ps.clientNum];
        cent->nextState.number = nextSnap->ps.clientNum;
        if (snap == nextSnap || ((cent->currentState.eFlags ^ cent->nextState.eFlags) & 2)) {
            snap->ps = nextSnap->ps;
            CG_ResetEntity(cent);
            VectorClear(cg->predictedError);
        }
    }

    for (entnum = 0; entnum < 2048; entnum++) {
        if (!centInPrevSnapshot[entnum])
            continue;
        obj = Com_GetClientDObj(entnum, 0);
        if (!obj)
            continue;
        tree = DObjGetTree(obj);
        Com_SafeClientDObjFree(entnum);
        if (tree)
            CG_FreeTree(tree, cg_entities[entnum].currentState.eType);
    }
}

void CG_ProcessNextSnap(void)
{
    int num;
    const char *modelName;
    snapshot_t *snap;
    snapshot_t *nextSnap;

    snap = cg->snap;
    nextSnap = cg->nextSnap;

    CL_ResetSkeletonCache();
    CG_ExecuteNewServerCommands(nextSnap->serverCommandSequence);
    CG_CheckOpenWaitingScriptMenu();

    if (nextSnap->ps.viewmodelIndex > 0) {
        modelName = CL_GetConfigString(CS_MODELS + nextSnap->ps.viewmodelIndex);
        CG_UpdateHandViewmodels(modelName);
    }

    CG_BuildSolidList();

    if (cg->snap != cg->nextSnap) {
        for (num = 0; num < nextSnap->numEntities; num++)
            CG_CheckEvents(&cg_entities[nextSnap->entityNums[num]]);

        if (cg->demoType || cg_nopredict->current.boolean)
            CG_TransitionPlayerState(&nextSnap->ps, &snap->ps);
    }
}

void CG_FirstSnapshot(void)
{
    CG_CreateNextSnap(0.0f, 1);
    CG_SetInitialSnapshot();
    CG_SetNextSnap();
    CG_ProcessNextSnap();
}

void CG_ProcessDemoSnapshots(void)
{
    if (cg->time - cg->snap->serverTime < 0 || cg->time - cg->nextSnap->serverTime >= 0) {
        CG_CreateNextSnap((cg->frametime - cg->animFrametime) * 0.001f, 1);
        CG_SetNextSnap();
        CG_ProcessNextSnap();
    }
}

void CG_ProcessSnapshots(void)
{
    if (cg->demoType != DEMO_TYPE_CLIENT) {
        if (SV_WaitServerSnapshot()) {
            CG_SetNextSnap();
            CG_ProcessNextSnap();
        }
    } else {
        CG_ProcessDemoSnapshots();
    }
    CG_SetFrameInterpolation();
}
