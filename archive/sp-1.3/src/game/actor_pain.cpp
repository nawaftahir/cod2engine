#include "../qcommon/qcommon.h"
#include "g_local.h"

bool __fastcall Actor_Pain_Start( actor_t *self, ai_state_t ePrevState )
{
	self->iPainTime = level.time;
	Actor_ClearPath(self);
	Actor_AnimPain(self);
	return true;
}

void __fastcall Actor_Pain_Finish( actor_t *self, ai_state_t eNextState )
{
	if ( self->sentient->attacker )
	{
		Actor_BroadcastTeamEvent(self->sentient, AI_EV_PAIN);
		self->sentient->attacker = NULL;
	}
}

actor_think_result_t __fastcall Actor_Pain_Think( actor_t *self )
{
	self->pszDebugInfo = "pain";
	if ( level.time > self->iPainTime && !Actor_IsAnimScriptAlive(self) )
	{
		Actor_PopState(self);
		return ACTOR_THINK_REPEAT;
	}

	Scr_Notify(self->ent, scr_const.pain, 0);
	if ( self->sentient->attacker && level.time - self->iPainTime >= 500 )
	{
		Actor_BroadcastTeamEvent(self->sentient, AI_EV_PAIN);
		self->sentient->attacker = NULL;
	}

	Actor_PreThink(self);
	Actor_SetOrientMode(self, AI_ORIENT_DONT_CHANGE);
	Actor_AnimPain(self);
	Actor_PostThink(self);
	return ACTOR_THINK_DONE;
}
