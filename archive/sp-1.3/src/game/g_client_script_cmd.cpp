#include "../qcommon/qcommon.h"
#include "g_local.h"
#include "../server/server.h"
#include "../universal/com_sndalias.h"

#define CS_SHELLSHOCKS 0x45d
#define BUTTON_ATTACK 0x1
#define BUTTON_MELEE 0x4
#define BUTTON_USE_RELOAD 0x28

/*
==================
PlayerCmd_giveWeapon
==================
*/
void PlayerCmd_giveWeapon( scr_entref_t entref )
{
	WeaponDef *weapDef;
	const char *pszWeaponName;
	int iWeaponIndex;
	int iAmmoGive;
	int bHadWeapon;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);
	bHadWeapon = Com_BitCheck(pSelf->client->ps.weapons, iWeaponIndex);
	weapDef = BG_GetWeaponDef(iWeaponIndex);

	if ( BG_DoesWeaponNeedSlot(iWeaponIndex) )
	{
		if ( !BG_GetEmptySlotForWeapon(&pSelf->client->ps, iWeaponIndex) )
		{
			Scr_ParamError(0, "Can not give player weapon without having an empty weapon slot\n");
		}
	}

	G_GivePlayerWeapon(&pSelf->client->ps, iWeaponIndex);
	iAmmoGive = weapDef->startAmmo - pSelf->client->ps.ammo[weapDef->ammoIndex];
	if ( iAmmoGive > 0 )
	{
		Add_Ammo(pSelf, iWeaponIndex, iAmmoGive, !bHadWeapon);
	}
}

/*
==================
PlayerCmd_takeWeapon
==================
*/
void PlayerCmd_takeWeapon( scr_entref_t entref )
{
	const char *pszWeaponName;
	int iWeaponIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);
	pSelf->client->ps.ammo[BG_AmmoForWeapon(iWeaponIndex)] = 0;
	pSelf->client->ps.ammoclip[BG_ClipForWeapon(iWeaponIndex)] = 0;
	BG_TakePlayerWeapon(&pSelf->client->ps, iWeaponIndex);
}

/*
==================
PlayerCmd_takeAllWeapons
==================
*/
void PlayerCmd_takeAllWeapons( scr_entref_t entref )
{
	int iWeaponIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pSelf->client->ps.weapon = 0;
	for ( iWeaponIndex = 1; iWeaponIndex <= BG_GetNumWeapons(); iWeaponIndex++ )
	{
		pSelf->client->ps.ammo[BG_AmmoForWeapon(iWeaponIndex)] = 0;
		pSelf->client->ps.ammoclip[BG_ClipForWeapon(iWeaponIndex)] = 0;
		BG_TakePlayerWeapon(&pSelf->client->ps, iWeaponIndex);
	}
}

/*
==================
PlayerCmd_getCurrentWeapon
==================
*/
void PlayerCmd_getCurrentWeapon( scr_entref_t entref )
{
	WeaponDef *weapDef;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( pSelf->client->ps.weapon > 0 )
	{
		weapDef = BG_GetWeaponDef(pSelf->client->ps.weapon);
		Scr_AddString(weapDef->szInternalName);
	}
	else
	{
		Scr_AddString("none");
	}
}

/*
==================
PlayerCmd_getCurrentOffhand
==================
*/
void PlayerCmd_getCurrentOffhand( scr_entref_t entref )
{
	WeaponDef *weapDef;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( pSelf->client->ps.offHandIndex > 0 )
	{
		weapDef = BG_GetWeaponDef(pSelf->client->ps.offHandIndex);
		Scr_AddString(weapDef->szInternalName);
	}
	else
	{
		Scr_AddString("none");
	}
}

/*
==================
PlayerCmd_hasWeapon
==================
*/
void PlayerCmd_hasWeapon( scr_entref_t entref )
{
	const char *pszWeaponName;
	int iWeaponIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = BG_FindWeaponIndexForName(pszWeaponName);
	if ( iWeaponIndex && Com_BitCheck(pSelf->client->ps.weapons, iWeaponIndex) )
	{
		Scr_AddBool(qtrue);
	}
	else
	{
		Scr_AddBool(qfalse);
	}
}

/*
==================
PlayerCmd_switchToWeapon
==================
*/
void PlayerCmd_switchToWeapon( scr_entref_t entref )
{
	const char *pszWeaponName;
	int iWeaponIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);
	if ( !iWeaponIndex )
	{
		Scr_ParamError(0, va("unknown weapon '%s'", pszWeaponName));
	}

	if ( Com_BitCheck(pSelf->client->ps.weapons, iWeaponIndex) )
	{
		G_SelectWeaponIndex(entref.entnum, iWeaponIndex);
		Scr_AddBool(qtrue);
	}
	else
	{
		Scr_AddBool(qfalse);
	}
}

/*
==================
PlayerCmd_switchToOffhand
==================
*/
void PlayerCmd_switchToOffhand( scr_entref_t entref )
{
	const char *pszWeaponName;
	int iWeaponIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);
	if ( !iWeaponIndex )
	{
		Scr_ParamError(0, va("unknown weapon '%s'", pszWeaponName));
	}

	if ( Com_BitCheck(pSelf->client->ps.weapons, iWeaponIndex) )
	{
		G_SetEquippedOffHand(entref.entnum, iWeaponIndex);
		Scr_AddBool(qtrue);
	}
	else
	{
		Scr_AddBool(qfalse);
	}
}

