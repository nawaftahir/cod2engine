#include "g_local.h"
#include "savememory.h"
#include "../script/script_public.h"
#include "../stringed/stringed_public.h"
#include "../universal/com_sndalias.h"

#define LOCALIZATION_ERROR_PREFIX "UNLOCALIZED: "
#define MAX_ICON_NAME_LEN 64
#define MAX_OBJECTIVE_POSITIONS 8

extern const float scr_unusedFloat32;
const float scr_unusedFloat32 = 32.0f;
static const float SIGHT_MIN_VISIBILITY = 0.2f;

ALIGNED(128) scr_data_t g_scr_data;


/*
===============
GScr_AllocString
===============
*/
unsigned int GScr_AllocString( const char *s )
{
	return Scr_AllocString(s, 1);
}

/*
===============
Scr_LoadLevel
===============
*/
void Scr_LoadLevel()
{
	unsigned short handle;

	if ( !g_scr_data.levelscript )
	{
		return;
	}

	handle = Scr_ExecThread(g_scr_data.levelscript, 0);
	Scr_FreeThread(handle);
}

/*
===============
GScr_SetScriptAndLabel
===============
*/
int GScr_SetScriptAndLabel( ScriptFunctions *functions, const char *filename, const char *name, qboolean bEnforceExists )
{
	int func;

	if ( functions->count >= functions->maxSize )
	{
		Com_Error(ERR_DROP, "CODE ERROR: GScr_SetScriptAndLabel: functions->maxSize exceeded");
	}

	func = functions->address[functions->count++];

	if ( !func && bEnforceExists )
	{
		Com_Error(ERR_DROP, "\x15" "Could not find label '%s' in script '%s'", name, filename);
	}

	return func;
}

/*
===============
GScr_SetLevelScript
===============
*/
void GScr_SetLevelScript( ScriptFunctions *functions )
{
	char filename[MAX_QPATH];
	const char *mapname;

	mapname = Dvar_GetString("mapname");

	if ( !I_strnicmp(mapname, "mp/", 3) || !I_strnicmp(mapname, "mp\\", 3) )
	{
		g_scr_data.levelscript = 0;
		return;
	}

	Com_sprintf(filename, sizeof(filename), "maps/%s", mapname);
	g_scr_data.levelscript = GScr_SetScriptAndLabel(functions, filename, "main", qfalse);
}

/*
===============
GScr_AnimscriptAlloc
===============
*/
void *GScr_AnimscriptAlloc( int size )
{
	return Hunk_AllocLowInternal(size);
}

/*
===============
GScr_SetScriptsAndAnimsForEntities
===============
*/
void GScr_SetScriptsAndAnimsForEntities( ScriptFunctions *functions )
{
	char filename[MAX_QPATH];
	const char *classname;
	const char *animscript;
	AITypeScript *typeScript;
	int animscriptfunc;

	if ( !G_ParseSpawnVars(&level.spawnVar) )
	{
		Com_Error(ERR_DROP, "\x15" "GScr_SetScriptsAndAnimsForEntities: no entities");
	}

	while ( G_ParseSpawnVars(&level.spawnVar) )
	{
		G_SpawnString("classname", "", &classname);

		if ( !strnicmp(classname, "actor_", 6) )
		{
			classname += 6;

			if ( !Hunk_FindDataForFile(0, classname) )
			{
				typeScript = (AITypeScript *)Hunk_AllocLowInternal(sizeof(AITypeScript));
				Com_sprintf(filename, sizeof(filename), "aitype/%s", classname);
				typeScript->main = GScr_SetScriptAndLabel(functions, filename, "main", qtrue);
				typeScript->precache = GScr_SetScriptAndLabel(functions, filename, "precache", qtrue);
				typeScript->spawner = GScr_SetScriptAndLabel(functions, filename, "spawner", qtrue);
				Hunk_SetDataForFile(0, classname, typeScript, GScr_AnimscriptAlloc);
			}
		}
		else if ( !I_stricmp(classname, "node_negotiation_begin") )
		{
			G_SpawnString("animscript", "", &animscript);

			if ( animscript[0] && !Hunk_FindDataForFile(1, animscript) )
			{
				Com_sprintf(filename, sizeof(filename), "animscripts/traverse/%s", animscript);
				animscriptfunc = GScr_SetScriptAndLabel(functions, filename, "main", qtrue);
				Hunk_SetDataForFile(1, animscript, (void *)animscriptfunc, GScr_AnimscriptAlloc);
			}
		}
		else if ( !stricmp(classname, "misc_mg42") || !stricmp(classname, "misc_turret") )
		{
			SP_turret_XAnimPrecache(functions, classname);
		}
	}

	SV_ResetEntityParsePoint();
}

/*
===============
GScr_FindAnimTree
===============
*/
scr_animtree_t GScr_FindAnimTree( const char *filename, qboolean bEnforceExists )
{
	scr_animtree_t tree;

	tree = Scr_FindAnimTree(filename);

	if ( !tree.anims && bEnforceExists )
	{
		Com_Error(ERR_DROP, "\x15" "Could not find animation tree '%s'", filename);
	}

	return tree;
}

// Original name unknown.
/*
===============
GScr_FindAnims
===============
*/
void GScr_FindAnims()
{
	Scr_FindAnim("generic_human", "root", &g_scr_data.generic_human.root, 1);
}

/*
===============
GScr_FindAnimTrees
===============
*/
void GScr_FindAnimTrees()
{
	g_scr_data.generic_human.tree = GScr_FindAnimTree("generic_human", qtrue);
}

/*
===============
GScr_SetSingleAnimScript
===============
*/
void GScr_SetSingleAnimScript( ScriptFunctions *functions, scr_animscript_t *pAnim, const char *name )
{
	char filename[MAX_QPATH];

	Com_sprintf(filename, sizeof(filename), "animscripts/%s", name);
	pAnim->func = GScr_SetScriptAndLabel(functions, filename, "main", qtrue);
	pAnim->name = GScr_AllocString(name);
}

/*
===============
GScr_SetAnimScripts
===============
*/
void GScr_SetAnimScripts( ScriptFunctions *functions )
{
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.combat, "combat");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.concealment_crouch, "concealment_crouch");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.concealment_prone, "concealment_prone");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.concealment_stand, "concealment_stand");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.cover_crouch, "cover_crouch");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.cover_left, "cover_left");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.cover_prone, "cover_prone");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.cover_right, "cover_right");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.cover_stand, "cover_stand");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.cover_wide_left, "cover_wide_left");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.cover_wide_right, "cover_wide_right");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.death, "death");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.grenade_return_throw, "grenade_return_throw");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.init, "init");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.pain, "pain");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.move, "move");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.scripted, "scripted");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.stop, "stop");
	GScr_SetSingleAnimScript(functions, &g_scr_data.anim.grenade_cower, "grenade_cower");

	g_scr_data.scripted_init = GScr_SetScriptAndLabel(functions, "animscripts/scripted", "init", qtrue);
}

/*
===============
GScr_PostLoadScripts
===============
*/
void GScr_PostLoadScripts()
{
	for ( int classnum = 0; classnum < CLASS_NUM_COUNT; classnum++ )
	{
		Scr_SetClassMap(classnum);
	}

	GScr_AddFieldsForEntity();
	GScr_AddFieldsForHudElems();
	GScr_AddFieldsForPathnode();
	GScr_AddFieldsForVehicleNode();
	GScr_AddFieldsForRadiant();
}

/*
===============
Hunk_AllocXAnimCreate
===============
*/
void *Hunk_AllocXAnimCreate( int size )
{
	return Hunk_AllocLowInternal(size);
}

/*
===============
GScr_SetScripts
===============
*/
void GScr_SetScripts( ScriptFunctions *functions )
{
	g_scr_data.delete_ = GScr_SetScriptAndLabel(functions, "codescripts/delete", "main", qtrue);
	g_scr_data.initstructs = GScr_SetScriptAndLabel(functions, "codescripts/struct", "initstructs", qtrue);
	g_scr_data.createstruct = GScr_SetScriptAndLabel(functions, "codescripts/struct", "createstruct", qtrue);

	GScr_SetAnimScripts(functions);
	GScr_SetLevelScript(functions);
	GScr_SetScriptsAndAnimsForEntities(functions);
	GScr_PostLoadScripts();
	Scr_EndLoadScripts();
	GScr_FindAnims();
	Scr_PrecacheAnimTrees(Hunk_AllocXAnimCreate, 1);
	GScr_FindAnimTrees();
	Scr_EndLoadAnimTrees();
}

/*
===============
GScr_FreeScripts
===============
*/
void GScr_FreeScripts()
{
	for ( int classnum = 0; classnum < CLASS_NUM_COUNT; classnum++ )
	{
		Scr_RemoveClassMap(classnum);
	}
}

/*
===============
GetEntity
===============
*/
gentity_t* GetEntity( scr_entref_t entref )
{
	if ( entref.classnum == CLASS_NUM_ENTITY )
	{
		assert(entref.entnum < MAX_GENTITIES);
		return &g_entities[entref.entnum];
	}

	Scr_ObjectError("not an entity");
	return NULL;
}

/*
===============
GetPlayerEntity
===============
*/
gentity_t* GetPlayerEntity( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);

	if ( !ent->client )
	{
		Scr_Error(va("only valid on players; called on entity %i at %.0f %.0f %.0f classname %s targetname %s\n",
		             entref.entnum,
		             ent->r.currentOrigin[0],
		             ent->r.currentOrigin[1],
		             ent->r.currentOrigin[2],
		             SL_ConvertToString(ent->classname),
		             ent->targetname ? SL_ConvertToString(ent->targetname) : "<undefined>"));
	}

	return ent;
}

/*
===============
print
===============
*/
void print()
{
	int numParams;
	int i;

	if ( g_NoScriptSpam->current.boolean )
	{
		return;
	}

	numParams = Scr_GetNumParam();

	for ( i = 0; i < numParams; i++ )
	{
		Com_Printf("%s", Scr_GetDebugString(i));
	}
}

/*
===============
println
===============
*/
void println()
{
	if ( g_NoScriptSpam->current.boolean )
	{
		return;
	}

	print();
	Com_Printf("\n");
}

/*
===============
Scr_LocalizationError
===============
*/
void Scr_LocalizationError( int iParm, const char *pszErrorMessage )
{
	Com_Error(ERR_LOCALIZATION, pszErrorMessage);
}

/*
===============
Scr_ValidateLocalizedStringRef
===============
*/
void Scr_ValidateLocalizedStringRef( int parmIndex, const char *token, int tokenLen )
{
	assert(token);
	assert(tokenLen >= 0);

	if ( tokenLen <= 1 )
	{
		return;
	}

	for ( int charIter = 0; charIter < tokenLen; charIter++ )
	{
		if ( !isalnum(token[charIter]) && token[charIter] != '_' )
		{
			Scr_ParamError(parmIndex, va("Illegal localized string reference: %s must contain only alpha-numeric characters and underscores", token));
		}
	}
}

/*
===============
Scr_ValidateNonLocalizedStringRef
===============
*/
bool Scr_ValidateNonLocalizedStringRef( int parmIndex, const char *token, int tokenLen, const char *errorContext )
{
	int charIndex;

	for ( charIndex = 0; charIndex < tokenLen; charIndex++ )
	{
		if ( token[charIndex] == 20 || token[charIndex] == 21 || token[charIndex] == 22 )
		{
			Scr_ParamError(parmIndex, va("bad escape character (%i) present in string", token[charIndex]));
		}

		if ( isalpha(token[charIndex]) )
		{
			if ( loc_warningsAsErrors->current.boolean )
			{
				Scr_LocalizationError(parmIndex, va("non-localized %s strings are not allowed to have letters in them: \"%s\"", errorContext, token));
			}
			else
			{
				Com_Printf("^3WARNING: Non-localized %s string is not allowed to have letters in it. Must be changed over to a localized" " string: \"%s\"\n", errorContext, token);
			}

			return false;
		}
	}

	return true;
}

/*
===============
Scr_NonLocalizedStringErrorPrefix
===============
*/
int Scr_NonLocalizedStringErrorPrefix( int parmIndex, int tokenLen, const char *errorContext, int stringLen, unsigned int stringLimit, char *string )
{
	if ( !loc_warnings->current.boolean )
	{
		return stringLen;
	}

	if ( stringLen + tokenLen + sizeof(LOCALIZATION_ERROR_PREFIX) >= stringLimit )
	{
		Scr_ParamError(parmIndex, va("%s is too long. Max length is %i\n", errorContext, stringLimit));
	}

	memcpy(&string[stringLen], LOCALIZATION_ERROR_PREFIX, sizeof(LOCALIZATION_ERROR_PREFIX) - 1);
	return stringLen + sizeof(LOCALIZATION_ERROR_PREFIX) - 1;
}

/*
===============
Scr_IsValidMessageChar
===============
*/
qboolean Scr_IsValidMessageChar( char key )
{
	return key >= 31 && key <= 127;
}

/*
===============
Scr_ConstructMessageString
===============
*/
void Scr_ConstructMessageString( int firstParmIndex, int lastParmIndex, const char *errorContext, char *string, int stringLimit )
{
	int charIndex;
	int i;
	int stringLen;
	int tokenLen;
	const char *token;
	bool wasString;
	bool unlocalized;

	wasString = true;
	stringLen = 0;
	string[0] = 0;

	for ( i = firstParmIndex; i <= lastParmIndex; i++ )
	{
		if ( Scr_GetType(i) == VAR_ISTRING )
		{
			token = Scr_GetIString(i);
			tokenLen = strlen(token);

			Scr_ValidateLocalizedStringRef(i, token, tokenLen);

			if ( stringLen + tokenLen + 1 >= stringLimit )
			{
				Scr_ParamError(i, va("%s is too long. Max length is %i\n", errorContext, stringLimit));
			}

			if ( stringLen )
			{
				string[stringLen] = 20;
				stringLen++;
			}

			wasString = true;
		}
		else
		{
			token = Scr_GetString(i);
			tokenLen = strlen(token);

			unlocalized = !Scr_ValidateNonLocalizedStringRef(i, token, tokenLen, errorContext);

			if ( stringLen + tokenLen + 1 >= stringLimit )
			{
				Scr_ParamError(i, va("%s is too long. Max length is %i\n", errorContext, stringLimit));
			}

			if ( wasString )
			{
				string[stringLen] = 21;
				stringLen++;
			}

			wasString = false;

			if ( unlocalized )
			{
				stringLen = Scr_NonLocalizedStringErrorPrefix(i, tokenLen, errorContext, stringLen, stringLimit, string);
			}
		}

		for ( charIndex = 0; charIndex < tokenLen; charIndex++ )
		{
			if ( !Scr_IsValidMessageChar(token[charIndex]) )
			{
				string[stringLen] = '.';
			}
			else
			{
				string[stringLen] = token[charIndex];
			}

			stringLen++;
		}
	}

	string[stringLen] = 0;
}

/*
===============
Scr_MakeGameMessage
===============
*/
void Scr_MakeGameMessage( const char *pszCmd )
{
	char string[MAX_STRING_CHARS];

	Scr_ConstructMessageString(0, Scr_GetNumParam() - 1, "Game Message", string, sizeof(string));
	SV_GameSendServerCommand(-1, va("%s \"%s\"", pszCmd, string));
}

/*
===============
iprintln
===============
*/
void iprintln()
{
	Scr_MakeGameMessage("gm");
}

/*
===============
iprintlnbold
===============
*/
void iprintlnbold()
{
	Scr_MakeGameMessage("gmb");
}

/*
===============
GScr_print3d
===============
*/
void GScr_print3d()
{
	vec3_t origin;
	const char *text;
	vec4_t color;
	vec3_t rgb;
	float scale;

	scale = 1.0f;
	color[0] = 1.0f;
	color[1] = 1.0f;
	color[2] = 1.0f;
	color[3] = 1.0f;

	switch ( Scr_GetNumParam() )
	{
	default:
		Scr_Error("illegal call to print3d()");
	case 5:
		scale = Scr_GetFloat(4);
	case 4:
		color[3] = Scr_GetFloat(3);
	case 3:
		Scr_GetVector(2, rgb);
		VectorCopy(rgb, color);
	case 2:
		text = Scr_GetString(1);
		Scr_GetVector(0, origin);
		CL_AddDebugString(origin, color, scale, text, qtrue, 1);
	}
}

/*
===============
GScr_line
===============
*/
void GScr_line()
{
	vec3_t start;
	vec3_t end;
	vec4_t color;
	vec3_t rgb;
	int depthTest;

	depthTest = 0;
	color[0] = 1.0f;
	color[1] = 1.0f;
	color[2] = 1.0f;
	color[3] = 1.0f;

	switch ( Scr_GetNumParam() )
	{
	default:
		Scr_Error("illegal call to line()");
	case 5:
		depthTest = Scr_GetInt(4);
	case 4:
		color[3] = Scr_GetFloat(3);
	case 3:
		Scr_GetVector(2, rgb);
		VectorCopy(rgb, color);
	case 2:
		Scr_GetVector(1, end);
		Scr_GetVector(0, start);
		CL_AddDebugLine(start, end, color, depthTest, 0, qtrue);
	}
}

/*
===============
assertCmd
===============
*/
void assertCmd()
{
	if ( Scr_GetInt(0) )
	{
		return;
	}

	Scr_Error("assert fail");
}

/*
===============
assertexCmd
===============
*/
void assertexCmd()
{
	if ( Scr_GetInt(0) )
	{
		return;
	}

	Scr_Error(va("assert fail: %s", Scr_GetString(1)));
}

/*
===============
assertmsgCmd
===============
*/
void assertmsgCmd()
{
	Scr_Error(va("assert fail: %s", Scr_GetString(0)));
}

/*
===============
GScr_IsDefined
===============
*/
void GScr_IsDefined()
{
	int type = Scr_GetType(0);

	if ( type == VAR_POINTER )
	{
		type = Scr_GetPointerType(0);
		assert(type >= FIRST_OBJECT);
		Scr_AddInt(type < VAR_DEAD_THREAD && type != VAR_DEAD_ENTITY);
		return;
	}

	assert(type < FIRST_OBJECT);
	Scr_AddInt(type != VAR_UNDEFINED);
}

/*
===============
GScr_IsString
===============
*/
void GScr_IsString()
{
	Scr_AddInt(Scr_GetType(0) == VAR_STRING);
}

/*
===============
GScr_IsAlive
===============
*/
void GScr_IsAlive()
{
	gentity_t *ent;

	if ( Scr_GetType(0) == VAR_POINTER && Scr_GetPointerType(0) == VAR_ENTITY )
	{
		ent = Scr_GetEntity(0);

		if ( ent->actor )
		{
			if ( ent->actor->Physics.bIsAlive )
			{
				Scr_AddInt(true);
				return;
			}
		}
		else if ( ent->health > 0 )
		{
			Scr_AddInt(true);
			return;
		}
	}

	Scr_AddInt(false);
}

/*
===============
GScr_IsPlayer
===============
*/
void GScr_IsPlayer()
{
	if ( Scr_GetType(0) == VAR_POINTER && Scr_GetPointerType(0) == VAR_ENTITY && Scr_GetEntity(0)->client )
	{
		Scr_AddInt(true);
	}
	else
	{
		Scr_AddInt(false);
	}
}

/*
===============
GScr_IsAI
===============
*/
void GScr_IsAI()
{
	if ( Scr_GetType(0) == VAR_POINTER && Scr_GetPointerType(0) == VAR_ENTITY && Scr_GetEntity(0)->actor )
	{
		Scr_AddInt(true);
	}
	else
	{
		Scr_AddInt(false);
	}
}

/*
===============
GScr_IsSentient
===============
*/
void GScr_IsSentient()
{
	if ( Scr_GetType(0) == VAR_POINTER && Scr_GetPointerType(0) == VAR_ENTITY && Scr_GetEntity(0)->sentient )
	{
		Scr_AddInt(true);
	}
	else
	{
		Scr_AddInt(false);
	}
}

/*
===============
GScr_GetDvar
===============
*/
void GScr_GetDvar()
{
	const char *v2;
	const char *s;

	v2 = Scr_GetString(0);
	s = Dvar_GetVariantString(v2);
	Scr_AddString(s);
}

/*
===============
GScr_GetDvarInt
===============
*/
void GScr_GetDvarInt()
{
	const char *dvarName;
	const char *value;

	dvarName = Scr_GetString(0);
	value = Dvar_GetVariantString(dvarName);
	Scr_AddInt(atoi(value));
}

/*
===============
GScr_GetDvarFloat
===============
*/
void GScr_GetDvarFloat()
{
	const char *dvarName;
	const char *str;
	float val;

	dvarName = Scr_GetString(0);
	str = Dvar_GetVariantString(dvarName);
	val = (float)atof(str);
	Scr_AddFloat(val);
}

/*
===============
GScr_GetDebugDvar
===============
*/
void GScr_GetDebugDvar()
{
	const char *dvarName;
	dvar_t *dvar;

	dvarName = Scr_GetString(0);
	dvar = Dvar_FindVar(dvarName);

	if ( dvar )
	{
		Scr_AddString(Dvar_DisplayableValue(dvar));
	}
	else
	{
		Scr_AddString("");
	}
}

/*
===============
GScr_GetDebugDvarInt
===============
*/
void GScr_GetDebugDvarInt()
{
	const char *dvarName;

	dvarName = Scr_GetString(0);
	Scr_AddInt(atoi(Dvar_GetVariantString(dvarName)));
}

/*
===============
GScr_GetDebugDvarFloat
===============
*/
void GScr_GetDebugDvarFloat()
{
	const char *dvarName;

	dvarName = Scr_GetString(0);
	Scr_AddFloat(atof(Dvar_GetVariantString(dvarName)));
}

/*
===============
GScr_SetDvar
===============
*/
void GScr_SetDvar()
{
	int i;
	int type;
	char string[MAX_STRING_CHARS];
	char outString[MAX_STRING_CHARS];
	const char *dvarName;
	const char *text;
	dvar_t *dvar;

	dvarName = Scr_GetString(0);
	type = Scr_GetType(1);

	if ( type == VAR_ISTRING )
	{
		Scr_ConstructMessageString(1, Scr_GetNumParam() - 1, "Dvar Value", string, sizeof(string));
		text = string;
	}
	else
	{
		text = Scr_GetString(1);
	}

	// no bounds check against outString's size
	memset(outString, 0, sizeof(outString));

	for ( i = 0; i < 0x2000 && text[i]; i++ )
	{
		outString[i] = text[i];

		if ( outString[i] == '"' )
		{
			outString[i] = '\'';
		}
	}

	if ( !Dvar_IsValidName(dvarName) )
	{
		Scr_Error(va("Dvar %s has an invalid dvar name", dvarName));
		return;
	}

	dvar = Dvar_FindVar(dvarName);

	if ( dvar )
	{
		if ( !( dvar->flags & DVAR_EXTERNAL ) )
		{
			Scr_Error(va("Invalid Dvar set: %s - Internal Dvars cannot be changed by script. Use 'setsaveddvar' to alter SAVED internal dvars\n", dvarName));
		}

		if ( !( dvar->flags & DVAR_EXTERNAL ) )
		{
			return;
		}
	}

	Dvar_SetFromStringByNameFromSource(dvarName, outString, DVAR_SOURCE_SCRIPT);
}

/*
===============
GScr_SetSavedDvar
===============
*/
void GScr_SetSavedDvar()
{
	int i;
	int type;
	char string[MAX_STRING_CHARS];
	char outString[MAX_STRING_CHARS];
	const char *dvarName;
	const char *text;
	dvar_t *dvar;

	dvarName = Scr_GetString(0);
	type = Scr_GetType(1);

	if ( type == VAR_ISTRING )
	{
		Scr_ConstructMessageString(1, Scr_GetNumParam() - 1, "Dvar Value", string, sizeof(string));
		text = string;
	}
	else
	{
		text = Scr_GetString(1);
	}

	// no bounds check against outString's size
	memset(outString, 0, sizeof(outString));

	for ( i = 0; i < 0x2000 && text[i]; i++ )
	{
		outString[i] = text[i];

		if ( outString[i] == '"' )
		{
			outString[i] = '\'';
		}
	}

	if ( !Dvar_IsValidName(dvarName) )
	{
		Scr_Error(va("Dvar %s has an invalid dvar name", dvarName));
		return;
	}

	dvar = Dvar_FindVar(dvarName);

	if ( dvar && ( dvar->flags & DVAR_SERVERINFO_NOUPDATE ) )
	{
		Dvar_SetFromStringByNameFromSource(dvarName, outString, DVAR_SOURCE_SCRIPT);
	}
	else
	{
		Scr_Error("setsaveddvar can only be called on dvars with the SAVED flag set");
	}
}

/*
===============
GScr_GetTime
===============
*/
void GScr_GetTime()
{
	Scr_AddInt(level.time);
}

static const char *difficultyStrings[] = { "easy", "medium", "hard", "fu" };

/*
===============
GScr_GetDifficulty
===============
*/
void GScr_GetDifficulty()
{
	Scr_AddString(difficultyStrings[g_gameskill->current.integer]);
}

/*
===============
Scr_GetEntByNum
===============
*/
void Scr_GetEntByNum()
{
	unsigned int entnum;

	entnum = Scr_GetInt(0);

	if ( entnum >= MAX_GENTITIES )
	{
		return;
	}

	gentity_t *ent = &g_entities[entnum];

	if ( !ent->r.inuse )
	{
		return;
	}

	Scr_AddEntity(ent);
}

/*
===============
Scr_GetTeamFlags
===============
*/
int Scr_GetTeamFlags( int i, const char *pszCaller )
{
	const char *pszTeamName;
	int teamflags;

	teamflags = 0;

	for ( ; i < Scr_GetNumParam(); i++ )
	{
		pszTeamName = Scr_GetString(i);

		if ( !stricmp(pszTeamName, "axis") )
		{
			teamflags |= 1 << TEAM_AXIS;
		}
		else if ( !stricmp(pszTeamName, "allies") )
		{
			teamflags |= 1 << TEAM_ALLIES;
		}
		else if ( !stricmp(pszTeamName, "neutral") )
		{
			teamflags |= 1 << TEAM_NEUTRAL;
		}
		else
		{
			Scr_Error(va("unknown team '%s' in %s (should be axis, allies, or neutral)", pszTeamName, pszCaller));
		}
	}

	return teamflags;
}

