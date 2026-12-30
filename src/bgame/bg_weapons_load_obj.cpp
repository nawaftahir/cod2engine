#include "../qcommon/qcommon.h"
#include "bg_public.h"

// original name unknown
static const int unusedConstant = 366;

static WeaponDef bg_defaultWeaponDefs;
static int g_playerAnimTypeNamesCount;
static const char *g_playerAnimTypeNames[64];
#ifdef COD2SP
// original name unknown
int bwUnref2, bwUnref7;
#endif

static const char *szWeapTypeNames[] =
{
	"bullet",
	"grenade",
	"projectile",
	"binoculars"
};

static const char *szWeapSlotNames[] =
{
	"none",
	"primary",
	"primaryb"
};

static const char *szProjectileExplosionNames[] =
{
	"grenade",
	"rocket",
	"none"
};

static const char *szWeapOverlayReticleNames[] =
{
	"none",
	"crosshair",
	"FG42",
	"Springfield",
	"binoculars"
};

static const char *szWeapClassNames[] =
{
	"rifle",
	"mg",
	"smg",
	"spread",
	"pistol",
	"grenade",
	"rocketlauncher",
	"turret",
	"non-player",
	"item"
};

static const char *szWeapStanceNames[] =
{
	"stand",
	"duck",
	"prone"
};

static const char *offhandClassNames[] =
{
	"None",
	"Frag Grenade",
	"Smoke Grenade"
};