/*
==================
PlayerCmd_giveStartAmmo
==================
*/
void PlayerCmd_giveStartAmmo( scr_entref_t entref )
{
	WeaponDef *weapDef;
	const char *pszWeaponName;
	int iWeaponIndex;
	int iAmmoGive;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);
	if ( Com_BitCheck(pSelf->client->ps.weapons, iWeaponIndex) )
	{
		weapDef = BG_GetWeaponDef(iWeaponIndex);
		iAmmoGive = weapDef->startAmmo - pSelf->client->ps.ammo[weapDef->ammoIndex];
		if ( iAmmoGive > 0 )
		{
			Add_Ammo(pSelf, iWeaponIndex, iAmmoGive, 0);
		}
	}
}

/*
==================
PlayerCmd_giveMaxAmmo
==================
*/
void PlayerCmd_giveMaxAmmo( scr_entref_t entref )
{
	WeaponDef *weapDef;
	const char *pszWeaponName;
	int iWeaponIndex;
	int iAmmoGive;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);
	if ( Com_BitCheck(pSelf->client->ps.weapons, iWeaponIndex) )
	{
		weapDef = BG_GetWeaponDef(iWeaponIndex);
		iAmmoGive = BG_GetAmmoTypeMax(weapDef->ammoIndex) - pSelf->client->ps.ammo[weapDef->ammoIndex];
		if ( iAmmoGive > 0 )
		{
			Add_Ammo(pSelf, iWeaponIndex, iAmmoGive, 0);
		}
	}
}

/*
==================
PlayerCmd_getFractionStartAmmo
==================
*/
void PlayerCmd_getFractionStartAmmo( scr_entref_t entref )
{
	WeaponDef *weapDef;
	const char *pszWeaponName;
	int iWeaponIndex;
	float fAmmoFrac;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);
	if ( Com_BitCheck(pSelf->client->ps.weapons, iWeaponIndex) )
	{
		weapDef = BG_GetWeaponDef(iWeaponIndex);
		if ( weapDef->startAmmo < 1 )
		{
			Scr_AddFloat(1.0f);
			return;
		}

		if ( pSelf->client->ps.ammo[weapDef->ammoIndex] < 1 )
		{
			Scr_AddFloat(0.0f);
			return;
		}

		fAmmoFrac = (float)pSelf->client->ps.ammo[weapDef->ammoIndex] / (float)weapDef->startAmmo;
		Scr_AddFloat(fAmmoFrac);
		return;
	}

	Scr_AddFloat(1.0f);
}

/*
==================
PlayerCmd_getFractionMaxAmmo
==================
*/
void PlayerCmd_getFractionMaxAmmo( scr_entref_t entref )
{
	WeaponDef *weapDef;
	const char *pszWeaponName;
	int iWeaponIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pszWeaponName = Scr_GetString(0);
	iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);
	if ( Com_BitCheck(pSelf->client->ps.weapons, iWeaponIndex) )
	{
		weapDef = BG_GetWeaponDef(iWeaponIndex);
		if ( weapDef->clipOnly )
		{
			if ( BG_GetAmmoClipSize(weapDef->clipIndex) >= 1 )
			{
				if ( pSelf->client->ps.ammoclip[weapDef->clipIndex] < 1 )
				{
					Scr_AddFloat(0.0f);
					return;
				}

				Scr_AddFloat((float)pSelf->client->ps.ammoclip[weapDef->clipIndex] / (float)BG_GetAmmoClipSize(weapDef->clipIndex));
				return;
			}
		}
		else
		{
			if ( BG_GetAmmoTypeMax(weapDef->ammoIndex) >= 1 )
			{
				if ( pSelf->client->ps.ammo[weapDef->ammoIndex] < 1 )
				{
					Scr_AddFloat(0.0f);
					return;
				}

				Scr_AddFloat((float)pSelf->client->ps.ammo[weapDef->ammoIndex] / (float)BG_GetAmmoTypeMax(weapDef->ammoIndex));
				return;
			}
		}
	}

	Scr_AddFloat(1.0f);
}

/*
==================
PlayerCmd_setOrigin
==================
*/
void PlayerCmd_setOrigin( scr_entref_t entref )
{
	vec3_t vNewOrigin;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	Scr_GetVector(0, vNewOrigin);
	SetClientOrigin(pSelf, vNewOrigin);
}

/*
==================
PlayerCmd_SetVelocity
==================
*/
void PlayerCmd_SetVelocity( scr_entref_t entref )
{
	vec3_t vel;
	gentity_t *pSelf;
	gclient_t *client;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	Scr_GetVector(0, vel);
	client = pSelf->client;
	VectorCopy(vel, client->ps.velocity);
}

/*
==================
PlayerCmd_setAngles
==================
*/
void PlayerCmd_setAngles( scr_entref_t entref )
{
	vec3_t angles;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	Scr_GetVector(0, angles);
	SetClientViewAngle(pSelf, angles);
}

/*
==================
PlayerCmd_getAngles
==================
*/
void PlayerCmd_getAngles( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	Scr_AddVector(pSelf->client->ps.viewangles);
}

