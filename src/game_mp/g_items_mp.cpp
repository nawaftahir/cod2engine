#include "../qcommon/qcommon.h"
#include "g_shared_mp.h"


/*
 * name:		g_items.c
 *
 * desc:		Items are any object that a player can touch to gain some effect.
 *				Pickup will return the number of seconds until they should respawn.
 *				all items should pop when dropped in lava or slime.
 *				Respawnable items don't actually go away when picked up, they are
 *				just made invisible and untouchable.  This allows them to ride
 *				movers and respawn apropriately.
 *
*/

static int itemRegistered[256];

void Touch_Item( gentity_t *ent, gentity_t *other, qboolean touched );

#ifdef DEDICATED
inline int G_ItemClipMask( gentity_t *ent )
{
	int mask;

	mask = ent->clipmask;

	if ( !ent->clipmask )
	{
		mask = CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_MISSILECLIP | CONTENTS_ITEMCLIP;
	}

	return mask;
}
#else
inline int G_ItemClipMask( gentity_t *ent );
void Fill_Clip( playerState_t *ps, int weapon );
void Touch_Item_Auto( gentity_t *ent, gentity_t *other, qboolean bTouched );
void Touch_Item( gentity_t *ent, gentity_t *other, qboolean touched );
void DroppedItemClearOwner( gentity_t *pSelf );
void G_GetItemClassname( const gitem_t *item, unsigned short *out );
gentity_t* LaunchItem( const gitem_t *item, vec3_t origin, vec3_t angles, int ownerNum );
gentity_t *Drop_Weapon( gentity_t *pEnt, int iWeaponIndex, unsigned int tag );
void FinishSpawningItem( gentity_t *ent );
void ClearRegisteredItems();
void SaveRegisteredWeapons();
void SaveRegisteredItems();
void RegisterItem( int iItemIndex, qboolean bUpdateCS );
int G_RegisterWeapon( int weapIndex );
int IsItemRegistered( int iItemIndex );
void G_SpawnItem( gentity_t *ent, const gitem_t *item );
void G_BounceCorpse( gentity_t *ent, corpseInfo_t *corpseInfo, trace_t *trace, vec3_t endpos );
void G_GetAnimDeltaForCorpse( gentity_t *ent, corpseInfo_t *ci, vec3_t originChange );
void G_RunCorpseMove( gentity_t *ent );
void G_RunCorpseAnimate( gentity_t *ent );
void G_RunCorpse( gentity_t *ent );

#endif
gentity_t *Drop_Weapon( gentity_t *pEnt, int iWeaponIndex, unsigned int tag );
void RegisterItem( int iItemIndex, qboolean bUpdateCS );

/*
==============
Fill_Clip
	push reserve ammo into available space in the clip
==============
*/
void Fill_Clip( playerState_t *ps, int weapon )
{
	int inclip;
	int clipSize;
	int ammomove;
	int iAmmoIndex;
	int iClipIndex;

	iAmmoIndex = BG_AmmoForWeapon(weapon);
	iClipIndex = BG_ClipForWeapon(weapon);

	if ( weapon <= 0 || weapon > BG_GetNumWeapons() )
	{
		return;
	}

	inclip = ps->ammoclip[iClipIndex];
	clipSize = BG_GetAmmoClipSize(iClipIndex);
	ammomove = clipSize - inclip;

	if ( ammomove > ps->ammo[iAmmoIndex] )
	{
		ammomove = ps->ammo[iAmmoIndex];
	}

	if ( ammomove )
	{
		ps->ammo[iAmmoIndex] -= ammomove;
		ps->ammoclip[iClipIndex] += ammomove;
	}
}

int Add_Ammo( gentity_t *ent, int weapon, int count, qboolean fillClip )
{
	int ammoweap;
	int clipweap;
	qboolean clipOnly;
	int oldAmmo;
	int oldClip;

	ammoweap = BG_AmmoForWeapon(weapon);
	clipweap = BG_ClipForWeapon(weapon);
	clipOnly = qfalse;

	oldAmmo = ent->client->ps.ammo[ammoweap];
	oldClip = ent->client->ps.ammoclip[clipweap];

	ent->client->ps.ammo[ammoweap] += count;

	if ( BG_WeaponIsClipOnly(weapon) )
	{
		G_GivePlayerWeapon(&ent->client->ps, weapon);
		clipOnly = qtrue;
	}

	if ( fillClip || clipOnly )
	{
		Fill_Clip(&ent->client->ps, weapon);
	}

	if ( clipOnly )
	{
		ent->client->ps.ammo[ammoweap] = 0;
	}
	else
	{
		if ( ent->client->ps.ammo[ammoweap] > BG_GetAmmoTypeMax(ammoweap) )
		{
			ent->client->ps.ammo[ammoweap] = BG_GetAmmoTypeMax(ammoweap);
		}
	}

	if ( ent->client->ps.ammoclip[clipweap] > BG_GetAmmoClipSize(clipweap) )
	{
		ent->client->ps.ammoclip[clipweap] = BG_GetAmmoClipSize(clipweap);
	}

	if ( BG_GetWeaponDef(weapon)->iSharedAmmoCapIndex >= 0 )
	{
		count = BG_GetMaxPickupableAmmo(&ent->client->ps, weapon);

		if ( count < 0 )
		{
			if ( BG_WeaponIsClipOnly(weapon) )
			{
				ent->client->ps.ammoclip[clipweap] += count;

				if ( ent->client->ps.ammoclip[clipweap] <= 0 )
				{
					ent->client->ps.ammoclip[clipweap] = 0;
					BG_TakePlayerWeapon(&ent->client->ps, weapon);
					return 0;
				}
			}
			else
			{
				ent->client->ps.ammo[ammoweap] += count;

				if ( ent->client->ps.ammo[ammoweap] < 0 )
				{
					ent->client->ps.ammo[ammoweap] = 0;
				}
			}
		}
	}

	return ent->client->ps.ammo[ammoweap] - oldAmmo + (ent->client->ps.ammoclip[clipweap] - oldClip);
}

qboolean Pickup_Ammo( gentity_t *ent, gentity_t *other )
{
	int quantity;
	int added;
	gitem_t *item;
	WeaponDef *weapDef;

	item = &bg_itemlist[ent->item.index];

	if ( ent->count )
	{
		quantity = ent->count;
	}
	else
	{
		quantity = item->quantity;
	}

	added = Add_Ammo(other, item->giTag, quantity, qfalse);

	if ( !added )
	{
		return qfalse;
	}

	if ( BG_WeaponIsClipOnly(item->giTag) )
	{
		SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_PICKUP_CLIPONLY_AMMO\x14%s\"", 102, BG_GetWeaponDef(item->giTag)->szDisplayName));
	}
	else
	{
		SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_PICKUP_AMMO\x14%s\"", 102, BG_GetWeaponDef(item->giTag)->szDisplayName));
	}

	Scr_AddEntity(other);
	Scr_Notify(ent, scr_const.trigger, 1);

	weapDef = BG_GetWeaponDef(item->giTag);

	if ( weapDef->offhandClass )
	{
		SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"%i\"", 73, 4));
	}
	else
	{
		SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"%i\"", 73, 1));
	}

	return qtrue;
}

