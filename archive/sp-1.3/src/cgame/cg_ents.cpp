#include "cg_local.h"
#include "../EffectsCore/FxPrimitives.h"
#include <string.h>

struct SaveGame;

extern itemInfo_t * const cg_items;
extern ALIGNED(128) weaponInfo_t cg_weaponsArray[];
extern gitem_t bg_itemlist[];
extern const int bg_numItems;
extern scr_const_t scr_const;
extern "C" const vec3_t vec3_origin;

extern void Com_Printf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern float AngleSubtract(float a1, float a2);
extern float LerpAngle(float from, float to, float frac);
extern "C" void AnglesToAxis(const vec3_t angles, vec3_t axis[3]);
extern "C" void AxisCopy(const vec3_t in[3], vec3_t out[3]);
extern void ByteToDir(const int b, vec3_t dir);
extern "C" float Vec3DistanceSq(const vec3_t p1, const vec3_t p2);
extern "C" vec_t Vec3Normalize(vec3_t v);
extern void ConvertQuatToMat(const DObjAnimMat *mat, vec3_t axis[3]);
extern "C" void MatrixMultiply(const float in1[3][3], const float in2[3][3], float out[3][3]);
extern void MatrixTransformVector43(const vec3_t in1, const float in2[4][3], vec3_t out);
extern void MatrixTransposeTransformVector43(const vec3_t in1, const float in2[4][3], vec3_t out);
extern DObj_s *Com_GetClientDObj(int handle, int localClientNum);
extern void DObjUpdateClientInfo(DObj_s *obj, float timescale);
extern int DObjGetBoneIndex(const DObj_s *obj, unsigned int boneName);
extern void DObjGetBoneInfo(const DObj_s *obj, XBoneInfo **boneInfo);
extern DObjAnimMat *DObjGetRotTransArray(const DObj_s *obj);
extern void DObjGetHierarchyBits(DObj_s *obj, int boneIndex, int *partBits);
extern void DObjCompleteHierarchyBits(DObj_s *obj, int *partBits);
extern void DObjCalcAnim(const DObj_s *obj, int *partBits);
extern void DObjCalcSkel(DObj_s *obj, int *partBits);
extern qboolean DObjSetControlTagAngles(const DObj_s *obj, int *partBits, unsigned int boneName, float *angles);
extern qboolean DObjSetLocalTag(const DObj_s *obj, int *partBits, unsigned int boneName, const float *trans, const float *angles);
extern void DObjSetLocalTagInternal(const DObj_s *obj, const float *trans, const float *angles, int boneIndex);
extern int DObjSetRotTransIndex(const DObj_s *obj, const int *partBits, int boneIndex);
extern void TransformVectorByAnimMat(const float *in, const DObjAnimMat *mat, float *out);
extern void BG_EvaluateTrajectory(const trajectory_t *tr, int atTime, vec3_t result);
extern int BG_GetNumWeapons(void);
extern const char *CL_GetConfigString(int index);
extern snd_alias_t *CL_PickSoundAlias(const char *aliasname);
extern void CL_AddLightToScene(const vec_t *org, float radius, float r, float g, float b);
extern DObjAnimMat *CL_XModelGetBasePose(DObj_s *obj, int modelIndex);
extern qboolean CL_DObjCreateSkelForBone(DObj_s *obj, int boneIndex);
extern qboolean CL_DObjCreateSkelForBones(const DObj_s *obj, int *partBits);
extern int SND_PlayBlendedSoundAliases(const snd_alias_t *pAlias0, const snd_alias_t *pAlias1, float fLerp, int entnum, const vec_t *org, int timeshift, snd_alias_system_t system);
extern GfxEntity *R_AddRefEntityToScene(const GfxEntity *refEnt, GfxModel sceneModel, const centity_t *cent);
extern void R_UpdateXModelBoundsDelayed(GfxEntity *ent);
extern void R_SkinGfxEntityDelayed(GfxEntity *ent);
extern int FX_GetBoneIndex(const int entNum, unsigned int bone);
extern void FX_PlayEntityEffect(const EffectTemplate *fx, const vec_t *org, const vec3_t *axis, const FxBoltInfo *bolt);
extern void FX_PlayEffect(const EffectTemplate *fx, const vec_t *org, const vec_t *fwd);
extern void FX_PlayEffect(const EffectTemplate *fx, const vec_t *org, const vec_t *fwd, const vec_t *up);
extern void FX_PlaySimpleEffect(const EffectTemplate *fx, const vec_t *org);
extern void CG_RegisterItemVisuals(int itemNum);
extern int CG_PlaySoundAlias(int entitynum, const vec_t *origin, snd_alias_list_t *aliasList);
extern int CG_PlaySoundAliasByName(int entitynum, const vec_t *origin, const char *aliasname);
extern void CG_TraceCapsule(trace_t *result, const float *start, const float *mins, const float *maxs, const float *end, int skipNumber, int mask);
extern void CG_Actor(centity_t *cent);
extern void CG_ActorSpawner(centity_t *cent);
extern void CG_Actor_PreControllers(centity_t *cent);
extern void CG_Actor_DoControllers(const centity_t *cent, int *partBits);
extern void SaveMemory_SaveWrite(const void *data, int len, SaveGame *handle);
extern void SaveMemory_LoadRead(void *buffer, int len, SaveGame *handle);