/*
==================
PlayerCmd_getNormalizedMovement
==================
*/
void PlayerCmd_getNormalizedMovement( scr_entref_t entref )
{
	vec3_t move;
	gentity_t *pSelf;
	gclient_t *client;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	client = pSelf->client;
	move[0] = (float)client->pers.cmd.forwardmove / 127.0f;
	move[1] = (float)client->pers.cmd.rightmove / 127.0f;
	move[2] = 0.0f;
	Scr_AddVector(move);
}

/*
==================
PlayerCmd_useButtonPressed
==================
*/
void PlayerCmd_useButtonPressed( scr_entref_t entref )
{
	gentity_t *pSelf;
	gclient_t *client;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	client = pSelf->client;
	if ( (client->buttonsSinceLastFrame | client->buttons) & BUTTON_USE_RELOAD )
	{
		Scr_AddInt(1);
	}
	else
	{
		Scr_AddInt(0);
	}
}

/*
==================
PlayerCmd_attackButtonPressed
==================
*/
void PlayerCmd_attackButtonPressed( scr_entref_t entref )
{
	gentity_t *pSelf;
	gclient_t *client;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	client = pSelf->client;
	if ( (client->buttonsSinceLastFrame | client->buttons) & BUTTON_ATTACK )
	{
		Scr_AddInt(1);
	}
	else
	{
		Scr_AddInt(0);
	}
}

/*
==================
PlayerCmd_meleeButtonPressed
==================
*/
void PlayerCmd_meleeButtonPressed( scr_entref_t entref )
{
	gentity_t *pSelf;
	gclient_t *client;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	client = pSelf->client;
	if ( (client->buttonsSinceLastFrame | client->buttons) & BUTTON_MELEE )
	{
		Scr_AddInt(1);
	}
	else
	{
		Scr_AddInt(0);
	}
}

/*
==================
PlayerCmd_buttonPressed
==================
*/
void PlayerCmd_buttonPressed( scr_entref_t entref )
{
	const char *button;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		if ( !g_entities[entref.entnum].client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
	}
	button = Scr_GetString(0);
	if ( !button || !*button )
	{
		Scr_ParamError(0, "usage: buttonPressed(<button name>)");
	}
	if ( CL_IsKeyPressed(button) )
	{
		Scr_AddInt(1);
	}
	else
	{
		Scr_AddInt(0);
	}
}

/*
==================
PlayerCmd_playerADS
==================
*/
void PlayerCmd_playerADS( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	Scr_AddFloat(pSelf->client->ps.fWeaponPosFrac);
}

/*
==================
PlayerCmd_isOnGround
==================
*/
void PlayerCmd_isOnGround( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( pSelf->client->ps.groundEntityNum != ENTITYNUM_NONE )
	{
		Scr_AddInt(1);
	}
	else
	{
		Scr_AddInt(0);
	}
}

/*
==================
PlayerCmd_SetViewmodel
==================
*/
void PlayerCmd_SetViewmodel( scr_entref_t entref )
{
	const char *modelName;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	modelName = Scr_GetString(0);
	if ( !modelName || !*modelName )
	{
		Scr_ParamError(0, "usage: setviewmodel(<model name>)");
	}
	pSelf->client->ps.viewmodelIndex = G_ModelIndex(modelName);
}

/*
==================
PlayerCmd_AllowStand
==================
*/
void PlayerCmd_AllowStand( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( Scr_GetInt(0) )
	{
		pSelf->client->ps.pm_flags &= ~PMF_SCRIPT_NO_STAND;
	}
	else
	{
		pSelf->client->ps.pm_flags |= PMF_SCRIPT_NO_STAND;
	}
}

/*
==================
PlayerCmd_AllowCrouch
==================
*/
void PlayerCmd_AllowCrouch( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( Scr_GetInt(0) )
	{
		pSelf->client->ps.pm_flags &= ~PMF_SCRIPT_NO_CROUCH;
	}
	else
	{
		pSelf->client->ps.pm_flags |= PMF_SCRIPT_NO_CROUCH;
	}
}

/*
==================
PlayerCmd_AllowProne
==================
*/
void PlayerCmd_AllowProne( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( Scr_GetInt(0) )
	{
		pSelf->client->ps.pm_flags &= ~PMF_SCRIPT_NO_PRONE;
	}
	else
	{
		pSelf->client->ps.pm_flags |= PMF_SCRIPT_NO_PRONE;
	}
}

/*
==================
PlayerCmd_AllowLeanLeft
==================
*/
void PlayerCmd_AllowLeanLeft( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( Scr_GetInt(0) )
	{
		pSelf->client->ps.pm_flags &= ~PMF_SCRIPT_NO_LEAN_LEFT;
	}
	else
	{
		pSelf->client->ps.pm_flags |= PMF_SCRIPT_NO_LEAN_LEFT;
	}
}

/*
==================
PlayerCmd_AllowLeanRight
==================
*/
void PlayerCmd_AllowLeanRight( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( Scr_GetInt(0) )
	{
		pSelf->client->ps.pm_flags &= ~PMF_SCRIPT_NO_LEAN_RIGHT;
	}
	else
	{
		pSelf->client->ps.pm_flags |= PMF_SCRIPT_NO_LEAN_RIGHT;
	}
}

