#include "../qcommon/qcommon.h"
#include "bg_public.h"

int BG_WeaponShotCount( int weapIndex );
qboolean BG_SetPlayerWeaponForSlot( playerState_t *ps, int slot, int weaponIndex );


#ifdef DEDICATED
int bg_iNumWeapons;
WeaponDef *bg_weaponDefs[MAX_WEAPONS];
int bg_weapons_unreferenced;	// original name unknown

WeaponDef *bg_weapAmmoTypes[MAX_WEAPONS];
int bg_iNumAmmoTypes;

WeaponDef *bg_sharedAmmoCaps[MAX_WEAPONS];
int bg_iNumSharedAmmoCaps;

WeaponDef *bg_weapClips[MAX_WEAPONS];
int bg_iNumWeapClips;
#else
#ifndef COD2SP
int bg_weapons_unused = 0;
#endif
int bg_iNumWeapons = 0;
static WeaponDef *bg_weaponDefs[MAX_WEAPONS];

static WeaponDef *bg_weapAmmoTypes[MAX_WEAPONS];
static int bg_iNumAmmoTypes;
#ifdef COD2SP
// original name unknown
int bwpUnref4;
#endif
int marker_bg_weapons;

static WeaponDef *bg_sharedAmmoCaps[MAX_WEAPONS];
static int bg_iNumSharedAmmoCaps;

static WeaponDef *bg_weapClips[MAX_WEAPONS];
static int bg_iNumWeapClips;
#endif

WeaponDef *BG_GetWeaponDef( int iWeapon );
int BG_GetNumWeapons();
#ifdef COD2SP
int BG_GetWeaponIndexForName( const char *name, void (*regWeap)(int) );
#else
int BG_GetWeaponIndexForName( const char *name, int (*regWeap)(int) );
#endif
int CG_GetWeaponIndexForName( const char *name );
int BG_GetFirstEquippedOffhand( const playerState_t *ps, int offhandSlot );
int BG_IsPlayerWeaponInSlot( playerState_t *pPS, int iWeaponIndex, qboolean bAnyMode );
int BG_ClipForWeapon( int weapon );
int BG_AmmoForWeapon( int weapon );
int BG_WeaponIsClipOnly( int weapon );
int BG_WeaponAmmo( const playerState_t *ps, int weapon );
void PM_Weapon_Idle( playerState_t *ps );
void PM_ExitBinocularsQuick( playerState_t *ps );
WeaponDef *BG_LoadWeaponDef( const char *folder, const char *name );

void BG_ShutdownWeaponDefFiles();
void BG_FillInWeaponItems( int weapIndex );
#ifdef COD2SP
void BG_FillInAmmoItems( void (*regWeap)(int) );
#else
void BG_FillInAmmoItems( int (*regWeap)(int) );
#endif
void BG_SetupAmmoIndexes( int weapIndex );
void BG_SetupSharedAmmoIndexes( int weapIndex );
void BG_SetupClipIndexes( int weapIndex );
#ifdef COD2SP
void BG_SetupWeaponAlts( int weapIndex, void (*regWeap)(int) );
#else
void BG_SetupWeaponAlts( int weapIndex, int (*regWeap)(int) );
#endif
void BG_ClearWeaponDef();
void BG_SetupWeaponIndex( int weapIndex );
#ifdef COD2SP
int BG_SetupWeaponDef( WeaponDef *weapDef, void (*regWeap)(int) );
#else
int BG_SetupWeaponDef( WeaponDef *weapDef, int (*regWeap)(int) );
#endif
void BG_FillInAllWeaponItems();
void PM_StartWeaponAnim( playerState_t *ps, int anim );
void PM_ContinueWeaponAnim( playerState_t *ps, int anim );
WeaponDef *BG_GetWeaponDef( int iWeapon );
void CG_SetWeaponDefToDefaultWeapon( int iWeapon );
int BG_GetNumWeapons();
int BG_GetNumAmmoTypes();
int BG_GetAmmoTypeMax( int iAmmoIndex );
int BG_GetNumAmmoClips();
int BG_GetAmmoClipSize( int iClipIndex );
int BG_GetSharedAmmoCapSize( int iAmmoIndex );
const char *BG_GetSharedAmmoCapName( int iAmmoIndex );
const char *BG_GetAmmoTypeName( int iAmmoIndex );
const char *BG_GetAmmoClipName( int iClipIndex );
int BG_GetAmmoTypeForName( const char *name );
int BG_GetAmmoClipForName( const char *name );
int BG_FindWeaponIndexForName( const char *name );
#ifdef COD2SP
int BG_GetWeaponIndexForName( const char *name, void (*regWeap)(int) );
#else
int BG_GetWeaponIndexForName( const char *name, int (*regWeap)(int) );
int CG_GetWeaponIndexForName( const char *name );
#endif
int BG_GetBinocularWeaponIndex();
int BG_GetViewmodelWeaponIndex( const playerState_t *ps );
int BG_GetFirstAvailableOffhand( const playerState_t *ps, int offhandSlot );
int BG_GetFirstEquippedOffhand( const playerState_t *ps, int offhandSlot );
qboolean BG_IsAimDownSightWeapon( int iWeapon );
bool BG_ValidateWeaponNumber( int weaponIndex );
bool BG_DoesWeaponRequireSlot( int weaponIndex );
bool BG_IsAnyEmptyPrimaryWeaponSlot( const playerState_t *ps );
bool BG_IsWeaponValid( const playerState_t *ps, int weaponIndex );
bool BG_DoesWeaponNeedSlot( int weapIndex );
int BG_TakePlayerWeapon( playerState_t *pPS, int iWeaponIndex );
int BG_IsPlayerWeaponInSlot( playerState_t *pPS, int iWeaponIndex, qboolean bAnyMode );
int BG_GetEmptySlotForWeapon( playerState_t *pPS, int iWeaponIndex );
int BG_GetStackSlotForWeapon( const playerState_t *pPS, int iWeaponIndex, unsigned int preferedSlot );
int BG_GetMaxPickupableAmmo( const playerState_t *ps, int weaponIndex );
int BG_GetTotalAmmoReserve( const playerState_t *ps, int weaponIndex );
void BG_GetSpreadForWeapon( const playerState_t *ps, int weaponIndex, float *minSpread, float *maxSpread );
bool PM_IsBinocularADSAllowed( int iWeaponState );
bool PM_IsAdsAllowed( playerState_t *ps, pml_t *pml );
int PM_IsBinocularsADS( const playerState_t *ps );
void PM_UpdateAimDownSightFlag( pmove_t *pm, pml_t *pml );
void PM_ExitAimDownSight( playerState_t *ps );
void PM_UpdateAimDownSightLerp( pmove_t *pm, pml_t *pml );
void PM_StartHoldBreath( playerState_t *ps );
void PM_EndHoldBreath( playerState_t *ps );
void PM_HoldBreathFire( playerState_t *ps );
void PM_UpdateHoldBreath( pmove_t *pm, pml_t *pml );
qboolean PM_InteruptWeaponWithProneMove( playerState_t *ps );
int BG_ClipForWeapon( int weapon );
int BG_AmmoForWeapon( int weapon );
int BG_WeaponIsClipOnly( int weapon );
int BG_WeaponAmmo( const playerState_t *ps, int weapon );
void PM_ReloadClip( playerState_t *ps );
void PM_WeaponUseAmmo( playerState_t *ps, int weaponIndex, int amount );
int PM_WeaponAmmoAvailable( playerState_t *ps );
qboolean PM_WeaponClipEmpty( playerState_t *ps );
void PM_Weapon_FinishRechamber( playerState_t *ps );
qboolean PM_Weapon_CheckForRechamber( playerState_t *ps, qboolean delayedAction );
void PM_SetWeaponReloadAddAmmoDelay( playerState_t *ps );
void PM_SetReloadingState( playerState_t *ps );
void PM_BeginWeaponReload( playerState_t *ps );
void PM_BeginWeaponChange( playerState_t *ps, int newweapon );
void PM_Weapon_FinishWeaponChange( pmove_t *pm );
void PM_Weapon_FinishWeaponRaise( playerState_t *ps );
qboolean PM_Weapon_AllowReload( playerState_t *ps );
void PM_Weapon_ReloadDelayedAction( playerState_t *ps );
void PM_Weapon_FinishReloadStart( playerState_t *ps, qboolean delayedAction );
void PM_Weapon_FinishReload( playerState_t *ps, qboolean delayedAction );
void PM_Weapon_FinishReloadEnd( playerState_t *ps );
void PM_Weapon_CheckForReload( pmove_t *pm );
void PM_SwitchIfEmpty( playerState_t *ps );
void PM_AdjustAimSpreadScale( pmove_t *pm, pml_t *pml );
qboolean PM_Weapon_WeaponTimeAdjust( pmove_t *pm, pml_t *pml );
void PM_Weapon_CheckForChangeWeapon( pmove_t *pm );
qboolean PM_Weapon_FinishFiring( pmove_t *pm, qboolean delayedAction );
void PM_Weapon_StartFiring( playerState_t *ps, qboolean delayedAction );
qboolean PM_Weapon_CheckFiringAmmo( playerState_t *ps );
void PM_Weapon_SetFPSFireAnim( playerState_t *ps );
void PM_Weapon_AddFiringAimSpreadScale( playerState_t *ps );
void PM_Weapon_FireWeapon( playerState_t *ps, qboolean delayedAction );
void PM_Weapon_MeleeFire( playerState_t *ps );
void PM_Weapon_MeleeEnd( playerState_t *ps );
void PM_Weapon_CheckForMelee( pmove_t *pm, qboolean delayedAction );
void PM_Weapon_Idle( playerState_t *ps );
void PM_Weapon_OffHandInit( playerState_t *ps );
void PM_Weapon_OffHandPrepare( playerState_t *ps );
void PM_Weapon_OffHandHold( playerState_t *ps );
void PM_Weapon_OffHand( pmove_t *pm );
void PM_Weapon_OffHandEnd( playerState_t *ps );
void PM_SendEmtpyOffhandEvent( playerState_t *ps, int offhandSlot );
void PM_Weapon_CheckForOffHand( pmove_t *pm );
bool PM_UpdateGrenadeThrow( playerState_t *ps, pml_t *pml );
void PM_EnterBinoculars( playerState_t *ps );
void PM_ExitBinoculars( playerState_t *ps );
void PM_ExitBinocularsQuick( playerState_t *ps );
void Binocular_State_Init( playerState_t *ps );
void Binocular_State_Raise( playerState_t *ps );
void Binocular_State_Hold( playerState_t *ps );
void Binocular_State_Exit_ADS( playerState_t *ps );
void Binocular_State_Drop( playerState_t *ps );
void Binocular_State_End( pmove_t *pm );
void PM_Weapon_CheckForBinoculars( pmove_t *pm );
void PM_Weapon( pmove_t *pm, pml_t *pml );
void PM_ResetWeaponState( playerState_t *ps );
void BG_WeaponFireRecoil( playerState_t *ps, vec3_t vGunSpeed, vec3_t kickAVel );
#ifdef COD2SP
extern void CG_FreeWeapons(void);
#else
float BG_GetBobCycle(const playerState_t *ps);
float BG_GetVerticalBobFactor( const playerState_t *ps, float cycle, float speed, float maxAmp );
float BG_GetHorizontalBobFactor(const playerState_t *ps, float cycle, float speed, float maxAmp);
void BG_CalculateWeaponPosition_BasePosition_angles( weaponState_t *ws, vec3_t angles );
void BG_CalculateWeaponPosition_BaseAngles(weaponState_t *ws, vec3_t angles);
void BG_CalculateWeaponPosition_IdleAngles(weaponState_t *ws, vec3_t angles);
void BG_CalculateWeaponPosition_BobOffset(weaponState_t *ws, vec3_t angles);
void BG_CalculateWeaponPosition_DamageKick(weaponState_t *ws, vec3_t angles);
void BG_CalculateWeaponPosition_GunRecoil( weaponState_t *ws, vec3_t angles );
void BG_CalculateWeaponAngles( weaponState_t *ws, vec3_t angles );
void BG_CalculateView_DamageKick(viewState_t *vs, vec3_t angles);
void BG_CalculateView_IdleAngles(viewState_t *vs, vec3_t angles);
void BG_CalculateView_BobAngles(viewState_t *vs, vec3_t angles);
void BG_CalculateView_Velocity(viewState_t *vs, vec3_t angles);
void BG_CalculateViewAngles(viewState_t *vs, vec3_t angles);
void BG_CalculateWeaponPosition_Sway( const playerState_t *ps, vec3_t swayViewAngles, vec3_t swayOffset, vec3_t swayAngles, float ssSwayScale, int frametime );
WeaponDef *BG_LoadWeaponDef( const char *folder, const char *name );
#endif

void BG_ShutdownWeaponDefFiles()
{
#ifdef COD2SP
	CG_FreeWeapons();
#endif
	bg_iNumWeapons = 0;
}

void BG_FillInWeaponItems( int weapIndex )
{
	WeaponDef *weapDef;
	gitem_t *item;

	weapDef = BG_GetWeaponDef(weapIndex);
	item = &bg_itemlist[weapIndex];

	item->pickup_sound = weapDef->szPickupSound;

	item->world_model[0] = weapDef->szWorldModel;
	item->world_model[1] = NULL;

	item->icon = weapDef->szHudIcon;
	item->pickup_name = weapDef->szDisplayName;
	item->quantity = weapDef->iStartAmmo;

	item->giType = IT_WEAPON;
	item->giTag = weapIndex;

	item->giAmmoIndex = weapDef->iAmmoIndex;
	item->giClipIndex = weapDef->iClipIndex;
}

#ifdef COD2SP
void BG_FillInAmmoItems( void (*regWeap)(int) )
#else
void BG_FillInAmmoItems( int (*regWeap)(int) )
#endif
{
	int itemIdx;
	int weapIndex;
	WeaponDef *weapDef;
	gitem_t *item;
	char *c;
	char name[MAX_QPATH];

	for ( itemIdx = 129; itemIdx < bg_numItems; itemIdx++ )
	{
		item = &bg_itemlist[itemIdx];

		if ( item->giType != IT_AMMO )
		{
			continue;
		}

		I_strncpyz(name, item->pickup_name, sizeof(name));

		for ( c = name; *c; c++ )
		{
			if ( *c != ' ' )
			{
				continue;
			}

			*c = 0;
			break;
		}

		weapIndex = BG_GetWeaponIndexForName(name, regWeap);

		if ( weapIndex )
		{
			weapDef = BG_GetWeaponDef(weapIndex);

			item->giTag = weapIndex;
			item->giAmmoIndex = weapDef->iAmmoIndex;
			item->giClipIndex = weapDef->iClipIndex;
			return;
		}
		else
		{
			Com_Printf("^3WARNING^7: Could not find weapon for ammo item %s\n", item->pickup_name);
#ifdef COD2SP
			weapIndex = BG_GetWeaponIndexForName("defaultweapon", regWeap);
#else
			weapIndex = BG_GetWeaponIndexForName("defaultweapon_mp", regWeap);
#endif

			if ( !weapIndex )
			{
				Com_Error(ERR_DROP, "\x15" "BG_FillInAmmoItems: weapon def for default weapon could not be found!");
			}

			weapDef = BG_GetWeaponDef(weapIndex);

			item->giTag = WP_DEFAULTWEAPON;
			item->giAmmoIndex = weapDef->iAmmoIndex;
			item->giClipIndex = weapDef->iClipIndex;
		}
	}
}

void BG_SetupAmmoIndexes( int weapIndex )
{
	WeaponDef *weapDef;
	int ammoIndex;
	int altWeapIndex;
	WeaponDef *altWeapDef;

	weapDef = BG_GetWeaponDef(weapIndex);

	for ( ammoIndex = 0; ammoIndex < bg_iNumAmmoTypes; ammoIndex++ )
	{
		if ( strcmp(bg_weapAmmoTypes[ammoIndex]->szAmmoName, weapDef->szAmmoName) )
		{
			continue;
		}

	weapDef->iAmmoIndex = ammoIndex;

		if ( bg_weapAmmoTypes[ammoIndex]->iMaxAmmo != weapDef->iMaxAmmo && ammoIndex )
		{
			for ( altWeapIndex = 1; altWeapIndex < weapIndex; altWeapIndex++ )
			{
				altWeapDef = bg_weaponDefs[altWeapIndex];

				if ( !I_stricmp(bg_weapAmmoTypes[ammoIndex]->szAmmoName, altWeapDef->szAmmoName) && altWeapDef->iMaxAmmo == bg_weapAmmoTypes[ammoIndex]->iMaxAmmo )
				{
					Com_Error(
					    ERR_DROP,
					    "\x15Max ammo mismatch for \"%s\" ammo: '%s\" set it to %i, but \"%s\" already set it to %i.\n",
					    weapDef->szAmmoName,
					    weapDef->szInternalName,
					    weapDef->iMaxAmmo,
					    altWeapDef->szInternalName,
					    altWeapDef->iMaxAmmo);
				}
			}
		}
		return;
	}

	bg_weapAmmoTypes[ammoIndex] = weapDef;
	weapDef->iAmmoIndex = ammoIndex;
	bg_iNumAmmoTypes++;
}

void BG_SetupSharedAmmoIndexes( int weapIndex )
{
	int sharedAmmoIndex;
	WeaponDef *weapDef;
	int altWeapIndex;
	WeaponDef *altWeapDef;

	weapDef = BG_GetWeaponDef(weapIndex);

	weapDef->iSharedAmmoCapIndex = -1;

	if ( !*weapDef->szSharedAmmoCapName )
	{
		return;
	}

	Com_DPrintf("%s: %s\n", weapDef->szInternalName, weapDef->szSharedAmmoCapName);

	for ( sharedAmmoIndex = 0; sharedAmmoIndex < bg_iNumSharedAmmoCaps; sharedAmmoIndex++ )
	{
		if ( I_stricmp(bg_sharedAmmoCaps[sharedAmmoIndex]->szSharedAmmoCapName, weapDef->szSharedAmmoCapName) )
		{
			continue;
		}

	weapDef->iSharedAmmoCapIndex = sharedAmmoIndex;

		if ( bg_sharedAmmoCaps[sharedAmmoIndex]->iSharedAmmoCap != weapDef->iSharedAmmoCap && sharedAmmoIndex )
		{
			for ( altWeapIndex = 1; altWeapIndex < weapIndex; altWeapIndex++ )
			{
				altWeapDef = bg_weaponDefs[altWeapIndex];

				if ( !I_stricmp(bg_sharedAmmoCaps[sharedAmmoIndex]->szSharedAmmoCapName, altWeapDef->szSharedAmmoCapName) && altWeapDef->iSharedAmmoCap == bg_sharedAmmoCaps[sharedAmmoIndex]->iSharedAmmoCap )
				{
					Com_Error(ERR_DROP,
					          "\x15Shared ammo cap mismatch for \"%s\" shared ammo cap: '%s\" set it to %i, but \"%s\" already set it to %i.\n",
					          weapDef->szSharedAmmoCapName,
					          weapDef->szInternalName,
					          weapDef->iSharedAmmoCap,
					          altWeapDef->szInternalName,
					          altWeapDef->iSharedAmmoCap);
				}
			}
		}
		return;
	}

	bg_sharedAmmoCaps[sharedAmmoIndex] = weapDef;
	weapDef->iSharedAmmoCapIndex = sharedAmmoIndex;
	bg_iNumSharedAmmoCaps++;
}