static const int boxVerts[24][3] =
{
	{ 0, 0, 0 }, { 1, 0, 0 },
	{ 0, 0, 0 }, { 0, 1, 0 },
	{ 1, 1, 0 }, { 1, 0, 0 },
	{ 1, 1, 0 }, { 0, 1, 0 },
	{ 0, 0, 1 }, { 1, 0, 1 },
	{ 0, 0, 1 }, { 0, 1, 1 },
	{ 1, 1, 1 }, { 1, 0, 1 },
	{ 1, 1, 1 }, { 0, 1, 1 },
	{ 0, 0, 0 }, { 0, 0, 1 },
	{ 1, 0, 0 }, { 1, 0, 1 },
	{ 0, 1, 0 }, { 0, 1, 1 },
	{ 1, 1, 0 }, { 1, 1, 1 },
};

static unsigned short *g_wheelTags[6] =
{
    &scr_const.tag_wheel_front_left,
    &scr_const.tag_wheel_front_right,
    &scr_const.tag_wheel_back_left,
    &scr_const.tag_wheel_back_right,
    &scr_const.tag_wheel_middle_left,
    &scr_const.tag_wheel_middle_right,
};

void CG_AddCEntityToScene(const GfxEntity *ent, const DObj_s *obj, const centity_t *cent);
void CG_DObjCalcBone(const centity_t *cent, DObj_s *obj, int boneIndex);
void CG_ProcessEntity(centity_t *cent);

// a macro, the original has no separate function for it
#define EntVectorCopy(a, b) { const vec_t *src = (a); vec_t *dst = (b); dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; }

static void CG_LockLightingOrigin(centity_t *cent, GfxEntity *ent)
{
    if (cent->nextState.eFlags & 0x400) {
        if (cent->lightingOrigin[0] == 0.0f &&
            cent->lightingOrigin[1] == 0.0f &&
            cent->lightingOrigin[2] == 0.0f) {
            EntVectorCopy(cent->lerpOrigin, cent->lightingOrigin);
        }

        EntVectorCopy(cent->lightingOrigin, ent->lighting);
        ent->renderFxFlags |= 0x80;
    } else {
        cent->lightingOrigin[0] = 0.0f;
        cent->lightingOrigin[1] = 0.0f;
        cent->lightingOrigin[2] = 0.0f;
    }
}

void CG_SetShadowHintForRefEntity_Internal(int shadowHintBits, GfxEntity *ent)
{
    switch (shadowHintBits) {
    case 0x2000:
        ent->renderFxFlags |= 0x200;
        break;
    case 0x4000:
        ent->renderFxFlags |= 0x400;
        break;
    case 0x6000:
        ent->renderFxFlags |= 0x600;
        break;
    case 0x8000:
        ent->renderFxFlags |= 0x800;
        break;
    case 0xA000:
        ent->renderFxFlags |= 0x100;
        break;
    }
}

void CG_General(centity_t *cent)
{
    entityState_t *s1 = &cent->nextState;
    DObj_s *obj;
    GfxEntity ent;

    if (s1->eFlags & 0x20)
        return;

    obj = Com_GetClientDObj(s1->number, 0);
    if (!obj)
        return;

    memset(&ent, 0, sizeof(ent));
    ent.origin[0] = cent->lerpOrigin[0];
    ent.origin[1] = cent->lerpOrigin[1];
    ent.origin[2] = cent->lerpOrigin[2];
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.reType = RT_DOBJ;
    CG_SetShadowHintForRefEntity(s1->eFlags, &ent);
    CG_LockLightingOrigin(cent, &ent);
    CG_AddCEntityToScene(&ent, obj, cent);
}

// Original name unknown.
qboolean CG_FlareInViewCone(const centity_t *cent, int atTime)
{
    vec3_t origin;
    vec3_t dir;
    float dist;
    float dot;

    BG_EvaluateTrajectory(&cent->currentState.pos, atTime, origin);
    dir[0] = cg->refdef.vieworg[0] - origin[0];
    dir[1] = cg->refdef.vieworg[1] - origin[1];
    dir[2] = cg->refdef.vieworg[2] - origin[2];
    dist = Vec3Normalize(dir);
    if (dist > 255.0f)
        return 0;

    dot = cg->refdef.viewaxis[0][2] * dir[2] + cg->refdef.viewaxis[0][1] * dir[1] + cg->refdef.viewaxis[0][0] * dir[0];
    return !(dot > -0.94f - (dist * (1.0f / 255.0f)) * 0.057f);
}

void CG_Item(centity_t *cent)
{
    entityState_t *s1 = &cent->nextState;
    itemInfo_t *itemInfo;
    gitem_t *item;
    DObj_s *obj;
    GfxEntity ent;

    if (s1->index.item >= bg_numItems)
        Com_Error(ERR_DROP, (const char *)"\x15"
                                   "Bad item index %i on entity",
                  s1->index.item);

    if (s1->eFlags & 0x20)
        return;

    item = &bg_itemlist[s1->index.item];
    itemInfo = &cg_items[s1->index.item];
    if (!itemInfo->registered) {
        CG_RegisterItemVisuals(s1->index.item);
        return;
    }

    if (!itemInfo->models[0])
        Com_Error(ERR_DROP, (const char *)"\x15No XModel loaded for item index %i (%s)", s1->index.item, item->pickup_name);

    obj = Com_GetClientDObj(s1->number, 0);
    if (!obj)
        return;

    memset(&ent, 0, sizeof(ent));
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.origin[0] = cent->lerpOrigin[0];
    ent.origin[1] = cent->lerpOrigin[1];
    ent.origin[2] = cent->lerpOrigin[2];
    ent.reType = RT_DOBJ;
    CG_SetShadowHintForRefEntity(s1->eFlags, &ent);
    CG_AddCEntityToScene(&ent, obj, cent);
}