/*
==================
PlayerCmd_OpenMenu
==================
*/
void PlayerCmd_OpenMenu( scr_entref_t entref )
{
	int iMenuIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( pSelf->client->pers.connected == CON_CONNECTED )
	{
		iMenuIndex = GScr_GetScriptMenuIndex(Scr_GetString(0));
		SV_GameSendServerCommand(entref.entnum, va("popupopen %i", iMenuIndex));
		Scr_AddInt(1);
	}
	else
	{
		Scr_AddInt(0);
	}
}

/*
==================
PlayerCmd_OpenMenuNoMouse
==================
*/
void PlayerCmd_OpenMenuNoMouse( scr_entref_t entref )
{
	int iMenuIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( pSelf->client->pers.connected == CON_CONNECTED )
	{
		iMenuIndex = GScr_GetScriptMenuIndex(Scr_GetString(0));
		SV_GameSendServerCommand(entref.entnum, va("popupopen %i 1", iMenuIndex));
		Scr_AddInt(1);
	}
	else
	{
		Scr_AddInt(0);
	}
}

/*
==================
PlayerCmd_CloseMenu
==================
*/
void PlayerCmd_CloseMenu( scr_entref_t entref )
{
	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		if ( !g_entities[entref.entnum].client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
	}
	SV_GameSendServerCommand(entref.entnum, "popupclose");
}

/*
==================
PlayerCmd_FreezeControls
==================
*/
void PlayerCmd_FreezeControls( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pSelf->client->bFrozen = Scr_GetInt(0);
}

/*
==================
PlayerCmd_SetReverb
==================
*/
void PlayerCmd_SetReverb( scr_entref_t entref )
{
	unsigned int prio_name;
	int prio;
	const char *pszReverb;
	float drylevel;
	float wetlevel;
	float fadetime;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		if ( !g_entities[entref.entnum].client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
	}

	fadetime = 0.0f;
	drylevel = 1.0f;
	wetlevel = 0.5f;

	switch ( Scr_GetNumParam() )
	{
	case 5:
		fadetime = Scr_GetFloat(4);
	case 4:
		wetlevel = Scr_GetFloat(3);
	case 3:
		drylevel = Scr_GetFloat(2);
	case 2:
		break;
	default:
		Scr_Error("Incorrect number of parameters\n");
		return;
	}

	pszReverb = Scr_GetString(1);
	prio_name = Scr_GetConstString(0);
	prio = 1;
	if ( prio_name == scr_const.snd_enveffectsprio_level )
	{
		prio = 1;
	}
	else if ( prio_name == scr_const.snd_enveffectsprio_shellshock )
	{
		prio = 2;
	}
	else
	{
		Scr_Error("priority must be 'snd_enveffectsprio_level' or 'snd_enveffectsprio_shellshock'\n");
	}

	SV_GameSendServerCommand(entref.entnum, va("reverb %i \"%s\" %g %g %g", prio, pszReverb, drylevel, wetlevel, fadetime));
}

/*
==================
PlayerCmd_DeactivateReverb
==================
*/
void PlayerCmd_DeactivateReverb( scr_entref_t entref )
{
	unsigned int prio_name;
	int prio;
	float fadetime;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		if ( !g_entities[entref.entnum].client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
	}

	fadetime = 0.0f;
	switch ( Scr_GetNumParam() )
	{
	case 2:
		fadetime = Scr_GetFloat(1);
	case 1:
		break;
	default:
		Scr_Error("Incorrect number of parameters\n");
		return;
	}

	prio_name = Scr_GetConstString(0);
	prio = 1;
	if ( prio_name == scr_const.snd_enveffectsprio_level )
	{
		prio = 1;
	}
	else if ( prio_name == scr_const.snd_enveffectsprio_shellshock )
	{
		prio = 2;
	}
	else
	{
		Scr_Error("priority must be 'snd_enveffectsprio_level' or 'snd_enveffectsprio_shellshock'\n");
	}

	SV_GameSendServerCommand(entref.entnum, va("deactivatereverb %i %g", prio, fadetime));
}

/*
==================
PlayerCmd_SetChannelVolumes
==================
*/
void PlayerCmd_SetChannelVolumes( scr_entref_t entref )
{
	unsigned int prio_name;
	int prio;
	int shockIndex;
	float fadetime;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		if ( !g_entities[entref.entnum].client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
	}

	fadetime = 0.0f;
	switch ( Scr_GetNumParam() )
	{
	case 3:
		fadetime = Scr_GetFloat(2);
	case 2:
		break;
	default:
		Scr_Error("Incorrect number of parameters\n");
		return;
	}

	shockIndex = G_FindConfigstringIndex(Scr_GetString(1), CS_SHELLSHOCKS, MAX_SHELLSHOCKS, 0, NULL);
	prio_name = Scr_GetConstString(0);
	prio = 2;
	if ( prio_name == scr_const.snd_channelvolprio_holdbreath )
	{
		prio = 2;
	}
	else if ( prio_name == scr_const.snd_channelvolprio_pain )
	{
		prio = 3;
	}
	else if ( prio_name == scr_const.snd_channelvolprio_shellshock )
	{
		prio = 4;
	}
	else
	{
		Scr_Error("priority must be 'snd_channelvolprio_holdbreath', 'snd_channelvolprio_pain', or 'snd_channelvolprio_shellshock'\n");
	}

	SV_GameSendServerCommand(entref.entnum, va("setchannelvol %i %i %g", prio, shockIndex, fadetime));
}