void BG_SetupClipIndexes( int weapIndex )
{
	int clipIndex;
	WeaponDef *weapDef;
	int altWeapIndex;
	WeaponDef *altWeapDef;

	weapDef = BG_GetWeaponDef(weapIndex);

	for ( clipIndex = 0; clipIndex < bg_iNumWeapClips; clipIndex++ )
	{
		if ( strcmp(bg_weapClips[clipIndex]->szClipName, weapDef->szClipName) )
		{
			continue;
		}

	weapDef->iClipIndex = clipIndex;

		if ( bg_weapClips[clipIndex]->iClipSize != weapDef->iClipSize && clipIndex )
		{
			for ( altWeapIndex = 1; altWeapIndex < weapIndex; altWeapIndex++ )
			{
				altWeapDef = bg_weaponDefs[altWeapIndex];

				if ( !I_stricmp(bg_weapClips[clipIndex]->szClipName, altWeapDef->szClipName) && altWeapDef->iClipSize == bg_weapClips[clipIndex]->iClipSize )
				{
					Com_Error(ERR_DROP,
					          "\x15" "Clip Size mismatch for \"%s\" clip: '%s\" set it to %i, but \"%s\" already set it to %i.\n",
					          weapDef->szAmmoName,
					          weapDef->szInternalName,
					          weapDef->iClipSize,
					          altWeapDef->szInternalName,
					          altWeapDef->iClipSize);
				}
			}
		}
		return;
	}

	bg_weapClips[clipIndex] = weapDef;
	weapDef->iClipIndex = clipIndex;
	bg_iNumWeapClips++;
}

#ifdef COD2SP
void BG_SetupWeaponAlts( int weapIndex, void (*regWeap)(int) )
#else
void BG_SetupWeaponAlts( int weapIndex, int (*regWeap)(int) )
#endif
{
	int altWeapIndex;
	WeaponDef *weapDef;
	WeaponDef *altWeapDef;

	weapDef = BG_GetWeaponDef(weapIndex);
	weapDef->iAltWeaponIndex = 0;

	if ( !*weapDef->szAltWeaponName )
		return;

	altWeapIndex = BG_GetWeaponIndexForName(weapDef->szAltWeaponName, regWeap);

	if ( !altWeapIndex )
		Com_Error(ERR_DROP, "\x15" "could not find altWeapon '%s' for weapon '%s'", weapDef->szAltWeaponName, weapDef->szInternalName);

	weapDef->iAltWeaponIndex = altWeapIndex;
	altWeapDef = bg_weaponDefs[altWeapIndex];

	if ( weapDef->weapSlot != altWeapDef->weapSlot )
		Com_Error(ERR_DROP, "\x15" "weapon '%s' does not have same weaponSlot setting as its alt weapon '%s'", weapDef->szInternalName, altWeapDef->szInternalName);

	if ( weapDef->bSlotStackable != altWeapDef->bSlotStackable )
		Com_Error(ERR_DROP, "\x15" "weapon '%s' does not have same slotStackable setting as its alt weapon '%s'", weapDef->szInternalName, altWeapDef->szInternalName);
}

void BG_ClearWeaponDef()
{
	int itemIdx;

	bg_weaponDefs[0] = BG_LoadDefaultWeaponDef();

	bg_weapAmmoTypes[0] = bg_weaponDefs[0];
	bg_iNumAmmoTypes = 1;

	bg_sharedAmmoCaps[0] = bg_weaponDefs[0];
	bg_iNumSharedAmmoCaps = 1;

	bg_weapClips[0] = bg_weaponDefs[0];
	bg_iNumWeapClips = 1;

	for ( itemIdx = 1; itemIdx <= MAX_WEAPONS; itemIdx++ )
	{
		bg_itemlist[itemIdx].giType = IT_BAD;
	}

	BG_LoadPlayerAnimTypes();
#ifndef COD2SP
	BG_InitWeaponStrings();
#endif
}

void BG_SetupWeaponIndex( int weapIndex )
{
	BG_SetupAmmoIndexes(weapIndex);
	BG_SetupSharedAmmoIndexes(weapIndex);
	BG_SetupClipIndexes(weapIndex);
	BG_FillInWeaponItems(weapIndex);
}

#ifdef COD2SP
int BG_SetupWeaponDef( WeaponDef *weapDef, void (*regWeap)(int) )
#else
int BG_SetupWeaponDef( WeaponDef *weapDef, int (*regWeap)(int) )
#endif
{
	int weapIndex;

	bg_iNumWeapons++;
	weapIndex = bg_iNumWeapons;

	bg_weaponDefs[weapIndex] = weapDef;

	BG_SetupWeaponIndex(weapIndex);
	BG_SetupWeaponAlts(weapIndex, regWeap);

	if ( regWeap )
	{
		regWeap(weapIndex);
	}

	return weapIndex;
}

void BG_FillInAllWeaponItems()
{
	int weaponIndex;
	int weaponCount;

	weaponCount = BG_GetNumWeapons();

	for ( weaponIndex = 1; weaponIndex <= weaponCount; weaponIndex++ )
		BG_SetupWeaponIndex(weaponIndex);
}

/*
===============
PM_StartWeaponAnim
===============
*/
void PM_StartWeaponAnim( playerState_t *ps, int anim )
{
	assert(ps);

	if ( ps->pm_type >= PM_DEAD )
	{
		return;
	}

	ps->weapAnim = ( anim | ( ps->weapAnim & ANIM_TOGGLEBIT ) ^ ANIM_TOGGLEBIT );
}

void PM_ContinueWeaponAnim( playerState_t *ps, int anim )
{
	assert(ps);

	if ( (ps->weapAnim & ~ANIM_TOGGLEBIT) == anim )
	{
		return;
	}

	PM_StartWeaponAnim(ps, anim);
}

WeaponDef *BG_GetWeaponDef( int iWeapon )
{
	return bg_weaponDefs[iWeapon];
}

void CG_SetWeaponDefToDefaultWeapon( int iWeapon )
{
	int animIter;
	int weapIndex;

#ifdef COD2SP
	weapIndex = CG_GetWeaponIndexForName("defaultweapon");
#else
	weapIndex = CG_GetWeaponIndexForName("defaultweapon_mp");
#endif

	if ( !weapIndex )
	{
		Com_Error(ERR_DROP, "\x15" "CG_SetWeaponDefToDefaultWeapon: weapon def for default weapon could not be found!");
	}

	bg_weaponDefs[iWeapon]->szGunXModel = bg_weaponDefs[weapIndex]->szGunXModel;
	bg_weaponDefs[iWeapon]->szHandXModel = bg_weaponDefs[weapIndex]->szHandXModel;

	for ( animIter = 0; animIter < 23; animIter++ )
	{
		bg_weaponDefs[iWeapon]->szXAnims[animIter] = bg_weaponDefs[weapIndex]->szXAnims[animIter];
	}
}

int BG_GetNumWeapons()
{
	return bg_iNumWeapons;
}

int BG_GetNumAmmoTypes()
{
	return bg_iNumAmmoTypes;
}

int BG_GetAmmoTypeMax( int iAmmoIndex )
{
	return bg_weapAmmoTypes[iAmmoIndex]->iMaxAmmo;
}

int BG_GetNumAmmoClips()
{
	return bg_iNumWeapClips;
}

int BG_GetAmmoClipSize( int iClipIndex )
{
	return bg_weapClips[iClipIndex]->iClipSize;
}

int BG_GetSharedAmmoCapSize( int iAmmoIndex )
{
	return bg_sharedAmmoCaps[iAmmoIndex]->iSharedAmmoCap;
}

const char *BG_GetSharedAmmoCapName( int iAmmoIndex )
{
	return bg_sharedAmmoCaps[iAmmoIndex]->szSharedAmmoCapName;
}

const char *BG_GetAmmoTypeName( int iAmmoIndex )
{
	return bg_weapAmmoTypes[iAmmoIndex]->szAmmoName;
}

const char *BG_GetAmmoClipName( int iClipIndex )
{
	return bg_weapClips[iClipIndex]->szClipName;
}

int BG_GetAmmoTypeForName( const char *name )
{
	int iIndex;

	for ( iIndex = 0; iIndex < bg_iNumAmmoTypes; iIndex++ )
	{
		if ( !I_stricmp(bg_weapAmmoTypes[iIndex]->szAmmoName, name) )
		{
			return iIndex;
		}
	}

	Com_DPrintf("Couldn't find ammo type \"%s\"\n", name);
	return 0;
}

int BG_GetAmmoClipForName( const char *name )
{
	int iIndex;

	for ( iIndex = 0; iIndex < bg_iNumWeapClips; iIndex++ )
	{
		if ( !I_stricmp(bg_weapClips[iIndex]->szClipName, name) )
		{
			return iIndex;
		}
	}

	Com_DPrintf("Couldn't find ammo clip \"%s\"\n", name);
	return 0;
}

int BG_FindWeaponIndexForName( const char *name )
{
	int weapIndex;

	for ( weapIndex = 1; weapIndex <= bg_iNumWeapons; weapIndex++ )
	{
		if ( !I_stricmp(name, bg_weaponDefs[weapIndex]->szInternalName) )
		{
			return weapIndex;
		}
	}

	return WP_NONE;
}

#ifdef COD2SP
int BG_GetWeaponIndexForName( const char *name, void (*regWeap)(int) )
#else
int BG_GetWeaponIndexForName( const char *name, int (*regWeap)(int) )
#endif
{
	int weapIndex;
	WeaponDef *weapDef;

	if ( !name[0] || !strcasecmp(name, "none") )
	{
		return WP_NONE;
	}

	weapIndex = BG_FindWeaponIndexForName(name);

	if ( weapIndex )
	{
		return weapIndex;
	}

#ifdef COD2SP
	weapDef = BG_LoadWeaponDef("sp", name);
#else
	weapDef = BG_LoadWeaponDef("mp", name);
#endif

	if ( !weapDef )
	{
		Com_DPrintf("Couldn't find weapon \"%s\"\n", name);
		return WP_NONE;
	}

	return BG_SetupWeaponDef(weapDef, regWeap);
}

int CG_GetWeaponIndexForName( const char *name )
{
	return BG_GetWeaponIndexForName(name, WP_NONE);
}

int BG_GetBinocularWeaponIndex()
{
	int curWeaponIndex;

	for ( curWeaponIndex = 1; curWeaponIndex <= bg_iNumWeapons; curWeaponIndex++ )
	{
		if ( bg_weaponDefs[curWeaponIndex]->weapType == WEAPTYPE_BINOCULARS )
		{
			return (unsigned char)curWeaponIndex;
		}
	}

	return WP_NONE;
}

int BG_GetViewmodelWeaponIndex( const playerState_t *ps )
{
	int weapIndex;

	assert(ps);

	if ( ps->pm_flags & PMF_BINOCULARS )
	{
		weapIndex = BG_GetBinocularWeaponIndex();
	}
	else if ( ps->pm_flags & PMF_FRAG )
	{
		weapIndex = ps->offHandIndex;
	}
	else
	{
		weapIndex = ps->weapon;
	}

	return weapIndex;
}

int BG_GetFirstAvailableOffhand( const playerState_t *ps, int offhandSlot )
{
	WeaponDef *weapDef;
	int weapIndex;
	int weapCount;

	assert(ps);

	weapCount = BG_GetNumWeapons();

	for ( weapIndex = 1; weapIndex <= weapCount; weapIndex++ )
	{
		weapDef = BG_GetWeaponDef(weapIndex);

		if ( weapDef->offhandClass != offhandSlot )
		{
			continue;
		}

		if ( !Com_BitCheck(ps->weapons, weapIndex) )
		{
			continue;
		}

		if ( !BG_WeaponAmmo(ps, weapIndex) )
		{
			continue;
		}

		return weapIndex;
	}

	return WP_NONE;
}

int BG_GetFirstEquippedOffhand( const playerState_t *ps, int offhandSlot )
{
	WeaponDef *weapDef;
	int weapIndex;
	int numWeps;

	numWeps = BG_GetNumWeapons();

	for ( weapIndex = 1; weapIndex <= numWeps; weapIndex++ )
	{
		weapDef = BG_GetWeaponDef(weapIndex);

		if ( weapDef->offhandClass != offhandSlot )
			continue;

		if ( !Com_BitCheck(ps->weapons, weapIndex) )
			continue;

		return weapIndex;
	}

	return WP_NONE;
}

qboolean BG_IsAimDownSightWeapon( int iWeapon )
{
	return BG_GetWeaponDef(iWeapon)->bADSPositionInfo;
}

bool BG_ValidateWeaponNumber( int weaponIndex )
{
	return weaponIndex >= WP_NONE && weaponIndex <= BG_GetNumWeapons();
}

bool BG_DoesWeaponRequireSlot( int weaponIndex )
{
	const weapSlot_t *weaponSlot;

	weaponSlot = &BG_GetWeaponDef(weaponIndex)->weapSlot;
	return *weaponSlot == WEAPSLOT_PRIMARY || *weaponSlot == WEAPSLOT_PRIMARYB;
}

bool BG_IsAnyEmptyPrimaryWeaponSlot( const playerState_t *ps )
{
	assert(ps);
	return !ps->weaponslots[WEAPSLOT_PRIMARY] || !ps->weaponslots[WEAPSLOT_PRIMARYB];
}

bool BG_IsWeaponValid( const playerState_t *ps, int weaponIndex )
{
	bool valid;
	int altWeaponIndex;
	WeaponDef *weapDef;

	assert(ps);

	valid = true;

	if ( !BG_ValidateWeaponNumber(weaponIndex) )
	{
		valid = false;
	}

	if ( !Com_BitCheck(ps->weapons, weaponIndex) )
	{
		valid = false;
	}

	weapDef = BG_GetWeaponDef(weaponIndex);
	assert(weapDef);

	if ( !weapDef->offhandClass )
	{
		altWeaponIndex = weapDef->iAltWeaponIndex;

		if ( ps->weaponslots[WEAPSLOT_PRIMARY] != weaponIndex
		  && ps->weaponslots[WEAPSLOT_PRIMARYB] != weaponIndex
		  && altWeaponIndex != weaponIndex )
		{
			valid = false;
		}
	}

	return valid;
}

bool BG_DoesWeaponNeedSlot( int weapIndex )
{
	WeaponDef *weapDef;

	weapDef = BG_GetWeaponDef(weapIndex);
	if ( weapDef->weapClass == WEAPCLASS_ITEM )
	{
		return false;
	}

	if ( weapDef->offhandClass )
	{
		return false;
	}

	return true;
}

int BG_TakePlayerWeapon( playerState_t *pPS, int iWeaponIndex )
{
	int curWeaponIndex;
	int slot;
	WeaponDef *weapDef;
	WeaponDef *weapCheck;

	assert(pPS);

	if ( !Com_BitCheck(pPS->weapons, iWeaponIndex) )
	{
		return qfalse;
	}

	weapDef = BG_GetWeaponDef(iWeaponIndex);
	slot = BG_IsPlayerWeaponInSlot(pPS, iWeaponIndex, qtrue);

	if ( slot )
	{
		if ( weapDef->bSlotStackable )
		{
			for ( curWeaponIndex = 1; curWeaponIndex <= bg_iNumWeapons; curWeaponIndex++ )
			{
				weapCheck = BG_GetWeaponDef(iWeaponIndex);

				if ( weapCheck->bSlotStackable
				        && weapCheck->weapSlot == weapDef->weapSlot
				        && Com_BitCheck(pPS->weapons, curWeaponIndex)
				        && !BG_IsPlayerWeaponInSlot(pPS, curWeaponIndex, qtrue) )
				{
					pPS->weaponslots[slot] = curWeaponIndex;
					break;
				}
			}

			if ( curWeaponIndex > bg_iNumWeapons )
			{
				pPS->weaponslots[slot] = WP_NONE;
			}
		}
		else
		{
			pPS->weaponslots[slot] = WP_NONE;
		}
	}

	Com_BitClear(pPS->weapons, iWeaponIndex);

	for ( curWeaponIndex = weapDef->iAltWeaponIndex; curWeaponIndex && Com_BitCheck(pPS->weapons, curWeaponIndex); curWeaponIndex = BG_GetWeaponDef(curWeaponIndex)->iAltWeaponIndex )
	{
		Com_BitClear(pPS->weapons, curWeaponIndex);
	}

	if ( iWeaponIndex == pPS->weapon )
	{
		pPS->weapon = WP_NONE;
	}

	return qtrue;
}

qboolean BG_SetPlayerWeaponForSlot( playerState_t *ps, int slot, int weaponIndex )
{
#ifdef DEDICATED
	int weaponSlot;

	if ( !Com_BitCheck(ps->weapons, weaponIndex) )
	{
		return qfalse;
	}

	weaponSlot = BG_GetWeaponDef(weaponIndex)->weapSlot;

	if ( (unsigned int)(weaponSlot - 1) <= 1 )
	{
		if ( slot != WEAPSLOT_PRIMARY && slot != WEAPSLOT_PRIMARYB )
		{
			return qfalse;
		}
	}
	else
	{
		return qfalse;
	}

	if ( weaponIndex != ps->weaponslots[slot] && weaponIndex != ps->weapon )
	{
		ps->weapon = 0;
	}

	ps->weaponslots[slot] = weaponIndex;

	return qtrue;
#else
	int weaponSlot;

	if ( !Com_BitCheck(ps->weapons, weaponIndex) )
	{
		return qfalse;
	}

	weaponSlot = BG_GetWeaponDef(weaponIndex)->weapSlot;

	if ( weaponSlot <= 0 || weaponSlot > 2 )
	{
		return qfalse;
	}

	if ( slot != WEAPSLOT_PRIMARY && slot != WEAPSLOT_PRIMARYB )
	{
		return qfalse;
	}

	if ( weaponIndex != ps->weaponslots[slot] && weaponIndex != ps->weapon )
	{
		ps->weapon = 0;
	}

	ps->weaponslots[slot] = weaponIndex;

	return qtrue;
#endif
}

int BG_IsPlayerWeaponInSlot( playerState_t *pPS, int iWeaponIndex, qboolean bAnyMode )
{
#ifdef DEDICATED
	int index;
	WeaponDef *weapDef;

	assert(pPS);

	if ( !Com_BitCheck(pPS->weapons, iWeaponIndex) )
	{
		return WEAPSLOT_NONE;
	}

	index = iWeaponIndex;

	do
	{
		weapDef = BG_GetWeaponDef(index);

		if ( (unsigned int)(weapDef->weapSlot - 1) <= 1 )
		{
			if ( pPS->weaponslots[WEAPSLOT_PRIMARY] == index )
			{
				return WEAPSLOT_PRIMARY;
			}

			if ( pPS->weaponslots[WEAPSLOT_PRIMARYB] == index )
			{
				return WEAPSLOT_PRIMARYB;
			}
		}
		else
		{
			return WEAPSLOT_NONE;
		}

		if ( bAnyMode && weapDef->iAltWeaponIndex )
		{
			index = weapDef->iAltWeaponIndex;
		}
	}
	while ( index != iWeaponIndex );

	return WEAPSLOT_NONE;
#else
	int index;
	WeaponDef *weapDef;

	assert(pPS);

	if ( !Com_BitCheck(pPS->weapons, iWeaponIndex) )
	{
		return WEAPSLOT_NONE;
	}

	index = iWeaponIndex;

	do
	{
		weapDef = BG_GetWeaponDef(index);

		if ( weapDef->weapSlot <= 0 || weapDef->weapSlot > 2 )
		{
			return WEAPSLOT_NONE;
		}

		if ( pPS->weaponslots[WEAPSLOT_PRIMARY] == index )
		{
			return WEAPSLOT_PRIMARY;
		}

		if ( pPS->weaponslots[WEAPSLOT_PRIMARYB] == index )
		{
			return WEAPSLOT_PRIMARYB;
		}

		if ( bAnyMode && weapDef->iAltWeaponIndex )
		{
			index = weapDef->iAltWeaponIndex;
		}
	}
	while ( index != iWeaponIndex );

	return WEAPSLOT_NONE;
#endif
}

