#include "cg_local.h"
#include "../EffectsCore/FxPrimitives.h"

vec3_t ejectBrassCasingOrigin;
// Unused; original name unknown.
int marker_cg_weapons, cwUnref8, cwUnref11;
extern const dvar_t *cg_gun_x;
extern const dvar_t *cg_gun_y;
extern const dvar_t *cg_gun_z;
extern const dvar_t *cg_gun_move_f;
extern const dvar_t *cg_gun_move_r;
extern const dvar_t *cg_gun_move_u;
extern const dvar_t *cg_gun_ofs_f;
extern const dvar_t *cg_gun_ofs_r;
extern const dvar_t *cg_gun_ofs_u;
extern const dvar_t *cg_gun_move_rate;
extern const dvar_t *cg_gun_move_minspeed;
extern const dvar_t *cg_gun_rot_p;
extern const dvar_t *cg_gun_rot_y;
extern const dvar_t *cg_gun_rot_r;
extern const dvar_t *cg_gun_rot_rate;
extern const dvar_t *cg_gun_rot_minspeed;
extern const dvar_t *cg_bobWeaponAmplitude;
extern const dvar_t *cg_bobWeaponMax;
extern const dvar_t *cg_bobWeaponLag;
extern const dvar_t *cg_bobWeaponRollAmplitude;
extern const dvar_t *cg_paused;
extern dvar_t *player_breath_hold_time;
extern dvar_t *player_breath_snd_delay;
extern dvar_t *player_breath_snd_lerp;

extern const dvar_t *cg_weaponCycleDelay;
extern dvar_t *loc_warnings;
extern dvar_t *loc_warningsAsErrors;

extern const dvar_t *cg_blood;
extern const dvar_t *cg_brass;
extern const dvar_t *cg_drawGun;
extern const dvar_t *cg_tracerChance;
extern const dvar_t *cg_tracerScale;
extern const dvar_t *cg_tracerScaleDistRange;
extern const dvar_t *cg_tracerScaleMinDist;
extern const dvar_t *cg_tracerSpeed;
extern const dvar_t *cg_tracerWidth;
extern const char *CL_GetConfigString(int index);
extern scr_const_t scr_const;

extern vec3_t ejectBrassCasingOrigin;
extern WeaponDef * BG_GetWeaponDef(int iWeapon);
extern void CG_SetWeaponDefToDefaultWeapon(int weaponNum);
extern XAnim *XAnimCreateAnims(const char *debugName, int size, void *(*Alloc)(int));
extern void XAnimBlend(XAnim *anims, unsigned int animIndex, const char *name, unsigned int children, unsigned int num, unsigned int flags);
extern XAnimParts *XAnimPrecache(const char *name, void *(*Alloc)(int));
extern void XAnimCreate(struct XAnim_s *anims, unsigned int animIndex, const char *name);
extern XAnimTree *XAnimCreateTree(XAnim *anims, void *(*Alloc)(int));
extern void XAnimClearTreeGoalWeights(XAnimTree *tree, unsigned int animIndex, float blendTime);
extern int XAnimSetGoalWeight(XAnimTree *tree, unsigned int animIndex, float goalWeight, float goalTime, float rate, unsigned int notifyName, unsigned int notifyType, int bRestart);
extern void XAnimSetTime(XAnimTree *tree, unsigned int animIndex, float time);
extern bool XAnimIsLooped(const XAnim_s *anims, unsigned int animIndex);
extern int XAnimGetLengthMsec(const XAnim *anims, unsigned int animIndex);
extern qboolean XModelBad(XModel *model);
extern struct DObj_s * Com_GetClientDObj(int handle, int localClientNum);
extern void DObjUpdateClientInfo(struct DObj_s *obj, float timescale);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern void Com_Printf(const char *fmt, ...);
extern Material *CL_RegisterMaterial(const char *name, int imageTrack);
extern Material *CL_RegisterMaterialNoMip(const char *name, int imageTrack);
extern struct XModel *CL_RegisterModel(const char *name);
extern EffectTemplate * FX_RegisterEffect(const char *fileName);
extern snd_alias_list_t *Com_FindSoundAlias( const char *name );
extern const char *SEH_StringEd_GetString(const char *str);
extern void Com_ClientDObjCreate(DObjModel_s *dobjModels, unsigned short numModels, struct XAnimTree_s *tree, int handle);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern void CG_GameMessage(const char *msg, int flags);
extern const char *SEH_LocalizeTextMessage(const char *msg, const char *context, msgLocErrType_t errType);
extern const char *CG_Argv(int arg);
extern int BG_GetWeaponSlotForName(const char *pszSlotName);
extern void CG_MenuShowNotify(int menuToShow);
extern void IN_LeaveADS(void);
extern int atoi(const char *nptr);
extern qboolean CG_DObjGetWorldTagPos(const centity_t *cent, struct DObj_s *obj, unsigned int tagName, vec_t *pos);
extern const char *SL_ConvertToString(unsigned int stringValue);
extern void Com_DPrintf(const char *fmt, ...);
extern int BG_GetNumWeapons(void);
extern int BG_IsPlayerWeaponInSlot( playerState_t *pPS, int iWeaponIndex, qboolean bAnyMode );
extern int BG_GetStackSlotForWeapon( const playerState_t *pPS, int iWeaponIndex, unsigned int preferedSlot );
extern bool BG_DoesWeaponNeedSlot(int weapon);
extern int BG_WeaponAmmo(const playerState_t *ps, int weapon);
extern qboolean BG_IsPlayerWeaponAnAlt(int iWeaponIndex, int iAltIndex);
extern int FX_GetBoneIndex(const int entNum, unsigned int bone);
extern void FX_PlayEntityEffect(const EffectTemplate *fx, const vec_t *org, const vec3_t *axis, const FxBoltInfo *bolt);
extern void FX_PlayEffect(const EffectTemplate *fx, const vec_t *org, const vec_t *fwd);
extern int strcmp(const char *s1, const char *s2);
extern struct XAnimTree_s *DObjGetTree(const struct DObj_s *obj);
extern void Com_SafeClientDObjFree(int handle);
extern int BG_GetViewmodelWeaponIndex(const playerState_t *ps);
extern bool XAnimHasFinished(const struct XAnimTree_s *tree, unsigned int animIndex);
extern int BG_ClipForWeapon(int weapon);
extern "C" vec_t Vec3Normalize( vec3_t v );
extern "C" vec_t Vec3NormalizeTo( const vec3_t v, vec3_t out );
extern "C" float Vec3Distance(const vec3_t v1, const vec3_t v2);
extern localEntity_t *CG_AllocLocalEntity(void);
extern int rand(void);
extern float sqrtf(float x);
extern int CG_PlaySoundAlias(int entitynum, const vec_t *origin, snd_alias_list_t *aliasList);
extern void CL_DefaultVertexFrames(int vertCount, GfxWorldVertex *verts);
extern void CL_AddPolyToScene(Material *mtlHandle, unsigned short lmapIndex,
                              unsigned short vertCount, const GfxWorldVertex *verts);
extern void BG_WeaponFireRecoil(playerState_s *ps, float *vGunSpeed, float *kickAVel);
extern qboolean CG_DObjGetViewModelTagPos(struct DObj_s *obj, unsigned int tagName, vec_t *pos);
extern void BG_EvaluateTrajectory( const trajectory_t *tr, int atTime, vec3_t result );
extern void CG_CompassAddWeaponPingInfo(centity_t *cent, const vec_t *origin, int msec);
extern qboolean CL_DObjCreateSkelForBones(const struct DObj_s *obj, int *partBits);
extern void DObjCalcAnim(const DObj *obj, int *partBits);
extern void DObjCalcSkel(DObj *obj, int *partBits);
extern int DObjGetClientNotifyList(XAnimNotify_s **notifyList);
extern int CG_PlayClientSoundAlias(snd_alias_list_t *aliasList);
extern int stricmp(const char *s1, const char *s2);
extern "C" void AxisCopy( const vec3_t in[3], vec3_t out[3] );
extern "C" void AxisToAngles( vec3_t axis[3], vec3_t angles );
extern "C" void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );
extern float AngleNormalize360( float angle );
extern float GetLeanFraction( const float fFrac );
extern "C" void AnglesToAxis( const vec3_t angles, vec3_t axis[3] );
extern "C" void MatrixMultiply(const float in1[3][3], const float in2[3][3], float out[3][3]);
extern void AddLeanToPosition(vec_t *position, const float fViewYaw, const float fLeanFrac, const float fViewRoll, const float fLeanDist);
extern float DiffTrack(float tgt, float cur, float rate, float deltaTime);
extern int DObjGetBoneIndex(const DObj *obj, unsigned int boneName);
extern DObjAnimMat* DObjGetRotTransArray(const DObj_s *obj);
extern void MatrixTransformVector43(const vec3_t in1, const float in2[4][3], vec3_t out);
extern GfxEntity *R_AddRefEntityToScene(const GfxEntity *refEnt, GfxModel sceneModel, const centity_t *cent);
extern void R_SkinGfxEntityDelayed(GfxEntity *ent);
extern void SND_SetChannelVolumes(int priority, const float *channelvolume, int fademsec);
extern void SND_DeactivateChannelVolumes(int priority, int fademsec);
extern bool CG_GetWeapReticleZoom(float *fZoom);
extern qboolean BG_IsAimDownSightWeapon(int iWeapon);
extern float DiffTrackAngle(float tgt, float cur, float rate, float deltaTime);
extern float AngleSubtract( float a1, float a2 );
extern float CG_GetVerticalBobFactor(float cycle, float speed, float maxAmp);
extern float CG_GetHorizontalBobFactor(float cycle, float speed, float maxAmp);
extern void DObjDisplayAnim(DObj *obj);
extern void XAnimClearTree(XAnimTree *tree);
extern void XAnimSaveAnimTree(const XAnimTree *tree, MemoryFile *memFile);
extern void XAnimLoadAnimTree(XAnimTree *tree, MemoryFile *memFile);
struct SaveGame;
extern MemoryFile *SaveMemory_GetMemoryFile(SaveGame *save);
extern void SaveMemory_SaveWrite(const void *data, int len, SaveGame *save);
extern void SaveMemory_LoadRead(void *buffer, int len, SaveGame *save);
extern void *Hunk_AllocXAnimPrecache(int size);
extern void *Hunk_AllocXAnimClient(int size);
extern itemInfo_t * const cg_items;
extern ALIGNED(128) weaponInfo_t cg_weaponsArray[];
extern gitem_t bg_itemlist[];
extern const int bg_numItems;
static scr_string_t *s_barrelTags[4] = { &scr_const.tag_flash, &scr_const.tag_flash_11, &scr_const.tag_flash_2, &scr_const.tag_flash_22 };

static void CG_PlayADSAnim(int animIndex, XAnimTree *pAnimTree);
int CG_WeaponDObjHandle(int weaponNum);
void CG_Weapons_SetToDefault(int weaponNum, DObjModel_s *dobjModels);
void CG_HoldBreathInit(void);
void CG_SetupWeaponDef(void);
void CG_SelectWeaponIndex(int weaponIndex);
static qboolean CG_CalcMuzzlePoint(int entityNum, vec_t *muzzle, unsigned int flashTag);
void CG_EjectWeaponBrass(entityState_t *ent, int event);
void CG_FireWeapon(centity_t *cent, int event, int barrel);
void CG_RegisterWeapon(int weaponNum);
void CG_RegisterItemVisuals(int itemNum);
void CG_RegisterItems(void);
void CG_UpdateHandViewmodels(const char *handModel);
void CG_SpawnTracer(vec_t *pstart, vec_t *pend);
void CG_WhizbySound(vec_t *vStart, vec_t *vEnd);
void CG_BulletHitClientEvent(int sourceEntityNum, vec_t *position, int surfType, int event);
void CG_AddPlayerWeapon(GfxEntity *parent, playerState_t *ps, centity_t *cent, qboolean bDrawGun);
static void WeaponFlash(int dobjHandle, int weaponNum, int bViewFlash, const vec_t *origin, unsigned int flashTag);
void CG_AddViewWeapon(playerState_t *ps);
void CG_BulletHitEvent(int sourceEntityNum, vec_t *position, vec_t *normal, vec_t *reflected, int surfType, int event);
void CG_DrawTracer(vec_t *start, vec_t *finish);
void CG_WeaponSlot_f(void);
qboolean CG_SelectFirstWeaponNotInSlot(qboolean bNext, qboolean bIgnoreEmpty);
void CG_CycleWeap(qboolean bNext, qboolean bIgnoreEmpty);
void CG_OutOfAmmoChange(void);
void CG_PrevWeapon_f(void);
void CG_NextWeapon_f(void);
void CG_WeaponRunXModelAnims(playerState_t *ps, weaponInfo_t *weapInfo);
void CG_UpdateViewWeaponAnim(playerState_t *ps);

void CG_CycleWeap(qboolean bNext, qboolean bIgnoreEmpty);
static void StartWeaponAnim(int weaponNum, struct XAnimTree_s *tree, int activeAnim);

static void StartWeaponAnim(int weaponNum, struct XAnimTree_s *tree, int activeAnim)
{
    int i;
    int anim;
    weaponInfo_t *weapInfo;

    weapInfo = &cg_weaponsArray[weaponNum];
    for (i = 0, anim = 1; i < 20; i++, anim++) {
        if (activeAnim == anim)
            XAnimSetGoalWeight(tree, anim, 1.0f, 0.0f, weapInfo->viewModelAnimRates[anim], 0, 1, 1);
        else
            XAnimSetGoalWeight(tree, anim, 0.0f, 0.0f, weapInfo->viewModelAnimRates[anim], 0, 0, 0);
    }
}
static void CG_PlayADSAnim(int animIndex, XAnimTree *pAnimTree)
{
    if (animIndex == 0x15) {

        XAnimSetGoalWeight(pAnimTree, 0x15, 1.0f, 0.5f, 0.0f, 0, 1, 0);
        XAnimSetGoalWeight(pAnimTree, 0x16, 0.0f, 0.5f, 0.0f, 0, 0, 0);
    } else {

        XAnimSetGoalWeight(pAnimTree, 0x15, 0.0f, 0.5f, 0.0f, 0, 0, 0);
        XAnimSetGoalWeight(pAnimTree, 0x16, 1.0f, 0.5f, 0.0f, 0, 1, 0);
    }

    XAnimSetTime(pAnimTree, 0x15, cg->predictedPlayerState.fWeaponPosFrac);
    XAnimSetTime(pAnimTree, 0x16, (1.0f - cg->predictedPlayerState.fWeaponPosFrac));
}

