#include "../qcommon/qcommon.h"
#include "com_memory.h"
#include "dvar.h"
#include "q_shared.h"
#include "assertive.h"

#ifdef NDEBUG
#define NO_TRANSLATE "\x15"
#define TOOL_STATIC
#else
#define NO_TRANSLATE
#define TOOL_STATIC static
#pragma intrinsic(strlen)
#define Sys_EnterCriticalSection(index)
#define Sys_LeaveCriticalSection(index)
#define snprintf _snprintf
#define strcasecmp stricmp
#ifdef COD2MAP
#define Z_Malloc Z_MallocInternal
#define Z_Free Z_FreeInternal
#else
#define I_strlen strlen
#endif
#endif

#ifdef NDEBUG
dvar_t *sortedDvars;
static dvar_t *dvar_cheats;
int dvar_modifiedFlags;
static dvar_t dvarPool[MAX_DVARS];
int dvarCount;

static const char *s_dvarOffString = "off";
static const char *s_dvarOnString = "on";

static dvar_t *dvarHashTable[FILE_HASH_SIZE];
static float dvarVectorPool[12];
int marker_dvar;
static unsigned int dvarVectorIndex;
static bool isDvarSystemActive;
static bool isLoadingAutoExecGlobalFlag;

static const char dvarDigitStrings[10][2] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" };
#else
dvar_t *sortedDvars;
int dvar_modifiedFlags;
int dvarCount;
int marker_dvar;
dvar_t *dvar_cheats;
dvar_t dvarPool[MAX_DVARS];

#ifndef COD2RADIANT
static const char dvarDigitStrings[10][2] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" };
#endif

static const char *s_dvarOffString = "off";
static const char *s_dvarOnString = "on";

static dvar_t *dvarHashTable[FILE_HASH_SIZE];
static float dvarVectorPool[12];
static int dvarVectorIndex;
static bool isDvarSystemActive;
static bool isLoadingAutoExecGlobalFlag;
#ifdef COD2RADIANT
static const char dvarDigitStrings[10][2] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" };
#endif
#endif

void Dvar_AddFlags(dvar_t *dvar, int flags);

void Dvar_SetInAutoExec(bool inAutoExec)
{
	isLoadingAutoExecGlobalFlag = inAutoExec;
}

bool Dvar_IsSystemActive()
{
	return isDvarSystemActive;
}

TOOL_STATIC int generateHashValue(const char *fname)
{
	int i;
	int hash;
	int letter;

	if ( !fname )
		Com_Error(ERR_DROP, NO_TRANSLATE "null name in generateHashValue");

	hash = 0;
	i = 0;

	while ( fname[i] != '\0' )
	{
		letter = tolower(fname[i]);
		hash += letter * (i + 119);
		i++;
	}

	hash &= FILE_HASH_SIZE - 1;
	return hash;
}

bool Dvar_IsValidName(const char *dvarName)
{
	int index;
	char nameChar;

	if ( !dvarName )
		return false;

	for ( index = 0; dvarName[index]; ++index )
	{
		nameChar = dvarName[index];
		if ( !isalnum(nameChar) && nameChar != '_' )
			return false;
	}

	return true;
}

static float *Dvar_AllocVector(int components)
{
	float *vector;

#line 107
	assertMsg((components > 0), "(components) = %i", components);
	assertMsg((components < (sizeof(dvarVectorPool) / (sizeof(dvarVectorPool[0]) * (sizeof(dvarVectorPool) != 4 || sizeof(dvarVectorPool[0]) <= 4)))), "(components) = %i", components);
	if ( (unsigned int)(dvarVectorIndex + components) > 12 )
		dvarVectorIndex = 0;

	vector = &dvarVectorPool[dvarVectorIndex];
	dvarVectorIndex += components;
	return vector;
}

static void Dvar_AllocVectors(dvar_t *dvar)
{
	dvar->current.vector = (float *)Z_Malloc(3 * dvar->type * sizeof(float));
	dvar->latched.vector = dvar->current.vector + dvar->type;
	dvar->reset.vector = dvar->latched.vector + dvar->type;
}

static void Dvar_FreeVectors(dvar_t *dvar)
{
	Z_Free(dvar->current.vector);
}

static const char *Dvar_AllocNameString(const char *name)
{
	return CopyString(name);
}

static void Dvar_FreeNameString(const char *name)
{
	Z_Free((void *)name);
}

static const char *Dvar_CopyString(const char *string)
{
	unsigned int length;

#line 152
	assert( string );
	if ( !*string )
		return "";

	length = I_strlen(string);

	if ( !string[1] )
	{
		if ( *string >= '0' && *string <= '9' )
			return dvarDigitStrings[*string - '0'];
	}
	else if ( *string == 'o' )
	{
		if ( length == 3 && string[1] == 'f' && string[2] == 'f' && !string[3] )
			return s_dvarOffString;

		if ( length == 2 && string[1] == 'n' && !string[2] )
			return s_dvarOnString;
	}

	return CopyString(string);
}

static void Dvar_FreeInternString(const char *string)
{
	if ( !*string )
		return;

	if ( !string[1] && *string >= '0' && *string <= '9' )
		return;

	if ( string == s_dvarOffString || string == s_dvarOnString )
		return;

	Z_Free((void *)string);
}

static void Dvar_FreeCurrentString(dvar_t *dvar)
{
	if ( dvar->current.string != dvar->latched.string && dvar->current.string != dvar->reset.string )
		Dvar_FreeInternString(dvar->current.string);

	dvar->current.string = NULL;
}

static void Dvar_FreeLatchedString(dvar_t *dvar)
{
	if ( dvar->latched.string != dvar->current.string && dvar->latched.string != dvar->reset.string )
		Dvar_FreeInternString(dvar->latched.string);

	dvar->latched.string = NULL;
}

static void Dvar_FreeResetString(dvar_t *dvar)
{
	if ( dvar->reset.string != dvar->current.string && dvar->reset.string != dvar->latched.string )
		Dvar_FreeInternString(dvar->reset.string);

	dvar->reset.string = NULL;
}

static void Dvar_AssignCurrentStringValue(dvar_t *dvar, const char *string)
{
	if ( dvar->latched.string && (string == dvar->latched.string || !strcmp(string, dvar->latched.string)) )
		dvar->current.string = dvar->latched.string;
	else if ( dvar->reset.string && (string == dvar->reset.string || !strcmp(string, dvar->reset.string)) )
		dvar->current.string = dvar->reset.string;
	else
		dvar->current.string = Dvar_CopyString(string);
}

static void Dvar_AssignLatchedStringValue(dvar_t *dvar, const char *string)
{
	if ( dvar->current.string && (string == dvar->current.string || !strcmp(string, dvar->current.string)) )
		dvar->latched.string = dvar->current.string;
	else if ( dvar->reset.string && (string == dvar->reset.string || !strcmp(string, dvar->reset.string)) )
		dvar->latched.string = dvar->reset.string;
	else
		dvar->latched.string = Dvar_CopyString(string);
}

static void Dvar_AssignResetString(dvar_t *dvar, const char *string)
{
#line 236
	assert( string );
	if ( dvar->current.string && (string == dvar->current.string || !strcmp(string, dvar->current.string)) )
		dvar->reset.string = dvar->current.string;
	else if ( dvar->latched.string && (string == dvar->latched.string || !strcmp(string, dvar->latched.string)) )
		dvar->reset.string = dvar->latched.string;
	else
		dvar->reset.string = Dvar_CopyString(string);
}

const char *Dvar_EnumToString(const dvar_t *dvar)
{
#line 248
	assert( dvar );
	assert( dvar->name );
	assertMsg(dvar->type == DVAR_TYPE_ENUM, "%s", dvar->name);
	assertMsg(dvar->domain.enumeration.strings, "%s", dvar->name);
	assertMsg((dvar->current.integer >= 0 && dvar->current.integer < dvar->domain.enumeration.stringCount || dvar->current.integer == 0), "(dvar->current.integer) = %i", dvar->current.integer);
	if ( !dvar->domain.enumeration.stringCount )
		return "";

	return dvar->domain.enumeration.strings[dvar->current.integer];
}

const char *Dvar_IndexStringToEnumString(const dvar_t *dvar, const char *indexString)
{
	int enumIndex;
	int indexStringLen;
	int i;
#line 266
	assert( dvar );
	assert( dvar->name );
	assertMsg(dvar->type == DVAR_TYPE_ENUM, "%s", dvar->name);
	assertMsg(dvar->domain.enumeration.strings, "%s", dvar->name);
	assertMsg(indexString, "%s", dvar->name);
	if ( !dvar->domain.enumeration.stringCount )
		return "";
	indexStringLen = I_strlen(indexString);
	for ( i = 0; i < indexStringLen; ++i )
	{
		if ( !isdigit(indexString[i]) )
			return "";
	}
	enumIndex = atoi(indexString);

#line 283
	assertMsg((enumIndex >= 0 && enumIndex < dvar->domain.enumeration.stringCount), "(enumIndex) = %i", enumIndex);
	return dvar->domain.enumeration.strings[enumIndex];
}

