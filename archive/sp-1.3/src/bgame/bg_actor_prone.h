#pragma once

// Prone state of an actor

struct actor_prone_info_s
{
	bool bCorpseOrientation;
	bool prone;
	int iProneTime;
	int iProneTrans;
	union {
		float fTorsoHeight;
		float fBodyHeight;
	};
	union {
		float fTorsoPitch;
		float fBodyPitch;
	};
	union {
		float fWaistPitch;
		float fBodyRoll;
	};
};

qboolean BG_ActorIsProne( actor_prone_info_t *pInfo, int iCurrentTime );
qboolean BG_ActorGoalIsProne( actor_prone_info_t *pInfo );
float BG_GetActorProneFraction( actor_prone_info_t *pInfo, int iCurrentTime );