int BG_GetEmptySlotForWeapon( playerState_t *pPS, int iWeaponIndex )
{
#ifdef DEDICATED
	unsigned int weaponSlot;
#else
	int weaponSlot;
#endif

	weaponSlot = BG_GetWeaponDef(iWeaponIndex)->weapSlot;

#ifdef DEDICATED
	if ( weaponSlot - 1 <= 1 )
#else
	if ( weaponSlot > WEAPSLOT_NONE && weaponSlot <= WEAPSLOT_PRIMARYB )
#endif
	{
		if ( !pPS->weaponslots[WEAPSLOT_PRIMARY] )
		{
			return WEAPSLOT_PRIMARY;
		}

		if ( !pPS->weaponslots[WEAPSLOT_PRIMARYB] )
		{
			return WEAPSLOT_PRIMARYB;
		}
	}

	return WEAPSLOT_NONE;
}

int BG_GetStackSlotForWeapon( const playerState_t *pPS, int iWeaponIndex, unsigned int preferedSlot )
{
#ifdef DEDICATED
	WeaponDef *weapDef;

	weapDef = BG_GetWeaponDef(iWeaponIndex);

	if ( !weapDef->bSlotStackable )
	{
		return WEAPSLOT_NONE;
	}

	if ( (unsigned int)(weapDef->weapSlot - 1) <= 1 )
	{
	if ( preferedSlot == WEAPSLOT_PRIMARY || preferedSlot == WEAPSLOT_PRIMARYB )
	{
		if ( !pPS->weaponslots[preferedSlot] )
		{
			return preferedSlot;
		}

		if ( BG_GetWeaponDef(pPS->weaponslots[preferedSlot])->bSlotStackable )
		{
			return preferedSlot;
		}
	}

	if ( !pPS->weaponslots[WEAPSLOT_PRIMARY] )
	{
		return WEAPSLOT_PRIMARY;
	}

	if ( BG_GetWeaponDef(pPS->weaponslots[WEAPSLOT_PRIMARY])->bSlotStackable )
	{
		return WEAPSLOT_PRIMARY;
	}

	if ( !pPS->weaponslots[WEAPSLOT_PRIMARYB] )
	{
		return WEAPSLOT_PRIMARYB;
	}

	if ( BG_GetWeaponDef(pPS->weaponslots[WEAPSLOT_PRIMARYB])->bSlotStackable )
	{
		return WEAPSLOT_PRIMARYB;
	}
	}

	return WEAPSLOT_NONE;
#else
	WeaponDef *weapDef;

	weapDef = BG_GetWeaponDef(iWeaponIndex);

	if ( !weapDef->bSlotStackable )
	{
		return WEAPSLOT_NONE;
	}

	if ( weapDef->weapSlot <= 0 || weapDef->weapSlot > 2 )
	{
		return WEAPSLOT_NONE;
	}

	if ( preferedSlot == WEAPSLOT_PRIMARY || preferedSlot == WEAPSLOT_PRIMARYB )
	{
		if ( !pPS->weaponslots[preferedSlot] )
		{
			return preferedSlot;
		}

		if ( BG_GetWeaponDef(pPS->weaponslots[preferedSlot])->bSlotStackable )
		{
			return preferedSlot;
		}
	}

	if ( !pPS->weaponslots[WEAPSLOT_PRIMARY] )
	{
		return WEAPSLOT_PRIMARY;
	}

	if ( BG_GetWeaponDef(pPS->weaponslots[WEAPSLOT_PRIMARY])->bSlotStackable )
	{
		return WEAPSLOT_PRIMARY;
	}

	if ( pPS->weaponslots[WEAPSLOT_PRIMARYB] && !BG_GetWeaponDef(pPS->weaponslots[WEAPSLOT_PRIMARYB])->bSlotStackable )
	{
		return WEAPSLOT_NONE;
	}

	return WEAPSLOT_PRIMARYB;
#endif
}

qboolean BG_IsPlayerWeaponAnAlt( int iWeaponIndex, int iAltIndex )
{
	int index;

	for ( index = BG_GetWeaponDef(iWeaponIndex)->iAltWeaponIndex; index; index = BG_GetWeaponDef(index)->iAltWeaponIndex )
	{
		if ( index == iAltIndex )
			return qtrue;

		if ( index == iWeaponIndex )
			return qfalse;
	}

	return qfalse;
}

int BG_GetMaxPickupableAmmo( const playerState_t *ps, int weaponIndex )
{
	int curWeaponIndex;
	WeaponDef *weapDef;
	WeaponDef *curWeapDef;
	int ammo;
	int ammoIndex;
	int clipIndex;
	qboolean ammoCounted[MAX_WEAPONS];
	qboolean clipCounted[MAX_WEAPONS];


	memset(ammoCounted, 0, sizeof(ammoCounted));
	memset(clipCounted, 0, sizeof(clipCounted));

	weapDef = BG_GetWeaponDef(weaponIndex);

	ammoIndex = BG_AmmoForWeapon(weaponIndex);
	clipIndex = BG_ClipForWeapon(weaponIndex);

	if ( weapDef->iSharedAmmoCapIndex >= 0 )
	{
		ammo = BG_GetSharedAmmoCapSize(weapDef->iSharedAmmoCapIndex);

		for ( curWeaponIndex = 1; curWeaponIndex <= bg_iNumWeapons; curWeaponIndex++ )
		{
			if ( !Com_BitCheck(ps->weapons, curWeaponIndex) )
			{
				continue;
			}

			curWeapDef = BG_GetWeaponDef(curWeaponIndex);

			if ( curWeapDef->iSharedAmmoCapIndex == weapDef->iSharedAmmoCapIndex )
			{
				if ( BG_WeaponIsClipOnly(curWeaponIndex) )
				{
					if ( !clipCounted[BG_ClipForWeapon(curWeaponIndex)] )
					{
						clipCounted[BG_ClipForWeapon(curWeaponIndex)] = qtrue;
						ammo -= ps->ammoclip[BG_ClipForWeapon(curWeaponIndex)];
					}
				}
				else
				{
					if ( !ammoCounted[BG_AmmoForWeapon(curWeaponIndex)] )
					{
						ammoCounted[BG_AmmoForWeapon(curWeaponIndex)] = qtrue;
						ammo -= ps->ammo[BG_AmmoForWeapon(curWeaponIndex)];
					}
				}
			}
		}
	}
	else
	{
		if ( BG_WeaponIsClipOnly(weaponIndex) )
		{
			ammo = BG_GetAmmoClipSize(clipIndex) - ps->ammoclip[clipIndex];
		}
		else
		{
			ammo = BG_GetAmmoTypeMax(ammoIndex) - ps->ammo[ammoIndex];
		}
	}

	return ammo;
}

int BG_GetTotalAmmoReserve( const playerState_t *ps, int weaponIndex )
{
	int curWeaponIndex;
	WeaponDef *weapDef;
	WeaponDef *curWeapDef;
	int ammo;
	int ammoIndex;
	int clipIndex;
	qboolean ammoCounted[MAX_WEAPONS];
	qboolean clipCounted[MAX_WEAPONS];

	ammo = 0;

	ammoIndex = BG_AmmoForWeapon(weaponIndex);
	clipIndex = BG_ClipForWeapon(weaponIndex);

	memset(ammoCounted, 0, sizeof(ammoCounted));
	memset(clipCounted, 0, sizeof(clipCounted));

	weapDef = BG_GetWeaponDef(weaponIndex);

	if ( weapDef->iSharedAmmoCapIndex >= 0 )
	{
		for ( curWeaponIndex = 1; curWeaponIndex <= bg_iNumWeapons; curWeaponIndex++ )
		{
			if ( !Com_BitCheck(ps->weapons, curWeaponIndex) )
			{
				continue;
			}

			curWeapDef = BG_GetWeaponDef(curWeaponIndex);

			if ( curWeapDef->iSharedAmmoCapIndex == weapDef->iSharedAmmoCapIndex )
			{
				if ( BG_WeaponIsClipOnly(curWeaponIndex) )
				{
					if ( !clipCounted[BG_ClipForWeapon(curWeaponIndex)] )
					{
						clipCounted[BG_ClipForWeapon(curWeaponIndex)] = qtrue;
						ammo += ps->ammoclip[BG_ClipForWeapon(curWeaponIndex)];
					}
				}
				else
				{
					if ( !ammoCounted[BG_AmmoForWeapon(curWeaponIndex)] )
					{
						ammoCounted[BG_AmmoForWeapon(curWeaponIndex)] = qtrue;
						ammo += ps->ammo[BG_AmmoForWeapon(curWeaponIndex)];
					}
				}
			}
		}
	}
	else
	{
		if ( BG_WeaponIsClipOnly(weaponIndex) )
		{
			ammo = ps->ammoclip[clipIndex];
		}
		else
		{
			ammo = ps->ammo[ammoIndex];
		}
	}

	return ammo;
}

void BG_GetSpreadForWeapon( const playerState_t *ps, int weaponIndex, float *minSpread, float *maxSpread )
{
	WeaponDef *weapDef;
	float frac;

	assert(ps);
	weapDef = BG_GetWeaponDef(weaponIndex);

	if ( ps->viewHeightCurrent > CROUCH_VIEWHEIGHT )
	{
		frac = (ps->viewHeightCurrent - CROUCH_VIEWHEIGHT) / 20.0f;

		*minSpread = (weapDef->fHipSpreadStandMin - weapDef->fHipSpreadDuckedMin) * frac + weapDef->fHipSpreadDuckedMin;
		*maxSpread = (weapDef->hipSpreadStandMax - weapDef->hipSpreadDuckedMax) * frac + weapDef->hipSpreadDuckedMax;
	}
	else
	{
		frac = (ps->viewHeightCurrent - PRONE_VIEWHEIGHT) / 29.0f;

		*minSpread = (weapDef->fHipSpreadDuckedMin - weapDef->fHipSpreadProneMin) * frac + weapDef->fHipSpreadProneMin;
		*maxSpread = (weapDef->hipSpreadDuckedMax - weapDef->hipSpreadProneMax) * frac + weapDef->hipSpreadProneMax;
	}
}

bool PM_IsBinocularADSAllowed( int iWeaponState )
{
	return iWeaponState == WEAPON_BINOCULARS_HOLD || iWeaponState == WEAPON_BINOCULARS_EXIT_ADS;
}

bool PM_IsAdsAllowed( playerState_t *ps, pml_t *pml )
{
	WeaponDef *weapDef;
	int weapIndex;

	assert(ps);
	assert(pml);

	switch ( ps->pm_type )
	{
	case PM_NORMAL_LINKED:
#ifdef COD2SP
		if ( pml->groundPlane )
#else
		if ( pml->almostGroundPlane )
#endif
		{
			return false;
		}
		break;

	case PM_NOCLIP:
	case PM_UFO:
#ifndef COD2SP
	case PM_SPECTATOR:
	case PM_INTERMISSION:
#endif
	case PM_DEAD:
	case PM_DEAD_LINKED:
		return false;

	default:
		break;
	}

	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);

	if ( !weapDef->bADSPositionInfo )
	{
		return false;
	}

	if ( ps->weaponstate >= WEAPON_OFFHAND_INIT && ps->weaponstate <= WEAPON_OFFHAND_END )
	{
		return false;
	}

	if ( ps->weaponstate == WEAPON_MELEE_INIT || ps->weaponstate == WEAPON_MELEE_FIRE )
	{
		return false;
	}

	if ( ps->weaponstate == WEAPON_RAISING || ps->weaponstate == WEAPON_DROPPING )
	{
		return false;
	}

	if ( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END )
	{
		if ( !PM_IsBinocularADSAllowed(ps->weaponstate) )
		{
			return false;
		}
	}

	return true;
}

int PM_IsBinocularsADS( const playerState_t *ps )
{
#ifdef DEDICATED
	int result;

	assert(ps);

	result = 0;
	if ( ps->weaponstate == WEAPON_BINOCULARS_HOLD || ps->weaponstate == WEAPON_BINOCULARS_EXIT_ADS )
	{
		result = 1;
	}

	return result;
#else
	assert(ps);

	if ( ps->weaponstate == WEAPON_BINOCULARS_HOLD || ps->weaponstate == WEAPON_BINOCULARS_EXIT_ADS )
	{
		return 1;
	}

	return 0;
#endif
}

void PM_UpdateAimDownSightFlag( pmove_t *pm, pml_t *pml )
{
	bool adsAllowed;
	bool adsRequested;
	playerState_t *ps;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	ps->pm_flags &= ~PMF_ADS;

	adsAllowed = PM_IsAdsAllowed(ps, pml);
	adsRequested = ( pm->cmd.buttons & BUTTON_ADS ) != 0 || (unsigned char)PM_IsBinocularsADS(ps);

	if ( adsRequested && adsAllowed )
	{
		if ( ps->pm_flags & PMF_PRONE )
		{
			if ( !(pm->oldcmd.buttons & BUTTON_ADS) || !pm->cmd.forwardmove && !pm->cmd.rightmove )
			{
				ps->pm_flags |= PMF_ADS;
				ps->pm_flags |= PMF_ADS_OVERRIDE;
			}
		}
		else
		{
			ps->pm_flags |= PMF_ADS;
		}
	}

#ifndef COD2SP
	if ( ps->pm_flags & PMF_ADS )
		BG_UpdateConditionValue(ps->clientNum, ANIM_COND_WEAPON_POSITION, qtrue, qtrue);
	else
		BG_UpdateConditionValue(ps->clientNum, ANIM_COND_WEAPON_POSITION, qfalse, qtrue);
#endif
}

void PM_ExitAimDownSight( playerState_t *ps )
{
	assert(ps);
	PM_AddEvent(ps, EV_RESET_ADS);
	ps->pm_flags &= ~PMF_ADS;
}

void PM_UpdateAimDownSightLerp( pmove_t *pm, pml_t *pml )
{
	WeaponDef *weapDef;
	int weapIndex;
	bool adsRequested;
	bool bFullyAds;
	playerState_t *ps;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);

	if ( player_scopeExitOnDamage->current.enabled && ps->damageCount && weapDef->overlayReticle )
	{
		PM_ExitAimDownSight(ps);
		ps->fWeaponPosFrac = 0;
		ps->adsDelayTime = 0;
		return;
	}

	if ( !weapDef->bADSPositionInfo )
	{
		ps->fWeaponPosFrac = 0;
		ps->adsDelayTime = 0;
		return;
	}

	adsRequested = false;

	if ( !weapDef->bSegmentedReload
	        && ps->weaponstate == WEAPON_RELOADING
	        && ps->weaponTime - weapDef->iPositionReloadTransTime > 0
	        || weapDef->bSegmentedReload
	        && (ps->weaponstate == WEAPON_RELOADING
	            || ps->weaponstate == WEAPON_RELOADING_INTERUPT
	            || ps->weaponstate == WEAPON_RELOAD_START
	            || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT
	            || ps->weaponstate == WEAPON_RELOAD_END && ps->weaponTime - weapDef->iPositionReloadTransTime > 0)
	        || !weapDef->bRechamberWhileAds && ps->weaponstate == WEAPON_RECHAMBERING )
	{
		adsRequested = false;
	}
	else if ( ps->pm_flags & PMF_ADS )
	{
		adsRequested = true;
	}

	if ( weapDef->bADSFire && ps->weaponDelay && ps->weaponstate == WEAPON_FIRING )
	{
		adsRequested = true;
	}

	bFullyAds = ps->fWeaponPosFrac == 1;

	if ( bFullyAds && !adsRequested && player_adsExitDelay->current.integer > 0 )
	{
		if ( !ps->adsDelayTime )
		{
			ps->adsDelayTime = pm->cmd.serverTime + player_adsExitDelay->current.integer;
		}

		if ( ps->adsDelayTime > pm->cmd.serverTime )
			adsRequested = true;
		else
			ps->adsDelayTime = 0;
	}
	else
	{
		ps->adsDelayTime = 0;
	}

	if ( adsRequested && ps->fWeaponPosFrac != 1 || !adsRequested && ps->fWeaponPosFrac != 0 )
	{
		if ( adsRequested )
			ps->fWeaponPosFrac += pml->msec * weapDef->fOOPosAnimLength[0];
		else
			ps->fWeaponPosFrac -= pml->msec * weapDef->fOOPosAnimLength[1];

		ps->fWeaponPosFrac = I_fclamp(ps->fWeaponPosFrac, 0, 1);
	}
}

void PM_StartHoldBreath( playerState_t *ps )
{
	assert(ps);
	ps->pm_flags |= PMF_BREATH;
}

void PM_EndHoldBreath( playerState_t *ps )
{
	assert(ps);
	ps->pm_flags &= ~PMF_BREATH;
}

void PM_HoldBreathFire( playerState_t *ps )
{
	int breathHoldTime;
	int breathFireDelay;
	WeaponDef *weapDef;
	int weapIndex;

	assert(ps);

	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);

	if ( ps->fWeaponPosFrac != 1.0f )
	{
		return;
	}

	if ( weapDef->overlayReticle && weapDef->weapClass != WEAPCLASS_ITEM )
	{
		breathHoldTime = player_breath_hold_time->current.value * 1000.0f;
		breathFireDelay = player_breath_fire_delay->current.value * 1000.0f;

		if ( ps->holdBreathTimer < breathHoldTime )
		{
			ps->holdBreathTimer += breathFireDelay;

			if ( ps->holdBreathTimer > breathHoldTime )
			{
				ps->holdBreathTimer = breathHoldTime;
			}
		}

		PM_EndHoldBreath(ps);
	}
}

