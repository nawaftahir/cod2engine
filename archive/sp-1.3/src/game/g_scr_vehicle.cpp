#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "g_local.h"
#include "savememory.h"

#define MAX_SCRIPT_VEHICLES			64
#define MAX_VEHICLE_INFOS			32
#define MAX_VEHICLE_WHEELS			6
#define MAX_VEHICLE_FLASHES			4
#define MAX_VEHICLE_SOUNDS			6

// Vehicle files hold miles per hour, the game uses units per second
#define MPH_TO_UNITS				17.6f

#define VEHICLE_FRAMETIME			0.05f
#define VEHICLE_FRAMES_PER_SEC		20.0f
#define VEHICLE_STEPSIZE			18.0f

// vehicle_info_t->type, the order of s_vehicleTypeNames
enum
{
	VEH_WHEELS_4,
	VEH_TANK,
	VEH_PLANE,
	VEH_BOAT,
	VEH_ARTILLERY,
	NUM_VEHICLE_TYPES
};

// scr_vehicle_t->turretState
enum
{
	VEH_TURRET_STOPPED,
	VEH_TURRET_STOPPING,
	VEH_TURRET_MOVING
};

// vehicle_info_t->sndIndices
enum
{
	VEH_SND_IDLE_LOW,
	VEH_SND_IDLE_HIGH,
	VEH_SND_ENGINE_LOW,
	VEH_SND_ENGINE_HIGH,
	VEH_SND_TURRET_SPIN,
	VEH_SND_TURRET_STOP
};

// scr_vehicle_t->flags
#define VEHFL_PLAYER				0x1
#define VEHFL_ONPATH				0x2

struct VehicleLocalPhysics
{
	trace_t groundTrace;
	qboolean hasGround;
	qboolean onGround;
};

struct VehiclePhysicsBackup
{
	vehicle_pathpos_t pathPos;
	vehicle_physic_t phys;
};

static scr_vehicle_t s_vehicles[MAX_SCRIPT_VEHICLES];
static ALIGNED(128) vehicle_info_t s_vehicleInfos[MAX_VEHICLE_INFOS];
static short s_numVehicleInfos;
// Unused; original name unknown.
int marker_g_scr_vehicle;

static const char *s_vehicleTypeNames[NUM_VEHICLE_TYPES] =
{
	"4 wheel",
	"tank",
	"plane",
	"boat",
	"artillery"
};

static unsigned short *s_wheelTags[MAX_VEHICLE_WHEELS] =
{
	&scr_const.tag_wheel_front_left,
	&scr_const.tag_wheel_front_right,
	&scr_const.tag_wheel_back_left,
	&scr_const.tag_wheel_back_right,
	&scr_const.tag_wheel_middle_left,
	&scr_const.tag_wheel_middle_right
};

static unsigned short *s_flashTags[MAX_VEHICLE_FLASHES] =
{
	&scr_const.tag_flash,
	&scr_const.tag_flash_11,
	&scr_const.tag_flash_2,
	&scr_const.tag_flash_22
};

static VehicleLocalPhysics s_phys;
static VehiclePhysicsBackup s_backup;

static const BuiltinMethodDef s_methods[] =
{
	{ "attachpath", CMD_VEH_AttachPath, 0 },
	{ "startpath", CMD_VEH_StartPath, 0 },
	{ "setswitchnode", CMD_VEH_SetSwitchNode, 0 },
	{ "setwaitnode", CMD_VEH_SetWaitNode, 0 },
	{ "setwaitspeed", CMD_VEH_SetWaitSpeed, 0 },
	{ "setspeed", CMD_VEH_SetSpeed, 0 },
	{ "getspeed", CMD_VEH_GetSpeed, 0 },
	{ "getspeedmph", CMD_VEH_GetSpeedMPH, 0 },
	{ "resumespeed", CMD_VEH_ResumeSpeed, 0 },
	{ "joltbody", CMD_VEH_JoltBody, 0 },
	{ "freevehicle", CMD_VEH_FreeVehicle, 0 },
	{ "getwheelsurface", CMD_VEH_GetWheelSurface, 0 },
	{ "getvehicleowner", CMD_VEH_GetVehicleOwner, 0 },
	{ "startenginesound", CMD_VEH_StartEngineSound, 0 },
	{ "stopenginesound", CMD_VEH_StopEngineSound, 0 },
	{ "makevehicleusable", CMD_VEH_MakeVehicleUsable, 0 },
	{ "makevehicleunusable", CMD_VEH_MakeVehicleUnusable, 0 },
	{ "addvehicletocompass", CMD_VEH_AddVehicleToCompass, 0 },
	{ "removevehiclefromcompass", CMD_VEH_RemoveVehicleFromCompass, 0 },
	{ "setvehiclelookattext", CMD_VEH_SetVehicleLookatText, 0 },
	{ "setvehicleteam", CMD_VEH_SetVehicleTeam, 0 },
	{ "setturrettargetvec", CMD_VEH_SetTurretTargetVec, 0 },
	{ "setturrettargetent", CMD_VEH_SetTurretTargetEnt, 0 },
	{ "clearturrettarget", CMD_VEH_ClearTurretTarget, 0 },
	{ "fireturret", CMD_VEH_FireTurret, 0 },
	{ "isturretready", CMD_VEH_IsTurretReady, 0 }
};

// Field type of the vehicle type name, parsed by VEH_ParseSpecificField
#define VFT_VEHICLE_TYPE			( CSPFT_NUM_BASE_FIELD_TYPES )
#define VFT_NUM_FIELD_TYPES			( CSPFT_NUM_BASE_FIELD_TYPES + 1 )

#define VEH_OFS( x ) ( (size_t)&( (vehicle_info_t *)0 )->x )

static cspField_t s_vehicleFields[] =
{
	{ "type", VEH_OFS(type), VFT_VEHICLE_TYPE },
	{ "steerWheels", VEH_OFS(steerWheels), CSPFT_QBOOLEAN },
	{ "texureScroll", VEH_OFS(texScroll), CSPFT_QBOOLEAN },
	{ "quadBarrel", VEH_OFS(quadBarrel), CSPFT_QBOOLEAN },
	{ "bulletDamage", VEH_OFS(bulletDamage), CSPFT_QBOOLEAN },
	{ "armorPiercingDamage", VEH_OFS(armorPiercingDamage), CSPFT_QBOOLEAN },
	{ "grenadeDamage", VEH_OFS(grenadeDamage), CSPFT_QBOOLEAN },
	{ "projectileDamage", VEH_OFS(projectileDamage), CSPFT_QBOOLEAN },
	{ "projectileSplashDamage", VEH_OFS(projectileSplashDamage), CSPFT_QBOOLEAN },
	{ "texureScrollScale", VEH_OFS(texScrollScale), CSPFT_FLOAT },
	{ "maxSpeed", VEH_OFS(maxSpeed), CSPFT_FLOAT },
	{ "accel", VEH_OFS(accel), CSPFT_FLOAT },
	{ "rotRate", VEH_OFS(rotRate), CSPFT_FLOAT },
	{ "rotAccel", VEH_OFS(rotAccel), CSPFT_FLOAT },
	{ "collisionDamage", VEH_OFS(collisionDamage), CSPFT_FLOAT },
	{ "collisionSpeed", VEH_OFS(collisionSpeed), CSPFT_FLOAT },
	{ "suspensionTravel", VEH_OFS(suspensionTravel), CSPFT_FLOAT },
	{ "maxBodyPitch", VEH_OFS(maxBodyPitch), CSPFT_FLOAT },
	{ "maxBodyRoll", VEH_OFS(maxBodyRoll), CSPFT_FLOAT },
	{ "turretWeapon", VEH_OFS(turretWeapon), CSPFT_STRING },
	{ "turretHorizSpanLeft", VEH_OFS(turretHorizSpanLeft), CSPFT_FLOAT },
	{ "turretHorizSpanRight", VEH_OFS(turretHorizSpanRight), CSPFT_FLOAT },
	{ "turretVertSpanUp", VEH_OFS(turretVertSpanUp), CSPFT_FLOAT },
	{ "turretVertSpanDown", VEH_OFS(turretVertSpanDown), CSPFT_FLOAT },
	{ "turretRotRate", VEH_OFS(turretRotRate), CSPFT_FLOAT },
	{ "lowIdleSnd", VEH_OFS(sndNames[VEH_SND_IDLE_LOW]), CSPFT_STRING },
	{ "highIdleSnd", VEH_OFS(sndNames[VEH_SND_IDLE_HIGH]), CSPFT_STRING },
	{ "lowEngineSnd", VEH_OFS(sndNames[VEH_SND_ENGINE_LOW]), CSPFT_STRING },
	{ "highEngineSnd", VEH_OFS(sndNames[VEH_SND_ENGINE_HIGH]), CSPFT_STRING },
	{ "turretSpinSnd", VEH_OFS(sndNames[VEH_SND_TURRET_SPIN]), CSPFT_STRING },
	{ "turretStopSnd", VEH_OFS(sndNames[VEH_SND_TURRET_STOP]), CSPFT_STRING },
	{ "engineSndSpeed", VEH_OFS(engineSndSpeed), CSPFT_FLOAT }
};

static const vec3_t s_correctSolidDeltas[] =
{
	{ 0, 0, 1 },
	{ -1, 0, 1 },
	{ 0, -1, 1 },
	{ 1, 0, 1 },
	{ 0, 1, 1 },
	{ -1, 0, 0 },
	{ 0, -1, 0 },
	{ 1, 0, 0 },
	{ 0, 1, 0 },
	{ 0, 0, -1 },
	{ -1, 0, -1 },
	{ 0, -1, -1 },
	{ 1, 0, -1 },
	{ 0, 1, -1 },
	{ -1, -1, 1 },
	{ 1, -1, 1 },
	{ 1, 1, 1 },
	{ -1, 1, 1 },
	{ -1, -1, 0 },
	{ 1, -1, 0 },
	{ 1, 1, 0 },
	{ -1, 1, 0 },
	{ -1, -1, -1 },
	{ 1, -1, -1 },
	{ 1, 1, -1 },
	{ -1, 1, -1 }
};

/*
==============
VEH_Strcpy
==============
*/
static void VEH_Strcpy( unsigned char *pMember, const char *pKeyValue )
{
	strcpy((char *)pMember, pKeyValue);
}

/*
==============
VEH_DebugLine
==============
*/
static void VEH_DebugLine( const vec3_t start, const vec3_t end, float r, float g, float b )
{
	vec4_t color;

	Vector4Set(color, r, g, b, 1.0f);

	G_DebugLine(start, end, color, qtrue, 0);
}

/*
==============
VEH_DebugBox
==============
*/
static void VEH_DebugBox( const vec3_t pos, float width, float r, float g, float b )
{
	vec3_t mins;
	vec3_t maxs;
	vec4_t color;
	float half;

	Vector4Set(color, r, g, b, 1.0f);

	half = width * 0.5f;

	mins[0] = -half;
	mins[1] = -half;
	mins[2] = -half;

	maxs[0] = half;
	maxs[1] = half;
	maxs[2] = half;

	G_DebugBox(pos, mins, maxs, 0, color, qtrue, 0);
}

/*
==============
VEH_DebugCapsule
==============
*/
static void VEH_DebugCapsule( const vec3_t pos, float rad, float height, float r, float g, float b )
{
	vec4_t color;
	vec3_t top;
	vec3_t dir;

	color[0] = r;
	color[1] = g;
	color[2] = b;
	color[3] = 1.0f;

	top[0] = pos[0];
	top[1] = pos[1];
	top[2] = pos[2] + height;

	VectorSet(dir, 0, 0, 1);
	G_DebugCircleEx(pos, rad, dir, color, qtrue, 0);

	VectorSet(dir, 0, 0, 1);
	G_DebugCircleEx(top, rad, dir, color, qtrue, 0);
}

/*
==============
VEH_ParseSpecificField
==============
*/
qboolean VEH_ParseSpecificField( byte *pStruct, const char *pValue, int fieldType )
{
	vehicle_info_t *info;
	int i;

	info = (vehicle_info_t *)pStruct;

	switch ( fieldType )
	{
	case VFT_VEHICLE_TYPE:
		for ( i = 0; i < NUM_VEHICLE_TYPES; i++ )
		{
			if ( !stricmp(pValue, s_vehicleTypeNames[i]) )
			{
				info->type = i;
				break;
			}
		}

		if ( i == NUM_VEHICLE_TYPES )
		{
			Com_Error(ERR_DROP, "\x15" "Unknown vehicle type [s]\n", pValue);
		}
		break;

	default:
		Com_Error(ERR_DROP, "\x15" "Bad vehicle field type %i\n", fieldType);
		return qfalse;
	}

	return qtrue;
}

/*
==============
VEH_GetVehicle
==============
*/
static gentity_t *VEH_GetVehicle( int entNum )
{
	gentity_t *ent;

	ent = &g_entities[entNum];

	if ( ent->classname != scr_const.script_vehicle )
	{
		Scr_Error(va("entity %i is not a script_vehicle\n", entNum));
	}

	if ( !ent->scr_vehicle )
	{
		Scr_Error(va("entity %i doesn't have a script_vehicle\n", entNum));
	}

	return ent;
}

/*
==============
GScr_GetVehicle
==============
*/
static gentity_t *GScr_GetVehicle( scr_entref_t entref )
{
	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		return VEH_GetVehicle(entref.entnum);
	}

	Scr_ObjectError("not an entity");
	return NULL;
}

/*
==============
G_LoadVehicle
==============
*/
static int G_LoadVehicle( const char *name )
{
	char fileName[64];
	char buffer[0x2000];
	const char *magic;
	fileHandle_t fileHandle;
	vehicle_info_t *info;
	int fileLen;
	int len;
	int index;
	int i;

	magic = "VEHICLEFILE";
	len = strlen(magic);

	sprintf(fileName, "vehicles/%s", name);

	fileLen = FS_FOpenFileByMode(fileName, &fileHandle, FS_READ);

	if ( fileLen < 0 )
	{
		Com_Error(ERR_DROP, "\x15" "Could not load vehicle file [%s]\n", fileName);
	}

	FS_Read(buffer, len, fileHandle);
	buffer[len] = 0;

	if ( strncmp(buffer, magic, len) )
	{
		Com_Error(ERR_DROP, "\x15" "File [%s] is not a vehicle file\n", fileName);
	}

	if ( fileLen - len >= (int)sizeof(buffer) )
	{
		Com_Error(ERR_DROP, "\x15" "Vehicle file [%s] is to big\n", fileName);
	}

	fileLen -= len;

	FS_Read(buffer, fileLen, fileHandle);
	buffer[fileLen] = 0;
	FS_FCloseFile(fileHandle);

	if ( strchr(buffer, '\"') || strchr(buffer, ';') )
	{
		Com_Error(ERR_DROP, "\x15" "Vehicle file [%s] is not valid\n", fileName);
	}

	index = s_numVehicleInfos;
	info = &s_vehicleInfos[index];

	memset(info, 0, sizeof(*info));
	strcpy(info->name, name);

	if ( !ParseConfigStringToStruct((unsigned char *)info, s_vehicleFields, ARRAY_COUNT(s_vehicleFields), buffer, VFT_NUM_FIELD_TYPES, VEH_ParseSpecificField, VEH_Strcpy) )
	{
		return -1;
	}

	info->accel *= MPH_TO_UNITS;
	info->collisionSpeed *= MPH_TO_UNITS;
	info->maxSpeed *= MPH_TO_UNITS;
	info->engineSndSpeed *= MPH_TO_UNITS;

	for ( i = 0; i < MAX_VEHICLE_SOUNDS; i++ )
	{
		if ( info->sndNames[i][0] )
		{
			info->sndIndices[i] = G_SoundAliasIndexPermanent(info->sndNames[i]);
		}
		else
		{
			info->sndIndices[i] = 0;
		}
	}

	s_numVehicleInfos++;

	return index;
}

