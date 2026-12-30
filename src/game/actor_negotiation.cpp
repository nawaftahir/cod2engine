#include "g_local.h"

bool __fastcall Actor_Negotiation_Start( actor_t *pSelf, ai_state_t ePrevState )
{
	if ( !Path_HasNegotiationNode( &pSelf->Path ) )
	{
		return false;
	}

	Actor_SetOrientMode( pSelf, AI_ORIENT_DONT_CHANGE );
	pSelf->eTraverseMode = AI_TRAVERSE_NOGRAVITY;
	return true;
}

actor_think_result_t __fastcall Actor_Negotiation_Think( actor_t *pSelf )
{
	ai_animmode_t eAnimMode;

	eAnimMode = AI_ANIM_USE_BOTH_DELTAS_NOGRAVITY;

	if ( pSelf->eTraverseMode == AI_TRAVERSE_GRAVITY )
	{
		eAnimMode = AI_ANIM_USE_BOTH_DELTAS;
	}
	else if ( pSelf->eTraverseMode == AI_TRAVERSE_NOCLIP )
	{
		eAnimMode = AI_ANIM_USE_BOTH_DELTAS_NOCLIP;
	}

	Actor_AnimSpecific( pSelf, &pSelf->AnimScriptSpecific, eAnimMode, qtrue );

	if ( !Actor_IsAnimScriptAlive( pSelf ) )
	{
		if ( Path_HasNegotiationNode( &pSelf->Path ) )
		{
			pSelf->sentient->pNearestNode = Path_ConvertIndexToNode( pSelf->Path.pts[pSelf->Path.wNegotiationStartNode - 1].iNodeNum );
			pSelf->sentient->bNearestNodeBad = qfalse;
			pSelf->sentient->bNearestNodeValid = qtrue;
		}

		Actor_RecalcPath( pSelf );
		Actor_PopState( pSelf );
		return ACTOR_THINK_REPEAT;
	}

	pSelf->pszDebugInfo = "negotiation";
	Actor_PreThink( pSelf );
	Actor_UpdateOriginAndAngles( pSelf );
	return ACTOR_THINK_DONE;
}