void CG_EntityEffects(centity_t *cent)
{
    if (cent->nextState.loopSound) {
        if (cent->nextState.solid == 0xffffff) {
            vec3_t origin;
            vec_t *midpoint = cgs->inlineModelMidpoints[cent->nextState.index.brushmodel];

            origin[0] = cent->lerpOrigin[0] + midpoint[0];
            origin[1] = cent->lerpOrigin[1] + midpoint[1];
            origin[2] = cent->lerpOrigin[2] + midpoint[2];
            CG_PlaySoundAliasByName(cent->nextState.number, origin, CL_GetConfigString(cent->nextState.loopSound + CS_SOUND_ALIASES));
        } else {
            CG_PlaySoundAliasByName(cent->nextState.number, cent->lerpOrigin, CL_GetConfigString(cent->nextState.loopSound + CS_SOUND_ALIASES));
        }
    }

    if (cent->nextState.constantLight) {
        int cl;
        int i, r, g, b;

        cl = cent->nextState.constantLight;
        r = cl & 255;
        g = (cl >> 8) & 255;
        b = (cl >> 16) & 255;
        i = ((cl >> 24) & 255) * 4;
        CL_AddLightToScene(cent->lerpOrigin, (float)i, (float)r / 255.0f, (float)g / 255.0f, (float)b / 255.0f);
    }
}

static void CG_mg42_DoControllers(const centity_t *cent, int *partBits)
{
    const playerState_t *ps = &cg->predictedPlayerState;
    int entnum = cent - cg_entities;
    DObj_s *obj = Com_GetClientDObj(entnum, 0);
    vec3_t angles;
    vec3_t angles2;

    VectorClear(angles);
    VectorClear(angles2);

    if ((ps->eFlags & 0x300) && ps->viewlocked_entNum == entnum) {
        angles[0] = AngleSubtract(cg->refdefViewAngles[0], cent->lerpAngles[0]);
        angles[1] = AngleSubtract(cg->refdefViewAngles[1], cent->lerpAngles[1]);
    } else {
        angles[0] = cent->turret.pitch - cent->turret.barrelPitch;
        angles[1] = cent->turret.yaw;
        angles2[0] = cent->turret.barrelPitch;
    }

    DObjSetControlTagAngles(obj, partBits, scr_const.tag_aim, angles);
    DObjSetControlTagAngles(obj, partBits, scr_const.tag_aim_animated, angles);
    DObjSetControlTagAngles(obj, partBits, scr_const.tag_flash, angles2);
}

static void CG_mg42_PreControllers(centity_t *cent)
{
    cent->turret.pitch = LerpAngle(cent->currentState.angles2[0], cent->nextState.angles2[0], cg->frameInterpolation);
    cent->turret.yaw = LerpAngle(cent->currentState.angles2[1], cent->nextState.angles2[1], cg->frameInterpolation);
    cent->turret.barrelPitch = LerpAngle(cent->currentState.angles2[2], cent->nextState.angles2[2], cg->frameInterpolation);
}

static void CG_mg42(centity_t *cent)
{
    entityState_t *s1 = &cent->nextState;
    DObj_s *obj;
    GfxEntity ent;

    if (s1->eFlags & 0x20)
        return;

    obj = Com_GetClientDObj(s1->number, 0);
    if (!obj)
        return;

    memset(&ent, 0, sizeof(ent));
    ent.origin[0] = cent->lerpOrigin[0];
    ent.origin[1] = cent->lerpOrigin[1];
    ent.origin[2] = cent->lerpOrigin[2];
    ent.lighting[0] = ent.origin[0];
    ent.lighting[1] = ent.origin[1];
    ent.lighting[2] = ent.origin[2] + 32.0f;
    ent.renderFxFlags = 0x80;
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.reType = RT_DOBJ;
    CG_SetShadowHintForRefEntity(s1->eFlags, &ent);
    CG_mg42_PreControllers(cent);
    CG_AddCEntityToScene(&ent, obj, cent);
}

void CG_Missile(centity_t *cent)
{
    entityState_t *s1 = &cent->nextState;
    weaponInfo_t *weapInfo;
    DObj_s *obj;
    GfxEntity ent;

    if (s1->eFlags & 0x20)
        return;

    if (s1->time > cg->time)
        return;

    if (s1->weapon > BG_GetNumWeapons())
        s1->weapon = 0;

    weapInfo = &(cg_weaponsArray)[s1->weapon];
    if (weapInfo->missileSound)
        CG_PlaySoundAlias(s1->number, cent->lerpOrigin, weapInfo->missileSound);

    obj = Com_GetClientDObj(s1->number, 0);
    if (!obj)
        return;

    if (weapInfo->projTrailEffect && !cent->bTrailMade) {
        FxBoltInfo bolt;

        bolt.dobjHandle = s1->number;
        bolt.boneIndex = FX_GetBoneIndex(bolt.dobjHandle, scr_const.tag_origin);
        if (bolt.boneIndex >= 0)
            FX_PlayEntityEffect(weapInfo->projTrailEffect, cent->lerpOrigin, 0, &bolt);

        cent->bTrailMade = 1;
    }

    if (weapInfo->missileDlight != 0.0f) {
        CL_AddLightToScene(cent->lerpOrigin, weapInfo->missileDlight,
                           weapInfo->missileDlightColor[0],
                           weapInfo->missileDlightColor[1],
                           weapInfo->missileDlightColor[2]);
    }

    memset(&ent, 0, sizeof(ent));
    ent.origin[0] = cent->lerpOrigin[0];
    ent.origin[1] = cent->lerpOrigin[1];
    ent.origin[2] = cent->lerpOrigin[2];
    ent.renderFxFlags = weapInfo->missileRenderfx | 0x40;
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.reType = RT_DOBJ;
    CG_SetShadowHintForRefEntity(s1->eFlags, &ent);
    CG_AddCEntityToScene(&ent, obj, cent);
}