static void CG_PlayViewWeaponNotetrackSounds(void)
{
    XAnimNotify_s *notifyList;
    weaponInfo_t *weapInfo;
    snd_alias_list_t *aliasList;
    int weaponIndex;
    int notifyCount;
    int i;

    aliasList = 0;
    weaponIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    if (!weaponIndex)
        return;

    weapInfo = &cg_weaponsArray[weaponIndex];
    notifyCount = DObjGetClientNotifyList(&notifyList);
    for (i = 0; i < notifyCount; i++) {
        if (!stricmp(notifyList[i].name, "noteTrackSoundA"))
            aliasList = weapInfo->noteTrackSound[0];
        else if (!stricmp(notifyList[i].name, "noteTrackSoundB"))
            aliasList = weapInfo->noteTrackSound[1];
        else if (!stricmp(notifyList[i].name, "noteTrackSoundC"))
            aliasList = weapInfo->noteTrackSound[2];
        else if (!stricmp(notifyList[i].name, "noteTrackSoundD"))
            aliasList = weapInfo->noteTrackSound[3];

        if (aliasList)
            CG_PlayClientSoundAlias(aliasList);
    }
}

void CG_WeaponRunXModelAnims(playerState_t *ps, weaponInfo_t *weapInfo)
{
    WeaponDef *weapDef;
    struct XAnimTree_s *pAnimTree;
    int weaponIndex;
    int i;
    qboolean bInAds;

    pAnimTree = DObjGetTree(weapInfo->viewModelDObj);
    bInAds = 0;
    weaponIndex = BG_GetViewmodelWeaponIndex(ps);
    weapDef = (WeaponDef *)BG_GetWeaponDef(weaponIndex);

    if (ps->weaponstate == 5 && ps->weaponTime - weapDef->adsReloadTransTime > 0) {
        bInAds = 0;
    } else if (ps->pm_flags & 0x40) {
        bInAds = 1;
    }
    if (ps->pm_flags & 0x10)
        bInAds = 0;
    if (weapDef->aimDownSight) {
        if (bInAds)
            CG_PlayADSAnim(0x15, pAnimTree);
        else
            CG_PlayADSAnim(0x16, pAnimTree);
    }

    if (ps->weapAnim == weapInfo->iPrevAnim)
        return;

    switch (ps->weapAnim & ~0x200) {
    case 0:
        for (i = 1; i < 0x15; i++) {
            if (!XAnimHasFinished(pAnimTree, i)) {
                weapInfo->iPrevAnim = -1;
                return;
            }
        }
        if (!ps->ammoclip[BG_ClipForWeapon(weaponIndex)])
            StartWeaponAnim(weaponIndex, pAnimTree, 2);
        else
            StartWeaponAnim(weaponIndex, pAnimTree, 1);
        break;
    case 2: StartWeaponAnim(weaponIndex, pAnimTree, 3); break;
    case 3: StartWeaponAnim(weaponIndex, pAnimTree, 5); break;
    case 4: StartWeaponAnim(weaponIndex, pAnimTree, 6); break;
    case 5: StartWeaponAnim(weaponIndex, pAnimTree, 18); break;
    case 6: StartWeaponAnim(weaponIndex, pAnimTree, 19); break;
    case 7: StartWeaponAnim(weaponIndex, pAnimTree, 20); break;
    case 8: StartWeaponAnim(weaponIndex, pAnimTree, 7); break;
    case 9: StartWeaponAnim(weaponIndex, pAnimTree, 13); break;
    case 10: StartWeaponAnim(weaponIndex, pAnimTree, 12); break;
    case 11: StartWeaponAnim(weaponIndex, pAnimTree, 8); break;
    case 12: StartWeaponAnim(weaponIndex, pAnimTree, 9); break;
    case 13: StartWeaponAnim(weaponIndex, pAnimTree, 10); break;
    case 14: StartWeaponAnim(weaponIndex, pAnimTree, 11); break;
    case 15: StartWeaponAnim(weaponIndex, pAnimTree, 15); break;
    case 16: StartWeaponAnim(weaponIndex, pAnimTree, 14); break;
    case 17: StartWeaponAnim(weaponIndex, pAnimTree, 17); break;
    case 18: StartWeaponAnim(weaponIndex, pAnimTree, 16); break;
    case 19: StartWeaponAnim(weaponIndex, pAnimTree, 4); break;
    default:
        StartWeaponAnim(weaponIndex, pAnimTree, 1);
        Com_Printf("CG_WeaponRunXModelAnims: Unknown weapon animation %i\n", ps->weapAnim & ~0x200);
        break;
    }

    weapInfo->iPrevAnim = ps->weapAnim;
}

int CG_WeaponDObjHandle(int weaponNum)
{
    return weaponNum + 0x800;
}

void CG_Weapons_SetToDefault(int weaponNum, DObjModel_s *dobjModels)
{
    WeaponDef *weapDef;
    char modelFile[64];

    CG_SetWeaponDefToDefaultWeapon(weaponNum);
    weapDef = (WeaponDef *)BG_GetWeaponDef(weaponNum);
    Com_Printf("WARNING: gun and/or hand model file for weapon [%s] could not be found, switching to default weapon.\n",
               weapDef->displayName);

    if (!weapDef->gunModel || !weapDef->gunModel[0] ||
        !weapDef->handModel || !weapDef->handModel[0])
        Com_Error(ERR_DROP, "\x15"
                     "CG_RegisterWeapon: No gun and/or hand model specified for default weapon!");

    sprintf(modelFile, "%s%s", "xmodel/", weapDef->handModel);
    dobjModels[0].model = CL_RegisterModel(modelFile);

    sprintf(modelFile, "%s%s", "xmodel/", weapDef->gunModel);
    dobjModels[1].model = CL_RegisterModel(modelFile);
}

void CG_RegisterWeapon(int weaponNum)
{
    WeaponDef *weapDef;
    weaponInfo_t *weapInfo;
    itemInfo_t *itemInfo;
    struct XAnim_s *pAnims;
    struct XAnimTree_s *pAnimTree;
    DObjModel_s dobjModels[2];
    char modelFile[64];
    int dobjHandle;
    int i;
    float animRate;

    if (!weaponNum)
        return;

    weapInfo = &cg_weaponsArray[weaponNum];
    weapDef = (WeaponDef *)BG_GetWeaponDef(weaponNum);
    if (weapInfo->registered)
        return;

    memset(weapInfo, 0, sizeof(*weapInfo));
    weapInfo->registered = 1;
    weapInfo->item = &bg_itemlist[weaponNum];
    itemInfo = &cg_items[weaponNum];

    CG_RegisterItemVisuals(weaponNum);
    weapInfo->iPrevAnim = -1;

    if (weapDef->gunModel[0]) {
        if (!weapDef->handModel || !weapDef->handModel[0])
            Com_Error(ERR_DROP, "\x15"
                         "CG_RegisterWeapon: No hand model specified for [%s]",
                      weapDef->displayName);

        dobjModels[0].boneName = 0;
        dobjModels[0].ignoreCollision = 0;
        dobjModels[1].boneName = "tag_weapon";
        dobjModels[1].ignoreCollision = 0;

        sprintf(modelFile, "%s%s", "xmodel/", weapDef->handModel);
        dobjModels[0].model = CL_RegisterModel(modelFile);

        sprintf(modelFile, "%s%s", "xmodel/", weapDef->gunModel);
        dobjModels[1].model = CL_RegisterModel(modelFile);

        if (XModelBad(dobjModels[0].model) || XModelBad(dobjModels[1].model))
            CG_Weapons_SetToDefault(weaponNum, dobjModels);

        if (!weapDef->XAnims[1] || !weapDef->XAnims[1][0])
            Com_Error(ERR_DROP, "\x15"
                         "CG_RegisterWeapon: No idle anim specified for [%s]",
                      weapDef->displayName);

        pAnims = XAnimCreateAnims("VIEWMODEL", 0x17, Hunk_AllocXAnimClient);
        XAnimBlend(pAnims, 0, "root", 1, 0x16, 0);

        for (i = 1; i < 0x17; i++) {
            if (weapDef->XAnims[i][0]) {
                XAnimPrecache(weapDef->XAnims[i], Hunk_AllocXAnimPrecache);
                XAnimCreate(pAnims, i, weapDef->XAnims[i]);
            } else {
                XAnimPrecache(weapDef->XAnims[1], Hunk_AllocXAnimPrecache);
                XAnimCreate(pAnims, i, weapDef->XAnims[1]);
            }
        }

        pAnimTree = (struct XAnimTree_s *)XAnimCreateTree(pAnims, Hunk_AllocXAnimClient);
        weapInfo->tree = pAnimTree;

        for (i = 0; i < 0x17; i++)
            weapInfo->viewModelAnimRates[i] = 1.0f;

        animRate = 0.0f;
        if (weapDef->holdFireTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 4) / (float)weapDef->holdFireTime;
        weapInfo->viewModelAnimRates[4] = animRate;
        animRate = 0.0f;
        if (weapDef->meleeTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 7) / (float)weapDef->meleeTime;
        weapInfo->viewModelAnimRates[7] = animRate;
        animRate = 0.0f;
        if (weapDef->reloadTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 8) / (float)weapDef->reloadTime;
        weapInfo->viewModelAnimRates[8] = animRate;
        animRate = 0.0f;
        if (weapDef->reloadEmptyTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 9) / (float)weapDef->reloadEmptyTime;
        weapInfo->viewModelAnimRates[9] = animRate;
        animRate = 0.0f;
        if (weapDef->reloadStartTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 10) / (float)weapDef->reloadStartTime;
        weapInfo->viewModelAnimRates[10] = animRate;
        animRate = 0.0f;
        if (weapDef->reloadTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 11) / (float)weapDef->reloadTime;
        weapInfo->viewModelAnimRates[11] = animRate;
        animRate = 0.0f;
        if (weapDef->raiseTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 12) / (float)weapDef->raiseTime;
        weapInfo->viewModelAnimRates[12] = animRate;
        animRate = 0.0f;
        if (weapDef->dropTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 13) / (float)weapDef->dropTime;
        weapInfo->viewModelAnimRates[13] = animRate;
        animRate = 0.0f;
        if (weapDef->altRaiseTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 14) / (float)weapDef->altRaiseTime;
        weapInfo->viewModelAnimRates[14] = animRate;
        animRate = 0.0f;
        if (weapDef->altDropTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 15) / (float)weapDef->altDropTime;
        weapInfo->viewModelAnimRates[15] = animRate;
        animRate = 0.0f;
        if (weapDef->quickRaiseTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 16) / (float)weapDef->quickRaiseTime;
        weapInfo->viewModelAnimRates[16] = animRate;
        animRate = 0.0f;
        if (weapDef->quickDropTime > 0)
            animRate = (float)XAnimGetLengthMsec(pAnims, 17) / (float)weapDef->quickDropTime;
        weapInfo->viewModelAnimRates[17] = animRate;

        if (weapDef->XAnims[21][0] && XAnimIsLooped(pAnims, 0x15))
            Com_Error(ERR_DROP, "\x15"
                         "CG_RegisterWeapon: ADS anim [%s] cannot be looping",
                      weapDef->XAnims[21]);

        if (weapDef->XAnims[22][0] && XAnimIsLooped(pAnims, 0x16))
            Com_Error(ERR_DROP, "\x15"
                         "CG_RegisterWeapon: ADS anim [%s] cannot be looping",
                      weapDef->XAnims[22]);

        dobjHandle = CG_WeaponDObjHandle(weaponNum);
        Com_ClientDObjCreate(dobjModels, 2, pAnimTree, dobjHandle);
        weapInfo->viewModelDObj = (DObj_s *)(Com_GetClientDObj(dobjHandle, 0));
        I_strncpyz(weapInfo->handModel, weapDef->handModel, sizeof(weapInfo->handModel));

        XAnimClearTreeGoalWeights(pAnimTree, 0, 0);
        XAnimSetGoalWeight(pAnimTree, 0, 1.0f, 0.0f, weapInfo->viewModelAnimRates[0], 0, 1, 0);
        XAnimSetGoalWeight(pAnimTree, 1, 1.0f, 0.0f, weapInfo->viewModelAnimRates[1], 0, 1, 0);

        if (weapDef->XAnims[22][0]) {
            XAnimSetGoalWeight(pAnimTree, 0x16, 1.0f, 0.0f, 0.0f, 0, 1, 0);
            XAnimSetTime(pAnimTree, 0x16, 1.0f);
        }

        DObjUpdateClientInfo(weapInfo->viewModelDObj, 0.05f);
    }

    if (weapDef->worldModel[0])
        weapInfo->worldSurfModel = CL_RegisterModel(weapDef->worldModel);

    if (weapDef->worldModel[0] && !weapInfo->worldSurfModel)
        Com_Printf("WARNING: Weapon %s could not load world model\n", weapDef->worldModel);

    if (weapDef->reticleCenter[0])
        weapInfo->hReticleCenter = (Material *)CL_RegisterMaterialNoMip(weapDef->reticleCenter, 7);

    if (weapDef->reticleSide[0])
        weapInfo->hReticleSide = (Material *)CL_RegisterMaterialNoMip(weapDef->reticleSide, 7);

    if (weapDef->adsOverlayShader[0])
        weapInfo->hADSOverlay = (Material *)CL_RegisterMaterialNoMip(weapDef->adsOverlayShader, 7);

    if (weapDef->viewFlashEffect[0])
        weapInfo->viewFlashEffect = (struct EffectTemplate *)FX_RegisterEffect(weapDef->viewFlashEffect);

    if (weapDef->worldFlashEffect[0])
        weapInfo->worldFlashEffect = (struct EffectTemplate *)FX_RegisterEffect(weapDef->worldFlashEffect);

    weapInfo->missileSound = Com_FindSoundAlias(weapDef->projectileSound);
    weapInfo->pullbackSound = Com_FindSoundAlias(weapDef->pullbackSound);
    weapInfo->flashSound = Com_FindSoundAlias(weapDef->fireSound);
    weapInfo->flashSoundPlayer = Com_FindSoundAlias(weapDef->fireSoundPlayer);
    weapInfo->lastShotSound = Com_FindSoundAlias(weapDef->lastShotSound);
    weapInfo->lastShotSoundPlayer = Com_FindSoundAlias(weapDef->lastShotSoundPlayer);
    weapInfo->meleeSwipeSound = Com_FindSoundAlias(weapDef->meleeSwipeSound);
    weapInfo->rechamberSound = Com_FindSoundAlias(weapDef->rechamberSound);
    weapInfo->rechamberSoundPlayer = Com_FindSoundAlias(weapDef->rechamberSoundPlayer);
    weapInfo->reloadSound = Com_FindSoundAlias(weapDef->reloadSound);
    weapInfo->reloadSoundPlayer = Com_FindSoundAlias(weapDef->reloadSoundPlayer);
    weapInfo->reloadEmptySound = Com_FindSoundAlias(weapDef->reloadEmptySound);
    weapInfo->reloadEmptySoundPlayer = Com_FindSoundAlias(weapDef->reloadEmptySoundPlayer);
    weapInfo->reloadStartSound = Com_FindSoundAlias(weapDef->reloadStartSound);
    weapInfo->reloadStartSoundPlayer = Com_FindSoundAlias(weapDef->reloadStartSoundPlayer);
    weapInfo->reloadEndSound = Com_FindSoundAlias(weapDef->reloadEndSound);
    weapInfo->reloadEndSoundPlayer = Com_FindSoundAlias(weapDef->reloadEndSoundPlayer);
    weapInfo->raiseSound = Com_FindSoundAlias(weapDef->raiseSound);
    if (!weapInfo->raiseSound)
        weapInfo->raiseSound = Com_FindSoundAlias("weap_raise");
    weapInfo->altSwitchSound = Com_FindSoundAlias(weapDef->altSwitchSound);
    weapInfo->putawaySound = Com_FindSoundAlias(weapDef->putawaySound);
    if (!weapInfo->putawaySound)
        weapInfo->putawaySound = Com_FindSoundAlias("weap_putaway");
    weapInfo->noteTrackSound[0] = Com_FindSoundAlias(weapDef->noteTrackSoundA);
    weapInfo->noteTrackSound[1] = Com_FindSoundAlias(weapDef->noteTrackSoundB);
    weapInfo->noteTrackSound[2] = Com_FindSoundAlias(weapDef->noteTrackSoundC);
    weapInfo->noteTrackSound[3] = Com_FindSoundAlias(weapDef->noteTrackSoundD);

    if (!itemInfo->pickupSound)
        itemInfo->pickupSound = Com_FindSoundAlias("weap_pickup");

    itemInfo->ammoPickupSound = Com_FindSoundAlias(weapDef->ammoPickupSound);
    if (!itemInfo->ammoPickupSound)
        itemInfo->ammoPickupSound = Com_FindSoundAlias("weap_ammo_pickup");

    if (weapDef->shellEjectEffect[0])
        weapInfo->shellEjectEffect = (struct EffectTemplate *)FX_RegisterEffect(weapDef->shellEjectEffect);

    if (weapDef->lastShotEjectEffect[0])
        weapInfo->lastShotEjectEffect = (struct EffectTemplate *)FX_RegisterEffect(weapDef->lastShotEjectEffect);
    else
        weapInfo->lastShotEjectEffect = weapInfo->shellEjectEffect;

    if (weapDef->projectileModel[0]) {
        weapInfo->missileSurfModel = CL_RegisterModel(weapDef->projectileModel);
        if (!weapInfo->missileSurfModel)
            Com_Error(ERR_DROP, "\x15Weapon %s does not specify a valid projectile model (%s)\n", weapDef->szInternalName, weapDef->worldModel);
    }

    if (weapDef->projExplosionEffect[0])
        weapInfo->projExplosionEffect = (struct EffectTemplate *)FX_RegisterEffect(weapDef->projExplosionEffect);

    weapInfo->projExplosionSound = Com_FindSoundAlias(weapDef->projExplosionSound);

    if (weapDef->projTrailEffect[0])
        weapInfo->projTrailEffect = (struct EffectTemplate *)FX_RegisterEffect(weapDef->projTrailEffect);

    weapInfo->missileDlight = (float)weapDef->projectileDLight;

    if (weapDef->hudIcon[0]) {
        weapInfo->hHudIcon = (Material *)CL_RegisterMaterial(weapDef->hudIcon, 7);
        cgs->media.hintMaterials[weaponNum + 4] = weapInfo->hHudIcon;
    } else {
        cgs->media.hintMaterials[weaponNum + 4] = cgs->media.hintMaterials[2];
    }

    if (weapDef->modeIcon[0])
        weapInfo->hModeIcon = (Material *)CL_RegisterMaterial(weapDef->modeIcon, 7);

    weapInfo->translatedDisplayName = SEH_StringEd_GetString(weapDef->displayName);
    if (!weapInfo->translatedDisplayName) {
        if (loc_warnings->current.boolean) {
            if (loc_warningsAsErrors->current.boolean)
                Com_Error(ERR_LOCALIZATION, "Weapon %s: Could not translate display name \"%s\"", weapDef->szInternalName, weapDef->displayName);
            else
                Com_Printf("^3WARNING: Weapon %s: Could not translate display name \"%s\"\n", weapDef->szInternalName, weapDef->displayName);
        }
        weapInfo->translatedDisplayName = weapDef->displayName;
    }

    weapInfo->translatedModename = SEH_StringEd_GetString(weapDef->modeName);
    if (!weapInfo->translatedModename) {
        if (loc_warnings->current.boolean) {
            if (loc_warningsAsErrors->current.boolean)
                Com_Error(ERR_LOCALIZATION, "Weapon %s: Could not translate mode name \"%s\"", weapDef->szInternalName, weapDef->modeName);
            else
                Com_Printf("^3WARNING: Weapon %s: Could not translate mode name \"%s\"\n", weapDef->szInternalName, weapDef->modeName);
        }
        weapInfo->translatedModename = weapDef->modeName;
    }

    weapInfo->translatedAIOverlayDescription = SEH_StringEd_GetString(weapDef->overlayName);
    if (!weapInfo->translatedAIOverlayDescription) {
        if (loc_warnings->current.boolean) {
            if (loc_warningsAsErrors->current.boolean)
                Com_Error(ERR_LOCALIZATION, "Weapon %s: Could not translate AI overlay description \"%s\"", weapDef->szInternalName, weapDef->overlayName);
            else
                Com_Printf("^3WARNING: Weapon %s: Could not translate AI overlay description \"%s\"\n", weapDef->szInternalName, weapDef->overlayName);
        }
        weapInfo->translatedAIOverlayDescription = weapDef->overlayName;
    }
}

