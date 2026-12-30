#pragma once

// Script handles of the game: animscripts and scr_data_t

#include "actor_corpse.h"

struct ScriptFunctions
{
	int maxSize;
	int count;
	scr_func_t *address;
};

struct scr_animscript_t
{
	scr_func_t func;
	scr_string_t name;
};

struct scr_data_t
{
	scr_func_t levelscript;
	scr_func_t scripted_init;
	struct {
		scr_animtree_t tree;
		scr_anim_t root;
	} generic_human;
	struct {
		scr_animscript_t combat;
		scr_animscript_t concealment_crouch;
		scr_animscript_t concealment_prone;
		scr_animscript_t concealment_stand;
		scr_animscript_t cover_crouch;
		scr_animscript_t cover_left;
		scr_animscript_t cover_prone;
		scr_animscript_t cover_right;
		scr_animscript_t cover_stand;
		scr_animscript_t cover_wide_left;
		scr_animscript_t cover_wide_right;
		scr_animscript_t death;
		scr_animscript_t grenade_return_throw;
		scr_animscript_t init;
		scr_animscript_t pain;
		scr_animscript_t move;
		scr_animscript_t scripted;
		scr_animscript_t stop;
		scr_animscript_t grenade_cower;
		scr_animscript_t weapons[127];
	} anim;
	scr_func_t delete_;
	scr_func_t initstructs;
	scr_func_t createstruct;
	XAnimTree_s *actorXAnimTrees[32];
	corpseInfo_t actorCorpseInfo[64];
	XAnimTree_s *actorBackupXAnimTree;
	actorBackup_s *actorBackup;
	XAnimTree_s *actorXAnimClientTrees[96];
	bool actorXAnimClientTreesInuse[96];
	int actorFreeClientTree;
};

struct AITypeScript
{
	scr_func_t main;
	scr_func_t precache;
	scr_func_t spawner;
};

extern ALIGNED(128) scr_data_t g_scr_data;

unsigned int GScr_AllocString(const char *string);
void Scr_LoadLevel();
void GScr_FreeScripts();
int G_GetHintStringIndex(int *piIndex, const char *pszString);
void G_InitObjectives();
qboolean PrintObjectiveUpdate(unsigned int state, const char *objectiveDesc);
void Scr_SightTracePassed();
void GScr_SetMissionDvar();
void GScr_GetNumParts();
void GScr_GetPartName();
XAnimTree_s *GScr_GetEntAnimTree(gentity_t *ent);
void G_UpdateAnim(gentity_t *ent);
void DumpAnimCommand(const char *funcName, XAnimTree_s *tree, unsigned int anim, int root, float weight, float time, float rate);
int GScr_GetScriptMenuIndex(const char *pszMenu);
void Scr_SetOrigin(gentity_t *ent, int offset);
void Scr_SetAngles(gentity_t *ent, int offset);
void Scr_SetHealth(gentity_t *ent, int offset);
void Scr_BulletTracer();
void Scr_BulletSpread();
void Scr_MagicBullet();
void Scr_ConstructMessageString(int firstParmIndex, int lastParmIndex, const char *errorContext, char *string, int stringLimit);
void GScr_SetFriendlyChain(scr_entref_t entref);
void GScr_GetTagAngles(scr_entref_t entref);
void GScr_GetTagOrigin(scr_entref_t entref);
void ScrCmd_Show(scr_entref_t entref);
void ScrCmd_Hide(scr_entref_t entref);
void GScr_EnableGrenadeTouchDamage(scr_entref_t entref);
void GScr_DisableGrenadeTouchDamage(scr_entref_t entref);
void GScr_EnableGrenadeBounce(scr_entref_t entref);
void GScr_DisableGrenadeBounce(scr_entref_t entref);
void GScr_EnableAimAssist(scr_entref_t entref);
void GScr_DisableAimAssist(scr_entref_t entref);
void GScr_MakeFakeAI(scr_entref_t entref);
void GScr_SetLookatText(scr_entref_t entref);
void GScr_SetSingleAnimScript(ScriptFunctions *functions, scr_animscript_t *pAnim, const char *name);
void ScrCmd_animscriptedInternal(scr_entref_t entref, qboolean bDelayForActor);
void G_SetAnimTree(gentity_t *ent, scr_animtree_t *animtree);
void ScrCmd_stopanimscripted(scr_entref_t entref);
void GScr_SetScripts(ScriptFunctions *functions);