void CG_ScriptMover(centity_t *cent)
{
    entityState_t *s1 = &cent->nextState;
    GfxEntity ent;

    if (s1->eFlags & 0x20)
        return;

    memset(&ent, 0, sizeof(ent));
    ent.origin[0] = cent->lerpOrigin[0];
    ent.origin[1] = cent->lerpOrigin[1];
    ent.origin[2] = cent->lerpOrigin[2];
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.renderFxFlags = 0x40;

    if (s1->solid != 0xffffff) {
        DObj_s *obj = Com_GetClientDObj(s1->number, 0);
        if (!obj)
            return;

        ent.reType = RT_DOBJ;
        CG_SetShadowHintForRefEntity(s1->eFlags, &ent);
        CG_LockLightingOrigin(cent, &ent);
        CG_AddCEntityToScene(&ent, obj, cent);
    } else {
        GfxModel model;

        ent.reType = RT_BRUSHMODEL;
        model.bmodel = cgs->inlineDrawModel[s1->index.brushmodel];
        R_AddRefEntityToScene(&ent, model, 0);
    }
}

void CG_AdjustPositionForMover(const vec_t *in, int moverNum, int fromTime, int toTime, vec_t *out, vec_t *outDeltaAngles)
{
    centity_t *cent;
    vec3_t oldOrigin;
    vec3_t oldAngles;
    vec3_t origin;
    vec3_t angles;
    vec3_t deltaOrigin;
    vec3_t deltaAngles;

    if (outDeltaAngles) {
        outDeltaAngles[0] = 0.0f;
        outDeltaAngles[1] = 0.0f;
        outDeltaAngles[2] = 0.0f;
    }

    if (moverNum > 0 && moverNum < 0x7fe) {
        cent = &cg_entities[moverNum];
        if (cent->nextState.eType != ET_SCRIPTMOVER) {
            out[0] = in[0];
            out[1] = in[1];
            out[2] = in[2];
            return;
        }
        BG_EvaluateTrajectory(&cent->currentState.pos, fromTime, oldOrigin);
        BG_EvaluateTrajectory(&cent->currentState.apos, fromTime, oldAngles);
        BG_EvaluateTrajectory(&cent->currentState.pos, toTime, origin);
        BG_EvaluateTrajectory(&cent->currentState.apos, toTime, angles);

        deltaOrigin[0] = origin[0] - oldOrigin[0];
        deltaOrigin[1] = origin[1] - oldOrigin[1];
        deltaOrigin[2] = origin[2] - oldOrigin[2];
        deltaAngles[0] = angles[0] - oldAngles[0];
        deltaAngles[1] = angles[1] - oldAngles[1];
        deltaAngles[2] = angles[2] - oldAngles[2];
        out[0] = in[0] + deltaOrigin[0];
        out[1] = in[1] + deltaOrigin[1];
        out[2] = in[2] + deltaOrigin[2];

        if (outDeltaAngles) {
            outDeltaAngles[0] = deltaAngles[0];
            outDeltaAngles[1] = deltaAngles[1];
            outDeltaAngles[2] = deltaAngles[2];
        }
    } else {
        out[0] = in[0];
        out[1] = in[1];
        out[2] = in[2];
    }
}

void CG_SetFrameInterpolation(void)
{
    int snapTime = cg->snap->serverTime;
    int nextSnapTime = cg->nextSnap->serverTime;
    int delta = nextSnapTime - snapTime;

    if (delta) {
        cg->frameInterpolation = (float)(cg->time - snapTime) / (float)delta;
        if (cg->frameInterpolation < 0.0f)
            cg->frameInterpolation = 0.0f;
    } else {
        cg->frameInterpolation = 0.0f;
    }
}

void CG_AddPacketEntities(void)
{
    int num;
    int viewlocked_entNum;

    *(int *)&cg->rumbleScale = 0;

    cg->autoAnglesSlow[0] = 0.0f;
    cg->autoAnglesSlow[1] = (float)(360 * (cg->time & 0xfff)) / 4095.0f;
    cg->autoAnglesSlow[2] = 0.0f;

    cg->autoAngles[0] = 0.0f;
    cg->autoAngles[1] = (float)(360 * (cg->time & 0x7ff)) / 2048.0f;
    cg->autoAngles[2] = 0.0f;

    cg->autoAnglesFast[0] = 0.0f;
    cg->autoAnglesFast[1] = (float)(360 * (cg->time & 0x3ff)) / 1024.0f;
    cg->autoAnglesFast[2] = 0.0f;

    AnglesToAxis(cg->autoAnglesSlow, cg->autoAxisSlow);
    AnglesToAxis(cg->autoAngles, cg->autoAxis);
    AnglesToAxis(cg->autoAnglesFast, cg->autoAxisFast);

    viewlocked_entNum = cg->predictedPlayerState.viewlocked_entNum;
    for (num = 0; num < cg->nextSnap->numEntities; ++num) {
        int entnum = cg->nextSnap->entityNums[num];

        if (entnum != viewlocked_entNum) {
            centity_t *cent = &cg_entities[entnum];

            if (cent->nextState.eType < ET_EVENTS)
                CG_ProcessEntity(cent);
        }
    }
}

