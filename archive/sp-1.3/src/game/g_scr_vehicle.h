#pragma once

// Vehicle info, physics and scr_vehicle_s

#include "g_vehicle_path.h"

struct vehicle_info_t
{
	char name[64];
	short type;
	qboolean steerWheels;
	qboolean texScroll;
	qboolean quadBarrel;
	qboolean bulletDamage;
	qboolean armorPiercingDamage;
	qboolean grenadeDamage;
	qboolean projectileDamage;
	qboolean projectileSplashDamage;
	float texScrollScale;
	float maxSpeed;
	float accel;
	float rotRate;
	float rotAccel;
	float maxBodyPitch;
	float maxBodyRoll;
	float collisionDamage;
	float collisionSpeed;
	float suspensionTravel;
	char turretWeapon[64];
	float turretHorizSpanLeft;
	float turretHorizSpanRight;
	float turretVertSpanUp;
	float turretVertSpanDown;
	float turretRotRate;
	char sndNames[6][64];
	SoundAlias sndIndices[6];
	float engineSndSpeed;
};

struct vehicle_physic_t
{
	vec3_t origin;
	vec3_t prevOrigin;
	vec3_t angles;
	vec3_t prevAngles;
	vec3_t mins;
	vec3_t maxs;
	vec3_t vel;
	vec3_t bodyVel;
	vec3_t rotVel;
	float wheelZVel[6];
	float wheelZPos[6];
	int wheelSurfType[6];
};

struct VehicleTags
{
	int player;
	int detach;
	int popout;
	int body;
	int turret;
	int barrel;
	int flash[4];
	int wheel[6];
};

struct scr_vehicle_s
{
	vehicle_pathpos_t pathPos;
	vehicle_physic_t phys;
	int entNum;
	short infoIdx;
	int flags;
	int team;
	short waitNode;
	float waitSpeed;
	int fireTime;
	int fireBarrel;
	int turretState;
	qboolean drawOnCompass;
	scr_string_t lookAtText0;
	scr_string_t lookAtText1;
	float barrelOffset;
	qboolean barrelBlocked;
	int manualMode;
	float manualSpeed;
	float manualAccel;
	float manualTime;
	float speed;
	qboolean hasTarget;
	int targetEnt;
	vec3_t targetOrigin;
	vec3_t targetOffset;
	vec2_t joltDir;
	float joltTime;
	float joltWave;
	float joltSpeed;
	float joltDecel;
	qboolean playEngineSound;
	int idleSndEnt;
	int engineSndEnt;
	float idleSndLerp;
	float engineSndLerp;
	VehicleTags boneIndex;
	int turretHitNum;
};

qboolean VEH_ParseSpecificField(byte *pStruct, const char *pValue, int fieldType);
void G_ParseScrVehicleInfo();
void G_RestartScrVehicleInfo();
void G_InitScrVehicles();
void G_FreeScrVehicles();
void G_UpdateVehicleTags(gentity_t *ent);
void G_FreeVehicle(gentity_t *ent);
void G_FreeVehicleRefs(gentity_t *ent);
int G_GetVehicleInfoIndex(const char *name);
const char *G_GetVehicleInfoName(short index);
void GScr_GetNumVehicles();
void GScr_PrecacheVehicle();
qboolean G_IsVehicleUsable(gentity_t *ent, gentity_t *player);
gentity_t *G_IsVehicleUnusable(const gentity_t *player);
gentity_t *G_GetPlayerVehicle(const gentity_t *player);
qboolean G_IsVehicleImmune(gentity_t *ent, int mod, int damageFlags);
qboolean G_IsPlayerDrivingVehicle(const gentity_t *player);
int G_GetTankIndex(int entNum);
void G_SaveVehicleInfo(SaveGame *save);
void G_LoadVehicleInfo(SaveGame *save);
void Scr_Vehicle_Touch(gentity_t *pSelf, gentity_t *pOther, qboolean bTouched);
void SP_script_vehicle_collmap(gentity_t *pSelf);
BuiltinMethod ScriptVehicle_GetMethod(const char **pName);
void CMD_VEH_StartPath(scr_entref_t entref);
void CMD_VEH_SetSwitchNode(scr_entref_t entref);
void CMD_VEH_SetWaitNode(scr_entref_t entref);
void CMD_VEH_SetWaitSpeed(scr_entref_t entref);
void CMD_VEH_SetSpeed(scr_entref_t entref);
void CMD_VEH_GetSpeed(scr_entref_t entref);
void CMD_VEH_GetSpeedMPH(scr_entref_t entref);
void CMD_VEH_ResumeSpeed(scr_entref_t entref);
void CMD_VEH_FreeVehicle(scr_entref_t entref);
void CMD_VEH_GetWheelSurface(scr_entref_t entref);
void CMD_VEH_GetVehicleOwner(scr_entref_t entref);
void CMD_VEH_MakeVehicleUsable(scr_entref_t entref);
void CMD_VEH_MakeVehicleUnusable(scr_entref_t entref);
void CMD_VEH_AddVehicleToCompass(scr_entref_t entref);
void CMD_VEH_RemoveVehicleFromCompass(scr_entref_t entref);
void CMD_VEH_SetVehicleLookatText(scr_entref_t entref);
void CMD_VEH_SetVehicleTeam(scr_entref_t entref);
void CMD_VEH_StartEngineSound(scr_entref_t entref);
void CMD_VEH_StopEngineSound(scr_entref_t entref);
void CMD_VEH_IsTurretReady(scr_entref_t entref);
void Scr_Vehicle_Use(gentity_t *pEnt, gentity_t *pOther, gentity_t *pActivator);
void Scr_Vehicle_Controller(const gentity_t *pSelf, int *partBits);
void CMD_VEH_SetTurretTargetVec(scr_entref_t entref);
void CMD_VEH_SetTurretTargetEnt(scr_entref_t entref);
void CMD_VEH_ClearTurretTarget(scr_entref_t entref);
void CMD_VEH_JoltBody(scr_entref_t entref);
void Scr_Vehicle_Die(gentity_t *pSelf, gentity_t *pInflictor, gentity_t *pAttacker, int damage, int mod, int weapon, const float *dir, int hitLoc);
void Scr_Vehicle_Pain(gentity_t *pSelf, gentity_t *pAttacker, int damage, const float *point, int mod, const float *dir, int hitLoc);
void CMD_VEH_FireTurret(scr_entref_t entref);
void G_SpawnVehicle(gentity_t *ent, const char *typeName, qboolean load);
void SP_script_vehicle(gentity_t *pSelf);
void G_SetupScrVehicles();
void CMD_VEH_AttachPath(scr_entref_t entref);
void Scr_Vehicle_Init(gentity_t *pSelf);
qboolean VEH_SlideMove(gentity_t *ent, qboolean gravity);
void Scr_Vehicle_Think(gentity_t *pSelf);
void G_VehiclePopOut( gentity_t *player );
