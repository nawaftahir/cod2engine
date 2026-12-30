#include "cg_local.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

bool MatrixMove(void);

struct SaveGame;

extern displayContextDef_t cgDC;
extern ALIGNED(128) weaponInfo_t cg_weaponsArray[];
extern scr_const_t scr_const;
extern LegacyHacks *legacyHacks;

extern dvar_t *bg_bobAmplitudeDucked;
extern dvar_t *bg_bobAmplitudeProne;
extern dvar_t *bg_bobAmplitudeStanding;
extern dvar_t *bg_bobMax;
extern const dvar_t *cg_dumpAnims;
extern const dvar_t *cg_errorDecay;
extern const dvar_t *cg_fov;
extern const dvar_t *cg_gun_x;
extern const dvar_t *cg_gun_y;
extern const dvar_t *cg_gun_z;
extern const dvar_t *cg_paused;
extern const dvar_t *cg_viewVehicleInfluence;
extern dvar_t *cg_viewsize;
extern const dvar_t *cl_freemove;

extern void Com_Printf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern int Cmd_Argc(void);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern int Sys_Milliseconds(void);
extern float crandom(void);
extern float GetLeanFraction(const float fFrac);
extern void AddLeanToPosition(vec_t *position, const float fViewYaw, const float fLeanFrac, const float fViewRoll, const float fLeanDist);
extern "C" void AngleVectors(const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up);
extern void AnglesSubtract(const vec3_t v1, const vec3_t v2, vec3_t v3);
extern "C" void AnglesToAxis(const vec3_t angles, vec3_t axis[3]);
extern "C" void AxisToAngles(vec3_t axis[3], vec3_t angles);
extern void ConvertMatToQuat(const vec3_t mat[3], vec4_t out);
extern void ConvertQuatToMat(const DObjAnimMat *mat, vec3_t axis[3]);
extern "C" void MatrixMultiply(const float in1[3][3], const float in2[3][3], float out[3][3]);
extern "C" void MatrixMultiply43(const float in1[4][3], const float in2[4][3], float out[4][3]);
extern "C" void MatrixTranspose(const float in[3][3], float out[3][3]);
extern void QuatToAxis(const vec4_t quat, vec3_t axis[3]);
extern "C" void Vec3Cross(const vec3_t v0, const vec3_t v1, vec3_t cross);
extern DObj_s *Com_GetClientDObj(int handle, int localClientNum);
extern void DObjCalcAnim(const DObj_s *obj, int *partBits);
extern void DObjCalcSkel(DObj_s *obj, int *partBits);
extern void DObjDisplayAnim(DObj_s *obj);
extern int DObjGetBoneIndex(const DObj_s *obj, unsigned int boneName);
extern DObjAnimMat *DObjGetRotTransArray(const DObj_s *obj);
extern WeaponDef *BG_GetWeaponDef(int weapIndex);
extern int BG_GetViewmodelWeaponIndex(const playerState_t *ps);
extern qboolean BG_IsAimDownSightWeapon(int weapIndex);
extern int CL_BeginDelayedDrawing(void);
extern void CL_DObjCreate(DObjModel_s *dobjModels, unsigned short numModels, XAnimTree_s *tree, DObj_s *buf);
extern qboolean CL_DObjCreateSkelForBones(const DObj_s *obj, int *partBits);
extern void CL_EndDelayedDrawing(int marker);
extern void CL_FX_AdjustCamera(refdef_t *refdef);
extern int CL_GetCurrentCmdNumber(void);
extern float CL_GetMenuBlurRadius(void);
extern qboolean CL_GetUserCmd(int cmdNumber, usercmd_t *ucmd);
extern void CL_Input(void);
extern void CL_IssueDelayedDrawing(int marker);
extern struct XModel *CL_RegisterModel(const char *name);
extern void CL_ResetSkeletonCache(void);
extern void CL_SetIgnorePrecacheErrors(qboolean ignore);
extern void CL_SetLodOrigin(const refdef_t *fd);
extern void CL_SetViewAngles(const vec_t *angles);
extern void CL_SyncGpu(void);
extern void SV_SmoothFrame(void);
extern void SND_SetListener(int entnum, const vec_t *origin, vec3_t *axis);
extern void FX_AdjustTime(int time);
extern void FX_FreeSystem(void);
extern int FX_InitSystem(bool rendererExists);
extern EffectTemplate *FX_RegisterEffect(const char *name);
extern void FX_PlaySimpleEffect(const EffectTemplate *fx, const vec_t *org);
extern GfxEntity *R_AddRefEntityToScene(const GfxEntity *refEnt, GfxModel sceneModel, const centity_t *cent);
extern void R_UpdateEffectsBolt(void);
extern void R_UpdateEffectsNonBolt(void);
extern void SaveMemory_SaveWrite(const void *data, int len, SaveGame *handle);
extern void SaveMemory_LoadRead(void *buffer, int len, SaveGame *handle);
extern const char *CG_Argv(int arg);
extern void CG_AddLocalEntities(void);
extern void CG_PredictPlayerState(void);
extern void CG_AddPacketEntities(void);
extern void CG_AddViewWeapon(playerState_t *ps);
extern void CG_CalcEntityLerpPositions(centity_t *cent);
extern void CG_DObjUpdateInfo(DObj_s *obj);
extern qboolean CG_DObjGetWorldTagMatrix(const centity_t *cent, DObj_s *obj, unsigned int tagName, float tagMat[4][3]);
extern qboolean CG_DObjGetWorldTagPos(const centity_t *cent, DObj_s *obj, unsigned int tagName, vec_t *pos);
extern void CG_DisplayViewmodelAnim(void);
extern void CG_Draw2D(void);
extern void CG_DrawActive(void);
extern void CG_PerturbCamera(void);
extern int CG_PointContents(const vec_t *point, int passEntityNum, int contentmask);
extern void CG_ProcessEntity(centity_t *cent);
extern void CG_ProcessSnapshots(void);
extern void CG_ShakeCamera(void);
extern void CG_UpdateShellShock(const shellshock_parms_t *parms, int start, int duration);
extern void CG_UpdateViewWeaponAnim(playerState_t *ps);

// from universal/q_shared.h, com_math.h (not in the oc headers)
#define ENTITYNUM_NONE 2047
#define PM_NORMAL_LINKED 1
#define PM_NOCLIP 2
#define PM_UFO 3
#define PM_DEAD 4
#define PM_DEAD_LINKED 5
#define PRONE_VIEWHEIGHT 11
#define CROUCH_VIEWHEIGHT 40
#define ANGLE2SHORT(x) ((int)((x) * (65536.0f / 360.0f)) & 65535)
#define SHORT2ANGLE(x) ((x) * (360.0f / 65536.0f))

