#include "cod2rad.h"
#include "cmdline.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include "../src/qcommon/qcommon.h"

#define max(a, b) (((a) > (b)) ? (a) : (b))

RadOptions_t options;

// one ignore byte per assert, in retail address order
static char s_dis99 = 0, s_dis98 = 0, s_dis123 = 0, s_dis122 = 0, s_dis225 = 0, s_dis495 = 0, s_dis459 = 0;

struct RadOption_t
{
	const char *name;
	const char *description;
	int (*handler)(int argc, const char **argv);
};

extern int ValidatePlatformSet();
extern void ErrorV(const char *fmt, va_list args);
extern void SetErrorHandler(void (*handler)(const char *fmt, va_list args));
extern void SL_Restart();
extern bool LoadMapFile(char *mapName);
extern int WriteMapFile(const char *mapName);
extern void RunLightCompile(int threadCount);
extern void CreatePathFromMaps(const char *mapName);
extern void InitFilesystem(const char *installDir, const char *game, const char *baseGame);
extern char qdir[];
struct PlatformEntry_s;
extern const PlatformEntry_s *targetPlatform;
extern int SetTargetPlatformByName(char *cmdlineSwitch);
extern "C" int SetBSPFileExtensions(const char *root);
extern "C" char *GetBSPFileExtension();

static void SetDefaultOptions()
{
	SYSTEM_INFO systemInfo;
	int threads;

	GetSystemInfo(&systemInfo);
	threads = systemInfo.dwNumberOfProcessors;
	if (threads < 1)
		threads = 1;
	else if (threads > MAX_THREADS)
		threads = MAX_THREADS;

	options.threadCount = threads;
	options.modelShadow = 1;
	options.flag07 = 1;
	options.flag08 = 1;
	options.flag06 = 0;
	options.flag05 = 0;
	options.supersampleCount = 2;
	options.jitter = 0.75f;
	options.traceCount = 32;
	options.skyTraceCount = 64;
	options.val24 = 16;
	options.val28 = 24;
	options.val1c = 32;
	options.val20 = 24;
	options.sunDir[0] = 0.4418349862098694f;
	options.sunDir[1] = 0.5680699944496155f;
	options.sunDir[2] = 0.6943129897117615f;
	options.sunColor[0] = 0.7f;
	options.sunColor[1] = 0.7f;
	options.sunColor[2] = 0.7f;
	options.sunDiffuse[0] = 0.3f;
	options.sunDiffuse[1] = 0.3f;
	options.sunDiffuse[2] = 0.3f;
	options.bounceFractionSet = 0;
	options.bounceFraction = 0.6f;
	options.gamma = 2.2f;
	options.contrastGain = 0.3f;
	options.verbose = 0;
	options.quiet = 0;
	options.warningLevel = 4;
	strcpy(options.baseGame, "main");
}

static int GetIntOption(int argc, const char **argv, int *value, int min, int max)
{
#line 98
	radAssert(argc >= 1, s_dis98);
#line 99
	radAssert(min < max, s_dis99);

	if (argc < 2)
		Error("%s: missing argument\n", argv[0]);

	*value = atoi(argv[1]);
	if (*value < min)
	{
		Warning(1, "%s: clamping to %i\n", argv[0], min);
		*value = min;
	}
	else if (*value > max)
	{
		Warning(1, "%s: clamping to %i\n", argv[0], max);
		*value = max;
	}
	return 2;
}

static int GetFloatOption(int argc, const char **argv, float *value, float min, float max)
{
#line 122
	radAssert(argc >= 1, s_dis122);
#line 123
	radAssert(min < max, s_dis123);

	if (argc < 2)
		Error("%s: missing argument\n", argv[0]);

	*value = (float)atof(argv[1]);
	if (*value < min)
	{
		Warning(1, "%s: clamping to %g\n", argv[0], min);
		*value = min;
	}
	else if (*value > max)
	{
		Warning(1, "%s: clamping to %g\n", argv[0], max);
		*value = max;
	}
	return 2;
}

static int OptVerbose(int argc, const char **argv)
{
	options.verbose = 1;
	return 1;
}

static int OptQuiet(int argc, const char **argv)
{
	options.quiet = 1;
	return 1;
}

static int OptWarn(int argc, const char **argv)
{
	return GetIntOption(argc, argv, &options.warningLevel, 0, 4);
}

static int OptPlatform(int argc, const char **argv)
{
	SetTargetPlatformByName((char *)argv[1]);
#line 225
	RAD_ASSERT(targetPlatform, s_dis225, "targetPlatform");
	return 2;
}

static int OptFast(int argc, const char **argv)
{
	options.modelShadow = 0;
	options.supersampleCount = 1;
	options.traceCount = 16;
	options.skyTraceCount = 32;
	return 1;
}

static int OptExtra(int argc, const char **argv)
{
	options.modelShadow = 1;
	options.supersampleCount = 3;
	options.traceCount = 64;
	options.skyTraceCount = 128;
	return 1;
}

static int OptModelShadow(int argc, const char **argv)
{
	options.modelShadow = 1;
	return 1;
}

static int OptNoModelShadow(int argc, const char **argv)
{
	options.modelShadow = 0;
	return 1;
}

static int OptTraces(int argc, const char **argv)
{
	int used = GetIntOption(argc, argv, &options.traceCount, 8, 2048);
	options.skyTraceCount = options.traceCount * 2;
	return used;
}

static int OptJitter(int argc, const char **argv)
{
	return GetFloatOption(argc, argv, &options.jitter, 0.0f, 1.0f);
}