qboolean Pickup_Weapon( gentity_t *ent, gentity_t *other, int *pickupEvent, qboolean touched )
{
	int quantity;
	int clipAmmo;
	qboolean alreadyHave;
	int weapIdx;
	int ammoTaken;
	gentity_t *droppedEnt;
	WeaponDef *weapDef;
	gitem_t *item;

	alreadyHave = qfalse;
	droppedEnt = NULL;

	item = &bg_itemlist[ent->item.index];
	weapIdx = item->giTag;
	weapDef = BG_GetWeaponDef(weapIdx);

	if ( ent->count < 0 )
	{
		quantity = 0;
	}
	else
	{
		if ( !ent->count )
		{
			int min;
			int max;

			max = weapDef->iDropAmmoMax;
			min = weapDef->iDropAmmoMin;

			if ( max < min )
			{
				max = min;
				min = weapDef->iDropAmmoMax;
			}

			if ( !max && !min )
			{
				ent->count = I_fround((randomf() + 1.0f) * 0.5f * (BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx)) - 1)) + 1;
			}
			else if ( max < 0 )
			{
				ent->count = 0;
			}
			else
			{
				ent->count = max == min ? min : rand() % (max - min) + min;

				if ( ent->count <= 0 )
				{
					ent->count = 0;
				}
			}
		}

		if ( ent->count > BG_GetAmmoTypeMax(BG_AmmoForWeapon(weapIdx)) )
		{
			ent->count = BG_GetAmmoTypeMax(BG_AmmoForWeapon(weapIdx));
		}

		quantity = ent->count;
	}

	if ( ent->item.count2 < 0 )
	{
		clipAmmo = 0;
	}
	else
	{
		if ( !ent->item.count2 )
		{
			if ( ent->count < 0 )
			{
				ent->item.count2 = 0;
			}
			else
			{
				ent->item.count2 = BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx));

				if ( ent->item.count2 > ent->count )
				{
					ent->item.count2 = ent->count;
				}

				ent->count = ent->count - ent->item.count2;
				quantity = ent->count;
			}
		}

		if ( ent->item.count2 > BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx)) )
		{
			ent->item.count2 = BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx));
		}

		clipAmmo = ent->item.count2;
	}

	// check if player already had the weapon
	alreadyHave = Com_BitCheck(other->client->ps.weapons, weapIdx);

	if ( !alreadyHave )
	{
		if ( !BG_DoesWeaponNeedSlot(weapIdx) )
		{
			G_GivePlayerWeapon(&other->client->ps, weapIdx);
		}
		else
		{
			if ( other->client->ps.weapon )
			{
				if ( !Com_BitCheck(other->client->ps.weapons, other->client->ps.weapon) )
				{
					return qfalse;
				}

				if ( !BG_IsPlayerWeaponInSlot(&other->client->ps, other->client->ps.weapon, qtrue)
				        && !BG_GetStackSlotForWeapon(&other->client->ps, other->client->ps.weapon, BG_GetWeaponDef(other->client->ps.weapon)->weapSlot)
				        && !BG_GetEmptySlotForWeapon(&other->client->ps, weapIdx) )
				{
					Com_Printf("WARNING: cannot swap out a debug weapon (can result from too many weapons given to the player)\n");
					return qfalse;
				}
			}

			if ( !BG_GetEmptySlotForWeapon(&other->client->ps, weapIdx)
			        && !BG_GetStackSlotForWeapon(&other->client->ps, weapIdx, BG_GetWeaponDef(other->client->ps.weapon)->weapSlot) )
			{
				if ( weapDef->weapSlot == BG_GetWeaponDef(other->client->ps.weapon)->weapSlot )
				{
					droppedEnt = Drop_Weapon(other, other->client->ps.weapon, 0);
				}
				else
				{
					int slot;
					int weapon;
					int ammoIdx;
					int clipIdx;

					for ( slot = WEAPSLOT_PRIMARY; slot <= WEAPSLOT_PRIMARYB; slot++ )
					{
						weapon = other->client->ps.weaponslots[slot];
						ammoIdx = BG_AmmoForWeapon(weapIdx);
						clipIdx = BG_ClipForWeapon(weapIdx);

						if ( !other->client->ps.ammo[ammoIdx] && !other->client->ps.ammoclip[clipIdx] )
						{
							droppedEnt = Drop_Weapon(other, weapon, 0);
							break;
						}
					}

					if ( slot > WEAPSLOT_PRIMARYB )
					{
						SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_CANT_GET_PRIMARY_WEAP_MESSAGE\"", 102));
						return qfalse;
					}
				}

				if ( droppedEnt )
				{
					droppedEnt->spawnflags = ent->spawnflags;
					droppedEnt->s.groundEntityNum = ent->s.groundEntityNum;

					G_SetOrigin(droppedEnt, ent->r.currentOrigin);
					G_SetAngle(droppedEnt, ent->r.currentAngles);

					SV_LinkEntity(droppedEnt);
				}
				else
				{
					return qfalse;
				}
			}

			G_GivePlayerWeapon(&other->client->ps, weapIdx);

			if ( !touched )
			{
				G_SelectWeaponIndex(other - g_entities, weapIdx);
			}
		}
	}

	if ( alreadyHave )
	{
		*pickupEvent = EV_AMMO_PICKUP;

		quantity += clipAmmo;
		ammoTaken = Add_Ammo(other, weapIdx, quantity, qfalse);

		if ( ammoTaken )
		{
			if ( BG_WeaponIsClipOnly(weapIdx) )
			{
				SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_PICKUP_CLIPONLY_AMMO\x14%s\"", 102, weapDef->szDisplayName));
			}
			else
			{
				SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_PICKUP_AMMO\x14%s\"", 102, weapDef->szDisplayName));
			}
		}

		if ( ammoTaken != quantity )
		{
			ent->count = ent->count - ammoTaken;

			if ( ent->count <= 0 )
			{
				ent->item.count2 += ent->count;
				ent->count = -1;

				if ( ent->item.count2 <= 0 )
				{
					ent->item.count2 = -1;
				}
			}

			if ( (ent->count > 0 || ent->item.count2 > 0) && g_weaponAmmoPools->current.enabled )
			{
				return qfalse;
			}
		}
	}
	else
	{
		if ( clipAmmo >= 0 )
		{
			if ( clipAmmo > BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx)) )
			{
				quantity += clipAmmo - BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx));
				clipAmmo = BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx));
			}

			other->client->ps.ammoclip[BG_ClipForWeapon(weapIdx)] = clipAmmo;
		}

		Add_Ammo(other, weapIdx, quantity, clipAmmo == -1);
	}

	if ( droppedEnt )
	{
		Scr_AddEntity(droppedEnt);
	}
	else
	{
		Scr_AddUndefined();
	}

	Scr_AddEntity(other);
	Scr_Notify(ent, scr_const.trigger, 2);

	if ( weapDef->offhandClass )
	{
		SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"%i\"", 73, 4));
	}
	else
	{
		SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"%i\"", 73, 1));
	}

	return qtrue;
}