/*
==============
VEH_GetVehicleInfo
==============
*/
static int VEH_GetVehicleInfo( const char *name )
{
	int i;

	if ( !name || !name[0] )
	{
		return -1;
	}

	for ( i = 0; i < s_numVehicleInfos; i++ )
	{
		if ( !stricmp(name, s_vehicleInfos[i].name) )
		{
			return i;
		}
	}

	i = G_LoadVehicle(name);

	if ( i >= 0 )
	{
		return i;
	}

	Com_Printf("^3WARNING: couldn't find vehicle info for '%s', attempting to use 'defaultvehicle'.\n", name);

	for ( i = 0; i < s_numVehicleInfos; i++ )
	{
		if ( !stricmp("defaultvehicle", s_vehicleInfos[i].name) )
		{
			return i;
		}
	}

	i = G_LoadVehicle("defaultvehicle");

	if ( i >= 0 )
	{
		return i;
	}

	Com_Error(ERR_DROP, "\x15" "Cannot find vehicle info for 'defaultvehicle'. This is a default vehicle info that you should have.\n");
	return -1;
}

/*
==============
VEH_GetCollMap
==============
*/
static gentity_t *VEH_GetCollMap( const char *modelname )
{
	gentity_t *ent;
	int i;

	for ( i = 0; i < level.num_entities; i++ )
	{
		ent = &g_entities[i];

		if ( !ent->r.inuse )
		{
			continue;
		}

		if ( ent->classname != scr_const.script_vehicle_collmap )
		{
			continue;
		}

		if ( !stricmp(SL_ConvertToString(ent->targetname), modelname) )
		{
			return ent;
		}
	}

	return NULL;
}

/*
==============
VEH_GetWheelOrigin
==============
*/
static void VEH_GetWheelOrigin( gentity_t *ent, int idx, vec3_t origin )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	DObjAnimMat *mtx;

	veh = ent->scr_vehicle;
	phys = &veh->phys;

	if ( veh->boneIndex.wheel[idx] < 0 )
	{
		Com_Error(ERR_DROP, "\x15" "Script vehicle [%s] needs [%s]\n", SL_ConvertToString(ent->targetname), SL_ConvertToString(*s_wheelTags[idx]));
	}

	mtx = G_DObjGetLocalBoneIndexMatrix(ent, veh->boneIndex.wheel[idx]);
	VectorCopy(mtx->trans, origin);

	if ( !(veh->flags & VEHFL_ONPATH) && (veh->flags & VEHFL_PLAYER) )
	{
		if ( Vec3LengthSq(origin) > phys->maxs[0] * phys->maxs[0] )
		{
			Vec3Normalize(origin);
			VectorScale(origin, phys->maxs[0] - 2.0f, origin);
		}
	}
}

/*
==============
VEH_SetPosition
==============
*/
static void VEH_SetPosition( gentity_t *ent, const vec3_t origin, const vec3_t angles )
{
	scr_vehicle_t *veh;
	gentity_t *sndEnt;

	veh = ent->scr_vehicle;

	if ( VectorCompare(ent->r.currentOrigin, origin) && VectorCompare(ent->s.pos.trBase, origin)
		&& VectorCompare(ent->r.currentAngles, angles) && VectorCompare(ent->s.apos.trBase, angles) )
	{
		return;
	}

	G_SetOrigin(ent, origin);
	G_SetAngle(ent, angles);
	ent->s.pos.trType = TR_INTERPOLATE;
	ent->s.apos.trType = TR_INTERPOLATE;
	SV_LinkEntity(ent);

	if ( veh->idleSndEnt != ENTITYNUM_NONE )
	{
		sndEnt = &g_entities[veh->idleSndEnt];
		G_SetOrigin(sndEnt, origin);
		G_SetAngle(sndEnt, angles);
		sndEnt->s.pos.trType = TR_INTERPOLATE;
		sndEnt->s.apos.trType = TR_INTERPOLATE;
		SV_LinkEntity(sndEnt);
	}

	if ( veh->engineSndEnt != ENTITYNUM_NONE )
	{
		sndEnt = &g_entities[veh->engineSndEnt];
		G_SetOrigin(sndEnt, origin);
		G_SetAngle(sndEnt, angles);
		sndEnt->s.pos.trType = TR_INTERPOLATE;
		sndEnt->s.apos.trType = TR_INTERPOLATE;
		SV_LinkEntity(sndEnt);
	}
}

/*
==============
VEH_DObjHasRequiredTags
==============
*/
static bool VEH_DObjHasRequiredTags( gentity_t *ent, int infoIdx )
{
	vehicle_info_t *info;
	int numWheels;
	int i;

	info = &s_vehicleInfos[infoIdx];

	if ( info->type == VEH_WHEELS_4 || info->type == VEH_TANK )
	{
		numWheels = info->type == VEH_WHEELS_4 ? 4 : MAX_VEHICLE_WHEELS;

		for ( i = 0; i < numWheels; i++ )
		{
			if ( SV_DObjGetBoneIndex(ent, *s_wheelTags[i]) < 0 )
			{
				return false;
			}
		}
	}

	return true;
}

/*
==============
VEH_InitModelAndValidateTags
==============
*/
static void VEH_InitModelAndValidateTags( gentity_t *ent, int *infoIdx )
{
	int defaultIdx;
	bool isDefault;

	defaultIdx = VEH_GetVehicleInfo("defaultvehicle");
	isDefault = false;

	if ( *infoIdx == defaultIdx )
	{
		isDefault = true;
		G_SetModel(ent, "xmodel/defaultvehicle");
		*infoIdx = defaultIdx;
	}
	else if ( ent->model && G_XModelBad(ent->model) )
	{
		isDefault = true;
		G_OverrideModel(ent->model, "xmodel/defaultvehicle");
		*infoIdx = defaultIdx;
	}

	G_DObjUpdate(ent);

	if ( VEH_DObjHasRequiredTags(ent, *infoIdx) )
	{
		return;
	}

	if ( isDefault )
	{
		Com_Error(ERR_DROP, "^1ERROR: default vehicle is missing a required tag!");
	}

	Com_Printf("^3WARNING: vehicle '%s' is missing a required tag! switching to default vehicle model and info.\n", G_ModelName(ent->model));

	G_SetModel(ent, "xmodel/defaultvehicle");
	*infoIdx = defaultIdx;
	G_DObjUpdate(ent);

	if ( !VEH_DObjHasRequiredTags(ent, *infoIdx) )
	{
		Com_Error(ERR_DROP, "^1ERROR: default vehicle is missing a required tag!");
	}
}

/*
==============
VEH_InitEntity
==============
*/
static void VEH_InitEntity( gentity_t *ent, scr_vehicle_t *veh, int infoIdx )
{
	vehicle_info_t *info;

	info = &s_vehicleInfos[infoIdx];
	ent->handler = ENT_HANDLER_VEHICLE_INIT;
	ent->r.svFlags = SVF_MODEL;
	ent->r.contents = CONTENTS_CLIPSHOT | CONTENTS_MISSILECLIP;

	if ( ent->spawnflags & 1 )
	{
		ent->r.contents |= CONTENTS_DONOTENTER;
	}

	ent->s.eType = ET_VEHICLE;
	ent->s.eFlags = 0;
	ent->s.pos.trType = TR_INTERPOLATE;
	ent->s.apos.trType = TR_INTERPOLATE;
	ent->s.time = 0;
	ent->s.time2 = 0;
	ent->s.loopSound = 0;
	ent->s.weapon = G_GetWeaponIndexForName(info->turretWeapon);
	ent->s.leanf = 0;

	if ( info->type == VEH_TANK )
	{
		ent->s.eFlags |= 0x10000;
	}

	VectorClear(ent->s.origin2);
	VectorClear(ent->s.angles2);

	ent->scr_vehicle = veh;
	ent->nextthink = level.time + 50;
	ent->takedamage = qtrue;
	ent->active = qtrue;
	ent->clipmask = CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_VEHICLECLIP | CONTENTS_PLAYERCLIP | CONTENTS_UNKNOWN;
	ent->flags |= FL_DYNAMICPATH;

	SV_DObjGetBounds(ent, ent->r.mins, ent->r.maxs);

	SV_LinkEntity(ent);
}

/*
==============
VEH_InitPhysics
==============
*/
static void VEH_InitPhysics( gentity_t *ent )
{
	vehicle_physic_t *phys;
	int i;

	phys = &ent->scr_vehicle->phys;

	VectorCopy(ent->r.currentOrigin, phys->origin);
	VectorCopy(ent->r.currentOrigin, phys->prevOrigin);
	VectorCopy(ent->r.currentAngles, phys->angles);
	VectorCopy(ent->r.currentAngles, phys->prevAngles);

	VectorClear(phys->mins);
	VectorClear(phys->maxs);
	VectorClear(phys->vel);
	VectorClear(phys->bodyVel);
	VectorClear(phys->rotVel);

	for ( i = 0; i < MAX_VEHICLE_WHEELS; i++ )
	{
		phys->wheelZVel[i] = 0;
		phys->wheelZPos[i] = 0;
		phys->wheelSurfType[i] = 0;
	}
}

/*
==============
VEH_InitVehicle
==============
*/
static void VEH_InitVehicle( gentity_t *ent, scr_vehicle_t *veh, int infoIdx )
{
	vehicle_info_t *info;

	info = &s_vehicleInfos[infoIdx];
	G_VehInitPathPos(&veh->pathPos);
	VEH_InitPhysics(ent);

	veh->entNum = ent->s.number;
	veh->infoIdx = infoIdx;
	veh->waitNode = -1;
	veh->waitSpeed = -1;
	veh->fireTime = 0;
	veh->fireBarrel = 0;
	veh->turretState = VEH_TURRET_STOPPED;
	veh->drawOnCompass = qfalse;
	veh->lookAtText0 = 0;
	veh->lookAtText1 = 0;
	veh->barrelOffset = 0;
	veh->barrelBlocked = qfalse;
	veh->manualMode = 0;
	veh->manualSpeed = 0;
	veh->manualAccel = 0;
	veh->manualTime = 0;
	veh->speed = 0;
	veh->hasTarget = qfalse;
	veh->targetEnt = ENTITYNUM_NONE;
	VectorClear(veh->targetOrigin);
	VectorClear(veh->targetOffset);
	veh->joltDir[0] = 0;
	veh->joltDir[1] = 0;
	veh->joltTime = 0;
	veh->joltWave = 0;
	veh->joltSpeed = 0;
	veh->joltDecel = 0;
	veh->playEngineSound = qtrue;
	veh->idleSndEnt = ENTITYNUM_NONE;
	veh->engineSndEnt = ENTITYNUM_NONE;
	veh->idleSndLerp = 0;
	veh->engineSndLerp = 0;
	veh->turretHitNum = 0;

	if ( info->sndIndices[VEH_SND_IDLE_LOW] && info->sndIndices[VEH_SND_IDLE_HIGH] )
	{
		veh->idleSndEnt = G_SpawnSoundBlend()->s.number;
	}

	if ( info->sndIndices[VEH_SND_ENGINE_LOW] && info->sndIndices[VEH_SND_ENGINE_HIGH] )
	{
		veh->engineSndEnt = G_SpawnSoundBlend()->s.number;
	}

	VEH_SetPosition(ent, ent->r.currentOrigin, ent->r.currentAngles);
}

/*
==============
VEH_SetupCollmap
==============
*/
static void VEH_SetupCollmap( gentity_t *ent )
{
	gentity_t *collmap;

	collmap = VEH_GetCollMap(G_ModelName(ent->model));

	if ( !collmap )
	{
		return;
	}

	if ( !collmap->s.index.brushmodel )
	{
		Com_Printf("WARNING: Cannot use empty vehicle collmap for [%s]\n", G_ModelName(ent->model));
		return;
	}

	ent->s.index.brushmodel = collmap->s.index.brushmodel;
	SV_SetBrushModel(ent);

	ent->r.contents = CONTENTS_UNKNOWN;

	if ( ent->spawnflags & 1 )
	{
		ent->r.contents |= CONTENTS_DONOTENTER;
	}
}

/*
==============
VEH_JoltBody
==============
*/
static void VEH_JoltBody( gentity_t *ent, const vec3_t dir, float intensity, float speedFrac, float decel )
{
	scr_vehicle_t *veh;
	vehicle_info_t *info;
	vec3_t axis[3];

	veh = ent->scr_vehicle;
	info = &s_vehicleInfos[veh->infoIdx];

	intensity = I_fclamp(intensity, 0, 1);

	AnglesToAxis(veh->phys.angles, axis);

	veh->joltDir[0] = DotProduct(axis[0], dir);
	veh->joltDir[1] = -DotProduct(axis[1], dir);
	veh->joltTime = 1;
	veh->joltWave = 0;

	Vec2Normalize(veh->joltDir);

	veh->joltDir[0] = veh->joltDir[0] * (intensity * info->maxBodyPitch);
	veh->joltDir[1] = veh->joltDir[1] * (intensity * info->maxBodyRoll);
	veh->joltSpeed = speedFrac * veh->speed;
	veh->joltDecel = decel;
}

/*
==============
VEH_CalcAccel
==============
*/
static void VEH_CalcAccel( gentity_t *ent, const char *move, vec3_t bodyAccel, vec3_t rotAccel )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;
	gentity_t *player;
	vec3_t tgtVel;
	float maxSpeed;
	float accel;
	float xAccel;
	float yAccel;
	int i;

	veh = ent->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	if ( veh->joltTime > 0.0 )
	{
		maxSpeed = veh->joltSpeed;
		accel = veh->joltDecel;
	}
	else
	{
		maxSpeed = info->maxSpeed;
		accel = info->accel;
	}

	xAccel = I_fabs(move[0]) * (1.0f / 127.0f);
	yAccel = I_fabs(move[1]) * (1.0f / 127.0f);

	if ( move[0] > 0 )
	{
		tgtVel[0] = (accel * VEHICLE_FRAMETIME + phys->bodyVel[0]) * xAccel;
	}
	else if ( move[0] < 0 )
	{
		tgtVel[0] = (phys->bodyVel[0] - accel * VEHICLE_FRAMETIME) * xAccel;
	}
	else
	{
		tgtVel[0] = 0;
	}

	tgtVel[1] = 0;
	tgtVel[2] = phys->bodyVel[2];

	for ( i = 0; i < 3; i++ )
	{
		tgtVel[i] = I_fclamp(tgtVel[i], -maxSpeed, maxSpeed);
		bodyAccel[i] = (tgtVel[i] - phys->bodyVel[i]) / VEHICLE_FRAMETIME;
		bodyAccel[i] = I_fclamp(bodyAccel[i], -accel, accel);
	}

	if ( move[2] > 0 )
	{
		player = &g_entities[ent->r.ownerNum];

		tgtVel[1] = AngleSubtract(player->client->ps.viewangles[1], phys->prevAngles[1]) / VEHICLE_FRAMETIME;
		tgtVel[1] = I_fclamp(tgtVel[1], -info->rotRate, info->rotRate);
		rotAccel[1] = (tgtVel[1] - phys->rotVel[1]) / VEHICLE_FRAMETIME;
	}
	else
	{
		float tgtRotVel;

		if ( move[1] < 0 )
		{
			tgtRotVel = (info->rotAccel * VEHICLE_FRAMETIME + phys->rotVel[1]) * yAccel;
		}
		else if ( move[1] > 0 )
		{
			tgtRotVel = (phys->rotVel[1] - info->rotAccel * VEHICLE_FRAMETIME) * yAccel;
		}
		else
		{
			tgtRotVel = 0;
		}

		tgtRotVel = I_fclamp(tgtRotVel, -info->rotRate, info->rotRate);
		rotAccel[1] = (tgtRotVel - phys->rotVel[1]) / VEHICLE_FRAMETIME;
		rotAccel[1] = I_fclamp(rotAccel[1], -info->rotAccel, info->rotAccel);
	}

	rotAccel[0] = (0 - phys->rotVel[0]) / VEHICLE_FRAMETIME;
	rotAccel[0] = I_fclamp(rotAccel[0], -info->rotAccel, info->rotAccel);

	rotAccel[2] = (0 - phys->rotVel[2]) / VEHICLE_FRAMETIME;
	rotAccel[2] = I_fclamp(rotAccel[2], -info->rotAccel, info->rotAccel);
}