/*
===============
Scr_GetAIArray
===============
*/
void Scr_GetAIArray()
{
	int teamFlags;
	actor_t *actor;

	teamFlags = Scr_GetTeamFlags(0, "getaiarray");

	if ( !teamFlags )
	{
		teamFlags = ( 1 << TEAM_AXIS ) | ( 1 << TEAM_ALLIES ) | ( 1 << TEAM_NEUTRAL );
	}

	Scr_MakeArray();

	for ( actor = Actor_FirstActor(teamFlags); actor; actor = Actor_NextActor(actor, teamFlags) )
	{
		if ( actor->Physics.bIsAlive )
		{
			Scr_AddEntity(actor->ent);
			Scr_AddArray();
		}
	}
}

/*
===============
Scr_GetSpawnerArray
===============
*/
void Scr_GetSpawnerArray()
{
	int i;

	if ( Scr_GetNumParam() )
	{
		Scr_Error("cannot call getspawnerarray with parameters");
	}

	Scr_MakeArray();

	for ( i = 0; i < level.num_entities; i++ )
	{
		if ( level.gentities[i].r.inuse && level.gentities[i].s.eType == ET_ACTOR_SPAWNER )
		{
			Scr_AddEntity(&level.gentities[i]);
			Scr_AddArray();
		}
	}
}

/*
===============
Scr_GetSpawnerTeamArray
===============
*/
void Scr_GetSpawnerTeamArray()
{
	int i;
	int teamFlags;

	teamFlags = Scr_GetTeamFlags(0, "getspawnerteamarray");

	if ( !teamFlags )
	{
		Scr_Error("no team was specified - use getspawnerarray instead");
	}

	Scr_MakeArray();

	for ( i = 0; i < level.num_entities; i++ )
	{
		if ( level.gentities[i].r.inuse
		        && level.gentities[i].s.eType == ET_ACTOR_SPAWNER
		        && ( teamFlags & ( 1 << level.gentities[i].spawner.team ) ) )
		{
			Scr_AddEntity(&level.gentities[i]);
			Scr_AddArray();
		}
	}
}

/*
===============
Scr_GetWeaponModel
===============
*/
void Scr_GetWeaponModel()
{
	const char *pszWeaponName = Scr_GetString(0);
	int iWeaponIndex = G_GetWeaponIndexForName(pszWeaponName);

	if ( !iWeaponIndex )
	{
		if ( pszWeaponName[0] )
		{
			if ( I_stricmp(pszWeaponName, "none") )
			{
				Com_Printf(va("unknown weapon '%s' in getWeaponModel\n", pszWeaponName));
			}
		}

		Scr_AddString("");
		return;
	}

	Scr_AddString(BG_GetWeaponDef(iWeaponIndex)->worldModel);
}

/*
===============
GScr_GetAnimLength
===============
*/
void GScr_GetAnimLength()
{
	scr_anim_s anim;
	XAnim *anims;

	anim = Scr_GetAnim(0, NULL);
	anims = Scr_GetAnims(anim.tree);

	if ( !XAnimIsPrimitive(anims, anim.index) )
	{
		Scr_ParamError(0, "non-primitive animation has no concept of length");
	}

	Scr_AddFloat(XAnimGetLength(anims, anim.index));
}

/*
===============
GScr_AnimHasNotetrack
===============
*/
void GScr_AnimHasNotetrack()
{
	scr_anim_s anim;
	unsigned int notetrack;

	anim = Scr_GetAnim(0, NULL);
	notetrack = Scr_GetConstString(1);

	Scr_AddBool(XAnimNotetrackExists(Scr_GetAnims(anim.tree), anim.index, notetrack));
}

/*
===============
GScr_GetBrushModelCenter
===============
*/
void GScr_GetBrushModelCenter()
{
	Scr_Error("Depricated - use GetOrigin.\n");
}

/*
===============
GScr_GetKeyBinding
===============
*/
void GScr_GetKeyBinding()
{
	int iNumKeys;
	const char *pszBinding;
	char bindings[2][128];

	pszBinding = Scr_GetString(0);
	iNumKeys = CL_GetKeyBinding(pszBinding, bindings);

	Scr_MakeArray();
	Scr_AddIString(bindings[0]);
	Scr_AddArrayStringIndexed(scr_const.key1);
	Scr_AddIString(bindings[1]);
	Scr_AddArrayStringIndexed(scr_const.key2);
	Scr_AddInt(iNumKeys);
	Scr_AddArrayStringIndexed(scr_const.count);
}

/*
===============
GScr_GetCommandFromKey
===============
*/
void GScr_GetCommandFromKey()
{
	const char *binding;
	const char *command;

	binding = Scr_GetString(0);
	command = CL_GetCommandFromKey(binding);

	if ( command )
	{
		Scr_AddString(command);
	}
	else
	{
		Scr_AddString("");
	}
}

/*
===============
GScr_Spawn
===============
*/
void GScr_Spawn()
{
	unsigned int classname;
	vec3_t origin;
	gentity_t *ent;
	int iSpawnFlags;

	classname = Scr_GetConstString(0);
	Scr_GetVector(1, origin);

	if ( Scr_GetNumParam() > 2 )
	{
		iSpawnFlags = Scr_GetInt(2);
	}
	else
	{
		iSpawnFlags = 0;
	}

	ent = G_Spawn();

	Scr_SetString(&ent->classname, classname);
	VectorCopy(origin, ent->r.currentOrigin);
	ent->spawnflags = iSpawnFlags;

	if ( G_CallSpawnEntity(ent) )
	{
		Scr_AddEntity(ent);
	}
	else
	{
		Scr_Error(va("unable to spawn \"%s\" entity", SL_ConvertToString(classname)));
	}
}

/*
===============
GScr_SpawnVehicle
===============
*/
void GScr_SpawnVehicle()
{
	const char *modelname;
	unsigned int targetname;
	unsigned int vehicletype;
	vec3_t origin;
	vec3_t angles;
	gentity_t *ent;

	modelname = Scr_GetString(0);
	targetname = Scr_GetConstString(1);
	vehicletype = Scr_GetConstString(2);
	Scr_GetVector(3, origin);
	Scr_GetVector(4, angles);

	ent = G_Spawn();

	Scr_SetString(&ent->classname, scr_const.script_vehicle);
	G_SetModel(ent, modelname);
	Scr_SetString(&ent->targetname, targetname);
	VectorCopy(origin, ent->r.currentOrigin);
	VectorCopy(angles, ent->r.currentAngles);
	G_SpawnVehicle(ent, SL_ConvertToString(vehicletype), 0);
	Scr_AddEntity(ent);
}

/*
===============
GScr_SpawnTurret
===============
*/
void GScr_SpawnTurret()
{
	unsigned int classname;
	vec3_t origin;
	gentity_t *ent;
	const char *weaponName;

	classname = Scr_GetConstString(0);
	Scr_GetVector(1, origin);
	weaponName = Scr_GetString(2);

	ent = G_Spawn();

	Scr_SetString(&ent->classname, classname);
	VectorCopy(origin, ent->r.currentOrigin);
	G_SpawnTurret(ent, weaponName);

	Scr_AddEntity(ent);
}

/*
===============
GScr_PrecacheTurret
===============
*/
void GScr_PrecacheTurret()
{
	const char *name;

	if ( !level.initializing )
	{
		Scr_Error("precacheTurret must be called before any wait statements in the level script\n");
	}

	name = Scr_GetString(0);
	G_GetWeaponIndexForName(name);
}

/*
===============
ScrCmd_attach
===============
*/
void ScrCmd_attach( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);
	const char *modelName = Scr_GetString(0);
	unsigned int tagName = Scr_GetNumParam() >= 2 ? Scr_GetConstLowercaseString(1) : scr_const.emptystring;
	qboolean ignoreCollision = Scr_GetNumParam() >= 3 ? (qboolean)Scr_GetInt(2) : qfalse;

	if ( G_EntDetach(ent, modelName, tagName) )
	{
		Scr_Error(va("model '%s' already attached to tag '%s'", modelName, SL_ConvertToString(tagName)));
	}

	if ( !G_EntAttach(ent, modelName, tagName, ignoreCollision) )
	{
		Scr_Error("maximum attached models exceeded");
	}
}

/*
===============
ScrCmd_detach
===============
*/
void ScrCmd_detach( scr_entref_t entref )
{
	gentity_t *ent;
	const char *modelName;
	unsigned int tagName;

	ent = GetEntity(entref);
	modelName = Scr_GetString(0);
	tagName = Scr_GetNumParam() >= 2 ? Scr_GetConstLowercaseString(1) : scr_const.emptystring;

	if ( G_EntDetach(ent, modelName, tagName) )
	{
		return;
	}

	Com_Printf("Current attachments:\n");

	for ( int i = 0; i < MAX_MODEL_ATTACHMENTS + 1; i++ )
	{
		if ( !ent->attachModelNames[i] )
		{
			continue;
		}

		if ( !ent->attachTagNames[i] )
		{
			continue;
		}

		Com_Printf("model: '%s', tag: '%s'\n", G_ModelName(ent->attachModelNames[i]), SL_ConvertToString(ent->attachTagNames[i]));
	}

	Scr_Error(va("failed to detach model '%s' from tag '%s'", modelName, SL_ConvertToString(tagName)));
}

/*
===============
ScrCmd_detachAll
===============
*/
void ScrCmd_detachAll( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);
	G_EntDetachAll(ent);
}

/*
===============
ScrCmd_GetAttachSize
===============
*/
void ScrCmd_GetAttachSize( scr_entref_t entref )
{
	int i;
	gentity_t *ent = GetEntity(entref);

	for ( i = 0; i < MAX_MODEL_ATTACHMENTS + 1; i++ )
	{
		if ( !ent->attachModelNames[i] )
		{
			break;
		}
	}

	Scr_AddInt(i);
}

/*
===============
ScrCmd_GetAttachModelName
===============
*/
void ScrCmd_GetAttachModelName( scr_entref_t entref )
{
	unsigned int i;
	gentity_t *ent;

	ent = GetEntity(entref);
	i = Scr_GetInt(0);

	if ( i >= MAX_MODEL_ATTACHMENTS + 1 || !ent->attachModelNames[i] )
	{
		Scr_ParamError(0, "bad index");
	}

	Scr_AddString(G_ModelName(ent->attachModelNames[i]));
}

/*
===============
ScrCmd_GetAttachTagName
===============
*/
void ScrCmd_GetAttachTagName( scr_entref_t entref )
{
	unsigned int i;
	gentity_t *ent;

	ent = GetEntity(entref);
	i = Scr_GetInt(0);

	if ( i >= MAX_MODEL_ATTACHMENTS + 1 || !ent->attachModelNames[i] )
	{
		Scr_ParamError(0, "bad index");
	}

	assert(ent->attachTagNames[i]);
	Scr_AddConstString(ent->attachTagNames[i]);
}

/*
===============
ScrCmd_GetAttachIgnoreCollision
===============
*/
void ScrCmd_GetAttachIgnoreCollision( scr_entref_t entref )
{
	unsigned int i;
	gentity_t *ent;

	ent = GetEntity(entref);
	i = Scr_GetInt(0);

	if ( i >= MAX_MODEL_ATTACHMENTS + 1 || !ent->attachModelNames[i] )
	{
		Scr_ParamError(0, "bad index");
	}

	Scr_AddBool(( ent->attachIgnoreCollision & ( 1 << i ) ) != 0);
}

/*
===============
ScrCmd_LinkTo
===============
*/
void ScrCmd_LinkTo( scr_entref_t entref )
{
	gentity_t *ent;
	gentity_t *parent;
	unsigned int tagName;
	int numParam;
	vec3_t originOffset;
	vec3_t anglesOffset;

	ent = GetEntity(entref);

	if ( Scr_GetType(0) != VAR_POINTER || Scr_GetPointerType(0) != VAR_ENTITY )
	{
		Scr_ParamError(0, "not an entity");
	}

	if ( !(ent->flags & FL_SUPPORTS_LINKTO) )
	{
		Scr_ObjectError(va("entity (classname: '%s', type: '%s') does not currently support linkTo", SL_ConvertToString(ent->classname), G_GetEntityTypeName(ent)));
	}

	parent = Scr_GetEntity(0);
	numParam = Scr_GetNumParam();
	tagName = 0;

	if ( numParam >= 2 )
	{
		tagName = Scr_GetConstLowercaseString(1);

		if ( !SL_ConvertToString(tagName)[0] )
		{
			tagName = 0;
		}
	}

	if ( numParam <= 2 )
	{
		if ( G_EntLinkTo(ent, parent, tagName) )
		{
			return;
		}
	}
	else
	{
		Scr_GetVector(2, originOffset);
		Scr_GetVector(3, anglesOffset);

		if ( G_EntLinkToWithOffset(ent, parent, tagName, originOffset, anglesOffset) )
		{
			return;
		}
	}

	if ( !SV_DObjExists(parent) )
	{
		if ( !parent->model )
		{
			Scr_Error("failed to link entity since parent has no model");
		}

		Scr_Error(va("failed to link entity since parent model '%s' is invalid", G_ModelName(parent->model)));
	}

	assert(parent->model);

	if ( tagName )
	{
		if ( SV_DObjGetBoneIndex(parent, tagName) < 0 )
		{
			SV_DObjDumpInfo(parent);
			Scr_Error(va("failed to link entity since tag '%s' does not exist in parent model '%s'", SL_ConvertToString(tagName), G_ModelName(parent->model)));
		}
	}

	Scr_Error("failed to link entity due to link cycle");
}

/*
===============
ScrCmd_PlayerLinkToDelta
===============
*/
void ScrCmd_PlayerLinkToDelta( scr_entref_t entref )
{
	gentity_t *ent;
	gentity_t *parent;
	unsigned int tagName;
	int numParam;

	ent = GetEntity(entref);

	if ( Scr_GetType(0) != VAR_POINTER || Scr_GetPointerType(0) != VAR_ENTITY )
	{
		Scr_ParamError(0, "not an entity");
	}

	if ( !ent->client )
	{
		Scr_ObjectError("not a player entity");
	}

	assert(ent->flags & FL_SUPPORTS_LINKTO);

	parent = Scr_GetEntity(0);
	numParam = Scr_GetNumParam();
	tagName = 0;

	if ( numParam >= 2 )
	{
		tagName = Scr_GetConstLowercaseString(1);

		if ( !SL_ConvertToString(tagName)[0] )
		{
			tagName = 0;
		}
	}

	ent->client->linkAnglesFrac = numParam > 2 ? Scr_GetFloat(2) : 0;
	ent->client->linkAnglesLocked = false;
	ent->client->ps.pm_flags &= ~0x10000000;

	if ( !G_EntLinkTo(ent, parent, tagName) )
	{
		Scr_Error("failed to link entity due to link cycle");
	}
}

/*
===============
ScrCmd_PlayerLinkToAbsolute
===============
*/
void ScrCmd_PlayerLinkToAbsolute( scr_entref_t entref )
{
	gentity_t *ent;
	gentity_t *parent;
	unsigned int tagName;
	int numParam;

	ent = GetEntity(entref);

	if ( Scr_GetType(0) != VAR_POINTER || Scr_GetPointerType(0) != VAR_ENTITY )
	{
		Scr_ParamError(0, "Not an entity");
	}

	if ( !ent->client )
	{
		Scr_ObjectError("Not a player entity");
	}

	assert(ent->flags & FL_SUPPORTS_LINKTO);

	parent = Scr_GetEntity(0);
	numParam = Scr_GetNumParam();
	tagName = 0;

	if ( numParam >= 2 )
	{
		tagName = Scr_GetConstLowercaseString(1);

		if ( !SL_ConvertToString(tagName)[0] )
		{
			tagName = 0;
		}
	}

	ent->client->linkAnglesFrac = 1.0f;
	ent->client->linkAnglesLocked = true;
	ent->client->ps.pm_flags |= 0x10000000;

	if ( !G_EntLinkTo(ent, parent, tagName) )
	{
		Scr_Error("Failed to link entity due to link cycle");
	}
}

/*
===============
ScrCmd_Unlink
===============
*/
void ScrCmd_Unlink( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	G_EntUnlink(ent);

	if ( ent->client )
	{
		ent->client->linkAnglesFrac = 0;
		ent->client->linkAnglesLocked = false;
		ent->client->ps.pm_flags &= ~0x10000000;
	}
}

/*
===============
ScrCmd_EnableLinkTo
===============
*/
void ScrCmd_EnableLinkTo( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( ent->flags & FL_SUPPORTS_LINKTO )
	{
		Scr_ObjectError("entity already has linkTo enabled");
	}

	if ( ent->s.eType != ET_GENERAL || ent->physicsObject )
	{
		Scr_ObjectError(va("entity (classname: '%s', type: '%s') does not currently support enableLinkTo", SL_ConvertToString(ent->classname), G_GetEntityTypeName(ent)));
	}

	assert(!ent->client);
	ent->flags |= FL_SUPPORTS_LINKTO;
}

/*
===============
ScrCmd_DontInterpolate
===============
*/
void ScrCmd_DontInterpolate( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	// the entity branch toggles gentity flags, not s.eFlags
	if ( ent->client )
	{
		ent->client->ps.eFlags ^= EF_TELEPORT_BIT;
	}
	else
	{
		ent->flags ^= EF_TELEPORT_BIT;
	}
}

/*
===============
ScrCmd_dospawn
===============
*/
void ScrCmd_dospawn( scr_entref_t entref )
{
	gentity_t *ent;
	gentity_t *guy;
	unsigned int targetname;

	ent = GetEntity(entref);

	if ( ent->s.eType != ET_ACTOR_SPAWNER )
	{
		Scr_Error(va("dospawn can only be called on actor spawners\nattempted to call dospawn on entity with name '%s' of type '%s' at (%.0f %.0f %.0f)\n",
		             ent->targetname ? SL_ConvertToString(ent->targetname) : "<unnamed>",
		             SL_ConvertToString(ent->classname),
		             ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2]));
	}

	if ( ent->spawner.timestamp >= level.time )
	{
		return;
	}

	targetname = 0;

	if ( Scr_GetNumParam() == 1 )
	{
		targetname = Scr_GetConstString(0);
	}

	guy = SpawnActor(ent, targetname, CHECK_SPAWN);

	if ( guy )
	{
		ent->spawner.timestamp = level.time;
		Scr_AddEntity(guy);
	}
}

/*
===============
ScrCmd_StalingradSpawn
===============
*/
void ScrCmd_StalingradSpawn( scr_entref_t entref )
{
	gentity_t *ent;
	gentity_t *guy;
	unsigned int targetname;

	ent = GetEntity(entref);

	if ( ent->s.eType != ET_ACTOR_SPAWNER )
	{
		Scr_Error(va("dospawn can only be called on actor spawners\nattempted to call dospawn on entity with name '%s' of type '%s' at (%.0f %.0f %.0f)\n",
		             ent->targetname ? SL_ConvertToString(ent->targetname) : "<unnamed>",
		             SL_ConvertToString(ent->classname),
		             ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2]));
	}

	if ( ent->spawner.timestamp >= level.time )
	{
		return;
	}

	targetname = 0;

	if ( Scr_GetNumParam() == 1 )
	{
		targetname = Scr_GetConstString(0);
	}

	guy = SpawnActor(ent, targetname, FORCE_SPAWN);

	if ( guy )
	{
		ent->spawner.timestamp = level.time;
		Scr_AddEntity(guy);
	}
}

/*
===============
ScrCmd_GetOrigin
===============
*/
void ScrCmd_GetOrigin( scr_entref_t entref )
{
	gentity_t *ent;
	vec3_t origin;

	ent = GetEntity(entref);

	if ( ent->r.bmodel )
	{
		VectorAdd(ent->r.absmin, ent->r.absmax, origin);
		VectorScale(origin, 0.5f, origin);
	}
	else
	{
		VectorCopy(ent->r.currentOrigin, origin);
	}

	Scr_AddVector(origin);
}

/*
===============
ScrCmd_GetStance
===============
*/
void ScrCmd_GetStance( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( ent->client )
	{
		if ( ent->client->ps.pm_flags & PMF_PRONE )
		{
			Scr_AddConstString(scr_const.prone);
			return;
		}
		if ( ent->client->ps.pm_flags & PMF_DUCKED )
		{
			Scr_AddConstString(scr_const.crouch);
			return;
		}
		Scr_AddConstString(scr_const.stand);
	}
	else
	{
		Scr_Error("GetStance is only defined for players.");
	}
}

/*
===============
ScrCmd_MagicGrenade
===============
*/
void ScrCmd_MagicGrenade( scr_entref_t entref )
{
	gentity_t *ent;
	actor_t *pSelf;
	vec3_t vecParm;
	vec3_t origin;
	vec3_t calcedVel;
	vec3_t vLand;
	vec3_t vTargetPos;
	int grenadeTime;

	ent = GetEntity(entref);
	pSelf = ent->actor;

	if ( pSelf )
	{
		if ( Scr_GetNumParam() != 2 && Scr_GetNumParam() != 3 )
		{
			Scr_Error("<actor> MagicGrenade <origin> <target position> [time to blow (seconds)].\n");
		}

		Scr_GetVector(0, vecParm);
		VectorCopy(vecParm, origin);

		Scr_GetVector(1, vecParm);
		VectorCopy(vecParm, vTargetPos);

		Actor_Grenade_GetTossPositions(origin, vTargetPos, vLand, pSelf->iGrenadeWeaponIndex);

		if ( !Actor_Grenade_CheckMinimumEnergyToss(pSelf, origin, vLand, calcedVel)
		        && !Actor_Grenade_CheckMaximumEnergyToss(pSelf, origin, vLand, qfalse, calcedVel)
		        && !Actor_Grenade_CheckMaximumEnergyToss(pSelf, origin, vLand, qtrue, calcedVel)
		        && !Actor_Grenade_CheckGrenadeHintToss(pSelf, origin, vLand, calcedVel) )
		{
			Com_DPrintf("MagicGrenade: None of the methods worked (probably distance or blocked)...need a good failsafe or remove this print?\n");
			return;
		}

		if ( Scr_GetNumParam() == 3 )
		{
			grenadeTime = Scr_GetFloat(2) * 1000.0f;
		}
		else
		{
			grenadeTime = 5000;
		}

		if ( !pSelf->iGrenadeWeaponIndex )
		{
			Scr_Error(va("Actor [%s] doesn't have a grenade weapon set.", SL_ConvertToString(ent->classname)));
		}

		fire_grenade(ent, origin, calcedVel, pSelf->iGrenadeWeaponIndex, grenadeTime);
	}
	else
	{
		Scr_Error("MagicGrenade only supports actors.\n");
	}
}

/*
===============
ScrCmd_MagicGrenadeManual
===============
*/
void ScrCmd_MagicGrenadeManual( scr_entref_t entref )
{
	gentity_t *ent;
	actor_t *pSelf;
	vec3_t vecParm;
	vec3_t origin;
	vec3_t calcedVel;
	int grenadeTime;

	ent = GetEntity(entref);
	pSelf = ent->actor;

	if ( pSelf )
	{
		if ( Scr_GetNumParam() != 2 && Scr_GetNumParam() != 3 )
		{
			Scr_Error("<actor> MagicGrenadeManual <origin> <velocity> [time To Blow (seconds)].\n");
		}

		Scr_GetVector(0, vecParm);
		VectorCopy(vecParm, origin);

		Scr_GetVector(1, vecParm);
		VectorCopy(vecParm, calcedVel);

		if ( Scr_GetNumParam() == 3 )
		{
			grenadeTime = Scr_GetFloat(2) * 1000.0f;
		}
		else
		{
			grenadeTime = 5000;
		}

		if ( !pSelf->iGrenadeWeaponIndex )
		{
			Scr_Error(va("Actor [%s] doesn't have a grenade weapon set.", SL_ConvertToString(ent->classname)));
		}

		fire_grenade(ent, origin, calcedVel, pSelf->iGrenadeWeaponIndex, grenadeTime);
	}
	else
	{
		Scr_Error("MagicGrenadeManual only supports actors.\n");
	}
}

/*
===============
Scr_BulletSpread
===============
*/
void Scr_BulletSpread()
{
	weaponParms wp;
	vec3_t start;
	vec3_t end;
	float spread;

	Scr_GetVector(0, start);
	Scr_GetVector(1, end);
	spread = Scr_GetFloat(2);

	VectorSubtract(end, start, wp.forward);
	wp.weapDef = BG_GetWeaponDef(0);
	VectorCopy(start, wp.muzzleTrace);

	Vec3Normalize(wp.forward);
	VectorCopy(wp.forward, wp.gunForward);
	MakeNormalVectors(wp.forward, wp.right, wp.up);

	Bullet_Endpos(spread, end, &wp, 8192.0f);
	Scr_AddVector(end);
}

/*
===============
Scr_BulletTracer
===============
*/
void Scr_BulletTracer()
{
	vec3_t vStart;
	vec3_t vEnd;
	gentity_t *pTempEnt;

	Scr_GetVector(0, vStart);
	Scr_GetVector(1, vEnd);

	pTempEnt = G_TempEntity(vStart, EV_BULLET_TRACER);
	VectorCopy(vEnd, pTempEnt->s.origin2);
}

/*
===============
Scr_MagicBullet
===============
*/
void Scr_MagicBullet()
{
	int weapon;
	vec3_t vecIn;
	vec3_t source;
	vec3_t dir;
	weaponParms wp;
	const char *weapName;
	gentity_t *te;

	if ( Scr_GetNumParam() != 3 )
	{
		Scr_Error("MagicBullet weaponName sourceLoc destLoc.\n");
	}

	weapName = Scr_GetString(0);
	weapon = G_GetWeaponIndexForName(weapName);

	if ( !weapon )
	{
		Scr_Error(va("MagicBullet called with unknown weapon name %s\n", weapName));
	}

	Scr_GetVector(1, vecIn);
	VectorCopy(vecIn, source);

	Scr_GetVector(2, vecIn);
	VectorSubtract(vecIn, source, dir);

	wp.weapDef = BG_GetWeaponDef(weapon);
	VectorCopy(source, wp.muzzleTrace);
	Vec3Normalize(dir);
	VectorCopy(dir, wp.forward);
	VectorClear(wp.right);
	VectorClear(wp.up);

	if ( wp.weapDef->weaponType == WEAPTYPE_BULLET )
	{
		Bullet_Fire(&g_entities[ENTITYNUM_WORLD], 0, &wp, NULL);

		te = G_TempEntity(source, EV_FIRE_WEAPON);
		te->s.weapon = weapon;
	}
	else if ( wp.weapDef->weaponType == WEAPTYPE_GRENADE )
	{
		Scr_Error("MagicBullet only handle weapons of type bullet currently.\n");
	}
}