qboolean Pickup_Health( gentity_t *ent, gentity_t *other )
{
	int max;
	int quantity = 0;
	int oldHealth;
	gitem_t *item;

	item = &bg_itemlist[ent->item.index];

	// small and mega healths will go over the max
	if ( item->quantity != 5 && item->quantity != 100 )
	{
		max = other->client->ps.stats[STAT_MAX_HEALTH];
	}
	else
	{
		max = other->client->ps.stats[STAT_MAX_HEALTH] * 2;
	}

	if ( ent->count )
	{
		quantity = ent->count;
	}
	else
	{
		quantity = item->quantity;
	}

	oldHealth = other->health;
	other->health += (int)((float)quantity * other->client->ps.stats[STAT_MAX_HEALTH] * 0.0099999998f);

	if ( other->health > max )
	{
		other->health = max;
	}
	else
	{
		int current;
		int old;

		current = 100 * other->health / (float)other->client->ps.stats[STAT_MAX_HEALTH];

		if ( current < 1 )
		{
			current = 1;
		}
		else if ( current > 100 )
		{
			current = 100;
		}

		old = 100 * oldHealth / (float)other->client->ps.stats[STAT_MAX_HEALTH];

		if ( old < 1 )
		{
			old = 1;
		}

		old = quantity + old;

		if ( old > 100 )
		{
			old = 100;
		}

		if ( current != old )
		{
			other->health = old * other->client->ps.stats[STAT_MAX_HEALTH] / 100;
		}
	}

	other->client->ps.stats[STAT_HEALTH] = other->health;

	SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_PICKUP_HEALTH\x15%i\"", 102, quantity));
	SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"%i\"", 73, 0));

	Scr_AddEntity(other);
	Scr_Notify(ent, scr_const.trigger, 1);

	return qtrue;
}

/*
==============
Touch_Item_Auto
	if other->client->pers.autoActivate == PICKUP_ACTIVATE	(0), he will pick up items only when using +activate
	if other->client->pers.autoActivate == PICKUP_TOUCH		(1), he will pickup items when touched
	if other->client->pers.autoActivate == PICKUP_FORCE		(2), he will pickup the next item when touched (and reset to PICKUP_ACTIVATE when done)
==============
*/
void Touch_Item_Auto( gentity_t *ent, gentity_t *other, qboolean bTouched )
{
	ent->active = qtrue;
	Touch_Item(ent, other, bTouched);
}

/*
===============
Touch_Item
===============
*/
void Touch_Item( gentity_t *ent, gentity_t *other, qboolean touched )
{
#ifdef DEDICATED
	int respawn;
	int makenoise = EV_ITEM_PICKUP;
	char cleanname[64];
	gitem_t *item;

	// only activated items can be picked up
	if ( !ent->active )
	{
		return;
	}
	else
	{
		// need to set active to false if player is maxed out
		ent->active = qfalse;
	}

	if ( !other->client )
	{
		return;
	}

	if ( other->health < 1 )
	{
		return;     // dead people can't pickup
	}

	if ( level.clientIsSpawning )
	{
		return;
	}

	item = &bg_itemlist[ent->item.index];

	// the same pickup rules are used for client side and server side
	if ( !BG_CanItemBeGrabbed(&ent->s, &other->client->ps, touched) )
	{
		if ( !touched )
		{
			if ( ent->s.clientNum == other->s.number )
			{
				return;
			}

			switch ( item->giType )
			{
			case IT_WEAPON:
				if ( Com_BitCheck(other->client->ps.weapons, item->giTag) )
				{
					SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_PICKUP_CANTCARRYMOREAMMO\x14%s\"", 102, BG_GetWeaponDef(item->giTag)->szDisplayName));
				}
				else if ( (unsigned int)(BG_GetWeaponDef(item->giTag)->weapSlot - 1) <= 1 )
				{
					SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_CANT_GET_PRIMARY_WEAP_MESSAGE\"", 102));
				}
				break;
			}
		}

		return;
	}

	I_strncpyz(cleanname, other->client->sess.cs.name, sizeof(cleanname));
	I_CleanStr(cleanname);

	if ( item->giType == IT_WEAPON )
	{
		G_LogPrintf("Weapon;%d;%d;%s;%s\n", SV_GetGuid(other->s.number), other->s.number, cleanname, BG_GetWeaponDef(item->giTag)->szInternalName);
	}
	else
	{
		G_LogPrintf("Item;%d;%d;%s;%s\n", SV_GetGuid(other->s.number), other->s.number, cleanname, item->classname);
	}

	// call the item-specific pickup function
	switch ( item->giType )
	{
	case IT_WEAPON:
		respawn = Pickup_Weapon( ent, other, &makenoise, touched );
		break;
	case IT_AMMO:
		respawn = Pickup_Ammo( ent, other );
		break;
	case IT_HEALTH:
		respawn = Pickup_Health( ent, other );
		break;
	default:
		return;
	}

	if ( !respawn )
	{
		return;
	}

	// play sounds
	if ( other->client->sess.predictItemPickup )
	{
		G_AddPredictableEvent(other, makenoise, ent->s.index);
	}
	else
	{
		G_AddEvent(other, makenoise, ent->s.index);
	}

	G_FreeEntity(ent);