static void ChangeViewmodelDobj(int weaponIdx, const char *handModel)
{
    weaponInfo_t *weapInfo;
    WeaponDef *weapDef;
    struct XAnimTree_s *pAnimTree;
    DObjModel_s dobjModels[2];
    int dobjHandle;
    char modelFile[64];

    if (!weaponIdx)
        return;

    weapDef = (WeaponDef *)BG_GetWeaponDef(weaponIdx);
    weapInfo = &cg_weaponsArray[weaponIdx];
    if (!weapInfo->viewModelDObj)
        return;

    if (!weapDef->gunModel[0])
        return;

    pAnimTree = DObjGetTree(weapInfo->viewModelDObj);
    dobjHandle = CG_WeaponDObjHandle(weaponIdx);
    Com_SafeClientDObjFree(dobjHandle);

    dobjModels[0].boneName = 0;
    dobjModels[0].ignoreCollision = 0;
    dobjModels[1].boneName = "tag_weapon";
    dobjModels[1].ignoreCollision = 0;
    dobjModels[0].model = CL_RegisterModel(handModel);

    sprintf(modelFile, "%s%s", "xmodel/", weapDef->gunModel);
    dobjModels[1].model = CL_RegisterModel(modelFile);

    if (XModelBad(dobjModels[0].model) || XModelBad(dobjModels[1].model))
        CG_Weapons_SetToDefault(weaponIdx, dobjModels);

    Com_ClientDObjCreate(dobjModels, 2, pAnimTree, dobjHandle);
    weapInfo->viewModelDObj = (DObj_s *)(Com_GetClientDObj(dobjHandle, 0));
    I_strncpyz(weapInfo->handModel, handModel, 0x40);
    DObjUpdateClientInfo(weapInfo->viewModelDObj, 0.05f);
}

void CG_UpdateHandViewmodels(const char *handModel)
{
    int weaponIdx;

    for (weaponIdx = 1; weaponIdx <= BG_GetNumWeapons(); weaponIdx++) {
        if (strcmp(cg_weaponsArray[weaponIdx].handModel, handModel))
            ChangeViewmodelDobj(weaponIdx, handModel);
    }
}

void CG_SaveViewModelAnimTrees(SaveGame *save)
{
    MemoryFile *memFile;
    int numWeapons;
    int i;

    numWeapons = BG_GetNumWeapons();
    SaveMemory_SaveWrite(&numWeapons, sizeof(numWeapons), save);
    memFile = SaveMemory_GetMemoryFile(save);

    for (i = 1; i <= numWeapons; i++) {
        if (!cg_weaponsArray[i].hasAnimTree)
            continue;
        if (!cg_weaponsArray[i].viewModelDObj)
            Com_Error(ERR_DROP, "\x15"
                         "CG_SaveViewModelAnimTrees: viewmodel has no dobj\n");
        XAnimSaveAnimTree(DObjGetTree(cg_weaponsArray[i].viewModelDObj), memFile);
    }
}

void CG_LoadViewModelAnimTrees(SaveGame *save)
{
    struct XAnimTree_s *animTree;
    MemoryFile *memFile;
    int numWeapons;
    int i;

    SaveMemory_LoadRead(&numWeapons, sizeof(numWeapons), save);
    memFile = SaveMemory_GetMemoryFile(save);

    for (i = 1; i <= numWeapons; i++) {
        if (!cg_weaponsArray[i].hasAnimTree)
            continue;
        CG_RegisterWeapon(i);
        if (!cg_weaponsArray[i].viewModelDObj)
            Com_Error(ERR_DROP, "\x15"
                         "CG_LoadViewModelAnimTrees: viewmodel '%s' has no dobj",
                      BG_GetWeaponDef(i)->szInternalName);
        animTree = DObjGetTree(cg_weaponsArray[i].viewModelDObj);
        XAnimClearTree(animTree);
        XAnimLoadAnimTree(animTree, memFile);
    }
}

void CG_SaveWeaponInfo(SaveGame *save)
{
    int numWeapons;
    int i;

    numWeapons = BG_GetNumWeapons();
    SaveMemory_SaveWrite(&numWeapons, sizeof(numWeapons), save);

    for (i = 1; i <= numWeapons; i++) {
        if (cg_weaponsArray[i].viewModelDObj && DObjGetTree(cg_weaponsArray[i].viewModelDObj))
            cg_weaponsArray[i].hasAnimTree = 1;
        else
            cg_weaponsArray[i].hasAnimTree = 0;
        SaveMemory_SaveWrite(&cg_weaponsArray[i].hasAnimTree, sizeof(cg_weaponsArray[i].hasAnimTree), save);
        SaveMemory_SaveWrite(&cg_weaponsArray[i].iPrevAnim, sizeof(cg_weaponsArray[i].iPrevAnim), save);
    }

    SaveMemory_SaveWrite(&cg->weaponSelect, sizeof(cg->weaponSelect), save);
    SaveMemory_SaveWrite(&cg->weaponSelectTime, sizeof(cg->weaponSelectTime), save);
    SaveMemory_SaveWrite(&cg->equippedOffHand, sizeof(cg->equippedOffHand), save);
    SaveMemory_SaveWrite(cg->viewDamage, sizeof(cg->viewDamage), save);
    SaveMemory_SaveWrite(cg->cameraShake, sizeof(cg->cameraShake), save);
    SaveMemory_SaveWrite(&cg->holdBreathTime, sizeof(cg->holdBreathTime), save);
    SaveMemory_SaveWrite(&cg->holdBreathInTime, sizeof(cg->holdBreathInTime), save);
    SaveMemory_SaveWrite(&cg->holdBreathDelay, sizeof(cg->holdBreathDelay), save);
    SaveMemory_SaveWrite(&cg->holdBreathFrac, sizeof(cg->holdBreathFrac), save);
}

void CG_LoadWeaponInfo(SaveGame *save)
{
    int numWeapons;
    int i;

    SaveMemory_LoadRead(&numWeapons, sizeof(numWeapons), save);

    for (i = 1; i <= numWeapons; i++) {
        SaveMemory_LoadRead(&cg_weaponsArray[i].hasAnimTree, sizeof(cg_weaponsArray[i].hasAnimTree), save);
        SaveMemory_LoadRead(&cg_weaponsArray[i].iPrevAnim, sizeof(cg_weaponsArray[i].iPrevAnim), save);
    }

    SaveMemory_LoadRead(&cg->weaponSelect, sizeof(cg->weaponSelect), save);
    SaveMemory_LoadRead(&cg->weaponSelectTime, sizeof(cg->weaponSelectTime), save);
    SaveMemory_LoadRead(&cg->equippedOffHand, sizeof(cg->equippedOffHand), save);
    SaveMemory_LoadRead(cg->viewDamage, sizeof(cg->viewDamage), save);
    SaveMemory_LoadRead(cg->cameraShake, sizeof(cg->cameraShake), save);
    SaveMemory_LoadRead(&cg->holdBreathTime, sizeof(cg->holdBreathTime), save);
    SaveMemory_LoadRead(&cg->holdBreathInTime, sizeof(cg->holdBreathInTime), save);
    SaveMemory_LoadRead(&cg->holdBreathDelay, sizeof(cg->holdBreathDelay), save);
    SaveMemory_LoadRead(&cg->holdBreathFrac, sizeof(cg->holdBreathFrac), save);
}