static const char *Dvar_ValueToString(const dvar_t *dvar, DvarValue value)
{
	switch ( dvar->type )
	{
	case DVAR_TYPE_BOOL:
		return value.enabled ? "1" : "0";
	case DVAR_TYPE_INT:
		return va("%i", value.integer);
	case DVAR_TYPE_FLOAT:
		return va("%g", value.value);
	case DVAR_TYPE_FLOAT_2:
		return va("%g %g", value.vector[0], value.vector[1]);
	case DVAR_TYPE_FLOAT_3:
		return va("%g %g %g", value.vector[0], value.vector[1], value.vector[2]);
	case DVAR_TYPE_FLOAT_4:
		return va("%g %g %g %g", value.vector[0], value.vector[1], value.vector[2], value.vector[3]);
	case DVAR_TYPE_COLOR:
		return va("%g %g %g %g",
		          value.color[0] * (1.0f / 255.0f), value.color[1] * (1.0f / 255.0f),
		          value.color[2] * (1.0f / 255.0f), value.color[3] * (1.0f / 255.0f));

	case DVAR_TYPE_ENUM:
#line 315
		assertMsg((value.integer >= 0 && value.integer < dvar->domain.enumeration.stringCount || value.integer == 0), "(value.integer) = %i", value.integer);
		if ( !dvar->domain.enumeration.stringCount )
			return "";
		return dvar->domain.enumeration.strings[value.integer];

	case DVAR_TYPE_STRING:
		assertMsg(value.string, "%s", va("%s", dvar->name));
		return va("%s", value.string);

	default:
#line 326
		assertFail(1, "unhandled dvar type '%i'", dvar->type);
		return "";
	}
}

static bool Dvar_StringToBool(const char *string)
{
#line 334
	assert( string );
	return atoi(string) != 0;
}

static int Dvar_StringToInt(const char *string)
{
#line 341
	assert( string );
	return atoi(string);
}

TOOL_STATIC float Dvar_StringToFloat(const char *string)
{
#line 348
	assert( string );
	return (float)atof(string);
}

static float *Dvar_StringToVec2(const char *string)
{
	float *vector;

#line 357
	assert( string );
	vector = Dvar_AllocVector(2);
	Vector2Clear(vector);
	sscanf(string, "%g %g", &vector[0], &vector[1]);
	return vector;
}

static float *Dvar_StringToVec3(const char *string)
{
	float *vector;

#line 370
	assert( string );
	vector = Dvar_AllocVector(3);
	VectorClear(vector);
	sscanf(string, "%g %g %g", &vector[0], &vector[1], &vector[2]);
	return vector;
}

static float *Dvar_StringToVec4(const char *string)
{
	float *vector;

#line 383
	assert( string );
	vector = Dvar_AllocVector(4);
	Vector4Clear(vector);
	sscanf(string, "%g %g %g %g", &vector[0], &vector[1], &vector[2], &vector[3]);
	return vector;
}

static int Dvar_StringToEnum(const DvarLimits *domain, const char *string)
{
	int stringIndex;
	const char *digit;
	int len;

#line 398
	assert( domain );
	assert( string );
	for ( stringIndex = 0; stringIndex < domain->enumeration.stringCount; ++stringIndex )
	{
		if ( !strcasecmp(string, domain->enumeration.strings[stringIndex]) )
			return stringIndex;
	}

	stringIndex = 0;
	for ( digit = string; *digit; ++digit )
	{
		if ( *digit < '0' || *digit > '9' )
			return DVAR_INVALID_ENUM_INDEX;
		stringIndex = 10 * stringIndex + *digit - '0';
	}

	if ( stringIndex >= 0 && stringIndex < domain->enumeration.stringCount )
		return stringIndex;

	len = I_strlen(string);
	for ( stringIndex = 0; stringIndex < domain->enumeration.stringCount; ++stringIndex )
	{
		if ( !strnicmp(string, domain->enumeration.strings[stringIndex], len) )
			return stringIndex;
	}

	return DVAR_INVALID_ENUM_INDEX;
}

static void Dvar_StringToColor(const char *string, unsigned char *color)
{
	vec4_t colorVec;

	Vector4Clear(colorVec);
	sscanf(string, "%g %g %g %g", &colorVec[0], &colorVec[1], &colorVec[2], &colorVec[3]);

	color[0] = I_fround(I_fmax(0.0f, I_fmin(1.0f, colorVec[0])) * 255.0f);
	color[1] = I_fround(I_fmax(0.0f, I_fmin(1.0f, colorVec[1])) * 255.0f);
	color[2] = I_fround(I_fmax(0.0f, I_fmin(1.0f, colorVec[2])) * 255.0f);
	color[3] = I_fround(I_fmax(0.0f, I_fmin(1.0f, colorVec[3])) * 255.0f);
}

static DvarValue Dvar_StringToValue(unsigned char type, DvarLimits domain, const char *string)
{
	DvarValue value;

	assert( string );
	switch ( type )
	{
	case DVAR_TYPE_BOOL:
		value.enabled = Dvar_StringToBool(string);
		break;
	case DVAR_TYPE_INT:
		value.integer = Dvar_StringToInt(string);
		break;
	case DVAR_TYPE_FLOAT:
		value.value = Dvar_StringToFloat(string);
		break;
	case DVAR_TYPE_FLOAT_2:
		value.vector = Dvar_StringToVec2(string);
		break;
	case DVAR_TYPE_FLOAT_3:
		value.vector = Dvar_StringToVec3(string);
		break;
	case DVAR_TYPE_FLOAT_4:
		value.vector = Dvar_StringToVec4(string);
		break;
	case DVAR_TYPE_ENUM:
		value.integer = Dvar_StringToEnum(&domain, string);
		break;
	case DVAR_TYPE_STRING:
		value.string = string;
		break;
	case DVAR_TYPE_COLOR:
		Dvar_StringToColor(string, value.color);
		break;

	default:
#line 486
		assertFail(1, "unhandled dvar type '%i'", type);
		value.integer = 0;
		break;
	}

	return value;
}

const char *Dvar_DisplayableValue(const dvar_t *dvar)
{
#ifdef NDEBUG
	const char *value;

#endif
#line 499
	assert( dvar );
#ifdef NDEBUG
	Sys_EnterCriticalSection(4);
	value = Dvar_ValueToString(dvar, dvar->current);
	Sys_LeaveCriticalSection(4);
	return value;
#else
	return Dvar_ValueToString(dvar, dvar->current);
#endif
}

const char *Dvar_DisplayableResetValue(const dvar_t *dvar)
{
#ifdef NDEBUG
	const char *value;

#endif
#line 519
	assert( dvar );
#ifdef NDEBUG
	Sys_EnterCriticalSection(4);
	value = Dvar_ValueToString(dvar, dvar->reset);
	Sys_LeaveCriticalSection(4);
	return value;
#else
	return Dvar_ValueToString(dvar, dvar->reset);
#endif
}

const char *Dvar_DisplayableLatchedValue(const dvar_t *dvar)
{
#ifdef NDEBUG
	const char *value;

#endif
#line 539
	assert( dvar );
#ifdef NDEBUG
	Sys_EnterCriticalSection(4);
	value = Dvar_ValueToString(dvar, dvar->latched);
	Sys_LeaveCriticalSection(4);
	return value;
#else
	return Dvar_ValueToString(dvar, dvar->latched);
#endif
}

static void Dvar_ClampVectorToDomain(float *vector, int components, float min, float max)
{
	int channel;

	for ( channel = 0; channel < components; channel++ )
	{
		if ( vector[channel] < min )
			vector[channel] = min;
		else if ( vector[channel] > max )
			vector[channel] = max;
	}
}

static bool Dvar_VectorInDomain(const float *vector, int components, float min, float max)
{
	int channel;

	for ( channel = 0; channel < components; channel++ )
	{
		if ( vector[channel] < min )
			return false;
		if ( vector[channel] > max )
			return false;
	}

	return true;
}

static DvarValue Dvar_ClampValueToDomain(unsigned char type, DvarValue value, const DvarValue resetValue, const DvarLimits domain)
{
	switch ( type )
	{
	case DVAR_TYPE_BOOL:
#ifndef DEDICATED
		value.enabled = value.enabled != 0;
#endif
		break;

	case DVAR_TYPE_INT:
#line 593
		assert( domain.integer.min <= domain.integer.max );
		if ( value.integer < domain.integer.min )
			value.integer = domain.integer.min;
		else if ( value.integer > domain.integer.max )
			value.integer = domain.integer.max;
		break;
	case DVAR_TYPE_FLOAT:
		if ( value.value < domain.decimal.min )
			value.value = domain.decimal.min;
		else if ( value.value > domain.decimal.max )
			value.value = domain.decimal.max;
		break;
	case DVAR_TYPE_FLOAT_2:
		Dvar_ClampVectorToDomain(value.vector, 2, domain.decimal.min, domain.decimal.max);
		break;
	case DVAR_TYPE_FLOAT_3:
		Dvar_ClampVectorToDomain(value.vector, 3, domain.decimal.min, domain.decimal.max);
		break;
	case DVAR_TYPE_FLOAT_4:
		Dvar_ClampVectorToDomain(value.vector, 4, domain.decimal.min, domain.decimal.max);
		break;

	case DVAR_TYPE_ENUM:
		if ( value.integer < 0 || value.integer >= domain.enumeration.stringCount )
		{
			value.integer = resetValue.integer;
#line 627
			assertMsg((value.integer >= 0 && value.integer < domain.enumeration.stringCount || value.integer == 0), "(value.integer) = %i", value.integer);
		}
		break;

	case DVAR_TYPE_STRING:
	case DVAR_TYPE_COLOR:
		break;

	default:
#line 637
		assertFail(1, "unhandled dvar type '%i'", type);
		break;
	}

	return value;
}