#else
	int respawn;
	int makenoise = EV_ITEM_PICKUP;
	char cleanname[64];
	gitem_t *item;

	// only activated items can be picked up
	if ( !ent->active )
	{
		return;
	}
	else
	{
		// need to set active to false if player is maxed out
		ent->active = qfalse;
	}

	if ( !other->client )
	{
		return;
	}

	if ( other->health < 1 )
	{
		return;     // dead people can't pickup
	}

	if ( level.clientIsSpawning )
	{
		return;
	}

	item = &bg_itemlist[ent->item.index];

	// the same pickup rules are used for client side and server side
	if ( !BG_CanItemBeGrabbed(&ent->s, &other->client->ps, touched) )
	{
		if ( !touched )
		{
			if ( ent->s.clientNum == other->s.number )
			{
				return;
			}

			switch ( item->giType )
			{
			case IT_WEAPON:
				if ( Com_BitCheck(other->client->ps.weapons, item->giTag) )
				{
					SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_PICKUP_CANTCARRYMOREAMMO\x14%s\"", 102, BG_GetWeaponDef(item->giTag)->szDisplayName));
				}
				else if ( BG_GetWeaponDef(item->giTag)->weapSlot > 0 && BG_GetWeaponDef(item->giTag)->weapSlot <= 2 )
				{
					SV_GameSendServerCommand(other - g_entities, SV_CMD_CAN_IGNORE, va("%c \"GAME_CANT_GET_PRIMARY_WEAP_MESSAGE\"", 102));
				}
				break;
			}
		}

		return;
	}

	I_strncpyz(cleanname, other->client->sess.cs.name, sizeof(cleanname));
	I_CleanStr(cleanname);

	if ( item->giType == IT_WEAPON )
	{
		G_LogPrintf("Weapon;%d;%d;%s;%s\n", SV_GetGuid(other->s.number), other->s.number, cleanname, BG_GetWeaponDef(item->giTag)->szInternalName);
	}
	else
	{
		G_LogPrintf("Item;%d;%d;%s;%s\n", SV_GetGuid(other->s.number), other->s.number, cleanname, item->classname);
	}

	// call the item-specific pickup function
	switch ( item->giType )
	{
	case IT_WEAPON:
		respawn = Pickup_Weapon( ent, other, &makenoise, touched );
		break;
	case IT_AMMO:
		respawn = Pickup_Ammo( ent, other );
		break;
	case IT_HEALTH:
		respawn = Pickup_Health( ent, other );
		break;
	default:
		return;
	}

	if ( !respawn )
	{
		return;
	}

	// play sounds
	if ( other->client->sess.predictItemPickup )
	{
		G_AddPredictableEvent(other, makenoise, ent->s.index);
	}
	else
	{
		G_AddEvent(other, makenoise, ent->s.index);
	}

	G_FreeEntity(ent);
#endif
}

int GetFreeDropCueIdx()
{
	int i;
	int j;
	int iBest;
	float fDistSqrd;
	float fClientDistSqrd;
	float fBestDistSqrd;
	gentity_t *ent;
	gclient_t *client;
	int maxDroppedWeapon;

	iBest = 0;
	fBestDistSqrd = -1.0f;
	maxDroppedWeapon = g_maxDroppedWeapons->current.integer;

	for ( i = 0; i < maxDroppedWeapon; i++ )
	{
		ent = level.droppedWeaponCue[i];

		if ( !ent )
		{
			return i;
		}

		fDistSqrd = 9.9999803e11f;

		for ( j = 0; j < level.maxclients; j++ )
		{
			client = &level.clients[j];

			if ( client->sess.connected != CON_CONNECTED )
			{
				continue;
			}

			if ( client->sess.sessionState != SESS_STATE_PLAYING )
			{
				continue;
			}

			fClientDistSqrd = Vec3DistanceSq(g_entities[j].r.currentOrigin, ent->r.currentOrigin);

			if ( fClientDistSqrd < fDistSqrd )
			{
				fDistSqrd = fClientDistSqrd;
			}
		}

		if ( fDistSqrd > fBestDistSqrd )
		{
			fBestDistSqrd = fDistSqrd;
			iBest = i;
		}
	}

	ent = level.droppedWeaponCue[iBest];
	G_FreeEntity(ent);
	level.droppedWeaponCue[iBest] = NULL;

	return iBest;
}

void DroppedItemClearOwner( gentity_t *pSelf )
{
	pSelf->s.clientNum = ENTITYNUM_WORLD;
}

void G_GetItemClassname( const gitem_t *item, unsigned short *out )
#ifdef DEDICATED
{
	int index;
	WeaponDef *weapDef;
	char classname[MAX_OSPATH];

	index = item - bg_itemlist;

	if ( index <= BG_GetNumWeapons() )
	{
		weapDef = BG_GetWeaponDef(index);
		Com_sprintf(classname, sizeof(classname), "weapon_%s", weapDef->szInternalName);
		G_SetConstString(out, classname);
	}
	else
	{
		G_SetConstString(out, item->classname);
	}
}
#else
{
	int index;
	WeaponDef *weapDef;
	char classname[MAX_OSPATH];

	index = item - bg_itemlist;

	if ( index <= BG_GetNumWeapons() )
	{
		weapDef = BG_GetWeaponDef(index);
		Com_sprintf(classname, sizeof(classname), "weapon_%s", weapDef->szInternalName);
		G_SetConstString(out, classname);
	}
	else
	{
		G_SetConstString(out, item->classname);
	}
}

inline int G_ItemClipMask( gentity_t *ent )
{
	int mask;

	if ( ent->clipmask )
		mask = ent->clipmask;
	else
		mask = CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_MISSILECLIP | CONTENTS_ITEMCLIP;

	return mask;
}
#endif

gentity_t* LaunchItem( const gitem_t *item, vec3_t origin, vec3_t angles, int ownerNum )
{
	int itemIndex;
	gentity_t *dropped;

	itemIndex = item - bg_itemlist;
	RegisterItem(itemIndex, qtrue);

	dropped = G_Spawn();

	level.droppedWeaponCue[GetFreeDropCueIdx()] = dropped;

	dropped->s.eType = ET_ITEM;
	dropped->s.index = itemIndex;

	G_GetItemClassname(item, &dropped->classname);
	dropped->item.index = itemIndex;

	if ( item->giType == IT_WEAPON )
	{
		VectorSet( dropped->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS );            //----(SA)	so items sit on the ground
		VectorSet( dropped->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS );  //----(SA)	so items sit on the ground
	}
	else
	{
		VectorSet( dropped->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, 0 );            //----(SA)	so items sit on the ground
		VectorSet( dropped->r.maxs, ITEM_RADIUS, ITEM_RADIUS, 2 * ITEM_RADIUS );  //----(SA)	so items sit on the ground
	}

	dropped->r.contents = CONTENTS_LAVA | CONTENTS_UNKNOWNCLIP | CONTENTS_TELEPORTER |
	                      CONTENTS_JUMPPAD | CONTENTS_CLUSTERPORTAL | CONTENTS_DONOTENTER_LARGE |
	                      CONTENTS_TRIGGER; // NERVE - SMF - fix for items falling through grates

	if ( item->giType != IT_AMMO )
	{
		dropped->r.contents |= CONTENTS_DONOTENTER;
	}

	dropped->s.clientNum = ownerNum;

	G_SetModel(dropped, item->world_model[0]);
	G_DObjUpdate(dropped);

	dropped->handler = ENT_HANDLER_DROPPED_ITEM;

	G_SetOrigin(dropped, origin);

	dropped->s.pos.trType = TR_GRAVITY;
	dropped->s.pos.trTime = level.time;

	VectorCopy(angles, dropped->s.pos.trDelta);

	dropped->nextthink = level.time + 1000;
	dropped->flags = FL_DROPPED_ITEM;

	SV_LinkEntity(dropped);

	return dropped;
}