void CG_RegisterItemVisuals(int itemNum)
{
    itemInfo_t *itemInfo;
    gitem_t *item;
    int i;

    itemInfo = &cg_items[itemNum];
    if (itemInfo->registered)
        return;

    item = &bg_itemlist[itemNum];
    itemInfo->registered = 0;

    for (i = 0; i < 2; i++) {
        if (item->world_model[i] && item->world_model[i][0]) {
            itemInfo->models[i] = CL_RegisterModel(item->world_model[i]);
        }
    }

    itemInfo->icons[0] = CL_RegisterMaterial(item->icon, 7);

    if (item->pickup_sound)
        itemInfo->pickupSound = Com_FindSoundAlias(item->pickup_sound);

    itemInfo->ammoPickupSound = itemInfo->pickupSound;

    if (item->giType == IT_WEAPON)
        CG_RegisterWeapon(item->giTag);

    itemInfo->registered = 1;
}

void CG_RegisterItems(void)
{
    char items[0x104];

    strcpy(items, CL_GetConfigString(7));

    for (int i = 1; i < bg_numItems; i++) {
        int digit = (signed char)items[(unsigned int)i >> 2];

        if (digit <= '9')
            digit -= '0';
        else
            digit -= 'W';

        if (digit & (1 << (i & 3)))
            CG_RegisterItemVisuals(i);
    }
}

// com_math.h
void CalculateWeaponPosition_BobOffset(void)
{
    WeaponDef *weapDef;
    float cycle;
    float speed;
    float scale;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));
    cycle = cg_bobWeaponLag->current.decimal * 3.14159274f + cg->fBobCycle + 6.28318548f;
    speed = cg->xyspeed * cg_bobWeaponAmplitude->current.decimal;

    cg->vAngOfs[0] = -CG_GetVerticalBobFactor(cycle, speed, cg_bobWeaponMax->current.decimal);
    cg->vAngOfs[1] = -CG_GetHorizontalBobFactor(cycle, speed, cg_bobWeaponMax->current.decimal);
    cycle -= 0.471238941f;
    speed *= cg_bobWeaponRollAmplitude->current.decimal;
    cg->vAngOfs[2] = I_fmin(CG_GetHorizontalBobFactor(cycle, speed, cg_bobWeaponMax->current.decimal), 0.0f);

    if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f)
    {
        scale = 1.0f - (1.0f - weapDef->adsBobFactor) * cg->predictedPlayerState.fWeaponPosFrac;
        cg->vAngOfs[0] *= scale;
        cg->vAngOfs[1] *= scale;
        cg->vAngOfs[2] *= scale;
    }
}

// Turns the gun offset by the bob angles.
// Original name unknown.
void CG_OffsetGunByBobAngles(float *origin)
{
    vec3_t vOffset;
    vec3_t axis[3];

    VectorCopy(origin, vOffset);
    AngleVectors(cg->vAngOfs, axis[0], axis[1], axis[2]);
    VectorScale(axis[0], vOffset[0], origin);
    VectorMA(origin, -vOffset[1], axis[1], origin);
    VectorMA(origin, vOffset[2], axis[2], origin);
}

void CalculateWeaponPosition_BobAngles(float *angles)
{
    WeaponDef *weapDef;
    vec3_t vAng;
    float frac;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));
    if (weapDef->adsOverlayReticle)
    {
        frac = 1.0f - cg->predictedPlayerState.fWeaponPosFrac;
        vAng[0] = cg->vAngOfs[0] * frac;
        vAng[1] = cg->vAngOfs[1] * frac;
        vAng[2] = cg->vAngOfs[2] * frac;
        angles[0] = vAng[0] + angles[0];
        angles[1] = vAng[1] + angles[1];
        angles[2] = vAng[2] + angles[2];
    }
    else
    {
        angles[0] = cg->vAngOfs[0] + angles[0];
        angles[1] = cg->vAngOfs[1] + angles[1];
        angles[2] = cg->vAngOfs[2] + angles[2];
    }
}

// This function is built with consistent float precision.
#pragma optimize("p", on)
void CalculateWeaponPosition_Sway(void)
{
    WeaponDef *weapDef;
    vec3_t deltaAngles;
    vec3_t deltaOffset;
    float swayMaxAngle;
    float swayLerpSpeed;
    float swayPitchScale;
    float swayYawScale;
    float swayHorizScale;
    float swayVertScale;
    float fWeaponPosFrac;
    float ssScale;
    float ssSwayScale;
    float dt;
    int ssDT;

    if (cg_paused->current.integer)
        return;
    if (!cg->frametime)
        return;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));
    dt = cg->frametime * 0.001f;
    ssDT = cg->shellshock.startTime + cg->shellshock.duration - cg->time;

    if (ssDT > 0)
    {
        ssScale = 1.0f;
        if (ssDT < cg->shellshock.parms->view.fadeTime)
            ssScale = (float)ssDT / (float)cg->shellshock.parms->view.fadeTime;

        ssScale = (3.0f - ssScale * 2.0f) * ssScale * ssScale;
    }
    else
    {
        ssScale = 0.0f;
    }
    ssSwayScale = (weapDef->swayShellShockScale - 1.0f) * ssScale + 1.0f;

    if (weapDef->aimDownSight)
    {
        if (cg->predictedPlayerState.fWeaponPosFrac > 0.0f && weapDef->adsOverlayReticle)
            return;

        swayMaxAngle = (weapDef->adsSwayMaxAngle - weapDef->swayMaxAngle) * cg->predictedPlayerState.fWeaponPosFrac + weapDef->swayMaxAngle;
        swayLerpSpeed = (weapDef->adsSwayLerpSpeed - weapDef->swayLerpSpeed) * cg->predictedPlayerState.fWeaponPosFrac + weapDef->swayLerpSpeed;
        swayPitchScale = (weapDef->adsSwayPitchScale - weapDef->swayPitchScale) * cg->predictedPlayerState.fWeaponPosFrac + weapDef->swayPitchScale;
        swayYawScale = (weapDef->adsSwayYawScale - weapDef->swayYawScale) * cg->predictedPlayerState.fWeaponPosFrac + weapDef->swayYawScale;
        swayHorizScale = (weapDef->adsSwayHorizScale - weapDef->swayHorizScale) * cg->predictedPlayerState.fWeaponPosFrac + weapDef->swayHorizScale;
        swayVertScale = (weapDef->adsSwayVertScale - weapDef->swayVertScale) * cg->predictedPlayerState.fWeaponPosFrac + weapDef->swayVertScale;
    }
    else
    {
        swayMaxAngle = weapDef->swayMaxAngle;
        swayLerpSpeed = weapDef->swayLerpSpeed;
        swayPitchScale = weapDef->swayPitchScale;
        swayYawScale = weapDef->swayYawScale;
        swayHorizScale = weapDef->swayHorizScale;
        swayVertScale = weapDef->swayVertScale;
    }

    swayPitchScale *= ssSwayScale;
    swayYawScale *= ssSwayScale;
    swayHorizScale *= ssSwayScale;
    swayVertScale *= ssSwayScale;

    deltaAngles[0] = AngleSubtract(cg->refdefViewAngles[0], cg->swayViewAngles[0]);
    deltaAngles[1] = AngleSubtract(cg->refdefViewAngles[1], cg->swayViewAngles[1]);
    VectorScale(deltaAngles, 1.0f / (dt * 60.0f), deltaAngles);

    deltaAngles[0] = I_fclamp(deltaAngles[0], -swayMaxAngle, swayMaxAngle);
    deltaAngles[1] = I_fclamp(deltaAngles[1], -swayMaxAngle, swayMaxAngle);

    deltaOffset[1] = deltaAngles[1] * swayHorizScale;
    deltaOffset[2] = deltaAngles[0] * swayVertScale;

    cg->swayOffset[1] = DiffTrack(deltaOffset[1], cg->swayOffset[1], swayLerpSpeed, dt);
    cg->swayOffset[2] = DiffTrack(deltaOffset[2], cg->swayOffset[2], swayLerpSpeed, dt);

    deltaAngles[0] = (deltaAngles[0] * swayPitchScale);
    deltaAngles[1] = deltaAngles[1] * swayYawScale;

    cg->swayAngles[0] = DiffTrackAngle(deltaAngles[0], cg->swayAngles[0], swayLerpSpeed, dt);
    cg->swayAngles[1] = DiffTrackAngle(deltaAngles[1], cg->swayAngles[1], swayLerpSpeed, dt);

    VectorCopy(cg->refdefViewAngles, cg->swayViewAngles);
}
#pragma optimize("p", off)

void CalculateWeaponPosition_SwayMovement(float *origin)
{
    origin[1] = origin[1] - cg->swayOffset[1];
    origin[2] = cg->swayOffset[2] + origin[2];
}

void CalculateWeaponPosition_SwayAngles(float *angles)
{
    angles[0] = AngleSubtract(angles[0], cg->swayAngles[0]);
    angles[1] = AngleSubtract(angles[1], cg->swayAngles[1]);
}

void CalculateWeaponPosition_IdleAngles(float *angles)
{
    WeaponDef *weapDef;
    float fTargScale;
    float fTargFactor;
    float idleSpeed;
    float s;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));

    if (weapDef->aimDownSight)
    {
        fTargScale = weapDef->hipIdleAmount + cg->predictedPlayerState.fWeaponPosFrac * (weapDef->adsIdleAmount - weapDef->hipIdleAmount);
        idleSpeed = weapDef->hipIdleSpeed + cg->predictedPlayerState.fWeaponPosFrac * (weapDef->adsIdleSpeed - weapDef->hipIdleSpeed);
    }
    else if (weapDef->hipIdleAmount != 0.0f)
    {
        fTargScale = weapDef->hipIdleAmount;
        idleSpeed = weapDef->hipIdleSpeed;
    }
    else
    {
        fTargScale = 80.0f;
        idleSpeed = 1.0f;
    }

    if (cg->predictedPlayerEntity.nextState.eFlags & 8)
        fTargFactor = weapDef->idleProneFactor;
    else if (cg->predictedPlayerEntity.nextState.eFlags & 4)
        fTargFactor = weapDef->idleCrouchFactor;
    else
        fTargFactor = 1.0f;

    if ((!weapDef->adsOverlayReticle || cg->predictedPlayerState.fWeaponPosFrac == 0.0f)
        && fTargFactor != cg->playerEntity.fLastIdleFactor)
    {
        if (fTargFactor > cg->playerEntity.fLastIdleFactor)
        {
            cg->playerEntity.fLastIdleFactor += (float)cg->frametime * 0.0005f;
            if (cg->playerEntity.fLastIdleFactor > fTargFactor)
                cg->playerEntity.fLastIdleFactor = fTargFactor;
        }
        else
        {
            cg->playerEntity.fLastIdleFactor -= (float)cg->frametime * 0.0005f;
            if (cg->playerEntity.fLastIdleFactor < fTargFactor)
                cg->playerEntity.fLastIdleFactor = fTargFactor;
        }
    }

    fTargScale = fTargScale * cg->playerEntity.fLastIdleFactor;
    if (weapDef->adsOverlayReticle)
        fTargScale = (1.0f - cg->predictedPlayerState.fWeaponPosFrac) * fTargScale;

    cg->weapIdleTime += (int)(cg->frametime * idleSpeed);
    s = sin(cg->weapIdleTime * 0.0005f);
    angles[2] += fTargScale * s * 0.01f;
    s = sin(cg->weapIdleTime * 0.0007f);
    angles[1] += fTargScale * s * 0.01f;
    s = sin(cg->weapIdleTime * 0.001f);
    angles[0] += fTargScale * s * 0.01f;
}