/*
==============
VEH_ClipVelocity
==============
*/
static void VEH_ClipVelocity( const vec3_t in, const vec3_t normal, vec3_t out )
{
	float backoff;

	if ( normal[2] >= 0.7f && in[0] * in[0] + in[1] * in[1] >= in[2] * in[2] )
	{
		// Follow the slope without losing speed
		out[2] = -(in[0] * normal[0]) - normal[1] * in[1];
		out[0] = in[0] * normal[2];
		out[1] = in[1] * normal[2];
		return;
	}

	backoff = DotProduct(in, normal);

	if ( backoff < 0 )
	{
		backoff *= 1.01f;
	}
	else
	{
		backoff *= 1.0f / 1.01f;
	}

	out[0] = in[0] - backoff * normal[0];
	out[1] = in[1] - backoff * normal[1];
	out[2] = in[2] - backoff * normal[2];
}

/*
==============
VEH_CorrectAllSolid
==============
*/
static qboolean VEH_CorrectAllSolid( gentity_t *ent, trace_t *trace )
{
	vehicle_physic_t *phys;
	vec3_t point;
	unsigned int i;

	phys = &ent->scr_vehicle->phys;

	for ( i = 0; i < ARRAY_COUNT(s_correctSolidDeltas); i++ )
	{
		VectorAdd(phys->origin, s_correctSolidDeltas[i], point);
		G_TraceCapsule(trace, point, phys->mins, phys->maxs, point, ent->s.number, ent->clipmask);

		if ( !trace->startsolid )
		{
			VectorCopy(point, phys->origin);
			point[2] -= 1.0f;

			G_TraceCapsule(trace, phys->origin, phys->mins, phys->maxs, point, ent->s.number, ent->clipmask);
			s_phys.groundTrace = *trace;
			Vec3Lerp(phys->origin, point, trace->fraction, phys->origin);

			return qtrue;
		}
	}

	return qfalse;
}

/*
==============
VEH_GroundTrace
==============
*/
static void VEH_GroundTrace( gentity_t *ent )
{
	vehicle_physic_t *phys;
	vec3_t start;
	vec3_t point;
	trace_t trace;

	phys = &ent->scr_vehicle->phys;

	VectorCopy(phys->origin, start);
	start[2] += 0.25f;

	VectorCopy(phys->origin, point);
	point[2] -= 0.25f;

	G_TraceCapsule(&trace, start, phys->mins, phys->maxs, point, ent->s.number, ent->clipmask);

	s_phys.groundTrace = trace;
	s_phys.hasGround = qfalse;
	s_phys.onGround = qfalse;

	if ( trace.allsolid && !VEH_CorrectAllSolid(ent, &trace) )
	{
		return;
	}

	if ( trace.fraction == 1.0f )
	{
		return;
	}

	if ( phys->vel[2] > 0 && DotProduct(phys->vel, trace.normal) > 10.0f )
	{
		return;
	}

	if ( trace.normal[2] < 0.7f )
	{
		s_phys.hasGround = qtrue;
		return;
	}

	s_phys.hasGround = qtrue;
	s_phys.onGround = qtrue;
}

/*
==============
VEH_SlideMove
==============
*/
qboolean VEH_SlideMove( gentity_t *ent, qboolean gravity )
{
	vehicle_physic_t *phys;
	trace_t trace;
	vec3_t planes[5];
	vec3_t clipVel;
	vec3_t endVel;
	vec3_t endClipVel;
	vec3_t end;
	vec3_t dir;
	float timeLeft;
	float dot;
	int bumpCount;
	int numPlanes;
	int i;
	int j;
	int k;

	phys = &ent->scr_vehicle->phys;
	timeLeft = VEHICLE_FRAMETIME;

	VectorCopy(phys->vel, endVel);

	if ( gravity )
	{
		endVel[2] -= 40.0f;
		phys->vel[2] = (phys->vel[2] + endVel[2]) * 0.5f;

		if ( s_phys.hasGround )
		{
			VEH_ClipVelocity(phys->vel, s_phys.groundTrace.normal, phys->vel);
		}
	}

	if ( s_phys.hasGround )
	{
		numPlanes = 1;
		VectorCopy(s_phys.groundTrace.normal, planes[0]);
	}
	else
	{
		numPlanes = 0;
	}

	Vec3NormalizeTo(phys->vel, planes[numPlanes]);
	numPlanes++;

	for ( bumpCount = 0; bumpCount < 4; bumpCount++ )
	{
		VectorMA(phys->origin, timeLeft, phys->vel, end);
		G_TraceCapsule(&trace, phys->origin, phys->mins, phys->maxs, end, ent->s.number, ent->clipmask);

		if ( trace.startsolid )
		{
			phys->vel[2] = 0;
			return qtrue;
		}

		if ( trace.fraction > 0 )
		{
			Vec3Lerp(phys->origin, end, trace.fraction, phys->origin);
		}

		if ( trace.fraction == 1.0f )
		{
			break;
		}

		timeLeft -= timeLeft * trace.fraction;

		if ( numPlanes >= 5 )
		{
			VectorClear(phys->vel);
			return qtrue;
		}

		for ( i = 0; i < numPlanes; i++ )
		{
			if ( DotProduct(planes[i], trace.normal) > 0.99f )
			{
				VectorAdd(trace.normal, phys->vel, phys->vel);
				break;
			}
		}

		if ( i < numPlanes )
		{
			continue;
		}

		VectorCopy(trace.normal, planes[numPlanes]);
		numPlanes++;

		for ( i = 0; i < numPlanes; i++ )
		{
			if ( DotProduct(planes[i], phys->vel) >= 0.1f )
			{
				continue;
			}

			VEH_ClipVelocity(phys->vel, planes[i], clipVel);
			VEH_ClipVelocity(endVel, planes[i], endClipVel);

			for ( j = 0; j < numPlanes; j++ )
			{
				if ( j == i )
				{
					continue;
				}

				if ( ( clipVel[0] * planes[j][0] + clipVel[2] * planes[j][2] ) + clipVel[1] * planes[j][1] >= 0.1f )
				{
					continue;
				}

				VEH_ClipVelocity(clipVel, planes[j], clipVel);
				VEH_ClipVelocity(endClipVel, planes[j], endClipVel);

				if ( DotProduct(clipVel, planes[i]) >= 0 )
				{
					continue;
				}

				// Slide along the crease of the two planes
				Vec3Cross(planes[i], planes[j], dir);
				Vec3Normalize(dir);
				dot = DotProduct(dir, phys->vel);
				VectorScale(dir, dot, clipVel);

				Vec3Cross(planes[i], planes[j], dir);
				Vec3Normalize(dir);
				dot = DotProduct(dir, endVel);
				VectorScale(dir, dot, endClipVel);

				for ( k = 0; k < numPlanes; k++ )
				{
					if ( k == i || k == j )
					{
						continue;
					}

					if ( clipVel[0] * planes[k][0] + clipVel[2] * planes[k][2] + clipVel[1] * planes[k][1] >= 0.1f )
					{
						continue;
					}

					VectorClear(phys->vel);
					return qtrue;
				}
			}

			VectorCopy(clipVel, phys->vel);
			VectorCopy(endClipVel, endVel);
			break;
		}
	}

	if ( gravity )
	{
		VectorCopy(endVel, phys->vel);
	}

	return bumpCount != 0;
}

/*
==============
VEH_StepSlideMove
==============
*/
static void VEH_StepSlideMove( gentity_t *ent, qboolean gravity )
{
	vehicle_physic_t *phys;
	vec3_t startOrigin;
	vec3_t up;
	vec3_t endpos;
	vec3_t startVel;
	vec3_t down;
	trace_t trace;

	phys = &ent->scr_vehicle->phys;

	VectorCopy(phys->origin, startOrigin);
	VectorCopy(phys->vel, startVel);

	if ( !VEH_SlideMove(ent, gravity) )
	{
		return;
	}

	VectorCopy(startOrigin, down);
	down[2] -= VEHICLE_STEPSIZE;

	G_TraceCapsule(&trace, startOrigin, phys->mins, phys->maxs, down, ent->s.number, ent->clipmask);

	// Never step up while still going up
	if ( phys->vel[2] > 0 && (trace.fraction == 1.0f || trace.normal[2] < 0.7f) )
	{
		return;
	}

	VectorCopy(startOrigin, up);
	up[2] += VEHICLE_STEPSIZE;

	G_TraceCapsule(&trace, startOrigin, phys->mins, phys->maxs, up, ent->s.number, ent->clipmask);

	if ( trace.startsolid )
	{
		return;
	}

	Vec3Lerp(startOrigin, up, trace.fraction, endpos);
	VectorCopy(endpos, phys->origin);
	VectorCopy(startVel, phys->vel);

	VEH_SlideMove(ent, gravity);

	VectorCopy(phys->origin, down);
	down[2] = phys->origin[2] + (startOrigin[2] - endpos[2]);

	G_TraceCapsule(&trace, phys->origin, phys->mins, phys->maxs, down, ent->s.number, ent->clipmask);

	if ( !trace.startsolid )
	{
		Vec3Lerp(phys->origin, down, trace.fraction, phys->origin);
	}

	if ( trace.fraction < 1.0f )
	{
		VEH_ClipVelocity(phys->vel, trace.normal, phys->vel);
	}
}

/*
==============
VEH_GroundMove
==============
*/
static void VEH_GroundMove( gentity_t *ent )
{
	vehicle_physic_t *phys;
	vec3_t dir;
	float speed;

	phys = &ent->scr_vehicle->phys;

	VectorCopy(phys->vel, dir);
	speed = Vec3Length(phys->vel);

	VEH_ClipVelocity(phys->vel, s_phys.groundTrace.normal, phys->vel);

	if ( DotProduct(phys->vel, dir) > 0 )
	{
		Vec3Normalize(phys->vel);
		VectorScale(phys->vel, speed, phys->vel);
	}

	if ( phys->vel[0] != 0 || phys->vel[1] != 0 )
	{
		VEH_StepSlideMove(ent, qfalse);
	}
}

/*
==============
VEH_AirMove
==============
*/
static void VEH_AirMove( gentity_t *ent )
{
	vehicle_physic_t *phys;

	phys = &ent->scr_vehicle->phys;

	if ( s_phys.hasGround )
	{
		VEH_ClipVelocity(phys->vel, s_phys.groundTrace.normal, phys->vel);
	}

	VEH_StepSlideMove(ent, qtrue);
}

/*
==============
VEH_GroundPlant
==============
*/
static void VEH_GroundPlant( gentity_t *ent, qboolean gravity )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;
	trace_t trace;
	vec3_t wheelPos[MAX_VEHICLE_WHEELS];
	vec3_t traceStart;
	vec3_t traceEnd;
	vec3_t hitPos;
	vec3_t temp;
	vec3_t pt1;
	vec3_t pt2;
	vec3_t axis[4];
	vec3_t angles;
	vec3_t right;
	vec3_t forward;
	vec4_t plane;
	vec3_t proj[4];
	float dist;
	int contents;
	int numWheels;
	int i;

	veh = ent->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	numWheels = info->type == VEH_WHEELS_4 ? 4 : MAX_VEHICLE_WHEELS;
	contents = CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_VEHICLECLIP;

	if ( veh->flags & VEHFL_PLAYER )
	{
		contents |= CONTENTS_PLAYERCLIP;
	}

	VectorSet(axis[3], phys->origin[0], phys->origin[1], phys->prevOrigin[2]);
	AnglesToAxis(phys->angles, axis);

	for ( i = 0; i < numWheels; i++ )
	{
		VEH_GetWheelOrigin(ent, i, temp);
		MatrixTransformVector43(temp, axis, hitPos);

		if ( g_vehicleDebug->current.boolean )
		{
			VEH_DebugBox(hitPos, 4, 1, 0, 0);
		}

		VectorCopy(hitPos, traceStart);
		traceStart[2] += 64.0f;

		VectorCopy(hitPos, traceEnd);
		traceEnd[2] -= 256.0f;

		if ( g_vehicleDebug->current.boolean )
		{
			VEH_DebugLine(traceStart, traceEnd, 0, 0, 1);
		}

		G_TraceCapsule(&trace, traceStart, vec3_origin, vec3_origin, traceEnd, ent->s.number, contents);

		if ( trace.fraction < 1.0f )
		{
			Vec3Lerp(traceStart, traceEnd, trace.fraction, hitPos);
			phys->wheelSurfType[i] = SURF_TYPEINDEX(trace.surfaceFlags);
		}
		else
		{
			VectorCopy(traceEnd, hitPos);
			phys->wheelSurfType[i] = 0;
		}

		if ( gravity )
		{
			phys->wheelZVel[i] -= 40.0f;
			phys->wheelZPos[i] += phys->wheelZVel[i] * VEHICLE_FRAMETIME;

			if ( phys->wheelZPos[i] < hitPos[2] )
			{
				phys->wheelZPos[i] = hitPos[2];
				phys->wheelZVel[i] = 0;
			}
		}
		else
		{
			phys->wheelZPos[i] = hitPos[2];
			phys->wheelZVel[i] = 0;
		}

		wheelPos[i][0] = hitPos[0];
		wheelPos[i][1] = hitPos[1];
		wheelPos[i][2] = phys->wheelZPos[i];

		if ( g_vehicleDebug->current.boolean )
		{
			VEH_DebugBox(wheelPos[i], 4, 0, 1, 0);
		}
	}

	// Wheels are front left, front right, back left, back right
	VectorAdd(wheelPos[1], wheelPos[3], pt1);
	VectorAdd(wheelPos[2], wheelPos[0], pt2);
	VectorScale(pt1, 0.5f, pt1);
	VectorScale(pt2, 0.5f, pt2);
	VectorSubtract(pt1, pt2, right);
	Vec3Normalize(right);

	VectorAdd(wheelPos[1], wheelPos[0], pt1);
	VectorAdd(wheelPos[2], wheelPos[3], pt2);
	VectorScale(pt1, 0.5f, pt1);
	VectorScale(pt2, 0.5f, pt2);
	VectorSubtract(pt1, pt2, forward);
	Vec3Normalize(forward);

	Vec3Cross(right, forward, plane);
	plane[3] = DotProduct(wheelPos[0], plane);

	for ( i = 1; i < numWheels; i++ )
	{
		dist = DotProduct(plane, wheelPos[i]) - plane[3];

		if ( dist > info->suspensionTravel )
		{
			plane[3] = DotProduct(wheelPos[i], plane) - info->suspensionTravel;
		}
	}

	Vec3Cross(plane, axis[0], axis[1]);
	Vec3Normalize(axis[1]);
	Vec3Cross(axis[1], plane, axis[0]);
	Vec3Normalize(axis[0]);
	AxisToAngles(axis, angles);

	phys->angles[0] = DiffTrackAngle(angles[0], phys->prevAngles[0], 6.0f, VEHICLE_FRAMETIME);
	phys->angles[2] = DiffTrackAngle(angles[2], phys->prevAngles[2], 6.0f, VEHICLE_FRAMETIME);
	phys->angles[0] = I_fclamp(phys->angles[0], -60, 60);
	phys->angles[2] = I_fclamp(phys->angles[2], -60, 60);

	if ( ((veh->flags & VEHFL_ONPATH) || !(veh->flags & VEHFL_PLAYER)) && plane[2] != 0 )
	{
		phys->origin[2] = -((phys->origin[0] * plane[0] + phys->origin[1] * plane[1] - plane[3]) / plane[2]);
	}

	AnglesSubtract(phys->angles, phys->prevAngles, phys->rotVel);
	VectorScale(phys->rotVel, VEHICLE_FRAMES_PER_SEC, phys->rotVel);

	if ( g_vehicleDebug->current.boolean )
	{
		for ( i = 0; i < 4; i++ )
		{
			VectorCopy(wheelPos[i], proj[i]);
			proj[i][2] = -((wheelPos[i][0] * plane[0]) + (wheelPos[i][1] * plane[1]) - plane[3]) / plane[2];
		}

		VEH_DebugLine(proj[0], proj[1], 1, 1, 0);
		VEH_DebugLine(proj[1], proj[3], 1, 1, 0);
		VEH_DebugLine(proj[3], proj[2], 1, 1, 0);
		VEH_DebugLine(proj[2], proj[0], 1, 1, 0);
	}
}


