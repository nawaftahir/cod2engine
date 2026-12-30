#include "../qcommon/qcommon.h"
#include "g_local.h"
#include "../server/server.h"

#define CONTENTS_ACTOR_CORPSE 0x4002000

bool __fastcall Actor_Death_Start( actor_t *self, ai_state_t ePrevState )
{
	Actor_ClearKeepClaimedNode(self);
	Sentient_ClaimNode(self->sentient, NULL);

	if ( self->eAnimMode != AI_ANIM_NOPHYSICS && !self->ent->tagInfo && !BG_ActorIsProne(&self->ProneInfo, level.time) )
	{
		self->ProneInfo.iProneTime = level.time;
		self->ProneInfo.prone = true;
		self->ProneInfo.bCorpseOrientation = true;
		self->ProneInfo.iProneTrans = 500;
		self->ProneInfo.fTorsoPitch = 0.0f;
		self->ProneInfo.fWaistPitch = 0.0f;
		Actor_OrientCorpseToGround(self->ent, qfalse);
	}

	Actor_SetSubState(self, STATE_DEATH_PRECLEANUP);
	return true;
}

static void Actor_Death_Cleanup( actor_t *self )
{
	Actor_BroadcastTeamEvent(self->sentient, AI_EV_DEATH);
	Actor_Grenade_DropIfHeld(self);
	Sentient_Dissociate(self->sentient);
	Actor_ClearPath(self);
}

actor_think_result_t __fastcall Actor_Death_Think( actor_t *self )
{
	self->pszDebugInfo = "death";

	if ( self->eSubState == STATE_DEATH_PRECLEANUP && level.time - self->iStateTime >= 800 )
	{
		Actor_Death_Cleanup(self);
		Actor_SetSubState(self, STATE_DEATH_POSTCLEANUP);
	}

	if ( self->pAnimScriptFunc == &g_scr_data.anim.death && !Actor_IsAnimScriptAlive(self) )
	{
		if ( self->eSubState == STATE_DEATH_PRECLEANUP )
		{
			Actor_Death_Cleanup(self);
		}
		return ACTOR_THINK_MOVE_TO_BODY_QUEUE;
	}

	Actor_SetOrientMode(self, AI_ORIENT_DONT_CHANGE);
	Actor_AnimDeath(self);
	Actor_PostThink(self);

	if ( self->ProneInfo.bCorpseOrientation )
	{
		Actor_OrientCorpseToGround(self->ent, qtrue);
	}

	if ( level.time >= self->iStateTime + 500 )
	{
		self->ent->r.contents = CONTENTS_ACTOR_CORPSE;
		SV_LinkEntity(self->ent);
	}

	return ACTOR_THINK_DONE;
}