bool Dvar_ValueInDomain(unsigned char type, DvarValue value, DvarLimits domain)
{
	switch ( type )
	{
	case DVAR_TYPE_BOOL:
#line 650
		assert( value.enabled == true || value.enabled == false );
		return true;

	case DVAR_TYPE_INT:
		assert( domain.integer.min <= domain.integer.max );
		if ( value.integer < domain.integer.min )
			return false;
		if ( value.integer > domain.integer.max )
			return false;
		return true;
	case DVAR_TYPE_FLOAT:
		if ( value.value < domain.decimal.min )
			return false;
		if ( value.value > domain.decimal.max )
			return false;
		return true;
	case DVAR_TYPE_ENUM:
		return (value.integer >= 0 && value.integer < domain.enumeration.stringCount) || value.integer == 0;
	case DVAR_TYPE_FLOAT_2:
		return Dvar_VectorInDomain(value.vector, 2, domain.decimal.min, domain.decimal.max);
	case DVAR_TYPE_FLOAT_3:
		return Dvar_VectorInDomain(value.vector, 3, domain.decimal.min, domain.decimal.max);
	case DVAR_TYPE_FLOAT_4:
		return Dvar_VectorInDomain(value.vector, 4, domain.decimal.min, domain.decimal.max);
	case DVAR_TYPE_STRING:
		return true;
	case DVAR_TYPE_COLOR:
		return true;

	default:
#line 690
		assertFail(1, "unhandled dvar type '%i'", type);
		return false;
	}
}

static void Dvar_VectorDomainToString(int components, DvarLimits domain, char *outBuffer, int outBufferLen)
{
	if ( domain.decimal.min != -FLT_MAX )
	{
		if ( domain.decimal.max != FLT_MAX )
			snprintf(outBuffer, outBufferLen, "Domain is any %iD vector with components from %g to %g", components, domain.decimal.min, domain.decimal.max);
		else
			snprintf(outBuffer, outBufferLen, "Domain is any %iD vector with components %g or bigger", components, domain.decimal.min);
	}
	else
	{
		if ( domain.decimal.max != FLT_MAX )
			snprintf(outBuffer, outBufferLen, "Domain is any %iD vector with components %g or smaller", components, domain.decimal.max);
		else
			snprintf(outBuffer, outBufferLen, "Domain is any %iD vector", components);
	}
}

static const char *Dvar_DomainToString_Internal(unsigned char type, DvarLimits domain, char *outBuffer, int outBufferLen, int *outLineCount)
{
	char *outBufferEnd;
	int charsWritten;
	int stringIndex;
#line 721
	assert( outBufferLen > 0 );
	outBufferEnd = &outBuffer[outBufferLen];
	if ( outLineCount )
		*outLineCount = 0;

	switch ( type )
	{
	case DVAR_TYPE_BOOL:
		snprintf(outBuffer, outBufferLen, "Domain is 0 or 1");
		break;
	case DVAR_TYPE_INT:
		if ( domain.integer.min != INT_MIN )
		{
			if ( domain.integer.max != INT_MAX )
				snprintf(outBuffer, outBufferLen, "Domain is any integer from %i to %i", domain.integer.min, domain.integer.max);
			else
				snprintf(outBuffer, outBufferLen, "Domain is any integer %i or bigger", domain.integer.min);
		}
		else
		{
			if ( domain.integer.max != INT_MAX )
				snprintf(outBuffer, outBufferLen, "Domain is any integer %i or smaller", domain.integer.max);
			else
				snprintf(outBuffer, outBufferLen, "Domain is any integer");
		}
		break;
	case DVAR_TYPE_FLOAT:
		if ( domain.decimal.min != -FLT_MAX )
		{
			if ( domain.decimal.max != FLT_MAX )
				snprintf(outBuffer, outBufferLen, "Domain is any number from %g to %g", domain.decimal.min, domain.decimal.max);
			else
				snprintf(outBuffer, outBufferLen, "Domain is any number %g or bigger", domain.decimal.min);
		}
		else
		{
			if ( domain.decimal.max != FLT_MAX )
				snprintf(outBuffer, outBufferLen, "Domain is any number %g or smaller", domain.decimal.max);
			else
				snprintf(outBuffer, outBufferLen, "Domain is any number");
		}
		break;
	case DVAR_TYPE_FLOAT_2:
		Dvar_VectorDomainToString(2, domain, outBuffer, outBufferLen);
		break;
	case DVAR_TYPE_FLOAT_3:
		Dvar_VectorDomainToString(3, domain, outBuffer, outBufferLen);
		break;
	case DVAR_TYPE_FLOAT_4:
		Dvar_VectorDomainToString(4, domain, outBuffer, outBufferLen);
		break;
	case DVAR_TYPE_STRING:
		snprintf(outBuffer, outBufferLen, "Domain is any text");
		break;
	case DVAR_TYPE_ENUM:
		charsWritten = snprintf(outBuffer, outBufferEnd - outBuffer, "Domain is one of the following:");
		if ( charsWritten < 0 )
			break;

		outBuffer += charsWritten;
		for ( stringIndex = 0; stringIndex < domain.enumeration.stringCount; ++stringIndex )
		{
			charsWritten = snprintf(outBuffer, outBufferEnd - outBuffer, "\n  %2i: %s", stringIndex, domain.enumeration.strings[stringIndex]);
			if ( charsWritten < 0 )
				break;

			if ( outLineCount )
				++*outLineCount;

			outBuffer += charsWritten;
		}
		break;
	case DVAR_TYPE_COLOR:
		snprintf(outBuffer, outBufferLen, "Domain is any 4-component color, in RGBA format");
		break;

	default:
#line 807
		assertFail(1, "unhandled dvar type '%i'", type);
		*outBuffer = 0;
		break;
	}

	outBufferEnd[-1] = 0;
	return outBuffer;
}

SP_STATIC const char *Dvar_DomainToString(unsigned char type, DvarLimits domain, char *outBuffer, int outBufferLen)
{
	return Dvar_DomainToString_Internal(type, domain, outBuffer, outBufferLen, NULL);
}

const char *Dvar_DomainToString_GetLines(unsigned char type, DvarLimits domain, char *outBuffer, int outBufferLen, int *outLineCount)
{

#line 825
	assert( outLineCount );
	return Dvar_DomainToString_Internal(type, domain, outBuffer, outBufferLen, outLineCount);
}

void Dvar_PrintDomain(unsigned char type, DvarLimits domain)
{
	char domainBuffer[1024];

	Com_Printf("  %s\n", Dvar_DomainToString(type, domain, domainBuffer, sizeof(domainBuffer)));
}

static bool Dvar_ValuesEqual(unsigned char type, DvarValue val0, DvarValue val1)
{
	switch ( type )
	{
	case DVAR_TYPE_BOOL:
		return val0.enabled == val1.enabled;
	case DVAR_TYPE_INT:
		return val0.integer == val1.integer;
	case DVAR_TYPE_FLOAT:
		return val0.value == val1.value;
	case DVAR_TYPE_FLOAT_2:
		return Vector2Compare(val0.vector, val1.vector);
	case DVAR_TYPE_FLOAT_3:
		return Vec3Compare(val0.vector, val1.vector);
	case DVAR_TYPE_FLOAT_4:
		return Vec4Compare(val0.vector, val1.vector);
	case DVAR_TYPE_COLOR:
		return Byte4Compare(val0.color, val1.color);
	case DVAR_TYPE_ENUM:
		return val0.integer == val1.integer;

	case DVAR_TYPE_STRING:
#line 866
		assert( val0.string );
		assert( val1.string );
		return strcmp(val0.string, val1.string) == 0;

	default:
#line 872
		assertFail(1, "unhandled dvar type '%i'", type);
		return false;
	}
}

static void Dvar_SetVariant(dvar_t *dvar, DvarValue value, DvarSetSource source);

static void Dvar_SetLatchedValue(dvar_t *dvar, DvarValue value)
{
	switch ( dvar->type )
	{
	case DVAR_TYPE_STRING:
		Dvar_FreeLatchedString(dvar);
		Dvar_AssignLatchedStringValue(dvar, value.string);
		break;
	case DVAR_TYPE_FLOAT_2:
		Vector2Copy(value.vector, dvar->latched.vector);
		break;
	case DVAR_TYPE_FLOAT_3:
		VectorCopy(value.vector, dvar->latched.vector);
		break;
	case DVAR_TYPE_FLOAT_4:
		VectorCopy4(value.vector, dvar->latched.vector);
		break;
	default:
		dvar->latched = value;
		break;
	}
}

bool Dvar_HasLatchedValue(const dvar_t *dvar)
{
	return !Dvar_ValuesEqual(dvar->type, dvar->current, dvar->latched);
}

bool Dvar_IsAtDefaultValue(const dvar_t *dvar)
{
	return Dvar_ValuesEqual(dvar->type, dvar->current, dvar->reset);
}