/*
==============
VEH_BackupPosition
==============
*/
static void VEH_BackupPosition( gentity_t *ent )
{
	scr_vehicle_t *veh;

	veh = ent->scr_vehicle;

	VectorCopy(ent->r.currentOrigin, veh->phys.prevOrigin);
	VectorCopy(ent->r.currentAngles, veh->phys.prevAngles);

	s_backup.pathPos = veh->pathPos;
	s_backup.phys = veh->phys;
}

/*
==============
VEH_VerifyPosition
==============
*/
static void VEH_VerifyPosition( gentity_t *ent )
{
	scr_vehicle_t *veh;
	const vehicle_physic_t *phys;
	gentity_t *other;
	vec3_t mins;
	vec3_t maxs;
	int i;

	veh = ent->scr_vehicle;

	if ( !ent->r.bmodel )
	{
		return;
	}

	for ( i = 0; i < MAX_SCRIPT_VEHICLES; i++ )
	{
		if ( s_vehicles[i].entNum == ENTITYNUM_NONE || s_vehicles[i].entNum == ent->s.number )
		{
			continue;
		}

		if ( !(s_vehicles[i].flags & VEHFL_PLAYER) )
		{
			continue;
		}

		other = &g_entities[s_vehicles[i].entNum];
		phys = &s_vehicles[i].phys;
		VectorSet(mins, phys->mins[0] - 64.0f, phys->mins[1] - 64.0f, phys->mins[2]);
		VectorSet(maxs, phys->maxs[0] + 64.0f, phys->maxs[1] + 64.0f, phys->maxs[2]);
		VectorAdd(mins, other->r.currentOrigin, mins);
		VectorAdd(maxs, other->r.currentOrigin, maxs);
		ExpandBoundsToWidth(mins, maxs);

		if ( SV_EntityContact(mins, maxs, ent) )
		{
			// Do not drive into the player's vehicle
			veh->pathPos = s_backup.pathPos;
			veh->phys = s_backup.phys;
			VEH_SetPosition(ent, veh->phys.origin, veh->phys.angles);
			veh->speed = 0;
			return;
		}
	}
}

/*
==============
VEH_PushEntity
==============
*/
static void VEH_PushEntity( gentity_t *ent, gentity_t *target, vec3_t pushDir, vec3_t deltaOrigin, vec3_t deltaAngles )
{
	if ( target->tagInfo )
	{
		return;
	}

	if ( Vec3LengthSq(deltaOrigin) < 0.001f && Vec3LengthSq(deltaAngles) < 0.001f )
	{
		return;
	}

	if ( G_TryPushingEntity(target, ent, deltaOrigin, deltaAngles) )
	{
		return;
	}

	if ( !target->takedamage )
	{
		return;
	}

	if ( target->actor && Actor_InScriptedState(target->actor) )
	{
		return;
	}

	G_Damage(target, ent, ent, pushDir, target->r.currentOrigin, 999999, 0, MOD_CRUSH, HITLOC_NONE);
}

/*
==============
VEH_TouchEntities
==============
*/
static void VEH_TouchEntities( gentity_t *ent )
{
	const vehicle_physic_t *phys;
	gentity_t *hit;
	fn_touch entTouch;
	fn_touch hitTouch;
	vec3_t deltaOrigin;
	vec3_t deltaAngles;
	vec3_t mins;
	vec3_t maxs;
	vec3_t collMins;
	vec3_t collMaxs;
	vec3_t pushDir;
	float radius;
	int hitList[MAX_GENTITIES];
	int hitCount;
	int hitIndex;

	if ( !ent->r.bmodel )
	{
		return;
	}

	phys = &ent->scr_vehicle->phys;
	entTouch = entityHandlers[ent->handler].touch;

	VectorSubtract(phys->origin, phys->prevOrigin, deltaOrigin);
	AnglesSubtract(phys->angles, phys->prevAngles, deltaAngles);
	Vec3NormalizeTo(phys->vel, pushDir);

	radius = RadiusFromBounds(ent->r.mins, ent->r.maxs);
	VectorSet(mins, -radius, -radius, -radius);
	VectorSet(maxs, radius, radius, radius);
	VectorAdd(phys->prevOrigin, mins, mins);
	VectorAdd(phys->prevOrigin, maxs, maxs);
	ExtendBounds(mins, maxs, deltaOrigin);

	hitCount = CM_AreaEntities(mins, maxs, hitList, MAX_GENTITIES, CONTENTS_SOLID | CONTENTS_MISSILECLIP | CONTENTS_CLIPSHOT | CONTENTS_ACTOR | CONTENTS_BODY);

	for ( hitIndex = 0; hitIndex < hitCount; hitIndex++ )
	{
		hit = &g_entities[hitList[hitIndex]];
		hitTouch = entityHandlers[hit->handler].touch;

		if ( hit->s.number == ent->s.number )
		{
			continue;
		}

		if ( hit->s.eType != ET_PLAYER && hit->s.eType != ET_ACTOR && hit->s.eType != ET_SCRIPTMOVER )
		{
			continue;
		}

		if ( hit->s.groundEntityNum == ent->s.number )
		{
			VEH_PushEntity(ent, hit, pushDir, deltaOrigin, deltaAngles);
			continue;
		}

		if ( hit->classname == scr_const.script_model )
		{
			if ( !hit->model )
			{
				continue;
			}

			SV_DObjGetBounds(hit, collMins, collMaxs);
			VectorAdd(hit->r.currentOrigin, collMins, collMins);
			VectorAdd(hit->r.currentOrigin, collMaxs, collMaxs);
		}
		else
		{
			VectorCopy(hit->r.absmin, collMins);
			VectorCopy(hit->r.absmax, collMaxs);
		}

		ExpandBoundsToWidth(collMins, collMaxs);

		if ( !SV_EntityContact(collMins, collMaxs, ent) )
		{
			continue;
		}

		if ( Scr_IsSystemActive() )
		{
			Scr_AddEntity(ent);
			Scr_Notify(hit, scr_const.touch, 1);
			Scr_AddEntity(hit);
			Scr_Notify(ent, scr_const.touch, 1);
		}

		if ( hitTouch )
		{
			hitTouch(hit, ent, qtrue);
		}

		if ( entTouch )
		{
			entTouch(ent, hit, qtrue);
		}

		if ( hit->s.eType == ET_PLAYER || (hit->actor && hit->actor->Physics.bIsAlive) )
		{
			VEH_PushEntity(ent, hit, pushDir, deltaOrigin, deltaAngles);
		}
	}
}

/*
==============
VEH_UpdateAim
==============
*/
static void VEH_UpdateAim( gentity_t *ent )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;
	gentity_t *tgtEnt;
	gentity_t *player;
	vec3_t barrelPos;
	vec3_t tgtPos;
	vec3_t tgtDir;
	vec2_t deltaAngles;
	vec2_t turretAngles;
	vec3_t axis[3];
	vec3_t mtx[3];
	vec3_t invMtx[3];
	vec3_t angles;
	vec3_t tgtAngles;

	veh = ent->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	if ( !veh->hasTarget || ent->health <= 0 )
	{
		if ( veh->turretState == VEH_TURRET_MOVING )
		{
			veh->turretState = VEH_TURRET_STOPPING;
		}
		else if ( veh->turretState == VEH_TURRET_STOPPING )
		{
			veh->turretState = VEH_TURRET_STOPPED;
		}

		return;
	}

	if ( veh->targetEnt == ENTITYNUM_NONE )
	{
		tgtEnt = NULL;
		VectorCopy(veh->targetOrigin, tgtPos);
	}
	else
	{
		tgtEnt = &g_entities[veh->targetEnt];
		VectorAdd(tgtEnt->r.currentOrigin, veh->targetOffset, tgtPos);
	}

	if ( veh->boneIndex.barrel < 0 )
	{
		return;
	}

	G_DObjGetWorldBoneIndexPos(ent, veh->boneIndex.barrel, barrelPos);
	VectorCopy(phys->angles, angles);

	if ( ent->r.ownerNum != ENTITYNUM_NONE )
	{
		player = &g_entities[ent->r.ownerNum];

		// Set while the player steers the body. Original flag name unknown.
		if ( !(player->client->ps.eFlags & 0x40000) )
		{
			angles[1] = player->client->ps.viewangles[1];
		}

		VectorSubtract(veh->targetOrigin, barrelPos, tgtDir);
		Vec3Normalize(tgtDir);
		vectoangles(tgtDir, tgtAngles);
		tgtAngles[1] = player->client->ps.viewangles[1];
		tgtAngles[2] = 0;
	}
	else
	{
		VectorSubtract(tgtPos, barrelPos, tgtDir);
		Vec3Normalize(tgtDir);
		vectoangles(tgtDir, tgtAngles);
	}

	AnglesToAxis(tgtAngles, axis);
	AnglesToAxis(angles, mtx);
	MatrixTranspose(mtx, invMtx);
	MatrixMultiply(axis, invMtx, mtx);
	AxisToAngles(mtx, tgtAngles);

	turretAngles[0] = ent->s.angles2[0];
	turretAngles[1] = ent->s.angles2[1];
	deltaAngles[0] = AngleSubtract(tgtAngles[0], turretAngles[0]);
	deltaAngles[1] = AngleSubtract(tgtAngles[1], turretAngles[1]);
	deltaAngles[0] = I_fabs(deltaAngles[0]);
	deltaAngles[1] = I_fabs(deltaAngles[1]);

	ent->s.angles2[0] = LinearTrackAngle(tgtAngles[0], turretAngles[0], info->turretRotRate, VEHICLE_FRAMETIME);
	ent->s.angles2[1] = LinearTrackAngle(tgtAngles[1], turretAngles[1], info->turretRotRate, VEHICLE_FRAMETIME);

	tgtAngles[0] = ent->s.angles2[0];
	tgtAngles[1] = ent->s.angles2[1];
	tgtAngles[2] = 0;

	ent->s.angles2[0] = I_fclamp(ent->s.angles2[0], -info->turretVertSpanUp, info->turretVertSpanDown);
	ent->s.angles2[1] = I_fclamp(ent->s.angles2[1], -info->turretHorizSpanRight, info->turretHorizSpanLeft);

	// Not zero when the turret is at the end of its span
	AnglesSubtract(tgtAngles, ent->s.angles2, tgtAngles);

	if ( (!(deltaAngles[0] < 2.0f) && tgtAngles[0] == 0) || (!(deltaAngles[1] < 2.0f) && tgtAngles[1] == 0) )
	{
		veh->turretState = VEH_TURRET_MOVING;
	}
	else if ( veh->turretState == VEH_TURRET_MOVING )
	{
		veh->turretState = VEH_TURRET_STOPPING;
	}
	else if ( veh->turretState == VEH_TURRET_STOPPING )
	{
		veh->turretState = VEH_TURRET_STOPPED;
	}

	if ( deltaAngles[0] < 1.0f && deltaAngles[1] < 1.0f )
	{
		Scr_Notify(ent, scr_const.turret_on_target, 0);

		if ( tgtEnt )
		{
			SV_SightTrace(&veh->turretHitNum, barrelPos, vec3_origin, vec3_origin, tgtPos, ent->s.number, tgtEnt->s.number, CONTENTS_SOLID | CONTENTS_SKY);

			if ( !veh->turretHitNum )
			{
				Scr_Notify(ent, scr_const.turret_on_vistarget, 0);
			}
		}
	}
}

/*
==============
VEH_UpdateBody
==============
*/
static void VEH_UpdateBody( gentity_t *ent )
{
	scr_vehicle_t *veh;
	float intensity;

	veh = ent->scr_vehicle;

	if ( veh->joltTime > 0 )
	{
		intensity = sin(veh->joltWave * (M_PI / 180.0f)) * veh->joltTime;

		ent->s.origin2[0] = intensity * veh->joltDir[0];
		ent->s.origin2[2] = intensity * veh->joltDir[1];

		veh->joltTime -= VEHICLE_FRAMETIME;
		veh->joltWave += 36.0f;
	}
}

/*
==============
VEH_UpdateSteering
==============
*/
static void VEH_UpdateSteering( gentity_t *ent )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;

	veh = ent->scr_vehicle;
	phys = &veh->phys;

	if ( !s_vehicleInfos[veh->infoIdx].steerWheels )
	{
		ent->s.leanf = 0;
		return;
	}

	ent->s.leanf = I_fclamp(AngleSubtract(phys->angles[1], phys->prevAngles[1]) * 10.0f, -45, 45);
}

/*
==============
VEH_UpdateMaterialTime
==============
*/
static void VEH_UpdateMaterialTime( gentity_t *ent )
{
	scr_vehicle_t *veh;
	vehicle_info_t *info;
	float dist;

	veh = ent->scr_vehicle;
	info = &s_vehicleInfos[veh->infoIdx];

	if ( !info->texScroll )
	{
		ent->s.time = -1;
		return;
	}

	if ( g_vehicleTexScrollScale->current.decimal > 0 )
	{
		dist = (veh->speed / (MPH_TO_UNITS * 10.0f)) * g_vehicleTexScrollScale->current.decimal;
	}
	else
	{
		dist = (veh->speed / (MPH_TO_UNITS * 10.0f)) * info->texScrollScale;
	}

	dist *= VEHICLE_FRAMETIME;
	ent->s.time += (int)(dist * 1000.0f);
}