/*
==================
PlayerCmd_DeactivateChannelVolumes
==================
*/
void PlayerCmd_DeactivateChannelVolumes( scr_entref_t entref )
{
	unsigned int prio_name;
	int prio;
	float fadetime;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		if ( !g_entities[entref.entnum].client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
	}

	fadetime = 0.0f;
	switch ( Scr_GetNumParam() )
	{
	case 2:
		fadetime = Scr_GetFloat(1);
	case 1:
		break;
	default:
		Scr_Error("Incorrect number of parameters\n");
		return;
	}

	prio_name = Scr_GetConstString(0);
	prio = 2;
	if ( prio_name == scr_const.snd_channelvolprio_holdbreath )
	{
		prio = 2;
	}
	else if ( prio_name == scr_const.snd_channelvolprio_pain )
	{
		prio = 3;
	}
	else if ( prio_name == scr_const.snd_channelvolprio_shellshock )
	{
		prio = 4;
	}
	else
	{
		Scr_Error("priority must be 'snd_channelvolprio_holdbreath', 'snd_channelvolprio_pain', or 'snd_channelvolprio_shellshock'\n");
	}

	SV_GameSendServerCommand(entref.entnum, va("deactivatechannelvol %i %g", prio, fadetime));
}

/*
==================
ScrCmd_IsLookingAt
==================
*/
void ScrCmd_IsLookingAt( scr_entref_t entref )
{
	gentity_t *pSelf;
	gentity_t *pEnt;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	pEnt = Scr_GetEntity(0);
	Scr_AddInt(pSelf->client->pLookatEnt == pEnt);
}

/*
==================
PlayerCmd_IsFiring
==================
*/
void PlayerCmd_IsFiring( scr_entref_t entref )
{
	gentity_t *pSelf;
	int ws;
	bool bFiring;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	ws = pSelf->client->ps.weaponstate;
	bFiring = (ws == WEAPON_FIRING || ws == WEAPON_RECHAMBERING || ws == WEAPON_MELEE_INIT || ws == WEAPON_MELEE_FIRE);
	Scr_AddBool(bFiring);
}

/*
==================
PlayerCmd_IsThrowingGrenade
==================
*/
void PlayerCmd_IsThrowingGrenade( scr_entref_t entref )
{
	gentity_t *pSelf;
	int ws;
	bool bThrowing;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	ws = pSelf->client->ps.weaponstate;
	bThrowing = (ws >= WEAPON_OFFHAND_INIT && ws <= WEAPON_OFFHAND_END);
	Scr_AddBool(bThrowing);
}

/*
==================
PlayerCmd_IsMeleeing
==================
*/
void PlayerCmd_IsMeleeing( scr_entref_t entref )
{
	gentity_t *pSelf;
	int ws;
	bool bMeleeing;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	ws = pSelf->client->ps.weaponstate;
	bMeleeing = (ws == WEAPON_MELEE_INIT || ws == WEAPON_MELEE_FIRE);
	Scr_AddBool(bMeleeing);
}

/*
==================
ScrCmd_PlayLocalSound
==================
*/
void ScrCmd_PlayLocalSound( scr_entref_t entref )
{
	const char *pszSoundName;
	int index;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		if ( !g_entities[entref.entnum].client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
	}
	pszSoundName = Scr_GetString(0);
	if ( !Com_FindSoundAlias(pszSoundName) )
	{
		Scr_ParamError(0, va("unknown sound alias '%s'", pszSoundName));
	}
	index = G_SoundAliasIndexTransient(pszSoundName);
	SV_GameSendServerCommand(entref.entnum, va("ls %i", index));
}

/*
==================
PlayerCmd_GetWeaponSlotWeapon
==================
*/
void PlayerCmd_GetWeaponSlotWeapon( scr_entref_t entref )
{
	unsigned int sSlot;
	int iWeapSlot;
	int iWeapIndex;
	WeaponDef *weapDef;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	sSlot = Scr_GetConstString(0);
	iWeapSlot = BG_GetWeaponSlotForName(SL_ConvertToString(sSlot));
	if ( !iWeapSlot )
	{
		Scr_ParamError(0, va("Unknown weaponslot name %s. Valid weaponslots are \"primary\" and \"primaryb\"", SL_ConvertToString(sSlot)));
	}

	iWeapIndex = pSelf->client->ps.weaponslots[iWeapSlot];
	if ( !iWeapIndex )
	{
		Scr_AddConstString(scr_const.none);
		return;
	}

	weapDef = BG_GetWeaponDef(iWeapIndex);
	Scr_AddString(weapDef->szInternalName);
}

