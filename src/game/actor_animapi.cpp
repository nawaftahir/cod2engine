#include "../qcommon/qcommon.h"
#include "g_local.h"

void Actor_InitAnim( actor_t *self )
{
}

const qboolean Actor_IsAnimScriptAlive( actor_t *self )
{
	if ( !self->AnimScriptHandle )
	{
		return qfalse;
	}
	return Scr_IsThreadAlive(self->AnimScriptHandle);
}

void Actor_KillAnimScript( actor_t *self )
{
	self->pAnimScriptFunc = NULL;
	if ( self->AnimScriptHandle )
	{
		Scr_Notify(self->ent, scr_const.killanimscript, 0);
		Scr_FreeThread(self->AnimScriptHandle);
		self->AnimScriptHandle = 0;
	}
}

void __fastcall Actor_SetAnimScript( actor_t *self, scr_animscript_t *pAnimScriptFunc, unsigned char moveMode, ai_animmode_t animMode )
{
	if ( self->pAnimScriptFunc == pAnimScriptFunc )
	{
		if ( self->eScriptSetAnimMode )
			self->eAnimMode = self->eScriptSetAnimMode;
		else
			self->eAnimMode = animMode;
		if ( self->moveMode != (byte)moveMode )
		{
			self->moveMode = (byte)moveMode;
			Scr_Notify(self->ent, scr_const.movemode, 0);
		}
		return;
	}

	Scr_DecTime();
	Actor_KillAnimScript(self);
	VM_SetTime();
	Actor_ClearScriptOrient(self);
	self->bGrenadeTossValid = 0;
	self->eScriptSetAnimMode = AI_ANIM_UNKNOWN;
	self->ent->flags &= ~FL_NO_AUTO_ANIM_UPDATE;
	Scr_SetString(&self->scriptState, 0);
	Scr_SetString(&self->stateChangeReason, 0);
	self->pAnimScriptFunc = pAnimScriptFunc;
	if ( self->eScriptSetAnimMode )
		self->eAnimMode = self->eScriptSetAnimMode;
	else
		self->eAnimMode = animMode;
	self->moveMode = (byte)moveMode;
	Actor_ClearKeepClaimedNode(self);
	self->AnimScriptHandle = Scr_ExecEntThread(self->ent, pAnimScriptFunc->func, 0);
	G_XAnimUpdateEnt(self->ent);
	Scr_IncTime();
}

static void Actor_AnimMoveAway( actor_t *self, scr_animscript_t *pAnimScriptFunc )
{
	float speedSq = self->Physics.vVelocity[0] * self->Physics.vVelocity[0] + self->Physics.vVelocity[1] * self->Physics.vVelocity[1];
	if ( speedSq < 1.0f )
	{
		Actor_SetAnimScript(self, pAnimScriptFunc, 1, AI_ANIM_MOVE_CODE);
	}
	else
	{
		Actor_SetAnimScript(self, &g_scr_data.anim.move, 2, AI_ANIM_MOVE_CODE);
	}
	self->bUseGoalWeight = false;
}

void Actor_AnimStop( actor_t *self, scr_animscript_t *pAnimScriptFunc )
{
	Actor_CheckCollisions(self);
	if ( !self->pCloseEnt )
	{
		Actor_SetAnimScript(self, pAnimScriptFunc, 0, AI_ANIM_MOVE_CODE);
		self->bUseGoalWeight = false;
	}
	else
	{
		Actor_AnimMoveAway(self, pAnimScriptFunc);
	}
}

void Actor_AnimWalk( actor_t *self, scr_animscript_t *pAfterMoveAnimScriptFunc )
{
	if ( self->Path.iPathEndTime && self->Path.iPathEndTime - level.time < 200 )
	{
		Actor_SetAnimScript(self, pAfterMoveAnimScriptFunc, 1, AI_ANIM_MOVE_CODE);
	}
	else
	{
		Actor_SetAnimScript(self, &g_scr_data.anim.move, 2, AI_ANIM_MOVE_CODE);
	}
	self->bUseGoalWeight = false;
}

scr_animscript_t *Actor_GetStopAnim( actor_t *self )
{
	pathnode_t *node;
	scr_animscript_t *pAttackScriptFunc;

	node = self->sentient->pClaimedNode;
	if ( node && Actor_IsNearClaimedNode(self) && Actor_Cover_PickAttackScript(self, node, 0, &pAttackScriptFunc) )
	{
		if ( !pAttackScriptFunc )
		{
			Actor_NodeClaimRevoked(self, 5000);
			return &g_scr_data.anim.stop;
		}
		return pAttackScriptFunc;
	}

	return &g_scr_data.anim.stop;
}