/*
===============
GScr_IsFiringTurret
===============
*/
void GScr_IsFiringTurret( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	Scr_AddBool(turret_IsFiring(ent));
}

/*
===============
GScr_SetFriendlyChain
===============
*/
void GScr_SetFriendlyChain( scr_entref_t entref )
{
	gentity_t *ent;
	pathnode_t *node;

	ent = GetEntity(entref);

	if ( !ent->client )
	{
		Scr_Error("Entity must be a player");
	}

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("sentient SetFriendlyChain <node>, where <none> is on a friendly chain.\n");
	}

	node = Scr_GetPathnode(0);

	if ( node->constant.wChainId < 1 )
	{
		int nodeIndex = Path_ConvertNodeToIndex(node);
		Scr_Error(va("Node %d (%.2f, %.2f, %.2f) is not a friendly chain node.\n", nodeIndex,
		             node->constant.vOrigin[0], node->constant.vOrigin[1], node->constant.vOrigin[2]));
	}

	ent->sentient->pActualChainPos = node;
}

/*
===============
GScr_UpdateTagInternal
===============
*/
void GScr_UpdateTagInternal( scr_entref_t entref )
{
	gentity_t *ent;
	unsigned int tagName;

	ent = GetEntity(entref);

	if ( entref.entnum == level.cachedTagMat.entnum
	        && level.time == level.cachedTagMat.time
	        && Scr_GetConstString(0) == level.cachedTagMat.name )
	{
		return;
	}

	if ( !SV_DObjExists(ent) )
	{
		Scr_ObjectError(va("entity has no model defined (classname '%s')", SL_ConvertToString(ent->classname)));
	}

	tagName = Scr_GetConstLowercaseString(0);

	if ( !G_DObjGetWorldTagMatrix(ent, tagName, level.cachedTagMat.tagMat) )
	{
		SV_DObjDumpInfo(ent);
		Scr_ParamError(0, va("tag '%s' does not exist in model '%s' (or any attached submodels)", SL_ConvertToString(tagName), G_ModelName(ent->model)));
	}

	level.cachedTagMat.entnum = entref.entnum;
	level.cachedTagMat.time = level.time;
	Scr_SetString(&level.cachedTagMat.name, Scr_GetConstString(0));
}

/*
===============
GScr_GetTagOrigin
===============
*/
void GScr_GetTagOrigin( scr_entref_t entref )
{
	GScr_UpdateTagInternal(entref);
	Scr_AddVector(level.cachedTagMat.tagMat[3]);
}

/*
===============
GScr_GetTagAngles
===============
*/
void GScr_GetTagAngles( scr_entref_t entref )
{
	vec3_t angles;

	GScr_UpdateTagInternal(entref);
	AxisToAngles(level.cachedTagMat.tagMat, angles);
	Scr_AddVector(angles);
}

/*
===============
ScrCmd_GetEye
===============
*/
void ScrCmd_GetEye( scr_entref_t entref )
{
	gentity_t *ent;
	vec3_t eye;

	ent = GetEntity(entref);

	if ( !ent->sentient )
	{
		Scr_Error(va("getEye must be called on an AI or player, not on a '%s'", SL_ConvertToString(ent->classname)));
	}

	Sentient_GetEyePosition(ent->sentient, eye);
	Scr_AddVector(eye);
}

/*
===============
ScrCmd_GetDebugEye
===============
*/
void ScrCmd_GetDebugEye( scr_entref_t entref )
{
	gentity_t *ent;
	vec3_t eye;

	ent = GetEntity(entref);

	if ( !ent->sentient )
	{
		Scr_Error(va("getDebugEye must be called on an AI or player, not on a '%s'", SL_ConvertToString(ent->classname)));
	}

	Sentient_GetDebugEyePosition(ent->sentient, eye);
	Scr_AddVector(eye);
}

/*
===============
ScrCmd_UseBy
===============
*/
void ScrCmd_UseBy( scr_entref_t entref )
{
	gentity_t *ent;
	gentity_t *pOther;
	void (*use)(gentity_t *, gentity_t *, gentity_t *);

	ent = GetEntity(entref);
	pOther = Scr_GetEntity(0);

	Scr_AddEntity(pOther);
	Scr_Notify(ent, scr_const.trigger, 1);

	use = entityHandlers[ent->handler].use;

	if ( use )
	{
		use(ent, pOther, pOther);
	}
}

/*
===============
ScrCmd_IsTouching
===============
*/
void ScrCmd_IsTouching( scr_entref_t entref )
{
	gentity_t *pEnt;
	gentity_t *pOther;
	gentity_t *pTemp;
	vec3_t vMins;
	vec3_t vMaxs;
	int bTouching;

	bTouching = 0;
	pEnt = GetEntity(entref);

	if ( pEnt->r.bmodel || pEnt->r.svFlags & ( SVF_CYLINDER | SVF_DISK ) )
	{
		pTemp = pEnt;
		pEnt = Scr_GetEntity(0);

		if ( pEnt->r.bmodel || pEnt->r.svFlags & ( SVF_CYLINDER | SVF_DISK ) )
		{
			Scr_Error("istouching cannot be called on 2 brush/cylinder entities");
		}

		pOther = pTemp;
	}
	else
	{
		pOther = Scr_GetEntity(0);
	}

	assert(pEnt);
	assert(pEnt->r.maxs[0] >= pEnt->r.mins[0]);
	assert(pEnt->r.maxs[1] >= pEnt->r.mins[1]);
	assert(pEnt->r.maxs[2] >= pEnt->r.mins[2]);

	VectorAdd(pEnt->r.currentOrigin, pEnt->r.mins, vMins);
	VectorAdd(pEnt->r.currentOrigin, pEnt->r.maxs, vMaxs);

	ExpandBoundsToWidth(vMins, vMaxs);
	bTouching = SV_EntityContact(vMins, vMaxs, pOther);
	Scr_AddInt(bTouching);
}

/*
===============
ParsePlaySoundCmd
===============
*/
void ParsePlaySoundCmd( scr_entref_t entref, int event, int notifyevent )
{
	gentity_t *ent;
	const char *pszSoundName;
	unsigned int notifyString;
	SoundAlias soundIndex;
	qboolean stoppable;

	ent = GetEntity(entref);
	pszSoundName = Scr_GetString(0);

	if ( !Com_FindSoundAlias(pszSoundName) )
	{
		Scr_ParamError(0, va("unknown sound alias '%s'", pszSoundName));
	}

	soundIndex = G_SoundAliasIndexTransient(pszSoundName);
	ent->r.svFlags &= ~SVF_NOCLIENT;
	stoppable = qfalse;
	notifyString = 0;

	switch ( Scr_GetNumParam() )
	{
	case 3:
		stoppable = Scr_GetInt(2);
	case 2:
		notifyString = Scr_GetConstString(1);
	case 1:
		break;
	default:
		Scr_Error("Sound Error");
		return;
	}

	G_PlaySoundAliasWithNotify(ent, soundIndex, notifyString, stoppable, event, notifyevent);
}

/*
===============
ScrCmd_SoundExists
===============
*/
void ScrCmd_SoundExists()
{
	const char *soundName;

	soundName = Scr_GetString(0);
	Scr_AddBool(Com_FindSoundAlias(soundName) != 0);
}

/*
===============
ScrCmd_PlaySound
===============
*/
void ScrCmd_PlaySound( scr_entref_t entref )
{
	ParsePlaySoundCmd(entref, EV_SOUND_ALIAS, EV_SOUND_ALIAS_NOTIFY);
}

/*
===============
ScrCmd_PlaySoundAsMaster
===============
*/
void ScrCmd_PlaySoundAsMaster( scr_entref_t entref )
{
	ParsePlaySoundCmd(entref, EV_SOUND_ALIAS_AS_MASTER, EV_SOUND_ALIAS_NOTIFY_AS_MASTER);
}

/*
===============
ScrCmd_PlayLoopSound
===============
*/
void ScrCmd_PlayLoopSound( scr_entref_t entref )
{
	gentity_t *ent;
	const char *pszSoundName;
	SoundAlias soundIndex;

	ent = GetEntity(entref);
	pszSoundName = Scr_GetString(0);

	if ( !Com_FindSoundAlias(pszSoundName) )
	{
		Scr_ParamError(0, va("unknown sound alias '%s'", pszSoundName));
	}

	soundIndex = G_SoundAliasIndexPermanent(pszSoundName);
	ent->r.svFlags &= ~SVF_NOCLIENT;
	ent->s.loopSound = soundIndex;
}

/*
===============
ScrCmd_StopLoopSound
===============
*/
void ScrCmd_StopLoopSound( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	ent->s.loopSound = 0;
}

/*
===============
ScrCmd_IsWaitingOnSound
===============
*/
void ScrCmd_IsWaitingOnSound( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	Scr_AddInt(ent->snd_wait.notifyString != 0);
}

/*
===============
ScrCmd_Delete
===============
*/
void ScrCmd_Delete( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( ent->client )
	{
		Scr_Error("Cannot delete a client entity");
	}

	if ( level.currentEntityThink == ent->s.number )
	{
		Scr_Error("Cannot delete entity during its think");
	}

	Scr_Notify(ent, scr_const.death, 0);
	G_FreeEntity(ent);
}

/*
===============
ScrCmd_SetModel
===============
*/
void ScrCmd_SetModel( scr_entref_t entref )
{
	gentity_t *ent;
	const char *modelName;

	ent = GetEntity(entref);
	modelName = Scr_GetString(0);

	G_SetModel(ent, modelName);

	if ( ent->model && G_XModelBad(ent->model) && ent->actor )
	{
		Com_Printf("^3WARNING: actor model '%s' couldn't be found! switching to default actor model.\n", modelName);
		G_OverrideModel(ent->model, "xmodel/defaultactor");
	}

	G_DObjUpdate(ent);
	SV_LinkEntity(ent);
}

/*
===============
ScrCmd_SetShadowHint
===============
*/
void ScrCmd_SetShadowHint( scr_entref_t entref )
{
	gentity_t *ent;
	unsigned int priority;
	int flagsToSet;

	ent = GetEntity(entref);
	priority = Scr_GetConstString(0);
	flagsToSet = 0;

	if ( priority == scr_const.normal )
	{
		flagsToSet = 0;
	}
	else if ( priority == scr_const.never )
	{
		flagsToSet = 0x2000;
	}
	else if ( priority == scr_const.high_priority )
	{
		flagsToSet = 0x6000;
	}
	else if ( priority == scr_const.low_priority )
	{
		flagsToSet = 0x4000;
	}
	else if ( priority == scr_const.always )
	{
		flagsToSet = 0x8000;
	}
	else if ( priority == scr_const.receiver )
	{
		flagsToSet = 0xA000;
	}
	else
	{
		Scr_Error("setshadowhint argument must be \"normal\", \"never\", \"high_priority\", \"low_priority\", \"always\", or \"receiver\".");
	}

	ent->s.eFlags = ( ent->s.eFlags & ~0xE000 ) | flagsToSet;
}

/*
===============
ScrCmd_GetNormalHealth
===============
*/
void ScrCmd_GetNormalHealth( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( ent->client )
	{
		if ( ent->health )
		{
			Scr_AddFloat((float)ent->health / (float)ent->client->pers.maxHealth);
		}
		else
		{
			Scr_AddFloat(0);
		}
	}
	else if ( ent->maxHealth )
	{
		Scr_AddFloat((float)ent->health / (float)ent->maxHealth);
	}
	else
	{
		Scr_AddFloat(0);
		Com_Printf("WARNING: GetNormalHealth called on entity with 0 maxHealth.\n");
	}
}

/*
===============
ScrCmd_SetNormalHealth
===============
*/
void ScrCmd_SetNormalHealth( scr_entref_t entref )
{
	gentity_t *ent;
	float normalHealth;
	int newHealth;

	ent = GetEntity(entref);
	normalHealth = Scr_GetFloat(0);

	if ( normalHealth > 1 )
	{
		normalHealth = 1;
	}
	else if ( normalHealth <= 0 )
	{
		Scr_Error(va("setNormalHealth must be greater than 0 (tried to set %g on ent %i, name %s)\n", normalHealth, ent->s.number,
		             ent->targetname ? SL_ConvertToString(ent->targetname) : "<not set>"));
	}

	if ( ent->client )
	{
		newHealth = I_fround(ent->client->pers.maxHealth * normalHealth);
		SV_GameSendServerCommand(-1, va("menu_show_notify \"%i\"", 0));
	}
	else if ( ent->maxHealth > 0 )
	{
		if ( ent->maxHealth > 0 && ent->health <= 0 )
		{
			Com_DPrintf("^2Cannot setNormalHealth on dead entities (health %i, max %i, ent %i, name %s)\n", ent->health, ent->maxHealth, ent->s.number,
			            ent->targetname ? SL_ConvertToString(ent->targetname) : "<not set>");
		}

		newHealth = I_fround(ent->maxHealth * normalHealth);
	}
	else
	{
		Scr_Error(va("entity's max health must be greater than 0 to call setNormalHealth (ent %i, name %s)\n", ent->s.number,
		             ent->targetname ? SL_ConvertToString(ent->targetname) : "<not set>"));
		return;
	}

	if ( newHealth < 1 )
	{
		newHealth = 1;
	}

	ent->health = newHealth;
}

/*
===============
ScrCmd_DoDamage
===============
*/
void ScrCmd_DoDamage( scr_entref_t entref )
{
	gentity_t *ent;
	float damage;
	vec3_t vecIn;
	vec3_t source;
	vec3_t from;
	vec_t *dir;

	if ( Scr_GetNumParam() != 2 )
	{
		Scr_Error("DoDamage damageAmount sourceVec\n");
	}

	ent = GetEntity(entref);
	damage = Scr_GetFloat(0);
	Scr_GetVector(1, vecIn);

	if ( IS_NAN(vecIn[0]) || IS_NAN(vecIn[1]) || IS_NAN(vecIn[2]) )
	{
		// passes the test results, not the components
		Scr_Error(va("Source Damage vector is invalid : %f %f %f", IS_NAN(vecIn[0]), IS_NAN(vecIn[1]), IS_NAN(vecIn[2])));
	}

	VectorCopy(vecIn, source);

	if ( ent->client )
	{
		VectorSubtract(ent->client->ps.origin, vecIn, from);
	}
	else
	{
		VectorSubtract(ent->r.currentOrigin, vecIn, from);
	}

	dir = Vec3Normalize(from) == 0 ? NULL : from;

	G_Damage(ent, NULL, NULL, dir, source, damage, 0, MOD_UNKNOWN, HITLOC_HEAD);
}

/*
===============
ScrCmd_Show
===============
*/
void ScrCmd_Show( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	ent->flags &= ~FL_NODRAW;
}

/*
===============
ScrCmd_Hide
===============
*/
void ScrCmd_Hide( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	ent->flags |= FL_NODRAW;
}

/*
===============
ScrCmd_SetContents
===============
*/
void ScrCmd_SetContents( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);
	int contents = Scr_GetInt(0);

	Scr_AddInt(ent->r.contents);
	ent->r.contents = contents;

	SV_LinkEntity(ent);
}

/*
===============
Scr_SetStableMissile
===============
*/
void Scr_SetStableMissile( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);
	int stableMissile = Scr_GetInt(0);

	if ( ent->s.eType != ET_ACTOR && ent->s.eType != ET_VEHICLE && ent->s.eType != ET_PLAYER )
	{
		Scr_Error("Type should be a sentient or a vehicle");
	}

	if ( stableMissile )
		ent->flags |= FL_STABLE_MISSILES;
	else
		ent->flags &= ~FL_STABLE_MISSILES;
}

/*
===============
GScr_DisconnectPaths
===============
*/
void GScr_DisconnectPaths( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !(ent->flags & FL_DYNAMICPATH) )
	{
		if ( ent->classname == scr_const.script_brushmodel )
		{
			Scr_Error("script_brushmodel must have DYNAMICPATH set to disconnect paths");
		}

		Scr_Error(va("entity of type '%s' cannot disconnect paths.\n \n ", SL_ConvertToString(ent->classname)));
	}

	Path_DisconnectPathsForEntity(ent);
}

/*
===============
GScr_ConnectPaths
===============
*/
void GScr_ConnectPaths( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !(ent->flags & FL_DYNAMICPATH) )
	{
		if ( ent->classname == scr_const.script_brushmodel )
		{
			Scr_Error("script_brushmodel must have DYNAMICPATH set to connect paths");
		}

		Scr_Error(va("entity of type '%s' cannot connect paths \n\n", SL_ConvertToString(ent->classname)));
	}

	Path_ConnectPathsForEntity(ent);
}

/*
===============
GScr_StartFiring
===============
*/
void GScr_StartFiring( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->flags |= 4;
}

/*
===============
GScr_StopFiring
===============
*/
void GScr_StopFiring( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->flags &= ~4;
}

/*
===============
GScr_ShootTurret
===============
*/
void GScr_ShootTurret( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	turret_shoot(ent);
}

/*
===============
GScr_SetMode
===============
*/
void GScr_SetMode( scr_entref_t entref )
{
	gentity_t *ent;
	unsigned int mode;
	TurretInfo *pTurretInfo;

	ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	pTurretInfo = ent->pTurretInfo;
	mode = Scr_GetConstString(0);

	if ( mode == scr_const.auto_ai )
	{
		pTurretInfo->flags |= 3;
	}
	else if ( mode == scr_const.manual )
	{
		pTurretInfo->flags &= ~3;
	}
	else if ( mode == scr_const.manual_ai )
	{
		pTurretInfo->flags = ( pTurretInfo->flags & ~2 ) | 1;
	}
	else if ( mode == scr_const.auto_nonai )
	{
		pTurretInfo->flags = ( pTurretInfo->flags & ~1 ) | 2;
	}
	else
	{
		Scr_Error("Error setting the mode of a turret.\n");
	}
}

/*
===============
GScr_GetTurretOwner
===============
*/
void GScr_GetTurretOwner( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	if ( ent->active )
	{
		Scr_AddEntity(&g_entities[ent->r.ownerNum]);
	}
}

/*
===============
GScr_SetTargetEntity
===============
*/
void GScr_SetTargetEntity( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->manualTarget = Scr_GetEntity(0);
}

/*
===============
GScr_SetAiSpread
===============
*/
void GScr_SetAiSpread( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->aiSpread = Scr_GetFloat(0);
}

/*
===============
GScr_SetPlayerSpread
===============
*/
void GScr_SetPlayerSpread( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->playerSpread = Scr_GetFloat(0);
}

/*
===============
GScr_SetConvergenceTime
===============
*/
void GScr_SetConvergenceTime( scr_entref_t entref )
{
	gentity_t *ent;
	const char *typeString;
	int type;
	int numParam;

	ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	type = 1;
	numParam = Scr_GetNumParam();

	if ( numParam > 1 )
	{
		typeString = Scr_GetString(1);

		if ( !strcmp(typeString, "yaw") )
		{
			type = 1;
		}
		else if ( !strcmp(typeString, "pitch") )
		{
			type = 0;
		}
		else
		{
			Scr_Error("Convergence type should be either 'pitch' or 'yaw'");
		}
	}

	ent->pTurretInfo->convergenceTime[type] = Scr_GetFloat(0) * 1000.0f;
}

/*
===============
GScr_SetSuppressionTime
===============
*/
void GScr_SetSuppressionTime( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->suppressTime = Scr_GetFloat(0) * 1000.0f;
}

/*
===============
GScr_ClearTargetEntity
===============
*/
void GScr_ClearTargetEntity( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->manualTarget = NULL;
}

/*
===============
GScr_SetTurretTeam
===============
*/
void GScr_SetTurretTeam( scr_entref_t entref )
{
	const char *pszTeam;
	gentity_t *ent;

	pszTeam = Scr_GetString(0);
	ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	if ( !stricmp(pszTeam, "axis") )
	{
		ent->pTurretInfo->eTeam = TEAM_AXIS;
	}
	else if ( !stricmp(pszTeam, "allies") )
	{
		ent->pTurretInfo->eTeam = TEAM_ALLIES;
	}
	else
	{
		Scr_Error(va("unknown team '%s', should be 'axis' or 'allies'\n", pszTeam));
	}
}

/*
===============
GScr_SetTurretIgnoreGoals
===============
*/
void GScr_SetTurretIgnoreGoals( scr_entref_t entref )
{
	gentity_t *ent;
	int ignoreGoals;

	ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ignoreGoals = Scr_GetInt(0);

	if ( ignoreGoals )
	{
		ent->pTurretInfo->flags |= 0x2000;
	}
	else
	{
		ent->pTurretInfo->flags &= ~0x2000;
	}
}

/*
===============
GScr_MakeTurretUsable
===============
*/
void GScr_MakeTurretUsable( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->flags |= 0x1000;
}

/*
===============
GScr_MakeTurretUnusable
===============
*/
void GScr_MakeTurretUnusable( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	ent->pTurretInfo->flags &= ~0x1000;
}

/*
===============
GScr_SetTurretAccuracy
===============
*/
void GScr_SetTurretAccuracy( scr_entref_t entref )
{
	Com_Printf("WARNING: Turret Accuracy no longer has any effect\n");
}

/*
===============
GScr_GetTurretTarget
===============
*/
void GScr_GetTurretTarget( scr_entref_t entref )
{
	gentity_t *ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error(va("entity type '%s' is not a turret", SL_ConvertToString(ent->classname)));
	}

	if ( ent->pTurretInfo->target && ( ent->pTurretInfo->flags & 0x40 ) )
	{
		Scr_AddEntity(ent->pTurretInfo->target);
	}
}

/*
===============
GScr_SetCursorHint
===============
*/
void GScr_SetCursorHint( scr_entref_t entref )
{
	int i;
	gentity_t *ent;
	const char *pszHint;

	ent = GetEntity(entref);
	assert(ent->s.eType != ET_MISSILE);
	pszHint = Scr_GetString(0);

	if ( ent->classname == scr_const.trigger_use || ent->classname == scr_const.trigger_use_touch )
	{
		if ( !I_stricmp(pszHint, "HINT_INHERIT") )
		{
			ent->s.dmgFlags = -1;
			return;
		}
	}

	// the bound exceeds the table; the NULL entry ends the scan
	for ( i = 1; i < 133 && hintStrings[i]; i++ )
	{
		if ( !I_stricmp(pszHint, hintStrings[i]) )
		{
			ent->s.dmgFlags = i;
			return;
		}
	}

	Com_Printf("List of valid hint type strings\n");

	if ( ent->classname == scr_const.trigger_use || ent->classname == scr_const.trigger_use_touch )
	{
		Com_Printf("HINT_INHERIT (for trigger_use or trigger_use_touch entities only)\n");
	}

	for ( i = 1; i < 133 && hintStrings[i]; i++ )
	{
		Com_Printf("%s\n", hintStrings[i]);
	}

	Scr_Error(va("%s is not a valid hint type. See above for list of valid hint types\n", pszHint));
}

/*
===============
G_GetHintStringIndex
===============
*/
int G_GetHintStringIndex( int *piIndex, const char *pszString )
{
	int iConfigNum;
	char szConfigString[MAX_STRING_CHARS];

	for ( iConfigNum = 0; iConfigNum < MAX_HINTSTRINGS; iConfigNum++ )
	{
		SV_GetConfigstring(iConfigNum + CS_HINTSTRINGS, szConfigString, sizeof(szConfigString));

		if ( !szConfigString[0] )
		{
			SV_SetConfigstring(iConfigNum + CS_HINTSTRINGS, pszString);
			*piIndex = iConfigNum;
			return 1;
		}

		if ( !strcmp(pszString, szConfigString) )
		{
			*piIndex = iConfigNum;
			return 1;
		}
	}

	*piIndex = -1;
	return 0;
}

/*
===============
GScr_SetHintString
===============
*/
void GScr_SetHintString( scr_entref_t entref )
{
	int i;
	int type;
	gentity_t *ent;
	char hint[MAX_STRING_CHARS];

	ent = GetEntity(entref);

	if ( ent->classname != scr_const.trigger_use && ent->classname != scr_const.trigger_use_touch && !ent->actor )
	{
		Scr_Error("The setHintString command only works on trigger_use entities and actors.\n");
	}

	type = Scr_GetType(0);

	if ( type == VAR_STRING && !I_stricmp(Scr_GetString(0), "") )
	{
		if ( ent->classname == scr_const.trigger_use || ent->classname == scr_const.trigger_use_touch )
		{
			ent->s.scale = (byte)-1;
		}
		else
		{
			ent->actor->iUseHintString = -1;
		}

		return;
	}

	Scr_ConstructMessageString(0, Scr_GetNumParam() - 1, "Hint String", hint, sizeof(hint));

	if ( !G_GetHintStringIndex(&i, hint) )
	{
		Scr_Error(va("Too many different hintstring values. Max allowed is %i different strings", MAX_HINTSTRINGS));
	}

	if ( ent->classname == scr_const.trigger_use || ent->classname == scr_const.trigger_use_touch )
	{
		ent->s.scale = (byte)i;
	}
	else
	{
		ent->actor->iUseHintString = i;
	}
}

/*
===============
G_InitObjectives
===============
*/
void G_InitObjectives()
{
	int i;

	for ( i = 0; i < MAX_OBJECTIVES; i++ )
	{
		SV_SetConfigstring(i + CS_OBJECTIVES, NULL);
	}
}

/*
===============
PrintObjectiveUpdate
===============
*/
qboolean PrintObjectiveUpdate( unsigned int state, const char *objectiveDesc )
{
	if ( level.nextObjectiveTime > level.time && state == scr_const.current )
	{
		return qfalse;
	}

	if ( state == scr_const.active || state == scr_const.current )
	{
		SV_GameSendServerCommand(-1, va("obj_update \"%s\"", objectiveDesc));
	}
	else if ( state == scr_const.done )
	{
		SV_GameSendServerCommand(-1, va("obj_complete \"GAME_OBJECTIVECOMPLETED\""));
	}
	else if ( state == scr_const.failed )
	{
		SV_GameSendServerCommand(-1, va("obj_update \"GAME_OBJECTIVEFAILED\""));
	}
	else
	{
		return qfalse;
	}

	level.nextObjectiveTime = level.time + 100;
	return qtrue;
}