#define WEF( x ) (intptr_t)&( (WeaponFullDef *)0 )->x
static cspField_t weaponDefFields[] =
{
	{ "displayName", WEF( szDisplayName ), CSPFT_STRING, },
	{ "AIOverlayDescription", (intptr_t)&( (WeaponFullDef*)0 )->szOverlayName, CSPFT_STRING, },
	{ "modeName", WEF( szModeName ), CSPFT_STRING, },
	{ "playerAnimType", WEF( playerAnimType ), WFT_ANIMTYPE, },
	{ "gunModel", WEF( szGunXModel ), CSPFT_STRING, },
	{ "handModel", WEF( szHandXModel ), CSPFT_STRING, },
	{ "idleAnim", WEF( idleAnim ), CSPFT_STRING, },
	{ "emptyIdleAnim", WEF( emptyIdleAnim ), CSPFT_STRING, },
	{ "fireAnim", WEF( fireAnim ), CSPFT_STRING, },
	{ "holdFireAnim", WEF( holdFireAnim ), CSPFT_STRING, },
	{ "lastShotAnim", WEF( lastShotAnim ), CSPFT_STRING, },
	{ "rechamberAnim", WEF( rechamberAnim ), CSPFT_STRING, },
	{ "meleeAnim", WEF( meleeAnim ), CSPFT_STRING, },
	{ "reloadAnim", WEF( reloadAnim ), CSPFT_STRING, },
	{ "reloadEmptyAnim", WEF( reloadEmptyAnim ), CSPFT_STRING, },
	{ "reloadStartAnim", WEF( reloadStartAnim ), CSPFT_STRING, },
	{ "reloadEndAnim", WEF( reloadEndAnim ), CSPFT_STRING, },
	{ "raiseAnim", WEF( raiseAnim ), CSPFT_STRING, },
	{ "dropAnim", WEF( dropAnim ), CSPFT_STRING, },
	{ "altRaiseAnim", WEF( altRaiseAnim ), CSPFT_STRING, },
	{ "altDropAnim", WEF( altDropAnim ), CSPFT_STRING, },
	{ "quickRaiseAnim", WEF( quickRaiseAnim ), CSPFT_STRING, },
	{ "quickDropAnim", WEF( quickDropAnim ), CSPFT_STRING, },
	{ "adsFireAnim", WEF( adsFireAnim ), CSPFT_STRING, },
	{ "adsLastShotAnim", WEF( adsLastShotAnim ), CSPFT_STRING, },
	{ "adsRechamberAnim", WEF( adsRechamberAnim ), CSPFT_STRING, },
	{ "adsUpAnim", WEF( adsUpAnim ), CSPFT_STRING, },
	{ "adsDownAnim", WEF( adsDownAnim ), CSPFT_STRING, },
	{ "script", WEF( szScript ), CSPFT_STRING, },
	{ "weaponType", WEF( weapType ), WFT_WEAPONTYPE, },
	{ "weaponClass", WEF( weapClass ), WFT_WEAPONCLASS, },
	{ "weaponSlot", WEF( weapSlot ), WFT_SLOT, },
	{ "slotStackable", WEF( bSlotStackable ), CSPFT_QBOOLEAN, },
	{ "offhandClass", WEF( offhandClass ), WFT_OFFHAND_CLASS, },
	{ "viewFlashEffect", WEF( szViewFlashEffect ), CSPFT_STRING, },
	{ "worldFlashEffect", WEF( szWorldFlashEffect ), CSPFT_STRING, },
	{ "pickupSound", WEF( szPickupSound ), CSPFT_STRING, },
	{ "ammoPickupSound", WEF( szAmmoPickupSound ), CSPFT_STRING, },
	{ "projectileSound", WEF( szProjectileSound ), CSPFT_STRING, },
	{ "pullbackSound", WEF( szPullbackSound ), CSPFT_STRING, },
	{ "fireSound", WEF( szFireSound ), CSPFT_STRING, },
	{ "fireSoundPlayer", WEF( szFireSoundPlayer ), CSPFT_STRING, },
	{ "loopFireSound", WEF( szFireLoopSound ), CSPFT_STRING, },
	{ "loopFireSoundPlayer", WEF( szFireLoopSoundPlayer ), CSPFT_STRING, },
	{ "stopFireSound", WEF( szFireStopSound ), CSPFT_STRING, },
	{ "stopFireSoundPlayer", WEF( szFireStopSoundPlayer ), CSPFT_STRING, },
	{ "lastShotSound", WEF( szFireLastSound ), CSPFT_STRING, },
	{ "lastShotSoundPlayer", WEF( szFireLastSoundPlayer ), CSPFT_STRING, },
	{ "meleeSwipeSound", WEF( meleeSwipeSound ), CSPFT_STRING, },
	{ "rechamberSound", WEF( szRechamberSound ), CSPFT_STRING, },
	{ "rechamberSoundPlayer", WEF( szRechamberSoundPlayer ), CSPFT_STRING, },
	{ "reloadSound", WEF( szReloadSound ), CSPFT_STRING, },
	{ "reloadSoundPlayer", WEF( szReloadSoundPlayer ), CSPFT_STRING, },
	{ "reloadEmptySound", WEF( szReloadEmptySound ), CSPFT_STRING, },
	{ "reloadEmptySoundPlayer", WEF( szReloadEmptySoundPlayer ), CSPFT_STRING, },
	{ "reloadStartSound", WEF( szReloadStartSound ), CSPFT_STRING, },
	{ "reloadStartSoundPlayer", WEF( szReloadStartSoundPlayer ), CSPFT_STRING, },
	{ "reloadEndSound", WEF( szReloadEndSound ), CSPFT_STRING, },
	{ "reloadEndSoundPlayer", WEF( szReloadEndSoundPlayer ), CSPFT_STRING, },
	{ "raiseSound", WEF( szRaiseSound ), CSPFT_STRING, },
	{ "altSwitchSound", WEF( szAltSwitchSound ), CSPFT_STRING, },
	{ "putawaySound", WEF( szPutawaySound ), CSPFT_STRING, },
	{ "noteTrackSoundA", WEF( szNoteTrackSoundA ), CSPFT_STRING, },
	{ "noteTrackSoundB", WEF( szNoteTrackSoundB ), CSPFT_STRING, },
	{ "noteTrackSoundC", WEF( szNoteTrackSoundC ), CSPFT_STRING, },
	{ "noteTrackSoundD", WEF( szNoteTrackSoundD ), CSPFT_STRING, },
	{ "shellEjectEffect", WEF( szShellEjectEffect ), CSPFT_STRING, },
	{ "lastShotEjectEffect", WEF( szLastShotEjectEffect ), CSPFT_STRING, },
	{ "reticleCenter", WEF( szReticleCenter ), CSPFT_STRING, },
	{ "reticleSide", WEF( szReticleSide ), CSPFT_STRING, },
	{ "reticleCenterSize", WEF( iReticleCenterSize ), CSPFT_INT, },
	{ "reticleSideSize", WEF( iReticleSideSize ), CSPFT_INT, },
	{ "reticleMinOfs", WEF( iReticleMinOfs ), CSPFT_INT, },
	{ "standMoveF", WEF( standMoveF ), CSPFT_FLOAT, },
	{ "standMoveR", WEF( standMoveR ), CSPFT_FLOAT, },
	{ "standMoveU", WEF( standMoveU ), CSPFT_FLOAT, },
	{ "standRotP", WEF( standRotP ), CSPFT_FLOAT, },
	{ "standRotY", WEF( standRotY ), CSPFT_FLOAT, },
	{ "standRotR", WEF( standRotR ), CSPFT_FLOAT, },
	{ "duckedOfsF", WEF( duckedOfsF ), CSPFT_FLOAT, },
	{ "duckedOfsR", WEF( duckedOfsR ), CSPFT_FLOAT, },
	{ "duckedOfsU", WEF( duckedOfsU ), CSPFT_FLOAT, },
	{ "duckedMoveF", WEF( duckedMoveF ), CSPFT_FLOAT, },
	{ "duckedMoveR", WEF( duckedMoveR ), CSPFT_FLOAT, },
	{ "duckedMoveU", WEF( duckedMoveU ), CSPFT_FLOAT, },
	{ "duckedRotP", WEF( duckedRotP ), CSPFT_FLOAT, },
	{ "duckedRotY", WEF( duckedRotY ), CSPFT_FLOAT, },
	{ "duckedRotR", WEF( duckedRotR ), CSPFT_FLOAT, },
	{ "proneOfsF", WEF( proneOfsF ), CSPFT_FLOAT, },
	{ "proneOfsR", WEF( proneOfsR ), CSPFT_FLOAT, },
	{ "proneOfsU", WEF( proneOfsU ), CSPFT_FLOAT, },
	{ "proneMoveF", WEF( proneMoveF ), CSPFT_FLOAT, },
	{ "proneMoveR", WEF( proneMoveR ), CSPFT_FLOAT, },
	{ "proneMoveU", WEF( proneMoveU ), CSPFT_FLOAT, },
	{ "proneRotP", WEF( proneRotP ), CSPFT_FLOAT, },
	{ "proneRotY", WEF( proneRotY ), CSPFT_FLOAT, },
	{ "proneRotR", WEF( proneRotR ), CSPFT_FLOAT, },
	{ "posMoveRate", WEF( fPosMoveRate ), CSPFT_FLOAT, },
	{ "posProneMoveRate", WEF( fPosProneMoveRate ), CSPFT_FLOAT, },
	{ "standMoveMinSpeed", WEF( fStandMoveMinSpeed ), CSPFT_FLOAT, },
	{ "duckedMoveMinSpeed", WEF( fDuckedMoveMinSpeed ), CSPFT_FLOAT, },
	{ "proneMoveMinSpeed", WEF( fProneMoveMinSpeed ), CSPFT_FLOAT, },
	{ "posRotRate", WEF( fPosRotRate ), CSPFT_FLOAT, },
	{ "posProneRotRate", WEF( fPosProneRotRate ), CSPFT_FLOAT, },
	{ "standRotMinSpeed", WEF( fStandRotMinSpeed ), CSPFT_FLOAT, },
	{ "duckedRotMinSpeed", WEF( fDuckedRotMinSpeed ), CSPFT_FLOAT, },
	{ "proneRotMinSpeed", WEF( fProneRotMinSpeed ), CSPFT_FLOAT, },
	{ "worldModel", WEF( szWorldModel ), CSPFT_STRING, },
	{ "hudIcon", WEF( szHudIcon ), CSPFT_STRING, },
	{ "modeIcon", WEF( szModeIcon ), CSPFT_STRING, },
	{ "startAmmo", WEF( iStartAmmo ), CSPFT_INT, },
	{ "ammoName", WEF( szAmmoName ), CSPFT_STRING, },
	{ "clipName", WEF( szClipName ), CSPFT_STRING, },
	{ "maxAmmo", WEF( iMaxAmmo ), CSPFT_INT, },
	{ "clipSize", WEF( iClipSize ), CSPFT_INT, },
	{ "shotCount", WEF( shotCount ), CSPFT_INT, },
	{ "sharedAmmoCapName", WEF( szSharedAmmoCapName ), CSPFT_STRING, },
	{ "sharedAmmoCap", WEF( iSharedAmmoCap ), CSPFT_INT, },
	{ "damage", WEF( damage ), CSPFT_INT, },
	{ "playerDamage", WEF( playerDamage ), CSPFT_INT, },
	{ "meleeDamage", WEF( iMeleeDamage ), CSPFT_INT, },
	{ "minDamage", WEF( minDamage ), CSPFT_INT, },
	{ "minPlayerDamage", WEF( minPlayerDamage ), CSPFT_INT, },
	{ "maxDamageRange", WEF( fMaxDamageRange ), CSPFT_FLOAT, },
	{ "minDamageRange", WEF( fMinDamageRange ), CSPFT_FLOAT, },
	{ "destabilizationBaseTime", WEF( destabilizationBaseTime ), CSPFT_FLOAT, },
	{ "destabilizationTimeReductionRatio", WEF( destabilizationTimeReductionRatio ), CSPFT_FLOAT, },
	{ "destabilizationAngleMax", WEF( destabilizationAngleMax ), CSPFT_FLOAT, },
	{ "destabilizeDistance", WEF( destabilizeDistance ), CSPFT_INT, },
	{ "fireDelay", WEF( iFireDelay ), CSPFT_MILLISECONDS, },
	{ "meleeDelay", WEF( iMeleeDelay ), CSPFT_MILLISECONDS, },
	{ "fireTime", WEF( iFireTime ), CSPFT_MILLISECONDS, },
	{ "rechamberTime", WEF( iRechamberTime ), CSPFT_MILLISECONDS, },
	{ "rechamberBoltTime", WEF( iRechamberBoltTime ), CSPFT_MILLISECONDS, },
	{ "holdFireTime", WEF( iHoldFireTime ), CSPFT_MILLISECONDS, },
	{ "meleeTime", WEF( iMeleeTime ), CSPFT_MILLISECONDS, },
	{ "reloadTime", WEF( iReloadTime ), CSPFT_MILLISECONDS, },
	{ "reloadEmptyTime", WEF( iReloadEmptyTime ), CSPFT_MILLISECONDS, },
	{ "reloadAddTime", WEF( iReloadAddTime ), CSPFT_MILLISECONDS, },
	{ "reloadStartTime", WEF( iReloadStartTime ), CSPFT_MILLISECONDS, },
	{ "reloadStartAddTime", WEF( iReloadStartAddTime ), CSPFT_MILLISECONDS, },
	{ "reloadEndTime", WEF( iReloadEndTime ), CSPFT_MILLISECONDS, },
	{ "dropTime", WEF( iDropTime ), CSPFT_MILLISECONDS, },
	{ "raiseTime", WEF( iRaiseTime ), CSPFT_MILLISECONDS, },
	{ "altDropTime", WEF( iAltDropTime ), CSPFT_MILLISECONDS, },
	{ "altRaiseTime", WEF( iAltRaiseTime ), CSPFT_MILLISECONDS, },
	{ "quickDropTime", WEF( quickDropTime ), CSPFT_MILLISECONDS, },
	{ "quickRaiseTime", WEF( quickRaiseTime ), CSPFT_MILLISECONDS, },
	{ "fuseTime", WEF( iFuseTime ), CSPFT_MILLISECONDS, },
	{ "autoAimRange", WEF( autoAimRange ), CSPFT_FLOAT, },
	{ "slowdownAimRange", WEF( slowdownAimRange ), CSPFT_FLOAT, },
	{ "slowdownAimRangeAds", WEF( slowdownAimRangeAds ), CSPFT_FLOAT, },
	{ "lockonAimRange", WEF( lockonAimRange ), CSPFT_FLOAT, },
	{ "lockonAimRangeAds", WEF( lockonAimRangeAds ), CSPFT_FLOAT, },
	{ "enemyCrosshairRange", WEF( enemyCrosshairRange ), CSPFT_FLOAT, },
	{ "moveSpeedScale", WEF( fMoveSpeedScale ), CSPFT_FLOAT, },
	{ "idleCrouchFactor", WEF( fIdleCrouchFactor ), CSPFT_FLOAT, },
	{ "idleProneFactor", WEF( fIdleProneFactor ), CSPFT_FLOAT, },
	{ "gunMaxPitch", WEF( fGunMaxPitch ), CSPFT_FLOAT, },
	{ "gunMaxYaw", WEF( fGunMaxYaw ), CSPFT_FLOAT, },
	{ "swayMaxAngle", WEF( swayMaxAngle ), CSPFT_FLOAT, },
	{ "swayLerpSpeed", WEF( swayLerpSpeed ), CSPFT_FLOAT, },
	{ "swayPitchScale", WEF( swayPitchScale ), CSPFT_FLOAT, },
	{ "swayYawScale", WEF( swayYawScale ), CSPFT_FLOAT, },
	{ "swayHorizScale", WEF( swayHorizScale ), CSPFT_FLOAT, },
	{ "swayVertScale", WEF( swayVertScale ), CSPFT_FLOAT, },
	{ "swayShellShockScale", WEF( swayShellShockScale ), CSPFT_FLOAT, },
	{ "adsSwayMaxAngle", WEF( adsSwayMaxAngle ), CSPFT_FLOAT, },
	{ "adsSwayLerpSpeed", WEF( adsSwayLerpSpeed ), CSPFT_FLOAT, },
	{ "adsSwayPitchScale", WEF( adsSwayPitchScale ), CSPFT_FLOAT, },
	{ "adsSwayYawScale", WEF( adsSwayYawScale ), CSPFT_FLOAT, },
	{ "adsSwayHorizScale", WEF( adsSwayHorizScale ), CSPFT_FLOAT, },
	{ "adsSwayVertScale", WEF( adsSwayVertScale ), CSPFT_FLOAT, },
	{ "rifleBullet", WEF( bRifleBullet ), CSPFT_QBOOLEAN, },
	{ "armorPiercing", WEF( armorPiercing ), CSPFT_QBOOLEAN, },
	{ "semiAuto", WEF( bSemiAuto ), CSPFT_QBOOLEAN, },
	{ "boltAction", WEF( bBoltAction ), CSPFT_QBOOLEAN, },
	{ "aimDownSight", WEF( bADSPositionInfo ), CSPFT_QBOOLEAN, },
	{ "rechamberWhileAds", WEF( bRechamberWhileAds ), CSPFT_QBOOLEAN, },
	{ "adsViewErrorMin", WEF( adsViewErrorMin ), CSPFT_FLOAT, },
	{ "adsViewErrorMax", WEF( adsViewErrorMax ), CSPFT_FLOAT, },
	{ "clipOnly", WEF( bClipOnly ), CSPFT_QBOOLEAN, },
	{ "cookOffHold", WEF( bCookOffHold ), CSPFT_QBOOLEAN, },
	{ "wideListIcon", WEF( bWideListIcon ), CSPFT_QBOOLEAN, },
	{ "adsFire", WEF( bADSFire ), CSPFT_QBOOLEAN, },
	{ "killIcon", WEF( killIcon ), CSPFT_STRING, },
	{ "wideKillIcon", WEF( wideKillIcon ), CSPFT_QBOOLEAN, },
	{ "flipKillIcon", WEF( flipKillIcon ), CSPFT_QBOOLEAN, },
	{ "noPartialReload", WEF( bNoPartialReload ), CSPFT_QBOOLEAN, },
	{ "segmentedReload", WEF( bSegmentedReload ), CSPFT_QBOOLEAN, },
	{ "reloadAmmoAdd", WEF( iReloadAmmoAdd ), CSPFT_INT, },
	{ "reloadStartAdd", WEF( iReloadStartAdd ), CSPFT_INT, },
	{ "altWeapon", WEF( szAltWeaponName ), CSPFT_STRING, },
	{ "dropAmmoMin", WEF( iDropAmmoMin ), CSPFT_INT, },
	{ "dropAmmoMax", WEF( iDropAmmoMax ), CSPFT_INT, },
	{ "explosionRadius", WEF( iExplosionRadius ), CSPFT_INT, },
	{ "explosionInnerDamage", WEF( iExplosionInnerDamage ), CSPFT_INT, },
	{ "explosionOuterDamage", WEF( iExplosionOuterDamage ), CSPFT_INT, },
	{ "projectileSpeed", WEF( iProjectileSpeed ), CSPFT_INT, },
	{ "projectileSpeedUp", WEF( iProjectileSpeedUp ), CSPFT_INT, },
	{ "projectileModel", WEF( szProjectileModel ), CSPFT_STRING, },
	{ "projExplosionType", WEF( projExplosion ), WFT_PROJ_EXPLOSION, },
	{ "projExplosionEffect", WEF( szProjExplosionEffect ), CSPFT_STRING, },
	{ "projExplosionSound", WEF( szProjExplosionSound ), CSPFT_STRING, },
	{ "projImpactExplode", WEF( bProjImpactExplode ), CSPFT_QBOOLEAN, },
	{ "parallelDefaultBounce", WEF( parallelDefaultBounce ), CSPFT_FLOAT, },
	{ "parallelBarkBounce", WEF( parallelBarkBounce ), CSPFT_FLOAT, },
	{ "parallelBrickBounce", WEF( parallelBrickBounce ), CSPFT_FLOAT, },
	{ "parallelCarpetBounce", WEF( parallelCarpetBounce ), CSPFT_FLOAT, },
	{ "parallelClothBounce", WEF( parallelClothBounce ), CSPFT_FLOAT, },
	{ "parallelConcreteBounce", WEF( parallelConcreteBounce ), CSPFT_FLOAT, },
	{ "parallelDirtBounce", WEF( parallelDirtBounce ), CSPFT_FLOAT, },
	{ "parallelFleshBounce", WEF( parallelFleshBounce ), CSPFT_FLOAT, },
	{ "parallelFoliageBounce", WEF( parallelFoliageBounce ), CSPFT_FLOAT, },
	{ "parallelGlassBounce", WEF( parallelGlassBounce ), CSPFT_FLOAT, },
	{ "parallelGrassBounce", WEF( parallelGrassBounce ), CSPFT_FLOAT, },
	{ "parallelGravelBounce", WEF( parallelGravelBounce ), CSPFT_FLOAT, },
	{ "parallelIceBounce", WEF( parallelIceBounce ), CSPFT_FLOAT, },
	{ "parallelMetalBounce", WEF( parallelMetalBounce ), CSPFT_FLOAT, },
	{ "parallelMudBounce", WEF( parallelMudBounce ), CSPFT_FLOAT, },
	{ "parallelPaperBounce", WEF( parallelPaperBounce ), CSPFT_FLOAT, },
	{ "parallelPlasterBounce", WEF( parallelPlasterBounce ), CSPFT_FLOAT, },
	{ "parallelRockBounce", WEF( parallelRockBounce ), CSPFT_FLOAT, },
	{ "parallelSandBounce", WEF( parallelSandBounce ), CSPFT_FLOAT, },
	{ "parallelSnowBounce", WEF( parallelSnowBounce ), CSPFT_FLOAT, },
	{ "parallelWaterBounce", WEF( parallelWaterBounce ), CSPFT_FLOAT, },
	{ "parallelWoodBounce", WEF( parallelWoodBounce ), CSPFT_FLOAT, },
	{ "parallelAsphaltBounce", WEF( parallelAsphaltBounce ), CSPFT_FLOAT, },
	{ "perpendicularDefaultBounce", WEF( perpendicularDefaultBounce ), CSPFT_FLOAT, },
	{ "perpendicularBarkBounce", WEF( perpendicularBarkBounce ), CSPFT_FLOAT, },
	{ "perpendicularBrickBounce", WEF( perpendicularBrickBounce ), CSPFT_FLOAT, },
	{ "perpendicularCarpetBounce", WEF( perpendicularCarpetBounce ), CSPFT_FLOAT, },
	{ "perpendicularClothBounce", WEF( perpendicularClothBounce ), CSPFT_FLOAT, },
	{ "perpendicularConcreteBounce", WEF( perpendicularConcreteBounce ), CSPFT_FLOAT, },
	{ "perpendicularDirtBounce", WEF( perpendicularDirtBounce ), CSPFT_FLOAT, },
	{ "perpendicularFleshBounce", WEF( perpendicularFleshBounce ), CSPFT_FLOAT, },
	{ "perpendicularFoliageBounce", WEF( perpendicularFoliageBounce ), CSPFT_FLOAT, },
	{ "perpendicularGlassBounce", WEF( perpendicularGlassBounce ), CSPFT_FLOAT, },
	{ "perpendicularGrassBounce", WEF( perpendicularGrassBounce ), CSPFT_FLOAT, },
	{ "perpendicularGravelBounce", WEF( perpendicularGravelBounce ), CSPFT_FLOAT, },
	{ "perpendicularIceBounce", WEF( perpendicularIceBounce ), CSPFT_FLOAT, },
	{ "perpendicularMetalBounce", WEF( perpendicularMetalBounce ), CSPFT_FLOAT, },
	{ "perpendicularMudBounce", WEF( perpendicularMudBounce ), CSPFT_FLOAT, },
	{ "perpendicularPaperBounce", WEF( perpendicularPaperBounce ), CSPFT_FLOAT, },
	{ "perpendicularPlasterBounce", WEF( perpendicularPlasterBounce ), CSPFT_FLOAT, },
	{ "perpendicularRockBounce", WEF( perpendicularRockBounce ), CSPFT_FLOAT, },
	{ "perpendicularSandBounce", WEF( perpendicularSandBounce ), CSPFT_FLOAT, },
	{ "perpendicularSnowBounce", WEF( perpendicularSnowBounce ), CSPFT_FLOAT, },
	{ "perpendicularWaterBounce", WEF( perpendicularWaterBounce ), CSPFT_FLOAT, },
	{ "perpendicularWoodBounce", WEF( perpendicularWoodBounce ), CSPFT_FLOAT, },
	{ "perpendicularAsphaltBounce", WEF( perpendicularAsphaltBounce ), CSPFT_FLOAT, },
	{ "projTrailEffect", WEF( szProjTrailEffect ), CSPFT_STRING, },
	{ "projectileDLight", WEF( iProjectileDLight ), CSPFT_INT, },
	{ "projectileRed", WEF( projectileRed ), CSPFT_FLOAT, },
	{ "projectileGreen", WEF( projectileGreen ), CSPFT_FLOAT, },
	{ "projectileBlue", WEF( projectileBlue ), CSPFT_FLOAT, },
	{ "adsTransInTime", WEF( iAdsTransInTime ), CSPFT_MILLISECONDS, },
	{ "adsTransOutTime", WEF( iAdsTransOutTime ), CSPFT_MILLISECONDS, },
	{ "adsIdleAmount", WEF( fAdsIdleAmount ), CSPFT_FLOAT, },
	{ "adsIdleSpeed", WEF( adsIdleSpeed ), CSPFT_FLOAT, },
	{ "adsZoomFov", WEF( fAdsZoomFov ), CSPFT_FLOAT, },
	{ "adsZoomInFrac", WEF( fAdsZoomInFrac ), CSPFT_FLOAT, },
	{ "adsZoomOutFrac", WEF( fAdsZoomOutFrac ), CSPFT_FLOAT, },
	{ "adsOverlayShader", WEF( szOverlayMaterial ), CSPFT_STRING, },
	{ "adsOverlayReticle", WEF( overlayReticle ), WFT_OVERLAYRETICLE, },
	{ "adsOverlayWidth", WEF( overlayWidth ), CSPFT_FLOAT, },
	{ "adsOverlayHeight", WEF( overlayHeight ), CSPFT_FLOAT, },
	{ "adsBobFactor", WEF( fAdsBobFactor ), CSPFT_FLOAT, },
	{ "adsViewBobMult", WEF( fAdsViewBobMult ), CSPFT_FLOAT, },
	{ "adsAimPitch", WEF( fAdsAimPitch ), CSPFT_FLOAT, },
	{ "adsCrosshairInFrac", WEF( fAdsCrosshairInFrac ), CSPFT_FLOAT, },
	{ "adsCrosshairOutFrac", WEF( fAdsCrosshairOutFrac ), CSPFT_FLOAT, },
	{ "adsReloadTransTime", WEF( iPositionReloadTransTime ), CSPFT_MILLISECONDS, },
	{ "adsGunKickReducedKickBullets", WEF( adsGunKickReducedKickBullets ), CSPFT_INT, },
	{ "adsGunKickReducedKickPercent", WEF( adsGunKickReducedKickPercent ), CSPFT_FLOAT, },
	{ "adsGunKickPitchMin", WEF( fAdsGunKickPitchMin ), CSPFT_FLOAT, },
	{ "adsGunKickPitchMax", WEF( fAdsGunKickPitchMax ), CSPFT_FLOAT, },
	{ "adsGunKickYawMin", WEF( fAdsGunKickYawMin ), CSPFT_FLOAT, },
	{ "adsGunKickYawMax", WEF( fAdsGunKickYawMax ), CSPFT_FLOAT, },
	{ "adsGunKickAccel", WEF( fAdsGunKickAccel ), CSPFT_FLOAT, },
	{ "adsGunKickSpeedMax", WEF( fAdsGunKickSpeedMax ), CSPFT_FLOAT, },
	{ "adsGunKickSpeedDecay", WEF( fAdsGunKickSpeedDecay ), CSPFT_FLOAT, },
	{ "adsGunKickStaticDecay", WEF( fAdsGunKickStaticDecay ), CSPFT_FLOAT, },
	{ "adsViewKickPitchMin", WEF( fAdsViewKickPitchMin ), CSPFT_FLOAT, },
	{ "adsViewKickPitchMax", WEF( fAdsViewKickPitchMax ), CSPFT_FLOAT, },
	{ "adsViewKickYawMin", WEF( fAdsViewKickYawMin ), CSPFT_FLOAT, },
	{ "adsViewKickYawMax", WEF( fAdsViewKickYawMax ), CSPFT_FLOAT, },
	{ "adsViewKickCenterSpeed", WEF( fAdsViewKickCenterSpeed ), CSPFT_FLOAT, },
	{ "adsSpread", WEF( fAdsSpread ), CSPFT_FLOAT, },
	{ "hipSpreadStandMin", WEF( fHipSpreadStandMin ), CSPFT_FLOAT, },
	{ "hipSpreadDuckedMin", WEF( fHipSpreadDuckedMin ), CSPFT_FLOAT, },
	{ "hipSpreadProneMin", WEF( fHipSpreadProneMin ), CSPFT_FLOAT, },
	{ "hipSpreadMax", WEF( hipSpreadStandMax ), CSPFT_FLOAT, },
	{ "hipSpreadDuckedMax", WEF( hipSpreadDuckedMax ), CSPFT_FLOAT, },
	{ "hipSpreadProneMax", WEF( hipSpreadProneMax ), CSPFT_FLOAT, },
	{ "hipSpreadDecayRate", WEF( fHipSpreadDecayRate ), CSPFT_FLOAT, },
	{ "hipSpreadFireAdd", WEF( fHipSpreadFireAdd ), CSPFT_FLOAT, },
	{ "hipSpreadTurnAdd", WEF( fHipSpreadTurnAdd ), CSPFT_FLOAT, },
	{ "hipSpreadMoveAdd", WEF( fHipSpreadMoveAdd ), CSPFT_FLOAT, },
	{ "hipSpreadDuckedDecay", WEF( fHipSpreadDuckedDecay ), CSPFT_FLOAT, },
	{ "hipSpreadProneDecay", WEF( fHipSpreadProneDecay ), CSPFT_FLOAT, },
	{ "hipReticleSidePos", WEF( fHipReticleSidePos ), CSPFT_FLOAT, },
	{ "hipIdleAmount", WEF( fHipIdleAmount ), CSPFT_FLOAT, },
	{ "hipIdleSpeed", WEF( hipIdleSpeed ), CSPFT_FLOAT, },
	{ "hipGunKickReducedKickBullets", WEF( hipGunKickReducedKickBullets ), CSPFT_INT, },
	{ "hipGunKickReducedKickPercent", WEF( hipGunKickReducedKickPercent ), CSPFT_FLOAT, },
	{ "hipGunKickPitchMin", WEF( fHipGunKickPitchMin ), CSPFT_FLOAT, },
	{ "hipGunKickPitchMax", WEF( fHipGunKickPitchMax ), CSPFT_FLOAT, },
	{ "hipGunKickYawMin", WEF( fHipGunKickYawMin ), CSPFT_FLOAT, },
	{ "hipGunKickYawMax", WEF( fHipGunKickYawMax ), CSPFT_FLOAT, },
	{ "hipGunKickAccel", WEF( fHipGunKickAccel ), CSPFT_FLOAT, },
	{ "hipGunKickSpeedMax", WEF( fHipGunKickSpeedMax ), CSPFT_FLOAT, },
	{ "hipGunKickSpeedDecay", WEF( fHipGunKickSpeedDecay ), CSPFT_FLOAT, },
	{ "hipGunKickStaticDecay", WEF( fHipGunKickStaticDecay ), CSPFT_FLOAT, },
	{ "hipViewKickPitchMin", WEF( fHipViewKickPitchMin ), CSPFT_FLOAT, },
	{ "hipViewKickPitchMax", WEF( fHipViewKickPitchMax ), CSPFT_FLOAT, },
	{ "hipViewKickYawMin", WEF( fHipViewKickYawMin ), CSPFT_FLOAT, },
	{ "hipViewKickYawMax", WEF( fHipViewKickYawMax ), CSPFT_FLOAT, },
	{ "hipViewKickCenterSpeed", WEF( fHipViewKickCenterSpeed ), CSPFT_FLOAT, },
	{ "leftArc", WEF( leftArc ), CSPFT_FLOAT, },
	{ "rightArc", WEF( rightArc ), CSPFT_FLOAT, },
	{ "topArc", WEF( topArc ), CSPFT_FLOAT, },
	{ "bottomArc", WEF( bottomArc ), CSPFT_FLOAT, },
	{ "accuracy", WEF( accuracy ), CSPFT_FLOAT, },
	{ "aiSpread", WEF( aiSpread ), CSPFT_FLOAT, },
	{ "playerSpread", WEF( playerSpread ), CSPFT_FLOAT, },
	{ "maxVertTurnSpeed", WEF( maxVertTurnSpeed ), CSPFT_FLOAT, },
	{ "maxHorTurnSpeed", WEF( maxHorTurnSpeed ), CSPFT_FLOAT, },
	{ "minVertTurnSpeed", WEF( minVertTurnSpeed ), CSPFT_FLOAT, },
	{ "minHorTurnSpeed", WEF( minHorTurnSpeed ), CSPFT_FLOAT, },
	{ "pitchConvergenceTime", WEF( pitchConvergenceTime ), CSPFT_FLOAT, },
	{ "yawConvergenceTime", WEF( yawConvergenceTime ), CSPFT_FLOAT, },
	{ "suppressionTime", WEF( suppressTime ), CSPFT_FLOAT, },
	{ "maxRange", WEF( maxRange ), CSPFT_FLOAT, },
	{ "animHorRotateInc", WEF( fAnimHorRotateInc ), CSPFT_FLOAT, },
	{ "playerPositionDist", WEF( fPlayerPositionDist ), CSPFT_FLOAT, },
	{ "stance", WEF( stance ), WFT_STANCE, },
	{ "useHintString", WEF( szUseHintString ), CSPFT_STRING, },
	{ "dropHintString", WEF( dropHintString ), CSPFT_STRING, },
	{ "horizViewJitter", WEF( horizViewJitter ), CSPFT_FLOAT, },
	{ "vertViewJitter", WEF( vertViewJitter ), CSPFT_FLOAT, },
	{ "fightDist", WEF( fightDist ), CSPFT_FLOAT, },
	{ "maxDist", WEF( maxDist ), CSPFT_FLOAT, },
	{ "aiVsAiAccuracyGraph", WEF( aiVsAiAccuracyGraph ), CSPFT_STRING, },
	{ "aiVsPlayerAccuracyGraph", WEF( aiVsPlayerAccuracyGraph ), CSPFT_STRING, },
	{ "locNone", WEF( locNone ), CSPFT_FLOAT, },
	{ "locHelmet", WEF( locHelmet ), CSPFT_FLOAT, },
	{ "locHead", WEF( locHead ), CSPFT_FLOAT, },
	{ "locNeck", WEF( locNeck ), CSPFT_FLOAT, },
	{ "locTorsoUpper", WEF( locTorsoUpper ), CSPFT_FLOAT, },
	{ "locTorsoLower", WEF( locTorsoLower ), CSPFT_FLOAT, },
	{ "locRightArmUpper", WEF( locRightArmUpper ), CSPFT_FLOAT, },
	{ "locRightArmLower", WEF( locRightArmLower ), CSPFT_FLOAT, },
	{ "locRightHand", WEF( locRightHand ), CSPFT_FLOAT, },
	{ "locLeftArmUpper", WEF( locLeftArmUpper ), CSPFT_FLOAT, },
	{ "locLeftArmLower", WEF( locLeftArmLower ), CSPFT_FLOAT, },
	{ "locLeftHand", WEF( locLeftHand ), CSPFT_FLOAT, },
	{ "locRightLegUpper", WEF( locRightLegUpper ), CSPFT_FLOAT, },
	{ "locRightLegLower", WEF( locRightLegLower ), CSPFT_FLOAT, },
	{ "locRightFoot", WEF( locRightFoot ), CSPFT_FLOAT, },
	{ "locLeftLegUpper", WEF( locLeftLegUpper ), CSPFT_FLOAT, },
	{ "locLeftLegLower", WEF( locLeftLegLower ), CSPFT_FLOAT, },
	{ "locLeftFoot", WEF( locLeftFoot ), CSPFT_FLOAT, },
	{ "locGun", WEF( locGun ), CSPFT_FLOAT, },
	{ "fireRumble", WEF( fireRumble ), CSPFT_STRING, },
	{ "meleeImpactRumble", WEF( meleeImpactRumble ), CSPFT_STRING, },
};