static int OptSuperSample(int argc, const char **argv)
{
	return GetIntOption(argc, argv, &options.supersampleCount, 1, 8);
}

static int OptBounceFraction(int argc, const char **argv)
{
	options.bounceFractionSet = 1;
	return GetFloatOption(argc, argv, &options.bounceFraction, 0.0f, 0.9f);
}

static int OptGamma(int argc, const char **argv)
{
	return GetFloatOption(argc, argv, &options.gamma, 0.25f, 4.0f);
}

static int OptContrastGain(int argc, const char **argv)
{
	options.contrastGainSet = 1;
	return GetFloatOption(argc, argv, &options.contrastGain, 0.0f, 1.0f);
}

static int OptThreads(int argc, const char **argv)
{
	return GetIntOption(argc, argv, &options.threadCount, 1, MAX_THREADS);
}

static void DumpBool(const char *name, bool value)
{
	Print("%-30s %s\n", name, value ? "enabled" : "disabled");
}

static void DumpInt(const char *name, int value)
{
	Print("%-30s %i\n", name, value);
}

static void DumpFloat(const char *name, float value)
{
	Print("%-30s %g\n", name, value);
}

static int OptDumpOptions(int argc, const char **argv)
{
	DumpInt("number of threads:", options.threadCount);
	DumpFloat("bounce fraction:", options.bounceFraction);
	DumpFloat("contrast gain:", options.contrastGain);
	DumpFloat("gamma:", options.gamma);
	DumpInt("traces:", options.traceCount);
	DumpFloat("jitter:", options.jitter);
	DumpBool("model shadows:", options.modelShadow != 0);
	DumpBool("verbose messages:", options.verbose != 0);
	return 1;
}

static const RadOption_t radOptions[] =
{
	{ "-Verbose", "Turns on verbose prints", OptVerbose },
	{ "-Quiet", "Turns off progress counters (can be used with -Verbose)", OptQuiet },
	{ "-Warn", "Sets the warning level", OptWarn },
	{ "-Platform", "Target platform (pc, etc)", OptPlatform },
	{ "-Fast", "Use fast presets for several options", OptFast },
	{ "-Extra", "Use high-quality presets for several options", OptExtra },
	{ "-ModelShadow", "Allows model surfaces to cast shadows", OptModelShadow },
	{ "-NoModelShadow", "Prevents model surfaces from casting shadows", OptNoModelShadow },
	{ "-Traces", "Number of traces to do from each sample point", OptTraces },
	{ "-Jitter", "Breaks up aliasing from trace pattern (0 none, 1 max)", OptJitter },
	{ "-SuperSample", "Turns each sample into NxN samples instead", OptSuperSample },
	{ "-BounceFraction", "Higher values are more washed out, lower values darker", OptBounceFraction },
	{ "-Gamma", "Gamma value assumed to be implicitly stored in textures", OptGamma },
	{ "-ContrastGain", "Increase lighting contrast (0 no change, 1 max)", OptContrastGain },
	{ "-Threads", "Allows using more or fewer threads than processors", OptThreads },
	{ "-DumpOptions", "Displays current settings of most parameters", OptDumpOptions },
};

static void PrintUsage()
{
	int i;

	Print("USAGE: cod2rad [args] mapname, where args is 0 or more of the following.\n");
	Print("Options ignore capitalization; it is only present in the list for clarity.\n");
	for (i = 0; i < sizeof(radOptions) / sizeof(radOptions[0]); i++)
		Print("%-20s %s\n", radOptions[i].name, radOptions[i].description);
}

static bool ParseOptions(int argc, const char **argv, int lastArgCount)
{
	int i;
	int used;

	while (argc > lastArgCount)
	{
		for (i = 0; i < sizeof(radOptions) / sizeof(radOptions[0]); i++)
		{
			if (stricmp(argv[0], radOptions[i].name))
				continue;

			used = radOptions[i].handler(argc, argv);
			if (used <= 0)
			{
				PrintUsage();
				return false;
			}
			argc -= used;
			argv += used;
			break;
		}

		if (i == sizeof(radOptions) / sizeof(radOptions[0]))
		{
			PrintUsage();
			Print("\n");
			Error("Unknown argument '%s'\n", argv[0]);
		}
	}

	if (argc != lastArgCount)
	{
		PrintUsage();
		return false;
	}
	return true;
}

bool ParseCommandLine(int argc, const char **argv)
{
	char exeDir[1024];
	char *separator;
	char *extension;

	SetDefaultOptions();

	strcpy(exeDir, argv[0]);
	separator = max(strrchr(exeDir, '/'), strrchr(exeDir, '\\'));
	if (separator)
		*separator = 0;

#line 459
	radAssert(argc >= 1, s_dis459);

	argc--;
	argv++;
	if (!argc)
	{
		PrintUsage();
		return false;
	}

	SetBSPFileExtensions("d3d");

	strcpy(options.mapName, argv[argc - 1]);
	separator = max(strrchr(options.mapName, '/'), strrchr(options.mapName, '\\'));
	extension = strrchr(options.mapName, '.');
	if (extension && (!separator || extension > separator))
		*extension = 0;

	strcat(options.mapName, GetBSPFileExtension());

	if (!ParseOptions(argc, argv, 1))
		return false;
	if (!ValidatePlatformSet())
		return false;
	if (options.mapName[0] == '-' || options.mapName[0] == '?')
		return false;

#line 495
	RAD_ASSERT(targetPlatform, s_dis495, "targetPlatform");

	CreatePathFromMaps(options.mapName);
	InitFilesystem(qdir, "", "");
	return true;
}
