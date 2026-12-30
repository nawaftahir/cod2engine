#include "cg_local.h"
#include "../EffectsCore/FxPrimitives.h"

extern itemInfo_t * const cg_items;
extern ALIGNED(128) weaponInfo_t cg_weaponsArray[];
extern gitem_t bg_itemlist[];
extern const int bg_numItems;
extern const char *eventnames[];
extern const dvar_t *cg_debugEvents;
extern const dvar_t *cg_footsteps;
extern const dvar_t *cg_nopredict;
extern const dvar_t *cg_tracerChance;
extern dvar_t *bg_fallDamageMinHeight;
extern dvar_t *bg_fallDamageMaxHeight;

extern LegacyHacks *legacyHacks;

extern void Com_Printf(const char *msg, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern int Com_GetSoundAliasSeed(void);
extern void Com_SetSoundAliasSeed(int seed);
extern WeaponDef *BG_GetWeaponDef(int iWeapon);
extern int BG_WeaponIsClipOnly(int weapon);
extern int CG_PlayEntitySoundAlias(int entitynum, snd_alias_list_t *aliasList);
extern int CG_PlaySoundAlias(int entNum, const vec_t *origin, snd_alias_list_t *aliasList);
extern int CG_PlaySoundAliasByName(int entNum, const vec_t *origin, const char *aliasName);
extern int CG_PlaySoundAliasAsMasterByName(int entNum, const vec_t *origin, const char *aliasName);
extern void CG_BulletHitEvent(int sourceEntityNum, vec_t *position, vec_t *normal, vec_t *reflected, int surfType, int event);
extern void CG_FireWeapon(centity_t *cent, int event, int barrel);
extern void CG_EjectWeaponBrass(entityState_t *ent, int event);
extern void CG_PrepOffHand(entityState_t *ent, int event, int eventParam);
extern void CG_UseOffHand(entityState_t *ent, int event, int eventParam);
extern void CG_SwitchOffHandCmd(void);
extern void CG_SetEquippedOffHand(int offHandIndex);
extern void CG_SelectWeaponIndex(int weaponIndex);
extern void CG_OutOfAmmoChange(void);
extern void CG_MenuShowNotify(int menuToShow);
extern void CG_StartShakeCamera(float p, int duration, const vec_t *src, float radius);
extern void CG_SpawnTracer(vec_t *pstart, vec_t *pend);
extern void CG_BulletHitClientEvent(int sourceEntityNum, vec_t *position, int surfType, int event);
extern void CG_CompassAddWeaponPingInfo(centity_t *cent, const vec_t *origin, int msec);
extern void CG_CalcEntityLerpPositions(centity_t *cent);
extern void CL_AddReliableCommand(const char *cmd);
extern const char *CL_GetConfigString(int index);
extern void IN_LeaveADS(void);
extern void ByteToDir(const int b, vec3_t dir);
extern "C" void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );
extern "C" void MakeNormalVectors(const vec3_t forward, vec3_t right, vec3_t up);
extern void FX_PlayEffect(const EffectTemplate *fx, const vec_t *origin, const vec_t *forward, const vec_t *up);
extern void FX_PlayEntityEffect(const EffectTemplate *fx, const vec_t *org, const vec3_t *axis, const FxBoltInfo *bolt);
extern int FX_GetBoneIndex(int modelIndex, unsigned int boneName);
extern unsigned int SL_GetString(const char *str, unsigned int user);
extern void Scr_SetString(scr_string_t *str, unsigned int a2);
extern "C" int rand(void);
extern "C" char *va( const char *format, ... );