static char testModelObjBuf[sizeof(DObj_s)];

void CG_FxSetTestPosition(void)
{
    float *start = cg->refdef.vieworg;
    float *dir = cg->refdef.viewaxis[0];
    float *result = cg->testFxPos;

    result[0] = start[0] + 100.0f * dir[0];
    result[1] = start[1] + 100.0f * dir[1];
    result[2] = start[2] + 100.0f * dir[2];

    Com_Printf((const char *)"\n\nFX Testing position set to: (%f, %f, %f)\n\n",
               (double)result[0], (double)result[1], (double)result[2]);
}

void CG_FxRestart(void)
{
    Com_Printf((const char *)"FX Restarting so off-line changes are loaded.\n");
    FX_FreeSystem();
    FX_InitSystem(1);
}

void CG_FxTest(void)
{
    char *fxName;
    EffectTemplate *fx;

    if (Cmd_Argc() < 2) {
        Com_Printf((const char *)"Must supply filename from base path.  Optional restart time.\n");
    }

    {
        fxName = cg->testFxName;
        I_strncpyz(fxName, CG_Argv(1), 0x40);

        fx = FX_RegisterEffect(fxName);
        Com_Printf((const char *)"Spawning Fx %s\n", fxName);
        FX_PlaySimpleEffect(fx, (const vec_t *)cg->testFxPos);
        cg->testFxTime = cg->time;

        if (Cmd_Argc() == 3) {
            cg->testFxRespawnTime = (int)(atof(CG_Argv(2)) * 1000.0);
        } else {
            cg->testFxRespawnTime = 0;
        }
    }
}

void CG_TestModel_f(void)
{
    vec3_t angles;

    memset(&cg->testModelEntity, 0, sizeof(cg->testModelEntity));

    if (Cmd_Argc() < 2)
        return;

    strcpy(cg->testModelName, "xmodel/");
    I_strncpyz(&cg->testModelName[7], CG_Argv(1), sizeof(cg->testModelName) - 7);

    VectorMA(cg->refdef.vieworg, 100.0f, cg->refdef.viewaxis[0], cg->testModelEntity.origin);

    angles[0] = 0.0f;
    angles[1] = cg->refdefViewAngles[1] + 180.0f;
    angles[2] = 0.0f;
    AnglesToAxis(angles, cg->testModelEntity.axis);

    cg->testGun = 0;

    CL_SetIgnorePrecacheErrors(1);
    CL_RegisterModel(cg->testModelName);
    CL_SetIgnorePrecacheErrors(0);

    cg->testModelEntity.materialRGBA[0] = 255;
    cg->testModelEntity.materialRGBA[1] = 255;
    cg->testModelEntity.materialRGBA[2] = 255;
    cg->testModelEntity.materialRGBA[3] = 255;
}

void CG_TestGun_f(void)
{
    CG_TestModel_f();
    cg->testGun = 1;
    cg->testModelEntity.renderFxFlags = 0xc;
}

static void CG_AddTestModel(void)
{
    DObjModel_s dobjModel;
    GfxModel model;
    int partBits[4];
    int i;

    if (!cg->testModelName[0])
        return;

    if (cg->testGun) {
        VectorCopy(cg->refdef.vieworg, cg->testModelEntity.origin);
        VectorCopy(cg->refdef.viewaxis[0], cg->testModelEntity.axis[0]);
        VectorCopy(cg->refdef.viewaxis[1], cg->testModelEntity.axis[1]);
        VectorCopy(cg->refdef.viewaxis[2], cg->testModelEntity.axis[2]);

        for (i = 0; i < 3; i++) {
            cg->testModelEntity.origin[i] += cg->refdef.viewaxis[0][i] * cg_gun_x->current.decimal;
            cg->testModelEntity.origin[i] += cg->refdef.viewaxis[1][i] * cg_gun_y->current.decimal;
            cg->testModelEntity.origin[i] += cg->refdef.viewaxis[2][i] * cg_gun_z->current.decimal;
        }
    }

    dobjModel.boneName = NULL;
    dobjModel.model = CL_RegisterModel(cg->testModelName);
    dobjModel.ignoreCollision = 0;
    CL_DObjCreate(&dobjModel, 1, NULL, (DObj_s *)testModelObjBuf);

    cg->testModelEntity.reType = RT_DOBJ;
    memset(partBits, 0xFF, sizeof(partBits));
    if (!CL_DObjCreateSkelForBones((DObj_s *)testModelObjBuf, partBits)) {
        DObjCalcAnim((DObj_s *)testModelObjBuf, partBits);
        DObjCalcSkel((DObj_s *)testModelObjBuf, partBits);
    }

    model.obj = (DObj_s *)testModelObjBuf;
    R_AddRefEntityToScene(&cg->testModelEntity, model, NULL);
}

static void CG_CalcVrect(int size)
{
    cg->refdef.width = cgs->viewWidth * size / 100;
    cg->refdef.width &= ~1;
    cg->refdef.height = cgs->viewHeight * size / 100;
    cg->refdef.height &= ~1;
    cg->refdef.x = (cgs->viewWidth - cg->refdef.width) / 2 + cgs->viewX;
    cg->refdef.y = (cgs->viewHeight - cg->refdef.height) / 2 + cgs->viewY;
}

static void CG_StepOffset(void)
{
    int timeDelta;

    timeDelta = cg->time - cg->stepTime;
    if (timeDelta < 0)
        cg->stepTime = cg->time;
    if (timeDelta < 100)
        cg->refdef.vieworg[2] -= (float)(100 - timeDelta) * cg->stepChange * 0.01f;
}

