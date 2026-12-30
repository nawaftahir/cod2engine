#include "cg_local.h"

extern float sqrtf(float x);

static pmove_t cg_pmove;
// Unused; original name unknown.
int cpUnref1, cpUnref2;
static int cg_numSolidEntities;
static ALIGNED(128) centity_t *cg_solidEntities[2048];

int CM_PointContents( const vec3_t p, clipHandle_t model );
int CM_TransformedPointContents( const vec3_t p, clipHandle_t model, const vec3_t origin, const vec3_t angles );
extern int CM_ContentsOfModel( clipHandle_t handle );
extern void CM_BoxTrace(trace_t *results, const float *start, const float *end, const float *mins, const float *maxs, clipHandle_t model, int brushmask);
clipHandle_t CM_TempBoxModel( const vec3_t mins, const vec3_t maxs, int contents );
extern void CM_TransformedBoxTraceExternal(trace_t *results, const vec_t *start, const vec_t *end, const vec_t *mins, const vec_t *maxs, clipHandle_t model, int brushmask, const vec_t *origin, const vec_t *angles);
float CM_RadiusOfModel( clipHandle_t handle );
extern int CL_GetCurrentCmdNumber(void);
extern qboolean CL_GetUserCmd(int cmdNumber, usercmd_t *ucmd);
extern void CL_GetViewForward(vec_t *forward);
extern void CL_GetViewPos(vec_t *pos);
extern void CL_SetViewAngles(const vec_t *angles);
extern void PM_UpdateViewAngles(playerState_t *ps, float msec, usercmd_t *cmd, unsigned char handler);
extern float LerpAngle(float from, float to, float frac);
extern "C" void vectoangles(const vec3_t vec, vec3_t angles);
extern void Pmove(pmove_t *pm);
extern void CG_TransitionPlayerState(playerState_t *ps, playerState_t *ops);
extern void CG_DebugBox(const vec_t *origin, const vec_t *mins, const vec_t *maxs, float yaw, const vec_t *color, qboolean depthTest, int duration);
extern void CG_CalcEntityLerpPositions(centity_t *cent);
extern void BG_PlayerStateToEntityState(playerState_s *ps, entityState_s *s, int snap, byte handler);
extern void BG_EvaluateTrajectory( const trajectory_t *tr, int atTime, vec3_t result );
extern void CG_AdjustPositionForMover(const vec_t *in, int moverNum, int fromTime, int toTime, vec_t *out, vec_t *outDeltaAngles);
extern void Dvar_SetInt(dvar_t *dvar, int value);
extern void Com_Printf(const char *fmt, ...);

extern const vec4_t colorRed;

extern const dvar_t *cl_freemove;
extern const dvar_t *cg_paused;
extern const dvar_t *cg_nopredict;
extern const dvar_t *cg_showmiss;
extern const dvar_t *cg_errorDecay;

// from universal/q_shared.h, surfaceflags.h, com_math.h (not in the oc headers)
#define SOLID_BMODEL 0xffffff
#define CONTENTS_SOLID 0x00000001
#define CONTENTS_ACTOR 0x00004000
#define CONTENTS_BODY 0x02000000
#define CONTENTS_CORPSE 0x04000000
#define ENTITYNUM_NONE 2047
#define ENTITYNUM_WORLD 2046
#define ET_PLAYER 1
#define ET_ACTOR 9
#define ET_ACTOR_CORPSE 11
#define MASK_PLAYERSOLID 0x0281c011
#define MASK_DEADSOLID 0x00810011
#define PM_NORMAL_LINKED 1
#define PM_NOCLIP 2
#define PM_UFO 3
#define PM_DEAD 4
#define PM_DEAD_LINKED 5
#define ANGLE2SHORT(x) ((int)((x) * (65536.0f / 360.0f)) & 65535)
#define SHORT2ANGLE(x) ((x) * (360.0f / 65536.0f))

void CG_ClearSolidList(void)
{
    cg_numSolidEntities = 0;
}