void CalculateWeaponPosition_BasePosition_movement(float *origin)
{
    WeaponDef *weapDef;
    float minSpeed;
    float frac;
    float moveRate;
    float delta;
    float frameTime;
    vec3_t targetPos;
    int i;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));

    if (cg->predictedPlayerEntity.nextState.eFlags & 8)
        minSpeed = cg_gun_move_minspeed->current.decimal + weapDef->proneMoveMinSpeed;
    else if (cg->predictedPlayerEntity.nextState.eFlags & 4)
        minSpeed = cg_gun_move_minspeed->current.decimal + weapDef->duckedMoveMinSpeed;
    else
        minSpeed = cg_gun_move_minspeed->current.decimal + weapDef->standMoveMinSpeed;

    minSpeed = I_fmax(0.0f, minSpeed);

    if (cg->xyspeed > minSpeed && (float)cg->predictedPlayerState.speed > minSpeed
        && cg->predictedPlayerState.weaponstate != 5)
    {
        frac = (cg->xyspeed - minSpeed) / ((float)cg->predictedPlayerState.speed - minSpeed);
        frac = I_fmin(1.0f, frac);

        if (cg->predictedPlayerEntity.nextState.eFlags & 8)
        {
            targetPos[0] = frac * weapDef->proneMoveF;
            targetPos[1] = frac * weapDef->proneMoveR;
            targetPos[2] = frac * weapDef->proneMoveU;
        }
        else if (cg->predictedPlayerEntity.nextState.eFlags & 4)
        {
            targetPos[0] = frac * weapDef->duckedMoveF;
            targetPos[1] = frac * weapDef->duckedMoveR;
            targetPos[2] = frac * weapDef->duckedMoveU;
        }
        else
        {
            targetPos[0] = frac * weapDef->standMoveF;
            targetPos[1] = frac * weapDef->standMoveR;
            targetPos[2] = frac * weapDef->standMoveU;
        }

        targetPos[0] = cg_gun_move_f->current.decimal * frac + targetPos[0];
        targetPos[1] = cg_gun_move_r->current.decimal * frac + targetPos[1];
        targetPos[2] = cg_gun_move_u->current.decimal * frac + targetPos[2];
    }

    else
    {
        targetPos[0] = 0.0f;
        targetPos[1] = 0.0f;
        targetPos[2] = 0.0f;
    }

    if (cg->predictedPlayerState.viewHeightTarget == 40)
    {
        targetPos[0] = targetPos[0] + weapDef->duckedOfsF;
        targetPos[1] = targetPos[1] + weapDef->duckedOfsR;
        targetPos[2] = targetPos[2] + weapDef->duckedOfsU;
        targetPos[0] = targetPos[0] + cg_gun_ofs_f->current.decimal;
        targetPos[1] = targetPos[1] + cg_gun_ofs_r->current.decimal;
        targetPos[2] = targetPos[2] + cg_gun_ofs_u->current.decimal;
    }
    else if (cg->predictedPlayerState.viewHeightTarget == 11)
    {
        targetPos[0] = targetPos[0] + weapDef->proneOfsF;
        targetPos[1] = targetPos[1] + weapDef->proneOfsR;
        targetPos[2] = targetPos[2] + weapDef->proneOfsU;
        targetPos[0] = targetPos[0] + cg_gun_ofs_f->current.decimal;
        targetPos[1] = targetPos[1] + cg_gun_ofs_r->current.decimal;
        targetPos[2] = targetPos[2] + cg_gun_ofs_u->current.decimal;
    }
    i = 0;
    do
    {
        if (cg->playerEntity.vLastMoveOrg[i] != targetPos[i])
        {
            if (cg->predictedPlayerState.viewHeightCurrent == 11.0f)
            {
                frameTime = (float)cg->frametime;
                moveRate = cg_gun_move_rate->current.decimal + weapDef->posProneMoveRate;
            }
            else
            {
                frameTime = (float)cg->frametime;
                moveRate = cg_gun_move_rate->current.decimal + weapDef->posMoveRate;
            }

            delta = (targetPos[i] - cg->playerEntity.vLastMoveOrg[i]) * moveRate * frameTime * 0.001f;

            if (cg->playerEntity.vLastMoveOrg[i] < targetPos[i])
            {
                if (delta < frameTime * (0.001f * 0.1f))
                    delta = frameTime * (0.001f * 0.1f);
                cg->playerEntity.vLastMoveOrg[i] = cg->playerEntity.vLastMoveOrg[i] + delta;
                if (cg->playerEntity.vLastMoveOrg[i] > targetPos[i])
                    cg->playerEntity.vLastMoveOrg[i] = targetPos[i];
            }
            else
            {
                if (delta > frameTime * (0.001f * -0.1f))
                    delta = frameTime * (0.001f * -0.1f);
                cg->playerEntity.vLastMoveOrg[i] = cg->playerEntity.vLastMoveOrg[i] + delta;
                if (cg->playerEntity.vLastMoveOrg[i] < targetPos[i])
                    cg->playerEntity.vLastMoveOrg[i] = targetPos[i];
            }
        }
    } while (++i < 3);

    if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f)
    {
        if (cg->predictedPlayerState.fWeaponPosFrac < 0.5f)
        {
            delta = 1.0f - (cg->predictedPlayerState.fWeaponPosFrac + cg->predictedPlayerState.fWeaponPosFrac);
            origin[0] = cg->playerEntity.vLastMoveOrg[0] * delta + origin[0];
            origin[1] = cg->playerEntity.vLastMoveOrg[1] * delta + origin[1];
            origin[2] = cg->playerEntity.vLastMoveOrg[2] * delta + origin[2];
        }
    }
    else
    {
        origin[0] = cg->playerEntity.vLastMoveOrg[0] + origin[0];
        origin[1] = cg->playerEntity.vLastMoveOrg[1] + origin[1];
        origin[2] = cg->playerEntity.vLastMoveOrg[2] + origin[2];
    }
}

void CalculateWeaponPosition_BasePosition_angles(float *angles)
{
    WeaponDef *weapDef;
    float minSpeed;
    float frac;
    float delta;
    float frameTime;
    vec3_t targetAng;
    int i;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));

    if (cg->predictedPlayerEntity.nextState.eFlags & 8)
        minSpeed = cg_gun_rot_minspeed->current.decimal + weapDef->proneRotMinSpeed;
    else if (cg->predictedPlayerEntity.nextState.eFlags & 4)
        minSpeed = cg_gun_rot_minspeed->current.decimal + weapDef->duckedRotMinSpeed;
    else
        minSpeed = cg_gun_rot_minspeed->current.decimal + weapDef->standRotMinSpeed;

    if (cg->xyspeed > minSpeed && cg->predictedPlayerState.weaponstate != 5)
    {
        frac = (cg->xyspeed - minSpeed) / ((float)cg->predictedPlayerState.speed - minSpeed);
        frac = I_fmax(0.0f, frac);
        frac = I_fmin(1.0f, frac);

        if (cg->predictedPlayerEntity.nextState.eFlags & 8)
        {
            targetAng[0] = frac * weapDef->proneRotP;
            targetAng[1] = frac * weapDef->proneRotY;
            targetAng[2] = frac * weapDef->proneRotR;
        }
        else if (cg->predictedPlayerEntity.nextState.eFlags & 4)
        {
            targetAng[0] = frac * weapDef->duckedRotP;
            targetAng[1] = frac * weapDef->duckedRotY;
            targetAng[2] = frac * weapDef->duckedRotR;
        }
        else
        {
            targetAng[0] = frac * weapDef->standRotP;
            targetAng[1] = frac * weapDef->standRotY;
            targetAng[2] = frac * weapDef->standRotR;
        }

        targetAng[0] = cg_gun_rot_p->current.decimal * frac + targetAng[0];
        targetAng[1] = cg_gun_rot_y->current.decimal * frac + targetAng[1];
        targetAng[2] = cg_gun_rot_r->current.decimal * frac + targetAng[2];
    }
    else
    {
        targetAng[0] = 0.0f;
        targetAng[1] = 0.0f;
        targetAng[2] = 0.0f;
    }

    if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f)
    {
        delta = 1.0f - cg->predictedPlayerState.fWeaponPosFrac;
        targetAng[0] = targetAng[0] * delta;
        targetAng[1] = targetAng[1] * delta;
        targetAng[2] = targetAng[2] * delta;
    }

    i = 0;
    do
    {
        if (cg->playerEntity.vLastMoveAng[i] != targetAng[i])
        {
            if (cg->predictedPlayerState.viewHeightCurrent == 11.0f)
            {
                frameTime = (float)cg->frametime;
                delta = (targetAng[i] - cg->playerEntity.vLastMoveAng[i]) * (cg_gun_rot_rate->current.decimal + weapDef->posProneRotRate) * frameTime * 0.001f;
            }
            else
            {
                frameTime = (float)cg->frametime;
                delta = (targetAng[i] - cg->playerEntity.vLastMoveAng[i]) * (cg_gun_rot_rate->current.decimal + weapDef->posRotRate) * frameTime * 0.001f;
            }

            if (cg->playerEntity.vLastMoveAng[i] < targetAng[i])
            {
                if (delta < frameTime * (0.001f * 0.1f))
                    delta = frameTime * (0.001f * 0.1f);
                cg->playerEntity.vLastMoveAng[i] = cg->playerEntity.vLastMoveAng[i] + delta;
                if (cg->playerEntity.vLastMoveAng[i] > targetAng[i])
                    cg->playerEntity.vLastMoveAng[i] = targetAng[i];
            }
            else
            {
                if (delta > frameTime * (0.001f * -0.1f))
                    delta = frameTime * (0.001f * -0.1f);
                cg->playerEntity.vLastMoveAng[i] = cg->playerEntity.vLastMoveAng[i] + delta;
                if (cg->playerEntity.vLastMoveAng[i] < targetAng[i])
                    cg->playerEntity.vLastMoveAng[i] = targetAng[i];
            }
        }
    } while (++i < 3);

    if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f)
    {
        if (cg->predictedPlayerState.fWeaponPosFrac < 0.5f)
        {
            delta = 1.0f - (cg->predictedPlayerState.fWeaponPosFrac + cg->predictedPlayerState.fWeaponPosFrac);
            angles[0] = cg->playerEntity.vLastMoveAng[0] * delta + angles[0];
            angles[1] = cg->playerEntity.vLastMoveAng[1] * delta + angles[1];
            angles[2] = cg->playerEntity.vLastMoveAng[2] * delta + angles[2];
        }
    }
    else
    {
        angles[0] = cg->playerEntity.vLastMoveAng[0] + angles[0];
        angles[1] = cg->playerEntity.vLastMoveAng[1] + angles[1];
        angles[2] = cg->playerEntity.vLastMoveAng[2] + angles[2];
    }
}

void CalculateWeaponPosition_BasePosition(float *origin)
{
    vec3_t vGunOfs;

    vGunOfs[0] = 0.0f;
    vGunOfs[1] = 0.0f;
    vGunOfs[2] = 0.0f;
    CalculateWeaponPosition_BasePosition_movement(vGunOfs);
    cg->playerEntity.vPositionLastOrg[0] = vGunOfs[0];
    cg->playerEntity.vPositionLastOrg[1] = vGunOfs[1];
    cg->playerEntity.vPositionLastOrg[2] = vGunOfs[2];
    origin[0] = vGunOfs[0] + origin[0];
    origin[1] = vGunOfs[1] + origin[1];
    origin[2] = vGunOfs[2] + origin[2];
}

void CalculateWeaponPosition_BaseAngles(float *angles)
{
    WeaponDef *weapDef;
    vec3_t vAng;

    vAng[0] = 0.0f;
    vAng[1] = 0.0f;
    vAng[2] = 0.0f;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));
    if (weapDef->aimDownSight)
    {
        if (cg->predictedPlayerState.fWeaponPosFrac == 1.0f)
            cg->playerEntity.bPositionToADS = 0;
        else if (cg->predictedPlayerState.fWeaponPosFrac == 0.0f)
            cg->playerEntity.bPositionToADS = 1;
        cg->playerEntity.fLastWeaponPosFrac = cg->predictedPlayerState.fWeaponPosFrac;
        vAng[0] = cg->predictedPlayerState.fWeaponPosFrac * weapDef->adsAimPitch;
    }

    CalculateWeaponPosition_BasePosition_angles(vAng);
    cg->playerEntity.vPositionLastAng[0] = vAng[0];
    cg->playerEntity.vPositionLastAng[1] = vAng[1];
    cg->playerEntity.vPositionLastAng[2] = vAng[2];
    angles[0] = vAng[0] + angles[0];
    angles[1] = vAng[1] + angles[1];
    angles[2] = vAng[2] + angles[2];
}

qboolean CG_CalculateWeaponPosition_GunRecoil_SingleAngle(float *fOffset, float *speed, float fTimeStep,
                                                                 float fOfsCap, float fGunKickAccel, float fGunKickSpeedMax,
                                                                 float fGunKickSpeedDecay, float fGunKickStaticDecay)
{
    qboolean bCanStop;
    bCanStop = 0;
    if (I_fabs(*fOffset) < 0.25f && I_fabs(*speed) < 1.0f)
    {
        *fOffset = 0;
        *speed = 0;
        bCanStop = 1;
    }
    else
    {
        *fOffset = *fOffset + *speed * fTimeStep;
        if (*fOffset > fOfsCap)
        {
            *fOffset = fOfsCap;
            if (*speed > 0)
            {
                *speed = 0;
            }
        }
        else if (*fOffset < -fOfsCap)
        {
            *fOffset = -fOfsCap;
            if (*speed < 0)
            {
                *speed = 0;
            }
        }
        if (*fOffset > 0)
        {
            *speed = *speed - fGunKickAccel * fTimeStep;
        }
        else if (*fOffset < 0)
        {
            *speed = *speed + fGunKickAccel * fTimeStep;
        }
        *speed = *speed - *speed * fGunKickSpeedDecay * fTimeStep;
        if (*speed > 0)
        {
            *speed = *speed - fGunKickStaticDecay * fTimeStep;
            if (*speed < 0)
            {
                *speed = 0;
            }
        }
        else
        {
            *speed = *speed + fGunKickStaticDecay * fTimeStep;
            if (*speed > 0)
            {
                *speed = 0;
            }
        }
        if (*speed > fGunKickSpeedMax)
        {
            *speed = fGunKickSpeedMax;
        }
        else if (*speed < -fGunKickSpeedMax)
        {
            *speed = -fGunKickSpeedMax;
        }
    }
    return bCanStop;
}

void CalculateWeaponPosition_GunRecoil(float *angles)
{
    WeaponDef *weapDef;
    float fGunKickAccel;
    float fGunKickSpeedMax;
    float fGunKickSpeedDecay;
    float fGunKickStaticDecay;
    float fTimeStep;
    qboolean bCanStop;
    int iTotalTime;
    int iTimeStep;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));
    if (!weapDef->aimDownSight)
        return;

    fGunKickAccel = weapDef->hipGunKickAccel + (weapDef->adsGunKickAccel - weapDef->hipGunKickAccel) * cg->predictedPlayerState.fWeaponPosFrac;
    fGunKickSpeedMax = weapDef->hipGunKickSpeedMax + (weapDef->adsGunKickSpeedMax - weapDef->hipGunKickSpeedMax) * cg->predictedPlayerState.fWeaponPosFrac;
    fGunKickSpeedDecay = weapDef->hipGunKickSpeedDecay + (weapDef->adsGunKickSpeedDecay - weapDef->hipGunKickSpeedDecay) * cg->predictedPlayerState.fWeaponPosFrac;
    fGunKickStaticDecay = weapDef->hipGunKickStaticDecay + (weapDef->adsGunKickStaticDecay - weapDef->hipGunKickStaticDecay) * cg->predictedPlayerState.fWeaponPosFrac;

    iTotalTime = cg->frametime;
    while (iTotalTime > 0)
    {
        if (iTotalTime > 5)
        {
            iTimeStep = 5;
            iTotalTime -= 5;
        }
        else
        {
            iTimeStep = iTotalTime;
            iTotalTime = 0;
        }

        fTimeStep = iTimeStep * 0.001f;
        bCanStop = CG_CalculateWeaponPosition_GunRecoil_SingleAngle(&cg->vGunOffset[0], &cg->vGunSpeed[0], fTimeStep,
                                                                    weapDef->gunMaxPitch, fGunKickAccel, fGunKickSpeedMax,
                                                                    fGunKickSpeedDecay, fGunKickStaticDecay);
        if (CG_CalculateWeaponPosition_GunRecoil_SingleAngle(&cg->vGunOffset[1], &cg->vGunSpeed[1], fTimeStep,
                                                             weapDef->gunMaxYaw, fGunKickAccel, fGunKickSpeedMax,
                                                             fGunKickSpeedDecay, fGunKickStaticDecay) && bCanStop)
            break;
    }

    angles[0] = cg->vGunOffset[0] + angles[0];
    angles[1] = cg->vGunOffset[1] + angles[1];
    angles[2] = cg->vGunOffset[2] + angles[2];
}