/*
===============
ObjectiveStateIndexFromString
===============
*/
int ObjectiveStateIndexFromString( objectiveState_t *piStateIndex, unsigned int stateString )
{
	if ( stateString == scr_const.empty )
	{
		*piStateIndex = OBJST_EMPTY;
	}
	else if ( stateString == scr_const.active )
	{
		*piStateIndex = OBJST_ACTIVE;
	}
	else if ( stateString == scr_const.invisible )
	{
		*piStateIndex = OBJST_INVISIBLE;
	}
	else if ( stateString == scr_const.done )
	{
		*piStateIndex = OBJST_DONE;
	}
	else if ( stateString == scr_const.current )
	{
		*piStateIndex = OBJST_CURRENT;
	}
	else if ( stateString == scr_const.failed )
	{
		*piStateIndex = OBJST_FAILED;
	}
	else
	{
		*piStateIndex = OBJST_EMPTY;
		return 0;
	}

	return 1;
}

/*
===============
SetObjectiveIconIntoConfigString
===============
*/
void SetObjectiveIconIntoConfigString( char *objConfigString, int paramNum )
{
	int i;
	const char *materialName;

	materialName = Scr_GetString(paramNum);

	for ( i = 0; materialName[i]; i++ )
	{
		if ( materialName[i] <= 31 || materialName[i] >= 127 )
		{
			Scr_ParamError(3, va("Illegal character '%c'(ascii %i) in objective icon name: %s\n", materialName[i], (byte)materialName[i], materialName));
		}
	}

	if ( i >= MAX_ICON_NAME_LEN )
	{
		Scr_ParamError(3, va("Objective icon name is too long (> %i): %s\n", MAX_ICON_NAME_LEN - 1, materialName));
	}

	Info_SetValueForKey(objConfigString, "icon", va("%i", G_MaterialIndex(materialName)));
}

/*
===============
Scr_Objective_Add
===============
*/
void Scr_Objective_Add()
{
	int numParms;
	int objectiveNum;
	objectiveState_t stateIndex;
	char configString[MAX_STRING_CHARS];
	char stringBuffer[MAX_STRING_CHARS];
	const char *objectiveDesc;
	int stringLen;
	unsigned int stateString;
	int i;
	int length;
	vec3_t pos;

	numParms = Scr_GetNumParam();

	if ( numParms < 2 )
	{
		Scr_Error("objective_add needs at least the first two parameters out of its parameter list of: index state [string] [position]\n");
	}

	objectiveNum = Scr_GetInt(0);

	if ( objectiveNum < 0 || objectiveNum >= MAX_OBJECTIVES )
	{
		Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", objectiveNum, MAX_OBJECTIVES - 1));
	}

	SV_GetConfigstring(objectiveNum + CS_OBJECTIVES, configString, sizeof(configString));

	stateString = Scr_GetConstString(1);

	if ( !ObjectiveStateIndexFromString(&stateIndex, stateString) )
	{
		Scr_Error(va("Illegal objective state \"%s\". Valid states are \"empty\", \"active\", \"invisible\", \"done\", \"current\", \"failed\"\n", Scr_GetString(1)));
	}

	Info_SetValueForKey(configString, "state", va("%i", stateIndex));

	if ( numParms > 2 )
	{
		if ( Scr_GetType(2) == VAR_ISTRING )
		{
			objectiveDesc = Scr_GetIString(2);
			stringLen = strlen(objectiveDesc);

			if ( stringLen > 1 )
			{
				for ( i = 0; i < stringLen; i++ )
				{
					if ( !isalnum(objectiveDesc[i]) && objectiveDesc[i] != '_' )
					{
						Scr_ParamError(2, va("Illegal localized string reference: %s (must contain only alpha-numeric characters and underscores", objectiveDesc));
					}
				}
			}
		}
		else
		{
			objectiveDesc = Scr_GetString(2);
			stringLen = strlen(objectiveDesc);

			if ( !Scr_ValidateNonLocalizedStringRef(2, objectiveDesc, stringLen, "Objective String") )
			{
				length = Scr_NonLocalizedStringErrorPrefix(2, stringLen, "Objective String", 0, sizeof(stringBuffer), stringBuffer);
				memcpy(&stringBuffer[length], objectiveDesc, stringLen);
				stringBuffer[length + stringLen] = 0;
				objectiveDesc = stringBuffer;
			}
		}

		if ( stringLen >= MAX_STRING_CHARS )
		{
			Scr_Error(va("Objective strings is too long (> %i): %s\n", MAX_STRING_CHARS - 1, objectiveDesc));
		}

		if ( strchr(objectiveDesc, '"') || strchr(objectiveDesc, ';') || strchr(objectiveDesc, '\\') )
		{
			Scr_Error(va("Objective strings can not have a \", a ;, or a \\ in them. Illegal objective string: %s\n", objectiveDesc));
		}

		for ( i = 0; i < stringLen; i++ )
		{
			if ( ( (byte)objectiveDesc[i] >= 1 && (byte)objectiveDesc[i] <= 31 ) || (byte)objectiveDesc[i] >= 127 )
			{
				Scr_Error(va("Illegal character '%c'(ascii %i) in objective string: %s\n", objectiveDesc[i], (byte)objectiveDesc[i], objectiveDesc));
			}
		}

		Info_SetValueForKey(configString, "str", objectiveDesc);

		if ( numParms > 3 )
		{
			Scr_GetVector(3, pos);
			Info_SetValueForKey(configString, "org0", va("%i %i %i", (int)pos[0], (int)pos[1], (int)pos[2]));

			if ( numParms > 4 )
			{
				SetObjectiveIconIntoConfigString(configString, 4);
			}
		}
	}
	else
	{
		objectiveDesc = "GAME_OBJECTIVESUPDATED";
	}

	SV_SetConfigstring(objectiveNum + CS_OBJECTIVES, configString);
	SV_GameSendServerCommand(-1, va("menu_show_notify \"%i\"", 2));
	PrintObjectiveUpdate(stateString, objectiveDesc);
}

/*
===============
Scr_Objective_Delete
===============
*/
void Scr_Objective_Delete()
{
	int iObjective;
	char szConfigString[4];

	iObjective = Scr_GetInt(0);

	if ( iObjective < 0 || iObjective >= MAX_OBJECTIVES )
	{
		Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", iObjective, MAX_OBJECTIVES - 1));
	}

	SV_GetConfigstring(iObjective + CS_OBJECTIVES, szConfigString, sizeof(szConfigString));
	szConfigString[0] = 0;
	SV_SetConfigstring(iObjective + CS_OBJECTIVES, szConfigString);
}

/*
===============
Scr_Objective_State
===============
*/
void Scr_Objective_State()
{
	int objectiveIndex;
	objectiveState_t stateIndex;
	char configString[MAX_STRING_CHARS];
	unsigned int stateString;

	objectiveIndex = Scr_GetInt(0);

	if ( objectiveIndex < 0 || objectiveIndex >= MAX_OBJECTIVES )
	{
		Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", objectiveIndex, MAX_OBJECTIVES - 1));
	}

	objectiveIndex += CS_OBJECTIVES;
	SV_GetConfigstring(objectiveIndex, configString, sizeof(configString));

	stateString = Scr_GetConstString(1);

	if ( !ObjectiveStateIndexFromString(&stateIndex, stateString) )
	{
		Scr_Error(va("Illegal objective state \"%s\". Valid states are \"empty\", \"active\", \"invisible\", \"done\", \"current\", \"failed\"\n", Scr_GetString(1)));
	}

	Info_SetValueForKey(configString, "state", va("%i", stateIndex));
	SV_SetConfigstring(objectiveIndex, configString);
	PrintObjectiveUpdate(stateString, "GAME_OBJECTIVESUPDATED");
}

/*
===============
Scr_Objective_String_Internal
===============
*/
void Scr_Objective_String_Internal( qboolean makeUpdateMessage )
{
	int i;
	int length;
	int objectiveIndex;
	char objectiveDesc[MAX_STRING_CHARS];
	char configString[MAX_STRING_CHARS];
	int stateIndex;
	const char *stateName;
	scr_string_t stateString;

	objectiveIndex = Scr_GetInt(0);

	if ( objectiveIndex < 0 || objectiveIndex >= MAX_OBJECTIVES )
	{
		Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", objectiveIndex, MAX_OBJECTIVES - 1));
	}

	SV_GetConfigstring(objectiveIndex + CS_OBJECTIVES, configString, sizeof(configString));

	Scr_ConstructMessageString(1, Scr_GetNumParam() - 1, "Objective String", objectiveDesc, sizeof(objectiveDesc));
	length = strlen(objectiveDesc);

	if ( length >= MAX_STRING_CHARS )
	{
		Scr_Error(va("Objective strings is too long (> %i): %s\n", MAX_STRING_CHARS - 1, objectiveDesc));
	}

	if ( strchr((const char *)objectiveDesc, '"') || strchr((const char *)objectiveDesc, ';') || strchr((const char *)objectiveDesc, '\\') )
	{
		Scr_Error(va("Objective strings can not have a \", a ;, or a \\ in them. Illegal objective string: %s\n", objectiveDesc));
	}

	for ( i = 0; i < length; i++ )
	{
		// 20 and 21 mark localized and plain parts
		if ( ( (byte)objectiveDesc[i] >= 1 && (byte)objectiveDesc[i] <= 31 && objectiveDesc[i] != 20 && objectiveDesc[i] != 21 ) || (byte)objectiveDesc[i] >= 127 )
		{
			Scr_Error(va("Illegal character '%c'(ascii %i) in objective string: %s\n", objectiveDesc[i], (byte)objectiveDesc[i], objectiveDesc));
		}
	}

	Info_SetValueForKey(configString, "str", objectiveDesc);
	SV_SetConfigstring(objectiveIndex + CS_OBJECTIVES, configString);

	stateName = Info_ValueForKey(configString, "state");

	if ( !stateName[0] )
	{
		stateIndex = OBJST_EMPTY;
	}
	else
	{
		stateIndex = atoi(stateName);
	}

	switch ( stateIndex )
	{
	case OBJST_EMPTY:
		stateString = scr_const.empty;
		break;
	case OBJST_ACTIVE:
		stateString = scr_const.active;
		break;
	case OBJST_INVISIBLE:
		stateString = scr_const.invisible;
		break;
	case OBJST_DONE:
		stateString = scr_const.done;
		break;
	case OBJST_CURRENT:
		stateString = scr_const.current;
		break;
	case OBJST_FAILED:
		stateString = scr_const.failed;
		break;
	default:
		return;
	}

	if ( makeUpdateMessage && stateString != scr_const.done )
	{
		PrintObjectiveUpdate(stateString, objectiveDesc);
	}
}

/*
===============
Scr_Objective_String
===============
*/
void Scr_Objective_String()
{
	Scr_Objective_String_Internal(qtrue);
}

/*
===============
Scr_Objective_String_NoMessage
===============
*/
void Scr_Objective_String_NoMessage()
{
	Scr_Objective_String_Internal(qfalse);
}

/*
===============
Scr_Objective_Icon
===============
*/
void Scr_Objective_Icon()
{
	int objectiveIndex;
	char configString[MAX_STRING_CHARS];

	objectiveIndex = Scr_GetInt(0);

	if ( objectiveIndex < 0 || objectiveIndex >= MAX_OBJECTIVES )
	{
		Scr_ParamError(0, va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", objectiveIndex, MAX_OBJECTIVES - 1));
	}

	objectiveIndex += CS_OBJECTIVES;
	SV_GetConfigstring(objectiveIndex, configString, sizeof(configString));
	SetObjectiveIconIntoConfigString(configString, 1);
	SV_SetConfigstring(objectiveIndex, configString);
}

/*
===============
Scr_Objective_Position
===============
*/
void Scr_Objective_Position()
{
	int objectiveIndex;
	vec3_t pos;
	char configString[MAX_STRING_CHARS];

	objectiveIndex = Scr_GetInt(0);

	if ( objectiveIndex < 0 || objectiveIndex >= MAX_OBJECTIVES )
	{
		Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", objectiveIndex, MAX_OBJECTIVES - 1));
	}

	objectiveIndex += CS_OBJECTIVES;
	SV_GetConfigstring(objectiveIndex, configString, sizeof(configString));

	Scr_GetVector(1, pos);
	Info_SetValueForKey(configString, "org0", va("%i %i %i", (int)pos[0], (int)pos[1], (int)pos[2]));
	SV_SetConfigstring(objectiveIndex, configString);
}

/*
===============
Scr_Objective_AdditionalPosition
===============
*/
void Scr_Objective_AdditionalPosition()
{
	int objectiveIndex;
	int position_index;
	vec3_t pos;
	char configString[MAX_STRING_CHARS];
	char orgKeyName[8];

	objectiveIndex = Scr_GetInt(0);

	if ( objectiveIndex < 0 || objectiveIndex >= MAX_OBJECTIVES )
	{
		Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", objectiveIndex, MAX_OBJECTIVES - 1));
	}

	position_index = Scr_GetInt(1);

	if ( position_index < 0 || position_index >= MAX_OBJECTIVE_POSITIONS )
	{
		Scr_Error(va("index %i is an illegal position index. Valid indexes are 0 to %i\n", position_index, MAX_OBJECTIVE_POSITIONS - 1));
	}

	objectiveIndex += CS_OBJECTIVES;
	SV_GetConfigstring(objectiveIndex, configString, sizeof(configString));

	Scr_GetVector(2, pos);
	sprintf(orgKeyName, "org%d", position_index);
	Info_SetValueForKey(configString, orgKeyName, va("%i %i %i", (int)pos[0], (int)pos[1], (int)pos[2]));
	SV_SetConfigstring(objectiveIndex, configString);
}

/*
===============
Scr_Objective_Current
===============
*/
void Scr_Objective_Current()
{
	int i;
	int numCurrent;
	int objectiveIndex;
	qboolean setToCurrent[MAX_OBJECTIVES];
	char configString[MAX_STRING_CHARS];
	const char *stateStr;
	int state;

	memset(setToCurrent, 0, sizeof(setToCurrent));
	numCurrent = Scr_GetNumParam();

	for ( i = 0; i < numCurrent; i++ )
	{
		objectiveIndex = Scr_GetInt(i);

		if ( objectiveIndex < 0 || objectiveIndex >= MAX_OBJECTIVES )
		{
			Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", objectiveIndex, MAX_OBJECTIVES - 1));
		}

		setToCurrent[objectiveIndex] = qtrue;
	}

	for ( i = 0; i < MAX_OBJECTIVES; i++ )
	{
		SV_GetConfigstring(i + CS_OBJECTIVES, configString, sizeof(configString));
		stateStr = Info_ValueForKey(configString, "state");

		if ( !stateStr[0] )
		{
			state = OBJST_EMPTY;
		}
		else
		{
			state = atoi(stateStr);
		}

		if ( setToCurrent[i] )
		{
			if ( state != OBJST_CURRENT )
			{
				Info_SetValueForKey(configString, "state", va("%i", OBJST_CURRENT));
				SV_SetConfigstring(i + CS_OBJECTIVES, configString);
			}
		}
		else if ( state == OBJST_CURRENT )
		{
			Info_SetValueForKey(configString, "state", va("%i", OBJST_ACTIVE));
			SV_SetConfigstring(i + CS_OBJECTIVES, configString);
		}
	}

	PrintObjectiveUpdate(scr_const.current, "GAME_OBJECTIVESUPDATED");
}

/*
===============
Scr_Objective_AdditionalCurrent
===============
*/
void Scr_Objective_AdditionalCurrent()
{
	int i;
	int numCurrent;
	int objectiveIndex;
	qboolean setToCurrent[MAX_OBJECTIVES];
	char configString[MAX_STRING_CHARS];
	const char *stateStr;
	int stateIndex;

	memset(setToCurrent, 0, sizeof(setToCurrent));
	numCurrent = Scr_GetNumParam();

	for ( i = 0; i < numCurrent; i++ )
	{
		objectiveIndex = Scr_GetInt(i);

		if ( objectiveIndex < 0 || objectiveIndex >= MAX_OBJECTIVES )
		{
			Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", objectiveIndex, MAX_OBJECTIVES - 1));
		}

		setToCurrent[objectiveIndex] = qtrue;
	}

	for ( i = 0; i < MAX_OBJECTIVES; i++ )
	{
		SV_GetConfigstring(i + CS_OBJECTIVES, configString, sizeof(configString));
		stateStr = Info_ValueForKey(configString, "state");

		if ( !stateStr[0] )
		{
			stateIndex = OBJST_EMPTY;
		}
		else
		{
			stateIndex = atoi(stateStr);
		}

		if ( setToCurrent[i] && stateIndex != OBJST_CURRENT )
		{
			Info_SetValueForKey(configString, "state", va("%i", OBJST_CURRENT));
			SV_SetConfigstring(i + CS_OBJECTIVES, configString);
		}
	}

	PrintObjectiveUpdate(scr_const.current, "GAME_OBJECTIVESUPDATED");
}

/*
===============
Scr_Objective_Ring
===============
*/
void Scr_Objective_Ring()
{
	const char *pszString;
	char szConfigString[MAX_STRING_CHARS];
	int iObjective;
	int iRingToggle;

	iObjective = Scr_GetInt(0);

	if ( iObjective < 0 || iObjective >= MAX_OBJECTIVES )
	{
		Scr_Error(va("index %i is an illegal objective index. Valid indexes are 0 to %i\n", iObjective, MAX_OBJECTIVES - 1));
	}

	iObjective += CS_OBJECTIVES;
	SV_GetConfigstring(iObjective, szConfigString, sizeof(szConfigString));
	pszString = Info_ValueForKey(szConfigString, "ring");

	if ( !pszString[0] )
	{
		iRingToggle = 0;
	}
	else
	{
		iRingToggle = atoi(pszString);
	}

	Info_SetValueForKey(szConfigString, "ring", va("%i", iRingToggle == 0));
	SV_SetConfigstring(iObjective, szConfigString);
}

/*
===============
Scr_BulletTrace
===============
*/
void Scr_BulletTrace()
{
	vec3_t vStart;
	vec3_t vEnd;
	int iHitSky;
	gentity_t *pIgnoreEnt = NULL;
	int iIgnoreEntNum = ENTITYNUM_NONE;
	int iClipMask = MASK_SHOT;
	trace_t trace;
	int surfType;
	vec3_t endpos;
	vec3_t vNorm;

	Scr_GetVector(0, vStart);
	Scr_GetVector(1, vEnd);

	iHitSky = Scr_GetInt(2);
	if ( !iHitSky )
	{
		iClipMask &= ~( CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_BODY );
	}

	if ( Scr_GetType(3) == VAR_POINTER && Scr_GetPointerType(3) == VAR_ENTITY )
	{
		pIgnoreEnt = Scr_GetEntity(3);
		iIgnoreEntNum = pIgnoreEnt->s.number;
	}

	G_LocationalTrace(&trace, vStart, vEnd, iIgnoreEntNum, iClipMask, NULL);

	Scr_MakeArray();
	Scr_AddFloat(trace.fraction);
	Scr_AddArrayStringIndexed(scr_const.fraction);

	Vec3Lerp(vStart, vEnd, trace.fraction, endpos);

	Scr_AddVector(endpos);
	Scr_AddArrayStringIndexed(scr_const.position);

	if ( trace.entityNum == ENTITYNUM_NONE || trace.entityNum == ENTITYNUM_WORLD )
		Scr_AddUndefined();
	else
		Scr_AddEntity(&g_entities[trace.entityNum]);

	Scr_AddArrayStringIndexed(scr_const.entity);

	if ( trace.fraction < 1.0f )
	{
		Scr_AddVector(trace.normal);
		Scr_AddArrayStringIndexed(scr_const.normal);
		surfType = (unsigned char)(( trace.surfaceFlags & 0x1f00000 ) >> 20);
		Scr_AddString(Com_SurfaceTypeToName(surfType));
		Scr_AddArrayStringIndexed(scr_const.surfacetype);
		return;
	}

	VectorSubtract(vEnd, vStart, vNorm);
	Vec3Normalize(vNorm);

	Scr_AddVector(vNorm);
	Scr_AddArrayStringIndexed(scr_const.normal);
	Scr_AddConstString(scr_const.none);
	Scr_AddArrayStringIndexed(scr_const.surfacetype);
}

/*
===============
Scr_BulletTracePassed
===============
*/
void Scr_BulletTracePassed()
{
	vec3_t vStart;
	vec3_t vEnd;
	int iHitSky;
	gentity_t *ent;
	int iIgnoreEntNum;
	int iClipMask;

	ent = NULL;
	iIgnoreEntNum = ENTITYNUM_NONE;
	iClipMask = MASK_SHOT;

	Scr_GetVector(0, vStart);
	Scr_GetVector(1, vEnd);

	iHitSky = Scr_GetInt(2);

	if ( !iHitSky )
	{
		iClipMask &= ~( CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_BODY );
	}

	if ( Scr_GetType(3) == VAR_POINTER && Scr_GetPointerType(3) == VAR_ENTITY )
	{
		ent = Scr_GetEntity(3);
		iIgnoreEntNum = ent->s.number;
	}

	Scr_AddBool(G_LocationalTracePassed(vStart, vEnd, iIgnoreEntNum, iClipMask));
}

/*
===============
Scr_SightTracePassed
===============
*/
void Scr_SightTracePassed()
{
	vec3_t vStart;
	vec3_t vEnd;
	int bHitCharacters;
	gentity_t *pIgnoreEnt;
	int iIgnoreEntNum;
	int iClipMask;
	int hitNum;

	pIgnoreEnt = 0;
	iIgnoreEntNum = ENTITYNUM_NONE;
	iClipMask = CONTENTS_SOLID | CONTENTS_FOILAGE | CONTENTS_SKY | CONTENTS_AI_NOSIGHT | CONTENTS_UNKNOWN | CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_BODY;

	Scr_GetVector(0, vStart);
	Scr_GetVector(1, vEnd);

	bHitCharacters = Scr_GetInt(2);

	if ( !bHitCharacters )
	{
		iClipMask &= ~( CONTENTS_ACTOR | CONTENTS_FAKE_ACTOR | CONTENTS_BODY );
	}

	if ( Scr_GetType(3) == VAR_POINTER && Scr_GetPointerType(3) == VAR_ENTITY )
	{
		pIgnoreEnt = Scr_GetEntity(3);
		iIgnoreEntNum = pIgnoreEnt->s.number;
	}

	G_SightTrace(&hitNum, vStart, vEnd, iIgnoreEntNum, iClipMask);

	if ( !hitNum )
	{
		if ( SV_FX_GetVisibility(vStart, vEnd) < SIGHT_MIN_VISIBILITY )
		{
			hitNum = 1;
		}
	}

	Scr_AddBool(hitNum == 0);
}

/*
===============
Scr_PhysicsTrace
===============
*/
void Scr_PhysicsTrace()
{
	vec3_t start;
	vec3_t end;
	vec3_t endpos;
	trace_t trace;

	Scr_GetVector(0, start);
	Scr_GetVector(1, end);

	G_TraceCapsule(&trace, start, vec3_origin, vec3_origin, end, ENTITYNUM_NONE, CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_MONSTERCLIP | CONTENTS_UNKNOWN);

	Vec3Lerp(start, end, trace.fraction, endpos);
	Scr_AddVector(endpos);
}

/*
===============
Scr_RandomInt
===============
*/
void Scr_RandomInt()
{
	int iMax = Scr_GetInt(0);

	if ( iMax <= 0 )
	{
		Com_Printf("RandomInt parm: %d  ", iMax);
		Scr_Error("RandomInt parm must be positive integer.\n");
	}
	else
	{
		Scr_AddInt(G_irand(0, iMax));
	}
}

/*
===============
Scr_RandomFloat
===============
*/
void Scr_RandomFloat()
{
	float fMax;

	fMax = Scr_GetFloat(0);
	Scr_AddFloat(G_flrand(0, fMax));
}

/*
===============
Scr_RandomIntRange
===============
*/
void Scr_RandomIntRange()
{
	int iMin = Scr_GetInt(0);
	int iMax = Scr_GetInt(1);

	if ( iMax <= iMin )
	{
		Com_Printf("RandomIntRange parms: %d %d ", iMin, iMax);
		Scr_Error("RandomIntRange range must be positive integer.\n");
	}

	Scr_AddInt(G_irand(iMin, iMax));
}

/*
===============
Scr_RandomFloatRange
===============
*/
void Scr_RandomFloatRange()
{
	float fMin = Scr_GetFloat(0);
	float fMax = Scr_GetFloat(1);

	if ( fMax <= fMin )
	{
		Com_Printf("Scr_RandomFloatRange parms: %d %d ", fMin, fMax);
		Scr_Error("Scr_RandomFloatRange range must be positive float.\n");
	}

	Scr_AddFloat(G_flrand(fMin, fMax));
}

/*
===============
GScr_sin
===============
*/
void GScr_sin()
{
	Scr_AddFloat(sin(Scr_GetFloat(0) * RADINDEG));
}

/*
===============
GScr_cos
===============
*/
void GScr_cos()
{
	Scr_AddFloat(cos(Scr_GetFloat(0) * RADINDEG));
}

/*
===============
GScr_tan
===============
*/
void GScr_tan()
{
	float sinT;
	float cosT;

	FastSinCos(Scr_GetFloat(0) * RADINDEG, &sinT, &cosT);

	if ( cosT == 0 )
	{
		Scr_Error("divide by 0");
	}

	Scr_AddFloat(sinT / cosT);
}

/*
===============
GScr_asin
===============
*/
void GScr_asin()
{
	float v4;
	int v3;

	v4 = Scr_GetFloat(0);

	if ( v4 < -1.0f || v4 > 1.0f )
	{
		Scr_Error(va("%g out of range", v4));
	}

	*(float *)&v3 = asin(v4);
	*(float *)&v3 = *(float *)&v3 * DEGINRAD;
	Scr_AddFloat(*(float *)&v3);
}

/*
===============
GScr_acos
===============
*/
void GScr_acos()
{
	float x;

	x = Scr_GetFloat(0);

	if ( x < -1.0f || x > 1.0f )
	{
		Scr_Error(va("%g out of range", x));
	}

	x = acos(x);
	x = x * DEGINRAD;
	Scr_AddFloat(x);
}

/*
===============
GScr_atan
===============
*/
void GScr_atan()
{
	int v3;

	*(float *)&v3 = atan(Scr_GetFloat(0));
	*(float *)&v3 = *(float *)&v3 * DEGINRAD;
	Scr_AddFloat(*(float *)&v3);
}

/*
===============
GScr_CastInt
===============
*/
void GScr_CastInt()
{
	switch ( Scr_GetType(0) )
	{
	case VAR_INTEGER:
		Scr_AddInt(Scr_GetInt(0));
		return;
	case VAR_FLOAT:
		Scr_AddInt((int)Scr_GetFloat(0));
		return;
	case VAR_STRING:
		Scr_AddInt(atoi(Scr_GetString(0)));
		return;
	}

	Scr_ParamError(0, va("cannot cast %s to int", Scr_GetTypeName(0)));
}

/*
===============
Scr_Distance
===============
*/
void Scr_Distance()
{
	vec3_t a;
	vec3_t b;

	Scr_GetVector(0, a);
	Scr_GetVector(1, b);

	Scr_AddFloat(Vec3Distance(a, b));
}

/*
===============
Scr_DistanceSquared
===============
*/
void Scr_DistanceSquared()
{
	vec3_t a;
	vec3_t b;

	Scr_GetVector(0, a);
	Scr_GetVector(1, b);

	Scr_AddFloat(Vec3DistanceSq(a, b));
}

/*
===============
Scr_Length
===============
*/
void Scr_Length()
{
	vec3_t v;

	Scr_GetVector(0, v);
	Scr_AddFloat(Vec3Length(v));
}

/*
===============
Scr_LengthSquared
===============
*/
void Scr_LengthSquared()
{
	vec3_t v;

	Scr_GetVector(0, v);
	Scr_AddFloat(Vec3LengthSq(v));
}

/*
===============
Scr_Closer
===============
*/
void Scr_Closer()
{
	vec3_t vRef;
	vec3_t vA;
	vec3_t vB;
	float fDistA;
	float fDistB;

	Scr_GetVector(0, vRef);
	Scr_GetVector(1, vA);
	Scr_GetVector(2, vB);

	fDistA = Vec3DistanceSq(vA, vRef);
	fDistB = Vec3DistanceSq(vB, vRef);

	Scr_AddInt(fDistA < fDistB);
}

/*
===============
Scr_VectorDot
===============
*/
void Scr_VectorDot()
{
	vec3_t a;
	vec3_t b;

	Scr_GetVector(0, a);
	Scr_GetVector(1, b);

	Scr_AddFloat(DotProduct(a, b));
}

/*
===============
Scr_VectorNormalize
===============
*/
void Scr_VectorNormalize()
{
	vec3_t a;
	vec3_t b;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("wrong number of arguments to vectornormalize!");
	}

	Scr_GetVector(0, a);

	VectorCopy(a, b);
	Vec3Normalize(b);

	Scr_AddVector(b);
}