void CG_BuildSolidList(void)
{
    int i;
    centity_t *cent;
    entityState_t *ent;
    snapshot_t *snap;

    cg_numSolidEntities = 0;
    snap = cg->nextSnap;

    for (i = 0; i < snap->numEntities; i++) {
        cent = &cg_entities[snap->entityNums[i]];
        ent = &cent->nextState;

        if (ent->solid == SOLID_BMODEL) {
            if (ent->eFlags & 1)
                continue;
            if (!CM_ContentsOfModel(ent->index.brushmodel))
                continue;
        }

        if (ent->solid) {
            cg_solidEntities[cg_numSolidEntities] = cent;
            cg_numSolidEntities++;
        }
    }
}

/*
==================
Trace_CalcBounds

Bounds of the swept box from start to the fraction reached so far.
==================
*/
static void Trace_CalcBounds( const float *start, const float *mins, const float *maxs, const float *end, float fraction, vec3_t bounds[2] )
{
	vec3_t hit;

	Vec3Lerp( start, end, fraction, hit );

	bounds[0][0] = I_fmin( start[0], hit[0] ) + mins[0];
	bounds[0][1] = I_fmin( start[1], hit[1] ) + mins[1];
	bounds[0][2] = I_fmin( start[2], hit[2] ) + mins[2];
	bounds[1][0] = I_fmax( start[0], hit[0] ) + maxs[0];
	bounds[1][1] = I_fmax( start[1], hit[1] ) + maxs[1];
	bounds[1][2] = I_fmax( start[2], hit[2] ) + maxs[2];
}

/*
==================
CG_ClipMoveToEntities
==================
*/
void CG_ClipMoveToEntities( const float *start, const float *mins, const float *maxs, const float *end, int skipNumber, int mask, int capsule, trace_t *tr )
{
	int i;
	int x;
	int zd;
	int zu;
	trace_t trace;
	entityState_t *ent;
	clipHandle_t cmodel;
	vec3_t bmins;
	vec3_t bmaxs;
	vec3_t angles;
	centity_t *cent;
	int contents;
	vec3_t bounds[2];
	float radius;

	Trace_CalcBounds( start, mins, maxs, end, tr->fraction, bounds );

	for ( i = 0; i < cg_numSolidEntities; i++ )
	{
		cent = cg_solidEntities[i];
		ent = &cent->nextState;

		if ( ent->number == skipNumber )
		{
			continue;
		}

		if ( ent->solid == SOLID_BMODEL )
		{
			cmodel = ent->index.brushmodel;
			contents = CM_ContentsOfModel( cmodel );

			if ( !(contents & mask) )
			{
				continue;
			}

			radius = CM_RadiusOfModel( cmodel );

			if ( cent->lerpOrigin[0] - radius >= bounds[1][0]
			        || cent->lerpOrigin[1] - radius >= bounds[1][1]
			        || bounds[0][0] >= cent->lerpOrigin[0] + radius
			        || bounds[0][1] >= cent->lerpOrigin[1] + radius
			        || cent->lerpOrigin[2] - radius >= bounds[1][2]
			        || bounds[0][2] >= cent->lerpOrigin[2] + radius )
			{
				continue;
			}

			VectorCopy( cent->lerpAngles, angles );
		}
		else
		{
			switch ( ent->eType )
			{
			case ET_PLAYER:
				contents = CONTENTS_BODY;
				break;
			case ET_ACTOR:
				contents = CONTENTS_ACTOR;
				break;
			case ET_ACTOR_CORPSE:
				contents = CONTENTS_CORPSE;
				break;
			default:
				contents = CONTENTS_SOLID;
				break;
			}

			if ( !(contents & mask) )
			{
				continue;
			}

			x = ent->solid & 255;
			zd = ((ent->solid >> 8) & 255) - 1;
			zu = ((ent->solid >> 16) & 255) - 32;

			bmins[0] = bmins[1] = -(float)x;
			bmaxs[0] = bmaxs[1] = x;
			bmins[2] = -(float)zd;
			bmaxs[2] = zu;

			if ( cent->lerpOrigin[0] + bmins[0] >= bounds[1][0]
			        || cent->lerpOrigin[1] + bmins[1] >= bounds[1][1]
			        || bounds[0][0] >= cent->lerpOrigin[0] + bmaxs[0]
			        || bounds[0][1] >= cent->lerpOrigin[1] + bmaxs[1]
			        || cent->lerpOrigin[2] + bmins[2] >= bounds[1][2]
			        || bounds[0][2] >= cent->lerpOrigin[2] + bmaxs[2] )
			{
				continue;
			}

			cmodel = CM_TempBoxModel( bmins, bmaxs, contents );
			VectorClear( angles );
		}

		CM_TransformedBoxTraceExternal( &trace, start, end, mins, maxs, cmodel, mask, cent->lerpOrigin, angles );

		if ( trace.fraction < tr->fraction )
		{
			trace.entityNum = ent->number;
			*tr = trace;
			Trace_CalcBounds( start, mins, maxs, end, trace.fraction, bounds );
		}
		else if ( trace.allsolid )
		{
			trace.entityNum = ent->number;
			*tr = trace;
		}
		else if ( trace.startsolid )
		{
			tr->startsolid = 1;
		}

		if ( tr->allsolid )
		{
			return;
		}
	}
}