static void Dvar_SetVariant(dvar_t *dvar, DvarValue value, DvarSetSource source)
{
#ifdef NDEBUG
	Com_PrintMessage(PMSG_LOGFILE, va("      dvar set %s %s\n", dvar->name, Dvar_ValueToString(dvar, value)));
#endif
#line 926
	assert( dvar );
	assert( dvar->name );
	if ( !Dvar_ValueInDomain(dvar->type, value, dvar->domain) )
	{
		Com_Printf("'%s' is not a valid value for dvar '%s'\n", Dvar_ValueToString(dvar, value), dvar->name);
		Dvar_PrintDomain(dvar->type, dvar->domain);
		if ( dvar->type == DVAR_TYPE_ENUM )
		{

#line 953
			assertMsg(Dvar_ValueInDomain( dvar->type, dvar->reset, dvar->domain ), "%s", dvar->name);
			Dvar_SetVariant(dvar, dvar->reset, source);
		}
		return;
	}

	if ( source == DVAR_SOURCE_EXTERNAL || source == DVAR_SOURCE_SCRIPT )
	{
		if ( dvar->flags & DVAR_ROM )
		{
			Com_Printf("%s is read only.\n", dvar->name);
			return;
		}

		if ( dvar->flags & DVAR_INIT )
		{
			Com_Printf("%s is write protected.\n", dvar->name);
			return;
		}

		if ( source == DVAR_SOURCE_EXTERNAL && (dvar->flags & DVAR_CHEAT) && !dvar_cheats->current.enabled )
		{
			Com_Printf("%s is cheat protected.\n", dvar->name);
			return;
		}

		if ( dvar->flags & DVAR_LATCH )
		{
			Dvar_SetLatchedValue(dvar, value);
			if ( !Dvar_ValuesEqual(dvar->type, dvar->latched, dvar->current) )
				Com_Printf("%s will be changed upon restarting.\n", dvar->name);
			return;
		}
	}

	if ( Dvar_ValuesEqual(dvar->type, dvar->current, value) )
	{
		Dvar_SetLatchedValue(dvar, dvar->current);
		return;
	}

	dvar_modifiedFlags |= dvar->flags;

	switch ( dvar->type )
	{

	case DVAR_TYPE_STRING:
#line 1010
		assert( dvar->name );
		assertMsg(value.string != dvar->current.string || value.string == dvar->latched.string || value.string == dvar->reset.string, "%s", dvar->name);
		Dvar_FreeCurrentString(dvar);
		Dvar_AssignCurrentStringValue(dvar, value.string);
		Dvar_FreeLatchedString(dvar);
		dvar->latched.string = dvar->current.string;
		break;
	case DVAR_TYPE_FLOAT_2:
		Vector2Copy(value.vector, dvar->current.vector);
		Vector2Copy(value.vector, dvar->latched.vector);
		break;
	case DVAR_TYPE_FLOAT_3:
		VectorCopy(value.vector, dvar->current.vector);
		VectorCopy(value.vector, dvar->latched.vector);
		break;
	case DVAR_TYPE_FLOAT_4:
		VectorCopy4(value.vector, dvar->current.vector);
		VectorCopy4(value.vector, dvar->latched.vector);
		break;
	default:
		dvar->current = value;
		dvar->latched = value;
		break;
	}

	dvar->modified = true;
}

TOOL_STATIC dvar_t *Dvar_FindMalleableVar(const char *dvarName)
{
	dvar_t *dvar;
	int hash;

	Sys_EnterCriticalSection(4);
	hash = generateHashValue(dvarName);

	for ( dvar = dvarHashTable[hash]; dvar; dvar = dvar->hashNext )
	{
		if ( !I_stricmp(dvarName, dvar->name) )
		{
			Sys_LeaveCriticalSection(4);
			return dvar;
		}
	}

	Sys_LeaveCriticalSection(4);
	return NULL;
}

dvar_t *Dvar_FindVar(const char *dvarName)
{
	return Dvar_FindMalleableVar(dvarName);
}

void Dvar_ClearModified(dvar_t *dvar)
{
#line 1079
	assert( dvar );
	dvar->modified = false;
}

void Dvar_SetModified(dvar_t *dvar)
{
#line 1086
	assert( dvar );
	dvar->modified = true;
}

void Dvar_UpdateEnumDomain(const dvar_t *dvar, const char **stringTable)
{
	int stringCount;
	dvar_t *var;

#line 1096
	assert( dvar );
	assert( dvar->name );
	assertMsg( stringTable, "%s", dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_ENUM, "%s", va("dvar %s type %i", dvar->name, dvar->type) );
	for ( stringCount = 0; stringTable[stringCount]; stringCount++ )
		;

	var = (dvar_t *)dvar;
	assertMsg( dvar->reset.integer >= 0 && (dvar->reset.integer < stringCount || dvar->reset.integer == 0), "%s", va("name %i reset %i count %i", dvar->name, dvar->reset.integer, stringCount) );
	var->domain.enumeration.stringCount = stringCount;
	var->domain.enumeration.strings = stringTable;
	var->current = Dvar_ClampValueToDomain(dvar->type, dvar->current, dvar->reset, dvar->domain);
	var->latched = dvar->current;
}

bool Dvar_GetBool(const char *dvarName)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		return false;

#line 1122
	assertMsg( (dvar->type == DVAR_TYPE_BOOL || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & (1 << 14)))), "(dvar->type) = %i", dvar->type );
	if ( dvar->type == DVAR_TYPE_BOOL )
		return dvar->current.enabled;

	return Dvar_StringToBool(dvar->current.string);
}

int Dvar_GetInt(const char *dvarName)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		return 0;

#line 1138
	assertMsg( (dvar->type == DVAR_TYPE_INT || dvar->type == DVAR_TYPE_ENUM || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & (1 << 14)))), "(dvar->type) = %i", dvar->type );
	if ( dvar->type == DVAR_TYPE_INT || dvar->type == DVAR_TYPE_ENUM )
		return dvar->current.integer;

	return Dvar_StringToInt(dvar->current.string);
}

float Dvar_GetFloat(const char *dvarName)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		return 0.0f;

#line 1154
	assertMsg( (dvar->type == DVAR_TYPE_FLOAT || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & (1 << 14)))), "(dvar->type) = %i", dvar->type );
	if ( dvar->type == DVAR_TYPE_FLOAT )
		return dvar->current.value;

	return Dvar_StringToFloat(dvar->current.string);
}

const float *Dvar_GetVec2(const char *dvarName)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		return vec2_origin;

#line 1170
	assertMsg( (dvar->type == DVAR_TYPE_FLOAT_2 || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & (1 << 14)))), "(dvar->type) = %i", dvar->type );
	if ( dvar->type == DVAR_TYPE_FLOAT_2 )
		return dvar->current.vector;

	return Dvar_StringToVec2(dvar->current.string);
}

const float *Dvar_GetVec3(const char *dvarName)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		return vec3_origin;

#line 1186
	assertMsg( (dvar->type == DVAR_TYPE_FLOAT_3 || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & (1 << 14)))), "(dvar->type) = %i", dvar->type );
	if ( dvar->type == DVAR_TYPE_FLOAT_3 )
		return dvar->current.vector;

	return Dvar_StringToVec3(dvar->current.string);
}

const float *Dvar_GetVec4(const char *dvarName)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		return vec4_origin;

#line 1202
	assertMsg( (dvar->type == DVAR_TYPE_FLOAT_4 || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & (1 << 14)))), "(dvar->type) = %i", dvar->type );
	if ( dvar->type == DVAR_TYPE_FLOAT_4 )
		return dvar->current.vector;

	return Dvar_StringToVec4(dvar->current.string);
}

const char *Dvar_GetString(const char *dvarName)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		return "";

#line 1218
	assertMsg( (dvar->type == DVAR_TYPE_STRING || dvar->type == DVAR_TYPE_ENUM), "(dvar->type) = %i", dvar->type );
	if ( dvar->type == DVAR_TYPE_ENUM )
		return Dvar_EnumToString(dvar);
	return dvar->current.string;
}

const char *Dvar_GetVariantString(const char *dvarName)
{
	dvar_t *dvar;
	const char *value;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		return "";

	Sys_EnterCriticalSection(4);
	value = Dvar_ValueToString(dvar, dvar->current);
	Sys_LeaveCriticalSection(4);
	return value;
}

void Dvar_GetUnpackedColor(const dvar_t *dvar, float *expandedColor)
{
	unsigned char color[4];

#line 1252
	assert( dvar );
	assertMsg( (dvar->type == DVAR_TYPE_COLOR || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & (1 << 14)))), "(dvar->type) = %i", dvar->type );
	if ( dvar->type == DVAR_TYPE_COLOR )
		Byte4Copy(dvar->current.color, color);
	else
		Dvar_StringToColor(dvar->current.string, color);

	expandedColor[0] = color[0] * (1.0f / 255.0f);
	expandedColor[1] = color[1] * (1.0f / 255.0f);
	expandedColor[2] = color[2] * (1.0f / 255.0f);
	expandedColor[3] = color[3] * (1.0f / 255.0f);
}

void Dvar_GetUnpackedColorByName(const char *dvarName, float *expandedColor)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_GetUnpackedColor(dvar, expandedColor);
	else
#ifdef NDEBUG
		VectorCopy4(colorWhite, expandedColor);
#elif defined(COD2RAD) || defined(COD2RADIANT)
		Vector4Set(expandedColor, 1.0f, 1.0f, 1.0f, 1.0f);
#else
	{
		expandedColor[0] = colorWhite[0];
		expandedColor[1] = colorWhite[1];
		expandedColor[2] = colorWhite[2];
		expandedColor[3] = colorWhite[3];
	}
#endif
}

