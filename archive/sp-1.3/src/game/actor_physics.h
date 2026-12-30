#pragma once

// Actor movement state

enum aiphys_t
{
	AIPHYS_BAD = 0,
	AIPHYS_NORMAL_ABSOLUTE = 1,
	AIPHYS_NORMAL_RELATIVE = 2,
	AIPHYS_NOCLIP = 3,
	AIPHYS_NOGRAVITY = 4,
	AIPHYS_ZONLY_PHYSICS_RELATIVE = 5
};

struct actor_physics_t
{
	vec3_t vOrigin;
	vec3_t vVelocity;
	unsigned short groundEntNum;
	int iFootstepTimer;
	qboolean bHasGroundPlane;
	float groundplaneSlope;
	int iSurfaceType;
	vec3_t vWishDelta;
	qboolean bIsAlive;
	int iEntNum;
	aiphys_t ePhysicsType;
	float fGravity;
	int iMsec;
	vec3_t vMins;
	vec3_t vMaxs;
	bool prone;
	int iTraceMask;
	int foliageSoundTime;
	int iNumTouch;
	int iTouchEnts[32];
	int iHitEntnum;
	vec2_t vHitOrigin;
	vec2_t vHitNormal;
	byte bStuck;
	byte bDeflected;
};

void AIPhys_FoliageSounds();
void __fastcall Actor_PostPhysics(actor_physics_t *pPhys);
qboolean Actor_Physics(actor_physics_t *pPhys);