gentity_t* Drop_Item( gentity_t *ent, const gitem_t *item, float angle, qboolean novelocity )
{
	vec3_t velocity;
	vec3_t angles;
	vec3_t vPos;

	VectorCopy(ent->r.currentAngles, angles);
	angles[YAW] += angle;
	angles[PITCH] = 0;  // always forward
	angles[ROLL] = 0;

	if ( novelocity )
	{
		VectorClear( velocity );
	}
	else
	{
		AngleVectors( angles, velocity, NULL, NULL );
		VectorScale( velocity, g_dropForwardSpeed->current.value, velocity );
		velocity[2] += g_dropUpSpeedBase->current.value + crandom() * g_dropUpSpeedRand->current.value;
	}

	VectorCopy( ent->r.currentOrigin, vPos );
	vPos[2] += ( ent->r.maxs[2] - ent->r.mins[2] ) * 0.5f;

	return LaunchItem( item, vPos, velocity, ent->s.number );
}

gentity_t *Drop_Weapon( gentity_t *pEnt, int iWeaponIndex, unsigned int tag )
{
	int iDropAmmo;
	int iDropClip;
	int iAmmoIndex;
	int iClipIndex;
	gentity_t *pDrop;
	gitem_t *weapItem;
	int clipSize;
	int iMax;
	int iMin;
	vec3_t velocity;
	float tagMat[4][3];
	vec3_t vAngles;
	vec3_t vCenter;
	trace_t trace;

	weapItem = &bg_itemlist[iWeaponIndex];

	if ( pEnt->client && !Com_BitCheck(pEnt->client->ps.weapons, iWeaponIndex) )
	{
		BG_TakePlayerWeapon(&pEnt->client->ps, iWeaponIndex);
		return NULL;
	}

	iAmmoIndex = BG_AmmoForWeapon(iWeaponIndex);
	iClipIndex = BG_ClipForWeapon(iWeaponIndex);

	if ( BG_GetWeaponDef(iWeaponIndex)->bClipOnly && !pEnt->client->ps.ammoclip[iClipIndex] )
	{
		BG_TakePlayerWeapon(&pEnt->client->ps, iWeaponIndex);
		return NULL;
	}

	pDrop = Drop_Item(pEnt, weapItem, 0, qfalse);

	if ( pEnt->client )
	{
		iDropAmmo = pEnt->client->ps.ammo[iAmmoIndex];
		pEnt->client->ps.ammo[iAmmoIndex] = 0;

		iDropClip = pEnt->client->ps.ammoclip[iClipIndex];
		pEnt->client->ps.ammoclip[iClipIndex] = 0;

		BG_TakePlayerWeapon(&pEnt->client->ps, iWeaponIndex);
	}
	else
	{
		iMax = BG_GetWeaponDef(iWeaponIndex)->iDropAmmoMax;
		iMin = BG_GetWeaponDef(iWeaponIndex)->iDropAmmoMin;

		if ( iMax < iMin )
		{
			iMax = iMin;
			iMin = BG_GetWeaponDef(iWeaponIndex)->iDropAmmoMax;
		}

		if ( !iMax && !iMin )
		{
#ifdef DEDICATED
			iDropAmmo = I_fround(((randomf() + 1.0f) * 0.5f) * (BG_GetAmmoClipSize(iClipIndex) - 1)) + 1;
#else
			iDropAmmo = I_fround((randomf() + 1.0f) * (BG_GetAmmoClipSize(iClipIndex) - 1) * 0.5f) + 1;
#endif
			iDropClip = I_fround((randomf() * 0.5f + 0.25f) * iDropAmmo);
			iDropAmmo -= iDropClip;
		}
		else
		{
			if ( iMax < 0 )
			{
				iDropAmmo = 0;
				iDropClip = 0;
			}
			else
			{
				iDropAmmo = ( iMax != iMin ) ? rand() % (iMax - iMin) + iMin : iMin;

				if ( iDropAmmo <= 0 )
				{
					iDropAmmo = 0;
					iDropClip = 0;
				}
				else
				{
					clipSize = BG_GetAmmoClipSize(iClipIndex);

					iDropClip = clipSize ? rand() % clipSize : 0;

					if ( iDropClip >= iDropAmmo )
					{
						iDropClip = iDropAmmo;
						iDropAmmo = 0;
					}
					else
					{
						iDropAmmo -= iDropClip;
					}
				}
			}
		}
	}

	pDrop->count = iDropAmmo;
	pDrop->item.count2 = iDropClip;

	if ( !pDrop->count )
	{
		pDrop->count = -1;
	}

	if ( !pDrop->item.count2 )
	{
		pDrop->item.count2 = -1;
	}

	if ( !iDropAmmo && !iDropClip )
	{
		pDrop->r.contents &= ~CONTENTS_DONOTENTER;
	}

	if ( tag )
	{
		if ( G_DObjGetWorldTagMatrix(pEnt, tag, tagMat) )
		{
			Vec3Avg(pEnt->r.mins, pEnt->r.maxs, vCenter);
			VectorAdd(vCenter, pEnt->r.currentOrigin, vCenter);

			G_TraceCapsule(&trace, vCenter, pDrop->r.mins, pDrop->r.maxs, tagMat[3], pEnt->s.number, G_ItemClipMask(pDrop));

#ifdef DEDICATED
			Vec3Lerp(vCenter, tagMat[3], trace.fraction, pDrop->s.pos.trBase);
#else
			pDrop->s.pos.trBase[0] = (tagMat[3][0] - vCenter[0]) * trace.fraction + vCenter[0];
			pDrop->s.pos.trBase[1] = (tagMat[3][1] - vCenter[1]) * trace.fraction + vCenter[1];
			pDrop->s.pos.trBase[2] = (tagMat[3][2] - vCenter[2]) * trace.fraction + vCenter[2];
#endif
			VectorCopy(pDrop->s.pos.trBase, pDrop->r.currentOrigin);

			pDrop->s.pos.trTime = level.time;

			AxisToAngles(tagMat, vAngles);
		}
		else
		{
			VectorCopy(pEnt->r.currentAngles, vAngles);
		}

		vAngles[2] += 90.0f;
		G_SetAngle(pDrop, pEnt->r.currentAngles);

		VectorSet(velocity, crandom() * 50.0f, crandom() * 40.0f, crandom() * 60.0f);

		pDrop->s.apos.trType = TR_LINEAR;
		pDrop->s.apos.trTime = level.time;

		VectorCopy(velocity, pDrop->s.apos.trDelta);
	}

	return pDrop;
}

