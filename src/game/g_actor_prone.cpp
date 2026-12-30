#include "g_local.h"

actor_prone_info_t *G_GetActorProneInfo( actor_t *actor )
{
	return &actor->ProneInfo;
}

actor_prone_info_t *G_GetActorProneInfoFromEntNum( int iEntNum )
{
	gentity_t *ent;

	ent = &g_entities[iEntNum];
	if ( !ent->actor )
	{
		if ( ent->s.eType == ET_ACTOR_CORPSE )
		{
			return &g_scr_data.actorCorpseInfo[G_GetActorCorpseIndex( ent )].proneInfo;
		}
		return NULL;
	}
	return G_GetActorProneInfo( ent->actor );
}

actor_prone_info_t *G_GetClientActorProneInfoFromEntNum( int iEntNum )
{
	return &level.actor_prone_info[level.specialIndex[iEntNum]];
}

void G_InitActorProneInfo( actor_t *actor )
{
	memset( &actor->ProneInfo, 0, sizeof( actor->ProneInfo ) );
}

void G_ActorEnterProne( actor_t *actor, int iTransTime )
{
	float fFrac;

	if ( BG_ActorIsProne( &actor->ProneInfo, level.time ) )
	{
		if ( actor->ProneInfo.iProneTrans && iTransTime != actor->ProneInfo.iProneTrans )
		{
			fFrac = BG_GetActorProneFraction( &actor->ProneInfo, level.time );

			if ( fFrac < 1.0f )
			{
				actor->ProneInfo.iProneTime = level.time - (int)( iTransTime * fFrac );
			}

			actor->ProneInfo.iProneTrans = iTransTime;
		}
	}
	else
	{
		actor->ProneInfo.bCorpseOrientation = false;
		actor->ProneInfo.iProneTime = level.time;
		actor->ProneInfo.iProneTrans = iTransTime;
		actor->ProneInfo.prone = true;
		actor->Physics.prone = true;
		actor->bProneOK = BG_CheckProneValid( actor->ent->s.number, actor->ent->r.currentOrigin, actorMaxs[0], 48.0f,
			actor->ent->r.currentAngles[1], &actor->ProneInfo.fTorsoHeight, &actor->ProneInfo.fTorsoPitch,
			&actor->ProneInfo.fWaistPitch, qfalse, qtrue, NULL, qtrue, PCT_ACTOR, 66.0f );
	}
}

void G_ActorExitProne( actor_t *actor, int iTransTime )
{
	float fFrac;

	if ( BG_ActorIsProne( &actor->ProneInfo, level.time ) )
	{
		if ( actor->ProneInfo.iProneTrans && iTransTime != actor->ProneInfo.iProneTrans )
		{
			fFrac = BG_GetActorProneFraction( &actor->ProneInfo, level.time );
			actor->ProneInfo.iProneTime = level.time - (int)( iTransTime * fFrac );
		}
		else
		{
			actor->ProneInfo.iProneTime = level.time;
		}

		actor->ProneInfo.iProneTrans = -iTransTime;
	}
}