static void CG_KickAngles(void)
{
    WeaponDef *weapDef;
    int weapIndex;
    int t;
    int i;
    float ft;
    float idealCenterSpeed;
    float kickChange;

    weapIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    weapDef = BG_GetWeaponDef(weapIndex);
    t = cg->frametime;
    if (cg->frametime <= 0)
        return;
    do {
        ft = (float)(t > 5 ? 5 : t) * 0.001f;
        for (i = 0; i < 3; i++) {
            if (cg->kickAVel[i] == 0.0f && cg->kickAngles[i] == 0.0f)
                continue;
            if (cg->kickAngles[i] != 0.0f) {
                idealCenterSpeed = cg->kickAngles[i] > 0.0f ? -1.0f : 1.0f;
                if (weapIndex) {
                    if (cg->predictedPlayerState.fWeaponPosFrac > 0.5f)
                        idealCenterSpeed *= weapDef->adsViewKickCenterSpeed;
                    else
                        idealCenterSpeed *= weapDef->hipViewKickCenterSpeed;
                } else {
                    idealCenterSpeed *= 2400.0f;
                }
                cg->kickAVel[i] += idealCenterSpeed * ft;
            }
            kickChange = cg->kickAVel[i] * ft;
            if (cg->kickAngles[i] * kickChange < 0.0f)
                kickChange *= 0.06f;
            if ((cg->kickAngles[i] + kickChange) * cg->kickAngles[i] >= 0.0f) {
                cg->kickAngles[i] = cg->kickAngles[i] + kickChange;
                if (cg->kickAngles[i] == 0.0f) {
                    cg->kickAVel[i] = 0.0f;
                } else if (I_fabs(cg->kickAngles[i]) > 10.0f) {
                    cg->kickAngles[i] = cg->kickAngles[i] > 0.0f ? 10.0f : -10.0f;
                    cg->kickAVel[i] = 0.0f;
                }
            } else {
                cg->kickAngles[i] = 0.0f;
                cg->kickAVel[i] = 0.0f;
            }
        }
        t -= 5;
    } while (t > 0);
}

float CG_GetVerticalBobFactor(float cycle, float speed, float maxAmp)
{
    float amplitude;

    if (cg->predictedPlayerState.viewHeightTarget == PRONE_VIEWHEIGHT)
        amplitude = speed * bg_bobAmplitudeProne->current.decimal;
    else if (cg->predictedPlayerState.viewHeightTarget == CROUCH_VIEWHEIGHT)
        amplitude = speed * bg_bobAmplitudeDucked->current.decimal;
    else
        amplitude = speed * bg_bobAmplitudeStanding->current.decimal;

    if (amplitude > maxAmp)
        amplitude = maxAmp;

    return 0.75f * ((float)sin(cycle * 2) + (float)sin(cycle * 4.0f + 1.5707964f) * 0.2f) * amplitude;
}

float CG_GetHorizontalBobFactor(float cycle, float speed, float maxAmp)
{
    float amplitude;

    if (cg->predictedPlayerState.viewHeightTarget == PRONE_VIEWHEIGHT)
        amplitude = speed * bg_bobAmplitudeProne->current.decimal;
    else if (cg->predictedPlayerState.viewHeightTarget == CROUCH_VIEWHEIGHT)
        amplitude = speed * bg_bobAmplitudeDucked->current.decimal;
    else
        amplitude = speed * bg_bobAmplitudeStanding->current.decimal;

    if (amplitude > maxAmp)
        amplitude = maxAmp;

    return (float)sin(cycle) * amplitude;
}

static void CG_CalculateView_IdleAngles(float *angles)
{
    WeaponDef *weapDef;
    int weapIndex;
    float fTargScale;
    float fTargFactor;
    float idleSpeed;

    weapIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    weapDef = BG_GetWeaponDef(weapIndex);
    if (!weapDef->adsOverlayReticle)
        return;

    if (BG_IsAimDownSightWeapon(weapIndex)) {
        fTargScale = weapDef->hipIdleAmount + cg->predictedPlayerState.fWeaponPosFrac * (weapDef->adsIdleAmount - weapDef->hipIdleAmount);
        idleSpeed = weapDef->hipIdleSpeed + cg->predictedPlayerState.fWeaponPosFrac * (weapDef->adsIdleSpeed - weapDef->hipIdleSpeed);
    } else if (weapDef->hipIdleAmount != 0.0f) {
        fTargScale = weapDef->hipIdleAmount;
        idleSpeed = weapDef->hipIdleSpeed;
    } else {
        fTargScale = 80.0f;
        idleSpeed = 1.0f;
    }

    if (cg->predictedPlayerEntity.nextState.eFlags & 8)
        fTargFactor = weapDef->idleProneFactor;
    else if (cg->predictedPlayerEntity.nextState.eFlags & 4)
        fTargFactor = weapDef->idleCrouchFactor;
    else
        fTargFactor = 1.0f;

    if (weapDef->adsOverlayReticle && cg->predictedPlayerState.fWeaponPosFrac != 0.0f && fTargFactor != cg->playerEntity.fLastIdleFactor) {
        if (fTargFactor > cg->playerEntity.fLastIdleFactor) {
            cg->playerEntity.fLastIdleFactor += (float)cg->frametime * 0.0005f;
            if (cg->playerEntity.fLastIdleFactor > fTargFactor)
                cg->playerEntity.fLastIdleFactor = fTargFactor;
        } else {
            cg->playerEntity.fLastIdleFactor -= (float)cg->frametime * 0.0005f;
            if (cg->playerEntity.fLastIdleFactor < fTargFactor)
                cg->playerEntity.fLastIdleFactor = fTargFactor;
        }
    }

    fTargScale = fTargScale * cg->playerEntity.fLastIdleFactor;
    fTargScale = fTargScale * cg->predictedPlayerState.fWeaponPosFrac;
    fTargScale = fTargScale * cg->predictedPlayerState.holdBreathScale;
    cg->weapIdleTime += (int)((float)cg->frametime * cg->predictedPlayerState.holdBreathScale * idleSpeed);
    angles[1] += (float)sin(cg->weapIdleTime * 0.0007f) * fTargScale * 0.01f;
    angles[0] += (float)sin(cg->weapIdleTime * 0.001f) * fTargScale * 0.01f;
}

static void CG_CalculateView_BobAngles(float *angles)
{
    vec3_t vAngOfs;

    if (!BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState))->adsOverlayReticle)
        return;

    VectorScale(cg->vAngOfs, cg->predictedPlayerState.fWeaponPosFrac, vAngOfs);
    VectorAdd(angles, vAngOfs, angles);
}

