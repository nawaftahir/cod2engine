#include "../qcommon/qcommon.h"
#include "g_local.h"

bool __fastcall Actor_ScriptedAnim_Start( actor_t *self, ai_state_t ePrevState )
{
	return true;
}

void __fastcall Actor_ScriptedAnim_Finish( actor_t *self, ai_state_t eNextState )
{
	gentity_t *ent;

	ent = self->ent;
	if ( ent->scripted )
	{
		MT_Free(ent->scripted, sizeof(animscripted_t));
		ent->scripted = NULL;
	}
}

actor_think_result_t __fastcall Actor_ScriptedAnim_Think( actor_t *self )
{
	gentity_t *ent;

	self->pszDebugInfo = "animscripted";
	Actor_ClearKeepClaimedNode(self);
	Sentient_ClaimNode(self->sentient, NULL);
	Actor_ClearPath(self);
	Actor_AnimScripted(self);

	if ( !Actor_IsAnimScriptAlive(self) )
	{
		if ( self->eSimulatedState[self->iSimulatedStateLevel] == AIS_SCRIPTEDANIM )
		{
			Actor_PopState(self);
		}
		return ACTOR_THINK_REPEAT;
	}

	ent = self->ent;
	G_Animscripted_Think(ent);
	if ( !ent->scripted )
	{
		Actor_PopState(self);
		return ACTOR_THINK_REPEAT;
	}

	Actor_PreThink(self);
	Actor_SetDesiredAngles(&self->CodeOrient, ent->r.currentAngles[0], ent->r.currentAngles[1]);
	VectorClear(self->Physics.vVelocity);
	VectorClear(self->Physics.vWishDelta);
	return ACTOR_THINK_DONE;
}

bool __fastcall Actor_CustomAnim_Start( actor_t *self, ai_state_t ePrevState )
{
	return true;
}

actor_think_result_t __fastcall Actor_CustomAnim_Think( actor_t *self )
{
	self->pszDebugInfo = "animcustom";
	Actor_ClearKeepClaimedNode(self);
	Sentient_ClaimNode(self->sentient, NULL);
	Actor_ClearPath(self);
	Actor_AnimSpecific(self, &self->AnimScriptSpecific, AI_ANIM_USE_BOTH_DELTAS, qtrue);

	if ( !Actor_IsAnimScriptAlive(self) )
	{
		Actor_PopState(self);
		return ACTOR_THINK_REPEAT;
	}

	Actor_PreThink(self);
	Actor_UpdateOriginAndAngles(self);
	return ACTOR_THINK_DONE;
}