#define ANGLE_VECTORS_INLINE(a_angles, a_forward, a_right, a_up) \
	{ \
			const float * angles_AV = (a_angles); \
			float * forward_AV = (a_forward); \
			float * right_AV = (a_right); \
			float * up_AV = (a_up); \
		float angle_AV; \
		float sr_AV, sp_AV, sy_AV, cr_AV, cp_AV, cy_AV; \
		angle_AV = angles_AV[YAW] * (float)( M_PI * 2 / 360 ); \
		FastSinCos( angle_AV, &sy_AV, &cy_AV ); \
		angle_AV = angles_AV[PITCH] * (float)( M_PI * 2 / 360 ); \
		FastSinCos( angle_AV, &sp_AV, &cp_AV ); \
		if ( forward_AV ) \
		{ \
			forward_AV[0] = cp_AV * cy_AV; \
			forward_AV[1] = cp_AV * sy_AV; \
			forward_AV[2] = -sp_AV; \
		} \
		if ( right_AV || up_AV ) \
		{ \
			angle_AV = angles_AV[ROLL] * (float)( M_PI * 2 / 360 ); \
			FastSinCos( angle_AV, &sr_AV, &cr_AV ); \
			if ( right_AV ) \
			{ \
				right_AV[0] = -1 * sr_AV * sp_AV * cy_AV + -1 * cr_AV * -sy_AV; \
				right_AV[1] = -1 * sr_AV * sp_AV * sy_AV + -1 * cr_AV * cy_AV; \
				right_AV[2] = -1 * sr_AV * cp_AV; \
			} \
			if ( up_AV ) \
			{ \
				up_AV[0] = cr_AV * sp_AV * cy_AV + -sr_AV * -sy_AV; \
				up_AV[1] = cr_AV * sp_AV * sy_AV + -sr_AV * cy_AV; \
				up_AV[2] = cr_AV * cp_AV; \
			} \
		} \
	}

/*
================
FinishSpawningItem

Traces down to find where an item should rest, instead of letting them
free fall from their spawn points
================
*/
void FinishSpawningItem( gentity_t *ent )
{
	trace_t tr;
	vec3_t dest;
	vec3_t mins;
	vec3_t maxs;
	gitem_t *item;
	vec3_t start;
	vec3_t endpos;
	int clipMask;
	vec3_t vAngles;
	vec3_t vAxis[3];

	ent->handler = ENT_HANDLER_ITEM;

	if ( ent->spawnflags & 1 )  // suspended
	{
		G_SetOrigin(ent, ent->r.currentOrigin);
	}
	else
	{
		item = &bg_itemlist[ent->item.index];

		if ( item->giType == IT_WEAPON )
		{
			VectorSet(mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS);
			VectorSet(maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS);
		}
		else
		{
			// Rafael
			// had to modify this so that items would spawn in shelves
			VectorSet(mins, -ITEM_RADIUS, -ITEM_RADIUS, 0);
			VectorSet(maxs, ITEM_RADIUS, ITEM_RADIUS, 2 * ITEM_RADIUS);
		}

		clipMask = G_ItemClipMask(ent);

		VectorCopy(ent->r.currentOrigin, start);
		VectorSet(dest, ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2] - 4096);

		G_TraceCapsule(&tr, start, mins, maxs, dest, ent->s.number, clipMask);

		if ( tr.startsolid )
		{
			VectorCopy(ent->r.currentOrigin, start);
			start[2] -= 15;
			VectorSet(dest, ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2] - 4096);

			G_TraceCapsule(&tr, start, mins, maxs, dest, ent->s.number, clipMask);
		}

		if ( tr.startsolid )
		{
			Com_Printf("FinishSpawningItem: %s startsolid at %s\n", SL_ConvertToString(ent->classname), vtos(ent->r.currentOrigin));
			G_FreeEntity(ent);
			return;
		}

		ent->s.groundEntityNum = tr.entityNum;
		Vec3Lerp(start, dest, tr.fraction, endpos);

		G_SetOrigin(ent, endpos);

		if ( tr.fraction < 1.0f )
		{
			VectorCopy(tr.normal, vAxis[2]);
#ifdef DEDICATED
			AngleVectors(ent->r.currentAngles, vAxis[0], NULL, NULL);
#else
			ANGLE_VECTORS_INLINE(ent->r.currentAngles, vAxis[0], NULL, NULL);
#endif

			Vec3Cross(vAxis[2], vAxis[0], vAxis[1]);
			Vec3Cross(vAxis[1], vAxis[2], vAxis[0]);

			AxisToAngles(vAxis, vAngles);

			if ( bg_itemlist[ent->s.index].giType == IT_WEAPON )
			{
				vAngles[2] += 90;
			}

			//----(SA) moved this up so it happens for suspended items too (and made it a function)
			G_SetAngle(ent, vAngles);
		}
	}

	SV_LinkEntity( ent );
}

/*
==================
ClearRegisteredItems
==================
*/
void ClearRegisteredItems()
{
	memset(itemRegistered, 0, sizeof(itemRegistered));
	itemRegistered[0] = qtrue;
}

void SaveRegisteredWeapons()
{
	char string[BIG_INFO_STRING];
	int weapIndex;
	WeaponDef *weapDef;

	level.registerWeapons = 0;

	string[0] = 0;
	weapDef = NULL;

	for ( weapIndex = 1; weapIndex <= BG_GetNumWeapons(); weapIndex++ )
	{
		if ( weapDef )
		{
			I_strncat(string, sizeof(string), " ");
		}

		weapDef = BG_GetWeaponDef(weapIndex);
		I_strncat(string, sizeof(string), weapDef->szInternalName);
	}

	SV_SetConfigstring(CS_WEAPONS, string);
}

void SaveRegisteredItems()
{
	char string[257];
	int i;
	int n;
	int digit;
	int bits;

	level.bRegisterItems = 0;

	n = 0;
	digit = 0;
	bits = 0;

	for ( i = 0; i < bg_numItems; i++ )
	{
		if ( itemRegistered[i] )
		{
			digit += 1 << bits;
		}

		bits++;

		if ( bits == 4 )
		{
			string[n++] = ( digit < 10 ? '0' : 'W' ) + digit;

			digit = 0;
			bits = 0;
		}
	}

	if ( bits )
	{
		string[n++] = ( digit < 10 ? '0' : 'W' ) + digit;
	}

	string[n] = 0;
	SV_SetConfigstring(CS_ITEMS, string);
}

void RegisterItem( int iItemIndex, qboolean bUpdateCS )
{
	const char *itemName;

	if ( itemRegistered[iItemIndex] )
	{
		return;
	}

	if ( !level.initializing )
	{
		itemName = bg_itemlist[iItemIndex].pickup_name;

		if ( !itemName || !itemName[0] )
		{
			itemName = "<<unknown>>";
		}

		Scr_Error(va("game tried to register the item '%s' after initialization finished\n", itemName));
	}

	itemRegistered[iItemIndex] = qtrue;

	if ( bg_itemlist[iItemIndex].world_model[0] )
	{
		G_ModelIndex(bg_itemlist[iItemIndex].world_model[0]);
	}

	if ( bg_itemlist[iItemIndex].world_model[1] )
	{
		G_ModelIndex(bg_itemlist[iItemIndex].world_model[1]);
	}

	if ( bUpdateCS )
	{
		level.bRegisterItems = qtrue;
	}
}