void Dvar_Shutdown()
{
	dvar_t *dvar;

	for ( dvar = sortedDvars; dvar; dvar = dvar->next )
	{
		if ( dvar->type == DVAR_TYPE_STRING )
		{
			Dvar_FreeCurrentString(dvar);
			Dvar_FreeResetString(dvar);
			Dvar_FreeLatchedString(dvar);
		}
		else if ( dvar->type == DVAR_TYPE_FLOAT_2 || dvar->type == DVAR_TYPE_FLOAT_3 || dvar->type == DVAR_TYPE_FLOAT_4 )
		{
			Dvar_FreeVectors(dvar);
		}

		if ( dvar->flags & DVAR_SYS_EXTERNAL )
			Dvar_FreeNameString(dvar->name);
	}

	dvarCount = 0;
	sortedDvars = NULL;
	dvar_cheats = NULL;
	dvar_modifiedFlags = 0;
	isDvarSystemActive = false;
	memset(dvarHashTable, 0, sizeof(dvarHashTable));
}

static void Dvar_PerformUnregistration(dvar_t *dvar)
{
	float *vector;

#line 1313
	assert( dvar );
	if ( !(dvar->flags & DVAR_SYS_EXTERNAL) )
	{
		dvar->flags |= DVAR_SYS_EXTERNAL;
		dvar->name = Dvar_AllocNameString(dvar->name);
	}

	if ( dvar->type == DVAR_TYPE_STRING )
		return;

	if ( dvar->type == DVAR_TYPE_FLOAT_2 || dvar->type == DVAR_TYPE_FLOAT_3 || dvar->type == DVAR_TYPE_FLOAT_4 )
		vector = dvar->current.vector;
	else
		vector = NULL;

	dvar->current.string = Dvar_CopyString(Dvar_DisplayableLatchedValue(dvar));
	dvar->latched.string = dvar->current.string;
	Dvar_AssignResetString(dvar, Dvar_DisplayableResetValue(dvar));
	dvar->type = DVAR_TYPE_STRING;

	if ( vector )
		Z_Free(vector);
}

void Dvar_ClearFlags(const dvar_t *dvar, int sysFlag)
{
	dvar_t *var;

#line 1344
	assert( dvar );
	if ( dvar->flags & DVAR_SYS_EXTERNAL )
		return;
#if (defined(COD2RAD) || defined(COD2RADIANT)) && !defined(_WIN64)
	assert(Sys_IsMainThread());	// original text unknown
#endif
	assertMsg( (sysFlag == (1 << 13)), "(sysFlag) = %i", sysFlag );
	assertMsg( dvar->flags & sysFlag, "%s", va("%s: %i & %i", dvar->name, dvar->flags, sysFlag) );
	assertMsg( (!(dvar->flags & (1 << 14))), "(dvar->flags) = %i", dvar->flags );
	var = (dvar_t *)dvar;
	var->flags &= ~sysFlag;
	if ( var->flags & DVAR_SYS_MASK )
		return;

	Dvar_PerformUnregistration(var);
}

void Dvar_UnregisterSystem(int sysFlag)
{
	dvar_t *dvar;

#line 1367
	assert( sysFlag == DVAR_SYS_GFX_DLL );
	for ( dvar = sortedDvars; dvar; dvar = dvar->next )
	{
		if ( dvar->flags & sysFlag )
			Dvar_ClearFlags(dvar, sysFlag);
	}
}

static void Dvar_UpdateResetValue(dvar_t *dvar, DvarValue value)
{
#line 1378
	assert( dvar );
	switch ( dvar->type )
	{
	case DVAR_TYPE_STRING:
		Dvar_FreeResetString(dvar);
		Dvar_AssignResetString(dvar, value.string);
		break;
	case DVAR_TYPE_FLOAT_2:
		Vector2Copy(value.vector, dvar->reset.vector);
		break;
	case DVAR_TYPE_FLOAT_3:
		VectorCopy(value.vector, dvar->reset.vector);
		break;
	case DVAR_TYPE_FLOAT_4:
		VectorCopy4(value.vector, dvar->reset.vector);
		break;
	default:
		dvar->reset = value;
		break;
	}
}

void Dvar_ChangeResetValue(dvar_t *dvar, DvarValue value)
{
#line 1407
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->flags & DVAR_CHANGEABLE_RESET, "%s", dvar->name );
	Dvar_UpdateResetValue(dvar, value);
}

static void Dvar_UpdateValue(dvar_t *dvar, DvarValue value)
{
	switch ( dvar->type )
	{
	case DVAR_TYPE_STRING:
		if ( value.string != dvar->current.string )
		{
			Dvar_FreeCurrentString(dvar);
			Dvar_AssignCurrentStringValue(dvar, value.string);
		}
		dvar->latched.string = value.string;
		break;
	case DVAR_TYPE_FLOAT_2:
		Vector2Copy(value.vector, dvar->current.vector);
		Vector2Copy(value.vector, dvar->latched.vector);
		break;
	case DVAR_TYPE_FLOAT_3:
		VectorCopy(value.vector, dvar->current.vector);
		VectorCopy(value.vector, dvar->latched.vector);
		break;
	case DVAR_TYPE_FLOAT_4:
		VectorCopy4(value.vector, dvar->current.vector);
		VectorCopy4(value.vector, dvar->latched.vector);
		break;
	default:
		dvar->current = value;
		dvar->latched = value;
		break;
	}
}

static void Dvar_MakeExplicitType(dvar_t *dvar, const char *dvarName, unsigned char type, unsigned short flags, DvarValue resetValue, DvarLimits domain)
{
	DvarValue castValue;

#line 1455
	assertMsg( (dvar->type == DVAR_TYPE_STRING), "(dvar->type) = %i", dvar->type );
	dvar->type = type;
	dvar->domain = domain;
	if ( (flags & DVAR_ROM) || ((flags & DVAR_CHEAT) && dvar_cheats && !dvar_cheats->current.enabled) )
	{
		castValue = resetValue;
	}
	else
	{
		castValue = Dvar_StringToValue(dvar->type, dvar->domain, dvar->current.string);
		castValue = Dvar_ClampValueToDomain(type, castValue, resetValue, domain);
	}

	if ( dvar->type != DVAR_TYPE_STRING )
		Dvar_FreeCurrentString(dvar);

	Dvar_FreeLatchedString(dvar);
	Dvar_FreeResetString(dvar);

	if ( dvar->type == DVAR_TYPE_FLOAT_2 || dvar->type == DVAR_TYPE_FLOAT_3 || dvar->type == DVAR_TYPE_FLOAT_4 )
		Dvar_AllocVectors(dvar);

	Dvar_UpdateResetValue(dvar, resetValue);
	Dvar_UpdateValue(dvar, castValue);

	dvar_modifiedFlags |= flags;
}


static DvarValue Dvar_GetReinterpretedResetValue(dvar_t *dvar, DvarValue value, unsigned char type, unsigned short flags, DvarLimits domain)
{
#if !defined(NDEBUG) || defined(COD2SP)
	if ( (dvar->flags & DVAR_AUTOEXEC) && (flags & DVAR_SAVED) && !(dvar->flags & (DVAR_INIT | DVAR_ROM | DVAR_CHEAT)) )
		return Dvar_StringToValue(type, domain, dvar->reset.string);
#endif
	return value;
}

static void Dvar_ReinterpretDvar(dvar_t *dvar, const char *dvarName, unsigned char type, unsigned short flags, DvarValue value, DvarLimits domain)
{
	DvarValue resetValue;
	if ( (dvar->flags & DVAR_SYS_EXTERNAL) && !(flags & DVAR_SYS_EXTERNAL) )
	{
#line 1517
	assertMsg( ((dvar->flags & ((1 << 12) | (1 << 13) | (1 << 14))) == (1 << 14)), "(dvar->flags) = %i", dvar->flags );
		resetValue = Dvar_GetReinterpretedResetValue(dvar, value, type, flags, domain);
		Dvar_PerformUnregistration(dvar);
		Dvar_FreeNameString(dvar->name);
		dvar->name = dvarName;
		dvar->flags &= ~DVAR_SYS_EXTERNAL;
		Dvar_MakeExplicitType(dvar, dvarName, type, flags, resetValue, domain);
	}
}

static void Dvar_UpdateRegistration(dvar_t *dvar, const char *dvarName, unsigned char type, unsigned short flags, DvarValue resetValue, DvarLimits domain)
{
	if ( flags & DVAR_SYS_EXTERNAL )
		return;

	if ( (flags & DVAR_SYS_EXE) && !(dvar->flags & DVAR_SYS_EXE) )
	{
		dvar->name = dvarName;
		if ( dvar->type == DVAR_TYPE_ENUM )
			dvar->domain = domain;
	}
}

SP_STATIC void Dvar_MakeLatchedValueCurrent(dvar_t *dvar)
{
	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, dvar->latched, DVAR_SOURCE_INTERNAL);
	Sys_LeaveCriticalSection(4);
}

void Dvar_ClearLatchedValue(dvar_t *dvar)
{
	if ( !Dvar_HasLatchedValue(dvar) )
		return;

	Dvar_SetLatchedValue(dvar, dvar->current);
}