/*
===============
Scr_VectorToAngles
===============
*/
void Scr_VectorToAngles()
{
	vec3_t vec;
	vec3_t angles;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("wrong number of arguments to vectortoangle!");
	}

	Scr_GetVector(0, vec);
	vectoangles(vec, angles);
	Scr_AddVector(angles);
}

/*
===============
Scr_AnglesToUp
===============
*/
void Scr_AnglesToUp()
{
	vec3_t angles;
	vec3_t up;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("wrong number of arguments to anglestoup!");
	}

	Scr_GetVector(0, angles);

	AngleVectors(angles, NULL, NULL, up);
	Scr_AddVector(up);
}

/*
===============
Scr_AnglesToRight
===============
*/
void Scr_AnglesToRight()
{
	vec3_t angles;
	vec3_t right;

	Scr_GetVector(0, angles);

	AngleVectors(angles, NULL, right, NULL);
	Scr_AddVector(right);
}

/*
===============
Scr_AnglesToForward
===============
*/
void Scr_AnglesToForward()
{
	vec3_t angles;
	vec3_t forward;

	Scr_GetVector(0, angles);

	AngleVectors(angles, forward, NULL, NULL);
	Scr_AddVector(forward);
}

/*
===============
Scr_IsSubStr
===============
*/
void Scr_IsSubStr()
{
	Scr_AddBool(strstr(Scr_GetString(0), Scr_GetString(1)) != NULL);
}

/*
===============
Scr_GetSubStr
===============
*/
void Scr_GetSubStr()
{
	char tempString[MAX_STRING_CHARS];
	const char *s;
	int startParam;
	int end;
	int start;
	int i;
	char c;

	s = Scr_GetString(0);
	startParam = Scr_GetInt(1);
	end = Scr_GetNumParam() >= 3 ? Scr_GetInt(2) : INT_MAX;
	start = startParam;

	for ( i = 0; start < end; start++, i++ )
	{
		if ( i >= (int)sizeof(tempString) )
		{
			Scr_Error("string too long");
		}

		c = s[start];

		if ( !c )
		{
			break;
		}

		tempString[i] = c;
	}

	tempString[i] = 0;
	Scr_AddString(tempString);
}

/*
===============
Scr_ToLower
===============
*/
void Scr_ToLower()
{
	char tempString[MAX_STRING_CHARS];
	const char *s;
	int i;
	char c;

	s = Scr_GetString(0);

	for ( i = 0; i < MAX_STRING_CHARS; i++, s++ )
	{
		c = tolower(*s);
		tempString[i] = c;

		if ( !c )
		{
			Scr_AddString(tempString);
			return;
		}
	}

	Scr_Error("string too long");
}

/*
===============
Scr_StrTok
===============
*/
void Scr_StrTok()
{
	char tempString[MAX_STRING_CHARS];
	const char *s;
	const char *delim;
	int delimLen;
	int source;
	int dest;
	char c;
	int i;

	s = Scr_GetString(0);
	delim = Scr_GetString(1);
	delimLen = strlen(delim);
	dest = 0;

	Scr_MakeArray();

	for ( source = 0; ; source++ )
	{
		c = s[source];

		if ( !c )
		{
			break;
		}

		for ( i = 0; i < delimLen; i++ )
		{
			if ( c != delim[i] )
			{
				continue;
			}

			if ( dest )
			{
				tempString[dest] = 0;

				Scr_AddString(tempString);
				Scr_AddArray();

				dest = 0;
			}

			goto nextChar;
		}

		tempString[dest] = c;
		dest++;

		if ( dest >= (int)sizeof(tempString) )
		{
			Scr_Error("string too long");
		}
nextChar:
		;
	}

	if ( dest )
	{
		tempString[dest] = 0;

		Scr_AddString(tempString);
		Scr_AddArray();

		dest = 0;
	}
}

/*
===============
Scr_SetBlur
===============
*/
void Scr_SetBlur()
{
	float fValue;
	float fTime;
	int iTime;

	fValue = Scr_GetFloat(0);
	fTime = Scr_GetFloat(1);

	if ( fTime < 0 )
	{
		Scr_ParamError(1, "Time must be positive");
	}

	iTime = fTime * 1000;

	if ( fValue < 0 )
	{
		Scr_ParamError(0, "Blur value must be greater than 0");
	}

	SV_GameSendServerCommand(-1, va("scr_blur %i %f %i %i", iTime, fValue, 0, 1));
}

/*
===============
Scr_MusicPlay
===============
*/
void Scr_MusicPlay()
{
	const char *pszSoundName;

	pszSoundName = Scr_GetString(0);

	if ( !Com_FindSoundAlias(pszSoundName) )
	{
		Scr_ParamError(0, va("unknown sound alias '%s'", pszSoundName));
	}

	SV_GameSendServerCommand(-1, va("mu_play %s", pszSoundName));
}

/*
===============
Scr_MusicStop
===============
*/
void Scr_MusicStop()
{
	int fadeTime;

	switch ( Scr_GetNumParam() )
	{
	case 1:
		fadeTime = I_fround(Scr_GetFloat(0) * 1000.0f);
		break;

	case 0:
		fadeTime = 0;
		break;

	default:
		Scr_Error(va("Incorrect number of parameters\n"));
		return;
	}

	if ( fadeTime < 0 )
	{
		Scr_Error(va("musicStop: fade time must be >= 0\n"));
	}

	SV_GameSendServerCommand(-1, va("mu_stop %i", fadeTime));
}

/*
===============
Scr_SoundFade
===============
*/
void Scr_SoundFade()
{
	float fTargetVol;
	int iFadeTime;

	fTargetVol = Scr_GetFloat(0);

	if ( Scr_GetNumParam() > 1 )
	{
		iFadeTime = Scr_GetFloat(1) * 1000;
	}
	else
	{
		iFadeTime = 0;
	}

	SV_GameSendServerCommand(-1, va("snd_fade %f %i\n", fTargetVol, iFadeTime));
}

/*
===============
Scr_PrecacheModel
===============
*/
void Scr_PrecacheModel()
{
	if ( !level.initializing )
	{
		Scr_Error("precacheModel must be called before any wait statements in the level script\n");
	}

	G_ModelIndex(Scr_GetString(0));
}

/*
===============
Scr_PrecacheShellShock
===============
*/
void Scr_PrecacheShellShock()
{
	if ( !level.initializing )
	{
		Scr_Error("precacheShellShock must be called before any wait statements in the level script\n");
	}

	G_ShellShockIndex(Scr_GetString(0));
}

/*
===============
Scr_PrecacheItem
===============
*/
void Scr_PrecacheItem()
{
	if ( !level.initializing )
	{
		Scr_Error("precacheItem must be called before any wait statements in the level script\n");
	}

	const char *pszItemName = Scr_GetString(0);
	const gitem_t *item = G_FindItem(pszItemName);

	if ( !item )
	{
		Scr_ParamError(0, va("unknown item '%s'", pszItemName));
	}

	int iItemIndex = item - bg_itemlist;

	RegisterItem(iItemIndex, qtrue);
}

/*
===============
Scr_PrecacheMaterial
===============
*/
void Scr_PrecacheMaterial()
{
	if ( !level.initializing )
	{
		Scr_Error("precacheShader must be called before any wait statements in the gametype or level script\n");
	}

	const char *materialName = Scr_GetString(0);

	if ( !materialName[0] )
	{
		Scr_ParamError(0, "Shader name string is empty");
	}

	G_MaterialIndex(materialName);
}

/*
===============
Scr_PrecacheString
===============
*/
void Scr_PrecacheString()
{
	char string[MAX_STRING_CHARS];

	if ( !level.initializing )
	{
		Scr_Error("precacheString must be called before any wait statements in the gametype or level script\n");
	}

	Scr_ConstructMessageString(0, 0, "Precache String", string, sizeof(string));

	if ( string[0] )
	{
		G_LocalizedStringIndex(string);
	}
}

/*
===============
Scr_PrecacheRumble
===============
*/
void Scr_PrecacheRumble()
{
}

/*
===============
Scr_AmbientPlay
===============
*/
void Scr_AmbientPlay()
{
	int iFadeTime;
	const char *pszAliasName;

	iFadeTime = 0;

	switch ( Scr_GetNumParam() )
	{
	case 2:
		iFadeTime = I_fround(Scr_GetFloat(1) * 1000.0f);
		// falls through
	case 1:
		pszAliasName = Scr_GetString(0);
		break;

	default:
		Scr_Error(va("Incorrect number of parameters"));
		return;
	}

	if ( !pszAliasName[0] )
	{
		Scr_Error(va("ambientPlay: alias name cannot be the empty string... use stop or fade version\n"));
	}

	if ( iFadeTime < 0 )
	{
		Scr_Error(va("ambientPlay: fade time must be >= 0\n"));
	}

	if ( !Com_FindSoundAlias(pszAliasName) )
	{
		Scr_ParamError(0, va("unknown sound alias '%s'", pszAliasName));
	}

	SV_SetConfigstring(CS_AMBIENT, va("n\\%s\\t\\%i", pszAliasName, level.time + iFadeTime));
}

/*
===============
Scr_AmbientStop
===============
*/
void Scr_AmbientStop()
{
	int iFadeTime;

	switch ( Scr_GetNumParam() )
	{
	case 1:
		iFadeTime = I_fround(Scr_GetFloat(0) * 1000.0f);
		break;

	case 0:
		iFadeTime = 0;
		break;

	default:
		Scr_Error(va("Incorrect number of parameters\n"));
		return;
	}

	if ( iFadeTime < 0 )
	{
		Scr_Error(va("ambientStop: fade time must be >= 0\n"));
	}

	SV_SetConfigstring(CS_AMBIENT, va("t\\%i", level.time + iFadeTime));
}

/*
===============
Scr_CheckForSaveErrors
===============
*/
void Scr_CheckForSaveErrors( int saveId )
{
	switch ( saveId )
	{
	case -1:
		Scr_Error("Attempting to save during a restart.\n");
		break;

	case -2:
		Scr_Error("Attempting to save multiple times in a single frame.\n");
		break;
	}
}

/*
===============
Scr_SaveGame
===============
*/
void Scr_SaveGame()
{
	const char *filename;
	const char *description = "";
	const char *screenshot;
	char filepath[64];
	const char *mapname;
	int saveId;

	if ( g_entities[0].health <= 0 )
	{
		Scr_Error("Attempting to save while dead\n");
	}

	mapname = Dvar_GetString("mapname");
	filename = Scr_GetString(0);

	if ( !strlen(filename) )
	{
		filename = "auto";
	}

	if ( Scr_GetNumParam() > 1 )
	{
		description = Scr_GetIString(1);
	}

	if ( Scr_GetNumParam() > 2 )
	{
		screenshot = Scr_GetString(2);
	}
	else
	{
		screenshot = "$default";
	}

	if ( !I_stricmp(filename, "levelstart") )
	{
		Com_sprintf(filepath, sizeof(filepath), "autosave\\%s", mapname);
	}
	else
	{
		Com_sprintf(filepath, sizeof(filepath), "autosave\\%s-%s", mapname, filename);
	}

	SaveMemory_ClearForcedCommitFlag();
	saveId = SV_AddPendingSave(filepath, description, screenshot, SAVE_TYPE_AUTOSAVE, 2);
	Scr_CheckForSaveErrors(saveId);
}

/*
===============
Scr_SaveGameNoCommit
===============
*/
void Scr_SaveGameNoCommit()
{
	const char *filename;
	const char *description = "";
	const char *screenshot;
	char filepath[64];
	const char *mapname;
	int saveId;

	if ( g_entities[0].health <= 0 )
	{
		Scr_Error("Attempting to save while dead\n");
	}

	mapname = Dvar_GetString("mapname");
	filename = Scr_GetString(0);

	if ( !strlen(filename) )
	{
		filename = "auto";
	}

	if ( Scr_GetNumParam() > 1 )
	{
		description = Scr_GetIString(1);
	}

	if ( Scr_GetNumParam() > 2 )
	{
		screenshot = Scr_GetString(2);
	}
	else
	{
		screenshot = "$default";
	}

	if ( !I_stricmp(filename, "levelstart") )
	{
		Com_sprintf(filepath, sizeof(filepath), "autosave\\%s", mapname);
	}
	else
	{
		Com_sprintf(filepath, sizeof(filepath), "autosave\\%s-%s", mapname, filename);
	}

	SaveMemory_ClearForcedCommitFlag();
	saveId = SV_AddPendingSave(filepath, description, screenshot, SAVE_TYPE_AUTOSAVE, 1);
	Scr_CheckForSaveErrors(saveId);
	Scr_AddInt(saveId);
}

/*
===============
Scr_IsSaveSuccessful
===============
*/
void Scr_IsSaveSuccessful()
{
	SaveGame *save;

	save = SaveMemory_GetSaveHandle(SAVE_GAME_HANDLE);
	Scr_AddBool(SaveMemory_IsSuccessful(save));
}

/*
===============
Scr_IsRecentlyLoaded
===============
*/
void Scr_IsRecentlyLoaded()
{
	Scr_AddBool(SaveMemory_IsRecentlyLoaded());
}

/*
===============
Scr_CommitSave
===============
*/
void Scr_CommitSave()
{
	SaveGame *save;
	int saveId;
	const SaveHeader *header;

	save = SaveMemory_GetSaveHandle(SAVE_GAME_HANDLE);
	saveId = Scr_GetInt(0);

	if ( SaveMemory_IsCommitForced() )
	{
		SaveMemory_ClearForcedCommitFlag();
		return;
	}

	if ( !SaveMemory_IsWaitingForCommit(save) )
	{
		save = SaveMemory_GetSaveHandle(SAVE_LAST_COMMITTED);
		header = SaveMemory_GetHeader(save);

		if ( saveId == header->saveId || header->saveId == 0 )
		{
			return;
		}

		Scr_Error("Save Commit attempted with no valid committable save available");
	}

	header = SaveMemory_GetHeader(save);

	if ( saveId != header->saveId )
	{
		Scr_Error(va("Save Commit attempted on incorrect save currentsave:%i, commit:%i", saveId, header->saveId));
	}

	if ( !G_CommitSavedGame(saveId) )
	{
		Scr_Error("Attempting to commit an invalid save");
	}
}

/*
===============
GScr_RadiusDamage
===============
*/
void GScr_RadiusDamage()
{
	vec3_t origin;

	Scr_GetVector(0, origin);

	float range = Scr_GetFloat(1);
	float max_damage = Scr_GetFloat(2);
	float min_damage = Scr_GetFloat(3);

	level.bPlayerIgnoreRadiusDamage = level.bPlayerIgnoreRadiusDamageLatched;
	G_RadiusDamage(origin, &g_entities[ENTITYNUM_WORLD], max_damage, min_damage, range, NULL, MOD_EXPLOSIVE);
	level.bPlayerIgnoreRadiusDamage = qfalse;
}

/*
===============
GScr_SetPlayerIgnoreRadiusDamage
===============
*/
void GScr_SetPlayerIgnoreRadiusDamage()
{
	level.bPlayerIgnoreRadiusDamageLatched = Scr_GetInt(0);
}

/*
===============
GScr_ChangeLevel
===============
*/
void GScr_ChangeLevel()
{
	const char *mapname;
	gentity_t *player;

	player = G_Find(NULL, FOFS(classname), scr_const.player);

	if ( player->health <= 0 || g_reloading->current.integer )
	{
		return;
	}

	// cases fall through
	switch ( Scr_GetNumParam() )
	{
	default:
		level.exitTime = I_fround(Scr_GetFloat(2) * 1000.0f);

		if ( level.exitTime < 0 )
		{
			Scr_ParamError(1, "exitTime cannot be negative");
		}

	case 2:
		level.savePersist = Scr_GetInt(1);

	case 1:
		break;
	}

	mapname = Scr_GetString(0);

	if ( Scr_GetNumParam() > 2 && g_changelevel_time->current.decimal > 0 )
	{
		level.exitTime = I_fround(g_changelevel_time->current.decimal * 1000.0f);
	}

	level.changelevel = qtrue;
	G_SetNextMap(mapname);
}

/*
===============
GScr_MissionSuccess
===============
*/
void GScr_MissionSuccess()
{
	if ( Scr_GetNumParam() > 2 )
	{
		Scr_Error("missionSuccess only takes two parameters: missionSuccess(nextMap, persistent)\n");
	}

	GScr_ChangeLevel();
	level.bMissionSuccess = qtrue;
}

/*
===============
GScr_MissionFailed
===============
*/
void GScr_MissionFailed()
{
	gentity_t *player;

	player = G_Find(NULL, FOFS(classname), scr_const.player);

	if ( player )
	{
		respawn(player);
		level.bMissionFailed = qtrue;
	}
}

/*
===============
GScr_SetMissionDvar
===============
*/
void GScr_SetMissionDvar()
{
	const char *dvarName;
	const char **missionDvar;
	const char *newString;
	const dvar_t *dvar;
	int newVal;

	dvarName = Scr_GetString(0);

	for ( missionDvar = missionDvarList; *missionDvar; missionDvar++ )
	{
		// Original bug: strcmp without '!' (jumps to the next entry when equal)
		if ( strcmp(dvarName, *missionDvar) )
		{
			dvar = Dvar_FindVar(dvarName);

			if ( !dvar )
			{
				Scr_Error(va("Mission dvar has valid name, but was not found: %s\n", dvarName));
			}

			if ( dvar->type == DVAR_TYPE_INT )
			{
				newVal = Scr_GetInt(1);
				Dvar_SetIntByName(dvarName, newVal);
				return;
			}
			if ( dvar->type == DVAR_TYPE_STRING )
			{
				newString = Scr_GetString(1);
				Dvar_SetStringByName(dvarName, newString);
				return;
			}

			Scr_Error(va("Mission dvar has valid name, but invalid type: %s is of type %i\n", dvarName, dvar->type));
		}
	}

	Scr_Error(va("Invalid mission dvar name: %s\n", dvarName));
}

/*
===============
GScr_Cinematic
===============
*/
void GScr_Cinematic()
{
	const char *cinematic;

	if ( g_reloading->current.integer )
	{
		return;
	}

	switch ( Scr_GetNumParam() )
	{
	case 1:
		break;
	default:
		level.exitTime = I_fround(Scr_GetFloat(1) * 1000.0f);

		if ( level.exitTime < 0 )
		{
			Scr_ParamError(1, "exitTime cannot be negative");
		}
		break;
	}

	cinematic = Scr_GetString(0);

	if ( Scr_GetNumParam() > 2 && g_changelevel_time->current.decimal > 0 )
	{
		level.exitTime = I_fround(g_changelevel_time->current.decimal * 1000.0f);
	}

	level.changelevel = qtrue;
	I_strncpyz(level.cinematic, cinematic, sizeof(level.cinematic));
	level.bMissionSuccess = qtrue;
}

/*
===============
GScr_Earthquake
===============
*/
void GScr_Earthquake()
{
	gentity_t *tent;
	float scale;
	int duration;
	vec3_t source;
	float radius;

	scale = Scr_GetFloat(0);
	duration = I_fround(Scr_GetFloat(1) * 1000);
	Scr_GetVector(2, source);
	radius = Scr_GetFloat(3);

	if ( scale <= 0 )
	{
		Scr_ParamError(0, "Scale must be greater than 0");
	}

	if ( duration <= 0 )
	{
		Scr_ParamError(1, "duration must be greater than 0");
	}

	if ( radius <= 0 )
	{
		Scr_ParamError(3, "Radius must be greater than 0");
	}

	if ( g_earthquakeEnable->current.boolean )
	{
		tent = G_TempEntity(source, EV_EARTHQUAKE);

		tent->s.angles2[0] = scale;
		tent->s.time = duration;
		tent->s.angles2[1] = radius;
	}
}

/*
===============
GScr_DrawCompassFriendlies
===============
*/
void GScr_DrawCompassFriendlies()
{
	level.bDrawCompassFriendlies = Scr_GetInt(0);
}

/*
===============
GScr_WeaponFireTime
===============
*/
void GScr_WeaponFireTime()
{
	int iWeaponIndex;

	iWeaponIndex = G_GetWeaponIndexForName(Scr_GetString(0));

	if ( !iWeaponIndex )
	{
		Scr_AddFloat(0);
		return;
	}

	Scr_AddFloat(BG_GetWeaponDef(iWeaponIndex)->fireTime * 0.001f);
}

/*
===============
GScr_WeaponClipSize
===============
*/
void GScr_WeaponClipSize()
{
	int iWeaponIndex;

	iWeaponIndex = G_GetWeaponIndexForName(Scr_GetString(0));

	if ( !iWeaponIndex )
	{
		Scr_AddInt(0);
		return;
	}

	Scr_AddInt(BG_GetAmmoClipSize(BG_ClipForWeapon(iWeaponIndex)));
}

/*
===============
GScr_GetAmmoCount
===============
*/
void GScr_GetAmmoCount( scr_entref_t entref )
{
	gentity_t *ent;
	int iWeaponIndex;

	ent = GetPlayerEntity(entref);
	iWeaponIndex = G_GetWeaponIndexForName(Scr_GetString(0));

	if ( !iWeaponIndex )
	{
		Scr_AddInt(0);
		return;
	}

	Scr_AddInt(BG_WeaponAmmo(&ent->client->ps, iWeaponIndex));
}

/*
===============
GScr_WeaponIsSemiAuto
===============
*/
void GScr_WeaponIsSemiAuto()
{
	int iWeaponIndex;

	iWeaponIndex = G_GetWeaponIndexForName(Scr_GetString(0));

	if ( !iWeaponIndex )
	{
		Scr_AddInt(0);
		return;
	}

	Scr_AddInt(BG_GetWeaponDef(iWeaponIndex)->semiAuto);
}

/*
===============
GScr_WeaponIsBoltAction
===============
*/
void GScr_WeaponIsBoltAction()
{
	int iWeaponIndex;

	iWeaponIndex = G_GetWeaponIndexForName(Scr_GetString(0));

	if ( !iWeaponIndex )
	{
		Scr_AddInt(0);
		return;
	}

	Scr_AddInt(BG_GetWeaponDef(iWeaponIndex)->boltAction);
}

/*
===============
GScr_WeaponType
===============
*/
void GScr_WeaponType()
{
	int iWeaponIndex;

	iWeaponIndex = G_GetWeaponIndexForName(Scr_GetString(0));

	if ( !iWeaponIndex )
	{
		Scr_AddString("none");
		return;
	}

	Scr_AddString(BG_GetWeaponTypeName(BG_GetWeaponDef(iWeaponIndex)->weaponType));
}

/*
===============
GScr_GetWeaponDef
===============
*/
WeaponDef *GScr_GetWeaponDef()
{
	int iWeaponIndex;

	iWeaponIndex = G_GetWeaponIndexForName(Scr_GetString(0));

	if ( !iWeaponIndex )
	{
		Scr_Error("unknown weapon");
	}

	return BG_GetWeaponDef(iWeaponIndex);
}

/*
===============
GScr_WeaponFightDist
===============
*/
void GScr_WeaponFightDist()
{
	Scr_AddFloat(GScr_GetWeaponDef()->fightDist);
}

/*
===============
GScr_WeaponMaxDist
===============
*/
void GScr_WeaponMaxDist()
{
	Scr_AddFloat(GScr_GetWeaponDef()->maxDist);
}

/*
===============
GScr_IsTurretActive
===============
*/
void GScr_IsTurretActive()
{
	gentity_t *pTurret;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("illegal call to isturretactive()\n");
		return;
	}

	pTurret = Scr_GetEntity(0);

	if ( !pTurret )
	{
		Scr_Error("NULL turret passed to isturretactive");
		return;
	}

	Scr_AddBool(pTurret->active);
}