const char *BG_GetWeaponTypeName( int type )
{
	return szWeapTypeNames[type];
}

int BG_GetWeaponSlotForName( const char *pszSlotName )
{
	int slot;

	for ( slot = WEAPSLOT_NONE; slot < WEAPSLOT_NUM; slot++ )
	{
		if ( !strcasecmp(pszSlotName, szWeapSlotNames[slot]) )
		{
			return slot;
		}
	}

	return WEAPSLOT_NONE;
}

const char *BG_GetWeaponSlotNameForIndex( int iSlot )
{
	assert( iSlot >= WEAPSLOT_NONE && iSlot < WEAPSLOT_NUM );
	return szWeapSlotNames[iSlot];
}

#ifdef COD2SP
#else
void BG_LoadWeaponStrings()
{
	for ( int i = 0; i < g_playerAnimTypeNamesCount; i++ )
	{
		BG_InitWeaponString(i, g_playerAnimTypeNames[i]);
	}
}

#endif
void BG_LoadPlayerAnimTypes()
{
#ifdef COD2SP
	g_playerAnimTypeNames[0] = "none";
	g_playerAnimTypeNamesCount = 1;
#else
	const char *buftrav;
	const char *token;
	char buf[4096];
	fileHandle_t f;
	int len;

	g_playerAnimTypeNamesCount = 0;

	len = FS_FOpenFileByMode("mp/playeranimtypes.txt", &f, FS_READ);

	if ( len < 0 )
	{
		Com_Error(ERR_DROP, "\x15" "Couldn't load file '%s'", "mp/playeranimtypes.txt");
	}

	if ( len >= sizeof(buf) )
	{
		FS_FCloseFile(f);
		Com_Error(ERR_DROP, "\x15" "'%s' max size exceeded", "mp/playeranimtypes.txt");
	}

	FS_Read(buf, len, f);
	buf[len] = 0;

	FS_FCloseFile(f);
	buftrav = buf;

	Com_BeginParseSession("BG_AnimParseAnimScript");

	while ( 1 )
	{
		token = Com_Parse(&buftrav);

		if ( !token || !token[0] )
		{
			break;
		}

		if ( g_playerAnimTypeNamesCount >= 64u )
		{
			Com_Error(ERR_DROP, "\x15" "Player anim type array size exceeded");
		}

		g_playerAnimTypeNames[g_playerAnimTypeNamesCount] = (const char *)Hunk_AllocLowInternal(strlen(token) + 1);
		strcpy((char *)g_playerAnimTypeNames[g_playerAnimTypeNamesCount], token);
		g_playerAnimTypeNamesCount++;
	}

	Com_EndParseSession();
#endif
}

