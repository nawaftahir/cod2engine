#include "../qcommon/qcommon.h"
#include "g_local.h"
#include "../xanim/xanim_public.h"

void Actor_InitLookAt( actor_t *self )
{
	self->bDoLookAt = qfalse;
	VectorClear(self->vLookAtPos);
	self->fLookAtTurnAngle = 0.0f;
	self->fLookAtTurnSpeed = 0.0f;
	self->fLookAtTurnAccel = 120.0f;
	self->fLookAtAnimYawLimit = 90.0f;
	self->fLookAtYawLimit = 90.0f;
	self->bLookAtSetup = qfalse;
}

void Actor_SetLookAtAnimNodes( actor_t *self, unsigned short animStraight, unsigned short animLeft, unsigned short animRight )
{
	XAnimTree_s *tree;

	tree = G_GetActorAnimTree(self);
	self->animLookAtStraight = (unsigned short)animStraight;
	self->animLookAtLeft = (unsigned short)animLeft;
	self->animLookAtRight = (unsigned short)animRight;
	XAnimClearTreeGoalWeights(tree, animLeft & 0xffff, 0.0f);
	XAnimClearTreeGoalWeights(tree, self->animLookAtRight, 0.0f);
	XAnimSetCompleteGoalWeight(tree, self->animLookAtStraight, 1.0f, 0.0f, 1.0f, 0, 0, 0);
	self->fLookAtAnimBlendRate = 0.0f;
	self->fLookAtLimitBlendRate = 0.0f;
	self->iLookAtBlendEndTime = level.time;
	self->bLookAtSetup = qtrue;
}

void Actor_SetLookAt( actor_t *self, const float *vPosition, float fTurnAccel )
{
	VectorCopy(vPosition, self->vLookAtPos);
	if ( fTurnAccel > 20.0f )
	{
		self->fLookAtTurnAccel = fTurnAccel;
	}
	if ( self->fLookAtTurnAccel < 20.0f )
	{
		self->fLookAtTurnAccel = 20.0f;
	}
	self->bDoLookAt = qtrue;
}

static float Actor_CurrentLookAtAnimYawMax( const actor_t *self )
{
	int iTimeToTargetAnim;
	float fCurrentLimit;

	iTimeToTargetAnim = self->iLookAtBlendEndTime - level.time;
	if ( iTimeToTargetAnim < 0 )
	{
		iTimeToTargetAnim = 0;
	}
	fCurrentLimit = self->fLookAtAnimYawLimit - (float)iTimeToTargetAnim * self->fLookAtAnimBlendRate;
	if ( fCurrentLimit < 0.0f )
	{
		return 0.0f;
	}
	if ( fCurrentLimit > 180.0f )
	{
		return 180.0f;
	}
	return fCurrentLimit;
}

static float Actor_CurrentLookAtYawMax( const actor_t *self )
{
	int iTimeToTargetLimit;
	float fCurrentLimit;

	iTimeToTargetLimit = self->iLookAtBlendEndTime - level.time;
	if ( iTimeToTargetLimit < 0 )
	{
		iTimeToTargetLimit = 0;
	}
	fCurrentLimit = self->fLookAtYawLimit - (float)iTimeToTargetLimit * self->fLookAtLimitBlendRate;
	if ( fCurrentLimit < 0.0f )
	{
		return 0.0f;
	}
	if ( fCurrentLimit > 180.0f )
	{
		return 180.0f;
	}
	return fCurrentLimit;
}