/*
==================
PlayerCmd_SetWeaponSlotWeapon
==================
*/
void PlayerCmd_SetWeaponSlotWeapon( scr_entref_t entref )
{
	unsigned int sSlot;
	int iWeapSlot;
	int iOldWeapIndex;
	int iWeapIndex;
	const char *pszWeaponName;
	WeaponDef *weapDef;
	qboolean bSwapToSecondPrimary = qfalse;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	sSlot = Scr_GetConstString(0);
	iWeapSlot = BG_GetWeaponSlotForName(SL_ConvertToString(sSlot));
	if ( !iWeapSlot )
	{
		Scr_ParamError(0, va("Unknown weaponslot name %s. Valid weaponslots are \"primary\" and \"primaryb\"", SL_ConvertToString(sSlot)));
	}

	pszWeaponName = Scr_GetString(1);
	if ( !I_stricmp(pszWeaponName, "none") )
	{
		iWeapIndex = 0;
	}
	else
	{
		iWeapIndex = G_GetWeaponIndexForName(pszWeaponName);
		if ( !iWeapIndex )
		{
			Scr_ParamError(1, va("Unknown weapon %s.", pszWeaponName));
		}

		weapDef = BG_GetWeaponDef(iWeapIndex);
		if ( weapDef->weaponSlot != iWeapSlot && ((weapDef->weaponSlot != SLOT_PRIMARY && weapDef->weaponSlot != SLOT_PRIMARYB) || (iWeapSlot != SLOT_PRIMARY && iWeapSlot != SLOT_PRIMARYB)) )
		{
			Scr_ParamError(1, va("Weapon %s goes in the %s weaponslot, not the %s weaponslot.", pszWeaponName, BG_GetWeaponSlotNameForIndex(weapDef->weaponSlot), BG_GetWeaponSlotNameForIndex(iWeapSlot)));
		}
	}

	iOldWeapIndex = pSelf->client->ps.weaponslots[iWeapSlot];
	if ( iOldWeapIndex )
	{
		BG_TakePlayerWeapon(&pSelf->client->ps, iOldWeapIndex);
	}

	if ( !iWeapIndex )
	{
		return;
	}

	if ( iWeapSlot == SLOT_PRIMARYB && !pSelf->client->ps.weaponslots[SLOT_PRIMARY] )
	{
		bSwapToSecondPrimary = qtrue;
	}
	G_GivePlayerWeapon(&pSelf->client->ps, iWeapIndex);
	if ( bSwapToSecondPrimary )
	{
		pSelf->client->ps.weaponslots[SLOT_PRIMARYB] = pSelf->client->ps.weaponslots[SLOT_PRIMARY];
		pSelf->client->ps.weaponslots[SLOT_PRIMARY] = 0;
	}
}

/*
==================
PlayerCmd_GetWeaponSlotAmmo
==================
*/
void PlayerCmd_GetWeaponSlotAmmo( scr_entref_t entref )
{
	unsigned int sSlot;
	int iWeapSlot;
	int iWeapIndex;
	int iAmmoIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	sSlot = Scr_GetConstString(0);
	iWeapSlot = BG_GetWeaponSlotForName(SL_ConvertToString(sSlot));
	if ( !iWeapSlot )
	{
		Scr_ParamError(0, va("Unknown weaponslot name %s. Valid weaponslots are \"primary\" and \"primaryb\"", SL_ConvertToString(sSlot)));
	}

	iWeapIndex = pSelf->client->ps.weaponslots[iWeapSlot];
	if ( !iWeapIndex )
	{
		Scr_AddInt(0);
		return;
	}

	if ( BG_WeaponIsClipOnly(iWeapIndex) )
	{
		iAmmoIndex = BG_ClipForWeapon(iWeapIndex);
		Scr_AddInt(pSelf->client->ps.ammoclip[iAmmoIndex]);
	}
	else
	{
		iAmmoIndex = BG_AmmoForWeapon(iWeapIndex);
		Scr_AddInt(pSelf->client->ps.ammo[iAmmoIndex]);
	}
}

/*
==================
PlayerCmd_SetWeaponSlotAmmo
==================
*/
void PlayerCmd_SetWeaponSlotAmmo( scr_entref_t entref )
{
	unsigned int sSlot;
	int iWeapSlot;
	int iWeapIndex;
	int iSetAmmo;
	int iAmmoIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	sSlot = Scr_GetConstString(0);
	iWeapSlot = BG_GetWeaponSlotForName(SL_ConvertToString(sSlot));
	if ( !iWeapSlot )
	{
		Scr_ParamError(0, va("Unknown weaponslot name %s. Valid weaponslots are \"primary\" and \"primaryb\"", SL_ConvertToString(sSlot)));
	}

	iSetAmmo = Scr_GetInt(1);
	iWeapIndex = pSelf->client->ps.weaponslots[iWeapSlot];
	if ( !iWeapIndex )
	{
		return;
	}

	if ( BG_WeaponIsClipOnly(iWeapIndex) )
	{
		iAmmoIndex = BG_ClipForWeapon(iWeapIndex);
		if ( !iAmmoIndex )
		{
			return;
		}
		if ( iSetAmmo < 0 )
		{
			iSetAmmo = 0;
		}
		else if ( iSetAmmo > BG_GetAmmoClipSize(iAmmoIndex) )
		{
			iSetAmmo = BG_GetAmmoClipSize(iAmmoIndex);
		}
		pSelf->client->ps.ammoclip[iAmmoIndex] = iSetAmmo;
	}
	else
	{
		iAmmoIndex = BG_AmmoForWeapon(iWeapIndex);
		if ( !iAmmoIndex )
		{
			return;
		}
		if ( iSetAmmo < 0 )
		{
			iSetAmmo = 0;
		}
		else if ( iSetAmmo > BG_GetAmmoTypeMax(iAmmoIndex) )
		{
			iSetAmmo = BG_GetAmmoTypeMax(iAmmoIndex);
		}
		pSelf->client->ps.ammo[iAmmoIndex] = iSetAmmo;
	}
}