static int Weapon_GetStringArrayIndex( const char *value, const char **stringArray, int arraySize )
{
	assert(value);
	assert(stringArray);

	for ( int arrayIndex = 0; arrayIndex < arraySize; arrayIndex++ )
	{
		if ( !strcasecmp(value, stringArray[arrayIndex]) )
		{
			return arrayIndex;
		}
	}

	return -1;
}

static qboolean BG_ParseWeaponDefSpecificFieldType( unsigned char *pStruct, const char *pValue, int iFieldType )
{
	WeaponDef *weapDef;
	int index;

	assert(pStruct);
	assert(pValue);

	weapDef = (WeaponDef *)pStruct;

	switch ( iFieldType )
	{
	case WFT_WEAPONTYPE:
		index = Weapon_GetStringArrayIndex(pValue, szWeapTypeNames, ARRAY_COUNT(szWeapTypeNames));
		if ( index < 0 )
			Com_Error(ERR_DROP, "\x15" "Unknown weapon type \"%s\" in \"%s\"\n", pValue, weapDef->szInternalName);
		weapDef->weapType = index;
		break;

	case WFT_WEAPONCLASS:
		index = Weapon_GetStringArrayIndex(pValue, szWeapClassNames, ARRAY_COUNT(szWeapClassNames));
		if ( index < 0 )
			Com_Error(ERR_DROP, "\x15" "Unknown weapon class \"%s\" in \"%s\"\n", pValue, weapDef->szInternalName);
		weapDef->weapClass = index;
		break;

	case WFT_OVERLAYRETICLE:
		index = Weapon_GetStringArrayIndex(pValue, szWeapOverlayReticleNames, ARRAY_COUNT(szWeapOverlayReticleNames));
		if ( index < 0 )
			Com_Error(ERR_DROP, "\x15" "Unknown weapon overlay reticle \"%s\" in \"%s\"\n", pValue, weapDef->szInternalName);
		weapDef->overlayReticle = (weapOverlayReticle_t)index;
		break;

	case WFT_SLOT:
		index = Weapon_GetStringArrayIndex(pValue, szWeapSlotNames, ARRAY_COUNT(szWeapSlotNames));
		if ( index < 0 )
			Com_Error(ERR_DROP, "\x15" "Unknown weapon slot \"%s\" in \"%s\"\n", pValue, weapDef->szInternalName);
		weapDef->weapSlot = (weapSlot_t)index;
		break;

	case WFT_STANCE:
		index = Weapon_GetStringArrayIndex(pValue, szWeapStanceNames, ARRAY_COUNT(szWeapStanceNames));
		if ( index < 0 )
			Com_Error(ERR_DROP, "\x15" "Unknown weapon stance \"%s\" in \"%s\"\n", pValue, weapDef->szInternalName);
		weapDef->stance = index;
		break;

	case WFT_PROJ_EXPLOSION:
		index = Weapon_GetStringArrayIndex(pValue, szProjectileExplosionNames, ARRAY_COUNT(szProjectileExplosionNames));
		if ( index < 0 )
			Com_Error(ERR_DROP, "\x15" "Unknown projectile explosion \"%s\" in \"%s\"\n", pValue, weapDef->szInternalName);
		weapDef->projExplosion = index;
		break;

	case WFT_OFFHAND_CLASS:
		index = Weapon_GetStringArrayIndex(pValue, offhandClassNames, ARRAY_COUNT(offhandClassNames));
		if ( index < 0 )
			Com_Error(ERR_DROP, "\x15" "Unknown offhand class \"%s\" in \"%s\"\n", pValue, weapDef->szInternalName);
		weapDef->offhandClass = index;
		break;

	case WFT_ANIMTYPE:
		index = Weapon_GetStringArrayIndex(pValue, g_playerAnimTypeNames, g_playerAnimTypeNamesCount);
		if ( index < 0 )
			Com_Error(ERR_DROP, "\x15" "Unknown playerAnimType \"%s\" in \"%s\"\n", pValue, weapDef->szInternalName);
		weapDef->playerAnimType = index;
		break;

	default:
		Com_Error(ERR_DROP, "\x15" "Bad field type %i in %s\n", iFieldType, weapDef->szInternalName);
		return qfalse;
	}

	return qtrue;
}