int G_RegisterWeapon( int weapIndex )
{
	int modelindex;
	WeaponDef *weapDef;

	assert(!itemRegistered[weapIndex]);
	itemRegistered[weapIndex] = qtrue;

	level.bRegisterItems = qtrue;
	level.registerWeapons = qtrue;

	weapDef = BG_GetWeaponDef(weapIndex);

	if ( weapDef->szUseHintString[0] && !G_GetHintStringIndex(&weapDef->iUseHintStringIndex, weapDef->szUseHintString) )
	{
		Com_Error(ERR_DROP, "\x15" "Too many different hintstring values on weapons. Max allowed is %i different strings", MAX_HINTSTRINGS);
	}

	if ( weapDef->dropHintString[0] && !G_GetHintStringIndex(&weapDef->dropHintStringIndex, weapDef->dropHintString) )
	{
		Com_Error(ERR_DROP, "\x15" "Too many different hintstring values on weapons. Max allowed is %i different strings", MAX_HINTSTRINGS);
	}

	modelindex = G_ModelIndex(weapDef->szWorldModel);

	if ( modelindex && G_XModelBad(modelindex) )
	{
		G_OverrideModel(modelindex, "xmodel/defaultweapon");
	}

	return G_ModelIndex(weapDef->szProjectileModel);
}

int IsItemRegistered( int iItemIndex )
{
	assert((iItemIndex >= 0) && (iItemIndex < MAX_WEAPONS));
	return itemRegistered[iItemIndex];
}

/*
============
G_SpawnItem

Sets the clipping size and plants the object on the floor.

Items can't be immediately dropped to floor, because they might
be on an entity that hasn't spawned yet.
============
*/
void G_SpawnItem( gentity_t *ent, const gitem_t *item )
{
	RegisterItem(item - bg_itemlist, qfalse);

	ent->item.index = item - bg_itemlist;
	G_SetModel(ent, item->world_model[0]);

	if ( item->giType == IT_WEAPON )
	{
		VectorSet(ent->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS);
		VectorSet(ent->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS);
	}
	else
	{
		VectorSet(ent->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, 0);
		VectorSet(ent->r.maxs, ITEM_RADIUS, ITEM_RADIUS, 2 * ITEM_RADIUS);
	}

	ent->r.contents = CONTENTS_LAVA | CONTENTS_UNKNOWNCLIP | CONTENTS_TELEPORTER | CONTENTS_JUMPPAD | CONTENTS_CLUSTERPORTAL | CONTENTS_DONOTENTER_LARGE | CONTENTS_TRIGGER;

	if ( item->giType != IT_AMMO )
	{
		ent->r.contents |= CONTENTS_DONOTENTER;
	}

	ent->s.eType = ET_ITEM;
	ent->s.index = ent->item.index;

	G_DObjUpdate(ent);

	ent->s.clientNum = ENTITYNUM_WORLD;
	ent->flags |= FL_SUPPORTS_LINKTO;

	if ( level.spawnVar.spawnVarsValid )
	{
		G_SetAngle(ent, ent->r.currentAngles);
		// some movers spawn on the second frame, so delay item
		// spawns until the third frame so they can ride trains
		ent->nextthink = level.time + FRAMETIME;
		ent->handler = ENT_HANDLER_ITEM_INIT;
		return;
	}

	ent->handler = ENT_HANDLER_ITEM;

	if ( !(ent->spawnflags & 1) )
	{
		ent->s.groundEntityNum = ENTITYNUM_NONE;

		if ( item->giType == IT_WEAPON )
		{
			ent->r.currentAngles[2] = ent->r.currentAngles[2] + 90;
		}
	}

	G_SetAngle(ent, ent->r.currentAngles);
	G_SetOrigin(ent, ent->r.currentOrigin);

	SV_LinkEntity(ent);
}

void G_BounceCorpse( gentity_t *ent, corpseInfo_t *corpseInfo, trace_t *trace, vec3_t endpos )
{
	vec3_t vAxis[3];
	vec3_t vAngles;

	VectorClear(ent->s.pos.trDelta);

	if ( trace->allsolid || trace->normal[2] > 0 )
	{
		corpseInfo->falling = qfalse;

		ent->s.pos.trType = TR_INTERPOLATE;
		VectorCopy(endpos, ent->s.pos.trBase);

		ent->s.pos.trTime = 0;
		ent->s.pos.trDuration = 0;

		VectorClear(ent->s.pos.trDelta);
		ent->s.groundEntityNum = trace->entityNum;

		if ( !trace->allsolid )
		{
			VectorCopy(trace->normal, vAxis[2]);
			AngleVectors(ent->r.currentAngles, vAxis[0], NULL, NULL);
			Vec3Cross(vAxis[2], vAxis[0], vAxis[1]);
			Vec3Cross(vAxis[1], vAxis[2], vAxis[0]);
			AxisToAngles(vAxis, vAngles);
			G_SetAngle(ent, vAngles);
		}
		else
		{
			G_SetAngle(ent, ent->r.currentAngles);
		}

		SV_LinkEntity(ent);
	}
	else
	{
		VectorAdd(ent->r.currentOrigin, trace->normal, ent->r.currentOrigin);
		VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
		ent->s.pos.trTime = level.time;
	}
}

void G_OrientItemToGround( gentity_t *ent, trace_t *trace )
{
	vec3_t vAxis[3];
	vec3_t vAngles;

	VectorCopy(trace->normal, vAxis[2]);
	AngleVectors(ent->r.currentAngles, vAxis[0], NULL, NULL);

	Vec3Cross(vAxis[2], vAxis[0], vAxis[1]);
	Vec3Cross(vAxis[1], vAxis[2], vAxis[0]);

	AxisToAngles(vAxis, vAngles);

	if ( bg_itemlist[ent->s.index].giType == IT_WEAPON )
	{
		vAngles[2] += 90.0f;
	}

	G_SetAngle(ent, vAngles);
}

void G_GetAnimDeltaForCorpse( gentity_t *ent, corpseInfo_t *ci, vec3_t originChange )
{
	vec3_t rot;

	XAnimCalcDelta(ci->tree, 0, rot, originChange, true);
}

