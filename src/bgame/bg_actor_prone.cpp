#include "../qcommon/qcommon.h"
#include "bg_public.h"
#include "bg_actor_prone.h"

qboolean BG_ActorIsProne( actor_prone_info_t *pInfo, int iCurrentTime )
{
	if ( !pInfo->prone || pInfo->bCorpseOrientation )
	{
		return qfalse;
	}

	if ( pInfo->iProneTrans )
	{
		if ( pInfo->iProneTrans < 0 )
		{
			if ( pInfo->iProneTime - pInfo->iProneTrans < iCurrentTime )
			{
				pInfo->prone = false;
				return qfalse;
			}
		}
		else if ( pInfo->iProneTime + pInfo->iProneTrans < iCurrentTime )
		{
			pInfo->iProneTrans = 0;
		}

		return qtrue;
	}

	return qtrue;
}

qboolean BG_ActorGoalIsProne( actor_prone_info_t *pInfo )
{
	if ( pInfo->prone && !pInfo->bCorpseOrientation && pInfo->iProneTrans >= 0 )
	{
		return qtrue;
	}

	return qfalse;
}

float BG_GetActorProneFraction( actor_prone_info_t *pInfo, int iCurrentTime )
{
	if ( pInfo->prone )
	{
		if ( pInfo->iProneTrans )
		{
			if ( pInfo->iProneTrans < 0 )
			{
				if ( pInfo->iProneTime - pInfo->iProneTrans < iCurrentTime )
				{
					pInfo->prone = false;
					return 0.0f;
				}

				return 1.0f - (float)(iCurrentTime - pInfo->iProneTime) / (float)(-pInfo->iProneTrans);
			}

			if ( pInfo->iProneTime + pInfo->iProneTrans < iCurrentTime )
			{
				pInfo->iProneTrans = 0;
				return 1.0f;
			}

			return (float)(iCurrentTime - pInfo->iProneTime) / (float)pInfo->iProneTrans;
		}

		return 1.0f;
	}

	return 0.0f;
}
