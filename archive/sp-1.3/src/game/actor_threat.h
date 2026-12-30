#pragma once

// Potential threat direction

struct potential_threat_t
{
	bool isEnabled;
	vec2_t direction;
};

void __fastcall Actor_FlagEnemyUnattackable(actor_t *self);
qboolean __fastcall Actor_CaresAboutInfo(actor_t *self, sentient_t *pOther);
void __fastcall Actor_SetPotentialThreat(potential_threat_t *self, float yaw);
void __fastcall Actor_ClearPotentialThreat(potential_threat_t *self);
bool __fastcall Actor_GetPotentialThreat(potential_threat_t *self, float *potentialThreatDir);
void __fastcall Actor_UpdateThreat(actor_t *self);
void __fastcall Actor_CanAttackAll(actor_t *self);
