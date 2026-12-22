#pragma once

struct EffectPrimitive;

void FX_Free( bool clear );
void FX_Reset();
int FX_Init( bool clear );
bool FX_EffectsActive();
void FX_DrawAll();
void FX_DrawScheduledEffects();
extern int privateEffectActiveCountBolt;
extern int privateEffectActiveCountNonBolt;
extern int effectActiveCountBolt;
extern int effectActiveCountNonBolt;
void FX_CountScheduledEffects();
void FX_AddParticle( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddLine( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddTail( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddCylinder( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddEmitter( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddDecal( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddOrientedParticle( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddFxRunner( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddLight( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddCameraShake( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddFlash( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
void FX_AddCloud( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch );
extern bool g_rendererExists;
extern int initialEffectActiveCountBolt;
extern int initialEffectActiveCountNonBolt;
extern int cullEffectCountNonBolt;
extern int cullEffectCountBolt;
extern int visibleEffectCountNonBolt;
extern int visibleEffectCountBolt;
