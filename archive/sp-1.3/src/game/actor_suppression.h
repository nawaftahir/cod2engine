#pragma once

// Suppression state

struct ai_suppression_t
{
	int iTime;
	sentient_t *pSuppressor;
	vec3_t clipPlane;
	qboolean movementOnly;
};

void Actor_DecaySuppressionLines(actor_t *self);
void Actor_DissociateSuppressor(actor_t *self, sentient_t *pSuppressor);
qboolean Actor_IsSuppressed(actor_t *self);
qboolean Actor_IsMoveSuppressed(actor_t *self);
const int Actor_GetSuppressionPlanes(actor_t *self, vec2_t *vNormalOut, float *fDistOut);
void __fastcall Actor_AddSuppressionLine(actor_t *self, sentient_t *pSuppressor, const float *vStart, const float *vEnd);