/*
==================
CG_TraceCapsule
==================
*/
void CG_TraceCapsule( trace_t *result, const float *start, const float *mins, const float *maxs, const float *end, int skipNumber, int mask )
{
	CM_BoxTrace( result, start, end, mins, maxs, 0, mask );
	result->entityNum = result->fraction != 1.0f ? ENTITYNUM_WORLD : ENTITYNUM_NONE;

	if ( result->fraction != 0.0f )
	{
		CG_ClipMoveToEntities( start, mins, maxs, end, skipNumber, mask, 1, result );
	}
}

/*
==================
CG_PointContents
==================
*/
int CG_PointContents( const float *point, int passEntityNum, int contentmask )
{
	int i;
	entityState_t *ent;
	centity_t *cent;
	clipHandle_t cmodel;
	int contents;

	contents = CM_PointContents( point, 0 );

	for ( i = 0; i < cg_numSolidEntities; i++ )
	{
		cent = cg_solidEntities[i];
		ent = &cent->nextState;

		if ( ent->number == passEntityNum )
		{
			continue;
		}

		if ( ent->solid != SOLID_BMODEL )
		{
			continue;
		}

		cmodel = ent->index.brushmodel;

		if ( !cmodel )
		{
			continue;
		}

		contents |= CM_TransformedPointContents( point, cmodel, cent->lerpOrigin, cent->lerpAngles );
	}

	return contents & contentmask;
}

static void CG_InterpolatePlayerState(qboolean grabAngles, qboolean grabStance)
{
    playerState_t *out;
    snapshot_t *prev;
    snapshot_t *next;
    usercmd_t cmd;
    float f;
    int i;

    out = &cg->predictedPlayerState;
    prev = cg->snap;
    next = cg->nextSnap;

    *out = next->ps;

    if (grabAngles) {
        int cmdNum = CL_GetCurrentCmdNumber();
        CL_GetUserCmd(cmdNum, &cmd);
        PM_UpdateViewAngles(out, 0.0f, &cmd, 0);
    }

    if (next->serverTime <= prev->serverTime)
        return;

    f = cg->frameInterpolation;

    if (grabStance) {
        i = next->ps.bobCycle;
        if (i < prev->ps.bobCycle)
            i += 256;
        out->bobCycle = prev->ps.bobCycle + (int)((i - prev->ps.bobCycle) * cg->frameInterpolation);

        out->leanf = prev->ps.leanf + (next->ps.leanf - prev->ps.leanf) * cg->frameInterpolation;
        out->aimSpreadScale = prev->ps.aimSpreadScale +
                              (next->ps.aimSpreadScale - prev->ps.aimSpreadScale) * cg->frameInterpolation;
        out->fWeaponPosFrac = prev->ps.fWeaponPosFrac +
                              (next->ps.fWeaponPosFrac - prev->ps.fWeaponPosFrac) * cg->frameInterpolation;
        out->viewHeightCurrent = prev->ps.viewHeightCurrent +
                                 (next->ps.viewHeightCurrent - prev->ps.viewHeightCurrent) * cg->frameInterpolation;
        out->viewHeightLerpPosAdj = prev->ps.viewHeightLerpPosAdj +
                                    (next->ps.viewHeightLerpPosAdj - prev->ps.viewHeightLerpPosAdj) * cg->frameInterpolation;
    }

    for (i = 0; i < 3; i++) {
        out->origin[i] = prev->ps.origin[i] + (next->ps.origin[i] - prev->ps.origin[i]) * f;
        if (!grabAngles)
            out->viewangles[i] = LerpAngle(prev->ps.viewangles[i], next->ps.viewangles[i], f);
        out->velocity[i] = prev->ps.velocity[i] + (next->ps.velocity[i] - prev->ps.velocity[i]) * f;
        out->linkAngles[i] = LerpAngle(prev->ps.linkAngles[i], next->ps.linkAngles[i], f);
    }
}

