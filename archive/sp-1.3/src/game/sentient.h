#pragma once

// Sentient_s

struct sentient_s
{
	gentity_t *ent;
	team_t eTeam;
	int iThreatBias;
	bool bIgnoreMe;
	bool originChanged;
	vec3_t oldOrigin;
	sentient_t *enemy;
	int iEnemyNotifyTime;
	int iAttackerCount;
	gentity_t *attacker;
	pathnode_t *pClaimedNode;
	pathnode_t *pActualChainPos;
	int iActualChainPosTime;
	pathnode_t *pNearestNode;
	byte bNearestNodeValid;
	byte bNearestNodeBad;
	bool inuse;
	int banNodeTime;
};

struct glob_type
{
	int lastTime;
	int lastSample;
	vec3_t playerTrail[2];
	int sampleTime[2];
};

extern glob_type glob;

// sentient.cpp
sentient_t *Sentient_Alloc();
sentient_t *Sentient_FirstSentient(int iTeamFlags);
sentient_t *Sentient_NextSentient(sentient_t *pPrevSentient, int iTeamFlags);
void Sentient_GetEyePosition(const sentient_t *self, float *vEyePosOut);
void Sentient_GetDebugEyePosition(const sentient_t *self, float *vEyePosOut);
float Sentient_GetHeadHeight(const sentient_t *self);
void Sentient_InvalidateNearestNode(sentient_t *self);
void __fastcall Sentient_SetEnemy(sentient_t *self, sentient_t *enemy, qboolean bNotify);
const char *Sentient_NameForTeam(team_t eTeam);
void Sentient_SetTeam(sentient_t *self, team_t eTeam);
void Sentient_ClaimNode(sentient_t *self, pathnode_t *node);
void Sentient_NodeClaimRevoked(sentient_t *self, pathnode_t *node);
void Sentient_StealClaimNode(sentient_t *self, sentient_t *other);
void G_InitSentients();
bool Sentient_NearestNodeDirty(sentient_t *self, unsigned char originChanged);
void Sentient_GetOrigin(const sentient_t *self, float *vOriginOut);
void Sentient_GetVelocity(const sentient_t *self, float *vVelOut);
void Sentient_UpdateActualChainPos(sentient_t *self);
pathnode_t *Sentient_NearestNode(sentient_t *self);
pathnode_t *__fastcall Sentient_NearestNodeSuppressed(sentient_t *self, vec2_t *vNormal, float *fDist, int iPlaneCount);
void Sentient_BanNearNodes(sentient_t *self);
void Sentient_ReadGlob(SaveGame *save);
void Sentient_Dissociate(sentient_t *pSentient);
void Sentient_Free(sentient_t *sentient);
void Sentient_WriteGlob(SaveGame *save);
void Sentient_UpdatePlayerTrail(gentity_t *ent);
void Sentient_GetTrailPos(sentient_t *self, float *pos, int *time);

// sentient_script_cmd.cpp
BuiltinMethod Sentient_GetMethod(const char **pName);
void SentientCmd_GetEnemySqDist(scr_entref_t entref);
void SentientCmd_GetClosestEnemySqDist(scr_entref_t entref);

// sentient_fields.cpp
void GScr_AddFieldsForSentient();
void Scr_SetSentientField(sentient_t *sentient, int offset);
void Scr_GetSentientField(sentient_t *sentient, int offset);