/*
===============
GScr_GetMoveDelta
===============
*/
void GScr_GetMoveDelta()
{
	scr_anim_s anim;
	vec2_t rot;
	vec3_t trans;

	float startTime = 0;
	float endTime = 1;

	// cases fall through: 3 params sets end and start time, 2 only start time
	switch ( Scr_GetNumParam() )
	{
	default:
		endTime = Scr_GetFloat(2);

		if ( endTime < 0 || endTime > 1 )
		{
			Scr_ParamError(2, "end time must be between 0 and 1");
		}

	case 2:
		startTime = Scr_GetFloat(1);

		if ( startTime < 0 || startTime > 1 )
		{
			Scr_ParamError(1, "start time must be between 0 and 1");
		}

	case 1:
		break;
	}

	anim = Scr_GetAnim(0, NULL);
	XAnimGetRelDelta(Scr_GetAnims(anim.tree), anim.index, rot, trans, startTime, endTime);

	Scr_AddVector(trans);
}

/*
===============
GScr_GetAngleDelta
===============
*/
void GScr_GetAngleDelta()
{
	scr_anim_s anim;
	vec2_t rot;
	vec3_t trans;

	float startTime = 0;
	float endTime = 1;

	// cases fall through: 3 params sets end and start time, 2 only start time
	switch ( Scr_GetNumParam() )
	{
	default:
		endTime = Scr_GetFloat(2);

		if ( endTime < 0 || endTime > 1 )
		{
			Scr_ParamError(2, "end time must be between 0 and 1");
		}

	case 2:
		startTime = Scr_GetFloat(1);

		if ( startTime < 0 || startTime > 1 )
		{
			Scr_ParamError(1, "start time must be between 0 and 1");
		}

	case 1:
		break;
	}

	anim = Scr_GetAnim(0, NULL);
	XAnimGetRelDelta(Scr_GetAnims(anim.tree), anim.index, rot, trans, startTime, endTime);

	Scr_AddFloat(RotationToYaw(rot));
}

/*
===============
GScr_GetNorthYaw
===============
*/
void GScr_GetNorthYaw()
{
	char northYawString[32];

	SV_GetConfigstring(CS_NORTHYAW, northYawString, sizeof(northYawString));
	Scr_AddFloat(atof(northYawString));
}

/*
===============
Scr_LoadFX
===============
*/
void Scr_LoadFX()
{
	int id;
	const char *filename = Scr_GetString(0);

	id = G_EffectIndex(filename);

	if ( !id && !level.initializing )
	{
		Scr_Error("loadFx must be called before any wait statements in the level script, or on an already loaded effect\n");
	}

	Scr_AddInt(id);
}

/*
===============
Scr_FxParamError
===============
*/
void Scr_FxParamError( const char *errorString, int fxId )
{
	char fxName[MAX_STRING_CHARS];

	if ( fxId )
		SV_GetConfigstring(fxId + CS_EFFECT_NAMES, fxName, sizeof(fxName));
	else
		strcpy(fxName, "not successfully loaded");

	Scr_Error(va("%s (effect = %s)\n", errorString, fxName));
}

/*
===============
Scr_PlayFX
===============
*/
void Scr_PlayFX()
{
	gentity_t *ent;
	int fxId;
	int numParams;
	float vecLength;
	vec3_t pos;
	vec3_t axis[3];

	numParams = Scr_GetNumParam();

	if ( numParams < 2 || numParams > 4 )
	{
		Scr_Error("Incorrect number of parameters");
	}

	fxId = Scr_GetInt(0);
	Scr_GetVector(1, pos);

	ent = G_TempEntity(pos, EV_PLAY_FX);
	ent->s.eventParm = (unsigned char)fxId;

	if ( numParams == 2 )
	{
		ent->s.apos.trBase[0] = -90;
		return;
	}

	Scr_GetVector(2, axis[0]);
	vecLength = Vec3Length(axis[0]);

	if ( vecLength == 0 )
	{
		Scr_FxParamError("playFx called with (0 0 0) forward direction", fxId);
	}

	VectorScale(axis[0], 1.0f / vecLength, axis[0]);

	if ( numParams == 3 )
	{
		vectoangles(axis[0], ent->s.apos.trBase);
		return;
	}

	Scr_GetVector(3, axis[2]);
	vecLength = Vec3Length(axis[2]);

	if ( vecLength == 0 )
	{
		Scr_FxParamError("playFx called with (0 0 0) up direction", fxId);
	}

	VectorScale(axis[2], 1.0f / vecLength, axis[2]);
	Vec3Cross(axis[2], axis[0], axis[1]);

	vecLength = Vec3Length(axis[1]);

	if ( vecLength < 0.001f )
	{
		Scr_FxParamError("playFx called an up direction 0 or 180 degrees from forward", fxId);
	}
	else if ( vecLength < 0.999f )
	{
		VectorScale(axis[1], 1.0f / vecLength, axis[1]);
		Vec3Cross(axis[0], axis[1], axis[2]);
	}

	AxisToAngles(axis, ent->s.apos.trBase);
}

/*
===============
Scr_PlayFXOnTag
===============
*/
void Scr_PlayFXOnTag()
{
	int fxId;
	int csIndex;
	gentity_t *ent;
	unsigned int tag;

	if ( Scr_GetNumParam() != 3 )
	{
		Scr_Error("Incorrect number of parameters");
	}

	fxId = Scr_GetInt(0);

	if ( fxId <= 0 || fxId >= MAX_EFFECT_NAMES )
	{
		Scr_ParamError(0, va("effect id %i is invalid\n", fxId));
	}

	ent = Scr_GetEntity(1);

	if ( !ent->model )
	{
		Scr_ParamError(1, "cannot play fx on entity with no model");
	}

	tag = Scr_GetConstLowercaseString(2);

	if ( strchr(SL_ConvertToString(tag), '"') )
	{
		Scr_ParamError(2, "cannot use \" characters in tag names\n");
	}

	if ( SV_DObjGetBoneIndex(ent, tag) < 0 )
	{
		SV_DObjDumpInfo(ent);
		Scr_ParamError(2, va("tag '%s' does not exist on entity with model '%s'", SL_ConvertToString(tag), G_ModelName(ent->model)));
	}

	csIndex = G_FindConfigstringIndex(va("%02d%s", fxId, SL_ConvertToString(tag)), CS_EFFECT_TAGS, MAX_EFFECT_TAGS, qtrue, NULL);

	G_AddEvent(ent, EV_PLAY_FX_ON_TAG, csIndex);
}

/*
===============
Scr_PlayLoopedFX
===============
*/
void Scr_PlayLoopedFX()
{
	gentity_t *ent;
	int fxId;
	vec3_t pos;
	vec3_t fwd;
	vec3_t up;
	float cullDist;
	int repeat;

	if ( Scr_GetNumParam() < 3 || Scr_GetNumParam() > 6 )
	{
		Scr_Error("Incorrect number of parameters");
	}

	VectorClear(fwd);
	VectorClear(up);

	cullDist = 0;
	fxId = Scr_GetInt(0);

	// optional parms
	switch ( Scr_GetNumParam() )
	{
	case 6:
		Scr_GetVector(5, up);

		if ( Vec3Normalize(up) == 0 )
		{
			char fxName[MAX_STRING_CHARS];

			if ( fxId )
				SV_GetConfigstring(fxId + CS_EFFECT_NAMES, fxName, sizeof(fxName));
			else
				strcpy(fxName, "not successfully loaded");

			Scr_Error(va("playLoopedFx called with (0 0 0) up direction (effect = %s)\n", fxName));
		}
		// fall through

	case 5:
		Scr_GetVector(4, fwd);

		if ( Vec3Normalize(fwd) == 0 )
		{
			char fxName[MAX_STRING_CHARS];

			if ( fxId )
				SV_GetConfigstring(fxId + CS_EFFECT_NAMES, fxName, sizeof(fxName));
			else
				strcpy(fxName, "not successfully loaded");

			Scr_Error(va("playLoopedFx called with (0 0 0) forward direction (effect = %s)\n", fxName));
		}
		// fall through

	case 4:
		cullDist = Scr_GetFloat(3);
		break;
	}

	Scr_GetVector(2, pos);
	repeat = I_fround(Scr_GetFloat(1) * 1000);

	if ( repeat <= 0 )
	{
		Scr_Error(va("playLoopedFx called with %f s repeat (should be >= 0.0005s)\n", repeat));
	}

	ent = G_Spawn();

	ent->s.eType = ET_LOOP_FX;
	ent->s.scale = (byte)fxId;

	G_SetOrigin(ent, pos);
	VectorCopy(fwd, ent->s.origin2);

	ent->s.eventParm = DirToByte(up);
	ent->s.angles2[0] = cullDist;
	ent->s.angles2[1] = repeat;

	SV_LinkEntity(ent);
	Scr_AddEntity(ent);
}

/*
===============
Scr_GetFXVis
===============
*/
void Scr_GetFXVis()
{
	vec3_t start;
	vec3_t end;
	float vis;

	Scr_GetVector(0, start);
	Scr_GetVector(1, end);

	vis = SV_FX_GetVisibility(start, end);
	Scr_AddFloat(vis);
}

/*
===============
Scr_SetFog
===============
*/
void Scr_SetFog( const char *cmd, float fNear, float fFar, float fDensity, float fRed, float fGreen, float fBlue, float fTime )
{
	if ( fNear < 0 )
	{
		Scr_Error(va("%s: near distance must be >= 0", cmd));
	}

	if ( fFar <= fNear )
	{
		Scr_Error(va("%s: near distance must be less than far distance", cmd));
	}

	if ( fRed < 0 || fRed > 1 || fGreen < 0 || fGreen > 1 || fBlue < 0 || fBlue > 1 )
	{
		Scr_Error(va("%s: red/green/blue color components must be in the range [0, 1]", cmd));
	}

	if ( fTime < 0 )
	{
		Scr_Error(va("%s: transition time must be >= 0 seconds", cmd));
	}

	if ( level.loading != LOADING_SAVEGAME )
	{
		G_setfog(va("%g %g %g %g %g %g %.0f", fNear, fFar, fDensity, fRed, fGreen, fBlue, fTime * 1000));
	}
}

/*
===============
Scr_SetLinearFog
===============
*/
void Scr_SetLinearFog()
{
	if ( Scr_GetNumParam() != 6 )
	{
		Scr_Error("Incorrect number of parameters\n");
	}

	float fNear = Scr_GetFloat(0);
	float fFar = Scr_GetFloat(1);
	float fRed = Scr_GetFloat(2);
	float fGreen = Scr_GetFloat(3);
	float fBlue = Scr_GetFloat(4);
	float fTime = Scr_GetFloat(5);

	Scr_SetFog("setCullFog", fNear, fFar, 1.0, fRed, fGreen, fBlue, fTime);
}

/*
===============
Scr_SetExponentialFog
===============
*/
void Scr_SetExponentialFog()
{
	if ( Scr_GetNumParam() != 5 )
	{
		Scr_Error("Incorrect number of parameters\n");
	}

	float fDensity = Scr_GetFloat(0);
	float fRed = Scr_GetFloat(1);
	float fGreen = Scr_GetFloat(2);
	float fBlue = Scr_GetFloat(3);
	float fTime = Scr_GetFloat(4);

	if ( fDensity <= 0 || fDensity >= 1 )
	{
		Scr_Error("setExpFog: distance must be greater than 0 and less than 1");
	}

	Scr_SetFog("setExpFog", 0, 1.0, fDensity, fRed, fGreen, fBlue, fTime);
}

/*
===============
Scr_SetCullDist
===============
*/
void Scr_SetCullDist()
{
	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("Incorrect number of parameters\n");
	}

	SV_SetConfigstring(CS_CULLDIST, va("%g", Scr_GetFloat(0)));
}

/*
===============
Scr_SetSunLight
===============
*/
void Scr_SetSunLight()
{
	if ( Scr_GetNumParam() != 3 )
	{
		Scr_Error("Incorrect number of parameters\n");
	}

	SV_SetConfigstring(CS_SUNLIGHT, va("%g %g %g", Scr_GetFloat(0), Scr_GetFloat(1), Scr_GetFloat(2)));
}

/*
===============
Scr_ResetSunLight
===============
*/
void Scr_ResetSunLight()
{
	if ( Scr_GetNumParam() != 0 )
	{
		Scr_Error("Incorrect number of parameters\n");
	}

	SV_SetConfigstring(CS_SUNLIGHT, "");
}

/*
===============
Scr_BadPlace_Delete
===============
*/
void Scr_BadPlace_Delete()
{
	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("Incorrect number of parameters\n");
		return;
	}

	if ( !Scr_GetString(0)[0] )
	{
		Scr_Error("badplace_delete called with name \"\"");
		return;
	}

	Path_RemoveBadPlace(Scr_GetConstString(0));
}

/*
===============
Scr_BadPlace_Cylinder
===============
*/
void Scr_BadPlace_Cylinder()
{
	badplace_arc_t arc;
	unsigned int name;
	float msec;
	int duration;
	int teamflags;

	if ( Scr_GetNumParam() < 5 )
	{
		Scr_Error("Incorrect badplace_cylinder() call.\n");
		return;
	}

	if ( Scr_GetString(0)[0] )
	{
		name = Scr_GetConstString(0);
	}
	else
	{
		name = 0;
	}

	msec = Scr_GetFloat(1) * 1000.0f;
	FAST_CEIL(duration, msec);
	Scr_GetVector(2, arc.origin);
	arc.radius = Scr_GetFloat(3);
	arc.halfheight = Scr_GetFloat(4) * 0.5f;
	arc.angle0 = 0;
	arc.angle1 = 360;

	teamflags = Scr_GetTeamFlags(5, "badplace_cylinder");

	if ( !teamflags )
	{
		teamflags = 14; // all teams
	}

	Path_MakeArcBadPlace(name, duration, teamflags, &arc);
}

/*
===============
Scr_BadPlace_Arc
===============
*/
void Scr_BadPlace_Arc()
{
	badplace_arc_t arc;
	unsigned int name;
	float msec;
	int duration;
	int teamflags;
	float angle;
	vec3_t vAngles;

	if ( Scr_GetNumParam() < 8 )
	{
		Scr_Error("Incorrect usage for badplace_arc()\n");
		return;
	}

	if ( Scr_GetString(0)[0] )
	{
		name = Scr_GetConstString(0);
	}
	else
	{
		name = 0;
	}

	msec = Scr_GetFloat(1) * 1000.0f;
	FAST_CEIL(duration, msec);
	Scr_GetVector(2, arc.origin);
	arc.radius = Scr_GetFloat(3);
	arc.halfheight = Scr_GetFloat(4) * 0.5f;
	Scr_GetVector(5, vAngles);
	angle = vectoyaw(vAngles);
	arc.angle0 = angle - Scr_GetFloat(6);

	if ( arc.angle0 > angle )
	{
		Scr_Error("left angle < 0 in badplace_arc\n");
	}

	arc.angle1 = angle + Scr_GetFloat(7);

	if ( arc.angle1 < angle )
	{
		Scr_Error("right angle < 0 in badplace_arc\n");
	}

	if ( arc.angle1 - arc.angle0 >= 360 )
	{
		arc.angle0 = 0;
		arc.angle1 = 360;
	}
	else
	{
		arc.angle0 = AngleNormalize360Accurate(arc.angle0);
		arc.angle1 = AngleNormalize360Accurate(arc.angle1);
	}

	teamflags = Scr_GetTeamFlags(8, "badplace_arc");

	if ( !teamflags )
	{
		teamflags = 14; // all teams
	}

	Path_MakeArcBadPlace(name, duration, teamflags, &arc);
}

/*
===============
GScr_GetNumParts
===============
*/
void GScr_GetNumParts()
{
	XModel *model;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("Incorrect use of getnumparts()");
	}

	model = SV_XModelGet(Scr_GetString(0));

	Scr_AddInt(XModelNumBones(model));
}

/*
===============
GScr_GetPartName
===============
*/
void GScr_GetPartName()
{
	XModel *model;
	unsigned int index;
	unsigned int numbones;
	unsigned short name;

	if ( Scr_GetNumParam() != 2 )
	{
		Scr_Error("Incorrect usage for getpartname()");
	}

	model = SV_XModelGet(Scr_GetString(0));
	index = Scr_GetInt(1);

	numbones = XModelNumBones(model);

	if ( index >= numbones )
	{
		Scr_ParamError(1, va("index out of range (0 - %d)", numbones - 1));
	}

	name = XModelBoneNames(model)[index];

	if ( !name )
	{
		Scr_ParamError(0, "bad model");
	}

	Scr_AddConstString(name);
}

/*
===============
GScr_GetEntAnimTree
===============
*/
XAnimTree_s *GScr_GetEntAnimTree( gentity_t *ent )
{
	XAnimTree_s *tree;

	tree = G_GetEntAnimTree(ent);

	if ( !tree )
	{
		Scr_Error(va("entity of type '%s', classname '%s', origin (%f, %f, %f) does not have an animation tree",
		             G_GetEntityTypeName(ent), SL_ConvertToString(ent->classname),
		             ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2]));
	}

	return tree;
}

/*
===============
G_UpdateAnim
===============
*/
void G_UpdateAnim( gentity_t *ent )
{
	if ( !( ent->flags & 0x1000 ) )
	{
		G_DObjUpdateServerTime(ent, qtrue);
	}
}

/*
===============
ScrCmd_animscriptedInternal
===============
*/
void ScrCmd_animscriptedInternal( scr_entref_t entref, qboolean bDelayForActor )
{
	gentity_t *ent;
	scr_anim_t anim;
	scr_anim_t root;
	unsigned int notifyName;
	vec3_t origin;
	vec3_t angles;
	scr_thread_t hThread;
	tagInfo_t *tagInfo;
	vec3_t axis[4];
	actor_t *actor;
	XAnimTree_s *pAnimTree;
	unsigned int animModeString;

	ent = GetEntity(entref);
	pAnimTree = GScr_GetEntAnimTree(ent);
	root.tree = 0;
	root.index = 0;
	animModeString = 0;

	if ( Scr_GetNumParam() > 4 )
	{
		animModeString = Scr_GetConstString(4);

		if ( animModeString != scr_const.normal && animModeString != scr_const.deathplant )
		{
			Scr_Error(va("Illegal mode %s for animScripted. Valid modes are normal and deathplant", SL_ConvertToString(animModeString)));
		}

		if ( Scr_GetNumParam() > 5 )
		{
			root = Scr_GetAnim(5, pAnimTree);
		}
	}

	anim = Scr_GetAnim(3, pAnimTree);
	Scr_GetVector(2, angles);
	Scr_GetVector(1, origin);
	notifyName = Scr_GetConstString(0);
	actor = ent->actor;

	if ( actor )
	{
		if ( !actor->Physics.bIsAlive )
		{
			Scr_Error(va("tried to play a scripted animation on a dead AI; entity %i team %s origin %g %g %g targetname %s classname %s\n",
			             ent->s.number, Sentient_NameForTeam(ent->sentient->eTeam),
			             ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2],
			             ent->targetname ? SL_ConvertToString(ent->targetname) : "<undefined>", SL_ConvertToString(ent->classname)));
		}
	}

	if ( actor && bDelayForActor )
	{
		Actor_PushState(actor, AIS_SCRIPTEDANIM);
		Actor_KillAnimScript(actor);

		if ( ent->scripted && ent->scripted->anim )
		{
			if ( g_dumpAnimsCommands->current.integer == ent->s.number )
			{
				DumpAnimCommand("animscripted", pAnimTree, ent->scripted->anim, -1, 1.0f, 0.2f, 1.0f);
			}

			XAnimSetCompleteGoalWeight(pAnimTree, ent->scripted->anim, 1.0f, 0.2f, 1.0f, 0, 0, qfalse);
			G_UpdateAnim(ent);
		}

		if ( !root.tree )
		{
			Scr_AddUndefined();
		}
		else
		{
			Scr_AddAnim(root);
		}

		if ( !animModeString )
		{
			Scr_AddUndefined();
		}
		else
		{
			Scr_AddConstString(animModeString);
		}

		Scr_AddAnim(anim);
		Scr_AddVector(angles);
		Scr_AddVector(origin);
		Scr_AddConstString(notifyName);
		hThread = Scr_ExecEntThread(ent, g_scr_data.scripted_init, 6);
		Scr_FreeThread(hThread);
	}
	else
	{
		G_Animscripted(ent, origin, angles, anim.index, root.index, notifyName, animModeString == scr_const.deathplant);
	}

	if ( !actor || bDelayForActor )
	{
		tagInfo = ent->tagInfo;

		if ( tagInfo )
		{
			G_CalcTagParentAxis(ent, axis);
			MatrixInverseOrthogonal43(axis, tagInfo->parentInvAxis);
		}
	}
}

/*
===============
G_StopAnimScripted
===============
*/
void G_StopAnimScripted( gentity_t *ent )
{
	XAnimTree_s *pAnimTree;
	animscripted_t *scripted;
	actor_t *actor;

	actor = ent->actor;

	if ( actor && actor->eSimulatedState[actor->iSimulatedStateLevel] == AIS_SCRIPTEDANIM )
	{
		Actor_PopState(actor);
	}

	scripted = ent->scripted;

	if ( scripted )
	{
		if ( scripted->anim )
		{
			pAnimTree = GScr_GetEntAnimTree(ent);

			if ( g_dumpAnimsCommands->current.integer == ent->s.number )
			{
				DumpAnimCommand("stopanimscripted", pAnimTree, scripted->anim, -1, 0, 0.2f, 1.0f);
			}

			XAnimSetCompleteGoalWeight(pAnimTree, scripted->anim, 0, 0.2f, 1.0f, 0, 0, qfalse);
		}

		MT_Free(scripted, sizeof(*scripted));
		ent->scripted = NULL;
	}
}

/*
===============
ScrCmd_stopanimscripted
===============
*/
void ScrCmd_stopanimscripted( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);
	G_StopAnimScripted(ent);
}

/*
===============
ScrCmd_animscripted
===============
*/
void ScrCmd_animscripted( scr_entref_t entref )
{
	if ( Scr_GetNumParam() > 6 )
	{
		Scr_Error("too many parameters");
	}

	if ( Scr_GetNumParam() > 6 || Scr_GetNumParam() < 4 )
	{
		Scr_Error("Incorrect number of parameters for animscripted command");
	}

	ScrCmd_animscriptedInternal(entref, qtrue);
}

/*
===============
DumpAnimCommand
===============
*/
void DumpAnimCommand( const char *funcName, XAnimTree_s *tree, unsigned int anim, int root, float weight, float time, float rate )
{
	const XAnim_s *treeanims;

	treeanims = XAnimGetAnims(tree);
	Com_Printf("%s (tree=%s anim=%s root=%s weight=%f time=%f rate=%f)\n",
	           funcName, XAnimGetAnimTreeDebugName(treeanims), XAnimGetAnimDebugName(treeanims, anim),
	           root > 0 ? XAnimGetAnimDebugName(treeanims, root) : "none", weight, time, rate);
}

/*
===============
GScr_ClearAnim
===============
*/
void GScr_ClearAnim( scr_entref_t entref )
{
	unsigned int anim;
	float blendtime;
	gentity_t *ent;
	XAnimTree_s *tree;

	ent = GetEntity(entref);
	tree = GScr_GetEntAnimTree(ent);
	anim = Scr_GetAnim(0, tree).index;
	blendtime = Scr_GetFloat(1);

	if ( g_dumpAnimsCommands->current.integer == ent->s.number )
	{
		DumpAnimCommand("ClearAnim", tree, anim, -1, 0, blendtime, 1.0f);
	}

	XAnimClearTreeGoalWeights(tree, anim, blendtime);
}

/*
===============
GScr_SetAnimKnobInternal
===============
*/
void GScr_SetAnimKnobInternal( scr_entref_t entref, qboolean bRestart )
{
	unsigned int anim;
	float rate;
	float goalTime;
	float goalWeight;
	gentity_t *ent;
	XAnimTree_s *tree;

	ent = GetEntity(entref);
	rate = 1.0f;
	goalTime = 0.2f;
	goalWeight = 1.0f;
	tree = GScr_GetEntAnimTree(ent);

	// cases fall through
	switch ( Scr_GetNumParam() )
	{
	default:
		Scr_Error("too many parameters");

	case 4:
		rate = Scr_GetFloat(3);

		if ( rate < 0 )
		{
			Scr_ParamError(3, "must set nonnegative rate");
		}

	case 3:
		goalTime = Scr_GetFloat(2);

		if ( goalTime < 0 )
		{
			Scr_ParamError(2, "must set nonnegative goal time");
		}

	case 2:
		goalWeight = Scr_GetFloat(1);

		if ( goalWeight < 0 )
		{
			Scr_ParamError(1, "must set nonnegative weight");
		}

	case 1:
		break;
	}

	anim = Scr_GetAnim(0, tree).index;

	if ( g_dumpAnimsCommands->current.integer == ent->s.number )
	{
		DumpAnimCommand(bRestart ? "SetAnimKnobRestart" : "SetAnimKnob", tree, anim, -1, goalWeight, goalTime, rate);
	}

	XAnimSetCompleteGoalWeightKnob(tree, anim, goalWeight, goalTime, rate, 0, bRestart);
	G_UpdateAnim(ent);
}

/*
===============
GScr_SetAnimKnob
===============
*/
void GScr_SetAnimKnob( scr_entref_t entref )
{
	GScr_SetAnimKnobInternal(entref, qfalse);
}

/*
===============
GScr_SetAnimKnobRestart
===============
*/
void GScr_SetAnimKnobRestart( scr_entref_t entref )
{
	GScr_SetAnimKnobInternal(entref, qtrue);
}

/*
===============
GScr_SetAnimKnobAllInternal
===============
*/
void GScr_SetAnimKnobAllInternal( scr_entref_t entref, qboolean bRestart )
{
	scr_anim_t anim;
	scr_anim_t root;
	float rate;
	float goalTime;
	float goalWeight;
	gentity_t *ent;
	XAnimTree_s *tree;

	ent = GetEntity(entref);
	rate = 1.0f;
	goalTime = 0.2f;
	goalWeight = 1.0f;
	tree = GScr_GetEntAnimTree(ent);

	// cases fall through
	switch ( Scr_GetNumParam() )
	{
	default:
		Scr_Error("incorrect number of parameters");

	case 5:
		rate = Scr_GetFloat(4);

		if ( rate < 0 )
		{
			Scr_ParamError(4, "must set nonnegative rate");
		}

	case 4:
		goalTime = Scr_GetFloat(3);

		if ( goalTime < 0 )
		{
			Scr_ParamError(3, "must set nonnegative goal time");
		}

	case 3:
		goalWeight = Scr_GetFloat(2);

		if ( goalWeight < 0 )
		{
			Scr_ParamError(2, "must set nonnegative weight");
		}

	case 2:
		break;
	}

	root = Scr_GetAnim(1, tree);
	anim = Scr_GetAnim(0, tree);

	if ( root.tree != anim.tree )
	{
		Scr_Error("root anim is not in the same anim tree");
	}

	if ( root.index == anim.index )
	{
		Scr_Error("root anim is not an ancestor of the anim");
	}

	if ( g_dumpAnimsCommands->current.integer == ent->s.number )
	{
		DumpAnimCommand(bRestart ? "SetAnimKnobAllRestart" : "SetAnimAllKnob", tree, anim.index, root.index, goalWeight, goalTime, rate);
	}

	if ( !XAnimSetCompleteGoalWeightKnobAll(tree, anim.index, root.index, goalWeight, goalTime, rate, 0, bRestart) )
	{
		G_UpdateAnim(ent);
		return;
	}

	Scr_Error("root anim is not an ancestor of the anim");
}