static void BG_SetupTransitionTimes( WeaponDef *weapDef )
{
	const float DEFAULT_ADS_TRANS_IN_TIME = 300;
	const float DEFAULT_ADS_TRANS_OUT_TIME = 500;

	if ( weapDef->iAdsTransInTime > 0 )
		weapDef->fOOPosAnimLength[0] = 1.0f / weapDef->iAdsTransInTime;
	else
		weapDef->fOOPosAnimLength[0] = 1.0f / DEFAULT_ADS_TRANS_IN_TIME;

	if ( weapDef->iAdsTransOutTime > 0 )
		weapDef->fOOPosAnimLength[1] = 1.0f / weapDef->iAdsTransOutTime;
	else
		weapDef->fOOPosAnimLength[1] = 1.0f / DEFAULT_ADS_TRANS_OUT_TIME;
}

static void BG_CheckWeaponDamageRanges( WeaponDef *weapDef )
{
	const int MAX_DAMAGE_RANGE = 999999;

	if ( weapDef->fMaxDamageRange <= 0.0f )
		weapDef->fMaxDamageRange = MAX_DAMAGE_RANGE;

	if ( weapDef->fMinDamageRange <= 0.0f )
		weapDef->fMinDamageRange = 999999.12;
}

static void BG_CheckProjectileValues( WeaponDef *weapDef )
{
	assert(weapDef->weapType == WEAPTYPE_PROJECTILE);

	if ( (float)weapDef->iProjectileSpeed <= 0 )
	{
		Com_Error(ERR_DROP, "Projectile speed for WeapType %s must be greater than 0.0", weapDef->szDisplayName);
	}

	if ( weapDef->destabilizationAngleMax >= 45 || weapDef->destabilizationAngleMax < 0 )
	{
		Com_Error(ERR_DROP, "Destabilization angle for for WeapType %s must be between 0 and 45 degrees", weapDef->szDisplayName);
	}

	if ( weapDef->destabilizationBaseTime <= 0 )
	{
		Com_Error(ERR_DROP, "Destabilization base time for for WeapType %s must be positive", weapDef->szDisplayName);
	}

	if ( weapDef->destabilizationTimeReductionRatio <= 0 )
	{
		Com_Error(ERR_DROP, "Destabilization reduction ratio for for WeapType %s must be positive", weapDef->szDisplayName);
	}
}