/*
==============
VEH_UpdateWeapon
==============
*/
static void VEH_UpdateWeapon( gentity_t *ent )
{
	scr_vehicle_t *veh;
	gentity_t *player;
	gclient_t *client;
	vec3_t flashPos;
	vec3_t barrelPos;
	vec3_t start;
	vec3_t end;
	vec3_t forward;
	trace_t trace;

	veh = ent->scr_vehicle;

	veh->hasTarget = qfalse;
	veh->targetEnt = ENTITYNUM_NONE;
	VectorClear(veh->targetOffset);

	if ( ent->r.ownerNum == ENTITYNUM_NONE )
	{
		return;
	}

	if ( !ent->s.weapon )
	{
		return;
	}

	player = &g_entities[ent->r.ownerNum];

	// Set by G_VehiclePopOut. Original flag name unknown.
	if ( player->client->ps.eFlags & 0x80000 )
	{
		return;
	}

	if ( veh->fireTime <= 0 )
	{
		if ( (player->client->pers.cmd.buttons & BUTTON_ATTACK) && !(player->client->ps.pm_flags & PMF_FROZEN) )
		{
			Scr_Notify(ent, scr_const.turret_fire, 0);
		}
	}
	else
	{
		veh->fireTime -= 50;
	}

	veh->hasTarget = qtrue;

	if ( veh->boneIndex.flash[0] < 0 )
	{
		Com_Error(ERR_DROP, "\x15" "Player vehicle has no %s\n", SL_ConvertToString(*s_flashTags[0]));
	}

	if ( veh->boneIndex.barrel < 0 )
	{
		Com_Error(ERR_DROP, "\x15" "Player vehicle has no tag_barrel\n");
	}

	G_DObjGetWorldBoneIndexPos(ent, veh->boneIndex.flash[0], flashPos);
	G_DObjGetWorldBoneIndexPos(ent, veh->boneIndex.barrel, barrelPos);

	G_GetPlayerViewOrigin(player, start);
	G_GetPlayerViewDirection(player, forward, NULL, NULL);
	VectorMA(start, 10240.0f, forward, end);
	VectorCopy(end, veh->targetOrigin);

	G_LocationalTrace(&trace, start, end, ent->r.ownerNum, CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_MISSILECLIP | CONTENTS_SKY | CONTENTS_CLIPSHOT | CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_UNKNOWN | CONTENTS_BODY, NULL);

	if ( trace.fraction < 1.0f )
	{
		Vec3Lerp(start, end, trace.fraction, veh->targetOrigin);
	}

	if ( !G_TraceCapsuleComplete(barrelPos, vec3_origin, vec3_origin, flashPos, ent->s.number, ent->clipmask) )
	{
		veh->barrelBlocked = qtrue;
	}
}

/*
==============
VEH_UpdateSounds
==============
*/
static void VEH_UpdateSounds( gentity_t *ent )
{
	scr_vehicle_t *veh;
	SoundAlias *snds;
	qboolean killed;
	gentity_t *sndEnt;

	veh = ent->scr_vehicle;
	snds = s_vehicleInfos[veh->infoIdx].sndIndices;
	killed = ent->health <= 0;

	ent->s.loopSound = 0;

	if ( veh->idleSndEnt != ENTITYNUM_NONE )
	{
		sndEnt = &g_entities[veh->idleSndEnt];

		if ( !killed && veh->playEngineSound )
		{
			G_SetSoundBlend(sndEnt, snds[VEH_SND_IDLE_LOW], snds[VEH_SND_IDLE_HIGH], veh->idleSndLerp);
		}
		else
		{
			G_SetSoundBlend(sndEnt, 0, 0, 0);
		}
	}

	if ( veh->engineSndEnt != ENTITYNUM_NONE )
	{
		sndEnt = &g_entities[veh->engineSndEnt];

		if ( !killed && veh->playEngineSound )
		{
			G_SetSoundBlend(sndEnt, snds[VEH_SND_ENGINE_LOW], snds[VEH_SND_ENGINE_HIGH], veh->engineSndLerp);
		}
		else
		{
			G_SetSoundBlend(sndEnt, 0, 0, 0);
		}
	}

	if ( killed )
	{
		return;
	}

	if ( veh->turretState == VEH_TURRET_MOVING && snds[VEH_SND_TURRET_SPIN] )
	{
		ent->s.loopSound = snds[VEH_SND_TURRET_SPIN];
	}
	else if ( veh->turretState == VEH_TURRET_STOPPING && snds[VEH_SND_TURRET_STOP] )
	{
		G_PlaySoundAlias(ent, snds[VEH_SND_TURRET_STOP]);
	}
}

/*
==============
VEH_UpdateClient
==============
*/
static void VEH_UpdateClient( gentity_t *ent )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;
	gclient_t *client;
	vec3_t bodyAccel;
	vec3_t rotAccel;
	vec3_t worldAccel;
	vec3_t axis[4];
	char move[3];

	veh = ent->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	move[0] = 0;
	move[1] = 0;
	move[2] = 0;

	if ( ent->r.ownerNum != ENTITYNUM_NONE )
	{
		gentity_t *owner = &g_entities[ent->r.ownerNum];
		owner->client->ps.eFlags |= 0x40000;

		if ( !(owner->client->ps.eFlags & 0x80000) && !(owner->client->ps.pm_flags & PMF_FROZEN) )
		{
			move[0] = owner->client->pers.cmd.forwardmove;
			move[1] = owner->client->pers.cmd.rightmove;
			move[2] = (owner->client->pers.cmd.buttons & BUTTON_JUMP) ? 127 : 0;
		}

		if ( move[2] > 0 )
		{
			owner->client->ps.eFlags &= ~0x40000;
		}
	}

	VEH_CalcAccel(ent, move, bodyAccel, rotAccel);
	VectorMA(phys->rotVel, VEHICLE_FRAMETIME, rotAccel, phys->rotVel);

	phys->angles[1] = AngleNormalize180(phys->rotVel[1] * VEHICLE_FRAMETIME + phys->prevAngles[1]);
	phys->angles[0] = 0;
	phys->angles[2] = 0;

	AnglesToAxis(phys->angles, axis);
	VectorClear(axis[3]);
	MatrixTransformVector(bodyAccel, axis, worldAccel);
	VectorMA(phys->vel, VEHICLE_FRAMETIME, worldAccel, phys->vel);

	if ( !VectorCompare(phys->vel, vec3_origin) )
	{
		VEH_GroundTrace(ent);

		if ( s_phys.onGround )
		{
			VEH_GroundMove(ent);
		}
		else
		{
			VEH_AirMove(ent);
		}
	}

	if ( info->type == VEH_WHEELS_4 || info->type == VEH_TANK )
	{
		VEH_GroundPlant(ent, qtrue);
	}

	MatrixTransposeTransformVector43(phys->vel, axis, phys->bodyVel);
	veh->speed = I_fabs(phys->bodyVel[0]);

	if ( !move[0] )
	{
		veh->idleSndLerp = DiffTrack(1, veh->idleSndLerp, 4, VEHICLE_FRAMETIME);
		veh->engineSndLerp = DiffTrack(0, veh->engineSndLerp, 4, VEHICLE_FRAMETIME);
	}
	else
	{
		veh->idleSndLerp = DiffTrack(0, veh->idleSndLerp, 4, VEHICLE_FRAMETIME);
		veh->engineSndLerp = DiffTrack(1, veh->engineSndLerp, 4, VEHICLE_FRAMETIME);
	}

	if ( g_vehicleDebug->current.boolean )
	{
		VEH_DebugCapsule(phys->origin, phys->maxs[0], phys->maxs[2], 1, 1, 0);
	}
}

/*
==============
VEH_UpdatePath
==============
*/
static void VEH_UpdatePath( gentity_t *ent )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;
	vehicle_pathpos_t nextVpp;
	float tgtSpeed;
	float prevSpeed;
	float frac;
	qboolean reachedWaitNode;

	veh = ent->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	nextVpp = veh->pathPos;
	prevSpeed = veh->speed;
	reachedWaitNode = qfalse;

	if ( nextVpp.nodeIdx < 0 )
	{
		return;
	}

	if ( veh->manualMode )
	{
		tgtSpeed = veh->manualMode == 2 ? veh->pathPos.speed : veh->manualSpeed;

		if ( veh->speed < tgtSpeed )
		{
			veh->speed += veh->manualAccel * VEHICLE_FRAMETIME;

			if ( veh->speed > tgtSpeed )
			{
				veh->speed = tgtSpeed;
			}
		}
		else
		{
			veh->speed -= veh->manualAccel * VEHICLE_FRAMETIME;

			if ( veh->speed < tgtSpeed )
			{
				veh->speed = tgtSpeed;
			}
		}

		if ( veh->manualMode == 2 && veh->speed == tgtSpeed )
		{
			veh->manualMode = 0;
		}
	}
	else
	{
		veh->speed = veh->pathPos.speed;
	}

	if ( veh->pathPos.speed > 0 )
	{
		veh->manualTime += veh->speed / veh->pathPos.speed;
	}

	G_VehUpdatePathPos(&nextVpp, veh->waitNode);

	while ( veh->manualTime > 1.0f )
	{
		veh->pathPos = nextVpp;
		veh->manualTime -= 1.0f;

		if ( G_VehUpdatePathPos(&nextVpp, veh->waitNode) )
		{
			reachedWaitNode = qtrue;
		}
	}

	if ( veh->pathPos.endOfPath )
	{
		veh->speed = 0;
	}

	phys->origin[0] = veh->pathPos.origin[0] + (nextVpp.origin[0] - veh->pathPos.origin[0]) * veh->manualTime;
	phys->origin[1] = veh->pathPos.origin[1] + (nextVpp.origin[1] - veh->pathPos.origin[1]) * veh->manualTime;
	phys->origin[2] = veh->pathPos.origin[2] + (nextVpp.origin[2] - veh->pathPos.origin[2]) * veh->manualTime;

	phys->angles[0] = LerpAngle(veh->pathPos.angles[0], nextVpp.angles[0], veh->manualTime);
	phys->angles[1] = LerpAngle(veh->pathPos.angles[1], nextVpp.angles[1], veh->manualTime);
	phys->angles[2] = LerpAngle(veh->pathPos.angles[2], nextVpp.angles[2], veh->manualTime);

	phys->angles[0] = DiffTrackAngle(phys->angles[0], phys->prevAngles[0], 6.0f, VEHICLE_FRAMETIME);
	phys->angles[1] = DiffTrackAngle(phys->angles[1], phys->prevAngles[1], 4, VEHICLE_FRAMETIME);
	phys->angles[2] = DiffTrackAngle(phys->angles[2], phys->prevAngles[2], 6.0f, VEHICLE_FRAMETIME);

	if ( info->type == VEH_WHEELS_4 || info->type == VEH_TANK )
	{
		VEH_GroundPlant(ent, qtrue);
	}

	if ( g_vehicleDebug->current.boolean )
	{
		VEH_DebugBox(veh->pathPos.lookPos, 8, 0, 1, 1);
	}

	VectorSubtract(phys->origin, phys->prevOrigin, phys->vel);
	VectorScale(phys->vel, VEHICLE_FRAMES_PER_SEC, phys->vel);

	VectorClear(phys->bodyVel);
	phys->bodyVel[0] = veh->speed;

	AnglesSubtract(phys->angles, phys->prevAngles, phys->rotVel);
	VectorScale(phys->rotVel, VEHICLE_FRAMES_PER_SEC, phys->rotVel);

	if ( reachedWaitNode && veh->waitNode > -1 )
	{
		Scr_Notify(ent, scr_const.reached_wait_node, 0);
	}

	if ( veh->pathPos.endOfPath )
	{
		Scr_Notify(ent, scr_const.reached_end_node, 0);
	}

	frac = I_fclamp(veh->speed / info->engineSndSpeed, 0, 1);
	veh->idleSndLerp = 1.0f - frac;
	veh->engineSndLerp = frac;

	if ( veh->waitSpeed >= 0 )
	{
		if ( prevSpeed <= veh->waitSpeed && veh->speed >= veh->waitSpeed )
		{
			Scr_Notify(ent, scr_const.reached_wait_speed, 0);
		}
		else if ( prevSpeed >= veh->waitSpeed && veh->speed <= veh->waitSpeed )
		{
			Scr_Notify(ent, scr_const.reached_wait_speed, 0);
		}
	}
}

/*
==============
VEH_LinkPlayer
==============
*/
static void VEH_LinkPlayer( gentity_t *ent, gentity_t *player )
{
	gclient_t *client;
	scr_vehicle_t *veh;
	vec3_t playerMtx[4];
	vec3_t barrelMtx[4];
	vec3_t playerAngles;

	client = player->client;
	veh = ent->scr_vehicle;

	// Set while a player uses a vehicle. Original flag name unknown.
	if ( client->ps.eFlags & 0x20000 )
	{
		Com_Error(ERR_DROP, "\x15" "VEH_LinkPlayer: Player is already using a vehicle\n");
	}

	if ( player->r.ownerNum != ENTITYNUM_NONE )
	{
		Com_Error(ERR_DROP, "\x15" "VEH_LinkPlayer: Player already has an owner\n");
	}

	if ( ent->r.ownerNum != ENTITYNUM_NONE )
	{
		Com_Error(ERR_DROP, "\x15" "VEH_LinkPlayer: Vehicle already has an owner\n");
	}

	if ( veh->boneIndex.player < 0 )
	{
		Com_Error(ERR_DROP, "\x15" "VEH_LinkPlayer: Trying to use vehicle without a bone [tag_player]\n");
	}

	G_DObjGetWorldBoneIndexMatrix(ent, veh->boneIndex.player, playerMtx);

	if ( veh->boneIndex.barrel >= 0 )
	{
		G_DObjGetWorldBoneIndexMatrix(ent, veh->boneIndex.barrel, barrelMtx);
		AxisToAngles(barrelMtx, playerAngles);
	}
	else
	{
		AxisToAngles(playerMtx, playerAngles);
	}

	playerAngles[2] = 0;

	SetClientOrigin(player, playerMtx[3]);
	SetClientViewAngle(player, playerAngles);

	if ( !G_EntLinkToWithOffset(player, ent, scr_const.tag_player, vec3_origin, vec3_origin) )
	{
		Com_Error(ERR_DROP, "\x15" "VEH_LinkPlayer: Cannot link to vehicle bone [tag_player]\n");
	}

	if ( veh->targetEnt == player->s.number )
	{
		veh->hasTarget = qfalse;
		veh->targetEnt = ENTITYNUM_NONE;
	}

	veh->flags |= VEHFL_PLAYER;
	ent->s.eFlags |= 0x20000;
	ent->r.ownerNum = player->s.number;
	player->r.ownerNum = ent->s.number;

	client->ps.eFlags &= ~0x80000;
	client->ps.eFlags |= 0x20000 | 0x40000;
	client->ps.viewlocked_entNum = ent->s.number;
}