void CG_DObjUpdateInfo(DObj_s *obj)
{
    float timescale = (float)(cg->animFrametime) * 0.001f;
    DObjUpdateClientInfo(obj, timescale);
}

DObjAnimMat *CG_DObjGetLocalTagMatrix(const centity_t *cent, DObj_s *obj, unsigned int tagName)
{
    DObjAnimMat *mat;
    int boneIndex;

    boneIndex = DObjGetBoneIndex(obj, tagName);
    if (boneIndex < 0)
        return 0;

    CG_DObjCalcBone(cent, obj, boneIndex);
    mat = DObjGetRotTransArray(obj);
    return mat ? &mat[boneIndex] : 0;
}

qboolean CG_DObjGetWorldTagMatrix(const centity_t *cent, DObj_s *obj, unsigned int tagName, float tagMat[4][3])
{
    DObjAnimMat *mat;
    float ent_axis[4][3];
    float axis[3][3];

    mat = CG_DObjGetLocalTagMatrix(cent, obj, tagName);

    if (!mat)
        return 0;

    AnglesToAxis(cent->lerpAngles, ent_axis);
    ent_axis[3][0] = cent->lerpOrigin[0];
    ent_axis[3][1] = cent->lerpOrigin[1];
    ent_axis[3][2] = cent->lerpOrigin[2];

    ConvertQuatToMat(mat, axis);

    MatrixMultiply(axis, ent_axis, tagMat);
    MatrixTransformVector43(mat->trans, ent_axis, tagMat[3]);

    return 1;
}

qboolean CG_DObjGetWorldTagPos(const centity_t *cent, DObj_s *obj, unsigned int tagName, vec_t *pos)
{
    DObjAnimMat *mat;
    vec3_t ent_axis[4];

    mat = CG_DObjGetLocalTagMatrix(cent, obj, tagName);
    if (!mat)
        return 0;

    AnglesToAxis(cent->lerpAngles, ent_axis);
    ent_axis[3][0] = cent->lerpOrigin[0];
    ent_axis[3][1] = cent->lerpOrigin[1];
    ent_axis[3][2] = cent->lerpOrigin[2];
    pos[0] = mat->trans[1] * ent_axis[1][0] + mat->trans[0] * ent_axis[0][0] + mat->trans[2] * ent_axis[2][0] + ent_axis[3][0];
    pos[1] = mat->trans[1] * ent_axis[1][1] + mat->trans[0] * ent_axis[0][1] + mat->trans[2] * ent_axis[2][1] + ent_axis[3][1];
    pos[2] = mat->trans[1] * ent_axis[1][2] + mat->trans[0] * ent_axis[0][2] + mat->trans[2] * ent_axis[2][2] + ent_axis[3][2];
    return 1;
}

qboolean CG_DObjGetViewModelTagPos(DObj_s *obj, unsigned int tagName, vec_t *pos)
{
    DObjAnimMat *mat;
    vec3_t ent_axis[4];
    int partBits[4];
    int boneIndex;

    boneIndex = DObjGetBoneIndex(obj, tagName);
    if (boneIndex < 0)
        return 0;

    if (!CL_DObjCreateSkelForBone(obj, boneIndex)) {
        DObjGetHierarchyBits(obj, boneIndex, partBits);
        DObjCalcAnim(obj, partBits);
        DObjCalcSkel(obj, partBits);
    }

    mat = DObjGetRotTransArray(obj);
    if (!mat)
        return 0;

    AxisCopy(cg->viewModelAxis, ent_axis);
    {
        float *vmo = &cg->viewModelOrigin[0];
        ent_axis[3][0] = vmo[0];
        ent_axis[3][1] = vmo[1];
        ent_axis[3][2] = vmo[2];
    }

    MatrixTransformVector43(mat[boneIndex].trans, ent_axis, pos);
    return 1;
}

// The 12 edges of a bone's bounds box, in model space. Original name unknown.
qboolean CG_DObjGetLocalBoneBox(const centity_t *cent, DObj_s *obj, unsigned int tagName, vec3_t *verts)
{
    XBoneInfo *boneInfoArray[128];
    XBoneInfo *boneInfo;
    DObjAnimMat *mat;
    vec3_t org;
    const int *vert;
    vec3_t *out;
    int boneIndex;
    int edge;

    boneIndex = DObjGetBoneIndex(obj, tagName);
    if (boneIndex < 0)
        return 0;

    DObjGetBoneInfo(obj, boneInfoArray);
    mat = DObjGetRotTransArray(obj);
    if (!mat)
        return 0;

    mat += boneIndex;
    boneInfo = boneInfoArray[boneIndex];
    vert = boxVerts[0];
    out = verts;

    for (edge = 0; edge < 12; edge++)
    {
        org[0] = boneInfo->bounds[vert[0]][0];
        org[1] = boneInfo->bounds[vert[1]][1];
        org[2] = boneInfo->bounds[vert[2]][2];
        TransformVectorByAnimMat(org, mat, *out++);
        vert += 3;

        org[0] = boneInfo->bounds[vert[0]][0];
        org[1] = boneInfo->bounds[vert[1]][1];
        org[2] = boneInfo->bounds[vert[2]][2];
        TransformVectorByAnimMat(org, mat, *out++);
        vert += 3;
    }
    return 1;
}

