#pragma once

// Bad places

struct badplace_arc_s
{
	vec3_t origin;
	vec_t radius;
	vec_t halfheight;
	vec_t angle0;
	vec_t angle1;
};

union badplace_parms_t
{
	badplace_arc_t arc;
};

struct badplace_t
{
	int endtime;
	int pingTime;
	scr_string_t name;
	byte type;
	byte teamflags;
	badplace_parms_t parms;
};

extern ALIGNED(128) badplace_t g_badplaces[32];

void Path_UpdateBadPlaceCount(badplace_t *place, int delta);
void Path_InitBadPlaces();
void Path_ShutdownBadPlaces();
void Actor_Badplace_Ping(actor_t *self);
void __fastcall Actor_BadPlace_Flee_Finish(actor_t *self, ai_state_t eNextState);
actor_think_result_t __fastcall Actor_BadPlace_Flee_Think(actor_t *self);
bool __fastcall Actor_BadPlace_Flee_Start(actor_t *self, ai_state_t ePrevState);
void Path_RemoveBadPlace(unsigned int name);
void Path_MakeArcBadPlace(unsigned int name, int duration, int teamflags, badplace_arc_t *arc);
void Path_RunBadPlaces();
