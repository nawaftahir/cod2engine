#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "g_local.h"

static const float ENTINFO_TEXT_SCALE = 0.75f;

/*
==============
misc_EntInfo
==============
*/
void misc_EntInfo( gentity_t *self, float *source )
{
	vec3_t xyz;
	vec4_t color = { 0.5f, 0.5f, 0.5f, 1.0f };
	float infoScale;
	float dist;
	float scale;

	VectorAdd(self->r.absmin, self->r.absmax, xyz);
	VectorScale(xyz, 0.5f, xyz);

	vec3_t delta;
	infoScale = G_GetEntInfoScale();
	VectorSubtract(source, self->r.currentOrigin, delta);
	dist = Vec3Length(delta);

	if ( g_entinfo->current.integer < 2 && g_entinfo_maxdist->current.decimal > 0 && dist > g_entinfo_maxdist->current.decimal )
	{
		return;
	}

	scale = dist * infoScale * 0.0026041667f;

	G_DebugBox(self->r.currentOrigin, self->r.mins, self->r.maxs, self->r.currentAngles[1], colorMagenta, qtrue, 0);
	G_AddDebugString(xyz, color, scale * ENTINFO_TEXT_SCALE, va("%i : %s : %i : %s", self->s.number, self->targetname ? SL_ConvertToString(self->targetname) : "<noname>", self->health, SL_ConvertToString(self->classname)));
}

/*
==============
G_GetEntInfoScale
==============
*/
float G_GetEntInfoScale()
{
	float fovScale;
	float baseScale;

	fovScale = tan(CG_GetViewFovX() * M_PI / 360.0f);
	baseScale = tan(80.0f * M_PI / 360.0f);
	return fovScale / baseScale * g_entinfo_scale->current.decimal;
}

/*QUAKED info_null (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for calculations in the utilities (spotlights, etc), but removed during gameplay.
*/
void SP_info_null( gentity_t *self )
{
	G_FreeEntity( self );
}

/*QUAKED info_notnull (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for in-game calculation, like jumppad targets.
target_position does the same thing
*/
void SP_info_notnull( gentity_t *self )
{
	G_SetOrigin( self, self->r.currentOrigin );
}

/*
==============
SP_info_notnull_big
==============
*/
void SP_info_notnull_big( gentity_t *self )
{
	G_SetOrigin( self, self->r.currentOrigin );
}

/*
==============
SP_light
==============
*/
void SP_light( gentity_t *self )
{
	G_FreeEntity( self );
}

/*
==============
SP_info_volume
==============
*/
void SP_info_volume( gentity_t *self )
{
	SV_SetBrushModel(self);

	self->r.contents = 0;
	self->r.svFlags = SVF_NOCLIENT;
	self->s.eFlags |= 1;

	SV_LinkEntity(self);
}

/*
=================================================================================

TELEPORTERS

=================================================================================
*/
void TeleportPlayer( gentity_t *player, vec3_t origin, vec3_t angles )
{
	SetClientOrigin( player, origin );
	SetClientViewAngle( player, angles );
	SV_LinkEntity( player );
}

/*
==============
SP_sound_blend
==============
*/
void SP_sound_blend( gentity_t *self )
{
	self->r.contents = 0;
	self->s.eType = ET_SOUND_BLEND;
	self->s.pos.trType = TR_STATIONARY;
	self->s.apos.trType = TR_STATIONARY;
	self->s.eventParms[0] = 0;
	self->s.eventParms[1] = 0;
	self->s.leanf = 0;
}

/*
==============
G_SpawnSoundBlend
==============
*/
gentity_t *G_SpawnSoundBlend()
{
	gentity_t *ent;

	ent = G_Spawn();
	Scr_SetString(&ent->classname, scr_const.sound_blend);
	SP_sound_blend(ent);

	return ent;
}

/*
==============
G_SetSoundBlend
==============
*/
void G_SetSoundBlend( gentity_t *ent, SoundAlias alias0, SoundAlias alias1, float lerp )
{
	ent->s.eventParms[0] = alias0;
	ent->s.eventParms[1] = alias1;
	ent->s.leanf = lerp;

	SV_LinkEntity(ent);
}

/*
==============
use_corona

So level designers can toggle them on/off
==============
*/
void use_corona( gentity_t *ent, gentity_t *other, gentity_t *activator )
{
	if (ent->r.linked)
	{
		SV_UnlinkEntity(ent);
	}
	else
	{
		ent->active = qfalse;
		SV_LinkEntity(ent);
	}
}

/*
==============
SP_corona
==============
*/
void SP_corona( gentity_t *ent )
{
	G_FreeEntity( ent );
}