void CalculateWeaponPosition_ToWorldPosition(float *origin)
{
    vec3_t vOffset;
    vec3_t axis[3];

    VectorCopy(origin, vOffset);
    AngleVectors(cg->viewModelAngles, axis[0], axis[1], axis[2]);
    VectorCopy(cg->viewModelOrigin, origin);
    VectorMA(origin, vOffset[0], axis[0], origin);
    VectorMA(origin, -vOffset[1], axis[1], origin);
    VectorMA(origin, vOffset[2], axis[2], origin);
}

// Turns the gun angles by the view model angles.
// Original name unknown.
void CG_RotateGunByViewModelAngles(float *angles)
{
    vec3_t axis[3];
    vec3_t viewAxis[3];
    vec3_t outAxis[3];

    AnglesToAxis(angles, axis);
    AnglesToAxis(cg->viewModelAngles, viewAxis);
    MatrixMultiply(axis, viewAxis, outAxis);
    AxisToAngles(outAxis, angles);
}

void CalculateWeaponPosition_SaveOffsetMovement(float *origin)
{
    if (BG_IsAimDownSightWeapon(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState))
        && cg->predictedPlayerState.fWeaponPosFrac != 0.0f)
    {
        cg->gunXOfs = (origin[0] - cg->refdef.vieworg[0]) * cg->predictedPlayerState.fWeaponPosFrac;
        cg->gunYOfs = (origin[1] - cg->refdef.vieworg[1]) * cg->predictedPlayerState.fWeaponPosFrac;
        cg->gunZOfs = (origin[2] - cg->refdef.vieworg[2]) * cg->predictedPlayerState.fWeaponPosFrac;
    }
    else
    {
        cg->gunXOfs = 0.0f;
        cg->gunYOfs = 0.0f;
        cg->gunZOfs = 0.0f;
    }
}

void CalculateWeaponPosition_SaveOffsetAngles(float *angles)
{
    WeaponDef *weapDef;
    float fZoom;

    weapDef = BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));
    if (weapDef->aimDownSight)
    {
        if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f && !CG_GetWeapReticleZoom(&fZoom))
        {
            cg->gunPitch = AngleNormalize360(angles[0]);
            cg->gunYaw = AngleNormalize360(angles[1]);
        }
        else
        {
            cg->gunPitch = cg->refdefViewAngles[0];
            cg->gunYaw = cg->refdefViewAngles[1];
        }
    }
    else
    {
        cg->gunPitch = cg->refdefViewAngles[0];
        cg->gunYaw = cg->refdefViewAngles[1];
    }
}

void CalculateWeaponPosition(float *origin)
{
    int delta;
    float fLean;
    float fDist;
    vec3_t tempAngles;
    vec3_t right;

    origin[0] = 0.0f;
    origin[1] = 0.0f;
    origin[2] = 0.0f;

    if (cg->predictedPlayerState.leanf != 0.0f && cg->predictedPlayerState.fWeaponPosFrac < 1.0f)
    {
        tempAngles[0] = 0.0f;
        tempAngles[1] = 0.0f;
        fLean = GetLeanFraction(cg->predictedPlayerState.leanf);
        tempAngles[2] = 0.0f - (fLean + fLean);
        fDist = (1.0f - cg->predictedPlayerState.fWeaponPosFrac) * fLean * 1.6f;
        AngleVectors(tempAngles, NULL, right, NULL);
        VectorMA(origin, fDist, right, origin);
    }

    CalculateWeaponPosition_BasePosition(origin);
    CG_OffsetGunByBobAngles(origin);
    CalculateWeaponPosition_SwayMovement(origin);
    CalculateWeaponPosition_ToWorldPosition(origin);

    delta = cg->time - cg->landTime;
    if (delta < 150)
        origin[2] = (float)delta * cg->landChange * 0.25f / 150.0f + origin[2];
    else if (delta < 450)
        origin[2] = (float)(450 - delta) * cg->landChange * 0.25f / 300.0f + origin[2];

    CalculateWeaponPosition_SaveOffsetMovement(origin);
}

// Original name unknown.
// The view version of BG_CalculateWeaponAngles.
void CalculateWeaponAngles(float *angles)
{
    WeaponDef *weapDef;
    int weapIndex;
    float fFactor;
    float fDeflectTime;
    float fReturnTime;
    float fRatio;

    weapIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    weapDef = BG_GetWeaponDef(weapIndex);

    angles[0] = 0.0f;
    angles[1] = 0.0f;
    angles[2] = 0.0f;

    if (cg->predictedPlayerState.leanf != 0.0f)
        angles[2] = angles[2] - 2.0f * GetLeanFraction(cg->predictedPlayerState.leanf);

    CalculateWeaponPosition_BaseAngles(angles);
    CalculateWeaponPosition_IdleAngles(angles);
    CalculateWeaponPosition_BobAngles(angles);

    if (!BG_IsAimDownSightWeapon(weapIndex))
    {
        angles[0] = angles[0] - cg->kickAngles[0];
        angles[1] = angles[1] - cg->kickAngles[1];
        angles[2] = angles[2] - cg->kickAngles[2];
    }

    if (cg->damageTime)
    {
        fFactor = (cg->predictedPlayerState.fWeaponPosFrac + 1.0f) * 0.5f;
        fDeflectTime = fFactor * 100.0f;
        fReturnTime = fFactor * 400.0f;
        if (cg->predictedPlayerState.fWeaponPosFrac != 0.0f && weapDef->adsOverlayReticle)
            fFactor = (1.0f - cg->predictedPlayerState.fWeaponPosFrac * 0.75f) * fFactor;

        fRatio = cg->time - cg->damageTime;
        if (fRatio < fDeflectTime)
        {
            fRatio = GetLeanFraction(fRatio / fDeflectTime) * fFactor;
            angles[0] += fRatio * cg->v_dmg_pitch * 0.5f;
            angles[1] -= fRatio * cg->v_dmg_roll;
            angles[2] += fRatio * cg->v_dmg_roll * 0.5f;
        }
        else
        {
            fRatio = 1.0f - (fRatio - fDeflectTime) / fReturnTime;
            if (fRatio > 0.0f)
            {
                fRatio = (1.0f - GetLeanFraction(1.0f - fRatio)) * fFactor;
                angles[0] += fRatio * cg->v_dmg_pitch * 0.5f;
                angles[1] -= fRatio * cg->v_dmg_roll;
                angles[2] += fRatio * cg->v_dmg_roll * 0.5f;
            }
        }
    }

    CalculateWeaponPosition_GunRecoil(angles);
    CalculateWeaponPosition_SwayAngles(angles);
    CG_RotateGunByViewModelAngles(angles);
    CalculateWeaponPosition_SaveOffsetAngles(angles);
}

static void WeaponFlash(int dobjHandle, int weaponNum, int bViewFlash, const vec_t *origin, unsigned int flashTag)
{
    void *fx;
    int bolt[2];

    if (bViewFlash)
        fx = cg_weaponsArray[weaponNum].viewFlashEffect;
    else
        fx = cg_weaponsArray[weaponNum].worldFlashEffect;

    if (!fx)
        return;

    bolt[0] = dobjHandle;
    bolt[1] = FX_GetBoneIndex(dobjHandle, flashTag);
    if (bolt[1] < 0)
        return;

    FX_PlayEntityEffect( (EffectTemplate *)(fx), origin, 0, (const FxBoltInfo *)(bolt));
}

void CG_HoldBreathInit(void)
{
    cg->holdBreathTime = -1;
    cg->holdBreathInTime = 0;
    cg->holdBreathDelay = 0;
    cg->holdBreathFrac = 0.0f;
}

static void HoldBreathSoundLerp(float frac)
{
    float volumes[11];
    int i;

    if (frac == 0.0f) {
        SND_DeactivateChannelVolumes(2, 0);
        return;
    }

    for (i = 0; i < 11; i++)
        volumes[i] = 1.0f + (cgs->holdBreathParams.sound.channelvolume[i] - 1.0f) * frac;

    SND_SetChannelVolumes(2, volumes, 0);
}

static void HoldBreathUpdate(void)
{
    int delayMsec;

    if (cg->holdBreathDelay > 0)
        cg->holdBreathDelay -= cg->frametime;

    if (cg->predictedPlayerState.pm_flags & 0x4000) {
        cg->holdBreathFrac = DiffTrack(1.0f, cg->holdBreathFrac,
                                       player_breath_snd_lerp->current.decimal,
                                       (float)cg->frametime * 0.001f);

        if (cg->holdBreathTime < 0) {
            cg->holdBreathTime = 0;
            if (cg->holdBreathDelay <= 0) {
                cg->holdBreathInTime = CG_PlayClientSoundAlias(cgs->media.playerBreathInSound);
                cg->holdBreathDelay = (int)(player_breath_snd_delay->current.decimal * 1000.0f);
            } else {
                cg->holdBreathInTime = 0;
            }
        } else if (cg->holdBreathTime > cg->holdBreathInTime) {
            CG_PlayClientSoundAlias(cgs->media.playerHeartBeatSound);
        }

        cg->holdBreathTime += cg->frametime;
    } else {
        if (cg->holdBreathTime >= 0) {
            cg->holdBreathTime += cg->frametime;
            if (cg->holdBreathTime > (int)(player_breath_hold_time->current.decimal * 1000.0f)) {
                CG_PlayClientSoundAlias(cgs->media.playerBreathGaspSound);
            } else if (cg->holdBreathDelay <= 0) {
                CG_PlayClientSoundAlias(cgs->media.playerBreathOutSound);
                cg->holdBreathDelay = (int)(player_breath_snd_delay->current.decimal * 1000.0f);
            }
        }

        cg->holdBreathTime = -1;
        cg->holdBreathInTime = 0;
        cg->holdBreathFrac = 0.0f;
    }

    HoldBreathSoundLerp(cg->holdBreathFrac);
}

void CG_AddPlayerWeapon(GfxEntity *parent, playerState_t *ps, centity_t *cent, qboolean bDrawGun)
{
    entityState_t *ent;
    weaponInfo_t *weapInfo;
    int weaponNum;
    qboolean bViewModel;

    ent = &cent->nextState;

    if (ps) {
        bViewModel = 1;
    } else {
        bViewModel = 0;
    }
    weaponNum = ps ? BG_GetViewmodelWeaponIndex(ps) : ent->weapon;

    if (weaponNum <= 0)
        return;

    if (ent->eFlags & 0x300)
        return;

    if ((ent->eFlags & 0x20000) && (ps->weaponstate < 17 || ps->weaponstate > 22))
        return;

    weapInfo = &cg_weaponsArray[weaponNum];

    if (bViewModel) {
        if (bDrawGun) {
            GfxEntity gun;
            GfxModel model;
            GfxEntity *skinEnt;

            memset(&gun, 0, sizeof(gun));
            gun.materialRGBA[0] = 0xff;
            gun.materialRGBA[1] = 0xff;
            gun.materialRGBA[2] = 0xff;
            gun.materialRGBA[3] = 0xff;
            gun.reType = RT_DOBJ;
            gun.renderFxFlags = 0x8c;

            VectorCopy(ps->origin, gun.lighting);
            gun.lighting[2] += ps->viewHeightCurrent;
            AddLeanToPosition(gun.lighting, ps->viewangles[1],
                              ps->leanf, 16.0f, 20.0f);

            gun.origin[0] = parent->origin[0];
            gun.origin[1] = parent->origin[1];
            gun.origin[2] = parent->origin[2];
            AxisCopy(parent->axis, gun.axis);

            model.obj = weapInfo->viewModelDObj;
            skinEnt = R_AddRefEntityToScene(&gun, model, 0);
            if (skinEnt)
                R_SkinGfxEntityDelayed(skinEnt);
        }

        cg->viewModelOrigin[0] = parent->origin[0];
        cg->viewModelOrigin[1] = parent->origin[1];
        cg->viewModelOrigin[2] = parent->origin[2];
        AxisCopy(parent->axis, cg->viewModelAxis);
        AxisToAngles(cg->viewModelAxis, cg->viewModelAngles);

        {
            int boneIndex;

            boneIndex = DObjGetBoneIndex(weapInfo->viewModelDObj, scr_const.tag_brass);
            if (boneIndex > -1) {
                DObjAnimMat *rotTransArray = DObjGetRotTransArray(weapInfo->viewModelDObj);
                if (rotTransArray) {
                    vec3_t entAxis[4];

                    VectorCopy(parent->axis[0], entAxis[0]);
                    VectorCopy(parent->axis[1], entAxis[1]);
                    VectorCopy(parent->axis[2], entAxis[2]);
                    VectorCopy(parent->origin, entAxis[3]);
                    MatrixTransformVector43(rotTransArray[boneIndex].trans, entAxis, ejectBrassCasingOrigin);
                }
            }
        }

        HoldBreathUpdate();
    }

    if (!cent->bMuzzleFlash)
        return;

    cent->bMuzzleFlash = 0;

    if (!bDrawGun)
        return;

    WeaponFlash(CG_WeaponDObjHandle(weaponNum), weaponNum, 1, cg->viewModelOrigin, *s_barrelTags[0]);
}

