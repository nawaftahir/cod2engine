#include "cg_local.h"

typedef struct actor_prone_info_s actor_prone_info_t;
#include "../bgame/bg_actor_prone.h"

extern scr_const_t scr_const;
extern const vec4_t colorRed;

extern "C" void AnglesToAxis(const vec3_t angles, vec3_t axis[3]);
extern void PitchToQuat(float pitch, vec4_t quat);
extern void RollToQuat(float roll, vec4_t quat);
extern void QuatMultiply(const float *in1, const float *in2, float *out);
extern void Com_Printf(const char *fmt, ...);
extern DObj_s *Com_GetClientDObj(int handle, int localClientNum);
extern int DObjGetBoneIndex(const DObj_s *obj, unsigned int boneName);
extern int DObjSetRotTransIndex(const DObj_s *obj, const int *partBits, int boneIndex);
extern DObjAnimMat *DObjGetRotTransArray(const DObj_s *obj);
extern actor_prone_info_t *G_GetClientActorProneInfoFromEntNum(int iEntNum);
extern void CG_AddCEntityToScene(const GfxEntity *ent, const DObj_s *obj, const centity_t *cent);
extern void CG_DebugBox(const vec_t *origin, const vec_t *mins, const vec_t *maxs, float yaw, const vec_t *color, qboolean depthTest, int duration);

void CG_Actor_DoControllers(const centity_t *cent, int *partBits)
{
    DObj_s *obj;
    DObjAnimMat *mat;
    DObjAnimMat *rotTrans;
    int boneIndex;
    vec4_t vPitchQuat;
    vec4_t vRollQuat;

    obj = Com_GetClientDObj(cent - cg_entities, 0);
    if (!cent->actor.proneType)
        return;

    boneIndex = DObjGetBoneIndex(obj, scr_const.tag_origin);
    if (boneIndex < 0) {
        Com_Printf("actor (entnum %d) does not have a tag_origin\n", cent - cg_entities);
        return;
    }

    if (!DObjSetRotTransIndex(obj, partBits, boneIndex))
        return;
    rotTrans = DObjGetRotTransArray(obj);
    if (!rotTrans)
        return;

    mat = &rotTrans[boneIndex];
    if (cent->actor.proneType == 2) {
        PitchToQuat(cent->actor.pitch, vPitchQuat);
        RollToQuat(cent->actor.roll, vRollQuat);
        QuatMultiply(vRollQuat, vPitchQuat, mat->quat);
    } else {
        PitchToQuat(cent->actor.pitch, mat->quat);
    }
    mat->transWeight = 0.0f;
    mat->trans[0] = 0.0f;
    mat->trans[1] = 0.0f;
    mat->trans[2] = cent->actor.height;
}

void CG_Actor_PreControllers(centity_t *cent)
{
    actor_prone_info_t *pProneInfo;
    float frac;

    pProneInfo = G_GetClientActorProneInfoFromEntNum(cent - cg_entities);
    if (pProneInfo && (BG_ActorIsProne(pProneInfo, cg->time) || pProneInfo->bCorpseOrientation)) {
        frac = BG_GetActorProneFraction(pProneInfo, cg->time);
        if (pProneInfo->bCorpseOrientation) {
            cent->actor.proneType = 2;
            cent->actor.pitch = pProneInfo->fBodyPitch * frac;
            cent->actor.roll = pProneInfo->fBodyRoll * frac;
            cent->actor.height = pProneInfo->fBodyHeight * frac;
        } else {
            cent->actor.proneType = 1;
            cent->actor.pitch = pProneInfo->fBodyPitch * frac;
            cent->actor.height = pProneInfo->fBodyHeight * frac;
        }
    } else {
        cent->actor.proneType = 0;
    }
}

void CG_Actor(centity_t *cent)
{
    GfxEntity ent;
    entityState_t *s1;
    DObj_s *obj;
    vec3_t lightingOrigin;

    s1 = &cent->nextState;
    if (s1->eFlags & 0x20)
        return;

    obj = Com_GetClientDObj(s1->number, 0);
    if (!obj)
        return;

    lightingOrigin[0] = cent->lerpOrigin[0];
    lightingOrigin[1] = cent->lerpOrigin[1];
    lightingOrigin[2] = cent->lerpOrigin[2] + 32.0f;

    memset(&ent, 0, sizeof(ent));
    VectorCopy(cent->lerpOrigin, ent.origin);
    VectorCopy(lightingOrigin, ent.lighting);
    ent.renderFxFlags = 0x80;
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.reType = RT_DOBJ;
    CG_SetShadowHintForRefEntity(s1->eFlags, &ent);
    if (s1->eFlags & 0x10)
        ent.renderFxFlags |= 0x20;

    CG_Actor_PreControllers(cent);
    CG_AddCEntityToScene(&ent, obj, cent);
}

void CG_ActorSpawner(centity_t *cent)
{
    vec3_t mins;
    vec3_t maxs;

    mins[0] = -16.0f;
    mins[1] = -16.0f;
    mins[2] = 0.0f;
    maxs[0] = 16.0f;
    maxs[1] = 16.0f;
    maxs[2] = 72.0f;
    CG_DebugBox(cent->lerpOrigin, mins, maxs, 0.0f, colorRed, 1, 0);
}
