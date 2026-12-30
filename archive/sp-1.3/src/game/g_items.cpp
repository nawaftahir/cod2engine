#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "g_local.h"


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

qboolean itemRegistered[256];
// Unused; original name unknown.
int itUnref1, marker_g_items;

inline int G_ItemClipMask( gentity_t *ent );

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

	if ( !ent->actor && clipOnly )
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

	if ( BG_GetWeaponDef(weapon)->sharedAmmoCapIndex >= 0 )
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
		SV_GameSendServerCommand(other - g_entities, va("gm \"GAME_PICKUP_CLIPONLY_AMMO\x14%s\"", BG_GetWeaponDef(item->giTag)->displayName));
	}
	else
	{
		SV_GameSendServerCommand(other - g_entities, va("gm \"GAME_PICKUP_AMMO\x14%s\"", BG_GetWeaponDef(item->giTag)->displayName));
	}

	Scr_AddEntity(other);
	Scr_Notify(ent, scr_const.trigger, 1);

	if ( other->client )
	{
		Scr_AddEntity(ent);
		Scr_Notify(other, scr_const.pickup, 1);
	}

	weapDef = BG_GetWeaponDef(item->giTag);

	if ( weapDef->offhandClass )
	{
		SV_GameSendServerCommand(other - g_entities, va("menu_show_notify \"%i\"", 4));
	}
	else
	{
		SV_GameSendServerCommand(other - g_entities, va("menu_show_notify \"%i\"", 1));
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

			max = weapDef->dropAmmoMax;
			min = weapDef->dropAmmoMin;

			if ( max < min )
			{
				max = min;
				min = weapDef->dropAmmoMax;
			}

			if ( !max && !min )
			{
				ent->count = I_fround((G_random() + 1.0f) * 0.5f * (BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx)) - 1)) + 1;
			}
			else if ( max < 0 )
			{
				ent->count = 0;
			}
			else
			{
				ent->count = max != min ? G_rand() % (max - min) + min : min;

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

	if ( ent->item.clipAmmoCount < 0 )
	{
		clipAmmo = 0;
	}
	else
	{
		if ( !ent->item.clipAmmoCount )
		{
			if ( ent->count < 0 )
			{
				ent->item.clipAmmoCount = 0;
			}
			else
			{
				ent->item.clipAmmoCount = BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx));

				if ( ent->item.clipAmmoCount > ent->count )
				{
					ent->item.clipAmmoCount = ent->count;
				}

				ent->count = ent->count - ent->item.clipAmmoCount;
				quantity = ent->count;
			}
		}

		if ( ent->item.clipAmmoCount > BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx)) )
		{
			ent->item.clipAmmoCount = BG_GetAmmoClipSize(BG_ClipForWeapon(weapIdx));
		}

		clipAmmo = ent->item.clipAmmoCount;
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
				        && !BG_GetStackSlotForWeapon(&other->client->ps, other->client->ps.weapon, BG_GetWeaponDef(other->client->ps.weapon)->weaponSlot)
				        && !BG_GetEmptySlotForWeapon(&other->client->ps, weapIdx) )
				{
					Com_Printf("WARNING: cannot swap out a debug weapon (can result from too many weapons given to the player)\n");
					return qfalse;
				}
			}

			if ( !BG_GetEmptySlotForWeapon(&other->client->ps, weapIdx)
			        && !BG_GetStackSlotForWeapon(&other->client->ps, weapIdx, BG_GetWeaponDef(other->client->ps.weapon)->weaponSlot) )
			{
				if ( weapDef->weaponSlot == BG_GetWeaponDef(other->client->ps.weapon)->weaponSlot )
				{
					droppedEnt = Drop_Weapon(other, other->client->ps.weapon, 0);
				}
				else
				{
					int slot;
					int weapon;
					int ammoIdx;
					int clipIdx;

					for ( slot = SLOT_PRIMARY; slot <= SLOT_PRIMARYB; slot++ )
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

					if ( slot > SLOT_PRIMARYB )
					{
						SV_GameSendServerCommand(other - g_entities, va("gm \"GAME_CANT_GET_PRIMARY_WEAP_MESSAGE\""));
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
				SV_GameSendServerCommand(other - g_entities, va("gm \"GAME_PICKUP_CLIPONLY_AMMO\x14%s\"", weapDef->displayName));
			}
			else
			{
				SV_GameSendServerCommand(other - g_entities, va("gm \"GAME_PICKUP_AMMO\x14%s\"", weapDef->displayName));
			}
		}

		if ( ammoTaken != quantity )
		{
			ent->count = ent->count - ammoTaken;

			if ( ent->count <= 0 )
			{
				ent->item.clipAmmoCount += ent->count;
				ent->count = -1;

				if ( ent->item.clipAmmoCount <= 0 )
				{
					ent->item.clipAmmoCount = -1;
				}
			}

			if ( (ent->count > 0 || ent->item.clipAmmoCount > 0) && g_weaponAmmoPools->current.boolean )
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

	if ( other->client )
	{
		if ( droppedEnt )
		{
			Scr_AddEntity(droppedEnt);
		}
		else
		{
			Scr_AddUndefined();
		}

		Scr_AddEntity(ent);
		Scr_Notify(other, scr_const.pickup, 2);
	}

	if ( weapDef->offhandClass )
	{
		SV_GameSendServerCommand(other - g_entities, va("menu_show_notify \"%i\"", 4));
	}
	else
	{
		SV_GameSendServerCommand(other - g_entities, va("menu_show_notify \"%i\"", 1));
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

	SV_GameSendServerCommand(other - g_entities, va("gm \"GAME_PICKUP_HEALTH\x15%i\"", quantity));
	SV_GameSendServerCommand(other - g_entities, va("menu_show_notify \"%i\"", 0));

	Scr_AddEntity(other);
	Scr_Notify(ent, scr_const.trigger, 1);

	if ( other->client )
	{
		Scr_AddEntity(ent);
		Scr_Notify(other, scr_const.pickup, 1);
	}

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
	if ( bTouched && other->client && other->client->bDisableAutoPickup )
	{
		return;
	}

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
	int respawn;
	int makenoise = EV_ITEM_PICKUP;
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

	item = &bg_itemlist[ent->item.index];

	// the same pickup rules are used for client side and server side
	if ( !BG_CanItemBeGrabbed(&ent->s, &other->client->ps, touched) )
	{
		if ( !touched )
		{
			switch ( item->giType )
			{
			case IT_WEAPON:
				if ( Com_BitCheck(other->client->ps.weapons, item->giTag) )
				{
					SV_GameSendServerCommand(other - g_entities, va("gm \"GAME_PICKUP_CANTCARRYMOREAMMO\x14%s\"", BG_GetWeaponDef(item->giTag)->displayName));
				}
				else if ( BG_GetWeaponDef(item->giTag)->weaponSlot > 0 && BG_GetWeaponDef(item->giTag)->weaponSlot <= 2 )
				{
					SV_GameSendServerCommand(other - g_entities, va("gm \"GAME_CANT_GET_PRIMARY_WEAP_MESSAGE\""));
				}
				break;
			}
		}

		return;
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
	G_AddEvent(other, makenoise, ent->s.index.item);

	G_FreeEntity(ent);
}

int GetFreeDropCueIdx()
{
	int i;
	int iBest;
	float fDistSqrd;
	float fBestDistSqrd;
	gentity_t *ent;

	iBest = 0;
	fBestDistSqrd = -1.0f;

	for ( i = 0; i < MAX_DROPPED_WEAPONS; i++ )
	{
		ent = level.droppedWeaponCue[i];

		if ( !ent )
		{
			return i;
		}

		fDistSqrd = Vec3DistanceSq(g_entities[0].r.currentOrigin, ent->r.currentOrigin);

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

/*
==================
G_GetItemClassname
==================
*/
void G_GetItemClassname( const gitem_t *item, unsigned short *out )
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

/*
==================
G_ItemClipMask
==================
*/
inline int G_ItemClipMask( gentity_t *ent )
{
	int mask;

	if ( ent->clipmask )
		mask = ent->clipmask;
	else
		mask = CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_MISSILECLIP | CONTENTS_ITEMCLIP;

	return mask;
}

/*
==================
LaunchItem
==================
*/
gentity_t* LaunchItem( const gitem_t *item, vec3_t origin, vec3_t velocity )
{
	int itemIndex;
	gentity_t *dropped;

	itemIndex = item - bg_itemlist;
	RegisterItem(itemIndex, qtrue);

	dropped = G_Spawn();

	level.droppedWeaponCue[GetFreeDropCueIdx()] = dropped;

	dropped->s.eType = ET_ITEM;
	dropped->s.index.item = itemIndex;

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

	G_SetModel(dropped, item->world_model[0]);
	G_DObjUpdate(dropped);

	dropped->handler = ENT_HANDLER_DROPPED_ITEM;

	G_SetOrigin(dropped, origin);

	dropped->s.pos.trType = TR_GRAVITY;
	dropped->s.pos.trTime = level.time;

	VectorCopy(velocity, dropped->s.pos.trDelta);

	dropped->flags = FL_SUPPORTS_LINKTO | FL_DROPPED_ITEM;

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
		VectorScale( velocity, 150.0f, velocity );
		velocity[2] += 200.0f + G_crandom() * 50.0f;
	}

	VectorCopy( ent->r.currentOrigin, vPos );
	vPos[2] += ( ent->r.maxs[2] - ent->r.mins[2] ) * 0.5f;

	return LaunchItem( item, vPos, velocity );
}

/*
==============
Drop_Weapon
==============
*/
gentity_t *Drop_Weapon( gentity_t *pEnt, int iWeaponIndex, unsigned int tag )
{
	int iDropAmmo;
	int iDropClip;
	int ammoIndex;
	int clipIndex;
	gentity_t *itemEnt;
	gitem_t *weapItem;
	int clipSize;
	int iMax;
	int iMin;
	vec3_t velocity;
	float tagMat[4][3];
	vec3_t vAngles;
	vec3_t vCenter;
	trace_t trace;
	DObj_s *dobj;

	weapItem = &bg_itemlist[iWeaponIndex];

	itemEnt = Drop_Item(pEnt, weapItem, 0, qfalse);

	ammoIndex = BG_AmmoForWeapon(iWeaponIndex);
	clipIndex = BG_ClipForWeapon(iWeaponIndex);

	if ( pEnt->client )
	{
		iDropAmmo = pEnt->client->ps.ammo[ammoIndex];
		pEnt->client->ps.ammo[ammoIndex] = 0;

		iDropClip = pEnt->client->ps.ammoclip[clipIndex];
		pEnt->client->ps.ammoclip[clipIndex] = 0;

		BG_TakePlayerWeapon(&pEnt->client->ps, iWeaponIndex);
	}
	else
	{
		iMax = BG_GetWeaponDef(iWeaponIndex)->dropAmmoMax;
		iMin = BG_GetWeaponDef(iWeaponIndex)->dropAmmoMin;

		if ( iMax < iMin )
		{
			iMax = iMin;
			iMin = BG_GetWeaponDef(iWeaponIndex)->dropAmmoMax;
		}

		if ( !iMax && !iMin )
		{
			iDropAmmo = I_fround((BG_GetAmmoClipSize(clipIndex) - 1) * (G_random() + 1.0f) * 0.5f) + 1;
			iDropClip = I_fround((G_random() * 0.5f + 0.25f) * iDropAmmo);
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
				iDropAmmo = ( iMax != iMin ) ? G_rand() % (iMax - iMin) + iMin : iMin;

				if ( iDropAmmo <= 0 )
				{
					iDropAmmo = 0;
					iDropClip = 0;
				}
				else
				{
					clipSize = BG_GetAmmoClipSize(clipIndex);

					iDropClip = clipSize ? G_rand() % clipSize : 0;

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

	itemEnt->count = iDropAmmo;
	itemEnt->item.clipAmmoCount = iDropClip;

	if ( !itemEnt->count )
	{
		itemEnt->count = -1;
	}

	if ( !itemEnt->item.clipAmmoCount )
	{
		itemEnt->item.clipAmmoCount = -1;
	}

	if ( !iDropAmmo && !iDropClip )
	{
		itemEnt->r.contents &= ~CONTENTS_DONOTENTER;
	}

	if ( tag )
	{
		int boneIndex;

		dobj = Com_GetServerDObj(pEnt->s.number);

		if ( dobj && (boneIndex = DObjGetBoneIndex(dobj, tag)) >= 0 )
		{
			G_DObjGetWorldBoneIndexMatrix(pEnt, boneIndex, tagMat);

			Vec3Avg(pEnt->r.mins, pEnt->r.maxs, vCenter);
			VectorAdd(vCenter, pEnt->r.currentOrigin, vCenter);

			G_TraceCapsule(&trace, vCenter, itemEnt->r.mins, itemEnt->r.maxs, tagMat[3], pEnt->s.number, G_ItemClipMask(pEnt));

			itemEnt->s.pos.trBase[0] = (tagMat[3][0] - vCenter[0]) * trace.fraction + vCenter[0];
			itemEnt->s.pos.trBase[1] = (tagMat[3][1] - vCenter[1]) * trace.fraction + vCenter[1];
			itemEnt->s.pos.trBase[2] = (tagMat[3][2] - vCenter[2]) * trace.fraction + vCenter[2];
			VectorCopy(itemEnt->s.pos.trBase, itemEnt->r.currentOrigin);

			itemEnt->s.pos.trTime = level.time;

			AxisToAngles(tagMat, vAngles);
		}
		else
		{
			VectorCopy(pEnt->r.currentAngles, vAngles);
		}

		vAngles[2] += 90.0f;
		G_SetAngle(itemEnt, pEnt->r.currentAngles);

		VectorSet(velocity, G_crandom() * 50.0f, G_crandom() * 40.0f, G_crandom() * 60.0f);

		itemEnt->s.apos.trType = TR_LINEAR;
		itemEnt->s.apos.trTime = level.time;

		VectorCopy(velocity, itemEnt->s.apos.trDelta);
	}

	return itemEnt;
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
	vec3_t end;
	vec3_t mins;
	vec3_t maxs;
	gitem_t *item;
	vec3_t start;
	vec3_t endpos;
	int mask;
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

		mask = G_ItemClipMask(ent);

		VectorCopy(ent->r.currentOrigin, start);
		VectorSet(end, ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2] - 4096);

		G_TraceCapsule(&tr, start, mins, maxs, end, ent->s.number, mask);

		if ( tr.startsolid )
		{
			VectorCopy(ent->r.currentOrigin, start);
			start[2] -= 15;
			VectorSet(end, ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2] - 4096);

			G_TraceCapsule(&tr, start, mins, maxs, end, ent->s.number, mask);
		}

		if ( tr.startsolid )
		{
			Com_Printf("FinishSpawningItem: %s startsolid at %s\n", SL_ConvertToString(ent->classname), vtos(ent->r.currentOrigin));
			G_FreeEntity(ent);
			return;
		}

		ent->s.groundEntityNum = tr.entityNum;
		Vec3Lerp(start, end, tr.fraction, endpos);

		G_SetOrigin(ent, endpos);

		if ( tr.fraction < 1.0f )
		{
			VectorCopy(tr.normal, vAxis[2]);
			ANGLE_VECTORS_INLINE(ent->r.currentAngles, vAxis[0], NULL, NULL);

			Vec3Cross(vAxis[2], vAxis[0], vAxis[1]);
			Vec3Cross(vAxis[1], vAxis[2], vAxis[0]);

			AxisToAngles(vAxis, vAngles);

			if ( bg_itemlist[ent->s.index.item].giType == IT_WEAPON )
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

/*
==================
SaveRegisteredItems
==================
*/
void SaveRegisteredItems()
{
	// one hex digit per 4 items, plus the terminator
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

/*
==================
RegisterItem
==================
*/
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

		Scr_Error(va("game tried to register the item '%s' after initialization finished", itemName));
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

/*
==================
G_RegisterWeapon
==================
*/
void G_RegisterWeapon( int weapIndex )
{
	int modelindex;
	WeaponDef *weapDef;

	itemRegistered[weapIndex] = qtrue;

	level.bRegisterItems = qtrue;

	weapDef = BG_GetWeaponDef(weapIndex);

	if ( weapDef->useHintString[0] && !G_GetHintStringIndex(&weapDef->useHintStringIndex, weapDef->useHintString) )
	{
		Com_Error(ERR_DROP, "\x15" "Too many different hintstring values on weapons. Max allowed is %i different strings", MAX_HINTSTRINGS);
	}

	if ( weapDef->dropHintString[0] && !G_GetHintStringIndex(&weapDef->dropHintStringIndex, weapDef->dropHintString) )
	{
		Com_Error(ERR_DROP, "\x15" "Too many different hintstring values on weapons. Max allowed is %i different strings", MAX_HINTSTRINGS);
	}

	modelindex = G_ModelIndex(weapDef->worldModel);

	if ( modelindex && G_XModelBad(modelindex) )
	{
		G_OverrideModel(modelindex, "xmodel/defaultweapon");
	}

	G_ModelIndex(weapDef->projectileModel);
}

/*
==================
IsItemRegistered
==================
*/
int IsItemRegistered( int iItemIndex )
{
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
	ent->s.index.item = ent->item.index;

	G_DObjUpdate(ent);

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

void G_OrientItemToGround( gentity_t *ent, trace_t *trace )
{
	vec3_t vAxis[3];
	vec3_t vAngles;

	VectorCopy(trace->normal, vAxis[2]);
	AngleVectors(ent->r.currentAngles, vAxis[0], NULL, NULL);

	Vec3Cross(vAxis[2], vAxis[0], vAxis[1]);
	Vec3Cross(vAxis[1], vAxis[2], vAxis[0]);

	AxisToAngles(vAxis, vAngles);

	if ( bg_itemlist[ent->s.index.item].giType == IT_WEAPON )
	{
		vAngles[2] += 90.0f;
	}

	G_SetAngle(ent, vAngles);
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
		if ( ent->s.pos.trType != TR_GRAVITY && (ent->s.eType == ET_ACTOR_CORPSE || !(ent->spawnflags & 1)) )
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

	if ( ent->s.eType == ET_ACTOR_CORPSE )
	{
		Actor_OrientCorpseToGround(ent, qfalse);
	}
	else
	{
		G_OrientItemToGround(ent, &trace);
	}

	G_SetOrigin(ent, endpos);

	ent->s.groundEntityNum = trace.entityNum;

	SV_LinkEntity(ent);
}