/*
===============
GScr_SetAnimKnobAll
===============
*/
void GScr_SetAnimKnobAll( scr_entref_t entref )
{
	GScr_SetAnimKnobAllInternal(entref, qfalse);
}

/*
===============
GScr_SetAnimKnobAllRestart
===============
*/
void GScr_SetAnimKnobAllRestart( scr_entref_t entref )
{
	GScr_SetAnimKnobAllInternal(entref, qtrue);
}

/*
===============
GScr_SetAnimInternal
===============
*/
void GScr_SetAnimInternal( scr_entref_t entref, qboolean bRestart )
{
	scr_anim_t anim;
	float rate;
	float goalTime;
	float goalWeight;
	gentity_t *ent;
	XAnimTree_s *tree;

	ent = GetEntity(entref);
	rate = 1.0f;
	goalTime = 0.2f;
	goalWeight = 1.0f;
	tree = GScr_GetEntAnimTree(ent);

	// cases fall through
	switch ( Scr_GetNumParam() )
	{
	default:
		Scr_Error("too many parameters");

	case 4:
		rate = Scr_GetFloat(3);

		if ( rate < 0 )
		{
			Scr_ParamError(3, "must set nonnegative rate");
		}

	case 3:
		goalTime = Scr_GetFloat(2);

		if ( goalTime < 0 )
		{
			Scr_ParamError(2, "must set nonnegative goal time");
		}

	case 2:
		goalWeight = Scr_GetFloat(1);

		if ( goalWeight < 0 )
		{
			Scr_ParamError(1, "must set nonnegative weight");
		}

	case 1:
		break;
	}

	anim = Scr_GetAnim(0, tree);

	if ( g_dumpAnimsCommands->current.integer == ent->s.number )
	{
		DumpAnimCommand(bRestart ? "SetAnimRestart" : "SetAnim", tree, anim.index, -1, goalWeight, goalTime, rate);
	}

	XAnimSetCompleteGoalWeight(tree, anim.index, goalWeight, goalTime, rate, 0, 0, bRestart);
	G_UpdateAnim(ent);
}

/*
===============
GScr_SetAnim
===============
*/
void GScr_SetAnim( scr_entref_t entref )
{
	GScr_SetAnimInternal(entref, qfalse);
}

/*
===============
GScr_SetAnimRestart
===============
*/
void GScr_SetAnimRestart( scr_entref_t entref )
{
	GScr_SetAnimInternal(entref, qtrue);
}

/*
===============
GScr_GetAnimTime
===============
*/
void GScr_GetAnimTime( scr_entref_t entref )
{
	unsigned int anim;
	gentity_t *ent;
	XAnimTree_s *tree;

	ent = GetEntity(entref);
	tree = GScr_GetEntAnimTree(ent);
	anim = Scr_GetAnim(0, tree).index;

	if ( !XAnimHasTime(XAnimGetAnims(tree), anim) )
	{
		Scr_ParamError(0, "blended nonsynchronized animation has no concept of time");
	}

	Scr_AddFloat(XAnimGetTime(tree, anim));
}

/*
===============
GScr_SetFlaggedAnimKnobInternal
===============
*/
void GScr_SetFlaggedAnimKnobInternal( scr_entref_t entref, qboolean bRestart )
{
	unsigned int anim;
	float rate;
	float goalTime;
	float goalWeight;
	unsigned int notifyName;
	gentity_t *ent;
	XAnimTree_s *tree;

	ent = GetEntity(entref);
	rate = 1.0f;
	goalTime = 0.2f;
	goalWeight = 1.0f;
	tree = GScr_GetEntAnimTree(ent);

	// cases fall through
	switch ( Scr_GetNumParam() )
	{
	default:
		Scr_Error("too many parameters");

	case 5:
		rate = Scr_GetFloat(4);

		if ( rate < 0 )
		{
			Scr_ParamError(4, "must set nonnegative rate");
		}

	case 4:
		goalTime = Scr_GetFloat(3);

		if ( goalTime < 0 )
		{
			Scr_ParamError(3, "must set nonnegative goal time");
		}

	case 3:
		goalWeight = Scr_GetFloat(2);

		if ( goalWeight <= 0 )
		{
			Scr_ParamError(2, "must set positive weight");
		}

	case 2:
		break;
	}

	anim = Scr_GetAnim(1, tree).index;
	notifyName = Scr_GetConstString(0);

	if ( !XAnimHasTime(XAnimGetAnims(tree), anim) )
	{
		Scr_ParamError(1, "blended nonsynchronized animation has no concept of time");
	}

	if ( g_dumpAnimsCommands->current.integer == ent->s.number )
	{
		DumpAnimCommand(bRestart ? "SetFlaggedAnimKnobRestart" : "SetFlaggedAnimKnob", tree, anim, -1, goalWeight, goalTime, rate);
	}

	XAnimSetCompleteGoalWeightKnob(tree, anim, goalWeight, goalTime, rate, notifyName, bRestart);
	G_UpdateAnim(ent);
}

/*
===============
GScr_SetFlaggedAnimKnob
===============
*/
void GScr_SetFlaggedAnimKnob( scr_entref_t entref )
{
	GScr_SetFlaggedAnimKnobInternal(entref, qfalse);
}

/*
===============
GScr_SetFlaggedAnimKnobRestart
===============
*/
void GScr_SetFlaggedAnimKnobRestart( scr_entref_t entref )
{
	GScr_SetFlaggedAnimKnobInternal(entref, qtrue);
}

/*
===============
GScr_SetFlaggedAnimKnobAllInternal
===============
*/
void GScr_SetFlaggedAnimKnobAllInternal( scr_entref_t entref, qboolean bRestart, const char *usage )
{
	scr_anim_t anim;
	scr_anim_t root;
	float rate;
	float goalTime;
	float goalWeight;
	unsigned int notifyName;
	gentity_t *ent;
	XAnimTree_s *tree;
	int error;

	ent = GetEntity(entref);
	rate = 1.0f;
	goalTime = 0.2f;
	goalWeight = 1.0f;
	tree = GScr_GetEntAnimTree(ent);

	// cases fall through
	switch ( Scr_GetNumParam() )
	{
	default:
		Scr_Error(usage);

	case 6:
		rate = Scr_GetFloat(5);

		if ( rate < 0 )
		{
			Scr_ParamError(5, "must set nonnegative rate");
		}

	case 5:
		goalTime = Scr_GetFloat(4);

		if ( goalTime < 0 )
		{
			Scr_ParamError(4, "must set nonnegative goal time");
		}

	case 4:
		goalWeight = Scr_GetFloat(3);

		if ( goalWeight <= 0 )
		{
			Scr_ParamError(3, "must set positive weight");
		}

	case 3:
		break;
	}

	root = Scr_GetAnim(2, tree);
	anim = Scr_GetAnim(1, tree);
	notifyName = Scr_GetConstString(0);

	if ( !XAnimHasTime(XAnimGetAnims(tree), anim.index) )
	{
		Scr_ParamError(1, "blended nonsynchronized animation has no concept of time");
	}

	if ( root.tree != anim.tree )
	{
		Scr_Error("root anim is not in the same anim tree");
	}

	if ( root.index == anim.index )
	{
		Scr_Error("root anim is not an ancestor of the anim");
	}

	if ( g_dumpAnimsCommands->current.integer == ent->s.number )
	{
		DumpAnimCommand(bRestart ? "SetFlaggedAnimKnobAllRestart" : "SetFlaggedAnimKnobAll", tree, anim.index, root.index, goalWeight, goalTime, rate);
	}

	error = XAnimSetCompleteGoalWeightKnobAll(tree, anim.index, root.index, goalWeight, goalTime, rate, notifyName, bRestart);

	if ( !error )
	{
		G_UpdateAnim(ent);
		return;
	}

	if ( error == 1 )
	{
		Scr_Error("root anim is not an ancestor of the anim");
	}

	Scr_Error("cannot flag anim since it has 0 effective goal weight");
}

/*
===============
GScr_SetFlaggedAnimKnobAll
===============
*/
void GScr_SetFlaggedAnimKnobAll( scr_entref_t entref )
{
	GScr_SetFlaggedAnimKnobAllInternal(entref, qfalse, "illegal call to SetFlaggedAnimKnobAll()\n");
}

/*
===============
GScr_SetFlaggedAnimKnobAllRestart
===============
*/
void GScr_SetFlaggedAnimKnobAllRestart( scr_entref_t entref )
{
	GScr_SetFlaggedAnimKnobAllInternal(entref, qtrue, "illegal call to SetFlaggedAnimKnobAllRestart()\n");
}

/*
===============
GScr_SetFlaggedAnimInternal
===============
*/
void GScr_SetFlaggedAnimInternal( scr_entref_t entref, qboolean bRestart )
{
	unsigned int anim;
	float rate;
	float goalTime;
	float goalWeight;
	unsigned int notifyName;
	gentity_t *ent;
	XAnimTree_s *tree;

	ent = GetEntity(entref);
	rate = 1.0f;
	goalTime = 0.2f;
	goalWeight = 1.0f;
	tree = GScr_GetEntAnimTree(ent);

	// cases fall through
	switch ( Scr_GetNumParam() )
	{
	default:
		Scr_Error("incorrect number of parameters");

	case 5:
		rate = Scr_GetFloat(4);

		if ( rate < 0 )
		{
			Scr_ParamError(4, "must set nonnegative rate");
		}

	case 4:
		goalTime = Scr_GetFloat(3);

		if ( goalTime < 0 )
		{
			Scr_ParamError(3, "must set nonnegative goal time");
		}

	case 3:
		goalWeight = Scr_GetFloat(2);

		if ( goalWeight <= 0 )
		{
			Scr_ParamError(2, "must set positive weight");
		}

	case 2:
		break;
	}

	anim = Scr_GetAnim(1, tree).index;
	notifyName = Scr_GetConstString(0);

	if ( !XAnimHasTime(XAnimGetAnims(tree), anim) )
	{
		Scr_ParamError(1, "blended nonsynchronized animation has no concept of time");
	}

	if ( g_dumpAnimsCommands->current.integer == ent->s.number )
	{
		DumpAnimCommand(bRestart ? "SetFlaggedAnimRestart" : "SetFlaggedAnim", tree, anim, -1, goalWeight, goalTime, rate);
	}

	XAnimSetCompleteGoalWeight(tree, anim, goalWeight, goalTime, rate, notifyName, 0, bRestart);
	G_UpdateAnim(ent);
}

/*
===============
GScr_SetFlaggedAnim
===============
*/
void GScr_SetFlaggedAnim( scr_entref_t entref )
{
	GScr_SetFlaggedAnimInternal(entref, qfalse);
}

/*
===============
GScr_SetFlaggedAnimRestart
===============
*/
void GScr_SetFlaggedAnimRestart( scr_entref_t entref )
{
	GScr_SetFlaggedAnimInternal(entref, qtrue);
}

/*
===============
G_SetAnimTree
===============
*/
void G_SetAnimTree( gentity_t *ent, scr_animtree_t *animtree )
{
	XAnimTree_s *oldAnimTree;

	G_StopAnimScripted(ent);
	oldAnimTree = ent->pAnimTree;

	if ( animtree )
	{
		if ( oldAnimTree && XAnimGetAnims(oldAnimTree) == animtree->anims )
		{
			return;
		}

		ent->pAnimTree = Com_XAnimCreateSmallTree(animtree->anims);
	}
	else
	{
		if ( !oldAnimTree )
		{
			return;
		}

		ent->pAnimTree = NULL;
	}

	G_DObjUpdate(ent);

	if ( oldAnimTree )
	{
		XAnimFreeTree(oldAnimTree, MT_Free);
	}
}

/*
===============
GScr_UseAnimTree
===============
*/
void GScr_UseAnimTree( scr_entref_t entref )
{
	gentity_t *ent;
	scr_animtree_t animtree;

	ent = GetEntity(entref);
	animtree = Scr_GetAnimTree(0);

	if ( G_GetEntAnimTree(ent) != ent->pAnimTree )
	{
		Scr_Error(va("cannot change the animtree of classname '%s'", SL_ConvertToString(ent->classname)));
	}

	if ( XAnimGetAnimTreeSize(animtree.anims) > 32 )
	{
		Scr_ParamError(0, "Cannot dynamically use an anim tree of size greater than 32");
	}

	G_SetAnimTree(ent, &animtree);
}

/*
===============
GScr_StopUseAnimTree
===============
*/
void GScr_StopUseAnimTree( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);

	if ( G_GetEntAnimTree(ent) != ent->pAnimTree )
	{
		Scr_Error(va("cannot change the animtree of classname '%s'", SL_ConvertToString(ent->classname)));
	}

	G_SetAnimTree(ent, NULL);
}

/*
===============
GScr_DumpAnims
===============
*/
void GScr_DumpAnims( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);
	SV_DObjDisplayAnim(ent);
}

/*
===============
GScr_ShellShock
===============
*/
void GScr_ShellShock( scr_entref_t entref )
{
	gentity_t *ent;
	int id;
	int duration;
	const char *shock;
	char s[MAX_STRING_CHARS];

	ent = GetPlayerEntity(entref);

	if ( Scr_GetNumParam() != 2 )
	{
		Scr_Error("illegal call to shellshock()\n");
	}

	shock = Scr_GetString(0);

	for ( id = 1; id < MAX_SHELLSHOCKS; id++ )
	{
		SV_GetConfigstring(id + CS_SHELLSHOCKS, s, sizeof(s));

		if ( !strcasecmp(s, shock) )
		{
			duration = I_fround(Scr_GetFloat(1) * 1000.0f);

			if ( duration < 0 || duration > 60000 )
			{
				Scr_ParamError(1, va("duration %g should be >= 0 and <= 60", duration * 0.001f));
			}

			ent->client->ps.shellshockIndex = id;
			ent->client->ps.shellshockTime = level.time;
			ent->client->ps.shellshockDuration = duration;
			return;
		}
	}

	Scr_Error(va("shellshock '%s' was not precached\n", shock));
}

/*
===============
GScr_StopShellShock
===============
*/
void GScr_StopShellShock( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetPlayerEntity(entref);

	if ( Scr_GetNumParam() )
	{
		Scr_Error("Incorrect number of parameters\n");
	}

	ent->client->ps.shellshockIndex = 0;
	ent->client->ps.shellshockTime = 0;
	ent->client->ps.shellshockDuration = 0;
}

/*
===============
GScr_ViewKick
===============
*/
void GScr_ViewKick( scr_entref_t entref )
{
	gentity_t *ent;
	vec3_t origin;

	ent = GetPlayerEntity(entref);

	if ( Scr_GetNumParam() != 2 )
	{
		Scr_Error("Incorrect number of parameters\n");
	}

	ent->client->damage_blood = (Scr_GetInt(0) * ent->maxHealth + 50) / 100;

	if ( ent->client->damage_blood < 0 )
	{
		Scr_Error(va("viewkick: damage %g < 0\n", Scr_GetFloat(0)));
	}

	Scr_GetVector(1, origin);
	VectorSubtract(ent->client->ps.origin, origin, ent->client->damage_from);
}

/*
===============
GScr_GetEntnum
===============
*/
void GScr_GetEntnum( scr_entref_t entref )
{
	Scr_AddInt(entref.entnum);
}

/*
===============
GScr_LockLightVis
===============
*/
void GScr_LockLightVis( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);
	ent->s.eFlags |= 0x400;
}

/*
===============
GScr_UnlockLightVis
===============
*/
void GScr_UnlockLightVis( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);
	ent->s.eFlags &= ~0x400;
}

/*
===============
GScr_Launch
===============
*/
void GScr_Launch( scr_entref_t entref )
{
	gentity_t *ent;
	vec3_t velocity;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("Incorrect number of parameters\n");
	}

	ent = GetEntity(entref);
	Scr_GetVector(0, velocity);

	if ( IS_NAN(velocity[0]) || IS_NAN(velocity[1]) || IS_NAN(velocity[2]) )
	{
		Scr_Error(va("invalid velocity parameter in launch command: %f %f %f", velocity[0], velocity[1], velocity[2]));
	}

	ent->s.pos.trType = TR_GRAVITY;
	ent->s.pos.trTime = level.time;
	VectorCopy(velocity, ent->s.pos.trDelta);
	ent->physicsObject = 1;
	ent->r.contents = 0;
	SV_LinkEntity(ent);
}

/*
===============
GScr_SetSoundBlend
===============
*/
void GScr_SetSoundBlend( scr_entref_t entref )
{
	const char *soundName;
	gentity_t *ent;
	SoundAlias index1;
	SoundAlias index2;
	float lerp;

	ent = GetEntity(entref);

	if ( ent->s.eType != ET_SOUND_BLEND )
	{
		Scr_Error("Entity is not a sound_blend\n");
	}

	soundName = Scr_GetString(0);
	index1 = G_SoundAliasIndexPermanent(soundName);
	soundName = Scr_GetString(1);
	index2 = G_SoundAliasIndexPermanent(soundName);
	lerp = Scr_GetFloat(2);

	if ( lerp < 0 || lerp > 1 )
	{
		Scr_Error("Lerp must be between 0.0f and 1.0f\n");
	}

	G_SetSoundBlend(ent, index1, index2, lerp);
}

/*
===============
GScr_LocalToWorldCoords
===============
*/
void GScr_LocalToWorldCoords( scr_entref_t entref )
{
	gentity_t *ent;
	vec3_t vLocal;
	vec3_t vWorld;
	vec3_t axis[3];

	ent = GetEntity(entref);
	Scr_GetVector(0, vLocal);

	AnglesToAxis(ent->r.currentAngles, axis);
	MatrixTransformVector(vLocal, axis, vWorld);
	VectorAdd(vWorld, ent->r.currentOrigin, vWorld);

	Scr_AddVector(vWorld);
}

/*
===============
GScr_GetEntityNumber
===============
*/
void GScr_GetEntityNumber( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);
	Scr_AddInt(ent->s.number);
}

/*
===============
GScr_EnableGrenadeTouchDamage
===============
*/
void GScr_EnableGrenadeTouchDamage( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);

	if ( ent->classname != scr_const.trigger_damage )
	{
		Scr_Error("Currently on supported on damage triggers");
	}

	ent->flags |= FL_GRENADE_TOUCH_DAMAGE;
}

/*
===============
GScr_DisableGrenadeTouchDamage
===============
*/
void GScr_DisableGrenadeTouchDamage( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);

	if ( ent->classname != scr_const.trigger_damage )
	{
		Scr_Error("Currently on supported on damage triggers");
	}

	ent->flags &= ~FL_GRENADE_TOUCH_DAMAGE;
}

/*
===============
GScr_EnableGrenadeBounce
===============
*/
void GScr_EnableGrenadeBounce( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);
	ent->flags &= ~FL_NO_GRENADE_BOUNCE;
}

/*
===============
GScr_DisableGrenadeBounce
===============
*/
void GScr_DisableGrenadeBounce( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);
	ent->flags |= FL_NO_GRENADE_BOUNCE;
}

/*
===============
GScr_EnableAimAssist
===============
*/
void GScr_EnableAimAssist( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);

	if ( !ent->r.bmodel )
	{
		Scr_Error("Currently only supported on entities with brush models");
	}

	ent->s.eFlags |= EF_AIMASSIST;
}

/*
===============
GScr_DisableAimAssist
===============
*/
void GScr_DisableAimAssist( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);

	if ( !ent->r.bmodel )
	{
		Scr_Error("Currently only supported on entities with brush models");
	}

	ent->s.eFlags &= ~EF_AIMASSIST;
}

/*
===============
GScr_MakeFakeAI
===============
*/
void GScr_MakeFakeAI( scr_entref_t entref )
{
	gentity_t *ent;

	ent = GetEntity(entref);

	if ( ent->s.eType != ET_SCRIPTMOVER || !( ent->flags & FL_SUPPORTS_ANIMSCRIPTED ) )
	{
		Scr_Error("makeFakeAI must be applied to a script_model");
	}

	ent->r.svFlags &= ~6;
	VectorCopy(actorMins, ent->r.mins);
	VectorCopy(actorMaxs, ent->r.maxs);
	ent->r.contents |= CONTENTS_FAKE_ACTOR;
	SV_LinkEntity(ent);
}

/*
===============
GScr_SetLookatText
===============
*/
void GScr_SetLookatText( scr_entref_t entref )
{
	unsigned int string0;
	unsigned int string1;
	gentity_t *ent;

	ent = GetEntity(entref);
	string0 = Scr_GetConstString(0);
	Scr_SetString(&ent->lookAtText0, string0);

	if ( Scr_GetNumParam() > 0 )
	{
		string1 = Scr_GetConstIString(1);
		Scr_SetString(&ent->lookAtText1, string1);
	}
}

/*
===============
GScr_SetRightArc
===============
*/
void GScr_SetRightArc( scr_entref_t entref )
{
	gentity_t *ent;
	TurretInfo *pTurretInfo;

	ent = GetEntity(entref);
	pTurretInfo = ent->pTurretInfo;

	if ( !pTurretInfo )
	{
		Scr_Error("entity is not a turret");
	}

	pTurretInfo->arcmin[1] = -Scr_GetFloat(0);

	if ( pTurretInfo->arcmin[1] > 0 )
	{
		pTurretInfo->arcmin[1] = 0;
	}
}

/*
===============
GScr_SetLeftArc
===============
*/
void GScr_SetLeftArc( scr_entref_t entref )
{
	gentity_t *ent;
	TurretInfo *pTurretInfo;

	ent = GetEntity(entref);
	pTurretInfo = ent->pTurretInfo;

	if ( !pTurretInfo )
	{
		Scr_Error("entity is not a turret");
	}

	pTurretInfo->arcmax[1] = Scr_GetFloat(0);

	if ( pTurretInfo->arcmax[1] < 0 )
	{
		pTurretInfo->arcmax[1] = 0;
	}
}

/*
===============
GScr_SetTopArc
===============
*/
void GScr_SetTopArc( scr_entref_t entref )
{
	gentity_t *ent;
	TurretInfo *pTurretInfo;

	ent = GetEntity(entref);
	pTurretInfo = ent->pTurretInfo;

	if ( !pTurretInfo )
	{
		Scr_Error("entity is not a turret");
	}

	pTurretInfo->arcmin[0] = -Scr_GetFloat(0);

	if ( pTurretInfo->arcmin[0] > 0 )
	{
		pTurretInfo->arcmin[0] = 0;
	}
}

/*
===============
GScr_SetBottomArc
===============
*/
void GScr_SetBottomArc( scr_entref_t entref )
{
	gentity_t *ent;
	TurretInfo *pTurretInfo;

	ent = GetEntity(entref);
	pTurretInfo = ent->pTurretInfo;

	if ( !pTurretInfo )
	{
		Scr_Error("entity is not a turret");
	}

	pTurretInfo->arcmax[0] = Scr_GetFloat(0);

	if ( pTurretInfo->arcmax[0] < 0 )
	{
		pTurretInfo->arcmax[0] = 0;
	}
}

/*
===============
GScr_SetDefaultDropPitch
===============
*/
void GScr_SetDefaultDropPitch( scr_entref_t entref )
{
	gentity_t *ent;
	float pitch;

	if ( Scr_GetNumParam() != 1 )
	{
		Scr_Error("illegal call to setdefaultdroppitch()\n");
		return;
	}

	ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error("entity is not a turret");
		return;
	}

	pitch = Scr_GetFloat(0);
	turret_SetDefaultDropPitch(ent, pitch);
}

/*
===============
GScr_RestoreDefaultDropPitch
===============
*/
void GScr_RestoreDefaultDropPitch( scr_entref_t entref )
{
	gentity_t *ent;

	if ( Scr_GetNumParam() )
	{
		Scr_Error("illegal call to restoredefaultdroppitch()\n");
		return;
	}

	ent = GetEntity(entref);

	if ( !ent->pTurretInfo )
	{
		Scr_Error("entity is not a turret");
		return;
	}

	turret_RestoreDefaultDropPitch(ent);
}

/*
===============
GScr_SetSpawnerTeam
===============
*/
void GScr_SetSpawnerTeam( scr_entref_t entref )
{
	gentity_t *pSelf;
	const char *pszTeam;

	pSelf = GetEntity(entref);

	if ( pSelf->s.eType != ET_ACTOR_SPAWNER )
	{
		Scr_Error("setspawnerteam can only be applied to AI spawners");
	}

	pszTeam = Scr_GetString(0);

	if ( !strcasecmp(pszTeam, "axis") )
	{
		pSelf->spawner.team = TEAM_AXIS;
	}
	else if ( !strcasecmp(pszTeam, "allies") )
	{
		pSelf->spawner.team = TEAM_ALLIES;
	}
	else if ( !strcasecmp(pszTeam, "neutral") )
	{
		pSelf->spawner.team = TEAM_NEUTRAL;
	}
	else
	{
		Scr_ParamError(0, va("unknown team '%s', should be axis, allies, or neutral", pszTeam));
	}
}