static void CG_OffsetFirstPersonView(void)
{
    WeaponDef *weapDef;
    vec3_t right;
    float delta;
    float deltaB;
    float f;
    float fFactor;
    float floorZ;
    float bob;

    if (cg->predictedPlayerState.eFlags & 0x300)
        return;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));

    {
        float *vo = cg->refdef.vieworg;
        vo[2] += cg->predictedPlayerState.viewHeightCurrent;
    }

    if (cg->predictedPlayerState.pm_type == PM_UFO || cg->predictedPlayerState.pm_type == PM_NOCLIP)
        return;

    if (cg->nextSnap->ps.pm_type >= PM_DEAD) {
        cg->refdefViewAngles[2] = 40.0f;
        cg->refdefViewAngles[0] = -15.0f;
        cg->refdefViewAngles[1] = (float)cg->nextSnap->ps.stats[1];
        return;
    }

    CG_KickAngles();
    VectorAdd(cg->refdefViewAngles, cg->kickAngles, cg->refdefViewAngles);

    CG_CalculateView_IdleAngles(cg->refdefViewAngles);
    CG_CalculateView_BobAngles(cg->refdefViewAngles);

    if (cg->damageTime) {
        deltaB = cg->predictedPlayerState.fWeaponPosFrac * 0.5f;

        fFactor = 1.0f - deltaB;
        if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f && weapDef->adsOverlayReticle)
            fFactor = (deltaB + 1.0f) * fFactor;

        delta = (float)(cg->time - cg->damageTime);
        if (delta < 100.0f) {
            delta = delta / 100.0f;
            delta = GetLeanFraction(delta);
            delta *= fFactor;
            cg->refdefViewAngles[0] += delta * cg->v_dmg_pitch;
            cg->refdefViewAngles[2] += delta * cg->v_dmg_roll;
        } else {
            delta = 1.0f - (delta - 100.0f) / 400.0f;
            if (delta > 0.0f) {
                delta = 1.0f - GetLeanFraction(1.0f - delta);
                delta *= fFactor;
                cg->refdefViewAngles[0] += delta * cg->v_dmg_pitch;
                cg->refdefViewAngles[2] += delta * cg->v_dmg_roll;
            }
        }
    }

    if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f && weapDef->adsViewBobMult != 0.0f) {
        delta = CG_GetVerticalBobFactor(cg->fBobCycle, cg->xyspeed, 45.0f);
        delta *= cg->predictedPlayerState.fWeaponPosFrac * weapDef->adsViewBobMult;
        cg->refdefViewAngles[0] -= delta;
        bob = CG_GetHorizontalBobFactor(cg->fBobCycle, cg->xyspeed, 45.0f);
        bob *= cg->predictedPlayerState.fWeaponPosFrac * weapDef->adsViewBobMult;
        cg->refdefViewAngles[1] -= bob;
    }

    delta = CG_GetVerticalBobFactor(cg->fBobCycle, cg->xyspeed, bg_bobMax->current.decimal);
    cg->refdef.vieworg[2] += delta;

    bob = CG_GetHorizontalBobFactor(cg->fBobCycle, cg->xyspeed, bg_bobMax->current.decimal);
    AngleVectors(cg->refdefViewAngles, NULL, right, NULL);
    cg->refdef.vieworg[0] += right[0] * bob;
    cg->refdef.vieworg[1] += right[1] * bob;
    cg->refdef.vieworg[2] += right[2] * bob;

    delta = (float)(cg->time - cg->landTime);
    if (delta < 0.0f)
        cg->landTime = cg->time - 450;
    if (delta < 150.0f) {
        f = delta / 150.0f;
        cg->refdef.vieworg[2] += cg->landChange * f;
    } else if (delta < 450.0f) {
        delta -= 150.0f;
        f = 1.0f - delta / 300.0f;
        cg->refdef.vieworg[2] += cg->landChange * f;
    }

    CG_StepOffset();

    AddLeanToPosition(cg->refdef.vieworg, cg->refdefViewAngles[1], cg->predictedPlayerState.leanf, 16.0f, 20.0f);

    floorZ = cg->predictedPlayerState.origin[2] + 8.0f;
    if (cg->refdef.vieworg[2] < floorZ)
        cg->refdef.vieworg[2] = floorZ;
}

float CG_GetViewFov(void)
{
    WeaponDef *weapDef;
    float viewFov;
    float weaponFov;
    playerEntity_t *pe;
    float zoomFrac;
    float adsFov;
    int weapIndex;

    weapIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    weapDef = BG_GetWeaponDef(weapIndex);
    pe = &cg->playerEntity;

    viewFov = cg_fov->current.decimal;

    if (BG_IsAimDownSightWeapon(weapIndex)) {
        adsFov = weapDef->adsZoomFov;
        weaponFov = I_fmin(viewFov, adsFov);

        if (cg->predictedPlayerState.fWeaponPosFrac == 1.0f) {
            viewFov = weaponFov;
        } else if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f) {
            if (pe->bPositionToADS) {
                zoomFrac = cg->predictedPlayerState.fWeaponPosFrac - (1.0f - weapDef->adsZoomInFrac);
                if (zoomFrac > 0.0f)
                    zoomFrac /= weapDef->adsZoomInFrac;
            } else {
                zoomFrac = cg->predictedPlayerState.fWeaponPosFrac - (1.0f - weapDef->adsZoomOutFrac);
                if (zoomFrac > 0.0f)
                    zoomFrac /= weapDef->adsZoomOutFrac;
            }

            if (zoomFrac > 0.0f)
                viewFov -= (viewFov - weaponFov) * zoomFrac;
        }
    }

    if (cg->predictedPlayerState.eFlags & 0x300)
        viewFov = 55.0f;

    return viewFov;
}

static void CG_CalcFov(void)
{
    float fov;
    float tanVal;
    float fov_x, fov_y;
    float wave;

    if (cg->predictedPlayerState.pm_type >= PM_DEAD) {
        cg->zoomTime = 0;
        cg->zoomval = 0;
    }

    fov = CG_GetViewFov();

    tanVal = tan((fov * 0.017453292f) * 0.5f) * 0.75f;
    fov_x = (atan(tanVal * cgs->viewAspect) * 57.295776f) * 2.0f;
    fov_y = (atan(tanVal) * 57.295776f) * 2.0f;

    if (CG_PointContents(cg->refdef.vieworg, -1, 0x20)) {
        // 0.4 Hz underwater warp: 2 * pi * 0.4 / 1000
        wave = sin(cg->time * 0.0025132743f);
        fov_x += wave;
        fov_y -= wave;
    }

    cg->refdef.fov_x = fov_x;
    cg->refdef.fov_y = fov_y;
    cg->zoomSensitivity = fov_x / cg_fov->current.decimal;
}

float CG_GetViewFovX(void)
{
    return cg->refdef.fov_x;
}