TOOL_STATIC void Dvar_Reregister(dvar_t *dvar, const char *dvarName, unsigned char type, unsigned short flags, DvarValue resetValue, DvarLimits domain)
{
#line 1571
	assert( dvar );
	assert( dvarName );
	assertMsg( dvar->type == type || (dvar->flags & DVAR_SYS_EXTERNAL), "%s", va("%s: %i != %i", dvarName, dvar->type, type) );
	Sys_EnterCriticalSection(4);
	if ( (dvar->flags ^ flags) & DVAR_SYS_MASK )
	{
		Dvar_ReinterpretDvar(dvar, dvarName, type, flags, resetValue, domain);
		Dvar_UpdateRegistration(dvar, dvarName, type, flags, resetValue, domain);
	}

	if ( (dvar->flags & DVAR_SYS_EXTERNAL) && dvar->type != type )
	{

#line 1587
		assertMsg( dvar->type == DVAR_TYPE_STRING, "%s", va("dvar %s, type %i", dvar->name, dvar->type) );
		Dvar_MakeExplicitType(dvar, dvarName, type, flags, resetValue, domain);
	}

	assertMsg( dvar->type == type, "%s", dvarName );
	assertMsg( (dvar->flags & (DVAR_CHANGEABLE_RESET|DVAR_SAVED|DVAR_AUTOEXEC)) || Dvar_ValuesEqual( type, dvar->reset, resetValue ), "%s", va("dvar %s, %s != %s", dvarName, Dvar_DisplayableResetValue(dvar), Dvar_ValueToString(dvar, resetValue)) );
	dvar->flags |= flags;
	if ( (dvar->flags & DVAR_CHEAT) && dvar_cheats && !dvar_cheats->current.enabled )
	{
		Dvar_SetVariant(dvar, dvar->reset, DVAR_SOURCE_INTERNAL);
		Dvar_SetLatchedValue(dvar, dvar->reset);
	}
	if ( dvar->flags & DVAR_LATCH )
		Dvar_MakeLatchedValueCurrent(dvar);
	Sys_LeaveCriticalSection(4);
}

TOOL_STATIC dvar_t *Dvar_RegisterNew(const char *dvarName, unsigned char type, unsigned short flags, DvarValue value, DvarLimits domain)
{
	dvar_t *dvar;
	dvar_t **sorted;
	int hash;

	Sys_EnterCriticalSection(4);
	if ( dvarCount >= MAX_DVARS )
	{
		Sys_LeaveCriticalSection(4);
		Com_Error(ERR_FATAL, "Can't create dvar '%s': %i dvars already exist", dvarName, MAX_DVARS);
	}

	dvar = &dvarPool[dvarCount];
	dvarCount++;
	dvar->type = type;

	if ( flags & DVAR_SYS_EXTERNAL )
		dvar->name = Dvar_AllocNameString(dvarName);
	else
		dvar->name = dvarName;

	switch ( type )
	{
	case DVAR_TYPE_STRING:
		dvar->current.string = Dvar_CopyString(value.string);
		dvar->latched.string = dvar->current.string;
		dvar->reset.string = dvar->current.string;
		break;
	case DVAR_TYPE_FLOAT_2:
		Dvar_AllocVectors(dvar);
		Vector2Copy(value.vector, dvar->current.vector);
		Vector2Copy(value.vector, dvar->latched.vector);
		Vector2Copy(value.vector, dvar->reset.vector);
		break;
	case DVAR_TYPE_FLOAT_3:
		Dvar_AllocVectors(dvar);
		VectorCopy(value.vector, dvar->current.vector);
		VectorCopy(value.vector, dvar->latched.vector);
		VectorCopy(value.vector, dvar->reset.vector);
		break;
	case DVAR_TYPE_FLOAT_4:
		Dvar_AllocVectors(dvar);
		VectorCopy4(value.vector, dvar->current.vector);
		VectorCopy4(value.vector, dvar->latched.vector);
		VectorCopy4(value.vector, dvar->reset.vector);
		break;
	default:
		dvar->current = value;
		dvar->latched = value;
		dvar->reset = value;
		break;
	}

	dvar->domain = domain;
	dvar->modified = false;

	for ( sorted = &sortedDvars; *sorted; sorted = &(*sorted)->next )
	{
		if ( strcasecmp(dvar->name, (*sorted)->name) < 0 )
			break;
	}
	dvar->next = *sorted;
	*sorted = dvar;

	dvar->flags = flags;
	hash = generateHashValue(dvarName);
	dvar->hashNext = dvarHashTable[hash];
	dvarHashTable[hash] = dvar;
	Sys_LeaveCriticalSection(4);

	return dvar;
}

static dvar_t *Dvar_RegisterVariant(const char *dvarName, unsigned char type, unsigned short flags, DvarValue value, DvarLimits domain)
{
	dvar_t *dvar;

#line 1701
	assertMsg( (flags & DVAR_SYS_MASK) != 0, "%s", dvarName );
	assertMsg( (flags & DVAR_SYS_EXTERNAL) || CanKeepStringPointer( dvarName ), "%s", dvarName );

	dvar = Dvar_FindMalleableVar(dvarName);
	if ( dvar )
	{
		Dvar_Reregister(dvar, dvarName, type, flags, value, domain);
		return dvar;
	}

	return Dvar_RegisterNew(dvarName, type, flags, value, domain);
}

dvar_t *Dvar_RegisterBool(const char *dvarName, bool value, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;

	dvarValue.enabled = value;
	memset(&dvarDomain, 0, sizeof(dvarDomain));
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_BOOL, flags, dvarValue, dvarDomain);
}

dvar_t *Dvar_RegisterInt(const char *dvarName, int value, int min, int max, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;

	dvarValue.integer = value;
	dvarDomain.integer.min = min;
	dvarDomain.integer.max = max;
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_INT, flags, dvarValue, dvarDomain);
}

dvar_t *Dvar_RegisterFloat(const char *dvarName, float value, float min, float max, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;

	dvarValue.value = value;
	dvarDomain.decimal.min = min;
	dvarDomain.decimal.max = max;
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_FLOAT, flags, dvarValue, dvarDomain);
}

dvar_t *Dvar_RegisterVec2(const char *dvarName, float x, float y, float min, float max, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;
	vec2_t vector;

	Vector2Set(vector, x, y);
	dvarValue.vector = vector;
	dvarDomain.decimal.min = min;
	dvarDomain.decimal.max = max;
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_FLOAT_2, flags, dvarValue, dvarDomain);
}

dvar_t *Dvar_RegisterVec3(const char *dvarName, float x, float y, float z, float min, float max, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;
	vec3_t vector;

	VectorSet(vector, x, y, z);
	dvarValue.vector = vector;
	dvarDomain.decimal.min = min;
	dvarDomain.decimal.max = max;
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_FLOAT_3, flags, dvarValue, dvarDomain);
}

dvar_t *Dvar_RegisterVec4(const char *dvarName, float x, float y, float z, float w, float min, float max, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;
	vec4_t vector;

	Vector4Set(vector, x, y, z, w);
	dvarValue.vector = vector;
	dvarDomain.decimal.min = min;
	dvarDomain.decimal.max = max;
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_FLOAT_4, flags, dvarValue, dvarDomain);
}

dvar_t *Dvar_RegisterString(const char *dvarName, const char *value, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;

#line 1797
	assert( dvarName );
	assert( value );
	assertMsg( (flags & DVAR_SYS_EXTERNAL) || CanKeepStringPointer( value ), "%s", dvarName );

	dvarValue.string = value;
	memset(&dvarDomain, 0, sizeof(dvarDomain));
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_STRING, flags, dvarValue, dvarDomain);
}

dvar_t *Dvar_RegisterEnum(const char *dvarName, const char **valueList, int defaultIndex, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;

#line 1812
	assert( dvarName );
	assert( valueList );

	dvarValue.integer = defaultIndex;
	dvarDomain.enumeration.strings = valueList;
	for ( dvarDomain.enumeration.stringCount = 0; valueList[dvarDomain.enumeration.stringCount]; dvarDomain.enumeration.stringCount++ )
		;
	assertMsg( defaultIndex >= 0 && defaultIndex < dvarDomain.enumeration.stringCount || defaultIndex == 0, "%s", dvarName );
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_ENUM, flags, dvarValue, dvarDomain);
}

dvar_t *Dvar_RegisterColor(const char *dvarName, float r, float g, float b, float a, unsigned short flags)
{
	DvarValue dvarValue;
	DvarLimits dvarDomain;

	dvarValue.color[0] = I_fround(I_fmax(0.0f, I_fmin(1.0f, r)) * 255.0f);
	dvarValue.color[1] = I_fround(I_fmax(0.0f, I_fmin(1.0f, g)) * 255.0f);
	dvarValue.color[2] = I_fround(I_fmax(0.0f, I_fmin(1.0f, b)) * 255.0f);
	dvarValue.color[3] = I_fround(I_fmax(0.0f, I_fmin(1.0f, a)) * 255.0f);
	memset(&dvarDomain, 0, sizeof(dvarDomain));
	return Dvar_RegisterVariant(dvarName, DVAR_TYPE_COLOR, flags, dvarValue, dvarDomain);
}

void Dvar_SetBoolFromSource(dvar_t *dvar, bool value, DvarSetSource source)
{
	DvarValue newValue;

#line 1843
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_BOOL || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & DVAR_SYS_EXTERNAL)), "%s", dvar->name );
	if ( dvar->type == DVAR_TYPE_BOOL )
		newValue.enabled = value;
	else
		newValue.string = value ? "1" : "0";

	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}