// Impact effect table rows, SURF_TYPECOUNT entries each (cg_effects_load_obj g_TypeName).
#define SURF_TYPECOUNT 23
#define ENTITYNUM_WORLD 2046
#define ET_PLAYER 1
#define ET_ACTOR 9
#define ET_EVENTS 15
#define CS_SOUND_ALIASES 0x11d
// entity_event_t, from game/g_shared.h (not in the oc headers)
#define EV_FOLIAGE_SOUND 0x8b
#define EV_STANCE_FORCE_STAND 0x8c
#define EV_STANCE_FORCE_CROUCH 0x8d
#define EV_STANCE_FORCE_PRONE 0x8e
#define EV_STEP_VIEW 0x8f
#define EV_ITEM_PICKUP 0x90
#define EV_AMMO_PICKUP 0x91
#define EV_NOAMMO 0x92
#define EV_EMPTYCLIP 0x93
#define EV_EMPTY_OFFHAND 0x94
#define EV_RESET_ADS 0x95
#define EV_RELOAD 0x96
#define EV_RELOAD_FROM_EMPTY 0x97
#define EV_RELOAD_START 0x98
#define EV_RELOAD_END 0x99
#define EV_RAISE_WEAPON 0x9a
#define EV_PUTAWAY_WEAPON 0x9b
#define EV_WEAPON_ALT 0x9c
#define EV_PULLBACK_WEAPON 0x9d
#define EV_FIRE_WEAPON 0x9e
#define EV_FIRE_WEAPONB 0x9f
#define EV_FIRE_WEAPON_LASTSHOT 0xa0
#define EV_RECHAMBER_WEAPON 0xa1
#define EV_EJECT_BRASS 0xa2
#define EV_MELEE_SWIPE 0xa3
#define EV_FIRE_MELEE 0xa4
#define EV_PREP_OFFHAND 0xa5
#define EV_USE_OFFHAND 0xa6
#define EV_SWITCH_OFFHAND 0xa7
#define EV_BINOCULAR_ENTER 0xa8
#define EV_BINOCULAR_EXIT 0xa9
#define EV_BINOCULAR_FIRE 0xaa
#define EV_BINOCULAR_RELEASE 0xab
#define EV_BINOCULAR_DROP 0xac
#define EV_MELEE_HIT 0xad
#define EV_MELEE_MISS 0xae
#define EV_FIRE_WEAPON_MG42 0xaf
#define EV_FIRE_QUADBARREL_1 0xb0
#define EV_FIRE_QUADBARREL_2 0xb1
#define EV_BULLET_TRACER 0xb2
#define EV_SOUND_ALIAS 0xb3
#define EV_SOUND_ALIAS_AS_MASTER 0xb4
#define EV_SOUND_ALIAS_NOTIFY 0xb5
#define EV_SOUND_ALIAS_NOTIFY_AS_MASTER 0xb6
#define EV_BULLET_HIT_LARGE 0xb8
#define EV_SHOTGUN_HIT 0xb9
#define EV_BULLET_HIT_AP 0xba
#define EV_BULLET_HIT_CLIENT_SMALL 0xbb
#define EV_BULLET_HIT_CLIENT_LARGE 0xbc
#define EV_POTATO_BOUNCE 0xbd
#define EV_GRENADE_BOUNCE 0xbe
#define EV_GRENADE_EXPLODE 0xbf
#define EV_ROCKET_EXPLODE 0xc0
#define EV_ROCKET_EXPLODE_NOMARKS 0xc1
#define EV_CUSTOM_EXPLODE 0xc2
#define EV_CUSTOM_EXPLODE_NOMARKS 0xc3
#define EV_PLAY_FX 0xc5
#define EV_PLAY_FX_ON_TAG 0xc6
#define EV_EARTHQUAKE 0xc7
#define EV_GRENADE_SUICIDE 0xc8
#define EV_NO_FRAG_GRENADE_HINT 0xc9
#define EV_NO_SMOKE_GRENADE_HINT 0xca

#define IMPACT_GRENADE_BOUNCE 8
#define IMPACT_GRENADE_EXPLODE 9
#define IMPACT_ROCKET_EXPLODE 10

void CG_ItemPickup(int itemNum)
{
    int weapIndex;
    WeaponDef *weapDef;

    weapIndex = bg_itemlist[itemNum].giTag;
    if (bg_itemlist[itemNum].giType != IT_WEAPON)
        return;

    weapDef = BG_GetWeaponDef(weapIndex);
    if (weapDef->weaponClass == WEAPCLASS_ITEM)
        return;

    if (weapDef->offhandClass)
    {
        if (!cg->equippedOffHand)
            CG_SetEquippedOffHand(weapIndex);
    }
    else if (!cg->weaponSelect)
    {
        CG_SelectWeaponIndex(weapIndex);
    }
}