void PM_UpdateHoldBreath( pmove_t *pm, pml_t *pml )
{
	WeaponDef *weapDef;
	int weapIndex;
	float targetScale;
	float lerp;
	int breathHoldTime;
	int breathGaspTime;
	playerState_t *ps;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);

	breathHoldTime = player_breath_hold_time->current.value * 1000;
	breathGaspTime = player_breath_gasp_time->current.value * 1000;

	if ( breathHoldTime <= 0 )
	{
		PM_EndHoldBreath(ps);
		ps->holdBreathScale = 1.0f;
		ps->holdBreathTimer = 0;
		return;
	}

	if ( !(ps->fWeaponPosFrac == 1.0f && weapDef->overlayReticle && weapDef->weapClass != WEAPCLASS_ITEM) )
	{
		PM_EndHoldBreath(ps);
	}
	else if ( !(pm->cmd.buttons & BUTTON_HOLDBREATH) )
	{
		PM_EndHoldBreath(ps);
	}
	else if ( !ps->holdBreathTimer )
	{
		PM_StartHoldBreath(ps);
	}

	if ( ps->pm_flags & PMF_BREATH )
		ps->holdBreathTimer += pml->msec;
	else
		ps->holdBreathTimer -= pml->msec;

	if ( ps->holdBreathTimer < 0 )
	{
		ps->holdBreathTimer = 0;
	}

	if ( ps->pm_flags & PMF_BREATH )
	{
		if ( ps->holdBreathTimer > breathHoldTime )
		{
			ps->holdBreathTimer = breathHoldTime + breathGaspTime;
			PM_EndHoldBreath(ps);
		}
	}

	targetScale = 1.0f;

	if ( ps->pm_flags & PMF_BREATH )
	{
		targetScale = 0;
		lerp = player_breath_hold_lerp->current.value;
	}
	else
	{
		lerp = ps->holdBreathTimer / (float)(breathHoldTime + breathGaspTime);
		targetScale = (player_breath_gasp_scale->current.value - 1.0f) * lerp + 1.0f;
		lerp = player_breath_gasp_lerp->current.value;
	}

	targetScale = (targetScale - 1.0f) * ps->fWeaponPosFrac + 1.0f;

	ps->holdBreathScale = DiffTrack(targetScale, ps->holdBreathScale, lerp, pml->frametime);
}

qboolean PM_InteruptWeaponWithProneMove( playerState_t *ps )
{
	assert(ps);

	if ( ps->weaponstate == WEAPON_READY
	        || ps->weaponstate == WEAPON_RAISING
	        || ps->weaponstate == WEAPON_DROPPING
	        || ps->weaponstate == WEAPON_RELOADING
	        || ps->weaponstate == WEAPON_RELOAD_START
	        || ps->weaponstate == WEAPON_RELOAD_END
	        || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT
	        || ps->weaponstate == WEAPON_RELOADING_INTERUPT
	        || ps->weaponstate == WEAPON_RECHAMBERING )
	{
		return qtrue;
	}

	if ( ps->weaponstate == WEAPON_FIRING
	        || ps->weaponstate == WEAPON_MELEE_FIRE
	        || ( ps->weaponstate >= WEAPON_OFFHAND_INIT && ps->weaponstate <= WEAPON_OFFHAND_END ) )
	{
		return qfalse;
	}

	PM_Weapon_Idle(ps);
	return qtrue;
}

int BG_ClipForWeapon( int weapon )
{
	return BG_GetWeaponDef(weapon)->iClipIndex;
}

int BG_AmmoForWeapon( int weapon )
{
	return BG_GetWeaponDef(weapon)->iAmmoIndex;
}

int BG_WeaponIsClipOnly( int weapon )
{
	return BG_GetWeaponDef(weapon)->bClipOnly;
}

int BG_WeaponAmmo( const playerState_t *ps, int weapon )
{
	int clipIndex;
	int ammoIndex;

	assert(ps);

	ammoIndex = BG_AmmoForWeapon(weapon);
	clipIndex = BG_ClipForWeapon(weapon);

	return ps->ammo[ammoIndex] + ps->ammoclip[clipIndex];
}

/*
===============
PM_ReloadClip
===============
*/
void PM_ReloadClip( playerState_t *ps )
{
	WeaponDef *weapDef;
	int ammoIndex;
	int clipIndex;
	int ammoReserve;
	int ammoInClip;
	int ammoAdd;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( ps->weaponstate == WEAPON_RELOAD_START || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT )
	{
		if ( !weapDef->iReloadStartAdd )
		{
			return;
		}
	}

	ammoIndex = BG_AmmoForWeapon(ps->weapon);
	clipIndex = BG_ClipForWeapon(ps->weapon);

	ammoReserve = ps->ammo[ammoIndex];
	ammoInClip = ps->ammoclip[clipIndex];

	ammoAdd = BG_GetAmmoClipSize(clipIndex) - ammoInClip;

	if ( ammoAdd > ammoReserve )
	{
		ammoAdd = ammoReserve;
	}

	if ( ps->weaponstate == WEAPON_RELOAD_START || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT )
	{
		if ( weapDef->iReloadStartAdd < BG_GetAmmoClipSize(clipIndex) && ammoAdd > weapDef->iReloadStartAdd )
		{
			ammoAdd = weapDef->iReloadStartAdd;
		}
	}
	else
	{
		if ( weapDef->iReloadAmmoAdd && weapDef->iReloadAmmoAdd < BG_GetAmmoClipSize(clipIndex) && ammoAdd > weapDef->iReloadAmmoAdd )
		{
			ammoAdd = weapDef->iReloadAmmoAdd;
		}
	}

	if ( ammoAdd )
	{
		ps->ammo[ammoIndex] -= ammoAdd;
		ps->ammoclip[clipIndex] += ammoAdd;
	}
}

void PM_WeaponUseAmmo( playerState_t *ps, int weaponIndex, int amount )
{
	int clipIndex;

	assert(ps);

	clipIndex = BG_ClipForWeapon(weaponIndex);
	ps->ammoclip[clipIndex] -= amount;
}

int PM_WeaponAmmoAvailable( playerState_t *ps )
{
	int clipIndex;

	assert(ps);

	clipIndex = BG_ClipForWeapon(ps->weapon);
	return ps->ammoclip[clipIndex];
}

qboolean PM_WeaponClipEmpty( playerState_t *ps )
{
	int result;

	if ( ps->ammoclip[BG_ClipForWeapon(ps->weapon)] == 0 )
		result = 1;
	else
		result = 0;

	return result;
}

void PM_Weapon_FinishRechamber( playerState_t *ps )
{
	assert(ps);
	PM_ContinueWeaponAnim(ps, WEAP_IDLE);
	ps->weaponstate = WEAPON_READY;
}

qboolean PM_Weapon_CheckForRechamber( playerState_t *ps, qboolean delayedAction )
{
	WeaponDef *weapDef;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END )
	{
		return qfalse;
	}

	if ( ps->weaponstate >= WEAPON_OFFHAND_INIT && ps->weaponstate <= WEAPON_OFFHAND_END )
	{
		return qfalse;
	}

	if ( weapDef->bBoltAction && Com_BitCheck(ps->weaponrechamber, ps->weapon) )
	{
		if ( ps->weaponstate == WEAPON_RECHAMBERING )
		{
			if ( delayedAction )
			{
				Com_BitClear(ps->weaponrechamber, ps->weapon);
				PM_AddEvent(ps, EV_EJECT_BRASS);

				if ( ps->weaponTime )
				{
					return qtrue;
				}
			}
		}

		if ( !ps->weaponTime
		        || ( ps->weaponstate != WEAPON_FIRING && ps->weaponstate != WEAPON_RECHAMBERING
		             && ps->weaponstate != WEAPON_MELEE_INIT
		             && ps->weaponstate != WEAPON_MELEE_FIRE && !ps->weaponDelay ) )
		{
			if ( ps->weaponstate == WEAPON_RECHAMBERING )
			{
				PM_Weapon_FinishRechamber(ps);
			}
			else if ( ps->weaponstate == WEAPON_READY )
			{
				if ( ps->fWeaponPosFrac > 0.75f )
					PM_StartWeaponAnim(ps, WEAP_ADS_RECHAMBER);
				else
					PM_StartWeaponAnim(ps, WEAP_RECHAMBER);

				ps->weaponstate = WEAPON_RECHAMBERING;
				ps->weaponTime = weapDef->iRechamberTime;

				if ( weapDef->iRechamberBoltTime && weapDef->iRechamberBoltTime < weapDef->iRechamberTime )
					ps->weaponDelay = weapDef->iRechamberBoltTime;
				else
					ps->weaponDelay = 1;

				PM_AddEvent(ps, EV_RECHAMBER_WEAPON);
			}
		}
	}

	return qfalse;
}

void PM_SetWeaponReloadAddAmmoDelay( playerState_t *ps )
{
	WeaponDef *weapDef;
	int iReloadAddTime;
	int clipIndex;

	assert(ps);

	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( ps->weaponstate == WEAPON_RELOAD_START || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT )
	{
		if ( weapDef->iReloadStartAddTime )
		{
			if ( weapDef->iReloadStartAddTime < weapDef->iReloadStartTime )
				iReloadAddTime = weapDef->iReloadStartAddTime;
			else
				iReloadAddTime = weapDef->iReloadStartTime;
		}
		else
		{
			iReloadAddTime = 0;
		}
	}
	else
	{
		clipIndex = BG_ClipForWeapon(ps->weapon);

		if ( !ps->ammoclip[clipIndex] && !weapDef->weapType )
			iReloadAddTime = weapDef->iReloadEmptyTime;
		else
			iReloadAddTime = weapDef->iReloadTime;

		if ( weapDef->iReloadAddTime && weapDef->iReloadAddTime < iReloadAddTime )
			iReloadAddTime = weapDef->iReloadAddTime;
	}

	if ( weapDef->bBoltAction && Com_BitCheck(ps->weaponrechamber, ps->weapon) )
	{
		if ( !iReloadAddTime )
			iReloadAddTime = ps->weaponTime;

		if ( weapDef->iRechamberBoltTime < iReloadAddTime )
			iReloadAddTime = weapDef->iRechamberBoltTime;

		if ( !iReloadAddTime )
			iReloadAddTime = 1;

		ps->weaponDelay = iReloadAddTime;
	}
	else if ( iReloadAddTime )
	{
		ps->weaponDelay = iReloadAddTime;
	}
}

void PM_SetReloadingState( playerState_t *ps )
{
	WeaponDef *weapDef;
	int clipIndex;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);
	clipIndex = BG_ClipForWeapon(ps->weapon);

	if ( !ps->ammoclip[clipIndex] && !weapDef->weapType )
	{
		PM_StartWeaponAnim(ps, WEAP_RELOAD_EMPTY);
		ps->weaponTime = weapDef->iReloadEmptyTime;
		PM_AddEvent(ps, EV_RELOAD_FROM_EMPTY);
	}
	else
	{
		PM_StartWeaponAnim(ps, WEAP_RELOAD);
		ps->weaponTime = weapDef->iReloadTime;
		PM_AddEvent(ps, EV_RELOAD);
	}

	if ( ps->weaponstate == WEAPON_RELOAD_START_INTERUPT )
		ps->weaponstate = WEAPON_RELOADING_INTERUPT;
	else
		ps->weaponstate = WEAPON_RELOADING;

	PM_SetWeaponReloadAddAmmoDelay(ps);
}

/*
===============
PM_BeginWeaponReload
===============
*/
void PM_BeginWeaponReload( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( ps->weaponstate != WEAPON_READY && ps->weaponstate != WEAPON_FIRING && ps->weaponstate != WEAPON_RECHAMBERING )
	{
		return;
	}

	if ( !ps->weapon || (int)ps->weapon > BG_GetNumWeapons() )
	{
		return;
	}

#ifndef COD2SP
	if ( !BG_WeaponIsClipOnly(ps->weapon) )
	{
		BG_AnimScriptEvent(ps, ANIM_ET_RELOAD, qfalse, qtrue);
	}
#endif

	PM_AddEvent(ps, EV_RESET_ADS);

	if ( weapDef->bSegmentedReload && weapDef->iReloadStartTime )
	{
		PM_StartWeaponAnim(ps, WEAP_RELOAD_START);

		ps->weaponTime = weapDef->iReloadStartTime;
		ps->weaponstate = WEAPON_RELOAD_START;

		PM_AddEvent(ps, EV_RELOAD_START);
		PM_SetWeaponReloadAddAmmoDelay(ps);
	}
	else
	{
		PM_SetReloadingState(ps);
	}
}

/*
===============
PM_BeginWeaponChange
===============
*/
void PM_BeginWeaponChange( playerState_t *ps, int newweapon )
{
	qboolean altswitch;
	qboolean oldWeaponNoAmmo;
	WeaponDef *weapDef;
	int oldweapon;
	int iSlot;

	assert(ps);

	if ( newweapon && !Com_BitCheck(ps->weapons, newweapon))
	{
		return;
	}

	if ( ps->weaponstate == WEAPON_DROPPING )
	{
		return;
	}

	ps->weaponDelay = 0;
	oldweapon = ps->weapon;

	if ( !oldweapon || !Com_BitCheck(ps->weapons, oldweapon) || ps->grenadeTimeLeft > 0 )
	{
		ps->weaponTime = 0;
		ps->weaponstate = WEAPON_DROPPING;
		ps->grenadeTimeLeft = 0;
		PM_SetProneMovementOverride(ps);
		return;
	}

	weapDef = BG_GetWeaponDef(oldweapon);
	altswitch = newweapon && newweapon == weapDef->iAltWeaponIndex;
	oldWeaponNoAmmo = qtrue;

	if ( BG_WeaponIsClipOnly(oldweapon) )
	{
		if ( !ps->ammoclip[BG_ClipForWeapon(oldweapon)] )
			oldWeaponNoAmmo = qfalse;
	}

	ps->grenadeTimeLeft = 0;

	if ( altswitch )
	{
		PM_AddEvent(ps, EV_WEAPON_ALT);
		PM_StartWeaponAnim(ps, WEAP_ALTSWITCHFROM);
	}
	else if ( oldWeaponNoAmmo )
	{
		PM_AddEvent(ps, EV_PUTAWAY_WEAPON);
		PM_StartWeaponAnim(ps, WEAP_DROP);
	}

#ifndef COD2SP
	if ( !altswitch && !(ps->pm_flags & PMF_MANTLE) )
	{
		BG_AnimScriptEvent(ps, ANIM_ET_DROPWEAPON, qfalse, qfalse);
	}
#endif

	ps->weaponstate = WEAPON_DROPPING;
	PM_SetProneMovementOverride(ps);

	if ( altswitch )
		ps->weaponTime = weapDef->iAltDropTime;
	else
		ps->weaponTime = weapDef->iDropTime;

	if ( altswitch )
	{
		iSlot = BG_IsPlayerWeaponInSlot(ps, oldweapon, qtrue);

		if ( iSlot )
		{
			BG_SetPlayerWeaponForSlot(ps, iSlot, newweapon);
		}
	}

}

void PM_Weapon_FinishWeaponChange( pmove_t *pm )
{
	WeaponDef *curWeapDef;
	qboolean bAltRaise;
	int oldweapon;
	int newweapon;
	playerState_t *ps;
	WeaponDef *weapDef;

	ps = pm->ps;
	curWeapDef = BG_GetWeaponDef(ps->weapon);

	if ( Mantle_IsWeaponInactive(ps) )
	{
		newweapon = WP_NONE;
	}
	else if ( ps->pm_flags & PMF_LADDER || !Com_BitCheck(ps->weapons, pm->cmd.weapon) )
	{
		newweapon = WP_NONE;
	}
#ifdef COD2SP
	else if ( (ps->eFlags & EF_VEHICLE_ACTIVE) && !(ps->eFlags & EF_VEHICLE_POPOUT) )
#else
	else if ( ps->pm_flags & PMF_DISABLEWEAPON || !Com_BitCheck(ps->weapons, pm->cmd.weapon) )
#endif
	{
		newweapon = WP_NONE;
	}
	else
	{
		newweapon = pm->cmd.weapon;

		if ( newweapon < 0 || newweapon > BG_GetNumWeapons() )
		{
			newweapon = WP_NONE;
		}
	}

	if ( !Com_BitCheck(ps->weapons, newweapon) )
	{
		newweapon = WP_NONE;
	}

	oldweapon = ps->weapon;
	ps->weapon = (unsigned char)newweapon;
	curWeapDef = BG_GetWeaponDef(ps->weapon);

	if ( oldweapon == newweapon )
	{
		ps->weaponstate = WEAPON_READY;
		PM_StartWeaponAnim(ps, WEAP_IDLE);
	}
	else if ( !oldweapon )
	{
		ps->weaponstate = WEAPON_RAISING;
		ps->weaponTime = BG_GetWeaponDef(newweapon)->iRaiseTime;
		ps->aimSpreadScale = 255;

		PM_StartWeaponAnim(ps, WEAP_RAISE);
		PM_SetProneMovementOverride(ps);
	}
	else
	{
		ps->weaponstate = WEAPON_RAISING;
		PM_SetProneMovementOverride(ps);

		bAltRaise = newweapon && newweapon == BG_GetWeaponDef(oldweapon)->iAltWeaponIndex;

		if ( bAltRaise )
		{
			ps->weaponTime = BG_GetWeaponDef(newweapon)->iAltRaiseTime;
		}
		else
		{
			PM_AddEvent(ps, EV_RAISE_WEAPON);
			ps->weaponTime = BG_GetWeaponDef(newweapon)->iRaiseTime;
		}

#ifndef COD2SP
		weapDef = BG_GetWeaponDef(newweapon);
			BG_UpdateConditionValue(ps->clientNum, ANIM_COND_PLAYERANIMTYPE, weapDef->playerAnimType, qtrue);
		BG_UpdateConditionValue(ps->clientNum, ANIM_COND_WEAPONCLASS, weapDef->weapClass, qtrue);
#endif

		if ( newweapon && newweapon == BG_GetWeaponDef(oldweapon)->iAltWeaponIndex )
		{
			if ( ps->aimSpreadScale < 128 )
			{
				ps->aimSpreadScale = 128;
			}

			PM_StartWeaponAnim(ps, WEAP_ALTSWITCHTO);
		}
		else
		{
#ifndef COD2SP
			BG_AnimScriptEvent(ps, ANIM_ET_RAISEWEAPON, qfalse, qfalse);
#endif
			ps->aimSpreadScale = 255;

			PM_StartWeaponAnim(ps, WEAP_RAISE);
		}
	}
}

void PM_Weapon_FinishWeaponRaise( playerState_t *ps )
{
	assert(ps);
	assert(ps->weaponstate == WEAPON_RAISING);

	ps->weaponstate = WEAPON_READY;
	PM_StartWeaponAnim(ps, WEAP_IDLE);
}

qboolean PM_Weapon_AllowReload( playerState_t *ps )
{
	WeaponDef *weapDef;
	int weapIndex;
	int ammoIndex;

	assert(ps);

	weapDef = BG_GetWeaponDef(ps->weapon);
	weapIndex = BG_ClipForWeapon(ps->weapon);
	ammoIndex = BG_AmmoForWeapon(ps->weapon);

	if ( ps->ammo[ammoIndex] && ps->ammoclip[weapIndex] < BG_GetAmmoClipSize(weapIndex) )
	{
		if ( weapDef->bNoPartialReload )
		{
			if ( !weapDef->iReloadAmmoAdd || weapDef->iReloadAmmoAdd >= BG_GetAmmoClipSize(weapIndex) )
			{
				if ( !ps->ammoclip[weapIndex] )
				{
					return qtrue;
				}
			}
			else if ( BG_GetAmmoClipSize(weapIndex) - ps->ammoclip[weapIndex] >= weapDef->iReloadAmmoAdd )
			{
				return qtrue;
			}
		}
		else
		{
			return qtrue;
		}
	}

	return qfalse;
}