static void CG_RestorePlayerOrientation(void)
{
    vec3_t angles;
    vec3_t forward;

    CL_GetViewForward(forward);
    vectoangles(forward, angles);
    VectorCopy(angles, cg->predictedPlayerState.viewangles);
    cg->predictedPlayerState.delta_angles[0] = ANGLE2SHORT(angles[0]);
    cg->predictedPlayerState.delta_angles[1] = ANGLE2SHORT(angles[1]);
    cg->predictedPlayerState.delta_angles[2] = ANGLE2SHORT(angles[2]);
    CL_GetViewPos(cg->predictedPlayerState.origin);
    cg->predictedPlayerState.origin[2] -= cg->predictedPlayerState.viewHeightCurrent;
}

static void CG_UpdateFreeMove(void)
{
    vec3_t origin;
    float yaw;

    switch (cl_freemove->current.integer) {
    case 1:
        cg->predictedPlayerState.pm_type = PM_NOCLIP;
        break;
    default:
        cg->predictedPlayerState.pm_type = PM_UFO;
        break;
    }
    cg->predictedPlayerState.eFlags = 0;
    cg->predictedPlayerState.aimSpreadScale = 0.0f;
    cg->predictedPlayerState.pm_flags = 0;

    if (cg_paused->current.integer == 1)
        Dvar_SetInt((dvar_t *)cg_paused, 2);

    origin[0] = cg->snap->ps.origin[0] + (cg->nextSnap->ps.origin[0] - cg->snap->ps.origin[0]) * cg->frameInterpolation;
    origin[1] = cg->snap->ps.origin[1] + (cg->nextSnap->ps.origin[1] - cg->snap->ps.origin[1]) * cg->frameInterpolation;
    origin[2] = cg->snap->ps.origin[2] + (cg->nextSnap->ps.origin[2] - cg->snap->ps.origin[2]) * cg->frameInterpolation;
    yaw = LerpAngle(cg->snap->ps.viewangles[1], cg->nextSnap->ps.viewangles[1], cg->frameInterpolation);
    CG_DebugBox(origin, cg->nextSnap->ps.mins, cg->nextSnap->ps.maxs, yaw, colorRed, 1, 0);
}

