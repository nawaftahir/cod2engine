#include "../src/universal/q_shared.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/dvar.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../cod2rad/radassert.h"
#include "targetplatform.h"

const PlatformEntry_t platformTable[PLATFORM_COUNT] = {
	{ 0, "xenon", 0, "xenon", "materials" },
	{ 1, "pc", 1, "pc", "materials" }
};

const PlatformEntry_t *targetPlatform = NULL;

// unused here (stripped); cod2map has it, its asserts put this file's path string first like retail
const PlatformEntry_t *GetPlatformById(int platformId)
{
	static char s_assertDisable_GetPlatformById_1 = 0;
	static char s_assertDisable_GetPlatformById_2 = 0;

#line 19
	radAssertMsg((platformId >= 0 && platformId < PLATFORM_COUNT), s_assertDisable_GetPlatformById_1, "(platformId) = %i", platformId);
#line 20
	radAssertMsg((platformTable[platformId].platformId == platformId), s_assertDisable_GetPlatformById_2, "(platformId) = %i", platformId);
	return &platformTable[platformId];
}
#line 26


int SetTargetPlatformByName(char *cmdlineSwitch)
{
	static char s_assertDisable_SetTargetPlatformByName = 0;
	int i;

#line 36
	radAssert(cmdlineSwitch, s_assertDisable_SetTargetPlatformByName);

	for (i = 0; i < PLATFORM_COUNT; i++)
	{
		if (stricmp(cmdlineSwitch, platformTable[i].name) == 0)
		{
			if (!targetPlatform || targetPlatform == &platformTable[i])
			{
				targetPlatform = &platformTable[i];
				return 1;
			}
			else
			{
				Error(
					"Error: Target platform already set as %s, trying to set again as %s\n",
					targetPlatform->name,
					platformTable[i].name);
				return 0;
			}
		}
	}
	return 0;
}

const PlatformEntry_t *FindPlatformById(int platformId)
{
	int i;

	for (i = 0; i < PLATFORM_COUNT; i++)
	{
		if (platformTable[i].platformId == platformId)
			return &platformTable[i];
	}
	return NULL;
}

void PrintTargetPlatforms(void)
{
	int i;

	for (i = 0; i < PLATFORM_COUNT; i++)
		printf("  %s\n", platformTable[i].name);
}

int ValidatePlatformSet(void)
{
	int i;

	if (!targetPlatform)
	{
		printf("No platform specified.  '-platform' must be set using one of the following:\n");
		for (i = 0; i < PLATFORM_COUNT; i++)
			printf("  %s\n", platformTable[i].name);
		return 0;
	}
	return 1;
}