void PM_Weapon_ReloadDelayedAction( playerState_t *ps )
{
	WeaponDef *weapDef;
	int reloadTime;
	int boltTime;
	int clipIndex;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( weapDef->bBoltAction && Com_BitCheck(ps->weaponrechamber, ps->weapon) )
	{
		Com_BitClear(ps->weaponrechamber, ps->weapon);
		PM_AddEvent(ps, EV_EJECT_BRASS);

		if ( ps->weaponstate == WEAPON_RELOAD_START || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT )
		{
			if ( !weapDef->iReloadStartAddTime )
			{
				return;
			}
		}

		if ( ps->weaponTime )
		{
			if ( ps->weaponstate == WEAPON_RELOAD_START || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT )
			{
				if ( weapDef->iReloadStartAddTime < weapDef->iReloadStartTime )
					reloadTime = weapDef->iReloadStartAddTime;
				else
					reloadTime = weapDef->iReloadStartTime;
			}
			else
			{
				clipIndex = BG_ClipForWeapon(ps->weapon);

				if ( !ps->ammoclip[clipIndex] && !weapDef->weapType )
					reloadTime = weapDef->iReloadEmptyTime;
				else
					reloadTime = weapDef->iReloadTime;

				if ( weapDef->iReloadAddTime && weapDef->iReloadAddTime < reloadTime )
				{
					reloadTime = weapDef->iReloadAddTime;
				}
			}

			boltTime = reloadTime;

			if ( weapDef->iRechamberBoltTime < reloadTime )
				boltTime = weapDef->iRechamberBoltTime;
			else
				boltTime = qtrue;

			reloadTime -= boltTime;

			if ( reloadTime < 1 )
			{
				PM_ReloadClip(ps);
			}
			else
			{
				ps->weaponDelay = reloadTime;
			}
		}
		else
		{
			PM_ReloadClip(ps);
		}
	}
	else
	{
		PM_ReloadClip(ps);
	}
}

void PM_Weapon_FinishReloadStart( playerState_t *ps, qboolean delayedAction )
{
	WeaponDef *weapDef;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);
	assert((ps->weaponstate == WEAPON_RELOAD_START) || (ps->weaponstate == WEAPON_RELOAD_START_INTERUPT));

	if ( delayedAction )
	{
		PM_Weapon_ReloadDelayedAction(ps);
	}

	if ( !ps->weaponTime )
	{

		if ( ps->weaponstate != WEAPON_RELOAD_START_INTERUPT || !ps->ammoclip[BG_ClipForWeapon(ps->weapon)] )
		{
			if ( PM_Weapon_AllowReload(ps) )
			{
				PM_SetReloadingState(ps);
				return;
			}
		}

		Com_BitClear(ps->weaponrechamber, ps->weapon);

		if ( weapDef->iReloadEndTime )
		{
			ps->weaponstate = WEAPON_RELOAD_END;
			PM_StartWeaponAnim(ps, WEAP_RELOAD_END);

			ps->weaponTime = weapDef->iReloadEndTime;
			PM_AddEvent(ps, EV_RELOAD_END);
		}
		else
		{
			ps->weaponstate = WEAPON_READY;
			PM_StartWeaponAnim(ps, WEAP_IDLE);
		}
	}
}

void PM_Weapon_FinishReload( playerState_t *ps, qboolean delayedAction )
{
	WeaponDef *weapDef;

	assert(ps);
	assert(ps->weaponstate == WEAPON_RELOADING || ps->weaponstate == WEAPON_RELOADING_INTERUPT);

	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( delayedAction )
	{
		PM_Weapon_ReloadDelayedAction(ps);

		if ( ps->weaponTime )
		{
			return;
		}
	}

	if ( !ps->weaponTime )
	{

		Com_BitClear(ps->weaponrechamber, ps->weapon);

		if ( weapDef->bSegmentedReload )
		{
			if ( ps->weaponstate != WEAPON_RELOADING_INTERUPT )
			{
				if ( PM_Weapon_AllowReload(ps) )
				{
					PM_SetReloadingState(ps);
					return;
				}
			}

			if ( weapDef->iReloadEndTime )
			{
				ps->weaponstate = WEAPON_RELOAD_END;
				PM_StartWeaponAnim(ps, WEAP_RELOAD_END);

				ps->weaponTime = weapDef->iReloadEndTime;
				PM_AddEvent(ps, EV_RELOAD_END);
			}
			else
			{
				ps->weaponstate = WEAPON_READY;
				PM_StartWeaponAnim(ps, WEAP_IDLE);
			}
		}
		else
		{
			ps->weaponstate = WEAPON_READY;
			PM_StartWeaponAnim(ps, WEAP_IDLE);
		}
	}
}

void PM_Weapon_FinishReloadEnd( playerState_t *ps )
{
	assert(ps);
	assert(ps->weaponstate == WEAPON_RELOAD_END);

	ps->weaponstate = WEAPON_READY;
	PM_StartWeaponAnim(ps, WEAP_IDLE);
}

void PM_Weapon_CheckForReload( pmove_t *pm )
{
	WeaponDef *weapDef;
	qboolean reloadRequested;
	qboolean doReload = qfalse;
	int clipIndex;
	int ammoIndex;
	playerState_t *ps;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	weapDef = BG_GetWeaponDef(ps->weapon);

	// Using binoculars
	if ( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END )
	{
		return;
	}

	if ( ps->weaponstate >= WEAPON_OFFHAND_INIT && ps->weaponstate <= WEAPON_OFFHAND_END )
	{
		return;
	}

	reloadRequested = qfalse;

	if ( pm->cmd.buttons & BUTTON_RELOAD )
	{
		reloadRequested = qtrue;
	}

	if ( ps->pm_flags & PMF_RELOAD )
	{
		ps->pm_flags &= ~PMF_RELOAD;
		reloadRequested = qtrue;
	}

	if ( weapDef->bSegmentedReload && ( ps->weaponstate == WEAPON_RELOAD_START || ps->weaponstate == WEAPON_RELOADING ) )
	{
		if ( pm->cmd.buttons & BUTTON_ATTACK && !( pm->oldcmd.buttons & BUTTON_ATTACK ) )
		{
			if ( ps->weaponstate == WEAPON_RELOAD_START )
			{
				ps->weaponstate = WEAPON_RELOAD_START_INTERUPT;
			}
			else if ( ps->weaponstate == WEAPON_RELOADING )
			{
				ps->weaponstate = WEAPON_RELOADING_INTERUPT;
			}
		}
	}

	switch ( ps->weaponstate )
	{
	case WEAPON_RAISING:
	case WEAPON_DROPPING:
	case WEAPON_MELEE_INIT:
	case WEAPON_MELEE_FIRE:
		return;

	case WEAPON_RELOADING:
	case WEAPON_RELOADING_INTERUPT:
	case WEAPON_RELOAD_START:
	case WEAPON_RELOAD_START_INTERUPT:
	case WEAPON_RELOAD_END:
#ifndef COD2SP
		if ( pm->proneChange )
		{
			if ( !BG_WeaponIsClipOnly(ps->weapon) )
			{
				BG_AnimScriptEvent(ps, ANIM_ET_RELOAD, qfalse, qtrue);
			}
		}
#endif
		return;

	default:
		break;
	}

	clipIndex = BG_ClipForWeapon(ps->weapon);
	ammoIndex = BG_AmmoForWeapon(ps->weapon);

	if ( reloadRequested )
	{
		if ( PM_Weapon_AllowReload(ps) )
		{
			doReload = qtrue;
		}
	}

	if ( !ps->ammoclip[clipIndex] && ps->ammo[ammoIndex] )
	{
		if ( ps->weaponstate != WEAPON_FIRING )
		{
			if ( !(ps->pm_flags & PMF_PRONE) || !pm->cmd.forwardmove && !pm->cmd.rightmove )
			{
				doReload = qtrue;
			}
		}
	}

	if ( doReload )
	{
		PM_BeginWeaponReload(ps);
	}
}

/*
===============
PM_SwitchIfEmpty
===============
*/
void PM_SwitchIfEmpty( playerState_t *ps )
{
	assert(ps);

	if ( !BG_WeaponIsClipOnly(ps->weapon) )
	{
		return;
	}

	if ( ps->ammoclip[BG_ClipForWeapon(ps->weapon)] )
	{
		return;
	}

	if ( ps->ammo[BG_AmmoForWeapon(ps->weapon)] )
	{
		return;
	}

	BG_TakePlayerWeapon(ps, ps->weapon);
	PM_AddEvent(ps, EV_NOAMMO);
}

/*
===============
PM_AdjustAimSpreadScale
===============
*/
void PM_AdjustAimSpreadScale( pmove_t *pm, pml_t *pml )
{
	WeaponDef *weapDef;
	int i;
	float increase;
	float decrease;
	float viewchange;
	float wpnScale;
	playerState_t *ps;

	ps = pm->ps;
	assert(ps);
	float turnScale = 0.0099999998f;
	float moveScale = 0.0099999998f;

	weapDef = BG_GetWeaponDef(ps->weapon);
	wpnScale = weapDef->fHipSpreadDecayRate;

	if ( wpnScale != 0 )
	{
		if ( ps->groundEntityNum == ENTITYNUM_NONE && ps->pm_type != PM_NORMAL_LINKED )
		{
			wpnScale *= 0.5f;
		}
		else if ( ps->eFlags & EF_PRONE )
		{
			wpnScale *= weapDef->fHipSpreadProneDecay;
		}
		else if ( ps->eFlags & EF_CROUCH )
		{
			wpnScale *= weapDef->fHipSpreadDuckedDecay;
		}

		decrease = wpnScale * pml->frametime;

		if ( ps->fWeaponPosFrac == 1 )
		{
			increase = 0;
		}
		else
		{
			viewchange = 0;

			if ( weapDef->fHipSpreadTurnAdd != 0 )
			{
				for ( i = 0; i < 2; i++ )
				{
#ifdef DEDICATED
					viewchange = I_fabs(AngleSubtract(pm->cmd.angles[i] * (float)(360.0 / 65536), pm->oldcmd.angles[i] * (float)(360.0 / 65536)))
					             * 0.0099999998f * weapDef->fHipSpreadTurnAdd / pml->frametime + viewchange;
#else
					viewchange = ( I_fabs(AngleSubtract(pm->cmd.angles[i] * (float)(360.0 / 65536), pm->oldcmd.angles[i] * (float)(360.0 / 65536)))
					             * weapDef->fHipSpreadTurnAdd * 0.0099999998f ) / pml->frametime + viewchange;
#endif
				}
			}

			if ( weapDef->fHipSpreadMoveAdd != 0 && (pm->cmd.forwardmove || pm->cmd.rightmove) )
			{
				if ( Vec2Multiply(ps->velocity) > I_square(bg_aimSpreadMoveSpeedThreshold->current.value) )
				{
					viewchange = viewchange + weapDef->fHipSpreadMoveAdd;
				}
			}

			if ( ps->groundEntityNum == ENTITYNUM_NONE && ps->pm_type != PM_NORMAL_LINKED )
			{
				for ( i = 0; i < 2; i++ )
				{
					viewchange = viewchange + 1.28f;
				}
			}

			increase = viewchange * pml->frametime;
		}
	}
	else
	{
		increase = 0;
		decrease = 1;
	}

	ps->aimSpreadScale += (increase - decrease) * 255;

	if ( ps->aimSpreadScale < 0 )
	{
		ps->aimSpreadScale = 0;
	}
	else if ( ps->aimSpreadScale > 255 )
	{
		ps->aimSpreadScale = 255;
	}
}

qboolean PM_Weapon_WeaponTimeAdjust( pmove_t *pm, pml_t *pml )
{
	WeaponDef *weapDef;
	playerState_t *ps;
	qboolean result;

	ps = pm->ps;
	assert(ps);

	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( ps->weaponRestrictKickTime > 0 )
	{
		ps->weaponRestrictKickTime -= pml->msec;
		ps->weaponRestrictKickTime = I_max(ps->weaponRestrictKickTime, 0);
	}

	if ( ps->weaponTime )
	{
		ps->weaponTime -= pml->msec;

		if ( ps->weaponTime <= 0 )
		{
			if ( ( ps->weaponstate < WEAPON_OFFHAND_INIT || ps->weaponstate > WEAPON_OFFHAND_END )
			        && weapDef->bSemiAuto
			        && pm->cmd.buttons & BUTTON_ATTACK
			        && ps->weapon == pm->cmd.weapon
			        && PM_WeaponAmmoAvailable(ps) )
			{
				ps->weaponTime = 1;

				if ( ps->weaponstate == WEAPON_RELOADING
				        || ps->weaponstate == WEAPON_RELOAD_START
				        || ps->weaponstate == WEAPON_RELOAD_END
				        || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT
				        || ps->weaponstate == WEAPON_RELOADING_INTERUPT )
				{
					ps->weaponTime = 0;
				}

				if ( (ps->weaponstate == WEAPON_RELOADING
				        || ps->weaponstate == WEAPON_RELOAD_START
				        || ps->weaponstate == WEAPON_RELOAD_END
				        || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT
				        || ps->weaponstate == WEAPON_RELOADING_INTERUPT)
				        && ps->weaponstate != WEAPON_RELOAD_END
				        && weapDef->bSegmentedReload
				        && weapDef->iReloadStartTime )
				{
					ps->weaponTime = 0;
				}
				else if ( ps->weaponstate == WEAPON_RECHAMBERING )
				{
					PM_Weapon_FinishRechamber(ps);
				}
				else if ( ps->weaponstate == WEAPON_FIRING
				          || ps->weaponstate == WEAPON_RECHAMBERING
				          || ps->weaponstate == WEAPON_MELEE_INIT
				          || ps->weaponstate == WEAPON_MELEE_FIRE )
				{
					PM_ContinueWeaponAnim(ps, WEAP_IDLE);
					ps->weaponstate = WEAPON_READY;
				}
			}
			else
			{
				ps->weaponTime = 0;
			}
		}
	}

	if ( ps->weaponDelay )
	{
		ps->weaponDelay -= pml->msec;

		if ( ps->weaponDelay <= 0 )
		{
			ps->weaponDelay = 0;
			result = qtrue;
			goto weaponTimeAdjust_done;
		}
	}

	result = qfalse;

weaponTimeAdjust_done:
	return result;
}

void PM_Weapon_CheckForChangeWeapon( pmove_t *pm )
{
	playerState_t *ps;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	// Using binoculars
	if ( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END )
	{
		return;
	}

	if ( ps->weaponstate >= WEAPON_OFFHAND_INIT && ps->weaponstate <= WEAPON_OFFHAND_END )
	{
		return;
	}

	if ( !( !ps->weaponTime
	        || ps->weaponstate == WEAPON_RELOADING
	        || ps->weaponstate == WEAPON_RELOAD_START
	        || ps->weaponstate == WEAPON_RELOAD_END
	        || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT
	        || ps->weaponstate == WEAPON_RELOADING_INTERUPT
	        || ps->weaponstate == WEAPON_RECHAMBERING
	        || ps->weaponstate != WEAPON_FIRING
	        && ps->weaponstate != WEAPON_RECHAMBERING
	        && ps->weaponstate != WEAPON_MELEE_INIT
	        && ps->weaponstate != WEAPON_MELEE_FIRE
	        && !ps->weaponDelay ) )
	{
		return;
	}

	if ( Mantle_IsWeaponInactive(ps) )
	{
		if ( ps->weapon )
		{
			PM_BeginWeaponChange(ps, WP_NONE);
		}

		return;
	}

	if ( ps->pm_flags & PMF_LADDER )
	{
		if ( ps->weapon )
		{
			PM_BeginWeaponChange(ps, WP_NONE);
		}

		return;
	}

#ifdef COD2SP
	if ( (ps->eFlags & EF_VEHICLE_ACTIVE) && !(ps->eFlags & EF_VEHICLE_POPOUT) )
#else
	if ( ps->pm_flags & PMF_DISABLEWEAPON )
#endif
	{
		if ( ps->weapon )
		{
			PM_BeginWeaponChange(ps, WP_NONE);
		}

		return;
	}

	if ( ps->weapon != pm->cmd.weapon )
	{
		if ( ( !(ps->pm_flags & PMF_FROZEN) || !ps->weapon ) )
		{
			if ( !pm->cmd.weapon || BG_IsWeaponValid(ps, pm->cmd.weapon) )
			{
				PM_BeginWeaponChange(ps, pm->cmd.weapon);
				return;
			}
		}
	}

	if ( ps->weapon )
	{
		if ( !Com_BitCheck(ps->weapons, ps->weapon) )
		{
			PM_BeginWeaponChange(ps, WP_NONE);
		}
	}
}

qboolean PM_Weapon_FinishFiring( pmove_t *pm, qboolean delayedAction )
{
	playerState_t *ps;

	assert(pm);

	if ( !(pm->cmd.buttons & BUTTON_ATTACK) && !delayedAction )
	{
		ps = pm->ps;
		assert(ps);

		if ( ps->weaponstate == WEAPON_FIRING )
		{
			PM_ContinueWeaponAnim(ps, WEAP_IDLE);
		}

		ps->weaponstate = WEAPON_READY;
		return qtrue;
	}

	return qfalse;
}

void PM_Weapon_StartFiring( playerState_t *ps, qboolean delayedAction )
{
	WeaponDef *weapDef;

	assert(ps);

	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( weapDef->weapType == WEAPTYPE_GRENADE )
	{
		if ( !delayedAction )
		{
			if ( PM_WeaponAmmoAvailable(ps) )
			{
				ps->grenadeTimeLeft = weapDef->iFuseTime;

				PM_StartWeaponAnim(ps, WEAP_HOLD_FIRE);
				PM_AddEvent(ps, EV_PULLBACK_WEAPON);
			}

			ps->weaponDelay = weapDef->iHoldFireTime;
			ps->weaponTime = 0;
		}
	}
	else
	{

		ps->weaponDelay = weapDef->iFireDelay;
		ps->weaponTime = weapDef->iFireTime;

		if ( weapDef->bADSFire )
		{
			ps->weaponDelay = (int)((1.0f - ps->fWeaponPosFrac) * (1.0f / weapDef->fOOPosAnimLength[0]));
		}

#ifndef COD2SP
		BG_AnimScriptEvent(ps, ANIM_ET_FIREWEAPON, qfalse, qtrue);
#endif

		if ( weapDef->bBoltAction )
		{
			Com_BitSet(ps->weaponrechamber, ps->weapon);
		}

		if ( ps->weaponstate != WEAPON_FIRING )
		{
			if ( ps->fWeaponPosFrac >= 1.0f )
				ps->weaponRestrictKickTime = weapDef->iFireTime * weapDef->adsGunKickReducedKickBullets + weapDef->iFireDelay;
			else
				ps->weaponRestrictKickTime = weapDef->iFireTime * weapDef->hipGunKickReducedKickBullets + weapDef->iFireDelay;
		}

	}

	ps->weaponstate = WEAPON_FIRING;
	PM_SetProneMovementOverride(ps);
}

int BG_WeaponShotCount( int weapIndex )
{
	return 1;
}