void Actor_SetLookAtYawLimits( actor_t *self, float fAnimYawLimit, float fYawLimit, float fBlendTime )
{
	float fLookAnimYawLimitDifference;
	float fLookYawLimitDifference;

	if ( fAnimYawLimit == self->fLookAtAnimYawLimit && fYawLimit == self->fLookAtYawLimit )
	{
		return;
	}

	fLookAnimYawLimitDifference = fAnimYawLimit - Actor_CurrentLookAtAnimYawMax(self);
	self->fLookAtAnimYawLimit = fAnimYawLimit;

	fLookYawLimitDifference = fYawLimit - Actor_CurrentLookAtYawMax(self);
	self->fLookAtYawLimit = fYawLimit;

	self->iLookAtBlendEndTime = level.time + (int)(fBlendTime * 1000.0f);
	if ( fBlendTime == 0.0f )
	{
		self->fLookAtAnimBlendRate = 9999.0f;
		self->fLookAtLimitBlendRate = 9999.0f;
	}
	else
	{
		float invMs = 0.001f / fBlendTime;
		self->fLookAtAnimBlendRate = fLookAnimYawLimitDifference * invMs;
		self->fLookAtLimitBlendRate = fLookYawLimitDifference * invMs;
	}
}

void Actor_StopLookAt( actor_t *self, float fTurnAccel )
{
	if ( fTurnAccel > 20.0f )
	{
		self->fLookAtTurnAccel = fTurnAccel;
	}

	self->bDoLookAt = qfalse;
}