void Actor_AnimTryWalk( actor_t *self )
{
	if ( !self->pCloseEnt )
	{
		if ( self->Path.iPathEndTime && self->Path.iPathEndTime - level.time < 200 )
			Actor_SetAnimScript(self, Actor_GetStopAnim(self), 1, AI_ANIM_MOVE_CODE);
		else
			Actor_SetAnimScript(self, &g_scr_data.anim.move, 2, AI_ANIM_MOVE_CODE);
		self->bUseGoalWeight = false;
	}
	else
	{
		Actor_AnimMoveAway(self, &g_scr_data.anim.stop);
	}
}

void Actor_AnimRun( actor_t *self, scr_animscript_t *pAfterMoveAnimScriptFunc )
{
	if ( self->Path.iPathEndTime && self->Path.iPathEndTime - level.time < 200 )
	{
		Actor_SetAnimScript(self, pAfterMoveAnimScriptFunc, 1, AI_ANIM_MOVE_CODE);
	}
	else
	{
		Actor_SetAnimScript(self, &g_scr_data.anim.move, 3, AI_ANIM_MOVE_CODE);
	}
	self->bUseGoalWeight = false;
}

void Actor_AnimTryRun( actor_t *self )
{
	if ( !self->pCloseEnt )
	{
		if ( self->Path.iPathEndTime && self->Path.iPathEndTime - level.time <= 200 )
			Actor_SetAnimScript(self, Actor_GetStopAnim(self), 1, AI_ANIM_MOVE_CODE);
		else
			Actor_SetAnimScript(self, &g_scr_data.anim.move, 3, AI_ANIM_MOVE_CODE);
		self->bUseGoalWeight = false;
	}
	else
	{
		Actor_AnimMoveAway(self, &g_scr_data.anim.stop);
	}
}

void Actor_AnimCombat( actor_t *self )
{
	pathnode_t *node;
	scr_animscript_t *pAttackScriptFunc;

	Actor_CheckCollisions(self);
	Actor_ClearPileUp(self);
	self->bUseGoalWeight = false;

	node = self->sentient->pClaimedNode;
	if ( node && Actor_IsNearClaimedNode(self) && Actor_Cover_PickAttackScript(self, node, 0, &pAttackScriptFunc) )
	{
		if ( pAttackScriptFunc )
		{
			Actor_SetAnimScript(self, pAttackScriptFunc, 0, AI_ANIM_MOVE_CODE);
			return;
		}
		Actor_NodeClaimRevoked(self, 5000);
	}

	pAttackScriptFunc = &g_scr_data.anim.combat;
	if ( !self->pCloseEnt )
	{
		Actor_SetAnimScript(self, pAttackScriptFunc, 0, AI_ANIM_USE_BOTH_DELTAS);
		return;
	}

	Actor_SetAnimScript(self, pAttackScriptFunc, 0, AI_ANIM_MOVE_CODE);
}

void Actor_AnimPain( actor_t *self )
{
	Actor_SetAnimScript(self, &g_scr_data.anim.pain, 0, AI_ANIM_USE_BOTH_DELTAS);
	self->bUseGoalWeight = false;
}

void Actor_AnimDeath( actor_t *self )
{
	if ( self->eScriptSetAnimMode != AI_ANIM_UNKNOWN )
	{
		Actor_SetAnimScript(self, &g_scr_data.anim.death, 0, self->eScriptSetAnimMode);
	}
	else
	{
		Actor_SetAnimScript(self, &g_scr_data.anim.death, 0, AI_ANIM_USE_BOTH_DELTAS);
	}
	self->bUseGoalWeight = false;
}

void __fastcall Actor_AnimSpecific( actor_t *self, scr_animscript_t *func, ai_animmode_t eAnimMode, bool bUseGoalWeight )
{
	if ( self->eScriptSetAnimMode != AI_ANIM_UNKNOWN )
	{
		Actor_SetAnimScript(self, func, 0, self->eScriptSetAnimMode);
	}
	else
	{
		Actor_SetAnimScript(self, func, 0, eAnimMode);
	}
	self->bUseGoalWeight = bUseGoalWeight;
}

void Actor_AnimScripted( actor_t *self )
{
	Actor_SetAnimScript(self, &g_scr_data.anim.scripted, 0, AI_ANIM_USE_BOTH_DELTAS);
	self->bUseGoalWeight = true;
}