// Unused.
qboolean CG_DObjGetWorldBoneBox(const centity_t *cent, DObj_s *obj, unsigned int tagName, vec3_t *verts)
{
    vec3_t ent_axis[4];
    vec3_t tmp;
    int i;

    if (!CG_DObjGetLocalBoneBox(cent, obj, tagName, verts))
        return 0;

    AnglesToAxis(cent->lerpAngles, ent_axis);
    VectorCopy(cent->lerpOrigin, ent_axis[3]);
    for (i = 0; i < 24; i++)
    {
        MatrixTransformVector43(verts[i], ent_axis, tmp);
        VectorCopy(tmp, verts[i]);
    }
    return 1;
}

static void CG_Vehicle_DoControllers(const centity_t *cent, int *partBits)
{
    int entnum = cent - cg_entities;
    DObj_s *obj = Com_GetClientDObj(entnum, 0);
    const DObjAnimMat *boneMtxList;
    trace_t trace;
    vec3_t bodyAngles, turretAngles, barrelAngles, steerAngles;
    vec3_t wheelPos, suspPos, trans;
    vec3_t traceStart, traceEnd;
    vec3_t axis[4];
    float suspTravel, dist;
    int i, boneIndex;

    VectorClear(turretAngles);
    VectorClear(barrelAngles);
    VectorClear(bodyAngles);
    VectorClear(steerAngles);
    bodyAngles[0] = cent->vehicle.pitch;
    bodyAngles[2] = cent->vehicle.roll;
    barrelAngles[0] = cent->vehicle.barrelPitch;
    turretAngles[1] = cent->vehicle.yaw;
    steerAngles[1] = cent->vehicle.steerYaw;

    DObjSetLocalTag(obj, partBits, scr_const.tag_body, vec3_origin, bodyAngles);
    DObjSetLocalTag(obj, partBits, scr_const.tag_turret, vec3_origin, turretAngles);
    DObjSetLocalTag(obj, partBits, scr_const.tag_barrel, vec3_origin, barrelAngles);

    suspTravel = cent->vehicle.time;
    AnglesToAxis(cent->lerpAngles, axis);
    VectorCopy(cent->lerpOrigin, axis[3]);
    boneMtxList = CL_XModelGetBasePose(obj, 0);

    for (i = 0; i < 6; i++) {
        boneIndex = DObjGetBoneIndex(obj, *g_wheelTags[i]);
        if (boneIndex < 0 || !DObjSetRotTransIndex(obj, partBits, boneIndex))
            continue;

        const DObjAnimMat *boneMtx = &boneMtxList[boneIndex];
        const float *pos = boneMtx->trans;
        MatrixTransformVector43(boneMtx->trans, axis, wheelPos);
        VectorMA(wheelPos, 40.0f, axis[2], traceStart);
        VectorMA(wheelPos, -suspTravel, axis[2], traceEnd);
        CG_TraceCapsule(&trace, traceStart, vec3_origin, vec3_origin, traceEnd, entnum, 0x211);

        dist = (suspTravel + 40.0f) * trace.fraction;
        if (dist < 40.0f - suspTravel)
            dist = 40.0f - suspTravel;
        VectorMA(traceStart, -dist, axis[2], suspPos);
        MatrixTransposeTransformVector43(suspPos, axis, trans);
        VectorSubtract(trans, pos, trans);

        if (steerAngles[1] != 0.0f && (i == 0 || i == 1))
            DObjSetLocalTagInternal(obj, trans, steerAngles, boneIndex);
        else
            DObjSetLocalTagInternal(obj, trans, NULL, boneIndex);
    }
}

static void CG_Vehicle_PreControllers(centity_t *cent)
{
    cent->vehicle.pitch = LerpAngle(cent->currentState.origin2[0], cent->nextState.origin2[0], cg->frameInterpolation);
    cent->vehicle.roll = LerpAngle(cent->currentState.origin2[2], cent->nextState.origin2[2], cg->frameInterpolation);
    cent->vehicle.barrelPitch = LerpAngle(cent->currentState.angles2[0], cent->nextState.angles2[0], cg->frameInterpolation);
    cent->vehicle.yaw = LerpAngle(cent->currentState.angles2[1], cent->nextState.angles2[1], cg->frameInterpolation);
    cent->vehicle.steerYaw = LerpAngle(cent->currentState.leanf, cent->nextState.leanf, cg->frameInterpolation);
    cent->vehicle.time = cent->currentState.time2 * 0.001f;
}

static void CG_Vehicle(centity_t *cent)
{
    entityState_t *s1 = &cent->nextState;
    DObj_s *obj;
    GfxEntity ent;

    if (s1->eFlags & 0x20)
        return;

    obj = Com_GetClientDObj(s1->number, 0);
    if (!obj)
        return;

    memset(&ent, 0, sizeof(ent));
    ent.origin[0] = cent->lerpOrigin[0];
    ent.origin[1] = cent->lerpOrigin[1];
    ent.origin[2] = cent->lerpOrigin[2];
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.lighting[0] = cent->lerpOrigin[0];
    ent.lighting[1] = cent->lerpOrigin[1];
    ent.lighting[2] = cent->lerpOrigin[2] + 32.0f;
    ent.renderFxFlags = 0x80;
    ent.reType = RT_DOBJ;
    if ((s1->eFlags & 0x20000) && !(s1->eFlags & 0x100000))
        ent.renderFxFlags = 0x10;
    CG_SetShadowHintForRefEntity(s1->eFlags, &ent);

    if (cent->currentState.time >= 0) {
        ent.materialTime = (cg->time - (cent->currentState.time + (int)((s1->time - cent->currentState.time) * cg->frameInterpolation))) * 0.001f;
    }

    CG_Vehicle_PreControllers(cent);
    CG_AddCEntityToScene(&ent, obj, cent);
}