void G_RunCorpseMove( gentity_t *ent )
{
#define DROP_CHECK_TRACE_START_HEIGHT 64
	vec3_t origin;
	trace_t trace;
	int contents;
	int mask;
	vec3_t endpos;
	vec3_t start;
	int corpseIndex;
	corpseInfo_t *corpseInfo;
	vec3_t deltaChange;
	vec3_t forward;
	vec3_t right;
	vec3_t left;
	bool haveDelta;

	assert(ent->s.eType == ET_PLAYER_CORPSE);

	corpseIndex = G_GetPlayerCorpseIndex(ent);
	corpseInfo = &g_scr_data.playerCorpseInfo[corpseIndex];

	G_GetAnimDeltaForCorpse(ent, corpseInfo, deltaChange);
	haveDelta = !corpseInfo->falling && Vec3LengthSq(deltaChange) > 1.0f;

	if ( !corpseInfo->falling && !haveDelta )
	{
		return;
	}

	// get current position
	BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);

	if ( haveDelta )
	{
		AngleVectors(ent->r.currentAngles, forward, right, NULL);
		VectorScale(right, -1.0, left);

		Vec3Normalize(forward);
		Vec3Normalize(left);

		VectorMA(origin, deltaChange[0], forward, origin);
		VectorMA(origin, deltaChange[1], left, origin);
	}

	// trace a line from the previous position to the current position
	assert(ent->clipmask);
	mask = ent->clipmask;
	assert(!( ent->r.contents & mask ));
	G_TraceCapsule(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, ent->r.ownerNum, mask);

	Vec3Lerp(ent->r.currentOrigin, origin, trace.fraction, endpos);
	VectorCopy(endpos, ent->r.currentOrigin);

	if ( trace.startsolid )
	{
		trace.fraction = 0;
	}

	SV_LinkEntity(ent); // FIXME: avoid this for stationary?

	// check think function
	G_RunThink(ent);

	if ( !ent->r.inuse )
	{
		return;
	}

	if ( trace.fraction == 1 )
	{
		if ( corpseInfo->falling || !haveDelta )
		{
			return;
		}

		ent->s.pos.trType = TR_INTERPOLATE;
		VectorCopy(endpos, ent->s.pos.trBase);

		ent->s.pos.trTime = 0;
		ent->s.pos.trDuration = 0;

		VectorClear(ent->s.pos.trDelta);
		origin[2] -= 1.0f;

		if ( G_TraceCapsuleComplete(ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, ent->r.ownerNum, mask) )
		{
			corpseInfo->falling = qtrue;
			ent->s.pos.trType = TR_GRAVITY;

			VectorCopy(endpos, ent->s.pos.trBase);
			VectorClear(ent->s.pos.trDelta);

			VectorMA(ent->s.pos.trDelta, deltaChange[0], forward, ent->s.pos.trDelta);
			VectorMA(ent->s.pos.trDelta, deltaChange[1], left, ent->s.pos.trDelta);

			ent->s.pos.trTime = level.time;
			ent->s.pos.trDuration = 0;
		}

		return;
	}

	// if it is in a nodrop volume, remove it
	contents = SV_PointContents(ent->r.currentOrigin, -1, (int)CONTENTS_NODROP);

	if ( contents )
	{
		G_FreeEntity(ent);
		return;
	}

	if ( !corpseInfo->falling )
	{
		return;
	}

	if ( trace.allsolid )
	{
		VectorCopy(ent->r.currentOrigin, start);
		start[2] += DROP_CHECK_TRACE_START_HEIGHT;

		G_TraceCapsule(&trace, start, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, ent->r.ownerNum, mask & ~( CONTENTS_PLAYERCLIP ));

		if ( !trace.allsolid )
		{
			Vec3Lerp(start, ent->r.currentOrigin, trace.fraction, endpos);
			VectorCopy(endpos, ent->r.currentOrigin);
		}
	}

	G_BounceCorpse(ent, corpseInfo, &trace, endpos);
}

void G_RunCorpseAnimate( gentity_t *ent )
{
	DObj *obj;
	int corpseIndex;
	corpseInfo_t *corpseInfo;

	corpseIndex = G_GetPlayerCorpseIndex(ent);
	assert(corpseIndex >= 0);
	assert(corpseIndex < MAX_CLIENT_CORPSES);

	corpseInfo = &g_scr_data.playerCorpseInfo[corpseIndex];

	BG_UpdatePlayerDObj(Com_GetServerDObj(ent->s.number), &ent->s, &corpseInfo->ci, qfalse);
	obj = Com_GetServerDObj(ent->s.number);

	if ( !obj )
	{
		return;
	}

	BG_PlayerAnimation(obj, &ent->s, &corpseInfo->ci);
}

void G_RunCorpse( gentity_t *ent )
{
	G_RunCorpseMove(ent);
	G_RunCorpseAnimate(ent);
	G_RunThink(ent);
}

void G_RunItem( gentity_t *ent )
{
	vec3_t origin;
	trace_t trace;
	int contents;
	int mask;
	vec3_t endpos;
	float scale;

	// if groundentity has been set to -1, it may have been pushed off an edge
	if ( ent->s.groundEntityNum == ENTITYNUM_NONE || level.gentities[ent->s.groundEntityNum].s.pos.trType != TR_STATIONARY )
	{
		if ( ent->s.pos.trType != TR_GRAVITY && !(ent->spawnflags & 1) )
		{
			ent->s.pos.trType = TR_GRAVITY;
			ent->s.pos.trTime = level.time;

			VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
			VectorClear(ent->s.pos.trDelta);
		}
	}

	if ( ent->s.pos.trType == TR_STATIONARY || ent->s.pos.trType == TR_GRAVITY_PAUSED || ent->tagInfo ) //----(SA)
	{
		// check think function
		G_RunThink( ent );
		return;
	}

	// get current position
	BG_EvaluateTrajectory(&ent->s.pos, level.time + 50, origin);
	// trace a line from the previous position to the current position
	mask = G_ItemClipMask(ent);
	if ( Vec3DistanceSq(ent->r.currentOrigin, origin) < 0.1f )
	{
		origin[2] -= 1.0f;
	}

	G_TraceCapsule(&trace, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, ent->r.ownerNum, mask);

	if ( trace.fraction < 1.0f )
	{
		Vec3Lerp(ent->r.currentOrigin, origin, trace.fraction, endpos);

		if ( !trace.startsolid && trace.fraction < 0.0099999998f && trace.normal[2] < 0.5f )
		{
			vec3_t delta;

			VectorSubtract(origin, ent->r.currentOrigin, delta);
			scale = 1.0f - DotProduct(delta, trace.normal);
			VectorMA(origin, scale, trace.normal, origin);

			G_TraceCapsule(&trace, endpos, ent->r.mins, ent->r.maxs, origin, ent->r.ownerNum, mask);

			Vec3Lerp(endpos, origin, trace.fraction, endpos);
		}

		ent->s.pos.trType = TR_LINEAR_STOP;
		ent->s.pos.trTime = level.time;
		ent->s.pos.trDuration = 50;

		VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
		VectorSubtract(endpos, ent->r.currentOrigin, ent->s.pos.trDelta);

		VectorScale(ent->s.pos.trDelta, 20, ent->s.pos.trDelta);
		VectorCopy(endpos, ent->r.currentOrigin);
	}
	else
	{
		VectorCopy(origin, ent->r.currentOrigin);
	}

	SV_LinkEntity(ent); // FIXME: avoid this for stationary?

	// check think function
	G_RunThink(ent);

	if ( !ent->r.inuse )
	{
		return;
	}

	if ( trace.fraction >= 0.0099999998f )
	{
		return;
	}

	if ( trace.normal[2] <= 0 )
	{
		G_FreeEntity(ent);
		return;
	}

	// if it is in a nodrop volume, remove it
	contents = SV_PointContents(ent->r.currentOrigin, -1, (int)CONTENTS_NODROP);

	if ( contents )
	{
		G_FreeEntity(ent);
		return;
	}

	G_OrientItemToGround(ent, &trace);
	G_SetOrigin(ent, endpos);

	ent->s.groundEntityNum = trace.entityNum;

	SV_LinkEntity(ent);
}