static void CG_CalcCubemapViewValues(void)
{
    cg->refdef.x = 0;
    cg->refdef.y = 0;
    cg->refdef.width = cg->cubemapSize + 2;
    cg->refdef.height = cg->cubemapSize + 2;
    cg->refdef.fov_x = (float)(atan2((float)(cg->cubemapSize + 2), (float)cg->cubemapSize) * 114.59155902616465);
    cg->refdef.fov_y = cg->refdef.fov_x;
    cg->refdef.zNear = 0.0f;
    cg->refdef.vieworg[0] = cg->predictedPlayerState.origin[0];
    cg->refdef.vieworg[1] = cg->predictedPlayerState.origin[1];
    cg->refdef.vieworg[2] = cg->predictedPlayerState.origin[2];
    cg->refdef.vieworg[2] = cg->refdef.vieworg[2] + cg->predictedPlayerState.viewHeightCurrent;

    switch (cg->cubemapShot) {
    case 1:
        cg->refdef.viewaxis[0][0] = 0.0f;
        cg->refdef.viewaxis[0][1] = 0.0f;
        cg->refdef.viewaxis[0][2] = 1.0f;
        cg->refdef.viewaxis[1][0] = 0.0f;
        cg->refdef.viewaxis[1][1] = 1.0f;
        cg->refdef.viewaxis[1][2] = 0.0f;
        cg->refdef.viewaxis[2][0] = -1.0f;
        cg->refdef.viewaxis[2][1] = 0.0f;
        cg->refdef.viewaxis[2][2] = 0.0f;
        break;
    case 2:
        cg->refdef.viewaxis[0][0] = 0.0f;
        cg->refdef.viewaxis[0][1] = 0.0f;
        cg->refdef.viewaxis[0][2] = -1.0f;
        cg->refdef.viewaxis[1][0] = 0.0f;
        cg->refdef.viewaxis[1][1] = 1.0f;
        cg->refdef.viewaxis[1][2] = 0.0f;
        cg->refdef.viewaxis[2][0] = 1.0f;
        cg->refdef.viewaxis[2][1] = 0.0f;
        cg->refdef.viewaxis[2][2] = 0.0f;
        break;
    case 3:
        cg->refdef.viewaxis[0][0] = -1.0f;
        cg->refdef.viewaxis[0][1] = 0.0f;
        cg->refdef.viewaxis[0][2] = 0.0f;
        cg->refdef.viewaxis[1][0] = 0.0f;
        cg->refdef.viewaxis[1][1] = -1.0f;
        cg->refdef.viewaxis[1][2] = 0.0f;
        cg->refdef.viewaxis[2][0] = 0.0f;
        cg->refdef.viewaxis[2][1] = 0.0f;
        cg->refdef.viewaxis[2][2] = 1.0f;
        break;
    case 4:
        cg->refdef.viewaxis[0][0] = 1.0f;
        cg->refdef.viewaxis[0][1] = 0.0f;
        cg->refdef.viewaxis[0][2] = 0.0f;
        cg->refdef.viewaxis[1][0] = 0.0f;
        cg->refdef.viewaxis[1][1] = 1.0f;
        cg->refdef.viewaxis[1][2] = 0.0f;
        cg->refdef.viewaxis[2][0] = 0.0f;
        cg->refdef.viewaxis[2][1] = 0.0f;
        cg->refdef.viewaxis[2][2] = 1.0f;
        break;
    case 5:
        cg->refdef.viewaxis[0][0] = 0.0f;
        cg->refdef.viewaxis[0][1] = -1.0f;
        cg->refdef.viewaxis[0][2] = 0.0f;
        cg->refdef.viewaxis[1][0] = 1.0f;
        cg->refdef.viewaxis[1][1] = 0.0f;
        cg->refdef.viewaxis[1][2] = 0.0f;
        cg->refdef.viewaxis[2][0] = 0.0f;
        cg->refdef.viewaxis[2][1] = 0.0f;
        cg->refdef.viewaxis[2][2] = 1.0f;
        break;
    case 6:
        cg->refdef.viewaxis[0][0] = 0.0f;
        cg->refdef.viewaxis[0][1] = 1.0f;
        cg->refdef.viewaxis[0][2] = 0.0f;
        cg->refdef.viewaxis[1][0] = -1.0f;
        cg->refdef.viewaxis[1][1] = 0.0f;
        cg->refdef.viewaxis[1][2] = 0.0f;
        cg->refdef.viewaxis[2][0] = 0.0f;
        cg->refdef.viewaxis[2][1] = 0.0f;
        cg->refdef.viewaxis[2][2] = 1.0f;
        break;
    }
}

static void CG_CalcVehicleViewValues(void)
{
    centity_t *cent;
    DObj_s *obj;
    float playerMat[4][3];
    float bodyMat[4][3];
    float vehicleMat[4][3];
    vec3_t deltaAxis[3];
    vec3_t viewAxis[3];
    vec3_t axis[3];
    vec4_t identQuat;
    vec4_t deltaQuat;
    vec3_t angles;

    cent = &cg_entities[cg->predictedPlayerState.viewlocked_entNum];
    obj = Com_GetClientDObj(cent->nextState.number, 0);
    if (!obj)
        return;
    if (!CG_DObjGetWorldTagMatrix(cent, obj, scr_const.tag_body, bodyMat))
        return;
    if (!CG_DObjGetWorldTagMatrix(cent, obj, scr_const.tag_player, playerMat))
        return;

    VectorCopy(bodyMat[0], vehicleMat[0]);
    VectorCopy(bodyMat[1], vehicleMat[1]);
    VectorCopy(bodyMat[2], vehicleMat[2]);
    VectorCopy(playerMat[3], vehicleMat[3]);

    if (!(cg->predictedPlayerState.eFlags & 0x20000) || cg->predictedPlayerState.viewlocked_entNum == ENTITYNUM_NONE) {
        MatrixTranspose(vehicleMat, cg->prevVehicleInvAxis);
        return;
    }

    if (cg->vehicleInitView) {
        MatrixTranspose(vehicleMat, cg->prevVehicleInvAxis);
        cg->vehicleInitView = 0;
    }

    MatrixMultiply(cg->prevVehicleInvAxis, vehicleMat, deltaAxis);
    MatrixTranspose(vehicleMat, cg->prevVehicleInvAxis);

    identQuat[0] = 0.0f;
    identQuat[1] = 0.0f;
    identQuat[2] = 0.0f;
    identQuat[3] = 1.0f;
    ConvertMatToQuat(deltaAxis, deltaQuat);
    Vec4Lerp(identQuat, deltaQuat, cg_viewVehicleInfluence->current.decimal, deltaQuat);
    QuatToAxis(deltaQuat, deltaAxis);

    AnglesToAxis(cg->predictedPlayerState.viewangles, viewAxis);
    MatrixMultiply(viewAxis, deltaAxis, axis);
    AxisToAngles(axis, angles);
    cg->predictedPlayerState.viewangles[0] = angles[0];
    if (cg->predictedPlayerState.eFlags & 0x40000)
        cg->predictedPlayerState.viewangles[1] = angles[1];

    angles[0] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[0]);
    angles[1] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[1]);
    angles[2] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[2]);
    VectorSubtract(cg->predictedPlayerState.viewangles, angles, angles);
    CL_SetViewAngles(angles);

    MatrixMultiply(viewAxis, cg->prevVehicleInvAxis, axis);
    AxisToAngles(axis, angles);
    cg->predictedPlayerState.viewangles[2] = -angles[2];
}