void Actor_UpdateLookAt( actor_t *self )
{
	float fLookYawLimit;
	float fLookYawTarget;
	float fYawDelta;
	float fYawSpeed;
	float fMaxSpeed;
	float fAnimYawLimit;
	float fFraction;
	float fStraightFraction;
	float fOldFraction;
	vec3_t vEyePosition;
	vec3_t vDelta;
	vec3_t vAngles;
	qboolean bNegativeTarget;
	XAnimTree_s *pAnimTree;

	bNegativeTarget = qfalse;
	if ( !self->bLookAtSetup )
	{
		return;
	}

	if ( (!self->bDoLookAt || self->fLookAtAnimYawLimit == 0.0f || self->fLookAtYawLimit == 0.0f) && self->fLookAtTurnAngle == 0.0f )
	{
		return;
	}

	fLookYawLimit = Actor_CurrentLookAtYawMax(self);
	Sentient_GetEyePosition(self->sentient, vEyePosition);
	VectorSubtract(self->vLookAtPos, vEyePosition, vDelta);
	vectoangles(vDelta, vAngles);

	if ( !self->bDoLookAt || self->fLookAtAnimYawLimit == 0.0f || self->fLookAtYawLimit == 0.0f )
	{
		fLookYawTarget = 0.0f;
	}
	else
	{
		fLookYawTarget = AngleSubtract(self->ent->r.currentAngles[YAW], vAngles[YAW]);
		if ( fLookYawTarget < -fLookYawLimit )
		{
			fLookYawTarget = -fLookYawLimit;
		}
		else if ( fLookYawTarget > fLookYawLimit )
		{
			fLookYawTarget = fLookYawLimit;
		}
	}

	fYawDelta = fLookYawTarget - self->fLookAtTurnAngle;
	if ( fabsf(fYawDelta) < 1.0f )
	{
		self->fLookAtTurnAngle = fLookYawTarget;
		self->fLookAtTurnSpeed = 0.0f;
	}
	else
	{
		fYawSpeed = self->fLookAtTurnSpeed;
		if ( fLookYawTarget < 0.0f || (fLookYawTarget == 0.0f && fYawDelta < 0.0f) )
		{
			bNegativeTarget = qtrue;
			fYawSpeed *= -1.0f;
			fLookYawTarget *= -1.0f;
			fYawDelta *= -1.0f;
		}

		if ( fYawDelta < 0.0f )
		{
			if ( fYawDelta >= fYawSpeed * -0.1f )
			{
				fYawSpeed += fYawSpeed * 0.5f;
				if ( fYawSpeed > -10.0f )
				{
					fYawSpeed = -10.0f;
				}
				else if ( fYawDelta < fYawSpeed * -0.1f )
				{
					fYawSpeed = fYawDelta / -0.1f - 0.1f;
				}
			}
			else
			{
				fYawSpeed -= self->fLookAtTurnAccel * 0.05f;
			}
		}
		else
		{
			if ( fYawSpeed * 0.1f >= fYawDelta )
			{
				fYawSpeed -= fYawSpeed * 0.5f;
				if ( fYawSpeed < 10.0f )
				{
					fYawSpeed = 10.0f;
				}
				else if ( fYawDelta > fYawSpeed * 0.1f )
				{
					fYawSpeed = fYawDelta / 0.1f + 0.1f;
				}
			}
			else
			{
				fYawSpeed += self->fLookAtTurnAccel * 0.05f;
			}
		}

		fMaxSpeed = self->fLookAtTurnAccel * 0.22f;
		if ( fYawSpeed > fMaxSpeed )
		{
			fYawSpeed = fMaxSpeed;
		}

		if ( bNegativeTarget )
		{
			fYawSpeed *= -1.0f;
			fLookYawTarget *= -1.0f;
		}

		self->fLookAtTurnSpeed = fYawSpeed;
		if ( self->fLookAtTurnAngle < fLookYawTarget )
		{
			self->fLookAtTurnAngle += fYawSpeed * 0.05f;
			if ( self->fLookAtTurnAngle >= fLookYawTarget )
			{
				self->fLookAtTurnAngle = fLookYawTarget;
				self->fLookAtTurnSpeed = 0.0f;
			}
		}
		else
		{
			self->fLookAtTurnAngle += fYawSpeed * 0.05f;
			if ( self->fLookAtTurnAngle <= fLookYawTarget )
			{
				self->fLookAtTurnAngle = fLookYawTarget;
				self->fLookAtTurnSpeed = 0.0f;
			}
		}
	}

	pAnimTree = G_GetEntAnimTree(self->ent);
	fAnimYawLimit = Actor_CurrentLookAtAnimYawMax(self);
	fFraction = (self->fLookAtTurnAngle / fAnimYawLimit) * 0.5f;

	if ( fFraction > 1.0f )
	{
		fFraction = 1.0f;
	}
	else if ( fFraction < -1.0f )
	{
		fFraction = -1.0f;
	}

	if ( fFraction > 0.0f )
	{
		fOldFraction = XAnimGetWeight(pAnimTree, self->animLookAtRight);
		if ( fFraction != fOldFraction )
		{
			XAnimSetCompleteGoalWeight(pAnimTree, self->animLookAtRight, fFraction, 0.075f / fabsf(fFraction - fOldFraction), 1.0f, 0, 0, 0);
		}
		fOldFraction = XAnimGetWeight(pAnimTree, self->animLookAtLeft);
		if ( fOldFraction != 0.0f )
		{
			XAnimSetCompleteGoalWeight(pAnimTree, self->animLookAtLeft, 0.0f, 0.075f / fOldFraction, 1.0f, 0, 0, 0);
		}
	}
	else
	{
		fFraction *= -1.0f;
		fOldFraction = XAnimGetWeight(pAnimTree, self->animLookAtLeft);
		if ( fFraction != fOldFraction )
		{
			XAnimSetCompleteGoalWeight(pAnimTree, self->animLookAtLeft, fFraction, 0.075f / fabsf(fFraction - fOldFraction), 1.0f, 0, 0, 0);
		}
		fOldFraction = XAnimGetWeight(pAnimTree, self->animLookAtRight);
		if ( fOldFraction != 0.0f )
		{
			XAnimSetCompleteGoalWeight(pAnimTree, self->animLookAtRight, 0.0f, 0.075f / fOldFraction, 1.0f, 0, 0, 0);
		}
	}

	fStraightFraction = 1.0f - fFraction;
	fOldFraction = XAnimGetWeight(pAnimTree, self->animLookAtStraight);
	if ( fStraightFraction != fOldFraction )
	{
		XAnimSetCompleteGoalWeight(pAnimTree, self->animLookAtStraight, fStraightFraction, 0.075f / fabsf(fStraightFraction - fOldFraction), 1.0f, 0, 0, 0);
	}
}