qboolean PM_Weapon_CheckFiringAmmo( playerState_t *ps )
{
	WeaponDef *weapDef;
	int shotCount;
	int ammoAvail;
	int hasAmmo;
	int notGrenade = 1;

	assert(ps);
	assert(ps->weapon != WP_NONE);

	weapDef = BG_GetWeaponDef(ps->weapon);
	shotCount = BG_WeaponShotCount(ps->weapon);
	ammoAvail = PM_WeaponAmmoAvailable(ps);

	if ( shotCount > ammoAvail )
	{
		hasAmmo = shotCount <= ps->ammo[BG_AmmoForWeapon(ps->weapon)];

		if ( weapDef->weapType == WEAPTYPE_GRENADE )
		{
			notGrenade = 0;
		}

		if ( notGrenade )
		{
			if ( !hasAmmo )
			{
				PM_AddEvent(ps, EV_NOAMMO);
			}
		}

		if ( hasAmmo )
		{
			PM_BeginWeaponReload(ps);
		}
		else
		{
			Com_BitClear(ps->weaponrechamber, ps->weapon);
			PM_ContinueWeaponAnim(ps, WEAP_IDLE);
			ps->weaponTime += 500;
		}

		return qfalse;
	}

	return qtrue;
}

void PM_Weapon_SetFPSFireAnim( playerState_t *ps )
{
	int anim;

	if ( ps->fWeaponPosFrac > 0.75f )
	{
		if ( PM_WeaponClipEmpty(ps) )
			anim = WEAP_ADS_ATTACK_LASTSHOT;
		else
			anim = WEAP_ADS_ATTACK;
	}
	else
	{
		if ( PM_WeaponClipEmpty(ps) )
			anim = WEAP_ATTACK_LASTSHOT;
		else
			anim = WEAP_ATTACK;
	}

	PM_StartWeaponAnim(ps, anim);
}

void PM_Weapon_AddFiringAimSpreadScale( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( ps->fWeaponPosFrac == 1.0f )
	{
		return;
	}

	ps->aimSpreadScale += weapDef->fHipSpreadFireAdd * 255.0f;

	if ( ps->aimSpreadScale > 255 )
	{
		ps->aimSpreadScale = 255;
	}
}

void PM_Weapon_FireWeapon( playerState_t *ps, qboolean delayedAction )
{
	WeaponDef *weapDef;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	PM_Weapon_StartFiring(ps, delayedAction);

	if ( !PM_Weapon_CheckFiringAmmo(ps) )
	{
		return;
	}

	if ( ps->weaponDelay )
	{
		return;
	}

	if ( PM_WeaponAmmoAvailable(ps) != -1 && !(ps->eFlags & EF_TURRET_ACTIVE) )
	{
		PM_WeaponUseAmmo(ps, ps->weapon, BG_WeaponShotCount(ps->weapon));
	}

	if ( weapDef->weapType == WEAPTYPE_GRENADE )
	{
		ps->weaponTime = weapDef->iFireTime;
	}

	PM_Weapon_SetFPSFireAnim(ps);

	if ( PM_WeaponClipEmpty(ps) )
		PM_AddEvent(ps, EV_FIRE_WEAPON_LASTSHOT);
	else
		PM_AddEvent(ps, EV_FIRE_WEAPON);

	PM_HoldBreathFire(ps);
	PM_Weapon_AddFiringAimSpreadScale(ps);
	PM_SwitchIfEmpty(ps);
}

void PM_Weapon_MeleeFire( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	if ( ps->weaponTime < weapDef->iMeleeTime - weapDef->iMeleeDelay )
	{
		ps->weaponTime = weapDef->iMeleeTime - weapDef->iMeleeDelay;
	}

	PM_AddEvent(ps, EV_FIRE_MELEE);
	ps->weaponstate = WEAPON_MELEE_FIRE;

	PM_SetProneMovementOverride(ps);
}

#ifdef COD2SP
// original name unknown
static qboolean PM_Weapon_CheckFriendlyFire( pmove_t *pm )
{
	playerState_t *ps = pm->ps;

	if ( !(ps->pm_flags & PMF_LOOKAT_FRIEND) )
	{
		return qfalse;
	}

	ps->grenadeTimeLeft = 0;
	if ( pmoveHandlers[pm->handler].CheckFriendlyFireUse )
	{
		pmoveHandlers[pm->handler].CheckFriendlyFireUse(ps);
	}

	return qtrue;
}
#endif
void PM_Weapon_MeleeEnd( playerState_t *ps )
{
	assert(ps);
	PM_ContinueWeaponAnim(ps, WEAP_IDLE);
	ps->weaponstate = WEAPON_READY;
}

void PM_Weapon_CheckForMelee( pmove_t *pm, qboolean delayedAction )
{
	WeaponDef *weapDef;
	playerState_t *ps;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	weapDef = BG_GetWeaponDef(ps->weapon);

	// Using binoculars
	if ( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END )
	{
		return;
	}

	if ( ps->weaponstate >= WEAPON_OFFHAND_INIT && ps->weaponstate <= WEAPON_OFFHAND_END )
	{
#ifdef COD2SP
		return;
	}

	if ( (pm->cmd.buttons & BUTTON_MELEE) && (ps->pm_flags & PMF_LOOKAT_FRIEND) )
	{
		ps->grenadeTimeLeft = 0;
		if ( pmoveHandlers[pm->handler].CheckFriendlyFireUse )
		{
			pmoveHandlers[pm->handler].CheckFriendlyFireUse(ps);
		}
#endif
		return;
	}

	if ( !weapDef->iMeleeDamage )
	{
		return;
	}

	if ( delayedAction )
	{
		return;
	}

	if ( ps->weaponDelay
	        && ps->weaponstate != WEAPON_RELOADING
	        && ps->weaponstate != WEAPON_RELOAD_START
	        && ps->weaponstate != WEAPON_RELOAD_END
	        && ps->weaponstate != WEAPON_RELOAD_START_INTERUPT
	        && ps->weaponstate != WEAPON_RELOADING_INTERUPT )
	{
		return;
	}

	if ( !(pm->cmd.buttons & BUTTON_MELEE) )
	{
		ps->pm_flags &= ~PMF_MELEE;
		return;
	}

	if ( ps->pm_flags & PMF_MELEE )
	{
		return;
	}

	ps->pm_flags |= PMF_MELEE;

	if ( ps->fWeaponPosFrac > 0 && weapDef->overlayReticle )
	{
		return;
	}

	switch ( ps->weaponstate )
	{
	case WEAPON_RAISING:
	case WEAPON_DROPPING:
	case WEAPON_MELEE_INIT:
	case WEAPON_MELEE_FIRE:
		return;

	default:
		break;
	}

#ifndef COD2SP
	BG_AnimScriptEvent(ps, ANIM_ET_MELEEATTACK, qfalse, qtrue);
#endif
	PM_StartWeaponAnim(ps, WEAP_MELEE_ATTACK);

	PM_AddEvent(ps, EV_MELEE_SWIPE);

	if ( weapDef->iMeleeDelay )
	{
		ps->weaponTime = weapDef->iMeleeTime;
		ps->weaponDelay = weapDef->iMeleeDelay;
		ps->weaponstate = WEAPON_MELEE_INIT;

		PM_SetProneMovementOverride(ps);
	}
	else
	{
		PM_Weapon_MeleeFire(ps);
	}
}

void PM_Weapon_Idle( playerState_t *ps )
{
	assert(ps);

	ps->pm_flags &= ~(PMF_FRAG | PMF_ADS_OVERRIDE);

	if ( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END )
	{
		PM_ExitBinocularsQuick(ps);
	}

	ps->weaponTime = 0;
	ps->weaponDelay = 0;
	ps->weaponstate = WEAPON_READY;

	PM_StartWeaponAnim(ps, WEAP_IDLE);
}

void PM_Weapon_OffHandInit( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);
	assert(ps->offHandIndex != WP_NONE);

	weapDef = BG_GetWeaponDef(ps->weapon);

	ps->weaponstate = WEAPON_OFFHAND_INIT;
	ps->weaponTime = weapDef->quickDropTime;
	ps->weaponDelay = 0;

	ps->pm_flags &= ~PMF_FRAG;

	PM_ExitAimDownSight(ps);
	PM_StartWeaponAnim(ps, WEAP_EMPTY_DROP);
}

void PM_Weapon_OffHandPrepare( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);
	assert(ps->offHandIndex != WP_NONE);

	weapDef = BG_GetWeaponDef(ps->offHandIndex);

	ps->weaponstate = WEAPON_OFFHAND_PREPARE;
	ps->weaponTime = weapDef->iHoldFireTime;
	ps->weaponDelay = 0;
	ps->pm_flags |= PMF_FRAG;

	BG_AddPredictableEventToPlayerstate(EV_PREP_OFFHAND, ps->offHandIndex, ps);
	PM_StartWeaponAnim(ps, WEAP_HOLD_FIRE);

	PM_SetProneMovementOverride(ps);
}

void PM_Weapon_OffHandHold( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);
	assert(ps->offHandIndex != WP_NONE);

	weapDef = BG_GetWeaponDef(ps->offHandIndex);

	ps->weaponstate = WEAPON_OFFHAND_HOLD;
	ps->weaponTime = 0;
	ps->weaponDelay = 0;
	ps->pm_flags |= PMF_FRAG;
	ps->grenadeTimeLeft = weapDef->iFuseTime;
}

void PM_Weapon_OffHand( pmove_t *pm )
{
	WeaponDef *weapDef;
	playerState_t *ps;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	assert(ps->offHandIndex != WP_NONE);

	if ( pm->oldcmd.buttons & (BUTTON_FRAG | BUTTON_SMOKE) && pm->cmd.buttons & (BUTTON_FRAG | BUTTON_SMOKE) )
	{
		ps->weaponDelay = 1;
		return;
	}

	weapDef = BG_GetWeaponDef(ps->offHandIndex);

	ps->weaponstate = WEAPON_OFFHAND;
	ps->weaponTime = weapDef->iFireTime;
	ps->weaponDelay = 0;

	ps->pm_flags |= PMF_FRAG;

	BG_AddPredictableEventToPlayerstate(EV_USE_OFFHAND, ps->offHandIndex, ps);
	PM_StartWeaponAnim(ps, WEAP_ATTACK);

	PM_WeaponUseAmmo(ps, ps->offHandIndex, 1);
#ifndef COD2SP
	BG_AnimScriptEvent(ps, ANIM_ET_FIREWEAPON, qfalse, qtrue);
#endif

	if ( !BG_WeaponAmmo(ps, ps->offHandIndex) )
	{
		PM_AddEvent(ps, EV_EMPTY_OFFHAND);
	}
}

void PM_Weapon_OffHandEnd( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);

	if ( !ps->weapon )
	{
		ps->weaponTime = 0;
		ps->weaponDelay = 1;
	}
	else
	{
		weapDef = BG_GetWeaponDef(ps->weapon);
		ps->weaponTime = weapDef->quickRaiseTime;
		ps->weaponDelay = 0;

		PM_StartWeaponAnim(ps, WEAP_EMPTY_RAISE);
	}

	ps->weaponstate = WEAPON_OFFHAND_END;
	ps->pm_flags &= ~(PMF_FRAG | PMF_ADS_OVERRIDE);
}

void PM_SendEmtpyOffhandEvent( playerState_t *ps, int offhandSlot )
{
	assert(ps);
	PM_AddEvent(ps, EV_EMPTY_OFFHAND);
#ifdef COD2SP
	if ( BG_GetFirstEquippedOffhand(ps, offhandSlot) )
	{
		if ( offhandSlot == OFFHAND_SLOT_FRAG_GRENADE )
			PM_AddEvent(ps, 0xc9);
		else
			PM_AddEvent(ps, 0xca);
	}
#endif
}

void PM_Weapon_CheckForOffHand( pmove_t *pm )
{
	WeaponDef *weapDef;
	playerState_t *ps;
	int offHandIndex;
	int offhandSlot;

	assert(pm);
	ps = pm->ps;
	assert(ps);

#ifdef COD2SP
	if ( ps->eFlags & (EF_TURRET_ACTIVE | EF_VEHICLE_ACTIVE) )
#else
	if ( ps->eFlags & EF_TURRET_ACTIVE )
	{
		return;
	}

	if ( ps->pm_flags & PMF_DISABLEWEAPON )
#endif
	{
		return;
	}

	// Using binoculars
	if ( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END )
	{
		return;
	}

	if ( ps->weaponstate >= WEAPON_OFFHAND_INIT && ps->weaponstate <= WEAPON_OFFHAND_END && ps->weaponstate != WEAPON_OFFHAND_END )
	{
		return;
	}

	if ( Com_BitCheck(ps->weapons, pm->cmd.offHandIndex) )
	{
		ps->offHandIndex = pm->cmd.offHandIndex;
	}

	assert( ps->offHandIndex == WP_NONE || BG_GetWeaponDef( ps->offHandIndex )->offhandClass != OFFHAND_CLASS_NONE );

	if ( pm->cmd.buttons & BUTTON_FRAG )
	{
		offhandSlot = OFFHAND_SLOT_FRAG_GRENADE;
	}
	else if ( pm->cmd.buttons & BUTTON_SMOKE )
	{
		offhandSlot = OFFHAND_SLOT_SMOKE_GRENADE;
	}
	else
	{
		return;
	}

	offHandIndex = BG_GetFirstAvailableOffhand(ps, offhandSlot);
	assert( offHandIndex == WP_NONE || BG_GetWeaponDef( offHandIndex )->offhandClass != OFFHAND_CLASS_NONE );

	if ( offHandIndex )
	{
		BG_AddPredictableEventToPlayerstate(EV_SWITCH_OFFHAND, offHandIndex, ps);
		ps->offHandIndex = offHandIndex;
	}
	else
	{
		PM_SendEmtpyOffhandEvent(ps, offhandSlot);
		return;
	}

	weapDef = BG_GetWeaponDef(ps->offHandIndex);

	if ( weapDef->weapType != WEAPTYPE_GRENADE )
	{
		Com_Error(ERR_DROP, "[%s] Only grenades are currently supported for off hand use\n", weapDef->szInternalName);
	}

	if ( !weapDef->offhandClass )
	{
		Com_Error(ERR_DROP, "[%s] No offhand class set\n", weapDef->szInternalName);
	}

	if ( !ps->weapon || ps->weaponstate == WEAPON_OFFHAND_END )
		PM_Weapon_OffHandPrepare(ps);
	else
		PM_Weapon_OffHandInit(ps);
}

bool PM_UpdateGrenadeThrow( playerState_t *ps, pml_t *pml )
{
	WeaponDef *weapDef;
	int weapIndex;

	assert(ps);
	assert(pml);

	if ( !(ps->pm_flags & PMF_FRAG) )
	{
		return false;
	}

	weapIndex = ps->offHandIndex;
	weapDef = BG_GetWeaponDef(weapIndex);

	if ( weapDef->weapType != WEAPTYPE_GRENADE )
	{
		return false;
	}

	if ( ps->grenadeTimeLeft <= 0 )
	{
		return false;
	}

	if ( weapDef->bCookOffHold )
	{
		ps->grenadeTimeLeft -= pml->msec;
	}

	if ( ps->grenadeTimeLeft <= 0 )
	{
		PM_WeaponUseAmmo(ps, weapIndex, 1);
		PM_AddEvent(ps, EV_GRENADE_SUICIDE);

		return true;
	}

	return false;
}

void PM_EnterBinoculars( playerState_t *ps )
{
	assert(ps);
	ps->pm_flags |= PMF_BINOCULARS;
	PM_AddEvent(ps, EV_BINOCULAR_ENTER);
}

void PM_ExitBinoculars( playerState_t *ps )
{
	assert(ps);
	ps->pm_flags &= ~PMF_BINOCULARS;
	PM_AddEvent(ps, EV_BINOCULAR_EXIT);
}

void PM_ExitBinocularsQuick( playerState_t *ps )
{
	assert(ps);

	ps->fWeaponPosFrac = 0;

	PM_ExitAimDownSight(ps);
	PM_ExitBinoculars(ps);
}

void Binocular_State_Init( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	PM_ExitAimDownSight(ps);

	ps->weaponTime = 0;
	ps->weaponDelay = weapDef->iAdsTransOutTime + player_adsExitDelay->current.integer;
	ps->weaponstate = WEAPON_BINOCULARS_INIT;
}

void Binocular_State_Raise( playerState_t *ps )
{
	WeaponDef *weapDef;

	assert(ps);
	weapDef = BG_GetWeaponDef(ps->weapon);

	ps->weaponstate = WEAPON_BINOCULARS_RAISE;
	ps->weaponTime = weapDef->quickDropTime;
	ps->weaponDelay = 0;

	PM_StartWeaponAnim(ps, WEAP_EMPTY_DROP);
}

void Binocular_State_Hold( playerState_t *ps )
{
	WeaponDef *weapDef;
	int weapIndex;

	assert(ps);

	weapIndex = BG_GetBinocularWeaponIndex();
	weapDef = BG_GetWeaponDef(weapIndex);

	ps->weaponstate = WEAPON_BINOCULARS_HOLD;
	ps->weaponTime = weapDef->iAdsTransInTime;
	ps->weaponDelay = 0;

	PM_EnterBinoculars(ps);
	PM_StartWeaponAnim(ps, WEAP_IDLE);
}

void Binocular_State_Exit_ADS( playerState_t *ps )
{
	assert(ps);

	ps->weaponstate = WEAPON_BINOCULARS_EXIT_ADS;
	ps->weaponTime = 0;
	ps->weaponDelay = 0;
}

void Binocular_State_Drop( playerState_t *ps )
{
	WeaponDef *weapDef;
	int weapIndex;

	assert(ps);

	weapIndex = BG_GetBinocularWeaponIndex();
	weapDef = BG_GetWeaponDef(weapIndex);

	ps->weaponstate = WEAPON_BINOCULARS_DROP;
	ps->weaponTime = weapDef->iAdsTransOutTime + player_adsExitDelay->current.integer;
	ps->weaponDelay = 0;

	PM_AddEvent(ps, EV_BINOCULAR_DROP);
	PM_StartWeaponAnim(ps, WEAP_IDLE);
}

void Binocular_State_End( pmove_t *pm )
{
	WeaponDef *weapDef;
	playerState_t *ps;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	ps->weaponstate = WEAPON_BINOCULARS_END;
	PM_ExitBinoculars(ps);

	if ( !pm->cmd.weapon )
	{
		ps->weaponTime = 0;
		ps->weaponDelay = 1;
	}
	else
	{
		weapDef = BG_GetWeaponDef(ps->weapon);
		ps->weaponTime = weapDef->quickRaiseTime;
		ps->weaponDelay = 0;
		PM_StartWeaponAnim(ps, WEAP_EMPTY_RAISE);
	}
}