static void CG_CalcTurretViewValues(void)
{
    centity_t *cent;
    DObj_s *obj;

    if (!(cg->predictedPlayerState.eFlags & 0x300))
        return;

    cent = &cg_entities[cg->predictedPlayerState.viewlocked_entNum];
    obj = Com_GetClientDObj(cent->nextState.number, 0);
    if (!obj)
        return;

    if (!CG_DObjGetWorldTagPos(cent, obj, scr_const.tag_player, cg->refdef.vieworg))
        Com_Error(ERR_DROP, "\x15Turret has no bone: tag_player");

    if (cg->predictedPlayerState.viewlocked == 2 && !cg_paused->current.integer)
    {
        cg->refdefViewAngles[0] = crandom() * BG_GetWeaponDef(cent->nextState.weapon)->vertViewJitter + cg->refdefViewAngles[0];
        cg->refdefViewAngles[1] = crandom() * BG_GetWeaponDef(cent->nextState.weapon)->horizViewJitter + cg->refdefViewAngles[1];
    }
}

static void CG_CalcLinkedViewValues(void)
{
    vec3_t linkAxis[3];
    vec3_t deltaAxis[3];
    vec3_t viewAxis[3];
    vec3_t axis[3];
    vec3_t angles;

    if (cg->predictedPlayerState.pm_type != PM_NORMAL_LINKED || (cg->predictedPlayerState.eFlags & 0x20300)) {
        cg->linked = false;
        return;
    }

    if (!(cg->predictedPlayerState.pm_flags & 0x10000000)) {
        AnglesToAxis(cg->predictedPlayerState.linkAngles, linkAxis);
        if (!cg->linked) {
            cg->linked = true;
            MatrixTranspose(linkAxis, cg->prevLinkedInvAxis);
        }

        MatrixMultiply(cg->prevLinkedInvAxis, linkAxis, deltaAxis);
        MatrixTranspose(linkAxis, cg->prevLinkedInvAxis);

        AnglesToAxis(cg->predictedPlayerState.viewangles, viewAxis);
        MatrixMultiply(viewAxis, deltaAxis, axis);
        AxisToAngles(axis, angles);
        cg->predictedPlayerState.viewangles[0] = angles[0];
        cg->predictedPlayerState.viewangles[1] = angles[1];

        angles[0] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[0]);
        angles[1] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[1]);
        angles[2] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[2]);
        AnglesSubtract(cg->predictedPlayerState.viewangles, angles, angles);
        CL_SetViewAngles(angles);

        MatrixMultiply(viewAxis, cg->prevLinkedInvAxis, axis);
        AxisToAngles(axis, angles);
        cg->predictedPlayerState.viewangles[2] = -angles[2];
    } else {
        VectorCopy(cg->predictedPlayerState.linkAngles, cg->predictedPlayerState.viewangles);
        angles[0] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[0]);
        angles[1] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[1]);
        angles[2] = SHORT2ANGLE(cg->predictedPlayerState.delta_angles[2]);
        AnglesSubtract(cg->predictedPlayerState.viewangles, angles, angles);
        CL_SetViewAngles(angles);
    }
}

// Original name unknown.
static void CG_SetViewModelFromRefdef(void)
{
    cg->viewModelOrigin[0] = cg->refdef.vieworg[0];
    cg->viewModelOrigin[1] = cg->refdef.vieworg[1];
    cg->viewModelOrigin[2] = cg->refdef.vieworg[2];
    cg->viewModelAxis[0][0] = cg->refdef.viewaxis[0][0];
    cg->viewModelAxis[0][1] = cg->refdef.viewaxis[0][1];
    cg->viewModelAxis[0][2] = cg->refdef.viewaxis[0][2];
    cg->viewModelAxis[1][0] = cg->refdef.viewaxis[1][0];
    cg->viewModelAxis[1][1] = cg->refdef.viewaxis[1][1];
    cg->viewModelAxis[1][2] = cg->refdef.viewaxis[1][2];
    cg->viewModelAxis[2][0] = cg->refdef.viewaxis[2][0];
    cg->viewModelAxis[2][1] = cg->refdef.viewaxis[2][1];
    cg->viewModelAxis[2][2] = cg->refdef.viewaxis[2][2];
    cg->viewModelAngles[0] = cg->refdefViewAngles[0];
    cg->viewModelAngles[1] = cg->refdefViewAngles[1];
    cg->viewModelAngles[2] = cg->refdefViewAngles[2];
}

static void CG_ApplyViewAnimation(void)
{
    int weaponIndex;
    weaponInfo_t *weapInfo;
    int boneIndex;
    DObjAnimMat *boneMtx;
    float out[4][3];
    float viewMtx[4][3];
    float boneAxis[4][3];

    if (cg->predictedPlayerState.pm_type == PM_UFO || cg->predictedPlayerState.pm_type == PM_NOCLIP)
        return;
    if (cg->predictedPlayerState.eFlags & 0x300)
        return;
    if ((cg->predictedPlayerState.eFlags & 0x20000)
        && (cg->predictedPlayerState.weaponstate < 0x11 || cg->predictedPlayerState.weaponstate > 0x16))
        return;

    weaponIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    if (weaponIndex <= 0)
        return;

    weapInfo = &cg_weaponsArray[weaponIndex];
    if (!weapInfo->viewModelDObj)
        return;

    boneIndex = DObjGetBoneIndex(weapInfo->viewModelDObj, scr_const.tag_camera);
    if (boneIndex < 0)
        return;

    boneMtx = DObjGetRotTransArray(weapInfo->viewModelDObj);
    if (!boneMtx)
        return;

    boneMtx += boneIndex;
    ConvertQuatToMat(boneMtx, boneAxis);
    boneAxis[3][0] = boneMtx->trans[0];
    boneAxis[3][1] = boneMtx->trans[1];
    boneAxis[3][2] = boneMtx->trans[2];
    viewMtx[0][0] = cg->refdef.viewaxis[0][0];
    viewMtx[0][1] = cg->refdef.viewaxis[0][1];
    viewMtx[0][2] = cg->refdef.viewaxis[0][2];
    viewMtx[1][0] = cg->refdef.viewaxis[1][0];
    viewMtx[1][1] = cg->refdef.viewaxis[1][1];
    viewMtx[1][2] = cg->refdef.viewaxis[1][2];
    viewMtx[2][0] = cg->refdef.viewaxis[2][0];
    viewMtx[2][1] = cg->refdef.viewaxis[2][1];
    viewMtx[2][2] = cg->refdef.viewaxis[2][2];
    viewMtx[3][0] = cg->refdef.vieworg[0];
    viewMtx[3][1] = cg->refdef.vieworg[1];
    viewMtx[3][2] = cg->refdef.vieworg[2];
    MatrixMultiply43(boneAxis, viewMtx, out);
    cg->refdef.viewaxis[0][0] = out[0][0];
    cg->refdef.viewaxis[0][1] = out[0][1];
    cg->refdef.viewaxis[0][2] = out[0][2];
    cg->refdef.viewaxis[1][0] = out[1][0];
    cg->refdef.viewaxis[1][1] = out[1][1];
    cg->refdef.viewaxis[1][2] = out[1][2];
    cg->refdef.viewaxis[2][0] = out[2][0];
    cg->refdef.viewaxis[2][1] = out[2][1];
    cg->refdef.viewaxis[2][2] = out[2][2];
    cg->refdef.vieworg[0] = out[3][0];
    cg->refdef.vieworg[1] = out[3][1];
    cg->refdef.vieworg[2] = out[3][2];
    AxisToAngles(cg->refdef.viewaxis, cg->refdefViewAngles);
}

