#pragma once

// Vehicle path nodes and position on the path

struct vehicle_node_t
{
	scr_string_t name;
	scr_string_t target;
	scr_string_t script_noteworthy;
	short index;
	qboolean rotated;
	float speed;
	float lookAhead;
	vec3_t origin;
	vec3_t dir;
	vec3_t angles;
	float length;
	short nextIdx;
	short prevIdx;
};

struct vehicle_pathpos_t
{
	short nodeIdx;
	short endOfPath;
	float frac;
	float speed;
	float lookAhead;
	float slide;
	vec3_t origin;
	vec3_t angles;
	vec3_t lookPos;
	vehicle_node_t switchNode[2];
};

void VP_ClearNode( vehicle_node_t *node );
void G_InitVehiclePaths();
void G_FreeVehiclePathsScriptInfo();
short GScr_GetVehicleNodeIndex( unsigned int index );
void GScr_AddFieldsForVehicleNode();
void GScr_GetVehicleNodeField( int entnum, int offset );
void GScr_GetVehicleNode();
void GScr_GetVehicleNodeArray();
void GScr_GetAllVehicleNodes();
void SP_info_vehicle_node( qboolean rotated );
void G_SetupVehiclePaths();
int G_VehUpdatePathPos( vehicle_pathpos_t *vpp, short testNode );
void G_VehInitPathPos( vehicle_pathpos_t *vpp );
void G_VehSetUpPathPos( vehicle_pathpos_t *vpp, short nodeIdx );
void G_DrawVehiclePaths();
void G_VehSetSwitchNode( vehicle_pathpos_t *vpp, short srcNodeIdx, short dstNodeIdx );
void G_FreeVehiclePaths();
void G_VehFreePathPos( vehicle_pathpos_t *vpp );