void CG_UpdateViewWeaponAnim(playerState_t *ps)
{
    weaponInfo_t *weapInfo;
    int weaponIndex;
    int partBits[4];

    weaponIndex = BG_GetViewmodelWeaponIndex(ps);
    if (weaponIndex <= 0)
        return;

    CG_RegisterWeapon(weaponIndex);
    weapInfo = &((weaponInfo_t *)cg_weaponsArray)[weaponIndex];
    CG_WeaponRunXModelAnims(ps, weapInfo);

    DObjUpdateClientInfo(weapInfo->viewModelDObj, (float)cg->frametime * 0.0010000000474974513f);

    memset(partBits, 0xFF, sizeof(partBits));

    if (!CL_DObjCreateSkelForBones(weapInfo->viewModelDObj, partBits)) {
        DObjCalcAnim(weapInfo->viewModelDObj, partBits);
        DObjCalcSkel((DObj *)weapInfo->viewModelDObj, partBits);
    }

    CG_PlayViewWeaponNotetrackSounds();
}
void CG_AddViewWeapon(playerState_t *ps)
{
    int drawGun;
    float fZoom;
    vec3_t angles;
    GfxEntity hand;

    drawGun = 1;

    if (ps->pm_type == 3 || ps->pm_type == 2)
        return;

    if (cg->cubemapShot || !cg_drawGun->current.boolean || CG_GetWeapReticleZoom(&fZoom))
        drawGun = 0;

    if (cg->testGun)
        return;

    if (ps->eFlags & 0x300)
        return;

    if ((ps->eFlags & 0x20000) && (ps->weaponstate < 17 || ps->weaponstate > 22))
        return;

    if (BG_GetViewmodelWeaponIndex(ps) > 0)
    {
        CalculateWeaponPosition_BobOffset();
        CalculateWeaponPosition_Sway();
        memset(&hand, 0, sizeof(hand));
        CalculateWeaponPosition(hand.origin);
        VectorMA(hand.origin, cg_gun_x->current.decimal, cg->viewModelAxis[0], hand.origin);
        VectorMA(hand.origin, cg_gun_y->current.decimal, cg->viewModelAxis[1], hand.origin);
        VectorMA(hand.origin, cg_gun_z->current.decimal, cg->viewModelAxis[2], hand.origin);
        CalculateWeaponAngles(angles);
        AnglesToAxis(angles, hand.axis);
        hand.renderFxFlags = 0xc;
        CG_AddPlayerWeapon(&hand, ps, &cg->predictedPlayerEntity, drawGun);
    }
    else
    {
        cg->gunPitch = cg->refdefViewAngles[0];
        cg->gunYaw = cg->refdefViewAngles[1];
        cg->gunXOfs = 0.0f;
        cg->gunYOfs = 0.0f;
        cg->gunZOfs = 0.0f;
    }
}

static qboolean CG_WeaponSelectable(int weapon)
{
    return (cg->predictedPlayerState.weapons[weapon >> 5] & (1 << (weapon & 0x1f))) != 0;
}

void CG_AltWeapon_f(void)
{
    int alt;

    if (!cg->nextSnap)
        return;
    if (cg_paused->current.integer)
        return;
    if (cg->predictedPlayerState.pm_flags & 0x8000)
        return;
    if (cg->predictedPlayerState.eFlags & 0x20300)
        return;
    if (cg->time - cg->weaponSelectTime < cg_weaponCycleDelay->current.integer)
        return;

    alt = BG_GetWeaponDef(cg->weaponSelect)->altWeaponIndex;
    if (!alt)
    {
        CG_GameMessage(SEH_LocalizeTextMessage("CGAME_THIS_WEAPON_HAS_NO_ALTERNATE", "game message", (msgLocErrType_t)0), 0);
        return;
    }

    if (CG_WeaponSelectable(alt))
        CG_SelectWeaponIndex(alt);
}

void CG_NextWeapon_f(void)
{
    if (!cg->nextSnap)
        return;
    if (cg_paused->current.integer)
        return;
    if (cg->predictedPlayerState.pm_flags & 0x8000)
        return;
    if (cg->predictedPlayerState.eFlags & 0x20000)
        return;
    if (cg->time - cg->weaponSelectTime < cg_weaponCycleDelay->current.integer)
        return;

    cg->weaponSelectTime = cg->time;
    CG_CycleWeap(1, 0);
}

void CG_PrevWeapon_f(void)
{
    if (!cg->nextSnap)
        return;
    if (cg_paused->current.integer)
        return;
    if (cg->predictedPlayerState.pm_flags & 0x8000)
        return;
    if (cg->predictedPlayerState.eFlags & 0x20000)
        return;
    if (cg->time - cg->weaponSelectTime < cg_weaponCycleDelay->current.integer)
        return;

    cg->weaponSelectTime = cg->time;
    CG_CycleWeap(0, 0);
}

void CG_OutOfAmmoChange(void)
{
    WeaponDef *weapDef;
    int slots[2];
    int i;

    if (!cg->nextSnap)
        return;

    weapDef = BG_GetWeaponDef(cg->predictedPlayerState.weapon);

    if (weapDef->slotStackable)
    {
        for (i = 1; i <= BG_GetNumWeapons(); i++)
        {
            if (!CG_WeaponSelectable(i))
                continue;
            if (!BG_GetWeaponDef(i)->slotStackable)
                continue;
            if (BG_GetWeaponDef(i)->weaponSlot != weapDef->weaponSlot)
                continue;
            if (BG_WeaponAmmo(&cg->predictedPlayerState, i))
            {
                CG_SelectWeaponIndex(i);
                return;
            }
        }
    }

    if (BG_IsPlayerWeaponInSlot(&cg->predictedPlayerState, cg->predictedPlayerState.weapon, 1))
    {
        slots[0] = 1;
        slots[1] = 2;

        for (i = 0; i < sizeof(slots) / sizeof(slots[0]); i++)
        {
            if (!cg->predictedPlayerState.weaponslots[slots[i]])
                continue;
            if (BG_WeaponAmmo(&cg->predictedPlayerState, (signed char)cg->predictedPlayerState.weaponslots[slots[i]]))
            {
                CG_SelectWeaponIndex((signed char)cg->predictedPlayerState.weaponslots[slots[i]]);
                return;
            }
        }
    }

    CG_CycleWeap(1, 1);
}

void CG_WeaponSlot_f(void)
{
    int slot;
    int weapon;

    if (!cg->nextSnap)
        return;
    if (cg_paused->current.integer)
        return;
    if (cg->predictedPlayerState.pm_flags & 0x8000)
        return;
    if (cg->predictedPlayerState.eFlags & 0x20000)
        return;
    if (cg->time - cg->weaponSelectTime < cg_weaponCycleDelay->current.integer)
        return;
    cg->weaponSelectTime = cg->time;

    slot = BG_GetWeaponSlotForName(CG_Argv(1));
    if (!slot)
        slot = atoi(CG_Argv(1));
    if (slot <= 0 || slot >= 3)
        return;

    weapon = (signed char)cg->predictedPlayerState.weaponslots[slot];
    if (!weapon)
        return;
    if (!CG_WeaponSelectable(weapon))
        return;

    CG_SelectWeaponIndex(weapon);
}

static qboolean CG_SelectFirstWeaponInSlot(qboolean next, qboolean checkAmmo)
{
    int slot;
    int start;
    int step;

    if (next)
    {
        step = 1;
        start = 1;
    }
    else
    {
        step = -1;
        start = 2;
    }

    for (slot = start; slot >= 1 && slot < 3; slot += step)
    {
        if (!cg->predictedPlayerState.weaponslots[slot])
            continue;
        if (!checkAmmo || BG_WeaponAmmo(&cg->predictedPlayerState, (signed char)cg->predictedPlayerState.weaponslots[slot]))
        {
            CG_SelectWeaponIndex((signed char)cg->predictedPlayerState.weaponslots[slot]);
            return 1;
        }
    }

    return 0;
}

qboolean CG_SelectFirstWeaponNotInSlot(qboolean bNext, qboolean bIgnoreEmpty)
{
    WeaponDef *weapDef;
    int weapon;
    int start;
    int step;

    if (bNext)
    {
        step = 1;
        start = 1;
    }
    else
    {
        start = BG_GetNumWeapons();
        step = -1;
    }

    for (weapon = start; weapon >= 1 && weapon <= BG_GetNumWeapons(); weapon += step)
    {
        if (!CG_WeaponSelectable(weapon))
            continue;
        if (BG_IsPlayerWeaponInSlot(&cg->predictedPlayerState, weapon, 1))
            continue;

        weapDef = BG_GetWeaponDef(weapon);
        if (weapDef->slotStackable && weapDef->weaponSlot > 0 && weapDef->weaponSlot <= 2)
        {
            if (!cg->predictedPlayerState.weaponslots[1]
                || BG_GetWeaponDef((signed char)cg->predictedPlayerState.weaponslots[1])->slotStackable
                || !cg->predictedPlayerState.weaponslots[2]
                || BG_GetWeaponDef((signed char)cg->predictedPlayerState.weaponslots[2])->slotStackable)
                continue;
        }
        if (weapDef->weaponClass == 9)
            continue;
        if (weapDef->offhandClass)
            continue;
        if (bIgnoreEmpty && !BG_WeaponAmmo(&cg->predictedPlayerState, weapon))
            continue;

        CG_SelectWeaponIndex(weapon);
        return 1;
    }

    return 0;
}

void CG_CycleWeap(qboolean bNext, qboolean bIgnoreEmpty)
{
    WeaponDef *weapDef;
    int iCurrSlot;
    int iSlot;
    int iWeaponIndex;
    int iStep;
    int iSlotLooped;
    int iWeaponLooped;

    if (!cg->nextSnap)
        return;

    if (bNext)
    {
        iStep = 1;
        iSlotLooped = 1;
        iWeaponLooped = 1;
    }
    else
    {
        iStep = -1;
        iSlotLooped = 2;
        iWeaponLooped = BG_GetNumWeapons();
    }

    iCurrSlot = BG_IsPlayerWeaponInSlot(&cg->predictedPlayerState, cg->weaponSelect, 1);
    if (!iCurrSlot)
        iCurrSlot = BG_GetStackSlotForWeapon(&cg->predictedPlayerState, cg->weaponSelect, (weapSlot_t)0);

    if (iCurrSlot)
    {
        for (iSlot = (iCurrSlot + iStep + 1) % 2 + 1; iSlot != iSlotLooped; iSlot = (iSlot + iStep + 1) % 2 + 1)
        {
            if (!cg->predictedPlayerState.weaponslots[iSlot])
                continue;
            if (!bIgnoreEmpty || BG_WeaponAmmo(&cg->predictedPlayerState, (signed char)cg->predictedPlayerState.weaponslots[iSlot]))
            {
                CG_SelectWeaponIndex((signed char)cg->predictedPlayerState.weaponslots[iSlot]);
                return;
            }
        }

        if (CG_SelectFirstWeaponNotInSlot(bNext, bIgnoreEmpty))
            return;
        CG_SelectFirstWeaponInSlot(bNext, bIgnoreEmpty);
    }
    else
    {
        iWeaponIndex = cg->weaponSelect;
        while (1)
        {
            iWeaponIndex = (BG_GetNumWeapons() + iStep - 1 + iWeaponIndex) % BG_GetNumWeapons() + 1;
            if (iWeaponIndex == iWeaponLooped)
                break;
            if (!CG_WeaponSelectable(iWeaponIndex))
                continue;
            if (BG_IsPlayerWeaponAnAlt(iWeaponIndex, cg->weaponSelect))
                continue;
            if (BG_IsPlayerWeaponInSlot(&cg->predictedPlayerState, iWeaponIndex, 1))
                continue;

            weapDef = BG_GetWeaponDef(iWeaponIndex);
            if (weapDef->slotStackable && weapDef->weaponSlot > 0 && weapDef->weaponSlot <= 2)
            {
                if (!cg->predictedPlayerState.weaponslots[1]
                    || BG_GetWeaponDef((signed char)cg->predictedPlayerState.weaponslots[1])->slotStackable
                    || !cg->predictedPlayerState.weaponslots[2]
                    || BG_GetWeaponDef((signed char)cg->predictedPlayerState.weaponslots[2])->slotStackable)
                    continue;
            }
            if (bIgnoreEmpty && !BG_WeaponAmmo(&cg->predictedPlayerState, iWeaponIndex))
                continue;
            if (weapDef->weaponClass == 9)
                continue;
            if (weapDef->offhandClass)
                continue;

            CG_SelectWeaponIndex(iWeaponIndex);
            return;
        }

        if (CG_SelectFirstWeaponInSlot(bNext, bIgnoreEmpty))
            return;
        CG_SelectFirstWeaponNotInSlot(bNext, bIgnoreEmpty);
    }

    if (!CG_WeaponSelectable(cg->weaponSelect))
        CG_SelectWeaponIndex(0);
}

void CG_EjectWeaponBrass(entityState_t *ent, int event)
{
    weaponInfo_t *weapInfo;
    int weaponNum;
    int bolt[2];
    void *effect;

    if (!cg_brass->current.boolean)
        return;

    if (ent->eType >= ET_EVENTS)
        return;

    if (!ent->weapon)
        return;
    weaponNum = ent->weapon;

    if (weaponNum > BG_GetNumWeapons()) {
        Com_Error(ERR_DROP, "\x15"
                     "CG_EjectWeaponBrass: ent->weapon > BG_GetNumWeapons()");
        return;
    }

    weapInfo = &cg_weaponsArray[weaponNum];
    effect = weapInfo->lastShotEjectEffect;
    if (!effect || event != 0xa0) {
        effect = weapInfo->shellEjectEffect;
        if (!effect)
            return;
    }

    if (ent->number == cg->nextSnap->ps.clientNum)
        bolt[0] = CG_WeaponDObjHandle(weaponNum);
    else
        bolt[0] = ent->number;

    bolt[1] = FX_GetBoneIndex(bolt[0], scr_const.tag_brass);
    if (bolt[1] >= 0)
        FX_PlayEntityEffect( (EffectTemplate *)(effect), ejectBrassCasingOrigin, 0, (const FxBoltInfo *)(bolt));
}

