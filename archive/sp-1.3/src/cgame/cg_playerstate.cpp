#include "cg_local.h"

extern const dvar_t *cg_hudDamageIconTime;
extern const dvar_t *cg_viewKickScale;
extern const dvar_t *cg_viewKickMax;

extern "C" void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );
extern float Vec3Dot(const vec3_t a, const vec3_t b);
extern float AngleNormalize360( float angle );
extern float randomf(void);
extern void CG_HoldBreathInit(void);
extern void CG_MenuShowNotify(int menuToShow);
extern void CG_EntityEvent(centity_t *cent, int event);

void CG_DamageFeedback(int yawByte, int pitchByte, int damage)
{
    float kick;
    float yaw;
    float pitch;
    vec3_t angles;
    vec3_t dir;
    int slot;
    int i;

    cg->attackerTime = cg->time;

    kick = damage * cg_viewKickScale->current.decimal;
    if (kick < 5.0f)
        kick = 5.0f;
    else if (kick > cg_viewKickMax->current.decimal)
        kick = cg_viewKickMax->current.decimal;

    if (yawByte == 255 && pitchByte == 255) {
        cg->v_dmg_roll = 0.0f;
        cg->v_dmg_pitch = -kick;
    } else {
        pitch = pitchByte / 255.0f * 360.0f;
        yaw = yawByte / 255.0f * 360.0f;
        angles[0] = pitch;
        angles[1] = yaw;
        angles[2] = 0.0f;
        AngleVectors(angles, dir, NULL, NULL);
        VectorNegate(dir, dir);

        cg->v_dmg_roll = Vec3Dot(dir, cg->refdef.viewaxis[1]) * kick;
        cg->v_dmg_pitch = -(Vec3Dot(dir, cg->refdef.viewaxis[0]) * kick);

        slot = 0;
        for (i = 1; i < 8; i++) {
            if (cg->viewDamage[i].time < cg->viewDamage[slot].time)
                slot = i;
        }

        cg->viewDamage[slot].time = cg->snap->serverTime;
        cg->viewDamage[slot].duration = cg_hudDamageIconTime->current.integer;
        cg->viewDamage[slot].yaw = AngleNormalize360(yaw + (randomf() - 0.5f) * 20.0f);
    }

    cg->v_dmg_time = cg->time + 500;
    cg->damageTime = cg->snap->serverTime;

    CG_MenuShowNotify(0);
}

void CG_Respawn(void)
{
    cg->landTime = -1;
    cg->stepTime = -1;
    cg->vehicleInitView = 1;

    CG_HoldBreathInit();
}

static void CG_CheckPlayerstateEvents(playerState_t *ps, playerState_t *ops)
{
    int i;
    int event;
    int iOldEventSequence;
    int iOldEvents[4];
    centity_t *cent;

    iOldEventSequence = ops->eventSequence;
    memcpy(iOldEvents, ops->events, sizeof(iOldEvents));

    cent = &cg->predictedPlayerEntity;
    for (i = ps->eventSequence - 4; i != ps->eventSequence; i++) {
        if (i - iOldEventSequence >= 0
            || (iOldEventSequence - i < 4 && ps->events[i & 3] != iOldEvents[i & 3])) {
            event = ps->events[i & 3];
            cent->nextState.eventParm = ps->eventParms[i & 3];
            CG_EntityEvent(cent, event);
        }
    }
}

void CG_TransitionPlayerState(playerState_t *ps, playerState_t *ops)
{
    if (ps->damageEvent != ops->damageEvent && ps->damageCount)
        CG_DamageFeedback(ps->damageYaw, ps->damagePitch, ps->damageCount);

    CG_CheckPlayerstateEvents(ps, ops);
}