static void CG_PredictPlayerState_Internal(void)
{
    playerState_t *oldPlayerState;
    int cmdNum, current;
    usercmd_t latestCmd;
    qboolean moved;
    vec3_t adjusted;
    vec3_t deltaAngles;
    vec3_t delta;
    float len;
    float f;
    LargeLocal oldPlayerStateBuf(sizeof(playerState_t));

    oldPlayerState = (playerState_t *)oldPlayerStateBuf.GetBuf();

    if (!cg->validPPS) {
        cg->validPPS = 1;
        cg->predictedPlayerState = cg->nextSnap->ps;
        if (cl_freemove->current.integer && cgs->started)
            CG_RestorePlayerOrientation();
        cgs->started = 1;
    }

    if (cg->demoType && cg_paused->current.integer != 2 && !cl_freemove->current.integer) {
        vec3_t viewangles;

        CG_InterpolatePlayerState(0, 1);
        viewangles[0] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[0]);
        viewangles[1] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[1]);
        viewangles[2] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[2]);
        VectorSubtract(cg->predictedPlayerState.viewangles, viewangles, viewangles);
        CL_SetViewAngles(viewangles);
        return;
    }

    if (cg_nopredict->current.boolean) {
        CG_InterpolatePlayerState(1, 1);
        return;
    }

    cg_pmove.ps = &cg->predictedPlayerState;
    cg_pmove.handler = 0;
    if (cg->predictedPlayerState.pm_type >= PM_DEAD)
        cg_pmove.tracemask = MASK_DEADSOLID;
    else
        cg_pmove.tracemask = MASK_PLAYERSOLID;

    *oldPlayerState = cg->predictedPlayerState;

    if (!cl_freemove->current.integer) {
        if (cg_paused->current.integer != 2)
            cg->predictedPlayerState = cg->nextSnap->ps;
    } else {
        CG_UpdateFreeMove();
    }

    cg->physicsTime = cg->nextSnap->serverTime;

    current = CL_GetCurrentCmdNumber();
    if (!CL_GetUserCmd(CL_GetCurrentCmdNumber(), &latestCmd))
        return;

    if ((cg->predictedPlayerState.pm_type == PM_NORMAL_LINKED || cg->predictedPlayerState.pm_type == PM_DEAD_LINKED)
        && cg_paused->current.integer != 2)
        CG_InterpolatePlayerState(0, 0);

    moved = 0;
    for (cmdNum = current - 63; cmdNum <= current; cmdNum++) {
        if (!CL_GetUserCmd(cmdNum, &cg_pmove.cmd))
            continue;
        if (cg_pmove.cmd.serverTime <= cg->predictedPlayerState.commandTime)
            continue;
        if (cg_pmove.cmd.serverTime > latestCmd.serverTime)
            continue;
        if (!CL_GetUserCmd(cmdNum - 1, &cg_pmove.oldcmd))
            continue;

        if (cg->predictedPlayerState.commandTime == oldPlayerState->commandTime) {
            CG_AdjustPositionForMover(cg->predictedPlayerState.origin, cg->predictedPlayerState.groundEntityNum,
                                      cg->physicsTime, cg->oldTime, adjusted, deltaAngles);
            cg->predictedPlayerState.delta_angles[1] += (int)(deltaAngles[1] * (65536.0f / 360.0f)) & 0xffff;

            if (cg_showmiss->current.integer) {
                if (!Vec3Compare(oldPlayerState->origin, adjusted))
                    Com_Printf("prediction error\n");
            }

            VectorSubtract(oldPlayerState->origin, adjusted, delta);
            len = Vec3Length(delta);
            if (len > 0.1f) {
                if (cg_showmiss->current.integer)
                    Com_Printf("Prediction miss: %f\n", len);

                if (cg_errorDecay->current.decimal != 0.0f) {
                    f = (cg_errorDecay->current.decimal - (float)(cg->time - cg->predictedErrorTime)) / cg_errorDecay->current.decimal;
                    if (f < 0.0f)
                        f = 0.0f;
                    if (f > 0.0f && cg_showmiss->current.integer)
                        Com_Printf("Double prediction decay: %f\n", f);
                    VectorScale(cg->predictedError, f, cg->predictedError);
                } else {
                    VectorClear(cg->predictedError);
                }

                VectorAdd(delta, cg->predictedError, cg->predictedError);
                cg->predictedErrorTime = cg->oldTime;
            }
        }

        Pmove(&cg_pmove);
        moved = 1;
    }

    if (cg_showmiss->current.integer > 1)
        Com_Printf("[%i : %i] ", cg_pmove.cmd.serverTime, cg->time);

    if (!moved) {
        if (cg_showmiss->current.integer)
            Com_Printf("no prediction run\n");
    } else {
        CG_AdjustPositionForMover(cg->predictedPlayerState.origin, cg->predictedPlayerState.groundEntityNum,
                                  cg->physicsTime, cg->time, cg->predictedPlayerState.origin, deltaAngles);
    }

    CG_TransitionPlayerState(&cg->predictedPlayerState, oldPlayerState);
}

void CG_PredictPlayerState(void)
{
    playerState_t *ps;
    centity_t *cent;

    CG_PredictPlayerState_Internal();

    ps = &cg->predictedPlayerState;
    cent = &cg_entities[ps->clientNum];
    VectorCopy(ps->origin, cent->lerpOrigin);
    BG_EvaluateTrajectory(&cent->currentState.apos, cg->time, cent->lerpAngles);

    cg->predictedPlayerEntity.nextState.number = (unsigned short)ps->clientNum;
    BG_PlayerStateToEntityState(ps, &cg->predictedPlayerEntity.nextState, 0, 0);
    cg->predictedPlayerEntity.currentState = cg->predictedPlayerEntity.nextState;
    CG_CalcEntityLerpPositions(&cg->predictedPlayerEntity);
}
