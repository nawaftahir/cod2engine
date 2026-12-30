#include "../qcommon/qcommon.h"
#include "g_local.h"

void __fastcall Actor_Generic_Finish( actor_t *self, ai_state_t eNextState )
{
}

void __fastcall Actor_Generic_Suspend( actor_t *self, ai_state_t eNextState )
{
	AIFuncTable[self->eState[self->iStateLevel]].pfnFinish(self, eNextState);
}

bool __fastcall Actor_Generic_Resume( actor_t *self, ai_state_t ePrevState )
{
	return AIFuncTable[self->eState[self->iStateLevel]].pfnStart(self, ePrevState);
}

void __fastcall Actor_Generic_Pain( actor_t *self, gentity_t *attacker, int iDamage, const float *vPoint, const int iMod, const float *vDir, int hitLoc )
{
	pathnode_t *node;

	if ( attacker->sentient && attacker->sentient->eTeam == self->sentient->eTeam )
	{
		return;
	}

	node = self->sentient->pClaimedNode;
	if ( node && Actor_PointNearNode(self->ent->r.currentOrigin, node) )
	{
		Actor_NodeClaimRevoked(self, 5000);
	}
}

void __fastcall Actor_Generic_Touch( actor_t *self, gentity_t *pOther )
{
	if ( pOther->s.number == self->Physics.iHitEntnum && level.gentities[self->Physics.iHitEntnum].client )
	{
		Actor_ClearPath(self);
	}
}