void Dvar_SetIntFromSource(dvar_t *dvar, int value, DvarSetSource source)
{
	DvarValue newValue;
	char string[32];

#line 1869
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_INT || dvar->type == DVAR_TYPE_ENUM || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & DVAR_SYS_EXTERNAL)), "%s", dvar->name );
	if ( dvar->type == DVAR_TYPE_INT || dvar->type == DVAR_TYPE_ENUM )
	{
		newValue.integer = value;
	}
	else
	{
		Com_sprintf(string, sizeof(string), "%i", value);
		newValue.string = string;
	}

	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}

void Dvar_SetFloatFromSource(dvar_t *dvar, float value, DvarSetSource source)
{
	DvarValue newValue;
	char string[32];

#line 1900
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_FLOAT || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & DVAR_SYS_EXTERNAL)), "%s", dvar->name );
	if ( dvar->type == DVAR_TYPE_FLOAT )
	{
		newValue.value = value;
	}
	else
	{
		Com_sprintf(string, sizeof(string), "%g", value);
		newValue.string = string;
	}

	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}

void Dvar_SetVec2FromSource(dvar_t *dvar, float x, float y, DvarSetSource source)
{
	DvarValue newValue;
	vec2_t vector;
	char string[64];

#line 1932
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_FLOAT_4 || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & DVAR_SYS_EXTERNAL)), "%s", dvar->name );
	if ( dvar->type == DVAR_TYPE_FLOAT_4 )
	{
		Vector2Set(vector, x, y);
		newValue.vector = vector;
	}
	else
	{
		Com_sprintf(string, sizeof(string), "%g %g", x, y);
		newValue.string = string;
	}

	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}

void Dvar_SetVec3FromSource(dvar_t *dvar, float x, float y, float z, DvarSetSource source)
{
	DvarValue newValue;
	vec3_t vector;
	char string[96];

#line 1965
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_FLOAT_3 || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & DVAR_SYS_EXTERNAL)), "%s", dvar->name );
	if ( dvar->type == DVAR_TYPE_FLOAT_3 )
	{
		VectorSet(vector, x, y, z);
		newValue.vector = vector;
	}
	else
	{
		Com_sprintf(string, sizeof(string), "%g %g %g", x, y, z);
		newValue.string = string;
	}

	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}

void Dvar_SetVec4FromSource(dvar_t *dvar, float x, float y, float z, float w, DvarSetSource source)
{
	DvarValue newValue;
	vec4_t vector;
	char string[128];

#line 1998
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_FLOAT_4 || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & DVAR_SYS_EXTERNAL)), "%s", dvar->name );
	if ( dvar->type == DVAR_TYPE_FLOAT_4 )
	{
		Vector4Set(vector, x, y, z, w);
		newValue.vector = vector;
	}
	else
	{
		Com_sprintf(string, sizeof(string), "%g %g %g %g", x, y, z, w);
		newValue.string = string;
	}

	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}

TOOL_STATIC void Dvar_SetStringFromSource(dvar_t *dvar, const char *string, DvarSetSource source)
{
	DvarValue newValue;
	char stringCopy[1024];

#line 2030
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_STRING || dvar->type == DVAR_TYPE_ENUM, "%s", dvar->name );
	assert( string );
	if ( dvar->type == DVAR_TYPE_STRING )
	{
		I_strncpyz(stringCopy, string, sizeof(stringCopy));
		newValue.string = stringCopy;
	}
	else
	{
		newValue.integer = Dvar_StringToEnum(&dvar->domain, string);

		assertMsg( newValue.integer != DVAR_INVALID_ENUM_INDEX, "%s", va("%s doesn't include %s", dvar->name, string) );
	}

	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}

void Dvar_SetColorFromSource(dvar_t *dvar, float r, float g, float b, float a, DvarSetSource source)
{
	DvarValue newValue;
	char string[128];

#line 2063
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_COLOR || (dvar->type == DVAR_TYPE_STRING && (dvar->flags & DVAR_SYS_EXTERNAL)), "%s", dvar->name );
	if ( dvar->type == DVAR_TYPE_COLOR )
	{
		newValue.color[0] = I_fround(I_fmax(0.0f, I_fmin(1.0f, r)) * 255.0f);
		newValue.color[1] = I_fround(I_fmax(0.0f, I_fmin(1.0f, g)) * 255.0f);
		newValue.color[2] = I_fround(I_fmax(0.0f, I_fmin(1.0f, b)) * 255.0f);
		newValue.color[3] = I_fround(I_fmax(0.0f, I_fmin(1.0f, a)) * 255.0f);
	}
	else
	{
		Com_sprintf(string, sizeof(string), "%g %g %g %g", r, g, b, a);
		newValue.string = string;
	}

	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}

void Dvar_SetBool(dvar_t *dvar, bool value)
{
	Dvar_SetBoolFromSource(dvar, value, DVAR_SOURCE_INTERNAL);
}

void Dvar_SetInt(dvar_t *dvar, int value)
{
	Dvar_SetIntFromSource(dvar, value, DVAR_SOURCE_INTERNAL);
}

void Dvar_SetFloat(dvar_t *dvar, float value)
{
	Dvar_SetFloatFromSource(dvar, value, DVAR_SOURCE_INTERNAL);
}

void Dvar_SetVec2(dvar_t *dvar, float x, float y)
{
	Dvar_SetVec2FromSource(dvar, x, y, DVAR_SOURCE_INTERNAL);
}

void Dvar_SetVec3(dvar_t *dvar, float x, float y, float z)
{
	Dvar_SetVec3FromSource(dvar, x, y, z, DVAR_SOURCE_INTERNAL);
}

void Dvar_SetVec4(dvar_t *dvar, float x, float y, float z, float w)
{
	Dvar_SetVec4FromSource(dvar, x, y, z, w, DVAR_SOURCE_INTERNAL);
}

void Dvar_SetString(dvar_t *dvar, const char *value)
{
	Dvar_SetStringFromSource(dvar, value, DVAR_SOURCE_INTERNAL);
}

void Dvar_SetColor(dvar_t *dvar, float r, float g, float b, float a)
{
	Dvar_SetColorFromSource(dvar, r, g, b, a, DVAR_SOURCE_INTERNAL);
}

#ifdef COD2RAD
TOOL_STATIC void Dvar_SetFromStringFromSource(dvar_t *dvar, const char *string, DvarSetSource source)
{
	DvarValue newValue;
	char buf[1024];

#line 2030
	assert( dvar );
	assert( dvar->name );
	assertMsg( dvar->type == DVAR_TYPE_STRING || dvar->type == DVAR_TYPE_ENUM, "%s", dvar->name );
	assert( string );

	if ( dvar->type == DVAR_TYPE_STRING )
	{
		I_strncpyz(buf, string, sizeof(buf));
		newValue.string = buf;
	}
	else
	{
		newValue.integer = Dvar_StringToEnum(&dvar->domain, string);
		assertMsg( newValue.integer != DVAR_INVALID_ENUM_INDEX, "%s", va("%s doesn't include %s", dvar->name, string) );
	}

	Dvar_SetVariant(dvar, newValue, source);
}
#else
TOOL_STATIC void Dvar_SetFromStringFromSource(dvar_t *dvar, const char *string, DvarSetSource source)
{
	DvarValue newValue;
	char buf[1024];

	Sys_EnterCriticalSection(4);
	I_strncpyz(buf, string, sizeof(buf));
	newValue = Dvar_StringToValue(dvar->type, dvar->domain, buf);
	if ( dvar->type == DVAR_TYPE_ENUM && newValue.integer == DVAR_INVALID_ENUM_INDEX )
	{
		Com_Printf("'%s' is not a valid value for dvar '%s'\n", buf, dvar->name);
		Dvar_PrintDomain(dvar->type, dvar->domain);
		newValue = dvar->reset;
	}

	Dvar_SetVariant(dvar, newValue, source);
	Sys_LeaveCriticalSection(4);
}
#endif

void Dvar_SetFromString(dvar_t *dvar, const char *string)
{
	Dvar_SetFromStringFromSource(dvar, string, DVAR_SOURCE_INTERNAL);
}

void Dvar_SetBoolByName(const char *dvarName, bool value)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_SetBool(dvar, value);
	else
		Dvar_RegisterString(dvarName, value ? "1" : "0", DVAR_SYS_EXTERNAL);
}

void Dvar_SetIntByName(const char *dvarName, int value)
{
	dvar_t *dvar;
	char valueString[32];

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
	{
		Dvar_SetInt(dvar, value);
	}
	else
	{
		Com_sprintf(valueString, sizeof(valueString), "%i", value);
		Dvar_RegisterString(dvarName, valueString, DVAR_SYS_EXTERNAL);
	}
}

void Dvar_SetFloatByName(const char *dvarName, float value)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_SetFloat(dvar, value);
	else
		Dvar_RegisterString(dvarName, va("%g", value), DVAR_SYS_EXTERNAL);
}

void Dvar_SetVec2ByName(const char *dvarName, float x, float y)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_SetVec2(dvar, x, y);
	else
		Dvar_RegisterString(dvarName, va("%g %g", x, y), DVAR_SYS_EXTERNAL);
}

void Dvar_SetVec3ByName(const char *dvarName, float x, float y, float z)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_SetVec3(dvar, x, y, z);
	else
		Dvar_RegisterString(dvarName, va("%g %g %g", x, y, z), DVAR_SYS_EXTERNAL);
}