/*
==============
VEH_UnlinkPlayer
==============
*/
static void VEH_UnlinkPlayer( gentity_t *player )
{
	gclient_t *client;
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	gentity_t *ent;
	vec3_t origin;
	vec3_t angles;

	client = player->client;

	if ( !(client->ps.eFlags & 0x20000) )
	{
		Com_Error(ERR_DROP, "\x15" "VEH_UnlinkPlayer: Player is not using a vehicle\n");
	}

	if ( player->r.ownerNum == ENTITYNUM_NONE )
	{
		Com_Error(ERR_DROP, "\x15" "VEH_UnlinkPlayer: Player doesn't has an owner\n");
	}

	ent = &g_entities[player->r.ownerNum];
	veh = ent->scr_vehicle;
	phys = &veh->phys;

	G_EntUnlink(player);

	if ( veh->boneIndex.detach < 0 )
	{
		Com_Printf("VEH_UnlinkPlayer: Warning - no [tag_detach] on vehicle\n");
		VectorCopy(ent->r.currentOrigin, origin);
		origin[2] += phys->maxs[2];
	}
	else
	{
		G_DObjGetWorldBoneIndexPos(ent, veh->boneIndex.detach, origin);
	}

	veh->flags &= ~VEHFL_PLAYER;

	angles[0] = client->ps.viewangles[0];
	angles[1] = client->ps.viewangles[1];
	angles[2] = 0;

	SetClientOrigin(player, origin);
	SetClientViewAngle(player, angles);

	ent->s.eFlags &= ~0x20000;
	ent->r.ownerNum = ENTITYNUM_NONE;
	player->r.ownerNum = ENTITYNUM_NONE;

	client->ps.eFlags &= ~(0x20000 | 0x40000 | 0x80000);
	client->ps.viewlocked_entNum = ENTITYNUM_NONE;
}

/*
==============
G_ParseScrVehicleInfo
==============
*/
void G_ParseScrVehicleInfo()
{
	s_numVehicleInfos = 0;
}

/*
==============
G_RestartScrVehicleInfo
==============
*/
void G_RestartScrVehicleInfo()
{
	vehicle_info_t *info;
	int vehIndex;
	int sndIndex;

	for ( vehIndex = 0; vehIndex < s_numVehicleInfos; vehIndex++ )
	{
		info = &s_vehicleInfos[vehIndex];
		for ( sndIndex = 0; sndIndex < MAX_VEHICLE_SOUNDS; sndIndex++ )
		{
			if ( info->sndIndices[sndIndex] )
			{
				info->sndIndices[sndIndex] = G_SoundAliasIndexPermanent(info->sndNames[sndIndex]);
			}
		}
	}
}

/*
==============
G_InitScrVehicles
==============
*/
void G_InitScrVehicles()
{
	scr_vehicle_t *veh;
	int i;

	veh = s_vehicles;
	for ( i = MAX_SCRIPT_VEHICLES; i > 0; i--, veh++ )
	{
		G_VehInitPathPos(&veh->pathPos);
		veh->entNum = ENTITYNUM_NONE;
	}

	level.vehicles = s_vehicles;
}

/*
==============
G_SetupScrVehicles
==============
*/
void G_SetupScrVehicles()
{
	gentity_t *ent;
	scr_vehicle_t *veh;
	int i;

	veh = s_vehicles;
	for ( i = MAX_SCRIPT_VEHICLES; i > 0; i--, veh++ )
	{
		if ( veh->entNum == ENTITYNUM_NONE )
		{
			continue;
		}

		ent = VEH_GetVehicle(veh->entNum);
		VEH_SetupCollmap(ent);
	}
}

/*
==============
G_FreeScrVehicles
==============
*/
void G_FreeScrVehicles()
{
	scr_vehicle_t *veh;
	int i;

	veh = s_vehicles;
	for ( i = MAX_SCRIPT_VEHICLES; i > 0; i--, veh++ )
	{
		G_VehFreePathPos(&veh->pathPos);
	}
}

/*
==============
G_SpawnVehicle
==============
*/
void G_SpawnVehicle( gentity_t *ent, const char *typeName, qboolean load )
{
	scr_vehicle_t *veh;
	vehicle_info_t *info;
	int infoIdx;
	int i;

	for ( i = 0; i < MAX_SCRIPT_VEHICLES; i++ )
	{
		veh = &s_vehicles[i];

		if ( veh->entNum == ENTITYNUM_NONE )
		{
			break;
		}
	}

	if ( i == MAX_SCRIPT_VEHICLES )
	{
		Com_Error(ERR_DROP, "\x15" "Hit max vehicle count [%d]\n", MAX_SCRIPT_VEHICLES);
	}

	infoIdx = VEH_GetVehicleInfo(typeName);

	if ( infoIdx < 0 )
	{
		Com_Error(ERR_DROP, "\x15" "Can't find info for script vehicle [%s]\n", SL_ConvertToString(ent->targetname));
	}

	VEH_InitModelAndValidateTags(ent, &infoIdx);

	if ( !level.initializing )
	{
		info = &s_vehicleInfos[infoIdx];

		if ( !IsItemRegistered(G_GetWeaponIndexForName(info->turretWeapon)) )
		{
			Scr_Error(va("vehicle '%s' not precached", info->name));
		}
	}

	memset(veh, 0, sizeof(*veh));
	veh->targetEnt = ENTITYNUM_NONE;
	veh->idleSndEnt = ENTITYNUM_NONE;
	veh->engineSndEnt = ENTITYNUM_NONE;

	VEH_InitEntity(ent, veh, infoIdx);
	VEH_InitVehicle(ent, veh, infoIdx);

	if ( !load )
	{
		VEH_SetupCollmap(ent);
	}

	G_UpdateVehicleTags(ent);
}

/*
==============
G_FreeVehicle
==============
*/
void G_FreeVehicle( gentity_t *ent )
{
	ent->health = 0;
	VEH_UpdateSounds(ent);

	Scr_SetString(&ent->scr_vehicle->lookAtText0, 0);
	Scr_SetString(&ent->scr_vehicle->lookAtText1, 0);

	if ( ent->scr_vehicle->idleSndEnt != ENTITYNUM_NONE )
	{
		G_FreeEntity(&g_entities[ent->scr_vehicle->idleSndEnt]);
	}

	if ( ent->scr_vehicle->engineSndEnt != ENTITYNUM_NONE )
	{
		G_FreeEntity(&g_entities[ent->scr_vehicle->engineSndEnt]);
	}

	ent->handler = ENT_HANDLER_VEHICLE_FREE;
	ent->nextthink = 0;
	ent->takedamage = qfalse;
	ent->active = qfalse;
	ent->s.eFlags = 0;
	ent->s.pos.trType = TR_STATIONARY;
	ent->s.apos.trType = TR_STATIONARY;

	VP_ClearNode(&ent->scr_vehicle->pathPos.switchNode[0]);
	VP_ClearNode(&ent->scr_vehicle->pathPos.switchNode[1]);
	ent->scr_vehicle->entNum = ENTITYNUM_NONE;
	ent->scr_vehicle = NULL;
}

/*
==============
G_FreeVehicleRefs
==============
*/
void G_FreeVehicleRefs( gentity_t *ent )
{
	int i;
	scr_vehicle_t *veh;

	for ( i = 0; i < MAX_SCRIPT_VEHICLES; i++ )
	{
		veh = &s_vehicles[i];
		if ( veh->entNum != ENTITYNUM_NONE )
		{
			if ( veh->idleSndEnt == ent->s.number )
			{
				veh->idleSndEnt = ENTITYNUM_NONE;
			}

			if ( veh->engineSndEnt == ent->s.number )
			{
				veh->engineSndEnt = ENTITYNUM_NONE;
			}

			if ( veh->targetEnt == ent->s.number )
			{
				veh->targetEnt = ENTITYNUM_NONE;
			}
		}
	}
}

/*
==============
G_UpdateVehicleTags
==============
*/
void G_UpdateVehicleTags( gentity_t *ent )
{
	scr_vehicle_t *veh;
	int i;

	veh = ent->scr_vehicle;

	veh->boneIndex.player = SV_DObjGetBoneIndex(ent, scr_const.tag_player);
	veh->boneIndex.detach = SV_DObjGetBoneIndex(ent, scr_const.tag_detach);
	veh->boneIndex.popout = SV_DObjGetBoneIndex(ent, scr_const.tag_popout);
	veh->boneIndex.body = SV_DObjGetBoneIndex(ent, scr_const.tag_body);
	veh->boneIndex.turret = SV_DObjGetBoneIndex(ent, scr_const.tag_turret);
	veh->boneIndex.barrel = SV_DObjGetBoneIndex(ent, scr_const.tag_barrel);

	for ( i = 0; i < MAX_VEHICLE_FLASHES; i++ )
	{
		veh->boneIndex.flash[i] = SV_DObjGetBoneIndex(ent, *s_flashTags[i]);
	}

	for ( i = 0; i < MAX_VEHICLE_WHEELS; i++ )
	{
		veh->boneIndex.wheel[i] = SV_DObjGetBoneIndex(ent, *s_wheelTags[i]);
	}
}

/*
==============
G_GetVehicleInfoIndex
==============
*/
int G_GetVehicleInfoIndex( const char *name )
{
	return VEH_GetVehicleInfo(name);
}

/*
==============
G_GetVehicleInfoName
==============
*/
const char *G_GetVehicleInfoName( short index )
{
	return s_vehicleInfos[index].name;
}

/*
==============
GScr_GetNumVehicles
==============
*/
void GScr_GetNumVehicles()
{
	int num;
	int i;

	num = 0;

	for ( i = 0; i < MAX_SCRIPT_VEHICLES; i++ )
	{
		if ( s_vehicles[i].entNum != ENTITYNUM_NONE )
		{
			num++;
		}
	}

	Scr_AddInt(num);
}

/*
==============
GScr_PrecacheVehicle
==============
*/
void GScr_PrecacheVehicle()
{
	const char *vehInfo;
	int infoIdx;

	vehInfo = Scr_GetString(0);

	if ( !level.initializing )
	{
		Scr_Error("precacheVehicle must be called before any wait statements in the level script\n");
	}

	infoIdx = VEH_GetVehicleInfo(vehInfo);

	if ( infoIdx < 0 )
	{
		Scr_Error(va("Cannot find vehicle info for [%s]\n", vehInfo));
	}

	G_GetWeaponIndexForName(s_vehicleInfos[infoIdx].turretWeapon);
}

/*
==============
G_IsVehicleUsable
==============
*/
qboolean G_IsVehicleUsable( gentity_t *ent, gentity_t *player )
{
	gclient_t *client;

	client = player->client;

	if ( !client )
	{
		return qfalse;
	}

	if ( (client->ps.eFlags & 0x20000) || player->r.ownerNum != ENTITYNUM_NONE || ent->r.ownerNum != ENTITYNUM_NONE || ent->scr_vehicle->speed > 1.0f || ent->health <= 0 )
	{
		return qfalse;
	}

	return (ent->r.contents & CONTENTS_DONOTENTER) != 0;
}

/*
==============
G_IsVehicleUnusable
==============
*/
gentity_t *G_IsVehicleUnusable( const gentity_t *player )
{
	gclient_t *client;
	gentity_t *ent;

	client = player->client;

	if ( !client )
	{
		return NULL;
	}

	if ( !(client->ps.eFlags & 0x20000) )
	{
		return NULL;
	}

	if ( player->r.ownerNum == ENTITYNUM_NONE )
	{
		return NULL;
	}

	ent = &g_entities[player->r.ownerNum];

	if ( !(ent->r.contents & CONTENTS_DONOTENTER) )
	{
		return NULL;
	}

	return ent;
}

/*
==============
G_GetPlayerVehicle
==============
*/
gentity_t *G_GetPlayerVehicle( const gentity_t *player )
{
	gclient_t *client = player->client;

	if ( !(client->ps.eFlags & 0x20000) )
	{
		return NULL;
	}

	return &g_entities[player->r.ownerNum];
}

/*
==============
G_IsVehicleImmune
==============
*/
qboolean G_IsVehicleImmune( gentity_t *ent, int mod, int damageFlags )
{
	vehicle_info_t *info;

	info = &s_vehicleInfos[ent->scr_vehicle->infoIdx];

	switch ( mod )
	{
	case MOD_PISTOL_BULLET:
	case MOD_RIFLE_BULLET:
		if ( info->bulletDamage )
		{
			return qfalse;
		}

		if ( (damageFlags & 2) && info->armorPiercingDamage )
		{
			return qfalse;
		}

		return qtrue;

	case MOD_GRENADE:
	case MOD_GRENADE_SPLASH:
		return !info->grenadeDamage;

	case MOD_PROJECTILE:
		return !info->projectileDamage;

	case MOD_PROJECTILE_SPLASH:
		return !info->projectileSplashDamage;

	case MOD_EXPLOSIVE:
		return qfalse;

	default:
		return qtrue;
	}
}

/*
==============
G_IsPlayerDrivingVehicle
==============
*/
qboolean G_IsPlayerDrivingVehicle( const gentity_t *player )
{
	scr_vehicle_t *veh;

	if ( !player->client )
	{
		return qfalse;
	}

	if ( !(player->client->ps.eFlags & 0x20000) )
	{
		return qfalse;
	}

	if ( player->client->ps.eFlags & 0x80000 )
	{
		return qfalse;
	}

	if ( player->r.ownerNum == ENTITYNUM_NONE )
	{
		return qfalse;
	}

	veh = g_entities[player->r.ownerNum].scr_vehicle;

	if ( veh )
	{
		return s_vehicleInfos[veh->infoIdx].type != VEH_ARTILLERY;
	}

	return qfalse;
}

/*
==============
G_VehiclePopOut
==============
*/
void G_VehiclePopOut( gentity_t *player )
{
	gclient_t *client;
	gentity_t *ent;
	vec3_t origin;
	unsigned int tag;
	int bone;

	client = player->client;

	Com_Error(ERR_DROP, "\x15" "G_VehiclePopOut: Popout disabled\n");

	if ( !(client->ps.eFlags & 0x20000) )
	{
		return;
	}

	if ( player->r.ownerNum == ENTITYNUM_NONE )
	{
		return;
	}

	ent = &g_entities[player->r.ownerNum];

	if ( ent->r.ownerNum == ENTITYNUM_NONE )
	{
		return;
	}

	if ( ent->r.contents & CONTENTS_DONOTENTER )
	{
		return;
	}

	if ( client->ps.eFlags & 0x80000 )
	{
		client->ps.eFlags &= ~0x80000;
		bone = ent->scr_vehicle->boneIndex.player;
		tag = scr_const.tag_player;
	}
	else
	{
		client->ps.eFlags |= 0x80000;
		bone = ent->scr_vehicle->boneIndex.popout;
		tag = scr_const.tag_popout;
	}

	G_EntUnlink(player);

	if ( bone < 0 )
	{
		// Original bug: passes the string index, not the string
		Com_Error(ERR_DROP, "\x15" "G_VehiclePopOut: Trying to use vehicle without a bone [%s]\n", tag);
	}

	G_DObjGetWorldBoneIndexPos(ent, bone, origin);
	SetClientOrigin(player, origin);

	if ( !G_EntLinkToWithOffset(player, ent, tag, vec3_origin, vec3_origin) )
	{
		Com_Error(ERR_DROP, "\x15" "G_VehiclePopOut: Cannot link to vehicle bone [%s]\n", tag);
	}
}

