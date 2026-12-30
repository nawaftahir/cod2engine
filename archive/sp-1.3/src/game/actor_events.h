#pragma once

// AI event numbers

enum ai_event_t
{
	AI_EV_BAD = 0,
	AI_EV_FIRST_POINT_EVENT = 1,
	AI_EV_FOOTSTEP = 2,
	AI_EV_FOOTSTEP_LITE = 3,
	AI_EV_NEW_ENEMY = 4,
	AI_EV_PAIN = 5,
	AI_EV_DEATH = 6,
	AI_EV_GRENADE_COOK = 7,
	AI_EV_GRENADE_PING = 8,
	AI_EV_PROJECTILE_PING = 9,
	AI_EV_GUNSHOT = 10,
	AI_EV_EXPLOSION = 11,
	AI_EV_DOOR_OPEN = 12,
	AI_EV_DOOR_KICK = 13,
	AI_EV_LAST_POINT_EVENT = 14,
	AI_EV_FIRST_LINE_EVENT = 15,
	AI_EV_BULLET = 16,
	AI_EV_PROJECTILE_IMPACT = 17,
	AI_EV_LAST_LINE_EVENT = 18,
	AI_EV_FIRST_ARC_EVENT = 19,
	AI_EV_BADPLACE_ARC = 20,
	AI_EV_LAST_ARC_EVENT = 21,
	AI_EV_NUM_EVENTS = 22
};

void __fastcall Actor_GetPerfectInfo(actor_t *self, sentient_t *pOther);
void __fastcall Actor_WasAttackedBy(actor_t *self, sentient_t *pOther);
void __fastcall Actor_BroadcastArcEvent(gentity_t *originator, ai_event_t eventType, int teamFlags, const float *origin, float radius, float angle0, float angle1, float halfHeight);
void __fastcall Actor_ReceivePointEvent(actor_t *self, gentity_t *originator, ai_event_t eType, const float *vOrigin, float fDistSqrd, float fRadiusSqrd);
void __fastcall Actor_BroadcastPointEvent(gentity_t *originator, ai_event_t eType, int iTeamFlags, const float *vOrigin, float fRadiusSqrd);
void __fastcall Actor_BroadcastTeamEvent(sentient_t *sentient, ai_event_t eType);
void __fastcall Actor_ReceiveLineEvent(actor_t *self, gentity_t *originator, ai_event_t eType, const float *vStart, const float *vEnd, const float *vClosest, float fDistSqrd, float fRadiusSqrd);
void __fastcall Actor_BroadcastLineEvent(gentity_t *originator, ai_event_t eType, int iTeamFlags, const float *vStart, const float *vEnd, float fRadiusSqrd);