static void CG_CalcViewValues(void)
{
    playerState_t *ps;
    float uiBlurRadius;
    float f;

    memset(&cg->refdef, 0, sizeof(cg->refdef));
    ps = &cg->predictedPlayerState;

    uiBlurRadius = CL_GetMenuBlurRadius();
    cg->refdef.blurRadius = sqrtf(cg->blurRadius * cg->blurRadius + cgDC.blurRadiusOut * cgDC.blurRadiusOut + uiBlurRadius * uiBlurRadius);

    if (cg->cubemapShot) {
        CG_CalcCubemapViewValues();
        return;
    }

    CG_CalcVrect(cg_viewsize->current.integer);

    cg->fBobCycle = ((float)(ps->bobCycle & 255) / 255.0f * (3.1415927f * 2)) + 3.1415927f * 2;

    if (ps->pm_flags & 0x20) {
        if (cg->time - ps->jumpTime < 500)
            cg->xyspeed = 0.0f;
        else
            cg->xyspeed = ps->velocity[2];
    } else {
        cg->xyspeed = sqrtf(ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1]);
    }

    if (!MatrixMove()) {
        CG_CalcVehicleViewValues();
        CG_CalcLinkedViewValues();

        VectorCopy(ps->origin, cg->refdef.vieworg);
        VectorCopy(ps->viewangles, cg->refdefViewAngles);

        if (ps->pm_type != PM_NORMAL_LINKED && ps->pm_type != PM_DEAD_LINKED && cg_errorDecay->current.decimal > 0.0f) {
            f = (cg_errorDecay->current.decimal - (float)(cg->time - cg->predictedErrorTime)) / cg_errorDecay->current.decimal;
            if (f > 0.0f && f < 1.0f)
                VectorMA(cg->refdef.vieworg, f, cg->predictedError, cg->refdef.vieworg);
            else
                cg->predictedErrorTime = 0;
        }

        CG_CalcTurretViewValues();
        CG_OffsetFirstPersonView();
        CG_ShakeCamera();
    }

    AnglesToAxis(cg->refdefViewAngles, cg->refdef.viewaxis);

    CG_SetViewModelFromRefdef();
    CG_ApplyViewAnimation();

    CG_PerturbCamera();
    CG_CalcFov();

    cg->refdef.zNear = 0.0f;
}

static void CG_UpdateTestFX(void)
{
    if (cg->testFxRespawnTime >= 1) {
        if (cg->time > cg->testFxRespawnTime + cg->testFxTime) {
            FX_PlaySimpleEffect(FX_RegisterEffect(cg->testFxName), cg->testFxPos);
            cg->testFxTime = cg->time;
        }
    }
}

bool MatrixMove(void)
{
    static int oldTime = 0;
    static vec3_t angles;
    static int oldMsec;
    static int moveMsec;
    int msec;
    float scale;
    usercmd_t cmd;
    vec3_t up;
    vec3_t forward;
    vec3_t right;

    if (!cg_paused->current.integer)
        return false;
    if (cg_paused->current.integer != 2 && !cl_freemove->current.integer)
        return false;

    if (!CL_GetUserCmd(CL_GetCurrentCmdNumber(), &cmd))
        return true;

    angles[0] = SHORT2ANGLE((float)(cg->predictedPlayerState.delta_angles[0] + cmd.angles[0]));
    angles[1] = SHORT2ANGLE((float)(cg->predictedPlayerState.delta_angles[1] + cmd.angles[1]));
    angles[2] = SHORT2ANGLE((float)(cg->predictedPlayerState.delta_angles[2] + cmd.angles[2]));

    if (oldTime != cg->time) {
        oldTime = cg->time;
        oldMsec = Sys_Milliseconds();
        moveMsec = 0;
    }

    msec = Sys_Milliseconds();
    scale = (float)(msec - oldMsec) * 0.05f;
    oldMsec = msec;

    VectorCopy(angles, cg->refdefViewAngles);
    AnglesToAxis(cg->refdefViewAngles, cg->refdef.viewaxis);

    up[0] = 0.0f;
    up[1] = 0.0f;
    up[2] = 1.0f;
    Vec3Cross(up, cg->refdef.viewaxis[0], right);
    Vec3Cross(right, up, forward);

    if (cmd.rightmove || cmd.forwardmove || (cmd.buttons & 0xc0)) {
        if (!moveMsec)
            moveMsec = msec;
        if (msec - moveMsec < 250)
            scale *= 0.25f;

        if (cmd.rightmove)
            VectorMA(cg->predictedPlayerState.origin, (float)-cmd.rightmove / 5.0f * scale, right, cg->predictedPlayerState.origin);
        if (cmd.forwardmove)
            VectorMA(cg->predictedPlayerState.origin, (float)cmd.forwardmove / 5.0f * scale, forward, cg->predictedPlayerState.origin);
        if (cmd.buttons & 0x80)
            VectorMA(cg->predictedPlayerState.origin, scale * 20.0f, up, cg->predictedPlayerState.origin);
        if (cmd.buttons & 0x40)
            VectorMA(cg->predictedPlayerState.origin, scale * -20.0f, up, cg->predictedPlayerState.origin);
    } else {
        moveMsec = 0;
    }

    VectorCopy(cg->predictedPlayerState.origin, cg->refdef.vieworg);
    cg->refdef.vieworg[2] += cg->predictedPlayerState.viewHeightCurrent;
    VectorCopy(angles, cg->refdefViewAngles);

    return true;
}

