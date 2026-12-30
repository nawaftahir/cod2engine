#include "g_local.h"

static const int __stdcall Actor_PickNewSuppressantEntry( actor_t *self, sentient_t *pSuppressor )
{
	int i;
	int iBest;

	iBest = 0;

	for ( i = 0; i < (int)ARRAY_COUNT( self->Suppressant ); i++ )
	{
		if ( self->Suppressant[i].pSuppressor == pSuppressor )
		{
			return i;
		}

		if ( self->Suppressant[i].iTime < self->Suppressant[iBest].iTime )
		{
			iBest = i;
		}
	}

	return iBest;
}

void __fastcall Actor_AddSuppressionLine( actor_t *self, sentient_t *pSuppressor, const vec3_t vStart, const vec3_t vEnd )
{
	vec3_t vPlane;

	if ( !pSuppressor->ent->client && pSuppressor->eTeam != Sentient_EnemyTeam( self->sentient->eTeam ) )
	{
		return;
	}

	const int iSlot = Actor_PickNewSuppressantEntry( self, pSuppressor );

	self->Suppressant[iSlot].iTime = level.time;
	self->Suppressant[iSlot].pSuppressor = pSuppressor;
	vPlane[0] = vStart[1] - vEnd[1];
	vPlane[1] = vEnd[0] - vStart[0];
	vPlane[2] = vStart[1] * vPlane[1] + vStart[0] * vPlane[0];

	if ( self->ent->r.currentOrigin[1] * vPlane[1] + self->ent->r.currentOrigin[0] * vPlane[0] > vPlane[2] )
	{
		VectorNegate( vPlane, vPlane );
	}

	VectorCopy( vPlane, self->Suppressant[iSlot].clipPlane );

	if ( self->sentient->eTeam == pSuppressor->eTeam )
	{
		self->Suppressant[iSlot].movementOnly = qtrue;
		Actor_ClearPath( self );
	}
}

void Actor_DecaySuppressionLines( actor_t *self )
{
	int i;
	int elapsed;

	for ( i = 0; i < (int)ARRAY_COUNT( self->Suppressant ); i++ )
	{
		elapsed = level.time - self->Suppressant[i].iTime;

		if ( ( self->Suppressant[i].movementOnly && elapsed >= 300 ) || elapsed >= self->iSuppressionWait )
		{
			self->Suppressant[i].iTime = 0;
		}
	}
}

void Actor_DissociateSuppressor( actor_t *self, sentient_t *pSuppressor )
{
	int i;

	for ( i = 0; i < (int)ARRAY_COUNT( self->Suppressant ); i++ )
	{
		if ( self->Suppressant[i].pSuppressor == pSuppressor )
		{
			self->Suppressant[i].iTime = 0;
			self->Suppressant[i].pSuppressor = NULL;
			self->Suppressant[i].movementOnly = qfalse;
		}
	}
}

qboolean Actor_IsSuppressed( actor_t *self )
{
	int i;

	for ( i = 0; i < (int)ARRAY_COUNT( self->Suppressant ); i++ )
	{
		if ( self->Suppressant[i].iTime && !self->Suppressant[i].movementOnly )
		{
			return qtrue;
		}
	}

	return qfalse;
}

qboolean Actor_IsMoveSuppressed( actor_t *self )
{
	int i;

	for ( i = 0; i < (int)ARRAY_COUNT( self->Suppressant ); i++ )
	{
		if ( self->Suppressant[i].iTime && self->Suppressant[i].movementOnly )
		{
			return qtrue;
		}
	}

	return qfalse;
}

const int Actor_GetSuppressionPlanes( actor_t *self, vec2_t *vNormalOut, float *fDistOut )
{
	int i;
	int iCount;

	iCount = 0;

	for ( i = 0; i < (int)ARRAY_COUNT( self->Suppressant ); i++ )
	{
		if ( self->Suppressant[i].iTime )
		{
			vNormalOut[iCount][0] = self->Suppressant[i].clipPlane[0];
			vNormalOut[iCount][1] = self->Suppressant[i].clipPlane[1];
			fDistOut[iCount] = self->Suppressant[i].clipPlane[2];
			iCount++;
		}
	}

	return iCount;
}