/*
==============
G_GetTankIndex
==============
*/
int G_GetTankIndex( int entNum )
{
	gentity_t *ent;
	scr_vehicle_t *veh;

	if ( !level.bDrawCompassFriendlies )
	{
		return -1;
	}

	ent = &g_entities[entNum];
	veh = ent->scr_vehicle;

	if ( !veh )
	{
		return -1;
	}

	if ( ent->health <= 0 )
	{
		return -1;
	}

	if ( ent->r.ownerNum != ENTITYNUM_NONE )
	{
		return -1;
	}

	if ( veh->entNum == ENTITYNUM_NONE )
	{
		return -1;
	}

	if ( s_vehicleInfos[veh->infoIdx].type != VEH_TANK )
	{
		return -1;
	}

	if ( veh->drawOnCompass )
	{
		return veh - level.vehicles;
	}

	return -1;
}

/*
==============
G_GetClientTankIndex
==============
*/
int G_GetClientTankIndex( int iEntNum )
{
	int vehicleIndex;

	vehicleIndex = level.specialIndex[iEntNum];

	if ( !level.tankOnCompass[vehicleIndex] )
	{
		return -1;
	}

	return vehicleIndex;
}

/*
==============
G_GetTankEntNum
==============
*/
int G_GetTankEntNum( int vehicleIndex )
{
	scr_vehicle_t *veh;
	gentity_t *ent;

	veh = &level.vehicles[vehicleIndex];

	if ( veh->entNum == ENTITYNUM_NONE )
	{
		return ENTITYNUM_NONE;
	}

	if ( s_vehicleInfos[veh->infoIdx].type != VEH_TANK )
	{
		return ENTITYNUM_NONE;
	}

	if ( !veh->drawOnCompass )
	{
		return ENTITYNUM_NONE;
	}

	ent = &g_entities[veh->entNum];

	if ( !ent->scr_vehicle )
	{
		return ENTITYNUM_NONE;
	}

	if ( ent->health > 0 && ent->r.ownerNum == ENTITYNUM_NONE )
	{
		return ent->s.number;
	}

	return ENTITYNUM_NONE;
}

/*
==============
G_SaveVehicleInfo
==============
*/
void G_SaveVehicleInfo( SaveGame *save )
{
	int vehIndex;
	int sndIndex;

	for ( vehIndex = 0; vehIndex < s_numVehicleInfos; vehIndex++ )
	{
		for ( sndIndex = 0; sndIndex < MAX_VEHICLE_SOUNDS; sndIndex++ )
		{
			if ( s_vehicleInfos[vehIndex].sndIndices[sndIndex] )
			{
				SaveMemory_SaveWrite(&s_vehicleInfos[vehIndex].sndIndices[sndIndex], sizeof(SoundAlias), save);
			}
		}
	}
}

/*
==============
G_LoadVehicleInfo
==============
*/
void G_LoadVehicleInfo( SaveGame *save )
{
	int vehIndex;
	int sndIndex;

	for ( vehIndex = 0; vehIndex < s_numVehicleInfos; vehIndex++ )
	{
		for ( sndIndex = 0; sndIndex < MAX_VEHICLE_SOUNDS; sndIndex++ )
		{
			if ( s_vehicleInfos[vehIndex].sndIndices[sndIndex] )
			{
				SaveMemory_LoadRead(&s_vehicleInfos[vehIndex].sndIndices[sndIndex], sizeof(SoundAlias), save);
			}
		}
	}
}

/*
==============
Scr_Vehicle_Controller
==============
*/
void Scr_Vehicle_Controller( const gentity_t *pSelf, int *partBits )
{
	scr_vehicle_t *veh;
	vec3_t bodyAngles;
	vec3_t turretAngles;
	vec3_t barrelAngles;
	DObj_s *obj;

	veh = pSelf->scr_vehicle;
	obj = Com_GetServerDObj(pSelf->s.number);

	VectorSet(bodyAngles, pSelf->s.origin2[0], 0, pSelf->s.origin2[2]);

	if ( veh->boneIndex.body >= 0 )
	{
		DObjSetLocalBoneIndex(obj, partBits, veh->boneIndex.body, vec3_origin, bodyAngles);
	}

	VectorSet(turretAngles, 0, pSelf->s.angles2[1], 0);
	VectorSet(barrelAngles, pSelf->s.angles2[0], 0, 0);

	if ( veh->boneIndex.turret >= 0 )
	{
		DObjSetLocalBoneIndex(obj, partBits, veh->boneIndex.turret, vec3_origin, turretAngles);
	}

	if ( veh->boneIndex.barrel >= 0 )
	{
		DObjSetLocalBoneIndex(obj, partBits, veh->boneIndex.barrel, vec3_origin, barrelAngles);
	}
}

/*
==============
Scr_Vehicle_Init
==============
*/
void Scr_Vehicle_Init( gentity_t *pSelf )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;
	vec3_t pos;
	vec3_t origin;
	int wheelIndex;
	int wheelCount;
	float radius;
	float distSqrd;

	veh = pSelf->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	if ( info->type == VEH_WHEELS_4 || info->type == VEH_TANK )
	{
		wheelCount = info->type == VEH_WHEELS_4 ? 4 : MAX_VEHICLE_WHEELS;
		radius = 0;

		for ( wheelIndex = 0; wheelIndex < wheelCount; wheelIndex++ )
		{
			VEH_GetWheelOrigin(pSelf, wheelIndex, origin);
			distSqrd = Vec3LengthSq(origin);

			if ( distSqrd > radius )
			{
				radius = distSqrd;
			}
		}

		radius = sqrtf(radius) + 1.0f;

		VectorSet(phys->mins, -radius, -radius, 0);
		VectorSet(phys->maxs, radius, radius, radius + radius);
	}

	for ( wheelIndex = 0; wheelIndex < MAX_VEHICLE_WHEELS; wheelIndex++ )
	{
		if ( veh->boneIndex.wheel[wheelIndex] >= 0 )
		{
			G_DObjGetWorldBoneIndexPos(pSelf, veh->boneIndex.wheel[wheelIndex], pos);
			phys->wheelZPos[wheelIndex] = pos[2];
		}
	}

	if ( veh->boneIndex.flash[0] >= 0 && veh->boneIndex.barrel >= 0 )
	{
		G_DObjGetWorldBoneIndexPos(pSelf, veh->boneIndex.flash[0], origin);
		G_DObjGetWorldBoneIndexPos(pSelf, veh->boneIndex.barrel, pos);
		veh->barrelOffset = Vec3Distance(pos, origin);
	}

	if ( info->type == VEH_WHEELS_4 || info->type == VEH_TANK )
	{
		VEH_GroundPlant(pSelf, qfalse);
	}

	VEH_SetPosition(pSelf, phys->origin, phys->angles);
	VectorCopy(phys->origin, phys->prevOrigin);
	VectorCopy(phys->angles, phys->prevAngles);

	VEH_TouchEntities(pSelf);
	G_DoTouchTriggers(pSelf);

	pSelf->handler = ENT_HANDLER_VEHICLE;
	pSelf->nextthink = level.time + 50;
}

/*
==============
Scr_Vehicle_Think
==============
*/
void Scr_Vehicle_Think( gentity_t *pSelf )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;

	veh = pSelf->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	VEH_BackupPosition(pSelf);
	memset(&s_phys, 0, sizeof(s_phys));

	if ( pSelf->r.ownerNum != ENTITYNUM_NONE && g_entities[pSelf->r.ownerNum].health <= 0 )
	{
		VEH_UnlinkPlayer(&g_entities[pSelf->r.ownerNum]);
	}

	if ( info->type != VEH_ARTILLERY )
	{
		if ( veh->flags & VEHFL_ONPATH )
		{
			VEH_UpdatePath(pSelf);
		}
		else
		{
			VEH_UpdateClient(pSelf);
		}
	}

	VEH_SetPosition(pSelf, phys->origin, phys->angles);

	if ( info->type != VEH_ARTILLERY && (veh->flags & VEHFL_ONPATH) )
	{
		VEH_VerifyPosition(pSelf);
	}

	VEH_TouchEntities(pSelf);
	G_DoTouchTriggers(pSelf);

	if ( g_vehicleDebug->current.boolean )
	{
		VEH_DebugBox(phys->origin, 4, 1, 1, 0);
	}

	veh->barrelBlocked = qfalse;

	if ( veh->flags & VEHFL_PLAYER )
	{
		VEH_UpdateWeapon(pSelf);
	}

	VEH_UpdateAim(pSelf);
	VEH_UpdateBody(pSelf);
	VEH_UpdateSteering(pSelf);
	VEH_UpdateMaterialTime(pSelf);
	VEH_UpdateSounds(pSelf);

	pSelf->s.time2 = (int)(info->suspensionTravel * 1000.0f);
	pSelf->nextthink = level.time + 50;
}

/*
==============
Scr_Vehicle_Pain
==============
*/
void Scr_Vehicle_Pain( gentity_t *pSelf, gentity_t *pAttacker, int damage, const float *point, int mod, const float *dir, int hitLoc )
{
	WeaponDef *weapDef;

	if ( !pAttacker || !pAttacker->s.weapon )
	{
		return;
	}

	weapDef = BG_GetWeaponDef(pAttacker->s.weapon);

	if ( weapDef->weaponType == WEAPTYPE_PROJECTILE || weapDef->weaponType == WEAPTYPE_GRENADE )
	{
		VEH_JoltBody(pSelf, dir, 1, 0, 0);
	}
}

/*
==============
Scr_Vehicle_Touch
==============
*/
void Scr_Vehicle_Touch( gentity_t *pSelf, gentity_t *pOther, qboolean bTouched )
{
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;
	vec3_t moveDir;
	float moveLen;
	vec2_t hitDir;
	int damage;
	float dot;
	float frac;

	veh = pSelf->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	if ( pOther->s.eType != ET_PLAYER && pOther->s.eType != ET_ACTOR && pOther->s.eType != ET_SCRIPTMOVER )
	{
		return;
	}

	if ( !pOther->takedamage )
	{
		return;
	}

	if ( pOther->tagInfo )
	{
		return;
	}

	if ( info->collisionDamage <= 0 )
	{
		return;
	}

	moveLen = Vec3NormalizeTo(phys->vel, moveDir);

	if ( moveLen < 0.001f )
	{
		return;
	}

	if ( pOther->s.eType == ET_SCRIPTMOVER )
	{
		G_Damage(pOther, pSelf, pSelf, moveDir, pOther->r.currentOrigin, 999999, 0, MOD_CRUSH, HITLOC_NONE);
		return;
	}

	Vector2Subtract(pOther->r.currentOrigin, pSelf->r.currentOrigin, hitDir);
	Vec2Normalize(hitDir);

	dot = Dot2Product( hitDir, moveDir );

	if ( dot < 0.8f )
	{
		return;
	}

	if ( pOther->client && (pOther->client->ps.pm_flags & PMF_PRONE) )
	{
		G_Damage(pOther, pSelf, pSelf, moveDir, pOther->r.currentOrigin, 999999, 0, MOD_CRUSH, HITLOC_NONE);
		return;
	}

	frac = veh->speed / info->collisionSpeed;

	if ( frac > 1.0f )
	{
		frac = 1.0f;
	}

	damage = (int)(((dot - 0.8f) * frac * (1.0f / (1.0f - 0.8f))) * info->collisionDamage);

	if ( damage > 0 )
	{
		G_Damage(pOther, pSelf, pSelf, moveDir, pOther->r.currentOrigin, damage, 0, MOD_CRUSH, HITLOC_NONE);
	}
}

/*
==============
Scr_Vehicle_Use
==============
*/
void Scr_Vehicle_Use( gentity_t *pEnt, gentity_t *pOther, gentity_t *pActivator )
{
	if ( !pOther->client )
	{
		return;
	}

	if ( pOther->client->ps.eFlags & 0x20000 )
	{
		VEH_UnlinkPlayer(pOther);
	}
	else
	{
		VEH_LinkPlayer(pEnt, pOther);
	}
}

/*
==============
Scr_Vehicle_Die
==============
*/
void Scr_Vehicle_Die( gentity_t *pSelf, gentity_t *pInflictor, gentity_t *pAttacker, int damage, int mod, int weapon, const float *dir, int hitLoc )
{
	WeaponDef *weapDef;

	if ( pSelf->r.ownerNum != ENTITYNUM_NONE )
	{
		VEH_UnlinkPlayer(&g_entities[pSelf->r.ownerNum]);
	}

	if ( !pAttacker || !pAttacker->s.weapon )
	{
		return;
	}

	weapDef = BG_GetWeaponDef(pAttacker->s.weapon);

	if ( weapDef->weaponType == WEAPTYPE_PROJECTILE || weapDef->weaponType == WEAPTYPE_GRENADE )
	{
		VEH_JoltBody(pSelf, dir, 1, 0, 0);
	}
}

/*
==============
SP_script_vehicle
==============
*/
void SP_script_vehicle( gentity_t *pSelf )
{
	const char *typeName;

	G_SpawnString("vehicletype", NULL, &typeName);
	G_SpawnVehicle(pSelf, typeName, qtrue);
}

/*
==============
SP_script_vehicle_collmap
==============
*/
void SP_script_vehicle_collmap( gentity_t *pSelf )
{
	pSelf->r.contents = 0;
	pSelf->s.eType = ET_VEHICLE_COLLMAP;
}

/*
==============
ScriptVehicle_GetMethod
==============
*/
BuiltinMethod ScriptVehicle_GetMethod( const char **pName )
{
	const char *name;
	int i;

	name = *pName;

	for ( i = 0; i < ARRAY_COUNT(s_methods); i++ )
	{
		if ( !strcmp(name, s_methods[i].actionString) )
		{
			*pName = s_methods[i].actionString;
			return s_methods[i].actionFunc;
		}
	}

	return NULL;
}

/*
==============
CMD_VEH_AttachPath
==============
*/
void CMD_VEH_AttachPath( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;
	vehicle_physic_t *phys;
	vehicle_info_t *info;
	vec3_t pos;
	int i;
	short nodeIdx;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;
	phys = &veh->phys;
	info = &s_vehicleInfos[veh->infoIdx];

	nodeIdx = GScr_GetVehicleNodeIndex(0);
	G_VehSetUpPathPos(&veh->pathPos, nodeIdx);

	VectorCopy(veh->pathPos.origin, phys->origin);
	VectorCopy(veh->pathPos.angles, phys->angles);
	VEH_SetPosition(ent, phys->origin, phys->angles);
	VectorCopy(phys->origin, phys->prevOrigin);
	VectorCopy(phys->angles, phys->prevAngles);

	for ( i = 0; i < MAX_VEHICLE_WHEELS; i++ )
	{
		if ( veh->boneIndex.wheel[i] >= 0 )
		{
			G_DObjGetWorldBoneIndexPos(ent, veh->boneIndex.wheel[i], pos);
			phys->wheelZPos[i] = pos[2];
		}
	}

	if ( info->type == VEH_WHEELS_4 || info->type == VEH_TANK )
	{
		VEH_GroundPlant(ent, qfalse);
	}

	VEH_SetPosition(ent, phys->origin, phys->angles);
	VectorCopy(phys->origin, phys->prevOrigin);
	VectorCopy(phys->angles, phys->prevAngles);
}

/*
==============
CMD_VEH_StartPath
==============
*/
void CMD_VEH_StartPath( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	if ( veh->pathPos.nodeIdx < 0 )
	{
		Scr_Error(va("Can't start path on a vehicle that hasn't been attached"));
	}

	veh->flags |= VEHFL_ONPATH;

	// Set while the vehicle is on a path. Original flag name unknown.
	ent->s.eFlags |= 0x100000;
}