void CG_SetDebugOrigin(float *origin)
{
    if (cl_freemove->current.integer)
        VectorCopy(origin, cg->predictedPlayerState.origin);
}

void CG_SetDebugAngles(float *angles)
{
    vec3_t deltaAngles;
    int i;

    if (!cl_freemove->current.integer)
        return;

    VectorSubtract(angles, cg->refdefViewAngles, deltaAngles);
    for (i = 0; i < 3; i++)
        cg->predictedPlayerState.delta_angles[i] += ANGLE2SHORT(deltaAngles[i]);
}

static void CG_UpdateEntInfo(void)
{
    DObj_s *obj;
    centity_t *cent;
    int num;
    int entnum;

    for (num = 0; num < cg->nextSnap->numEntities; num++) {
        entnum = cg->nextSnap->entityNums[num];
        obj = Com_GetClientDObj(entnum, 0);
        if (obj)
            CG_DObjUpdateInfo(obj);
        cent = &cg_entities[entnum];
        if (cent->nextState.eType < ET_EVENTS)
            CG_CalcEntityLerpPositions(cent);
    }
}

// Original name unknown.
static void CG_SmoothFrame(void)
{
    if (cg->snap != cg->nextSnap)
        SV_SmoothFrame();
    else
        CL_SyncGpu();
}

void CG_InitView(void)
{
    cg->refdef.time = cg->time;

    CG_PredictPlayerState();
    CL_ResetSkeletonCache();

    CG_UpdateViewWeaponAnim(&cg->predictedPlayerState);
    CG_CalcViewValues();
    CL_FX_AdjustCamera(&cg->refdef);
    FX_AdjustTime(cg->time);
}

void CG_SaveViewInfo(SaveGame *save)
{
    SaveMemory_SaveWrite(&cg->vehicleInitView, sizeof(cg->vehicleInitView), save);
    SaveMemory_SaveWrite(cg->prevVehicleInvAxis, sizeof(cg->prevVehicleInvAxis), save);
    SaveMemory_SaveWrite(&cg->linked, sizeof(cg->linked), save);
    SaveMemory_SaveWrite(cg->prevLinkedInvAxis, sizeof(cg->prevLinkedInvAxis), save);
}

void CG_LoadViewInfo(SaveGame *save)
{
    SaveMemory_LoadRead(&cg->vehicleInitView, sizeof(cg->vehicleInitView), save);
    SaveMemory_LoadRead(cg->prevVehicleInvAxis, sizeof(cg->prevVehicleInvAxis), save);
    SaveMemory_LoadRead(&cg->linked, sizeof(cg->linked), save);
    SaveMemory_LoadRead(cg->prevLinkedInvAxis, sizeof(cg->prevLinkedInvAxis), save);
}

static void DumpAnims(void)
{
    DObj_s *obj;

    if (cg_dumpAnims->current.integer < 0 || cg_paused->current.integer)
        return;

    if (!cg_dumpAnims->current.integer) {
        CG_DisplayViewmodelAnim();
        return;
    }

    obj = Com_GetClientDObj(cg_dumpAnims->current.integer, 0);
    if (obj) {
        Com_Printf("client:\n");
        DObjDisplayAnim(obj);
    }
}

void CG_DrawActiveFrame(int serverTime, DemoType demoType, CubemapShot cubemapShot, int cubemapSize, int animFrametime)
{
    int delayedDrawing;

    cg->oldTime = cg->time;
    cg->time = serverTime;
    cg->demoType = demoType;
    cg->cubemapShot = cubemapShot;
    cg->cubemapSize = cubemapSize;
    cg->frametime = cg->time - cg->oldTime;
    cg->animFrametime = animFrametime;

    CG_ProcessSnapshots();

    if (legacyHacks->cg_norender) {
        CG_PredictPlayerState();
        return;
    }

    cg->clientFrame++;

    Vec3Lerp(cg->snap->ps.origin, cg->nextSnap->ps.origin, cg->frameInterpolation, cg->refdef.vieworg);
    cg->refdef.vieworg[2] += cg->nextSnap->ps.viewHeightCurrent;
    CL_SetLodOrigin(&cg->refdef);

    FX_AdjustTime(cg->time);
    R_UpdateEffectsNonBolt();

    if (!cg->snap->ps.shellshockIndex) {
        cg->shellshock.parms = &cgs->shellshockParms[0];
        cg->shellshock.startTime = cg->testShock.time;
        cg->shellshock.duration = cg->testShock.duration;
    } else {
        cg->shellshock.parms = &cgs->shellshockParms[cg->snap->ps.shellshockIndex];
        cg->shellshock.startTime = cg->snap->ps.shellshockTime;
        cg->shellshock.duration = cg->snap->ps.shellshockDuration;
    }
    CG_UpdateShellShock(cg->shellshock.parms, cg->shellshock.startTime, cg->shellshock.duration);

    CG_UpdateEntInfo();
    CL_ResetSkeletonCache();
    CG_AddPacketEntities();
    CG_AddLocalEntities();
    CG_AddTestModel();

    CG_SmoothFrame();

    CL_Input();
    CG_PredictPlayerState();
    CG_UpdateViewWeaponAnim(&cg->predictedPlayerState);
    CG_CalcViewValues();

    SND_SetListener(cg->nextSnap->ps.clientNum, cg->refdef.vieworg, cg->refdef.viewaxis);

    CG_AddViewWeapon(&cg->predictedPlayerState);
    CL_FX_AdjustCamera(&cg->refdef);

    CG_UpdateTestFX();

    CG_ProcessEntity(&cg->predictedPlayerEntity);
    if (cg->predictedPlayerState.viewlocked_entNum != ENTITYNUM_NONE)
        CG_ProcessEntity(&cg_entities[cg->predictedPlayerState.viewlocked_entNum]);

    DumpAnims();

    R_UpdateEffectsBolt();

    delayedDrawing = CL_BeginDelayedDrawing();
    CG_Draw2D();
    CL_EndDelayedDrawing(delayedDrawing);
    CG_DrawActive();
    CL_IssueDelayedDrawing(delayedDrawing);
}