/*
==================
PlayerCmd_GetWeaponSlotClipAmmo
==================
*/
void PlayerCmd_GetWeaponSlotClipAmmo( scr_entref_t entref )
{
	unsigned int sSlot;
	int iWeapSlot;
	int iWeapIndex;
	int iClipIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	sSlot = Scr_GetConstString(0);
	iWeapSlot = BG_GetWeaponSlotForName(SL_ConvertToString(sSlot));
	if ( !iWeapSlot )
	{
		Scr_ParamError(0, va("Unknown weaponslot name %s. Valid weaponslots are \"primary\" and \"primaryb\"", SL_ConvertToString(sSlot)));
	}

	iWeapIndex = pSelf->client->ps.weaponslots[iWeapSlot];
	if ( !iWeapIndex )
	{
		Scr_AddInt(0);
		return;
	}

	iClipIndex = BG_ClipForWeapon(iWeapIndex);
	if ( !iClipIndex )
	{
		Scr_AddInt(0);
		return;
	}

	Scr_AddInt(pSelf->client->ps.ammoclip[iClipIndex]);
}

/*
==================
PlayerCmd_SetWeaponSlotClipAmmo
==================
*/
void PlayerCmd_SetWeaponSlotClipAmmo( scr_entref_t entref )
{
	unsigned int sSlot;
	int iWeapSlot;
	int iWeapIndex;
	int iSetClipAmmo;
	int iClipIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	sSlot = Scr_GetConstString(0);
	iWeapSlot = BG_GetWeaponSlotForName(SL_ConvertToString(sSlot));
	if ( !iWeapSlot )
	{
		Scr_ParamError(0, va("Unknown weaponslot name %s. Valid weaponslots are \"primary\" and \"primaryb\"", SL_ConvertToString(sSlot)));
	}

	iSetClipAmmo = Scr_GetInt(1);
	iWeapIndex = pSelf->client->ps.weaponslots[iWeapSlot];
	if ( !iWeapIndex )
	{
		Scr_AddInt(0);
		return;
	}

	iClipIndex = BG_ClipForWeapon(iWeapIndex);
	if ( !iClipIndex )
	{
		return;
	}

	if ( iSetClipAmmo < 0 )
	{
		iSetClipAmmo = 0;
	}
	if ( iSetClipAmmo > BG_GetAmmoClipSize(iClipIndex) )
	{
		iSetClipAmmo = BG_GetAmmoClipSize(iClipIndex);
	}
	pSelf->client->ps.ammoclip[iClipIndex] = iSetClipAmmo;
}

/*
==================
ScrCmd_SetAutoPickup
==================
*/
void ScrCmd_SetAutoPickup( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( Scr_GetInt(0) )
	{
		pSelf->client->bDisableAutoPickup = 0;
	}
	else
	{
		pSelf->client->bDisableAutoPickup = 1;
	}
}

/*
==================
PlayerCmd_SetWeaponClipAmmo
==================
*/
void PlayerCmd_SetWeaponClipAmmo( scr_entref_t entref )
{
	const char *weapName;
	int weapIndex;
	int ammoCount;
	int clipIndex;
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	weapName = Scr_GetString(0);
	ammoCount = Scr_GetInt(1);
	weapIndex = G_GetWeaponIndexForName(weapName);
	if ( !weapIndex )
	{
		Scr_AddInt(0);
		return;
	}

	clipIndex = BG_ClipForWeapon(weapIndex);
	if ( !clipIndex )
	{
		return;
	}

	if ( ammoCount < 0 )
	{
		ammoCount = 0;
	}
	if ( ammoCount > BG_GetAmmoClipSize(clipIndex) )
	{
		ammoCount = BG_GetAmmoClipSize(clipIndex);
	}
	pSelf->client->ps.ammoclip[clipIndex] = ammoCount;
}

/*
==================
PlayerCmd_EnableHealthShield
==================
*/
void PlayerCmd_EnableHealthShield( scr_entref_t entref )
{
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	if ( Scr_GetInt(0) )
	{
		pSelf->client->invulnerableEnabled = true;
	}
	else
	{
		pSelf->client->invulnerableEnabled = false;
	}
}

/*
==================
PlayerCmd_SetClientDvar
==================
*/
void PlayerCmd_SetClientDvar( scr_entref_t entref )
{
	int type;
	const char *dvar;
	const char *pszValue;
	char string[1024];
	char outString[1024];
	gentity_t *pSelf;

	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		pSelf = &g_entities[entref.entnum];
		if ( !pSelf->client )
		{
			Scr_ObjectError(va("entity %i is not a player", entref.entnum));
		}
	}
	else
	{
		Scr_ObjectError("not an entity");
		pSelf = NULL;
	}
	dvar = Scr_GetString(0);
	type = Scr_GetType(1);
	if ( type == 3 )
	{
		Scr_ConstructMessageString(1, Scr_GetNumParam() - 1, "Client Dvar Value", string, sizeof(string));
		pszValue = string;
	}
	else
	{
		pszValue = Scr_GetString(1);
	}

	if ( !Dvar_IsValidName(dvar) )
	{
		Scr_Error(va("%s is an invalid dvar name", dvar));
		return;
	}

	SV_GameSendServerCommand(entref.entnum, va("setclientdvar \"%s\" \"%s\"", dvar, outString));
}