void PM_Weapon_CheckForBinoculars( pmove_t *pm )
{
	WeaponDef *weapDef;
	int weaponButtons;
	bool pressed;
	bool raise;
	bool drop;
	bool fire;
	bool release;
	bool switching;
	bool weaponChanged;
	bool offHandChanged;
	playerState_t *ps;

	ps = pm->ps;
	weaponButtons = BUTTON_ATTACK | BUTTON_MELEE | BUTTON_RELOAD | BUTTON_FRAG | BUTTON_SMOKE;

#ifdef COD2SP
	if ( ps->eFlags & EF_VEHICLE_ACTIVE )
		weaponButtons = BUTTON_MELEE | BUTTON_RELOAD | BUTTON_FRAG | BUTTON_SMOKE;
#endif
	if ( !( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END ) )
	{
		if ( ps->fWeaponPosFrac > 0.0f )
		{
			weapDef = BG_GetWeaponDef(ps->weapon);

			if ( weapDef->overlayReticle )
			{
				return;
			}
		}

		if ( pm->cmd.buttons & weaponButtons )
		{
			return;
		}
	}

	if ( ps->weaponstate == WEAPON_RELOADING
	        || ps->weaponstate == WEAPON_RELOAD_START
	        || ps->weaponstate == WEAPON_RELOAD_END
	        || ps->weaponstate == WEAPON_RELOAD_START_INTERUPT
	        || ps->weaponstate == WEAPON_RELOADING_INTERUPT
	        || ps->weaponstate == WEAPON_FIRING
	        || ps->weaponstate == WEAPON_RECHAMBERING
	        || ps->weaponstate == WEAPON_MELEE_INIT
	        || ps->weaponstate == WEAPON_MELEE_FIRE
	        || ps->weaponstate == WEAPON_MELEE_INIT
	        || ps->weaponstate == WEAPON_MELEE_FIRE
	        || ps->weaponstate == WEAPON_RAISING
	        || ps->weaponstate == WEAPON_DROPPING )
	{
		return;
	}

	if ( ps->weaponstate >= WEAPON_OFFHAND_INIT && ps->weaponstate <= WEAPON_OFFHAND_END )
	{
		return;
	}

	weaponChanged = ( pm->oldcmd.weapon != pm->cmd.weapon );
	offHandChanged = ( pm->oldcmd.offHandIndex != pm->cmd.offHandIndex );
	switching = ( ps->damageCount || weaponChanged || offHandChanged || ( pm->cmd.buttons & weaponButtons ) );

	if ( ps->weaponstate >= WEAPON_BINOCULARS_INIT && ps->weaponstate <= WEAPON_BINOCULARS_END && switching )
	{
		PM_Weapon_Idle(ps);

		if ( pm->cmd.buttons & BUTTON_ATTACK )
		{
			ps->weaponTime = 1;
		}

		return;
	}

	if ( pm->cmd.buttons & BUTTON_ATTACK )
	{
		return;
	}

	if ( ps->weaponstate == WEAPON_BINOCULARS_EXIT_ADS )
	{
		fire = ( !( pm->oldcmd.buttons & ( BUTTON_USE | BUTTON_USERELOAD ) ) && ( pm->cmd.buttons & ( BUTTON_USE | BUTTON_USERELOAD ) ) );
		release = ( ( pm->oldcmd.buttons & ( BUTTON_USE | BUTTON_USERELOAD ) ) && !( pm->cmd.buttons & ( BUTTON_USE | BUTTON_USERELOAD ) ) );

		if ( fire )
		{
			PM_AddEvent(ps, EV_BINOCULAR_FIRE);
		}
		else if ( release )
		{
			PM_AddEvent(ps, EV_BINOCULAR_RELEASE);
		}
	}

	if ( player_toggleBinoculars->current.enabled )
	{
		pressed = ( !( pm->oldcmd.buttons & BUTTON_BINOCULARS ) && pm->cmd.buttons & BUTTON_BINOCULARS );
		raise = ( pressed && ( ps->weaponstate < WEAPON_BINOCULARS_INIT || ps->weaponstate > WEAPON_BINOCULARS_END ) );
		drop = ( pressed && ( ps->weaponstate >= WEAPON_BINOCULARS_RAISE && ps->weaponstate <= WEAPON_BINOCULARS_EXIT_ADS ) );
	}
	else
	{
		pressed = ( ( pm->cmd.buttons & BUTTON_BINOCULARS ) != 0 );
		raise = ( pressed && ( ps->weaponstate < WEAPON_BINOCULARS_INIT || ps->weaponstate > WEAPON_BINOCULARS_END ) );
		drop = ( !pressed && ( ps->weaponstate >= WEAPON_BINOCULARS_RAISE && ps->weaponstate <= WEAPON_BINOCULARS_EXIT_ADS ) );
	}

	if ( raise )
	{
		if ( !BG_GetBinocularWeaponIndex() )
		{
			return;
		}

		if ( !pm->cmd.weapon )
		{
			Binocular_State_Hold(ps);
		}
		else if ( pm->cmd.buttons & BUTTON_ADS )
		{
			Binocular_State_Init(ps);
		}
		else
		{
			Binocular_State_Raise(ps);
		}
	}
	else if ( drop )
	{
		if ( ps->weaponstate == WEAPON_BINOCULARS_RAISE )
		{
			Binocular_State_End(pm);
		}
		else
		{
			Binocular_State_Drop(ps);
		}
	}
}

/*
===============
PM_Weapon
===============
*/
void PM_Weapon( pmove_t *pm, pml_t *pml )
{
	static const int unused = 40;
	qboolean delayedAction;
	playerState_t *ps;

	(void)unused;

	assert(pm);
	ps = pm->ps;
	assert(ps);

	if ( ps->pm_flags & PMF_RESPAWNED )
	{
		return;
	}

	if ( ps->pm_type >= PM_DEAD )
	{
		ps->weapon = WP_NONE;
		return;
	}

	if ( ps->eFlags & EF_TURRET_ACTIVE )
	{
		return;
	}

	PM_UpdateAimDownSightLerp(pm, pml);
	PM_UpdateHoldBreath(pm, pml);

	if ( PM_UpdateGrenadeThrow(ps, pml) )
	{
		return;
	}

	delayedAction = PM_Weapon_WeaponTimeAdjust(pm, pml);

	PM_Weapon_CheckForBinoculars(pm);
	PM_Weapon_CheckForOffHand(pm);
	PM_Weapon_CheckForChangeWeapon(pm);
	PM_Weapon_CheckForReload(pm);
	PM_Weapon_CheckForMelee(pm, delayedAction);

	if ( PM_Weapon_CheckForRechamber(ps, delayedAction) )
	{
		return;
	}

	if ( ps->pm_flags & PMF_PRONE && (pm->cmd.forwardmove || pm->cmd.rightmove)
	        || ps->weaponstate == WEAPON_MELEE_INIT
	        || ps->weaponstate == WEAPON_MELEE_FIRE )
	{
		ps->aimSpreadScale = 255;
	}

	assert((ps->weaponTime >= 0) && (ps->weaponDelay >= 0));

	if ( !delayedAction && (ps->weaponTime || ps->weaponDelay) )
	{
		return;
	}

	switch ( ps->weaponstate )
	{
	case WEAPON_RELOAD_START:
	case WEAPON_RELOAD_START_INTERUPT:
		PM_Weapon_FinishReloadStart(ps, delayedAction);
		break;

	case WEAPON_RELOADING:
	case WEAPON_RELOADING_INTERUPT:
		PM_Weapon_FinishReload(ps, delayedAction);
		break;

	case WEAPON_RELOAD_END:
		PM_Weapon_FinishReloadEnd(ps);
		break;

	case WEAPON_MELEE_INIT:
		PM_Weapon_MeleeFire(ps);
		break;

	case WEAPON_MELEE_FIRE:
		PM_Weapon_MeleeEnd(ps);
		break;

	case WEAPON_DROPPING:
		PM_Weapon_FinishWeaponChange(pm);
		break;

	case WEAPON_RAISING:
		PM_Weapon_FinishWeaponRaise(ps);
		break;

	case WEAPON_OFFHAND_INIT:
		PM_Weapon_OffHandPrepare(ps);
		break;

	case WEAPON_OFFHAND_PREPARE:
		PM_Weapon_OffHandHold(ps);
		break;

	case WEAPON_OFFHAND_HOLD:
		PM_Weapon_OffHand(pm);
		break;

	case WEAPON_OFFHAND:
		PM_Weapon_OffHandEnd(ps);
		break;

	case WEAPON_OFFHAND_END:
		PM_Weapon_Idle(ps);
		break;

	case WEAPON_BINOCULARS_INIT:
		Binocular_State_Raise(ps);
		break;

	case WEAPON_BINOCULARS_RAISE:
		Binocular_State_Hold(ps);
		break;

	case WEAPON_BINOCULARS_HOLD:
		Binocular_State_Exit_ADS(ps);
		break;

	case WEAPON_BINOCULARS_DROP:
		Binocular_State_End(pm);
		break;

	case WEAPON_BINOCULARS_END:
		PM_Weapon_Idle(ps);
		break;

	case WEAPON_BINOCULARS_EXIT_ADS:
		break;

	default:
		if ( !ps->weapon )
		{
			break;
		}

		if ( PM_Weapon_FinishFiring(pm, delayedAction) )
		{
			break;
		}

#ifdef COD2SP
		if ( PM_Weapon_CheckFriendlyFire(pm) )
		{
			break;
		}
#endif
		PM_Weapon_FireWeapon(ps, delayedAction);
		break;
	}
}

void PM_ResetWeaponState( playerState_t *ps )
{
	assert(ps);
	PM_Weapon_Idle(ps);
}

void BG_WeaponFireRecoil( playerState_t *ps, vec3_t vGunSpeed, vec3_t kickAVel )
{
	WeaponDef *weapDef;
	float fPitchKick;
	float fYawKick;
	float fPosLerp;
	int weapIndex;
	float fReducePercent;

	assert(ps);

	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);

	fPosLerp = ps->fWeaponPosFrac;
	fReducePercent = 1.0f;

	if ( ps->weaponRestrictKickTime > 0 )
	{
		if ( fPosLerp == 1.0f )
		{
			fReducePercent = weapDef->adsGunKickReducedKickPercent * 0.0099999998f;
		}
		else
		{
			fReducePercent = weapDef->hipGunKickReducedKickPercent * 0.0099999998f;
		}
	}

	if ( fPosLerp == 1.0f )
	{
		fPitchKick = weapDef->fAdsViewKickPitchMin + (weapDef->fAdsViewKickPitchMax - weapDef->fAdsViewKickPitchMin) * randomf();
		fYawKick = weapDef->fAdsViewKickYawMin + (weapDef->fAdsViewKickYawMax - weapDef->fAdsViewKickYawMin) * randomf();
	}
	else
	{
		fPitchKick = weapDef->fHipViewKickPitchMin + (weapDef->fHipViewKickPitchMax - weapDef->fHipViewKickPitchMin) * randomf();
		fYawKick = weapDef->fHipViewKickYawMin + (weapDef->fHipViewKickYawMax - weapDef->fHipViewKickYawMin) * randomf();
	}

	fPitchKick *= fReducePercent;
	fYawKick *= fReducePercent;

	kickAVel[0] = -fPitchKick;
	kickAVel[1] = fYawKick;
	kickAVel[2] = kickAVel[1] * -0.5f;

	if ( fPosLerp > 0 )
	{
		fPitchKick = weapDef->fAdsGunKickPitchMin + (weapDef->fAdsGunKickPitchMax - weapDef->fAdsGunKickPitchMin) * randomf();
		fYawKick = weapDef->fAdsGunKickYawMin + (weapDef->fAdsGunKickYawMax - weapDef->fAdsGunKickYawMin) * randomf();
	}
	else
	{
		fPitchKick = weapDef->fHipGunKickPitchMin + (weapDef->fHipGunKickPitchMax - weapDef->fHipGunKickPitchMin) * randomf();
		fYawKick = weapDef->fHipGunKickYawMin + (weapDef->fHipGunKickYawMax - weapDef->fHipGunKickYawMin) * randomf();
	}

	fPitchKick *= fReducePercent;
	fYawKick *= fReducePercent;

	vGunSpeed[0] = vGunSpeed[0] + fPitchKick;
	vGunSpeed[1] = vGunSpeed[1] + fYawKick;
}

#ifndef COD2SP
float BG_GetBobCycle(const playerState_t *ps)
{
#endif
#ifdef DEDICATED
	return (float)(ps->bobCycle & 255) / 255.0f * M_PI + (float)(ps->bobCycle & 255) / 255.0f * M_PI + M_PI * 2;
#else
#ifndef COD2SP
	return ((float)(ps->bobCycle & 255) / 255.0f * (M_PI * 2)) + M_PI * 2;
#endif
#endif
#ifndef COD2SP
}

float BG_GetVerticalBobFactor( const playerState_t *ps, float cycle, float speed, float maxAmp )
{
	float amplitude;

	assert(ps);

	if ( ps->viewHeightTarget == PRONE_VIEWHEIGHT )
	{
		amplitude = speed * bg_bobAmplitudeProne->current.value;
	}
	else
	{
		if ( ps->viewHeightTarget == CROUCH_VIEWHEIGHT )
			amplitude = speed * bg_bobAmplitudeDucked->current.value;
		else
			amplitude = speed * bg_bobAmplitudeStanding->current.value;
	}

	if ( amplitude > maxAmp )
	{
		amplitude = maxAmp;
	}

	return 0.75f * ((float)sin( cycle * 2 ) + (float)sin( cycle * 4.0f + M_PI * 0.5f ) * 0.2f) * amplitude;
}

float BG_GetHorizontalBobFactor(const playerState_t *ps, float cycle, float speed, float maxAmp)
{
	float amplitude;
	float bob;

	if (ps->viewHeightTarget == PRONE_VIEWHEIGHT)
		amplitude = speed * bg_bobAmplitudeProne->current.value;
	else if (ps->viewHeightTarget == CROUCH_VIEWHEIGHT)
		amplitude = speed * bg_bobAmplitudeDucked->current.value;
	else
		amplitude = speed * bg_bobAmplitudeStanding->current.value;
	if (amplitude > maxAmp)
		amplitude = maxAmp;
	bob = sin(cycle);
	return bob * amplitude;
}

void BG_CalculateWeaponPosition_BasePosition_angles( weaponState_t *ws, vec3_t angles )
{
	int i;
	float fraction;
	float speedFrac;
	float minSpeed;
	vec3_t targetAngles;
	playerState_t *ps;
	WeaponDef *weapDef;
	int weapIndex;

	ps = ws->ps;

	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);

	if ( ps->eFlags & EF_PRONE )
	{
		minSpeed = weapDef->fProneRotMinSpeed;
	}
	else if ( ps->eFlags & EF_CROUCH )
	{
		minSpeed = weapDef->fDuckedRotMinSpeed;
	}
	else
	{
		minSpeed = weapDef->fStandRotMinSpeed;
	}

	if ( ws->xyspeed > minSpeed && ps->weaponstate != WEAPON_RELOADING )
	{
		fraction = (ws->xyspeed - minSpeed) / (ps->speed - minSpeed);
		fraction = I_fmin(1.0f, I_fmax(0.f, fraction));

		if ( ps->eFlags & EF_PRONE )
		{
			VectorScale(&weapDef->proneRotP, fraction, targetAngles);
		}
		else if ( ps->eFlags & EF_CROUCH )
		{
			VectorScale(&weapDef->duckedRotP, fraction, targetAngles);
		}
		else
		{
			VectorScale(&weapDef->standRotP, fraction, targetAngles);
		}
	}
	else
	{
		VectorClear(targetAngles);
	}

	if ( ps->fWeaponPosFrac != 0 )
	{
		speedFrac = 1.0f - ps->fWeaponPosFrac;
		VectorScale(targetAngles, speedFrac, targetAngles);
	}

	for ( i = 0; i < 3; ++i )
	{
		if ( ws->vLastMoveAng[i] == targetAngles[i] )
		{
			continue;
		}

		if ( ps->viewHeightCurrent == PRONE_VIEWHEIGHT )
		{
			speedFrac = ws->frametime * (targetAngles[i] - ws->vLastMoveAng[i]) * weapDef->fPosProneRotRate;
		}
		else
		{
			speedFrac = ws->frametime * (targetAngles[i] - ws->vLastMoveAng[i]) * weapDef->fPosRotRate;
		}

		if ( ws->vLastMoveAng[i] < targetAngles[i] )
		{
			if ( speedFrac < ws->frametime * 0.1f )
			{
				speedFrac = ws->frametime * 0.1f;
			}

			ws->vLastMoveAng[i] = ws->vLastMoveAng[i] + speedFrac;

			if ( ws->vLastMoveAng[i] > targetAngles[i] )
			{
				ws->vLastMoveAng[i] = targetAngles[i];
			}
		}
		else
		{
			if ( speedFrac > ws->frametime * -0.1f )
			{
				speedFrac = ws->frametime * -0.1f;
			}

			ws->vLastMoveAng[i] = ws->vLastMoveAng[i] + speedFrac;

			if ( ws->vLastMoveAng[i] < targetAngles[i] )
			{
				ws->vLastMoveAng[i] = targetAngles[i];
			}
		}
	}

	if ( ps->fWeaponPosFrac != 0 )
	{
		if ( ps->fWeaponPosFrac < 0.5f )
		{
			speedFrac = 1.0f - ps->fWeaponPosFrac * 2.0f;
			VectorMA(angles, speedFrac, ws->vLastMoveAng, angles);
		}
	}
	else
	{
		VectorAdd(angles, ws->vLastMoveAng, angles);
	}
}

void BG_CalculateWeaponPosition_BaseAngles(weaponState_t *ws, vec3_t angles)
{
	playerState_t *ps;
	WeaponDef *weapDef;
	int weapIndex;

	ps = ws->ps;
	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);
	if (BG_IsAimDownSightWeapon(weapIndex))
		angles[0] += ps->fWeaponPosFrac * weapDef->fAdsAimPitch;
	BG_CalculateWeaponPosition_BasePosition_angles(ws, angles);
}

void BG_CalculateWeaponPosition_IdleAngles(weaponState_t *ws, vec3_t angles)
{
	WeaponDef *weapDef;
	float s;
	float fTargScale;
	float fTargFactor;
	float fIdleLerp;
	playerState_t *ps;
	int weapIndex;
	float idleSpeed;

	fIdleLerp = 0.5f;
	ps = ws->ps;
	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);
	if (BG_IsAimDownSightWeapon(weapIndex))
	{
		fTargScale = weapDef->fHipIdleAmount + ps->fWeaponPosFrac * (weapDef->fAdsIdleAmount - weapDef->fHipIdleAmount);
		idleSpeed = weapDef->hipIdleSpeed + ps->fWeaponPosFrac * (weapDef->adsIdleSpeed - weapDef->hipIdleSpeed);
	}
	else if (weapDef->fHipIdleAmount != 0)
	{
		fTargScale = weapDef->fHipIdleAmount;
		idleSpeed = weapDef->hipIdleSpeed;
	}
	else
	{
		fTargScale = 80;
		idleSpeed = 1;
	}
	if (ps->eFlags & EF_PRONE)
		fTargFactor = weapDef->fIdleProneFactor;
	else if (ps->eFlags & EF_CROUCH)
		fTargFactor = weapDef->fIdleCrouchFactor;
	else
		fTargFactor = 1;
	if ((!weapDef->overlayReticle || ps->fWeaponPosFrac == 0) && fTargFactor != ws->fLastIdleFactor)
	{
		if (fTargFactor > ws->fLastIdleFactor)
		{
			ws->fLastIdleFactor += ws->frametime * 0.5f;
			if (ws->fLastIdleFactor > fTargFactor)
				ws->fLastIdleFactor = fTargFactor;
		}
		else
		{
			ws->fLastIdleFactor -= ws->frametime * 0.5f;
			if (ws->fLastIdleFactor < fTargFactor)
				ws->fLastIdleFactor = fTargFactor;
		}
	}
	fTargScale = fTargScale * ws->fLastIdleFactor;
	if (weapDef->overlayReticle)
		fTargScale = (1 - ps->fWeaponPosFrac) * fTargScale;
	*ws->weapIdleTime += (int)(ws->frametime * 1000 * idleSpeed);
	s = sin(*ws->weapIdleTime * 0.00050000002f);
	angles[2] += fTargScale * s * 0.0099999998f;
	s = sin(*ws->weapIdleTime * 0.00069999998f);
	angles[1] += fTargScale * s * 0.0099999998f;
	s = sin(*ws->weapIdleTime * 0.001f);
	angles[0] += fTargScale * s * 0.0099999998f;
}