void CG_FireWeapon(centity_t *cent, int event, int barrel)
{
    entityState_t *ent;
    weaponInfo_t *weapInfo;
    WeaponDef *weapDef;
    snd_alias_list_t *fireSound;
    vec3_t origin;
    int duration;
    qboolean localTurret;
    struct DObj_s *viewModel;
    struct DObj_s *obj;

    ent = &cent->nextState;
    if (!ent->weapon)
        return;

    if (ent->weapon > BG_GetNumWeapons()) {
        Com_Error(ERR_DROP, "\x15"
                     "CG_FireWeapon: ent->weapon > BG_GetNumWeapons()");
        return;
    }

    ent = &cent->nextState;
    weapInfo = &cg_weaponsArray[ent->weapon];
    cent->bMuzzleFlash = 1;

    if (ent->number == cg->nextSnap->ps.clientNum)
        BG_WeaponFireRecoil(&cg->predictedPlayerState, cg->vGunSpeed, cg->kickAVel);

    localTurret = 0;
    if (ent->eType == ET_MG42 && (cg->nextSnap->ps.eFlags & 0x300) && cg->nextSnap->ps.viewlocked_entNum == ent->number)
        localTurret = 1;
    if (ent->number != cg->nextSnap->ps.clientNum && ent->eType < ET_EVENTS)
        WeaponFlash(ent->number, ent->weapon, localTurret, cent->lerpOrigin, *s_barrelTags[barrel]);

    fireSound = weapInfo->flashSound;
    if (weapInfo->flashSoundPlayer && ent->eType == ET_PLAYER)
        fireSound = weapInfo->flashSoundPlayer;

    if (event == 0xa0) {
        if (weapInfo->lastShotSoundPlayer && ent->eType == ET_PLAYER)
            fireSound = weapInfo->lastShotSoundPlayer;
        else if (weapInfo->lastShotSound)
            fireSound = weapInfo->lastShotSound;
    }

    if (fireSound) {
        if (ent->number == cg->nextSnap->ps.clientNum) {
            viewModel = weapInfo->viewModelDObj;
            if (!viewModel || !CG_DObjGetViewModelTagPos(viewModel, scr_const.tag_flash, origin))
                BG_EvaluateTrajectory(&ent->pos, cg->time, origin);
        } else {
            obj = (DObj_s *)(Com_GetClientDObj(ent->number, 0));
            if (!obj || !CG_DObjGetWorldTagPos(cent, obj, scr_const.tag_flash, origin))
                BG_EvaluateTrajectory(&ent->pos, cg->time, origin);
        }
        duration = CG_PlaySoundAlias(ent->number, origin, fireSound);
        if (ent->eType == ET_ACTOR)
            CG_CompassAddWeaponPingInfo(cent, origin, duration);
    }

    weapDef = (WeaponDef *)BG_GetWeaponDef(ent->weapon);
    if (!weapDef->boltAction)
        CG_EjectWeaponBrass(ent, event);
}

extern void VectorSubtract(const vec3_t a, const vec3_t b, vec3_t c);
extern float Vec3Dot(const vec3_t a, const vec3_t b);
extern void VectorMA(const vec3_t va, float scale, const vec3_t vb, vec3_t vc);
extern float Vec3Length(const vec3_t v);

void CG_WhizbySound(vec_t *vStart, vec_t *vEnd)
{
    vec3_t viewDelta;
    vec3_t delta;
    vec3_t dir;
    vec3_t projPos;
    float dist;
    float viewDist;

    VectorSubtract(vEnd, vStart, delta);
    Vec3NormalizeTo(delta, dir);
    dist = Vec3Dot(dir, delta);
    VectorSubtract(cg->refdef.vieworg, vStart, viewDelta);
    viewDist = Vec3Dot(dir, viewDelta);
    if (viewDist < 64.0f)
        return;
    if (viewDist - -64.0f > dist)
        return;
    VectorMA(vStart, viewDist, dir, projPos);
    VectorSubtract(projPos, cg->refdef.vieworg, delta);
    if (Vec3Length(delta) > 140.0f)
        return;
    VectorMA(projPos, -16.0f, dir, projPos);
    CG_PlaySoundAlias(0x7fe, projPos, cgs->media.bulletWhizby);
}

void CG_SpawnTracer(vec_t *pstart, vec_t *pend)
{
    vec3_t start;
    vec3_t end;
    vec3_t dir;
    float dist;
    int time;
    int jitter;
    localEntity_t *le;

    VectorCopy(pstart, start);
    end[0] = pend[0];
    end[1] = pend[1];
    end[2] = pend[2];

    VectorSubtract(end, start, dir);

    dist = Vec3Normalize(dir);
    le = CG_AllocLocalEntity();
    le->leType = LE_MOVING_TRACER;
    le->tracerClipDist = dist;

    jitter = 0;
    if (cg->frametime)
        jitter = (rand() % cg->frametime) / 2;
    time = cg->time - jitter;

    le->endTime = time - (int)(dist / cg_tracerSpeed->current.decimal * -1000.0f);
    le->pos.trType = TR_LINEAR;
    le->pos.trTime = time;

    VectorCopy(start, le->pos.trBase);
    VectorScale(dir, cg_tracerSpeed->current.decimal, le->pos.trDelta);
}

inline float CalcTracerFinalScale(float tracerScaleDistRange, float dist, float tracerScale)
{
    float scale;

    if (tracerScaleDistRange > 0.0f) {
        scale = dist / tracerScaleDistRange * tracerScale;
        if (scale < 1.0f)
            return 1.0f;
        if (scale > tracerScale)
            return tracerScale;
        return scale;
    }
    return tracerScale;
}

static void ScaleTracer(const float *start, const float *finish, float *startWidth, float *finishWidth)
{
    float startDist;
    float finishDist;
    float tracerScale;
    float tracerScaleMinDist;
    float tracerScaleDistRange;

    tracerScale = cg_tracerScale->current.decimal;
    tracerScaleMinDist = cg_tracerScaleMinDist->current.decimal;
    tracerScaleDistRange = cg_tracerScaleDistRange->current.decimal;
    if (tracerScale != 1.0f) {
        startDist = Vec3Distance(start, cg->refdef.vieworg);
        finishDist = Vec3Distance(finish, cg->refdef.vieworg);
        if (tracerScaleMinDist != 0.0f) {
            startDist = startDist - tracerScaleMinDist;
            finishDist = finishDist - tracerScaleMinDist;
        }
        if (startDist > 0.0f)
            *startWidth = CalcTracerFinalScale(tracerScaleDistRange, startDist, tracerScale) * *startWidth;
        if (finishDist > 0.0f)
            *finishWidth = CalcTracerFinalScale(tracerScaleDistRange, finishDist, tracerScale) * *finishWidth;
    }
}

void CG_DrawTracer(vec_t *start, vec_t *finish)
{
    vec3_t forward;
    vec3_t right;
    vec3_t line;
    float scale;
    float startWidth = 0.0f;
    float finishWidth = 0.0f;
    GfxWorldVertex verts[4];

    float f0 = finish[0] - start[0];

    line[0] = f0 * cg->refdef.viewaxis[1][0] + (finish[1] - start[1]) * cg->refdef.viewaxis[1][1] + (finish[2] - start[2]) * cg->refdef.viewaxis[1][2];
    line[1] = f0 * cg->refdef.viewaxis[2][0] + (finish[1] - start[1]) * cg->refdef.viewaxis[2][1] + (finish[2] - start[2]) * cg->refdef.viewaxis[2][2];

    VectorScale(cg->refdef.viewaxis[1], line[1], right);
    scale = -line[0];
    right[0] = cg->refdef.viewaxis[2][0] * scale + right[0];
    right[1] = cg->refdef.viewaxis[2][1] * scale + right[1];
    right[2] = cg->refdef.viewaxis[2][2] * scale + right[2];
    Vec3Normalize(right);

    startWidth = cg_tracerWidth->current.decimal;
    finishWidth = cg_tracerWidth->current.decimal;
    ScaleTracer(start, finish, &startWidth, &finishWidth);

    VectorMA(finish, finishWidth, right, verts[0].xyz);
    verts[0].texCoord[0] = 1.0f;
    verts[0].texCoord[1] = 1.0f;
    verts[0].lmapCoord[0] = 1.0f;
    verts[0].lmapCoord[1] = 1.0f;
    verts[0].color.packed = 0xffffffff;

    verts[1].texCoord[0] = 1.0f;
    verts[1].texCoord[1] = 0.0f;
    verts[1].lmapCoord[0] = 1.0f;
    verts[1].lmapCoord[1] = 0.0f;
    verts[1].color.packed = 0xffffffff;
    scale = -finishWidth;
    VectorMA(finish, scale, right, verts[1].xyz);

    verts[2].texCoord[0] = 0.0f;
    verts[2].texCoord[1] = 0.0f;
    verts[2].lmapCoord[0] = 0.0f;
    verts[2].lmapCoord[1] = 0.0f;
    verts[2].color.packed = 0xffffffff;
    scale = -startWidth;
    VectorMA(start, scale, right, verts[2].xyz);

    verts[3].texCoord[0] = 0.0f;
    verts[3].texCoord[1] = 1.0f;
    verts[3].lmapCoord[0] = 0.0f;
    verts[3].lmapCoord[1] = 1.0f;
    verts[3].color.packed = 0xffffffff;
    VectorMA(start, startWidth, right, verts[3].xyz);

    CL_DefaultVertexFrames(4, verts);
    CL_AddPolyToScene(cgs->media.tracerMaterial, 0x1f, 4, verts);
}

static qboolean CG_CalcMuzzlePoint(int entityNum, vec_t *muzzle, unsigned int flashTag)
{
    centity_t *cent;
    void *dobj;
    int entFlags;

    if (entityNum == cg->nextSnap->ps.clientNum) {
        muzzle[0] = cg->refdef.vieworg[0];
        muzzle[1] = cg->refdef.vieworg[1];
        muzzle[2] = cg->refdef.vieworg[2];
        return 1;
    }

    cent = &cg_entities[entityNum];
    dobj = Com_GetClientDObj(cent->nextState.number, 0);
    if (!dobj)
        return 0;

    if (CG_DObjGetWorldTagPos(cent, (struct DObj_s *)dobj, flashTag, muzzle))
        return 1;

    muzzle[0] = cent->nextState.pos.trBase[0];
    muzzle[1] = cent->nextState.pos.trBase[1];
    muzzle[2] = cent->nextState.pos.trBase[2];

    if (entityNum >= 1)
        return 1;

    Com_DPrintf("No %s in CG_CalcMuzzlePoint on entity %d.\n", SL_ConvertToString(flashTag), entityNum);

    entFlags = cent->nextState.eFlags;
    if (entFlags & 8)
        muzzle[2] += 11.0f;
    else if (entFlags & 4)
        muzzle[2] += 40.0f;
    else
        muzzle[2] += 60.0f;

    return 1;
}

// Tracer and whizby for a bullet hit.
static void CG_BulletTrajectoryEffects(int sourceEntityNum, vec_t *position, unsigned int flashTag)
{
    vec3_t muzzle;

    if (cg_tracerChance->current.decimal <= 0.0f)
        return;
    if (!CG_CalcMuzzlePoint(sourceEntityNum, muzzle, flashTag))
        return;
    if (cg_entities[sourceEntityNum].nextState.eType != ET_PLAYER && cg_entities[sourceEntityNum].nextState.eType != ET_VEHICLE
        && (float)rand() < cg_tracerChance->current.decimal * 32768.0f)
        CG_SpawnTracer(muzzle, position);
    CG_WhizbySound(muzzle, position);
}

void CG_BulletHitEvent(int sourceEntityNum, vec_t *position, vec_t *normal, vec_t *reflected, int surfType, int event)
{
    snd_alias_list_t *alias;
    // table rows: 23 surface types each
    const EffectTemplate *fxNormal;
    const EffectTemplate *fxReflect;

    switch (event) {
    case 0xb8:
        alias = cgs->media.bulletHitSmallSound[surfType];
        fxNormal = cgs->media.fx->table[surfType];
        fxReflect = cgs->media.fx->table[1 * 23 + surfType];
        break;
    case 0xb9:
        alias = cgs->media.bulletHitLargeSound[surfType];
        fxNormal = cgs->media.fx->table[2 * 23 + surfType];
        fxReflect = cgs->media.fx->table[3 * 23 + surfType];
        break;
    default:
        alias = cgs->media.bulletHitAPSound[surfType];
        fxNormal = cgs->media.fx->table[6 * 23 + surfType];
        fxReflect = cgs->media.fx->table[7 * 23 + surfType];
        break;
    }

    if (surfType == 7) {
        if (!cg_blood->current.boolean) {
            fxNormal = cgs->media.fxNoBloodFleshHit;
            fxReflect = 0;
        } else if (cg->time - cg->bloodLastTime < 330) {
            fxNormal = cgs->media.fxNoBloodFleshHit;
            fxReflect = 0;
        } else {
            cg->bloodLastTime = cg->time;
        }
    }

    CG_PlaySoundAlias(0x7fe, position, alias);

    if (fxNormal)
        FX_PlayEffect((EffectTemplate *)fxNormal, position, normal);

    if (fxReflect)
        FX_PlayEffect((EffectTemplate *)fxReflect, position, reflected);

    CG_BulletTrajectoryEffects(sourceEntityNum, position, *s_barrelTags[0]);
}

void CG_BulletHitClientEvent(int sourceEntityNum, vec_t *position, int surfType, int event)
{
    snd_alias_list_t *alias;

    if (event == 0xbb)
        alias = cgs->media.bulletHitSmallSound[surfType];
    else
        alias = cgs->media.bulletHitLargeSound[surfType];

    CG_PlaySoundAlias(0x7fe, position, alias);
    CG_BulletTrajectoryEffects(sourceEntityNum, position, *s_barrelTags[0]);
}

void CG_SetupWeaponDef(void)
{
}

void CG_SelectWeaponIndex(int weaponIndex)
{
    int oldWeaponIndex;
    qboolean keepAds;

    cg->weaponSelectTime = cg->time;

    oldWeaponIndex = cg->weaponSelect;
    if (oldWeaponIndex == weaponIndex)
        return;

    keepAds = weaponIndex && weaponIndex == ((WeaponDef *)BG_GetWeaponDef(oldWeaponIndex))->altWeaponIndex;
    cg->weaponSelect = weaponIndex;
    CG_MenuShowNotify(1);

    if (!keepAds)
        IN_LeaveADS();
}

void CG_DisplayViewmodelAnim(void)
{
    int weaponIndex;

    weaponIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    if (weaponIndex > 0)
        DObjDisplayAnim(cg_weaponsArray[weaponIndex].viewModelDObj);
}