static const BuiltinMethodDef methods[] =
{
	{ "giveweapon", PlayerCmd_giveWeapon, 0 },
	{ "takeweapon", PlayerCmd_takeWeapon, 0 },
	{ "takeallweapons", PlayerCmd_takeAllWeapons, 0 },
	{ "getcurrentweapon", PlayerCmd_getCurrentWeapon, 0 },
	{ "getcurrentoffhand", PlayerCmd_getCurrentOffhand, 0 },
	{ "hasweapon", PlayerCmd_hasWeapon, 0 },
	{ "switchtoweapon", PlayerCmd_switchToWeapon, 0 },
	{ "switchtooffhand", PlayerCmd_switchToOffhand, 0 },
	{ "givestartammo", PlayerCmd_giveStartAmmo, 0 },
	{ "givemaxammo", PlayerCmd_giveMaxAmmo, 0 },
	{ "getfractionstartammo", PlayerCmd_getFractionStartAmmo, 0 },
	{ "getfractionmaxammo", PlayerCmd_getFractionMaxAmmo, 0 },
	{ "setorigin", PlayerCmd_setOrigin, 0 },
	{ "setvelocity", PlayerCmd_SetVelocity, 0 },
	{ "setplayerangles", PlayerCmd_setAngles, 0 },
	{ "getplayerangles", PlayerCmd_getAngles, 0 },
	{ "getnormalizedmovement", PlayerCmd_getNormalizedMovement, 0 },
	{ "usebuttonpressed", PlayerCmd_useButtonPressed, 0 },
	{ "attackbuttonpressed", PlayerCmd_attackButtonPressed, 0 },
	{ "meleebuttonpressed", PlayerCmd_meleeButtonPressed, 0 },
	{ "buttonpressed", PlayerCmd_buttonPressed, 0 },
	{ "playerads", PlayerCmd_playerADS, 0 },
	{ "isonground", PlayerCmd_isOnGround, 0 },
	{ "setviewmodel", PlayerCmd_SetViewmodel, 0 },
	{ "allowstand", PlayerCmd_AllowStand, 0 },
	{ "allowcrouch", PlayerCmd_AllowCrouch, 0 },
	{ "allowprone", PlayerCmd_AllowProne, 0 },
	{ "allowleanleft", PlayerCmd_AllowLeanLeft, 0 },
	{ "allowleanright", PlayerCmd_AllowLeanRight, 0 },
	{ "openmenu", PlayerCmd_OpenMenu, 0 },
	{ "openmenunomouse", PlayerCmd_OpenMenuNoMouse, 0 },
	{ "closemenu", PlayerCmd_CloseMenu, 0 },
	{ "freezecontrols", PlayerCmd_FreezeControls, 0 },
	{ "setreverb", PlayerCmd_SetReverb, 0 },
	{ "deactivatereverb", PlayerCmd_DeactivateReverb, 0 },
	{ "setchannelvolumes", PlayerCmd_SetChannelVolumes, 0 },
	{ "deactivatechannelvolumes", PlayerCmd_DeactivateChannelVolumes, 0 },
	{ "islookingat", ScrCmd_IsLookingAt, 0 },
	{ "isthrowinggrenade", PlayerCmd_IsThrowingGrenade, 0 },
	{ "isfiring", PlayerCmd_IsFiring, 0 },
	{ "ismeleeing", PlayerCmd_IsMeleeing, 0 },
	{ "playlocalsound", ScrCmd_PlayLocalSound, 0 },
	{ "setautopickup", ScrCmd_SetAutoPickup, 0 },
	{ "getweaponslotweapon", PlayerCmd_GetWeaponSlotWeapon, 0 },
	{ "setweaponslotweapon", PlayerCmd_SetWeaponSlotWeapon, 0 },
	{ "getweaponslotammo", PlayerCmd_GetWeaponSlotAmmo, 0 },
	{ "setweaponslotammo", PlayerCmd_SetWeaponSlotAmmo, 0 },
	{ "getweaponslotclipammo", PlayerCmd_GetWeaponSlotClipAmmo, 0 },
	{ "setweaponslotclipammo", PlayerCmd_SetWeaponSlotClipAmmo, 0 },
	{ "setweaponclipammo", PlayerCmd_SetWeaponClipAmmo, 0 },
	{ "enablehealthshield", PlayerCmd_EnableHealthShield, 0 },
	{ "setclientdvar", PlayerCmd_SetClientDvar, 0 },
};

/*
==================
Player_GetMethod
==================
*/
BuiltinMethod Player_GetMethod( const char **pName )
{
	unsigned int i;
	const char *name;

	name = *pName;
	for ( i = 0; i < sizeof(methods) / sizeof(methods[0]); i++ )
	{
		if ( !strcmp(name, methods[i].actionString) )
		{
			*pName = methods[i].actionString;
			return methods[i].actionFunc;
		}
	}

	return NULL;
}