/*
===============
GScr_PrecacheMenu
===============
*/
void GScr_PrecacheMenu()
{
	int iConfigNum;
	const char *pszNewMenu;
	char szConfigString[MAX_STRING_CHARS];

	if ( !level.initializing )
	{
		Scr_Error("precacheMenu must be called before any wait statements in the level script\n");
	}

	pszNewMenu = Scr_GetString(0);

	for ( iConfigNum = 0; iConfigNum < MAX_SCRIPT_MENUS; iConfigNum++ )
	{
		SV_GetConfigstring(iConfigNum + CS_SCRIPT_MENUS, szConfigString, sizeof(szConfigString));

		if ( !I_stricmp(szConfigString, pszNewMenu) )
		{
			Com_DPrintf("Script tried to precache the menu '%s' more than once\n", pszNewMenu);
			return;
		}
	}

	for ( iConfigNum = 0; iConfigNum < MAX_SCRIPT_MENUS; iConfigNum++ )
	{
		SV_GetConfigstring(iConfigNum + CS_SCRIPT_MENUS, szConfigString, sizeof(szConfigString));

		if ( !szConfigString[0] )
		{
			break;
		}
	}

	if ( iConfigNum == MAX_SCRIPT_MENUS )
	{
		Scr_Error(va("Too many menus precached. Max allowed menus is %i", MAX_SCRIPT_MENUS));
	}

	SV_SetConfigstring(iConfigNum + CS_SCRIPT_MENUS, pszNewMenu);
}

/*
===============
GScr_GetScriptMenuIndex
===============
*/
int GScr_GetScriptMenuIndex( const char *pszMenu )
{
	int iConfigNum;
	char szConfigString[MAX_STRING_CHARS];

	for ( iConfigNum = 0; iConfigNum < MAX_SCRIPT_MENUS; iConfigNum++ )
	{
		SV_GetConfigstring(iConfigNum + CS_SCRIPT_MENUS, szConfigString, sizeof(szConfigString));

		if ( !I_stricmp(szConfigString, pszMenu) )
		{
			return iConfigNum;
		}
	}

	Scr_Error(va("Menu '%s' was not precached\n", pszMenu));
	return 0;
}

/*
===============
GScr_SetDebugOrigin
===============
*/
void GScr_SetDebugOrigin()
{
	vec3_t origin;

	Scr_GetVector(0, origin);
	CG_SetDebugOrigin(origin);
}

/*
===============
GScr_SetDebugAngles
===============
*/
void GScr_SetDebugAngles()
{
	vec3_t angles;

	Scr_GetVector(0, angles);
	CG_SetDebugAngles(angles);
}

/*
===============
Scr_PlayRumbleOnPos
===============
*/
void Scr_PlayRumbleOnPos()
{
}

/*
===============
Scr_PlayLoopRumbleOnPos
===============
*/
void Scr_PlayLoopRumbleOnPos()
{
}

/*
===============
Scr_StopAllRumbles
===============
*/
void Scr_StopAllRumbles()
{
}

/*
===============
ScrCmd_GiveAchievement
===============
*/
void ScrCmd_GiveAchievement()
{
}

BuiltinFunctionDef functions[] =
{
	{ "print", print, qtrue, },
	{ "println", println, qtrue, },
	{ "iprintln", iprintln, qfalse, },
	{ "iprintlnbold", iprintlnbold, qfalse, },
	{ "print3d", GScr_print3d, qtrue, },
	{ "line", GScr_line, qtrue, },
	{ "getent", Scr_GetEnt, qfalse, },
	{ "getentarray", Scr_GetEntArray, qfalse, },
	{ "getnode", Scr_GetNode, qfalse, },
	{ "getnodearray", Scr_GetNodeArray, qfalse, },
	{ "getallnodes", Scr_GetAllNodes, qfalse, },
	{ "getvehiclenode", GScr_GetVehicleNode, qfalse, },
	{ "getvehiclenodearray", GScr_GetVehicleNodeArray, qfalse, },
	{ "getallvehiclenodes", GScr_GetAllVehicleNodes, qfalse, },
	{ "getnumvehicles", GScr_GetNumVehicles, qfalse, },
	{ "precachevehicle", GScr_PrecacheVehicle, qfalse, },
	{ "precacheturret", GScr_PrecacheTurret, qfalse, },
	{ "spawn", GScr_Spawn, qfalse, },
	{ "spawnvehicle", GScr_SpawnVehicle, qfalse, },
	{ "spawnturret", GScr_SpawnTurret, qfalse, },
	{ "spawnstruct", Scr_AddStruct, qfalse, },
	{ "assert", assertCmd, qtrue, },
	{ "assertex", assertexCmd, qtrue, },
	{ "assertmsg", assertmsgCmd, qtrue, },
	{ "isdefined", GScr_IsDefined, qfalse, },
	{ "isstring", GScr_IsString, qfalse, },
	{ "isalive", GScr_IsAlive, qfalse, },
	{ "isplayer", GScr_IsPlayer, qfalse, },
	{ "isai", GScr_IsAI, qfalse, },
	{ "issentient", GScr_IsSentient, qfalse, },
	{ "getcvar", GScr_GetDvar, qfalse, },
	{ "getcvarint", GScr_GetDvarInt, qfalse, },
	{ "getcvarfloat", GScr_GetDvarFloat, qfalse, },
	{ "getdebugcvar", GScr_GetDebugDvar, qtrue, },
	{ "getdebugcvarint", GScr_GetDebugDvarInt, qtrue, },
	{ "getdebugcvarfloat", GScr_GetDebugDvarFloat, qtrue, },
	{ "setcvar", GScr_SetDvar, qfalse, },
	{ "setsavedcvar", GScr_SetSavedDvar, qfalse, },
	{ "gettime", GScr_GetTime, qfalse, },
	{ "getdifficulty", GScr_GetDifficulty, qfalse, },
	{ "getentbynum", Scr_GetEntByNum, qtrue, },
	{ "getaiarray", Scr_GetAIArray, qfalse, },
	{ "getspawnerarray", Scr_GetSpawnerArray, qfalse, },
	{ "getspawnerteamarray", Scr_GetSpawnerTeamArray, qfalse, },
	{ "getweaponmodel", Scr_GetWeaponModel, qfalse, },
	{ "getanimlength", GScr_GetAnimLength, qfalse, },
	{ "animhasnotetrack", GScr_AnimHasNotetrack, qfalse, },
	{ "getbrushmodelcenter", GScr_GetBrushModelCenter, qfalse, },
	{ "getkeybinding", GScr_GetKeyBinding, qfalse, },
	{ "getcommandfromkey", GScr_GetCommandFromKey, qfalse, },
	{ "objective_add", Scr_Objective_Add, qfalse, },
	{ "objective_delete", Scr_Objective_Delete, qfalse, },
	{ "objective_state", Scr_Objective_State, qfalse, },
	{ "objective_string", Scr_Objective_String, qfalse, },
	{ "objective_string_nomessage", Scr_Objective_String_NoMessage, qfalse, },
	{ "objective_icon", Scr_Objective_Icon, qfalse, },
	{ "objective_position", Scr_Objective_Position, qfalse, },
	{ "objective_additionalposition", Scr_Objective_AdditionalPosition, qfalse, },
	{ "objective_current", Scr_Objective_Current, qfalse, },
	{ "objective_additionalcurrent", Scr_Objective_AdditionalCurrent, qfalse, },
	{ "objective_ring", Scr_Objective_Ring, qfalse, },
	{ "bullettrace", Scr_BulletTrace, qfalse, },
	{ "bullettracepassed", Scr_BulletTracePassed, qfalse, },
	{ "sighttracepassed", Scr_SightTracePassed, qfalse, },
	{ "physicstrace", Scr_PhysicsTrace, qfalse, },
	{ "getstartorigin", GScr_GetStartOrigin, qfalse, },
	{ "getstartangles", GScr_GetStartAngles, qfalse, },
	{ "getcycleoriginoffset", GScr_GetCycleOriginOffset, qfalse, },
	{ "getmovedelta", GScr_GetMoveDelta, qfalse, },
	{ "getangledelta", GScr_GetAngleDelta, qfalse, },
	{ "getnorthyaw", GScr_GetNorthYaw, qfalse, },
	{ "randomint", Scr_RandomInt, qfalse, },
	{ "randomfloat", Scr_RandomFloat, qfalse, },
	{ "randomintrange", Scr_RandomIntRange, qfalse, },
	{ "randomfloatrange", Scr_RandomFloatRange, qfalse, },
	{ "sin", GScr_sin, qfalse, },
	{ "cos", GScr_cos, qfalse, },
	{ "tan", GScr_tan, qfalse, },
	{ "asin", GScr_asin, qfalse, },
	{ "acos", GScr_acos, qfalse, },
	{ "atan", GScr_atan, qfalse, },
	{ "int", GScr_CastInt, qfalse, },
	{ "distance", Scr_Distance, qfalse, },
	{ "distancesquared", Scr_DistanceSquared, qfalse, },
	{ "length", Scr_Length, qfalse, },
	{ "lengthsquared", Scr_LengthSquared, qfalse, },
	{ "closer", Scr_Closer, qfalse, },
	{ "vectordot", Scr_VectorDot, qfalse, },
	{ "vectornormalize", Scr_VectorNormalize, qfalse, },
	{ "vectortoangles", Scr_VectorToAngles, qfalse, },
	{ "anglestoup", Scr_AnglesToUp, qfalse, },
	{ "anglestoright", Scr_AnglesToRight, qfalse, },
	{ "anglestoforward", Scr_AnglesToForward, qfalse, },
	{ "issubstr", Scr_IsSubStr, qfalse, },
	{ "getsubstr", Scr_GetSubStr, qfalse, },
	{ "tolower", Scr_ToLower, qfalse, },
	{ "strtok", Scr_StrTok, qfalse, },
	{ "setblur", Scr_SetBlur, qfalse, },
	{ "musicplay", Scr_MusicPlay, qfalse, },
	{ "musicstop", Scr_MusicStop, qfalse, },
	{ "soundfade", Scr_SoundFade, qfalse, },
	{ "ambientplay", Scr_AmbientPlay, qfalse, },
	{ "ambientstop", Scr_AmbientStop, qfalse, },
	{ "precachemodel", Scr_PrecacheModel, qfalse, },
	{ "precacheshellshock", Scr_PrecacheShellShock, qfalse, },
	{ "precacheitem", Scr_PrecacheItem, qfalse, },
	{ "precacheshader", Scr_PrecacheMaterial, qfalse, },
	{ "precachestring", Scr_PrecacheString, qfalse, },
	{ "precachemenu", GScr_PrecacheMenu, qfalse, },
	{ "precacherumble", Scr_PrecacheRumble, qfalse, },
	{ "savegame", Scr_SaveGame, qfalse, },
	{ "issavesuccessful", Scr_IsSaveSuccessful, qfalse, },
	{ "issaverecentlyloaded", Scr_IsRecentlyLoaded, qfalse, },
	{ "savegamenocommit", Scr_SaveGameNoCommit, qfalse, },
	{ "commitsave", Scr_CommitSave, qfalse, },
	{ "loadfx", Scr_LoadFX, qfalse, },
	{ "playfx", Scr_PlayFX, qfalse, },
	{ "playfxontag", Scr_PlayFXOnTag, qfalse, },
	{ "playloopedfx", Scr_PlayLoopedFX, qfalse, },
	{ "getfxvisibility", Scr_GetFXVis, qfalse, },
	{ "setcullfog", Scr_SetLinearFog, qfalse, },
	{ "setexpfog", Scr_SetExponentialFog, qfalse, },
	{ "setculldist", Scr_SetCullDist, qfalse, },
	{ "setsunlight", Scr_SetSunLight, qfalse, },
	{ "resetsunlight", Scr_ResetSunLight, qfalse, },
	{ "radiusdamage", GScr_RadiusDamage, qfalse, },
	{ "setplayerignoreradiusdamage", GScr_SetPlayerIgnoreRadiusDamage, qfalse, },
	{ "changelevel", GScr_ChangeLevel, qfalse, },
	{ "missionsuccess", GScr_MissionSuccess, qfalse, },
	{ "missionfailed", GScr_MissionFailed, qfalse, },
	{ "setmissioncvar", GScr_SetMissionDvar, qfalse, },
	{ "cinematic", GScr_Cinematic, qfalse, },
	{ "earthquake", GScr_Earthquake, qfalse, },
	{ "drawcompassfriendlies", GScr_DrawCompassFriendlies, qfalse, },
	{ "bulletspread", Scr_BulletSpread, qfalse, },
	{ "bullettracer", Scr_BulletTracer, qfalse, },
	{ "magicbullet", Scr_MagicBullet, qfalse, },
	{ "getnumparts", GScr_GetNumParts, qfalse, },
	{ "getpartname", GScr_GetPartName, qfalse, },
	{ "weaponfiretime", GScr_WeaponFireTime, qfalse, },
	{ "weaponclipsize", GScr_WeaponClipSize, qfalse, },
	{ "weaponissemiauto", GScr_WeaponIsSemiAuto, qfalse, },
	{ "weaponisboltaction", GScr_WeaponIsBoltAction, qfalse, },
	{ "weapontype", GScr_WeaponType, qfalse, },
	{ "weaponfightdist", GScr_WeaponFightDist, qfalse, },
	{ "weaponmaxdist", GScr_WeaponMaxDist, qfalse, },
	{ "isturretactive", GScr_IsTurretActive, qfalse, },
	{ "badplace_delete", Scr_BadPlace_Delete, qfalse, },
	{ "badplace_cylinder", Scr_BadPlace_Cylinder, qfalse, },
	{ "badplace_arc", Scr_BadPlace_Arc, qfalse, },
	{ "newhudelem", GScr_NewHudElem, qfalse, },
	{ "resettimeout", Scr_ResetTimeout, qfalse, },
	{ "setturretnode", Scr_SetTurretNode, qfalse, },
	{ "unsetturretnode", Scr_UnsetTurretNode, qfalse, },
	{ "setnodepriority", Scr_SetNodePriority, qfalse, },
	{ "isnodeoccupied", Scr_IsNodeOccupied, qfalse, },
	{ "setdebugorigin", GScr_SetDebugOrigin, qtrue, },
	{ "setdebugangles", GScr_SetDebugAngles, qtrue, },
	{ "playrumbleonpos", Scr_PlayRumbleOnPos, qfalse, },
	{ "playlooprumbleonpos", Scr_PlayLoopRumbleOnPos, qfalse, },
	{ "stopallrumbles", Scr_StopAllRumbles, qfalse, },
	{ "soundexists", ScrCmd_SoundExists, qfalse, },
	{ "giveachievement", ScrCmd_GiveAchievement, qfalse, },
};

/*
===============
Scr_GetFunction
===============
*/
void (*Scr_GetFunction( const char **pName, int *type ))( )
{
	int i;
	const char *name;

	name = *pName;

	for ( i = 0; i < ARRAY_COUNT(functions); i++ )
	{
		if ( !strcmp(name, functions[i].actionString) )
		{
			*pName = functions[i].actionString;
			*type = functions[i].type;

			return functions[i].actionFunc;
		}
	}

	return NULL;
}

/*
===============
ScrCmd_PlayRumble
===============
*/
void ScrCmd_PlayRumble( scr_entref_t entref )
{
	;
}

/*
===============
ScrCmd_PlayLoopRumble
===============
*/
void ScrCmd_PlayLoopRumble( scr_entref_t entref )
{
	;
}

/*
===============
ScrCmd_StopRumble
===============
*/
void ScrCmd_StopRumble( scr_entref_t entref )
{
	;
}

static const BuiltinMethodDef methods[] =
{
	{ "animscripted", ScrCmd_animscripted, qfalse, },
	{ "stopanimscripted", ScrCmd_stopanimscripted, qfalse, },
	{ "attach", ScrCmd_attach, qfalse, },
	{ "detach", ScrCmd_detach, qfalse, },
	{ "detachall", ScrCmd_detachAll, qfalse, },
	{ "getattachsize", ScrCmd_GetAttachSize, qfalse, },
	{ "getattachmodelname", ScrCmd_GetAttachModelName, qfalse, },
	{ "getattachtagname", ScrCmd_GetAttachTagName, qfalse, },
	{ "getattachignorecollision", ScrCmd_GetAttachIgnoreCollision, qfalse, },
	{ "linkto", ScrCmd_LinkTo, qfalse, },
	{ "setstablemissile", Scr_SetStableMissile, qfalse, },
	{ "playerlinktodelta", ScrCmd_PlayerLinkToDelta, qfalse, },
	{ "playerlinktoabsolute", ScrCmd_PlayerLinkToAbsolute, qfalse, },
	{ "dontinterpolate", ScrCmd_DontInterpolate, qfalse, },
	{ "unlink", ScrCmd_Unlink, qfalse, },
	{ "enablelinkto", ScrCmd_EnableLinkTo, qfalse, },
	{ "dospawn", ScrCmd_dospawn, qfalse, },
	{ "stalingradspawn", ScrCmd_StalingradSpawn, qfalse, },
	{ "getorigin", ScrCmd_GetOrigin, qfalse, },
	{ "geteye", ScrCmd_GetEye, qfalse, },
	{ "getdebugeye", ScrCmd_GetDebugEye, qtrue, },
	{ "useby", ScrCmd_UseBy, qfalse, },
	{ "istouching", ScrCmd_IsTouching, qfalse, },
	{ "playsound", ScrCmd_PlaySound, qfalse, },
	{ "playsoundasmaster", ScrCmd_PlaySoundAsMaster, qfalse, },
	{ "playloopsound", ScrCmd_PlayLoopSound, qfalse, },
	{ "stoploopsound", ScrCmd_StopLoopSound, qfalse, },
	{ "playrumble", ScrCmd_PlayRumble, qfalse, },
	{ "playlooprumble", ScrCmd_PlayLoopRumble, qfalse, },
	{ "stoprumble", ScrCmd_StopRumble, qfalse, },
	{ "iswaitingonsound", ScrCmd_IsWaitingOnSound, qfalse, },
	{ "delete", ScrCmd_Delete, qfalse, },
	{ "setmodel", ScrCmd_SetModel, qfalse, },
	{ "setshadowhint", ScrCmd_SetShadowHint, qfalse, },
	{ "getnormalhealth", ScrCmd_GetNormalHealth, qfalse, },
	{ "setnormalhealth", ScrCmd_SetNormalHealth, qfalse, },
	{ "dodamage", ScrCmd_DoDamage, qfalse, },
	{ "show", ScrCmd_Show, qfalse, },
	{ "hide", ScrCmd_Hide, qfalse, },
	{ "setcontents", ScrCmd_SetContents, qfalse, },
	{ "disconnectpaths", GScr_DisconnectPaths, qfalse, },
	{ "connectpaths", GScr_ConnectPaths, qfalse, },
	{ "startfiring", GScr_StartFiring, qfalse, },
	{ "stopfiring", GScr_StopFiring, qfalse, },
	{ "shootturret", GScr_ShootTurret, qfalse, },
	{ "setmode", GScr_SetMode, qfalse, },
	{ "getturretowner", GScr_GetTurretOwner, qfalse, },
	{ "settargetentity", GScr_SetTargetEntity, qfalse, },
	{ "setplayerspread", GScr_SetPlayerSpread, qfalse, },
	{ "setaispread", GScr_SetAiSpread, qfalse, },
	{ "setconvergencetime", GScr_SetConvergenceTime, qfalse, },
	{ "setsuppressiontime", GScr_SetSuppressionTime, qfalse, },
	{ "cleartargetentity", GScr_ClearTargetEntity, qfalse, },
	{ "setturretteam", GScr_SetTurretTeam, qfalse, },
	{ "maketurretusable", GScr_MakeTurretUsable, qfalse, },
	{ "maketurretunusable", GScr_MakeTurretUnusable, qfalse, },
	{ "setturretaccuracy", GScr_SetTurretAccuracy, qfalse, },
	{ "setturretignoregoals", GScr_SetTurretIgnoreGoals, qfalse, },
	{ "getturrettarget", GScr_GetTurretTarget, qfalse, },
	{ "setcursorhint", GScr_SetCursorHint, qfalse, },
	{ "sethintstring", GScr_SetHintString, qfalse, },
	{ "clearanim", GScr_ClearAnim, qfalse, },
	{ "setanimknob", GScr_SetAnimKnob, qfalse, },
	{ "setanimknobrestart", GScr_SetAnimKnobRestart, qfalse, },
	{ "setanimknoball", GScr_SetAnimKnobAll, qfalse, },
	{ "setanimknoballrestart", GScr_SetAnimKnobAllRestart, qfalse, },
	{ "setanim", GScr_SetAnim, qfalse, },
	{ "setanimrestart", GScr_SetAnimRestart, qfalse, },
	{ "getanimtime", GScr_GetAnimTime, qfalse, },
	{ "setflaggedanimknob", GScr_SetFlaggedAnimKnob, qfalse, },
	{ "setflaggedanimknobrestart", GScr_SetFlaggedAnimKnobRestart, qfalse, },
	{ "setflaggedanimknoball", GScr_SetFlaggedAnimKnobAll, qfalse, },
	{ "setflaggedanimknoballrestart", GScr_SetFlaggedAnimKnobAllRestart, qfalse, },
	{ "setflaggedanim", GScr_SetFlaggedAnim, qfalse, },
	{ "setflaggedanimrestart", GScr_SetFlaggedAnimRestart, qfalse, },
	{ "useanimtree", GScr_UseAnimTree, qfalse, },
	{ "stopuseanimtree", GScr_StopUseAnimTree, qfalse, },
	{ "dumpanims", GScr_DumpAnims, qfalse, },
	{ "getstance", ScrCmd_GetStance, qfalse, },
	{ "getammocount", GScr_GetAmmoCount, qfalse, },
	{ "magicgrenade", ScrCmd_MagicGrenade, qfalse, },
	{ "magicgrenademanual", ScrCmd_MagicGrenadeManual, qfalse, },
	{ "isfiringturret", GScr_IsFiringTurret, qfalse, },
	{ "setfriendlychain", GScr_SetFriendlyChain, qfalse, },
	{ "gettagorigin", GScr_GetTagOrigin, qfalse, },
	{ "gettagangles", GScr_GetTagAngles, qfalse, },
	{ "shellshock", GScr_ShellShock, qfalse, },
	{ "stopshellshock", GScr_StopShellShock, qfalse, },
	{ "viewkick", GScr_ViewKick, qfalse, },
	{ "getentnum", GScr_GetEntnum, qtrue, },
	{ "locklightvis", GScr_LockLightVis, qfalse, },
	{ "unlocklightvis", GScr_UnlockLightVis, qfalse, },
	{ "launch", GScr_Launch, qfalse, },
	{ "setsoundblend", GScr_SetSoundBlend, qfalse, },
	{ "localtoworldcoords", GScr_LocalToWorldCoords, qfalse, },
	{ "getentitynumber", GScr_GetEntityNumber, qfalse, },
	{ "enablegrenadetouchdamage", GScr_EnableGrenadeTouchDamage, qfalse, },
	{ "disablegrenadetouchdamage", GScr_DisableGrenadeTouchDamage, qfalse, },
	{ "enablegrenadebounce", GScr_EnableGrenadeBounce, qfalse, },
	{ "disablegrenadebounce", GScr_DisableGrenadeBounce, qfalse, },
	{ "enableaimassist", GScr_EnableAimAssist, qfalse, },
	{ "disableaimassist", GScr_DisableAimAssist, qfalse, },
	{ "makefakeai", GScr_MakeFakeAI, qfalse, },
	{ "setlookattext", GScr_SetLookatText, qfalse, },
	{ "setspawnerteam", GScr_SetSpawnerTeam, qfalse, },
	{ "setrightarc", GScr_SetRightArc, qfalse, },
	{ "setleftarc", GScr_SetLeftArc, qfalse, },
	{ "settoparc", GScr_SetTopArc, qfalse, },
	{ "setbottomarc", GScr_SetBottomArc, qfalse, },
	{ "setdefaultdroppitch", GScr_SetDefaultDropPitch, qfalse, },
	{ "restoredefaultdroppitch", GScr_RestoreDefaultDropPitch, qfalse, },
};

/*
===============
BuiltIn_GetMethod
===============
*/
void (*BuiltIn_GetMethod( const char **pName, int *type ))( scr_entref_t )
{
	int i;
	const char *name;

	name = *pName;

	for ( i = 0; i < ARRAY_COUNT(methods); i++ )
	{
		if ( !strcmp(name, methods[i].actionString) )
		{
			*pName = methods[i].actionString;
			*type = methods[i].type;

			return methods[i].actionFunc;
		}
	}

	return NULL;
}

/*
===============
Scr_GetMethod
===============
*/
void (*Scr_GetMethod( const char **pName, int *type ))( scr_entref_t )
{
	void (*meth)(scr_entref_t);

	*type = BUILTIN_ANY;

	meth = Actor_GetMethod(pName);
	if ( meth )
		return meth;

	meth = Sentient_GetMethod(pName);
	if ( meth )
		return meth;

	meth = Player_GetMethod(pName);
	if ( meth )
		return meth;

	meth = ScriptEnt_GetMethod(pName);
	if ( meth )
		return meth;

	meth = ScriptVehicle_GetMethod(pName);
	if ( meth )
		return meth;

	meth = HudElem_GetMethod(pName);
	if ( meth )
		return meth;

	return BuiltIn_GetMethod(pName, type);
}

/*
===============
Scr_SetOrigin
===============
*/
void Scr_SetOrigin( gentity_t *ent, int offset )
{
	vec3_t org;

	if ( ent->actor )
	{
		Scr_Error("cannot directly set the origin on AI.  Use the teleport command instead.\n");
	}

	Scr_GetVector(0, org);
	G_SetOrigin(ent, org);

	if ( ent->sentient )
	{
		Sentient_InvalidateNearestNode(ent->sentient);
	}

	if ( ent->r.linked )
	{
		SV_LinkEntity(ent);
	}
}

/*
===============
Scr_SetAngles
===============
*/
void Scr_SetAngles( gentity_t *ent, int offset )
{
	vec3_t angles;

	if ( ent->actor )
	{
		Scr_Error("cannot directly set the angles on AI.  Use the teleport command instead.\n");
	}

	Scr_GetVector(0, angles);
	G_SetAngle(ent, angles);
}

/*
===============
Scr_SetHealth
===============
*/
void Scr_SetHealth( gentity_t *ent, int offset )
{
	int health;

	health = Scr_GetInt(0);

	if ( health <= 0 )
	{
		Scr_Error(va("self.health must be greater than 0 (tried to set %i on ent %i, name %s)", health, ent->s.number,
		             ent->targetname ? SL_ConvertToString(ent->targetname) : "<not set>"));
	}

	if ( ent->health > 0 || !ent->maxHealth )
	{
		ent->maxHealth = health;
		ent->health = health;
	}
	else
	{
		Com_DPrintf("^2Cannot set health on dead entities (health %i, max %i, ent %i, name %s)\n", ent->health, ent->maxHealth, ent->s.number,
		            ent->targetname ? SL_ConvertToString(ent->targetname) : "<not set>");
	}
}
