#include "../qcommon/qcommon.h"
#include "g_local.h"
#include "../server/server.h"

/*
==================
GScr_LoadScriptAndLabel
==================
*/
static bool GScr_LoadScriptAndLabel( const char *filename, const char *label, ScriptFunctions *functions )
{
	scr_func_t func;

	if ( functions->count >= functions->maxSize )
	{
		Com_Printf("CODE ERROR: GScr_LoadScriptAndLabel: functions->maxSize exceeded\n");
		return false;
	}

	if ( !Scr_LoadScript(filename) )
	{
		functions->address[functions->count++] = 0;
		Com_Printf("Could not find script '%s'\n", filename);
		return false;
	}

	func = Scr_GetFunctionHandle(filename, label);
	functions->address[functions->count++] = func;
	if ( !func )
	{
		Com_Printf("Could not find label '%s' in script '%s'\n", label, filename);
		return false;
	}

	return true;
}

/*
==================
GScr_LoadSingleAnimScript
==================
*/
static void GScr_LoadSingleAnimScript( const char *name, ScriptFunctions *functions )
{
	char filename[64];

	Com_sprintf(filename, sizeof(filename), "animscripts/%s", name);
	GScr_LoadScriptAndLabel(filename, "main", functions);
}

/*
==================
GScr_LoadAnimScripts
==================
*/
static void GScr_LoadAnimScripts( ScriptFunctions *functions )
{
	GScr_LoadSingleAnimScript("combat", functions);
	GScr_LoadSingleAnimScript("concealment_crouch", functions);
	GScr_LoadSingleAnimScript("concealment_prone", functions);
	GScr_LoadSingleAnimScript("concealment_stand", functions);
	GScr_LoadSingleAnimScript("cover_crouch", functions);
	GScr_LoadSingleAnimScript("cover_left", functions);
	GScr_LoadSingleAnimScript("cover_prone", functions);
	GScr_LoadSingleAnimScript("cover_right", functions);
	GScr_LoadSingleAnimScript("cover_stand", functions);
	GScr_LoadSingleAnimScript("cover_wide_left", functions);
	GScr_LoadSingleAnimScript("cover_wide_right", functions);
	GScr_LoadSingleAnimScript("death", functions);
	GScr_LoadSingleAnimScript("grenade_return_throw", functions);
	GScr_LoadSingleAnimScript("init", functions);
	GScr_LoadSingleAnimScript("pain", functions);
	GScr_LoadSingleAnimScript("move", functions);
	GScr_LoadSingleAnimScript("scripted", functions);
	GScr_LoadSingleAnimScript("stop", functions);
	GScr_LoadSingleAnimScript("grenade_cower", functions);
	GScr_LoadScriptAndLabel("animscripts/scripted", "init", functions);
}

/*
==================
GScr_LoadLevelScript
==================
*/
static void GScr_LoadLevelScript( const char *mapname, ScriptFunctions *functions )
{
	char filename[64];

	Com_sprintf(filename, sizeof(filename), "maps/%s", mapname);
	GScr_LoadScriptAndLabel(filename, "main", functions);
}

/*
==================
GScr_LoadScriptsAndAnimsForEntities
==================
*/
static void GScr_LoadScriptsAndAnimsForEntities( ScriptFunctions *functions )
{
	const char *classname;
	char filename[64];
	const char *animscript;
	unsigned int actorArray;
	unsigned int animscriptArray;
	const char *weaponinfoname;
	int weaponslot;
	WeaponDef *weapDef;
	SpawnVar spawnVar;

	if ( !G_ParseSpawnVars(&spawnVar) )
	{
		Com_Error(ERR_DROP, "\x15" "GScr_LoadScriptsAndAnimsForEntities: no entities");
	}

	actorArray = Scr_InitStringSet();
	animscriptArray = Scr_InitStringSet();

	while ( G_ParseSpawnVars(&spawnVar) )
	{
		G_SpawnStringInternal(&spawnVar, "classname", "", &classname);

		if ( !strnicmp(classname, "actor_", 6) )
		{
			classname += 6;
			if ( Scr_AddStringSet(actorArray, classname) )
			{
				Com_sprintf(filename, sizeof(filename), "aitype/%s", classname);
				GScr_LoadScriptAndLabel(filename, "main", functions);
				GScr_LoadScriptAndLabel(filename, "precache", functions);
				GScr_LoadScriptAndLabel(filename, "spawner", functions);
			}
		}
		else if ( !I_stricmp(classname, "node_negotiation_begin") )
		{
			G_SpawnStringInternal(&spawnVar, "animscript", "", &animscript);
			if ( *animscript && Scr_AddStringSet(animscriptArray, animscript) )
			{
				Com_sprintf(filename, sizeof(filename), "animscripts/traverse/%s", animscript);
				GScr_LoadScriptAndLabel(filename, "main", functions);
			}
		}
		else if ( !stricmp(classname, "misc_mg42") || !stricmp(classname, "misc_turret") )
		{
			G_SpawnStringInternal(&spawnVar, "weaponinfo", "", &weaponinfoname);
			weaponslot = G_GetWeaponIndexForName(weaponinfoname);
			if ( !weaponslot )
			{
				Com_Printf("ERROR: could not find weapon info '%s' for %s\n", weaponinfoname, classname);
			}
			else
			{
				weapDef = BG_GetWeaponDef(weaponslot);
				if ( weapDef->weaponClass != WEAPCLASS_TURRET )
				{
					Com_Printf("ERROR: weapClass in weapon info '%s' for %s must be 'turret'\n", weaponinfoname, classname);
				}
				else if ( *weapDef->script )
				{
					GScr_LoadSingleAnimScript(weapDef->script, functions);
				}
			}
		}
	}

	Scr_ShutdownStringSet(actorArray);
	Scr_ShutdownStringSet(animscriptArray);
	SV_ResetEntityParsePoint();
}

/*
==================
GScr_LoadEntities
==================
*/
void GScr_LoadEntities()
{
	const char *classname;
	const char *weaponinfoname;
	SpawnVar spawnVar;

	if ( !G_ParseSpawnVars(&spawnVar) )
	{
		Com_Error(ERR_DROP, "\x15" "GScr_LoadScriptsAndAnimsForEntities: no entities");
	}

	while ( G_ParseSpawnVars(&spawnVar) )
	{
		G_SpawnStringInternal(&spawnVar, "classname", "", &classname);

		if ( !stricmp(classname, "misc_mg42") || !stricmp(classname, "misc_turret") )
		{
			G_SpawnStringInternal(&spawnVar, "weaponinfo", "", &weaponinfoname);
			G_GetWeaponIndexForName(weaponinfoname);
		}
	}

	SV_ResetEntityParsePoint();
}

/*
==================
GScr_LoadScripts
==================
*/
void GScr_LoadScripts( const char *mapname, ScriptFunctions *functions )
{
	Scr_BeginLoadScripts();
	GScr_LoadScriptAndLabel("codescripts/delete", "main", functions);
	GScr_LoadScriptAndLabel("codescripts/struct", "initstructs", functions);
	GScr_LoadScriptAndLabel("codescripts/struct", "createstruct", functions);
	GScr_LoadAnimScripts(functions);
	GScr_LoadLevelScript(mapname, functions);
	GScr_LoadScriptsAndAnimsForEntities(functions);
	Scr_PostCompileScripts();
}