// also inlined into CG_EntityEvent; name unknown
void CG_EquipmentSound(int entNum, bool isFirstPerson, bool running)
{
    if (isFirstPerson) {
        if (running)
            CG_PlayEntitySoundAlias(entNum, cgs->media.runningEquipmentSoundPlayer);
        else
            CG_PlayEntitySoundAlias(entNum, cgs->media.walkingEquipmentSoundPlayer);
    } else {
        if (running)
            CG_PlayEntitySoundAlias(entNum, cgs->media.runningEquipmentSound);
        else
            CG_PlayEntitySoundAlias(entNum, cgs->media.walkingEquipmentSound);
    }
}

void CG_PlayFx(centity_t *cent, const float *angles)
{
    const EffectTemplate *fx;
    int fxId;
    vec3_t forward;
    vec3_t up;

    fxId = cent->nextState.eventParm;
    if (fxId > 0 && fxId < 64)
    {
        fx = cgs->fxs[fxId];
        AngleVectors(angles, forward, NULL, up);
        FX_PlayEffect(fx, cent->lerpOrigin, forward, up);
    }
    else
    {
        Com_Printf("ERROR: CG_PlayFx called with invalid effect id %i\n", fxId);
    }
}

void CG_PlayFxOnTag(centity_t *cent, int eventParm)
{
    const char *tagAndEffect;
    const EffectTemplate *fx;
    FxBoltInfo bolt;
    scr_string_t tagName;

    tagAndEffect = CL_GetConfigString(eventParm + 0x35d);
    fx = cgs->fxs[10 * (tagAndEffect[0] - '0') + tagAndEffect[1] - '0'];
    bolt.dobjHandle = cent->nextState.number;
    tagName = SL_GetString(tagAndEffect + 2, 0);
    bolt.boneIndex = FX_GetBoneIndex(bolt.dobjHandle, tagName);
    Scr_SetString(&tagName, 0);
    if (bolt.boneIndex >= 0)
        FX_PlayEntityEffect(fx, cent->lerpOrigin, NULL, &bolt);
}

static void CG_SetInvalidCmdHint(InvalidCmdHintType hintType)
{
    if (cg->invalidCmdHintType != hintType) {
        cg->invalidCmdHintType = hintType;
        cg->invalidCmdHintTime = cg->time;
    }
}

// name unknown
static void CG_StanceBlockedHint(int eventParm)
{
    if (eventParm == 1)
        CG_SetInvalidCmdHint(INVALID_CMD_STAND_BLOCKED);
    else if (eventParm == 2)
        CG_SetInvalidCmdHint(INVALID_CMD_CROUCH_BLOCKED);
}