void Dvar_SetVec4ByName(const char *dvarName, float x, float y, float z, float w)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_SetVec4(dvar, x, y, z, w);
	else
		Dvar_RegisterString(dvarName, va("%g %g %g %g", x, y, z, w), DVAR_SYS_EXTERNAL);
}

void Dvar_SetStringByName(const char *dvarName, const char *value)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_SetString(dvar, value);
	else
		Dvar_RegisterString(dvarName, value, DVAR_SYS_EXTERNAL);
}

void Dvar_SetColorByName(const char *dvarName, unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_SetColor(dvar, r, g, b, a);
	else
		Dvar_RegisterString(dvarName, va("%g %g %g %g", r, g, b, a), DVAR_SYS_EXTERNAL);
}

dvar_t *Dvar_SetFromStringByNameFromSource(const char *dvarName, const char *string, DvarSetSource source)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		dvar = Dvar_RegisterString(dvarName, string, DVAR_SYS_EXTERNAL);
	else
		Dvar_SetFromStringFromSource(dvar, string, source);

	return dvar;
}

#if defined(NDEBUG) || defined(COD2MAP) || defined(COD2RADIANT)
void Dvar_SetFromStringByName(const char *dvarName, const char *string)
{
	Dvar_SetFromStringByNameFromSource(dvarName, string, DVAR_SOURCE_INTERNAL);
}
#elif defined(COD2RAD)
void Dvar_SetFromStringByName(const char *dvarName, const char *string)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( dvar )
		Dvar_SetFromStringFromSource(dvar, string, DVAR_SOURCE_INTERNAL);
	else
		Dvar_RegisterString(dvarName, string, DVAR_SYS_EXTERNAL);
}
#else
void Dvar_SetFromStringByName(const char *dvarName, const char *string)
{
	dvar_t *dvar;

	dvar = Dvar_FindVar(dvarName);
	if ( !dvar )
		Dvar_RegisterString(dvarName, string, DVAR_SYS_EXTERNAL);
	else
		Dvar_SetFromStringFromSource(dvar, string, DVAR_SOURCE_INTERNAL);
}
#endif

void Dvar_SetCommand(const char *dvarName, const char *string)
{
	dvar_t *dvar;

	dvar = Dvar_SetFromStringByNameFromSource(dvarName, string, DVAR_SOURCE_EXTERNAL);
	if ( dvar && isLoadingAutoExecGlobalFlag )
	{
		Dvar_AddFlags(dvar, DVAR_AUTOEXEC);
		Dvar_UpdateResetValue(dvar, dvar->current);
	}
}

void Dvar_AddFlags(dvar_t *dvar, int flags)
{
#line 2320
	assert( dvar );
	assertMsg( ((flags & ((1 << 7) | (1 << 4) | (1 << 6) | ((1 << 12) | (1 << 13) | (1 << 14)) | (1 << 5))) == 0), "(flags) = %i", flags );
	dvar->flags |= flags;
}

void Dvar_Reset(dvar_t *dvar, DvarSetSource setSource)
{
#line 2328
	assert( dvar );
	Sys_EnterCriticalSection(4);
	Dvar_SetVariant(dvar, dvar->reset, setSource);
	Sys_LeaveCriticalSection(4);
}
void Dvar_SetCheatState()
{
	dvar_t *var;

	Sys_EnterCriticalSection(4);
	for ( var = sortedDvars; var; var = var->next )
	{
		if ( var->flags & DVAR_CHEAT )
			Dvar_SetVariant(var, var->reset, DVAR_SOURCE_INTERNAL);
	}
	Sys_LeaveCriticalSection(4);
}

void Dvar_Init()
{
	isDvarSystemActive = true;
	dvar_cheats = Dvar_RegisterBool("sv_cheats", false, DVAR_SYS_EXE | DVAR_INIT | DVAR_SYSTEMINFO);
#ifdef NDEBUG
	Dvar_AddCommands();
#endif
}

#if defined(NDEBUG) && !defined(COD2SP)
void Dvar_ClearServerInfoNoUpdateFlags()
{
	dvar_t *dvar;

	Sys_EnterCriticalSection(4);
	for ( dvar = dvarPool; dvar; dvar = dvar->next )
		dvar->flags &= ~DVAR_SERVERINFO_NOUPDATE;
	Sys_LeaveCriticalSection(4);
}
#endif

bool Dvar_AnyLatchedValues()
{
	dvar_t *dvar;

	for ( dvar = sortedDvars; dvar; dvar = dvar->next )
	{
		if ( Dvar_HasLatchedValue(dvar) )
			return true;
	}

	return false;
}

#ifndef NDEBUG
#pragma intrinsic(strcpy)
#endif

int Dvar_SerializeDvars(char *buf, int filter)
{
	dvar_t *var;
	const char *stringValue;
	unsigned int hash;
	int size;

	Sys_EnterCriticalSection(4);
	size = 0;
	for ( hash = 0; hash < FILE_HASH_SIZE; hash++ )
	{
		for ( var = dvarHashTable[hash]; var; var = var->hashNext )
		{
			if ( !(var->flags & filter) )
				continue;

#line 2444
			assert( var->name );
			if ( buf )
				strcpy(&buf[size], var->name);
			size += I_strlen(var->name) + 1;

			stringValue = Dvar_DisplayableValue(var);
			assertMsg( stringValue, "%s", va("dvar name: '%s'", var->name) );
			if ( buf )
				strcpy(&buf[size], stringValue);
			size += I_strlen(stringValue) + 1;
		}
	}

	Sys_LeaveCriticalSection(4);
	return size;
}

void Dvar_DeserializeDvars(const char *buf, int len)
{
	int pos;
	const char *dvarName;
	const char *string;
	DvarValue value;
	dvar_t *dvar;

#line 2477
	assert( buf );
	Sys_EnterCriticalSection(4);
	for ( pos = 0; pos < len; )
	{
		dvarName = &buf[pos];
		pos += I_strlen(dvarName) + 1;
		string = &buf[pos];
		pos += I_strlen(string) + 1;

		dvar = Dvar_FindMalleableVar(dvarName);
		if ( dvar )
		{
			value = Dvar_StringToValue(dvar->type, dvar->domain, string);
			Dvar_SetVariant(dvar, value, DVAR_SOURCE_INTERNAL);
		}
		else
		{
			Dvar_RegisterString(dvarName, string, DVAR_SYS_EXTERNAL);
		}
	}
	Sys_LeaveCriticalSection(4);

#line 2507
	assert( pos == len );
}

void Dvar_ResetDvars(int filter, DvarSetSource setSource)
{
	dvar_t *var;

	Sys_EnterCriticalSection(4);
	for ( var = sortedDvars; var; var = var->next )
	{
		if ( filter & var->flags )
			Dvar_Reset(var, setSource);
	}
	Sys_LeaveCriticalSection(4);
}

qboolean Com_SaveDvarsToBuffer(const char **dvarnames, int numDvars, char *buffer, int bufsize)
{
	int i;
	int written;
	dvar_t *dvar;
	const char *value;

#ifndef NDEBUG
	Com_Error(ERR_FATAL, "Com_SaveDvarsToBuffer not handled");
#endif
	for ( i = 0; i < numDvars; i++ )
	{
		dvar = Dvar_FindVar(dvarnames[i]);
#line 2555
		assert( dvar );
		value = Dvar_DisplayableValue(dvar);
		written = snprintf(buffer, bufsize, "%s \"%s\"\n", dvar->name, value);
		if ( written < 0 )
			return qfalse;

		buffer += written;
		bufsize -= written;
	}

	return qtrue;
}

qboolean Com_LoadDvarsFromBuffer(const char **dvarnames, int numDvars, const char *buffer, const char *filename)
{
	int i;
	const char *token;
	dvar_t *dvar;
	int numRead;
	char wasRead[16384];

#ifndef NDEBUG
	Com_Error(ERR_FATAL, "Com_LoadDvarsFromBuffer not handled");
#endif
#line 2585
	assert( numDvars < ARRAY_COUNT( wasRead ) );
	memset(wasRead, 0, numDvars);
	numRead = 0;

	for ( i = 0; i < numDvars; i++ )
	{
		dvar = Dvar_FindVar(dvarnames[i]);
		assert( dvar );
		Dvar_Reset(dvar, DVAR_SOURCE_INTERNAL);
	}

	Com_BeginParseSession(filename);
	while ( 1 )
	{
		token = Com_Parse(&buffer);
		if ( !*token )
			break;

		for ( i = 0; i < numDvars; i++ )
		{
			if ( !strcasecmp(token, dvarnames[i]) )
			{
				dvar = Dvar_FindVar(dvarnames[i]);
				assert( dvar );
				token = Com_ParseOnLine(&buffer);
				Dvar_SetFromString(dvar, token);
				if ( !wasRead[i] )
				{
					wasRead[i] = 1;
					numRead++;
				}
				goto nextLine;
			}
		}

		Com_Printf("^3WARNING: unknown dvar '%s' in file '%s'\n", token, filename);
nextLine:
		Com_SkipRestOfLine(&buffer);
	}

	Com_EndParseSession();

	if ( numRead == numDvars )
		return qtrue;

	Com_Printf("^1ERROR: the following dvars were not specified in file '%s'\n", filename);
	for ( i = 0; i < numDvars; i++ )
	{
		if ( !wasRead[i] )
			Com_Printf("^1  %s\n", dvarnames[i]);
	}

	return qfalse;
}