void BG_CalculateWeaponPosition_BobOffset(weaponState_t *ws, vec3_t angles)
{
	float fPositionLerp;
	float cycle;
	float speed;
	vec3_t vAngOfs;
	float bobCycle;
	playerState_t *ps;
	WeaponDef *weapDef;
	int weapIndex;

	ps = ws->ps;
	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);
	bobCycle = (float)(ps->bobCycle & 255) / 255.0f * M_PI * 2 + M_PI * 2;
	cycle = bobCycle + M_PI * 0.25f + M_PI * 2;
	speed = ws->xyspeed * 0.16f;
	vAngOfs[0] = BG_GetVerticalBobFactor(ps, cycle, speed, 10) * -1.0f;
	vAngOfs[1] = BG_GetHorizontalBobFactor(ps, cycle, speed, 10) * -1.0f;
	cycle -= M_PI * 0.15f;
	speed *= 1.5f;
	vAngOfs[2] = I_fmin(BG_GetHorizontalBobFactor(ps, cycle, speed, 10), 0);
	fPositionLerp = ps->fWeaponPosFrac;
	if (fPositionLerp != 0)
	{
		speed = 1 - (1 - weapDef->fAdsBobFactor) * fPositionLerp;
		vAngOfs[0] *= speed;
		vAngOfs[1] *= speed;
		vAngOfs[2] *= speed;
	}
	if (weapDef->overlayReticle)
		VectorScale(vAngOfs, 1 - fPositionLerp, vAngOfs);
	VectorAdd(angles, vAngOfs, angles);
}

void BG_CalculateWeaponPosition_DamageKick(weaponState_t *ws, vec3_t angles)
{
	float fRatio;
	float fFactor;
	float fDeflectTime;
	float fReturnTime;
	playerState_t *ps;
	WeaponDef *weapDef;
	int weapIndex;

	if (!ws->damageTime)
		return;
	ps = ws->ps;
	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);
	fFactor = ps->fWeaponPosFrac * 0.5f + 0.5f;
	fDeflectTime = fFactor * 100;
	fReturnTime = fFactor * 400;
	if (ps->fWeaponPosFrac != 0 && weapDef->overlayReticle)
		fFactor = (1 - ps->fWeaponPosFrac * 0.75f) * fFactor;
	fRatio = ws->time - ws->damageTime;
	if (fRatio < fDeflectTime)
	{
		fRatio = fRatio / fDeflectTime;
		fRatio = GetLeanFraction(fRatio);
		fRatio = fRatio * fFactor;
		angles[0] += fRatio * ws->v_dmg_pitch * 0.5f;
		angles[1] -= fRatio * ws->v_dmg_roll;
		angles[2] += fRatio * ws->v_dmg_roll * 0.5f;
	}
	else
	{
		fRatio = 1 - (fRatio - fDeflectTime) / fReturnTime;
		if (fRatio > 0)
		{
			fRatio = 1 - GetLeanFraction(1 - fRatio);
			fRatio = fRatio * fFactor;
			angles[0] += fRatio * ws->v_dmg_pitch * 0.5f;
			angles[1] -= fRatio * ws->v_dmg_roll;
			angles[2] += fRatio * ws->v_dmg_roll * 0.5f;
		}
	}
}

qboolean BG_CalculateWeaponPosition_GunRecoil_SingleAngle( float *fOffset, float *speed, float fTimeStep,
        float fOfsCap, float fGunKickAccel, float fGunKickSpeedMax, float fGunKickSpeedDecay, float fGunKickStaticDecay )
{
	qboolean bCanStop;
	bCanStop = qfalse;
	if ( I_fabs(*fOffset) < 0.25f && I_fabs(*speed) < 1.0f )
	{
		*fOffset = 0;
		*speed = 0;
		bCanStop = 1;
	}
	else
	{
	*fOffset = *fOffset + *speed * fTimeStep;
	if ( *fOffset > fOfsCap )
	{
		*fOffset = fOfsCap;
		if ( *speed > 0 )
		{
			*speed = 0;
		}
	}
	else if ( *fOffset < -fOfsCap )
	{
		*fOffset = -fOfsCap;
		if ( *speed < 0 )
		{
			*speed = 0;
		}
	}
	if ( *fOffset > 0 )
	{
		*speed = *speed - fGunKickAccel * fTimeStep;
	}
	else if ( *fOffset < 0 )
	{
		*speed = *speed + fGunKickAccel * fTimeStep;
	}
	*speed = *speed - *speed * fGunKickSpeedDecay * fTimeStep;
	if ( *speed > 0 )
	{
		*speed = *speed - fGunKickStaticDecay * fTimeStep;
		if ( *speed < 0 )
		{
			*speed = 0;
		}
	}
	else
	{
		*speed = *speed + fGunKickStaticDecay * fTimeStep;
		if ( *speed > 0 )
		{
			*speed = 0;
		}
	}
	if ( *speed > fGunKickSpeedMax )
	{
		*speed = fGunKickSpeedMax;
	}
	else if ( *speed < -fGunKickSpeedMax )
	{
		*speed = -fGunKickSpeedMax;
	}
	}
	return bCanStop;
}

void BG_CalculateWeaponPosition_GunRecoil( weaponState_t *ws, vec3_t angles )
{
	float fTotalTime;
	float fTimeStep;
	qboolean bCanStop;
	float fGunKickAccel;
	float fGunKickSpeedMax;
	float fGunKickSpeedDecay;
	float fGunKickStaticDecay;
	float fPosLerp;
	playerState_t *ps;
	WeaponDef *weapDef;
	int weapIndex;

	ps = ws->ps;

	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);

	if ( !BG_IsAimDownSightWeapon(weapIndex) )
	{
		return;
	}

	fPosLerp = ps->fWeaponPosFrac;

	fGunKickAccel = weapDef->fHipGunKickAccel + (weapDef->fAdsGunKickAccel - weapDef->fHipGunKickAccel) * fPosLerp;
	fGunKickSpeedMax = weapDef->fHipGunKickSpeedMax + (weapDef->fAdsGunKickSpeedMax - weapDef->fHipGunKickSpeedMax) * fPosLerp;
	fGunKickSpeedDecay = weapDef->fHipGunKickSpeedDecay + (weapDef->fAdsGunKickSpeedDecay - weapDef->fHipGunKickSpeedDecay) * fPosLerp;
	fGunKickStaticDecay = weapDef->fHipGunKickStaticDecay + (weapDef->fAdsGunKickStaticDecay - weapDef->fHipGunKickStaticDecay) * fPosLerp;

	bCanStop = qfalse;
	fTotalTime = ws->frametime;

	while ( fTotalTime > 0 )
	{
		if ( fTotalTime > 0.005 )
		{
			fTimeStep = 0.005f;
			fTotalTime -= 0.005;
		}
		else
		{
			fTimeStep = fTotalTime;
			fTotalTime = 0;
		}

		bCanStop = BG_CalculateWeaponPosition_GunRecoil_SingleAngle(ws->vGunOffset, ws->vGunSpeed, fTimeStep,
		            weapDef->fGunMaxPitch, fGunKickAccel, fGunKickSpeedMax, fGunKickSpeedDecay, fGunKickStaticDecay);

		if ( BG_CalculateWeaponPosition_GunRecoil_SingleAngle(&ws->vGunOffset[YAW], &ws->vGunSpeed[YAW], fTimeStep,
		            weapDef->fGunMaxYaw, fGunKickAccel, fGunKickSpeedMax, fGunKickSpeedDecay, fGunKickStaticDecay) && bCanStop )
		{
			break;
		}
	}

	VectorAdd(angles, ws->vGunOffset, angles);
}

void BG_CalculateWeaponAngles( weaponState_t *ws, vec3_t angles )
{
	float leanFrac;
	playerState_t *ps;

	ps = ws->ps;
	assert(ps);

	VectorClear(angles);

	if ( ps->leanf != 0 )
	{
		leanFrac = GetLeanFraction(ps->leanf);
		angles[2] = angles[2] - 2 * leanFrac;
	}

	BG_CalculateWeaponPosition_BaseAngles(ws, angles);
	BG_CalculateWeaponPosition_IdleAngles(ws, angles);
	BG_CalculateWeaponPosition_BobOffset(ws, angles);
	BG_CalculateWeaponPosition_DamageKick(ws, angles);
	BG_CalculateWeaponPosition_GunRecoil(ws, angles);

	angles[0] = AngleSubtract(angles[0], ws->swayAngles[0]);
	angles[1] = AngleSubtract(angles[1], ws->swayAngles[1]);
}

void BG_CalculateView_DamageKick(viewState_t *vs, vec3_t angles)
{
	float fRatio;
	float fFactor;
	playerState_t *ps;
	WeaponDef *weapDef;
	int weapIndex;

	if (!vs->damageTime)
		return;
	ps = vs->ps;
	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);
	fFactor = 1 - ps->fWeaponPosFrac * 0.5f;
	if (ps->fWeaponPosFrac != 0 && weapDef->overlayReticle)
		fFactor = (ps->fWeaponPosFrac * 0.5f + 1) * fFactor;
	fRatio = vs->time - vs->damageTime;
	if (fRatio < 100)
	{
		fRatio = fRatio / 100;
		fRatio = GetLeanFraction(fRatio);
		fRatio = fRatio * fFactor;
		angles[0] += fRatio * vs->v_dmg_pitch;
		angles[2] += fRatio * vs->v_dmg_roll;
	}
	else
	{
		fRatio = 1 - (fRatio - 100) / 400;
		if (fRatio > 0)
		{
			fRatio = 1 - GetLeanFraction(1 - fRatio);
			fRatio = fRatio * fFactor;
			angles[0] += fRatio * vs->v_dmg_pitch;
			angles[2] += fRatio * vs->v_dmg_roll;
		}
	}
}

void BG_CalculateView_IdleAngles(viewState_t *vs, vec3_t angles)
{
	WeaponDef *weapDef;
	float s;
	float fTargScale;
	float fTargFactor;
	float fIdleLerp;
	playerState_t *ps;
	int weapIndex;
	float idleSpeed;

	fIdleLerp = 0.5f;
	ps = vs->ps;
	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);
	if (!weapDef->overlayReticle)
		return;
	if (BG_IsAimDownSightWeapon(weapIndex))
	{
		fTargScale = weapDef->fHipIdleAmount + ps->fWeaponPosFrac * (weapDef->fAdsIdleAmount - weapDef->fHipIdleAmount);
		idleSpeed = weapDef->hipIdleSpeed + ps->fWeaponPosFrac * (weapDef->adsIdleSpeed - weapDef->hipIdleSpeed);
	}
	else if (weapDef->fHipIdleAmount != 0)
	{
		fTargScale = weapDef->fHipIdleAmount;
		idleSpeed = weapDef->hipIdleSpeed;
	}
	else
	{
		fTargScale = 80;
		idleSpeed = 1;
	}
	if (ps->eFlags & EF_PRONE)
		fTargFactor = weapDef->fIdleProneFactor;
	else if (ps->eFlags & EF_CROUCH)
		fTargFactor = weapDef->fIdleCrouchFactor;
	else
		fTargFactor = 1;
	if (weapDef->overlayReticle && ps->fWeaponPosFrac != 0 && fTargFactor != vs->fLastIdleFactor)
	{
		if (fTargFactor > vs->fLastIdleFactor)
		{
			vs->fLastIdleFactor += vs->frametime * 0.5f;
			if (vs->fLastIdleFactor > fTargFactor)
				vs->fLastIdleFactor = fTargFactor;
		}
		else
		{
			vs->fLastIdleFactor -= vs->frametime * 0.5f;
			if (vs->fLastIdleFactor < fTargFactor)
				vs->fLastIdleFactor = fTargFactor;
		}
	}
	fTargScale = fTargScale * vs->fLastIdleFactor;
	fTargScale = fTargScale * ps->fWeaponPosFrac;
	fTargScale = fTargScale * ps->holdBreathScale;
	*vs->weapIdleTime += (int)(ps->holdBreathScale * vs->frametime * 1000 * idleSpeed);
	s = sin(*vs->weapIdleTime * 0.00069999998f);
	angles[1] += fTargScale * s * 0.0099999998f;
	s = sin(*vs->weapIdleTime * 0.001f);
	angles[0] += fTargScale * s * 0.0099999998f;
}

void BG_CalculateView_BobAngles(viewState_t *vs, vec3_t angles)
{
	float fPositionLerp;
	float cycle;
	float speed;
	vec3_t vAngOfs;
	float bobCycle;
	playerState_t *ps;
	WeaponDef *weapDef;
	int weapIndex;

	ps = vs->ps;
	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);
	if (!weapDef->overlayReticle)
		return;
	bobCycle = (float)(ps->bobCycle & 255) / 255.0f * M_PI * 2 + M_PI * 2;
	cycle = bobCycle + M_PI * 0.25f + M_PI * 2;
	speed = vs->xyspeed * 0.16f;
	vAngOfs[0] = BG_GetVerticalBobFactor(ps, cycle, speed, 10) * -1.0f;
	vAngOfs[1] = BG_GetHorizontalBobFactor(ps, cycle, speed, 10) * -1.0f;
	cycle -= M_PI * 0.15f;
	speed *= 1.5f;
	vAngOfs[2] = I_fmin(BG_GetHorizontalBobFactor(ps, cycle, speed, 10), 0);
	fPositionLerp = ps->fWeaponPosFrac;
	if (fPositionLerp != 0)
	{
		speed = 1 - (1 - weapDef->fAdsBobFactor) * fPositionLerp;
		vAngOfs[0] *= speed;
		vAngOfs[1] *= speed;
		vAngOfs[2] *= speed;
	}
	VectorScale(vAngOfs, fPositionLerp, vAngOfs);
	VectorAdd(angles, vAngOfs, angles);
}

void BG_CalculateView_Velocity(viewState_t *vs, vec3_t angles)
{
	float fBob;
	float fSway;
	float bobCycle;
	playerState_t *ps;
	WeaponDef *weapDef;
	int weapIndex;

	ps = vs->ps;
	weapIndex = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapIndex);
	if (!(ps->eFlags & 0x300) && ps->fWeaponPosFrac != 0 && weapDef->fAdsViewBobMult != 0)
	{
		bobCycle = (float)(ps->bobCycle & 255) / 255.0f * M_PI * 2 + M_PI * 2;
		fBob = BG_GetVerticalBobFactor(ps, bobCycle, vs->xyspeed, 45);
		fBob = ps->fWeaponPosFrac * weapDef->fAdsViewBobMult * fBob;
		angles[0] -= fBob;
		fSway = BG_GetHorizontalBobFactor(ps, bobCycle, vs->xyspeed, 45);
		fSway = ps->fWeaponPosFrac * weapDef->fAdsViewBobMult * fSway;
		angles[1] -= fSway;
	}
}

void BG_CalculateViewAngles(viewState_t *vs, vec3_t angles)
{
	VectorClear(angles);

	BG_CalculateView_DamageKick(vs, angles);
	BG_CalculateView_IdleAngles(vs, angles);
	BG_CalculateView_BobAngles(vs, angles);
	BG_CalculateView_Velocity(vs, angles);
}

void BG_CalculateWeaponPosition_Sway( const playerState_t *ps, vec3_t swayViewAngles, vec3_t swayOffset, vec3_t swayAngles, float ssSwayScale, int frametime )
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
	float dt;
	int weapon;

	assert(ps);
	fWeaponPosFrac = ps->fWeaponPosFrac;

	if ( !frametime )
	{
		return;
	}

	weapon = BG_GetViewmodelWeaponIndex(ps);
	weapDef = BG_GetWeaponDef(weapon);

	dt = frametime * 0.001f;

	if ( BG_IsAimDownSightWeapon(weapon) )
	{
		if ( fWeaponPosFrac > 0 && weapDef->overlayReticle )
		{
			return;
		}

		swayMaxAngle = (weapDef->adsSwayMaxAngle - weapDef->swayMaxAngle) * fWeaponPosFrac + weapDef->swayMaxAngle;
		swayLerpSpeed = (weapDef->adsSwayLerpSpeed - weapDef->swayLerpSpeed) * fWeaponPosFrac + weapDef->swayLerpSpeed;
		swayPitchScale = (weapDef->adsSwayPitchScale - weapDef->swayPitchScale) * fWeaponPosFrac + weapDef->swayPitchScale;
		swayYawScale = (weapDef->adsSwayYawScale - weapDef->swayYawScale) * fWeaponPosFrac + weapDef->swayYawScale;
		swayHorizScale = (weapDef->adsSwayHorizScale - weapDef->swayHorizScale) * fWeaponPosFrac + weapDef->swayHorizScale;
		swayVertScale = (weapDef->adsSwayVertScale - weapDef->swayVertScale) * fWeaponPosFrac + weapDef->swayVertScale;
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

	AnglesSubtract(ps->viewangles, swayViewAngles, deltaAngles);

	assert(dt);
	VectorScale(deltaAngles, 1.0f / (dt * 60.0f), deltaAngles);

	deltaAngles[0] = I_fclamp(deltaAngles[0], -swayMaxAngle, swayMaxAngle);
	deltaAngles[1] = I_fclamp(deltaAngles[1], -swayMaxAngle, swayMaxAngle);

	deltaOffset[1] = deltaAngles[1] * swayHorizScale;
	deltaOffset[2] = deltaAngles[0] * swayVertScale;

	swayOffset[1] = DiffTrack(deltaOffset[1], swayOffset[1], swayLerpSpeed, dt);
	swayOffset[2] = DiffTrack(deltaOffset[2], swayOffset[2], swayLerpSpeed, dt);

	deltaAngles[0] = deltaAngles[0] * swayPitchScale;
	deltaAngles[1] = deltaAngles[1] * swayYawScale;

	swayAngles[0] = DiffTrackAngle(deltaAngles[0], swayAngles[0], swayLerpSpeed, dt);
	swayAngles[1] = DiffTrackAngle(deltaAngles[1], swayAngles[1], swayLerpSpeed, dt);

	VectorCopy(ps->viewangles, swayViewAngles);
}
#endif

WeaponDef *BG_LoadWeaponDef( const char *folder, const char *name )
{
	WeaponDef *weapDef;

	if ( !name[0] )
	{
		return NULL;
	}

	weapDef = BG_LoadWeaponDefInternal(folder, name);

	if ( weapDef )
	{
		return weapDef;
	}

#ifdef COD2SP
	weapDef = BG_LoadWeaponDefInternal(folder, "defaultweapon");
#else
	weapDef = BG_LoadWeaponDefInternal(folder, "defaultweapon_mp");
#endif

	if ( !weapDef )
	{
		Com_Error(ERR_DROP, "\x15" "BG_LoadWeaponDef: Could not find default weapon");
	}

	SetConfigString((char **)&weapDef->szInternalName, name);
	return weapDef;
}

#ifdef DEDICATED
// original declaration unknown
static char bg_weapons_unreferenced2[32];
#endif