void SetConfigString(char **ppszConfigString, const char *pszKeyValue)
{
	char *dest;

	if ( !*pszKeyValue )
	{
		*ppszConfigString = "";
	}
	else
	{
		dest = (char *)Hunk_AllocLowAlignInternal(strlen(pszKeyValue) + 1, 1);
		strcpy(dest, pszKeyValue);
		*ppszConfigString = dest;
	}
}

void SetConfigString2(unsigned char *pMember, const char *pszKeyValue)
{
	SetConfigString((char **)pMember, pszKeyValue);
}

static void InitWeaponDef( WeaponDef *weapDef )
{
	int iField;
	const cspField_t *pField;

	weapDef->szInternalName = "";

	for ( iField = 0, pField = weaponDefFields; iField < (int)ARRAY_COUNT(weaponDefFields); iField++, pField++ )
	{
		switch ( pField->iFieldType )
		{
		case CSPFT_STRING:
			*(const char **)((char *)&weapDef->szInternalName + pField->iOffset) = "";
			break;
		}
	}
}

WeaponDef* BG_LoadWeaponDefInternal( const char *folder, const char *name )
{
#define IDENT "WEAPONFILE"
	int len;
	char szFileName[MAX_QPATH];
	char szBuffer[8192];
	WeaponDef *weapDef;
	fileHandle_t f;
	const char *ident;
	int n;

	ident = IDENT;
	n = strlen(ident);
	weapDef = (WeaponDef *)Hunk_AllocLowInternal(sizeof(WeaponDef));

	InitWeaponDef(weapDef);
	Com_sprintf(szFileName, sizeof(szFileName), "weapons/%s/%s", folder, name);

	len = FS_FOpenFileByMode(szFileName, &f, FS_READ);

	if ( len < 0 )
	{
		Com_Printf("^3WARNING: Could not load weapon file '%s'\n", szFileName);
		return NULL;
	}

	FS_Read(szBuffer, n, f);
	szBuffer[n] = 0;

	if ( strncmp(szBuffer, ident, n) )
	{
		Com_Printf("^3WARNING: \"%s\" does not appear to be a weapon file\n", szFileName);
		FS_FCloseFile(f);
		return NULL;
	}

	if ( len - n >= 0x2000 )
	{
		Com_Printf("^3WARNING: \"%s\" Is too long of a weapon file to parse\n", szFileName);
		FS_FCloseFile(f);
		return NULL;
	}

	memset(szBuffer, 0, sizeof(szBuffer));

	FS_Read(szBuffer, len - n, f);
	szBuffer[len - n] = 0;

	FS_FCloseFile(f);

	if ( !Info_Validate(szBuffer) )
	{
		Com_Printf("^3WARNING: \"%s\" is not a valid weapon file\n", szFileName);
		return NULL;
	}

	SetConfigString((char **)&weapDef->szInternalName, name);

	if ( !ParseConfigStringToStruct( (unsigned char *)weapDef, weaponDefFields, ARRAY_COUNT(weaponDefFields), szBuffer, WFT_NUM_FIELD_TYPES, BG_ParseWeaponDefSpecificFieldType, SetConfigString2) )
	{
		return NULL;
	}

	BG_SetupTransitionTimes(weapDef);
	BG_CheckWeaponDamageRanges(weapDef);

	if ( weapDef->enemyCrosshairRange > 15000.0f )
	{
		Com_Error(ERR_DROP, "Enemy crosshair ranges should be less than %f ", 15000.0);
	}

	if ( weapDef->weapType == WEAPTYPE_PROJECTILE )
	{
		BG_CheckProjectileValues(weapDef);
	}

	if ( !G_ParseWeaponAccurayGraphs(weapDef) )
	{
		return NULL;
	}

	I_strlwr(weapDef->szAmmoName);
	I_strlwr(weapDef->szClipName);

	return weapDef;
}

WeaponDef *BG_LoadDefaultWeaponDef()
{
	WeaponDef *weapDef;

	weapDef = &bg_defaultWeaponDefs;

	InitWeaponDef(weapDef);

	weapDef->szInternalName = "none";

	weapDef->accuracyGraphName[0] = "noweapon.accu";
	weapDef->accuracyGraphName[1] = "noweapon.accu";

	G_ParseWeaponAccurayGraphs(weapDef);

	return weapDef;
}