void CG_EntityEvent(centity_t *cent, int event)
{
    entityState_t *es;
    vec_t *position;
    int eventParm;
    int clientNum;
    bool isFirstPerson;
    int entNum;
    float dir[3];
    float reflect[3];
    vec3_t axis[3];
    const EffectTemplate *fx;
    float height;

    if (event == 0) {
        if (cg_debugEvents->current.boolean)
            Com_Printf("CG_EntityEvent:ZERO EVENT\n");
        return;
    }

    es = &cent->nextState;
    position = cent->lerpOrigin;
    eventParm = es->eventParm;
    isFirstPerson = es->eType == ET_PLAYER;

    if (cg_debugEvents->current.boolean)
        Com_Printf("ent:%3i  event:%3i ", es->number, event);

    if (cg_debugEvents->current.boolean)
        Com_Printf("CG_EntityEvent:%s\n", eventnames[event]);

    clientNum = es->number;

    if (es->weapon && !cg_weaponsArray[es->weapon].registered)
        Com_Error(ERR_DROP, "Calling event on an unregistered weapon. Make sure that the weapon has been precached.");

    if (event >= 1 && event < 24) {

        int sndIdx = event - 1;

        if (cg_footsteps->current.boolean != 0) {
            if (isFirstPerson) {
                CG_PlayEntitySoundAlias(es->number, cgs->media.stepRunSoundPlayer[sndIdx]);
            } else {
                CG_PlayEntitySoundAlias(es->number, cgs->media.stepRunSound[sndIdx]);
            }
        }

        entNum = es->number;

        CG_EquipmentSound(entNum, isFirstPerson, true);
        return;
    } else if (event >= 24 && event < 47) {

        if (cg_footsteps->current.boolean != 0) {
            if (!isFirstPerson) {
                CG_PlayEntitySoundAlias(es->number, cgs->media.stepWalkSound[event - 24]);
            } else {
                CG_PlayEntitySoundAlias(es->number, cgs->media.stepWalkSoundPlayer[event - 24]);
            }
        }

        entNum = es->number;

        CG_EquipmentSound(entNum, isFirstPerson, false);
        return;
    } else if (event >= 47 && event < 70) {

        if (cg_footsteps->current.boolean != 0) {
            if (isFirstPerson) {
                CG_PlayEntitySoundAlias(es->number, cgs->media.stepProneSoundPlayer[event - 47]);
            } else {
                CG_PlayEntitySoundAlias(es->number, cgs->media.stepProneSound[event - 47]);
            }
        }

        entNum = es->number;

        CG_EquipmentSound(entNum, isFirstPerson, false);
        return;
    } else if (event >= 70 && event < 93) {

        int sndIdx = event - 70;

        if (isFirstPerson) {
            CG_PlayEntitySoundAlias(es->number, cgs->media.stepRunSoundPlayer[sndIdx]);
        } else {
            CG_PlayEntitySoundAlias(es->number, cgs->media.stepRunSound[sndIdx]);
        }

        entNum = es->number;

        CG_EquipmentSound(entNum, isFirstPerson, true);
        return;
    } else if (event >= 93 && event < 116) {

        int sndIdx = event - 93;

        if (isFirstPerson) {
            CG_PlayEntitySoundAlias(es->number, cgs->media.landSoundPlayer[sndIdx]);
        } else {
            CG_PlayEntitySoundAlias(es->number, cgs->media.landSound[sndIdx]);
        }

        if (clientNum != cg->predictedPlayerState.clientNum)
            return;
        cg->landChange = -(float)eventParm;
        cg->landTime = cg->time;
        return;
    } else if (event >= 116 && event < 139) {

        int sndIdx = event - 116;

        if (isFirstPerson) {
            CG_PlayEntitySoundAlias(es->number, cgs->media.landSoundPlayer[sndIdx]);
        } else {
            CG_PlayEntitySoundAlias(es->number, cgs->media.landSound[sndIdx]);
        }

        CG_PlayEntitySoundAlias(es->number,
                                cgs->media.landDmgSound);

        if (clientNum == cg->predictedPlayerState.clientNum) {
            // fall height in units from the damage fraction
            height = (bg_fallDamageMaxHeight->current.decimal - bg_fallDamageMinHeight->current.decimal)
                * ((float)eventParm * 0.01f) + bg_fallDamageMinHeight->current.decimal;
            if (!(height <= 12.0f)) {
                int delta = (int)(((height - 12.0f) * (1.0f / 26.0f) + 1.0f) * 4.0f);
                if (delta > 24)
                    delta = 24;
                else if (delta <= 0)
                    return;
                cg->landChange = -(float)delta;
                cg->landTime = cg->time;
                return;
            }
        }
    }

    else
    {
        switch (event) {

        case EV_EMPTYCLIP:
        case EV_FIRE_MELEE:
        case EV_BINOCULAR_ENTER:
        case EV_BINOCULAR_EXIT:
        case EV_BINOCULAR_FIRE:
        case EV_BINOCULAR_RELEASE:
        case EV_BINOCULAR_DROP:
            break;

        case EV_FOLIAGE_SOUND:
            CG_PlayEntitySoundAlias(es->number, cgs->media.foliageMovement);
            break;

        case EV_STANCE_FORCE_STAND:
            if (!legacyHacks->cl_stanceTemp)
                legacyHacks->cl_stance = 0;
            break;

        case EV_STANCE_FORCE_CROUCH:
            if (!legacyHacks->cl_stanceTemp)
                legacyHacks->cl_stance = 1;
            CG_StanceBlockedHint(eventParm);
            break;

        case EV_STANCE_FORCE_PRONE:
            if (!legacyHacks->cl_stanceTemp)
                legacyHacks->cl_stance = 2;
            CG_StanceBlockedHint(eventParm);
            break;

        case EV_STEP_VIEW: {
            if (clientNum != cg->predictedPlayerState.clientNum)
                break;
            if (cg_nopredict->current.boolean)
                break;

            // smooth out stair climbing
            int deltaTime = cg->time - cg->stepTime;
            float oldStep;
            if (deltaTime < 100) {
                oldStep = (float)(100 - deltaTime) * cg->stepChange / 100.0f;
                oldStep *= 0.9f;
            } else {
                oldStep = 0.0f;
            }
            cg->stepChange = (float)(eventParm - 128) + oldStep;
            if (cg->stepChange > 24.0f)
                cg->stepChange = 24.0f;
            else if (cg->stepChange < -16.0f)
                cg->stepChange = -16.0f;
            cg->stepTime = cg->time;
            break;
        }

        case EV_ITEM_PICKUP:
        case EV_AMMO_PICKUP:
        {
            int itemIndex = es->eventParm;
            if (itemIndex < 1 || itemIndex >= bg_numItems)
                break;

            itemInfo_t *item = &cg_items[itemIndex];
            if (event == EV_ITEM_PICKUP)
                CG_PlayEntitySoundAlias(es->number, item->pickupSound);
            else if (event == EV_AMMO_PICKUP)
                CG_PlayEntitySoundAlias(es->number, item->ammoPickupSound);

            if (es->number == cg->nextSnap->ps.clientNum)
                CG_ItemPickup(itemIndex);
            break;
        }

        case EV_RELOAD:
            if (isFirstPerson && cg_weaponsArray[es->weapon].reloadSoundPlayer)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadSoundPlayer);
            else if (isFirstPerson && cg_weaponsArray[es->weapon].reloadEmptySoundPlayer)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadEmptySoundPlayer);
            else if (cg_weaponsArray[es->weapon].reloadSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadSound);
            else if (cg_weaponsArray[es->weapon].reloadEmptySound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadEmptySound);
            break;

        case EV_RELOAD_FROM_EMPTY:
            if (isFirstPerson && cg_weaponsArray[es->weapon].reloadEmptySoundPlayer)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadEmptySoundPlayer);
            else if (isFirstPerson && cg_weaponsArray[es->weapon].reloadSoundPlayer)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadSoundPlayer);
            else if (cg_weaponsArray[es->weapon].reloadEmptySound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadEmptySound);
            else if (cg_weaponsArray[es->weapon].reloadSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadSound);
            break;

        case EV_RELOAD_START:
            if (isFirstPerson && cg_weaponsArray[es->weapon].reloadStartSoundPlayer)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadStartSoundPlayer);
            else if (cg_weaponsArray[es->weapon].reloadStartSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadStartSound);
            break;

        case EV_RELOAD_END:
            if (isFirstPerson && cg_weaponsArray[es->weapon].reloadEndSoundPlayer)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadEndSoundPlayer);
            else if (cg_weaponsArray[es->weapon].reloadEndSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].reloadEndSound);
            break;

        case EV_NOAMMO:
            if (!BG_WeaponIsClipOnly(es->weapon))
                CG_PlayEntitySoundAlias(es->number, cgs->media.noAmmoSound);

            if (es->number == cg->nextSnap->ps.clientNum) {
                CG_OutOfAmmoChange();
                CG_SetInvalidCmdHint(INVALID_CMD_NO_AMMO_BULLETS);
            }
            break;

        case EV_EMPTY_OFFHAND:
            if (es->number == cg->nextSnap->ps.clientNum) {
                CG_MenuShowNotify(4);
                CG_SwitchOffHandCmd();
            }
            break;

        case EV_NO_FRAG_GRENADE_HINT:
            if (es->number == cg->nextSnap->ps.clientNum)
                CG_SetInvalidCmdHint(INVALID_CMD_NO_AMMO_FRAG_GRENADE);
            break;

        case EV_NO_SMOKE_GRENADE_HINT:
            if (es->number == cg->nextSnap->ps.clientNum)
                CG_SetInvalidCmdHint(INVALID_CMD_NO_AMMO_SMOKE_GRENADE);
            break;

        case EV_RESET_ADS:
            if (es->number == cg->nextSnap->ps.clientNum)
                IN_LeaveADS();
            break;

        case EV_RAISE_WEAPON:
            if (cg_weaponsArray[es->weapon].raiseSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].raiseSound);
            break;

        case EV_PUTAWAY_WEAPON:
            if (cg_weaponsArray[es->weapon].putawaySound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].putawaySound);
            break;

        case EV_WEAPON_ALT:
            if (cg_weaponsArray[es->weapon].altSwitchSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].altSwitchSound);
            break;

        case EV_FIRE_QUADBARREL_1:
        {

            CG_FireWeapon(cent, event, 0);

            CG_FireWeapon(cent, event, 1);
            break;
        }

        case EV_FIRE_QUADBARREL_2:
        {

            CG_FireWeapon(cent, event, 2);

            CG_FireWeapon(cent, event, 3);
            break;
        }

        case EV_FIRE_WEAPON_MG42:
        {
            centity_t *gunner;

            CG_StartShakeCamera(0.05f, 100, position, 100.0f);
            CG_FireWeapon(cent, event, 0);

            gunner = &cg_entities[eventParm];
            if (gunner->nextState.eType != ET_ACTOR || !gunner->nextValid)
                break;
            if (cg->nextSnap->ps.viewlocked_entNum == cent->nextState.number)
                break;

            CG_CompassAddWeaponPingInfo(gunner, position, 50);
            break;
        }

        case EV_PULLBACK_WEAPON:
            if (cg_weaponsArray[es->weapon].pullbackSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].pullbackSound);
            break;

        case EV_FIRE_WEAPON:
        case EV_FIRE_WEAPONB:
        case EV_FIRE_WEAPON_LASTSHOT:
        {

            CG_FireWeapon(cent, event, 0);
            break;
        }

        case EV_RECHAMBER_WEAPON:
            if (isFirstPerson && cg_weaponsArray[es->weapon].rechamberSoundPlayer)
            {
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].rechamberSoundPlayer);
                break;
            }
            if (cg_weaponsArray[es->weapon].rechamberSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].rechamberSound);
            break;

        case EV_EJECT_BRASS: {

            CG_EjectWeaponBrass(es, event);
            break;
        }

        case EV_MELEE_SWIPE:
            if (cg_weaponsArray[es->weapon].meleeSwipeSound)
                CG_PlayEntitySoundAlias(es->number, cg_weaponsArray[es->weapon].meleeSwipeSound);
            break;

        case EV_PREP_OFFHAND:
            CG_PrepOffHand(es, event, es->eventParm);
            break;

        case EV_USE_OFFHAND:
            CG_UseOffHand(es, event, es->eventParm);
            break;

        case EV_SWITCH_OFFHAND:
            CG_SetEquippedOffHand(es->eventParm);
            break;

        case EV_MELEE_HIT:
            CG_PlayEntitySoundAlias(es->otherEntityNum, cgs->media.meleeHit);
            break;

        case EV_MELEE_MISS:
            CG_PlaySoundAlias(es->otherEntityNum, position, cgs->media.meleeHitOther);
            break;

        case EV_GRENADE_SUICIDE:
        {
            dir[0] = 0.0f;
            dir[1] = 0.0f;
            dir[2] = 1.0f;

            CG_PlaySoundAlias(ENTITYNUM_WORLD, position, cgs->media.grenadeExplodeSound[0]);

            fx = cgs->media.fx->table[IMPACT_GRENADE_EXPLODE * SURF_TYPECOUNT];
            if (fx)
            {
                VectorCopy(dir, axis[0]);
                MakeNormalVectors(axis[0], axis[1], axis[2]);
                FX_PlayEntityEffect(fx, position, axis, NULL);
            }
            break;
        }

        case EV_BULLET_TRACER:
            if ((float)rand() < cg_tracerChance->current.decimal * 32768.0f)
                CG_SpawnTracer(es->pos.trBase, es->origin2);
            break;

        case EV_BULLET_HIT_LARGE:
        case EV_SHOTGUN_HIT:
        case EV_BULLET_HIT_AP:
            ByteToDir(es->eventParm, dir);
            ByteToDir(es->eventParm2, reflect);
            CG_BulletHitEvent(es->otherEntityNum, position, dir, reflect, es->surfType, event);
            break;

        case EV_BULLET_HIT_CLIENT_SMALL:
        case EV_BULLET_HIT_CLIENT_LARGE:
            CG_BulletHitClientEvent(es->otherEntityNum, position, es->surfType, event);
            break;

        case EV_POTATO_BOUNCE:
        case EV_GRENADE_BOUNCE:
            ByteToDir(es->eventParm, dir);

            CG_PlaySoundAlias(ENTITYNUM_WORLD, position, (event == EV_POTATO_BOUNCE) ? cgs->media.potatoBounceSound[es->surfType] : cgs->media.grenadeBounceSound[es->surfType]);

            fx = cgs->media.fx->table[IMPACT_GRENADE_BOUNCE * SURF_TYPECOUNT + es->surfType];
            if (fx)
            {
                VectorCopy(dir, axis[0]);
                MakeNormalVectors(axis[0], axis[1], axis[2]);
                FX_PlayEntityEffect(fx, position, axis, NULL);
            }
            break;

        case EV_GRENADE_EXPLODE:
        {
            ByteToDir(es->eventParm, dir);

            CG_PlaySoundAlias(ENTITYNUM_WORLD, position, cgs->media.grenadeExplodeSound[es->surfType]);

            const EffectTemplate *impactFx = cgs->media.fx->table[IMPACT_GRENADE_EXPLODE * SURF_TYPECOUNT + es->surfType];
            if (impactFx)
            {
                VectorCopy(dir, axis[0]);
                MakeNormalVectors(axis[0], axis[1], axis[2]);
                FX_PlayEntityEffect(impactFx, position, axis, NULL);
            }

            fx = cg_weaponsArray[es->weapon].projExplosionEffect;
            if (fx)
            {
                VectorCopy(dir, axis[0]);
                MakeNormalVectors(axis[0], axis[1], axis[2]);
                FX_PlayEntityEffect(fx, position, axis, NULL);
            }

            if (cg_weaponsArray[es->weapon].projExplosionSound)
                CG_PlaySoundAlias(ENTITYNUM_WORLD, position, cg_weaponsArray[es->weapon].projExplosionSound);
            break;
        }

        case EV_ROCKET_EXPLODE_NOMARKS:
            cg->nomarks = 1;
            // fall through

        case EV_ROCKET_EXPLODE:
        {
            ByteToDir(es->eventParm, dir);

            CG_PlaySoundAlias(ENTITYNUM_WORLD, position, cgs->media.rocketExplodeSound[es->surfType]);

            const EffectTemplate *impactFx = cgs->media.fx->table[IMPACT_ROCKET_EXPLODE * SURF_TYPECOUNT + es->surfType];
            if (impactFx)
            {
                VectorCopy(dir, axis[0]);
                MakeNormalVectors(axis[0], axis[1], axis[2]);
                FX_PlayEntityEffect(impactFx, position, axis, NULL);
            }

            fx = cg_weaponsArray[es->weapon].projExplosionEffect;
            if (fx)
            {
                VectorCopy(dir, axis[0]);
                MakeNormalVectors(axis[0], axis[1], axis[2]);
                FX_PlayEntityEffect(fx, position, axis, NULL);
            }

            if (cg_weaponsArray[es->weapon].projExplosionSound)
                CG_PlaySoundAlias(ENTITYNUM_WORLD, position, cg_weaponsArray[es->weapon].projExplosionSound);

            cg->nomarks = 0;
            break;
        }

        case EV_CUSTOM_EXPLODE_NOMARKS:
            cg->nomarks = 1;
            // fall through

        case EV_CUSTOM_EXPLODE:
            ByteToDir(es->eventParm, dir);

            fx = cg_weaponsArray[es->weapon].projExplosionEffect;
            if (fx)
            {
                VectorCopy(dir, axis[0]);
                MakeNormalVectors(axis[0], axis[1], axis[2]);
                FX_PlayEntityEffect(fx, position, axis, NULL);
            }

            if (cg_weaponsArray[es->weapon].projExplosionSound)
                CG_PlaySoundAlias(ENTITYNUM_WORLD, position, cg_weaponsArray[es->weapon].projExplosionSound);

            cg->nomarks = 0;
            break;

        case EV_SOUND_ALIAS:
            if (es->eventParm)
                CG_PlaySoundAliasByName(es->number, es->pos.trBase, CL_GetConfigString(CS_SOUND_ALIASES + es->eventParm));
            break;

        case EV_SOUND_ALIAS_AS_MASTER:
            if (es->eventParm)
                CG_PlaySoundAliasAsMasterByName(es->number, es->pos.trBase, CL_GetConfigString(CS_SOUND_ALIASES + es->eventParm));
            break;

        case EV_SOUND_ALIAS_NOTIFY:
        case EV_SOUND_ALIAS_NOTIFY_AS_MASTER:
            if (es->eventParm) {
                int oldSeed;
                int playbackId;

                // both sides pick the same alias variant, so the length is right
                oldSeed = Com_GetSoundAliasSeed();
                Com_SetSoundAliasSeed(cg->snap->serverCommandSequence + es->number);

                if (event == EV_SOUND_ALIAS_NOTIFY)
                    playbackId = CG_PlaySoundAliasByName(es->number, es->pos.trBase, CL_GetConfigString(CS_SOUND_ALIASES + es->eventParm));
                else
                    playbackId = CG_PlaySoundAliasAsMasterByName(es->number, es->pos.trBase, CL_GetConfigString(CS_SOUND_ALIASES + es->eventParm));

                if (cg->demoType != 1)
                    CL_AddReliableCommand(va("sl %i %i", es->number, playbackId));

                Com_SetSoundAliasSeed(oldSeed);
            }
            break;

        case EV_PLAY_FX:
            CG_PlayFx(cent, es->apos.trBase);
            break;

        case EV_PLAY_FX_ON_TAG:
            CG_PlayFxOnTag(cent, es->eventParm);
            break;

        case EV_EARTHQUAKE:
            CG_StartShakeCamera(es->angles2[0], es->time, position, es->angles2[1]);
            break;

        default:
            Com_Error(ERR_DROP, "\x15Unknown event: '%s'", eventnames[event]);
            break;
        }
    }
}