void CG_SoundBlend(centity_t *cent)
{
    entityState_t *ns = &cent->nextState;
    snd_alias_t *pAlias0;
    snd_alias_t *pAlias1;

    if (!ns->eventParms[0] || !ns->eventParms[1])
        return;

    pAlias0 = CL_PickSoundAlias(CL_GetConfigString(ns->eventParms[0] + CS_SOUND_ALIASES));
    pAlias1 = CL_PickSoundAlias(CL_GetConfigString(ns->eventParms[1] + CS_SOUND_ALIASES));
    if (!pAlias0 || !pAlias1)
        return;

    SND_PlayBlendedSoundAliases(pAlias0, pAlias1,
                                cent->currentState.leanf + (ns->leanf - cent->currentState.leanf) * cg->frameInterpolation,
                                ns->number, cent->lerpOrigin, 0, SASYS_CGAME);
}

static void CG_LoopFx(centity_t *cent)
{
    entityState_t *s1 = &cent->nextState;
    int repeat;
    int fxIndex;
    EffectTemplate *fx;
    const vec_t *forward;
    float cullDist;

    if (cg->time >= cent->loopFx.dl_time) {
        repeat = (int)s1->angles2[1];
        if (cg->time - cent->loopFx.dl_time < repeat)
            return;

        do {
            cent->loopFx.dl_time += repeat;
        } while (cg->time - cent->loopFx.dl_time >= repeat);
    } else {
        cent->loopFx.dl_time = cg->time;
    }

    cullDist = s1->angles2[0];
    if (cullDist != 0.0f) {
        if (Vec3DistanceSq(cg->predictedPlayerState.origin, cent->lerpOrigin) >= cullDist * cullDist)
            return;
    }

    fxIndex = s1->scale;
    if (fxIndex > 0 && fxIndex < 64) {
        fx = cgs->fxs[fxIndex];
        forward = s1->origin2;
        if (forward[0] * forward[0] + forward[1] * forward[1] + forward[2] * forward[2] != 0.0f) {
            if (!s1->eventParm) {
                FX_PlayEffect(fx, cent->lerpOrigin, forward);
            } else {
                vec3_t up;
                float dot;
                float scale;

                ByteToDir(s1->eventParm, up);
                dot = (up[2] * forward[2] + up[1] * forward[1]) + up[0] * forward[0];
                scale = -dot;
                up[0] = scale * forward[0] + up[0];
                up[1] = scale * forward[1] + up[1];
                up[2] = scale * forward[2] + up[2];
                Vec3Normalize(up);
                FX_PlayEffect(fx, cent->lerpOrigin, forward, up);
            }
        } else {
            FX_PlaySimpleEffect(fx, cent->lerpOrigin);
        }
    } else {
        Com_Printf("ERROR: CG_PlayFx called with invalid effect id %i\n", fxIndex);
    }
}

static void CG_InterpolateEntityOrigin(centity_t *cent)
{
    vec3_t current;
    vec3_t next;
    float f = cg->frameInterpolation;

    BG_EvaluateTrajectory(&cent->currentState.pos, cg->snap->serverTime, current);
    BG_EvaluateTrajectory(&cent->nextState.pos, cg->nextSnap->serverTime, next);
    cent->lerpOrigin[0] = current[0] + (next[0] - current[0]) * f;
    cent->lerpOrigin[1] = current[1] + (next[1] - current[1]) * f;
    cent->lerpOrigin[2] = current[2] + (next[2] - current[2]) * f;
}

static void CG_InterpolateEntityAngles(centity_t *cent)
{
    vec3_t current;
    vec3_t next;
    float f = cg->frameInterpolation;

    BG_EvaluateTrajectory(&cent->currentState.apos, cg->snap->serverTime, current);
    BG_EvaluateTrajectory(&cent->nextState.apos, cg->nextSnap->serverTime, next);
    cent->lerpAngles[0] = LerpAngle(current[0], next[0], f);
    cent->lerpAngles[1] = LerpAngle(current[1], next[1], f);
    cent->lerpAngles[2] = LerpAngle(current[2], next[2], f);
}

void CG_CalcEntityLerpPositions(centity_t *cent)
{
    if (cent->currentState.pos.trType == TR_INTERPOLATE) {
        CG_InterpolateEntityOrigin(cent);
    } else {
        BG_EvaluateTrajectory(&cent->currentState.pos, cg->time, cent->lerpOrigin);
        if (cent != &cg->predictedPlayerEntity)
            CG_AdjustPositionForMover(cent->lerpOrigin, cent->currentState.groundEntityNum, cg->snap->serverTime, cg->time, cent->lerpOrigin, NULL);
    }

    if (cent->currentState.apos.trType == TR_INTERPOLATE)
        CG_InterpolateEntityAngles(cent);
    else
        BG_EvaluateTrajectory(&cent->currentState.apos, cg->time, cent->lerpAngles);
}