/*
==============
CMD_VEH_SetSwitchNode
==============
*/
void CMD_VEH_SetSwitchNode( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;
	short srcNode;
	short dstNode;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	srcNode = GScr_GetVehicleNodeIndex(0);
	dstNode = GScr_GetVehicleNodeIndex(1);

	G_VehSetSwitchNode(&veh->pathPos, srcNode, dstNode);
}

/*
==============
CMD_VEH_SetWaitNode
==============
*/
void CMD_VEH_SetWaitNode( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	veh->waitNode = GScr_GetVehicleNodeIndex(0);
}

/*
==============
CMD_VEH_SetWaitSpeed
==============
*/
void CMD_VEH_SetWaitSpeed( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	veh->waitSpeed = Scr_GetFloat(0) * MPH_TO_UNITS;

	if ( veh->waitSpeed < 0 )
	{
		Scr_ParamError(0, "Cannot have a negative wait speed on a vehicle");
	}
}

/*
==============
CMD_VEH_SetSpeed
==============
*/
void CMD_VEH_SetSpeed( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	veh->manualMode = 1;
	veh->manualSpeed = Scr_GetFloat(0) * MPH_TO_UNITS;
	veh->manualAccel = Scr_GetFloat(1) * MPH_TO_UNITS;

	if ( veh->manualSpeed < 0 )
	{
		Scr_ParamError(0, "Cannot set negative speed on vehicle");
	}

	if ( veh->manualAccel < 0 )
	{
		Scr_ParamError(1, "Cannot set negative acceleration on vehicle");
	}
}

/*
==============
CMD_VEH_GetSpeed
==============
*/
void CMD_VEH_GetSpeed( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);
	Scr_AddFloat(ent->scr_vehicle->speed);
}

/*
==============
CMD_VEH_GetSpeedMPH
==============
*/
void CMD_VEH_GetSpeedMPH( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);
	Scr_AddFloat(ent->scr_vehicle->speed / MPH_TO_UNITS);
}

/*
==============
CMD_VEH_ResumeSpeed
==============
*/
void CMD_VEH_ResumeSpeed( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	veh->manualMode = 2;
	veh->manualAccel = Scr_GetFloat(0) * MPH_TO_UNITS;

	if ( veh->manualAccel < 0 )
	{
		Scr_ParamError(0, "Cannot set negative acceleration on vehicle");
	}
}

/*
==============
CMD_VEH_JoltBody
==============
*/
void CMD_VEH_JoltBody( scr_entref_t entref )
{
	gentity_t *ent;
	vec3_t joltPos;
	vec3_t joltDir;
	float intensity;
	float speedFrac;
	float decel;
	int numParams;

	ent = GScr_GetVehicle(entref);
	numParams = Scr_GetNumParam();

	Scr_GetVector(0, joltPos);
	intensity = Scr_GetFloat(1);

	if ( numParams > 2 )
	{
		speedFrac = Scr_GetFloat(2);

		if ( speedFrac < 0 || speedFrac > 1.0f )
		{
			Scr_ParamError(2, "Speed fraction must be between [0,1]");
		}

		decel = Scr_GetFloat(3) * MPH_TO_UNITS;

		if ( decel < 0 )
		{
			Scr_ParamError(3, "Deceleration can't be negative");
		}
	}
	else
	{
		speedFrac = 0;
		decel = 0;
	}

	VectorSubtract(ent->r.currentOrigin, joltPos, joltDir);
	Vec3Normalize(joltDir);
	VEH_JoltBody(ent, joltDir, intensity, speedFrac, decel);
}

/*
==============
CMD_VEH_FreeVehicle
==============
*/
void CMD_VEH_FreeVehicle( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);

	if ( ent->scr_vehicle->flags & VEHFL_PLAYER )
	{
		Scr_Error(va("Can't free vehicle that a player is using"));
	}

	G_FreeVehicle(ent);

	ent->s.eType = ET_VEHICLE_CORPSE;
	Scr_SetString(&ent->classname, scr_const.script_vehicle_corpse);
	Scr_Notify(ent, scr_const.death, 0);
}

/*
==============
CMD_VEH_GetWheelSurface
==============
*/
void CMD_VEH_GetWheelSurface( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;
	vehicle_info_t *info;
	unsigned int wheelName;
	int wheel;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;
	info = &s_vehicleInfos[veh->infoIdx];

	wheelName = Scr_GetConstString(0);
	wheel = 0;

	if ( info->type != VEH_TANK && info->type != VEH_WHEELS_4 )
	{
		Scr_Error(va("Vehicle type [%s] has no wheels\n", info->name));
	}

	if ( wheelName == scr_const.front_left )
	{
		wheel = 0;
	}
	else if ( wheelName == scr_const.front_right )
	{
		wheel = 1;
	}
	else if ( wheelName == scr_const.back_left )
	{
		wheel = 2;
	}
	else if ( wheelName == scr_const.back_right )
	{
		wheel = 3;
	}
	else if ( wheelName == scr_const.middle_left )
	{
		wheel = 4;
	}
	else if ( wheelName == scr_const.middle_right )
	{
		wheel = 5;
	}
	else
	{
		Scr_ParamError(0, "Valid wheel names are: [front_left, front_right, back_left, back_right, middle_left, middle_right]\n");
	}

	if ( info->type == VEH_WHEELS_4 && wheel > 3 )
	{
		Scr_ParamError(0, "Vehicle has no middle wheels\n");
	}

	if ( veh->phys.wheelSurfType[wheel] )
	{
		Scr_AddString(Com_SurfaceTypeToName(veh->phys.wheelSurfType[wheel]));
	}
	else
	{
		Scr_AddString("none");
	}
}

/*
==============
CMD_VEH_GetVehicleOwner
==============
*/
void CMD_VEH_GetVehicleOwner( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);

	if ( ent->r.ownerNum != ENTITYNUM_NONE )
	{
		Scr_AddEntity(&g_entities[ent->r.ownerNum]);
	}
}

/*
==============
CMD_VEH_MakeVehicleUsable
==============
*/
void CMD_VEH_MakeVehicleUsable( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);

	ent->spawnflags |= 1;
	ent->r.contents |= CONTENTS_DONOTENTER;
}

/*
==============
CMD_VEH_MakeVehicleUnusable
==============
*/
void CMD_VEH_MakeVehicleUnusable( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);

	if ( ent->r.ownerNum != ENTITYNUM_NONE )
	{
		Scr_Error(va("Vehicle is already in use"));
	}

	ent->spawnflags &= ~1;
	ent->r.contents &= ~CONTENTS_DONOTENTER;
}

/*
==============
CMD_VEH_AddVehicleToCompass
==============
*/
void CMD_VEH_AddVehicleToCompass( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);
	ent->scr_vehicle->drawOnCompass = qtrue;
}

/*
==============
CMD_VEH_RemoveVehicleFromCompass
==============
*/
void CMD_VEH_RemoveVehicleFromCompass( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);
	ent->scr_vehicle->drawOnCompass = qfalse;
}

/*
==============
CMD_VEH_SetVehicleLookatText
==============
*/
void CMD_VEH_SetVehicleLookatText( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;
	unsigned int string0;
	unsigned int string1;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	string0 = Scr_GetConstString(0);
	Scr_SetString(&veh->lookAtText0, string0);

	if ( Scr_GetNumParam() > 1 )
	{
		string1 = Scr_GetConstIString(1);
		Scr_SetString(&veh->lookAtText1, string1);
	}
}

/*
==============
CMD_VEH_SetVehicleTeam
==============
*/
void CMD_VEH_SetVehicleTeam( scr_entref_t entref )
{
	gentity_t *ent;
	const char *team;

	ent = GScr_GetVehicle(entref);
	team = Scr_GetString(0);

	if ( !strcmpi(team, "axis") )
	{
		ent->scr_vehicle->team = TEAM_AXIS;
	}
	else if ( !strcmpi(team, "allies") )
	{
		ent->scr_vehicle->team = TEAM_ALLIES;
	}
	else if ( !strcmpi(team, "none") )
	{
		ent->scr_vehicle->team = TEAM_FREE;
	}
	else
	{
		Scr_Error("setVehicleTeam: invalid team used must be 'axis', 'allies', or 'none'\n");
	}
}

/*
==============
CMD_VEH_StartEngineSound
==============
*/
void CMD_VEH_StartEngineSound( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);
	ent->scr_vehicle->playEngineSound = qtrue;
}

/*
==============
CMD_VEH_StopEngineSound
==============
*/
void CMD_VEH_StopEngineSound( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GScr_GetVehicle(entref);
	ent->scr_vehicle->playEngineSound = qfalse;
}

/*
==============
CMD_VEH_SetTurretTargetVec
==============
*/
void CMD_VEH_SetTurretTargetVec( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;
	vec3_t tgtPos;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	if ( veh->flags & VEHFL_PLAYER )
	{
		Scr_Error(va("Can't set target on player's vehicle"));
	}

	if ( (float)ent->health <= 0 )
	{
		Scr_Error(va("Vehicle must have health to control the turret"));
	}

	veh->hasTarget = qtrue;
	veh->targetEnt = ENTITYNUM_NONE;

	Scr_GetVector(0, tgtPos);
	VectorCopy(tgtPos, veh->targetOrigin);
	VectorClear(veh->targetOffset);
}

/*
==============
CMD_VEH_SetTurretTargetEnt
==============
*/
void CMD_VEH_SetTurretTargetEnt( scr_entref_t entref )
{
	gentity_t *ent;
	gentity_t *tgtEnt;
	scr_vehicle_t *veh;
	vec3_t tgtOff;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	if ( veh->flags & VEHFL_PLAYER )
	{
		Scr_Error(va("Can't set target on player's vehicle"));
	}

	if ( (float)ent->health <= 0 )
	{
		Scr_Error(va("Vehicle must have health to control the turret"));
	}

	tgtEnt = Scr_GetEntity(0);

	veh->hasTarget = qtrue;
	veh->targetEnt = tgtEnt ? tgtEnt->s.number : ENTITYNUM_NONE;

	Scr_GetVector(1, tgtOff);
	VectorClear(veh->targetOrigin);
	VectorCopy(tgtOff, veh->targetOffset);
}

/*
==============
CMD_VEH_ClearTurretTarget
==============
*/
void CMD_VEH_ClearTurretTarget( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	if ( veh->flags & VEHFL_PLAYER )
	{
		Scr_Error(va("Can't clear target on player's vehicle"));
	}

	veh->hasTarget = qfalse;
	veh->targetEnt = ENTITYNUM_NONE;
	VectorClear(veh->targetOrigin);
	VectorClear(veh->targetOffset);
}

/*
==============
CMD_VEH_FireTurret
==============
*/
void CMD_VEH_FireTurret( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;
	vehicle_info_t *info;
	vec3_t barrelMtx[4];
	vec3_t bulletAngles;
	vec3_t flashMtx[4];
	vec3_t joltDir;
	vec3_t gunAngles;
	vec3_t diffAngles;
	weaponParms wp;
	int i;
	int numBarrels;
	int startBarrel;
	int event;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;
	info = &s_vehicleInfos[veh->infoIdx];

	if ( (float)ent->health <= 0 )
	{
		Scr_Error(va("Vehicle must have health to control the turret"));
	}

	if ( !ent->s.weapon )
	{
		Scr_Error(va("No weapon specified for [%s]\n", SL_ConvertToString(ent->targetname)));
	}

	wp.weapDef = BG_GetWeaponDef(ent->s.weapon);

	if ( wp.weapDef->weaponType != WEAPTYPE_BULLET && wp.weapDef->weaponType != WEAPTYPE_PROJECTILE )
	{
		Scr_Error(va("Vehicles only support bullet and projectile weapons\n"));
	}

	if ( veh->boneIndex.barrel < 0 )
	{
		Scr_Error(va("No tag_barrel for [%s]\n", SL_ConvertToString(ent->targetname)));
	}

	G_DObjGetWorldBoneIndexMatrix(ent, veh->boneIndex.barrel, barrelMtx);

	if ( info->quadBarrel )
	{
		numBarrels = 2;
		startBarrel = veh->fireBarrel ? 2 : 0;
		event = veh->fireBarrel ? EV_FIRE_QUADBARREL_2 : EV_FIRE_QUADBARREL_1;
	}
	else
	{
		numBarrels = 1;
		startBarrel = 0;
		event = EV_FIRE_WEAPON;
	}

	for ( i = 0; i < numBarrels; i++ )
	{
		int flashIdx = startBarrel + i;

		if ( veh->boneIndex.flash[flashIdx] < 0 )
		{
			Scr_Error(va("No %s for [%s]\n", SL_ConvertToString(*s_flashTags[flashIdx]), SL_ConvertToString(ent->targetname)));
		}

		G_DObjGetWorldBoneIndexMatrix(ent, veh->boneIndex.flash[flashIdx], flashMtx);

		if ( ent->r.ownerNum != ENTITYNUM_NONE && numBarrels == 1 && !veh->barrelBlocked )
		{
			// Turn the shot up to 10 degrees towards the point the player looks at
			VectorSubtract(veh->targetOrigin, flashMtx[3], wp.gunForward);
			Vec3Normalize(wp.gunForward);

			vectoangles(flashMtx[0], gunAngles);
			vectoangles(wp.gunForward, bulletAngles);

			diffAngles[0] = AngleSubtract(gunAngles[0], bulletAngles[0]);
			diffAngles[1] = AngleSubtract(gunAngles[1], bulletAngles[1]);
			diffAngles[0] = I_fclamp(diffAngles[0], -10, 10);
			diffAngles[1] = I_fclamp(diffAngles[1], -10, 10);
			diffAngles[2] = 0;

			AnglesSubtract(gunAngles, diffAngles, gunAngles);
			AngleVectors(gunAngles, wp.gunForward, NULL, NULL);
		}
		else
		{
			VectorCopy(flashMtx[0], wp.gunForward);
		}

		VectorCopy(wp.gunForward, wp.forward);
		VectorCopy(flashMtx[1], wp.right);
		VectorCopy(flashMtx[2], wp.up);

		if ( veh->barrelBlocked )
		{
			VectorMA(flashMtx[3], -veh->barrelOffset, wp.gunForward, wp.muzzleTrace);
		}
		else
		{
			VectorCopy(flashMtx[3], wp.muzzleTrace);
		}

		if ( wp.weapDef->weaponType == WEAPTYPE_BULLET )
		{
			vec3_t end;

			Bullet_Endpos(0, end, &wp, 8192.0f);
			Bullet_Fire_Extended(ent->s.number, ent, wp.muzzleTrace, end, 1.0f, 0, &wp, ent->s.number);
		}
		else
		{
			Weapon_RocketLauncher_Fire(ent, 0, &wp);
		}
	}

	G_AddEvent(ent, event, 0);

	VectorNegate(barrelMtx[0], joltDir);
	VEH_JoltBody(ent, joltDir, 1, 0, 0);

	veh->fireTime = wp.weapDef->fireTime;
	veh->fireBarrel = !veh->fireBarrel;
}

/*
==============
CMD_VEH_IsTurretReady
==============
*/
void CMD_VEH_IsTurretReady( scr_entref_t entref )
{
	gentity_t *ent;
	scr_vehicle_t *veh;

	ent = GScr_GetVehicle(entref);
	veh = ent->scr_vehicle;

	if ( !(veh->flags & VEHFL_PLAYER) )
	{
		Scr_Error(va("Must be called on a player controlled vehicle"));
	}

	if ( veh->fireTime <= 0 )
	{
		Scr_AddInt(1);
	}
	else
	{
		Scr_AddInt(0);
	}
}