void CG_CheckEvents(centity_t *cent)
{
    int eventSequence;
    int i;
    EventParm oldEventParm;

    if (cent->nextState.eType > ET_EVENTS)
    {
        if (!cent->previousEventSequence)
        {
            cent->previousEventSequence = 1;
            CG_CalcEntityLerpPositions(cent);
            CG_EntityEvent(cent, cent->nextState.eType - ET_EVENTS);
        }
        return;
    }

    eventSequence = cent->nextState.eventSequence;
    if (!eventSequence)
    {
        cent->previousEventSequence = 0;
        return;
    }

    if (eventSequence - cent->previousEventSequence < 0)
        cent->previousEventSequence = 0;

    if (eventSequence - cent->previousEventSequence > 4)
        cent->previousEventSequence = eventSequence - 4;

    if (cent->previousEventSequence >= eventSequence)
    {
        cent->previousEventSequence = eventSequence;
        return;
    }

    CG_CalcEntityLerpPositions(cent);

    oldEventParm = cent->nextState.eventParm;
    for (i = cent->previousEventSequence; i != cent->nextState.eventSequence; i++)
    {
        int ev = cent->nextState.events[i & 3];

        cent->nextState.eventParm = cent->nextState.eventParms[i & 3];
        CG_EntityEvent(cent, ev);
    }
    cent->nextState.eventParm = oldEventParm;
    cent->previousEventSequence = cent->nextState.eventSequence;
}