static void CG_DoControllers(const centity_t *cent, int *partBits)
{
    switch (cent->nextState.eType) {
    case ET_MG42:
        CG_mg42_DoControllers(cent, partBits);
        break;
    case ET_VEHICLE:
    case ET_VEHICLE_CORPSE:
        CG_Vehicle_DoControllers(cent, partBits);
        break;
    case ET_ACTOR:
    case ET_ACTOR_CORPSE:
        CG_Actor_DoControllers(cent, partBits);
        break;
    }
}

void CG_PreControllers(centity_t *cent)
{
    switch (cent->nextState.eType) {
    case ET_MG42:
        CG_mg42_PreControllers(cent);
        break;
    case ET_VEHICLE:
    case ET_VEHICLE_CORPSE:
        CG_Vehicle_PreControllers(cent);
        break;
    case ET_ACTOR:
    case ET_ACTOR_CORPSE:
        CG_Actor_PreControllers(cent);
        break;
    }
}

void CG_DObjCalcPose(const centity_t *cent, DObj_s *obj, int *partBits)
{
    int completePartBits[4];

    memcpy(completePartBits, partBits, sizeof(completePartBits));

    DObjCompleteHierarchyBits(obj, completePartBits);
    if (CL_DObjCreateSkelForBones(obj, completePartBits))
        return;

    DObjCalcAnim(obj, completePartBits);
    CG_DoControllers(cent, completePartBits);
    DObjCalcSkel(obj, completePartBits);
}

void CG_DObjCalcBone(const centity_t *cent, DObj_s *obj, int boneIndex)
{
    int partBits[4];

    if (CL_DObjCreateSkelForBone(obj, boneIndex))
        return;

    DObjGetHierarchyBits(obj, boneIndex, partBits);
    DObjCalcAnim(obj, partBits);
    CG_DoControllers(cent, partBits);
    DObjCalcSkel(obj, partBits);
}

void CG_DObjCalcBoneGeneric(int handle, int localClientNum, int boneIndex)
{
    DObj_s *obj;
    centity_t *cent;
    int partBits[4];

    obj = Com_GetClientDObj(handle, localClientNum);
    if (CL_DObjCreateSkelForBone(obj, boneIndex))
        return;

    DObjGetHierarchyBits(obj, boneIndex, partBits);
    DObjCalcAnim(obj, partBits);

    if (handle < 2048) {
        cent = &cg_entities[handle];
        CG_DoControllers(cent, partBits);
    }

    DObjCalcSkel(obj, partBits);
}

void CG_ProcessEntity(centity_t *cent)
{
    CG_EntityEffects(cent);

    switch (cent->nextState.eType) {
    case ET_MG42:
        CG_mg42(cent);
        break;
    case ET_GENERAL:
        CG_General(cent);
        break;
    case ET_ACTOR:
    case ET_ACTOR_CORPSE:
        CG_Actor(cent);
        break;
    case ET_ACTOR_SPAWNER:
        CG_ActorSpawner(cent);
        break;
    case ET_PLAYER:
    case ET_INVISIBLE:
        break;
    case ET_ITEM:
        CG_Item(cent);
        break;
    case ET_MISSILE:
        CG_Missile(cent);
        break;
    case ET_SCRIPTMOVER:
        CG_ScriptMover(cent);
        break;
    case ET_VEHICLE:
    case ET_VEHICLE_CORPSE:
        CG_Vehicle(cent);
        break;
    case ET_SOUND_BLEND:
        CG_SoundBlend(cent);
        break;
    case ET_LOOP_FX:
        CG_LoopFx(cent);
        break;
    default:
        Com_Error(ERR_DROP, "\x15" "Bad entity type: %i\n", cent->nextState.eType);
        break;
    }
}

void CG_SaveEntity(int entnum, SaveGame *save)
{
    centity_t *cent = &cg_entities[entnum];
    qboolean inUse = cent->nextValid;

    SaveMemory_SaveWrite(&inUse, sizeof(inUse), save);
    if (inUse)
        SaveMemory_SaveWrite(&cent->previousEventSequence, sizeof(cent->previousEventSequence), save);
}

void CG_LoadEntity(int entnum, SaveGame *save)
{
    centity_t *cent = &cg_entities[entnum];
    qboolean inUse = 0;

    SaveMemory_LoadRead(&inUse, sizeof(inUse), save);
    if (inUse)
        SaveMemory_LoadRead(&cent->previousEventSequence, sizeof(cent->previousEventSequence), save);
}

void CG_UsedDObjCalcPose(const centity_t *cent)
{
    if (cent != NULL && cent->cullIn == 0)
        ((centity_t *)cent)->cullIn = 1;
}

void CG_CullIn(const centity_t *cent)
{
    if (cent != NULL)
        ((centity_t *)cent)->cullIn = 2;
}

void CG_AddCEntityToScene(const GfxEntity *ent, const DObj_s *obj, const centity_t *cent)
{
    GfxModel model;
    GfxEntity *sceneEnt;

    model.obj = obj;
    sceneEnt = R_AddRefEntityToScene(ent, model, cent);
    if (!sceneEnt)
        return;

    if (cent->cullIn == 1) {
        ((centity_t *)cent)->cullIn = 0;
        R_UpdateXModelBoundsDelayed(sceneEnt);
    } else if (cent->cullIn == 2) {
        ((centity_t *)cent)->cullIn = 0;
        R_SkinGfxEntityDelayed(sceneEnt);
    }
}
