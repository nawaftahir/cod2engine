#include "cg_local.h"

extern const dvar_t *cg_hudDamageIconTime;


extern "C" void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );
extern float AngleNormalize360( float angle );
extern float randomf(void);
extern void IN_LeaveADS(void);
extern void CG_SetEquippedOffHand(int offHandIndex);
extern void CG_HoldBreathInit(void);
extern void CG_ResetLowHealthOverlay(void);
extern void CG_MenuShowNotify(int menuToShow);
extern void CG_EntityEvent(centity_t *cent, int event);

void CG_Respawn(void);
void CG_DamageFeedback(int yawByte, int pitchByte, int damage);
void CG_TransitionPlayerState(playerState_t *ps, playerState_t *ops);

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

    kick = damage * 0.2f;
    if (kick < 5.0f)
        kick = 5.0f;
    else if (kick > 90.0f)
        kick = 90.0f;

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

        cg->v_dmg_roll = -((dir[0] * cg->refdef.viewaxis[1][0] + dir[1] * cg->refdef.viewaxis[1][1] + dir[2] * cg->refdef.viewaxis[1][2]) * kick);
        cg->v_dmg_pitch = (dir[0] * cg->refdef.viewaxis[0][0] + dir[1] * cg->refdef.viewaxis[0][1] + dir[2] * cg->refdef.viewaxis[0][2]) * kick;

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
    cg->mapRestart = 0;

    memcpy(&cg->predictedPlayerState, &cg->snap->ps, sizeof(playerState_t));

    cg->weaponSelect = cg->predictedPlayerState.weapon;
    cg->weaponSelectTime = cg->time;
    cg->equippedOffHand = cg->predictedPlayerState.offHandIndex;

    cg->cursorHintIcon = 0;
    cg->cursorHintTime = 0;
    cg->proneBlockedEndTime = 0;

    VectorClear(cg->swayViewAngles);
    VectorClear(cg->swayAngles);
    VectorClear(cg->swayOffset);

    VectorClear(cg->kickAngles);
    VectorClear(cg->kickAVel);

    cg->xyspeed = 0.0f;

    memset(&cg->playerEntity, 0, sizeof(cg->playerEntity));

    cg->damageTime = 0;

    cg->v_dmg_pitch = 0.0f;
    cg->v_dmg_roll = 0.0f;

    VectorClear(cg->vGunOffset);
    VectorClear(cg->vGunSpeed);

    memset(cg->viewDamage, 0, sizeof(cg->viewDamage));

    memset(cg->cameraShake, 0, sizeof(cg->cameraShake));

    VectorClear(cg->predictedError);

    cg->adsViewErrorDone = 0;

    legacyHacks->cl_stance = 0;

    IN_LeaveADS();

    CG_SetEquippedOffHand(cg->predictedPlayerState.offHandIndex);

    CG_HoldBreathInit();

    CG_ResetLowHealthOverlay();
}

static void CG_CheckPlayerstateEvents(playerState_t *ps, playerState_t *ops)
{
    centity_t *cent;
    int i;
    int event;

    cent = &cg->predictedPlayerEntity;
    for (i = ps->eventSequence - 4; i < ps->eventSequence; i++) {
        if (i >= ops->eventSequence
            || (i > ops->eventSequence - 4 && ps->events[i & 3] != ops->events[i & 3])) {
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

