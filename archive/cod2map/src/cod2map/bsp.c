/*
bsp.c — BSP compilation pipeline

Reconstructed from cod2map.exe by Rose.

Main entry point and compilation pipeline: parses arguments, loads map,
builds BSP tree, emits brushes/surfaces/portals/collision, writes d3dbsp.
*/

#include "cod2map.h"
#include <windows.h>


#define PLANESIDE_EPSILON_F 0.001f


const OptionEntry_t optionsTable[] = {
    { "-platform",           "Required if not byteswapping; specifies target platform",   (OptionHandler)HandlePlatformOption   },
    { "-pcToXenon",          "Converts a PC bsp into a Xenon bsp",                        (OptionHandler)Opt_PcToXenon          },
    { "-xenonToPc",          "Converts a Xenon bsp into a PC bsp",                        (OptionHandler)Opt_XenonToPc          },
    { "-v",                  "Verbose; enables extra compilation messages",               (OptionHandler)Opt_Verbose            }, 
    { "-verboseEntities",    "Includes verbose messages for submodels if '-v' is given",  (OptionHandler)Opt_VerboseEntities    }, 
    { "-onlyEnts",           "Compile doesn't touch triggers, geometry, or lighting",     (OptionHandler)Opt_OnlyEnts           }, 
    { "-sampleScale",        "Scales all lightmaps; 2 doubles pixel size, 0.5 halves it", (OptionHandler)Opt_sampleScale        },
    { "-blockSize",          "Grid size for regular BSP splits; 0 uses largest possible", (OptionHandler)Opt_blockSize          }, 
    { "-subdivisions",       "Divides all geometry on a grid; only works for small maps", (OptionHandler)Opt_subdivisions       }, 
    { "-noSubdivide",        "Ignores the 'tessSize' setting in all materials",           (OptionHandler)Opt_NoSubdivide        }, 
    { "-brushSmoothAngle",   "Smooth lighting at brush edges at angles less than this",   (OptionHandler)Opt_brushSmoothAngle   }, 
    { "-curveSmoothAngle",   "Smooth lighting at curve edges at angles less than this",   (OptionHandler)Opt_curveSmoothAngle   }, 
    { "-terrainSmoothAngle", "Smooth lighting at terrain edges at angles less than this", (OptionHandler)Opt_terrainSmoothAngle }, 
    { "-loadFrom",           "Reads this map instead, but still writes to <mapfile>",     (OptionHandler)Opt_loadFrom           }, 
    { "-noWater",            "Ignores all water brushes",                                 (OptionHandler)Opt_NoWater            }, 
    { "-noCurves",           "Ignores all patch and terrain geometry",                    (OptionHandler)Opt_NoCurves           }, 
    { "-noDetail",           "Ignores all detail brushes",                                (OptionHandler)Opt_NoDetail           }, 
    { "-fullDetail",         "Turns all detail brushes into structural brushes",          (OptionHandler)Opt_FullDetail         }, 
    { "-leakTest",           "Quits immediately if the map leaked",                       (OptionHandler)Opt_LeakTest           }, 
    { "-brushMethod",        "Brush optimization method (players/bullets/all/none)",      (OptionHandler)Opt_brushMethod        },  
    { "-expandPlayer",       "Writes a map for Radiant to see player-to-brush collision", (OptionHandler)Opt_ExpandPlayer       }, 
    { "-expandBullet",       "Writes a map for Radiant to see bullet-to-brush collision", (OptionHandler)Opt_ExpandBullet       }, 
    { "-debugPortals",       "Writes a _portals.map showing portal/structural geometry",  (OptionHandler)Opt_DebugPortals       }, 
    { "-noReorderTris",      "Disables reordering of optimized triangles for T&L cache",  (OptionHandler)Opt_NoReorderTris      }
};


int          useOptimizedSplit = 0;
int          testExpand = 0;
int          byteswapMode = 0;
PlatformEntry_t *g_sourcePlatform = 0;
float        blockSize = DEFAULT_BLOCK_SIZE;
int          brushMethod = 2;
int          fulldetail;
int          entity_num;
char         g_bspSwapPath[MAX_OS_PATH];
char         tempsource[MAX_OS_PATH];
char         name[MAX_OS_PATH];
int          onlyents;
char         source[MAX_OS_PATH];
int          leaktest;
int          nofill;
int          noCurveBrushes;
int          nodetail;
int          nosubdivide;
int          nowater;
int          reorderTris = 1;
int          verboseentities;


/*
================
ProcessWorldModel

Build BSP tree for worldspawn entity (entity 0).
================
*/
void ProcessWorldModel(void)
{
  bspface_t *faces;
  tree_t *tree;
  bspface_t *detailFaces;
  int leaked;

  BeginModel();
  entities[0].firstDrawSurf = 0;
  OpenDebugFile();
  ProcessEntityPatches(entities);
  PatchMapDrawSurfs(entities);

  faces = MakeStructuralBspFaceList(entities[0].brushes);
  tree = FaceBSP(faces);
  MakeTreePortals(tree);
  FilterStructuralBrushesIntoTree(entities, tree);

  if ( FloodEntities(tree) )
  {
    /* no leak — rebuild tree with detail brushes */
    FillOutside(tree->headnode);
    ClipSidesIntoTree(entities, tree);
    detailFaces = MakeVisibleBspFaceList(entities[0].brushes);
    FreeTree(tree);
    tree = FaceBSP(detailFaces);
    MakeTreePortals(tree);
    FilterStructuralBrushesIntoTree(entities, tree);
    leaked = 0;
  }
  else
  {
    /* leak detected */
    _printf("**********************\n");
    _printf("******* leaked *******\n");
    _printf("**********************\n");
    LeakFile(tree);
    if ( leaktest )
    {
      _printf("--- MAP LEAKED, ABORTING LEAKTEST ---\n");
      exit(0);
    }
    leaked = 1;
    ClipSidesIntoTree(entities, tree);
  }

  /* portalize */
  CloseDebugFile();
  PortalizeWorld(entities[0].brushes, tree, leaked);
  NumberClusters(tree);
  if ( !leaked )
    WritePortalFile(tree);
  FloodAreas(tree);

  /* detail brushes and draw surfaces */
  FilterDetailBrushesIntoTree(entities, tree);
  if ( !nosubdivide )
    SubdivideDrawSurfs(entities, tree);
  AllocateLightmaps(entities);
  EmitDrawSurfaces(entities, tree);
  EmitLeafBrushes(entities, tree);
  AddBrushNeighborBevels(entities, tree);

  EndModel(tree->headnode);
  FreeTree(tree);

  if ( testExpand )
    TestExpandBrushes();
}

/*
================
ProcessSubModel

Build BSP for a non-worldspawn entity (submodel).
================
*/
void ProcessSubModel(void)
{
  entity_t *e;
  node_t *node;
  bspbrush_t *brush, *bc;
  tree_t *tree;

  BeginModel();
  e = &entities[entity_num];
  e->firstDrawSurf = numMapDrawSurfs;
  ProcessEntityPatches(e);
  PatchMapDrawSurfs(e);

  /* copy all brushes into a single leaf node */
  node = AllocNode();
  node->planenum = PLANENUM_LEAF;
  for ( brush = e->brushes; brush; brush = brush->next )
  {
    bc = CopyBrush(brush);
    bc->next = node->brushlist;
    node->brushlist = bc;
  }

  /* emit draw surfaces */
  tree = AllocTree();
  tree->headnode = node;
  ClipSidesIntoTree(e, tree);
  if ( !nosubdivide )
    SubdivideDrawSurfs(e, tree);
  AllocateLightmaps(e);
  EmitDrawSurfaces(e, tree);
  EmitLeafBrushes(e, tree);
  AddBrushNeighborBevels(e, tree);

  EndModel(node);
  FreeTree(tree);
}

/*
================
ProcessModels

Emit BSP data for all entities.
================
*/
void ProcessModels(void)
{
  int savedVerbose;
  entity_t *ent;

  savedVerbose = verbose;

  for ( entity_num = 0; entity_num < num_entities; entity_num++ )
  {
    ent = &entities[entity_num];

    /* only process entities that have geometry */
    if ( ent->brushes || ent->patches )
    {
      qprintf("############### model %i ###############\n", nummodels);

      if ( !entity_num )
        ProcessWorldModel();
      else
        ProcessSubModel();

      if ( !verboseentities )
        verbose = 0;
    }
  }

  verbose = savedVerbose;
}

static void BSP_SetFileExtensions(void);

/*
================
Com_Error

Error reporting with severity level.
================
*/
void Com_Error(int errorLevel, char *fmt, ...)
{
  char buffer[MAX_STRING_CHARS];
  va_list args;

  va_start(args, fmt);
  vsprintf(buffer, fmt, args);
  va_end(args);
  _printf(buffer);
}

/* empty in retail, original name unknown */
void UNNAMED_00406db0(void)
{
}

/*
================
FS_Startup_Simple

Initializes the filesystem with default base paths.
================
*/
void FS_Startup_Simple()
{
  InitFilesystem(qdir, "", "");
}

/*
================
Bspinfo

Print BSP file statistics for one or more map files.
================
*/
void Bspinfo(int argc, const char **argv)
{
  int i;
  char *ext;
  FILE *fp;
  int fileSize;

  if ( argc < 1 )
  {
    _printf("No files to dump info for.\n");
    return;
  }

  Swap_Init();

  /* dump info for each bsp file */
  for ( i = 0; i < argc; i++ )
  {
    _printf("---------------------\n");
    StripExtension((char *)argv[i]);
    SetBSPFileExtensions("d3d");
    strcpy(source, argv[i]);
    ext = GetBSPFileExtension();
    DefaultExtension(source, ext);

    /* load and print sizes */
    fp = fopen(source, "rb");
    if ( fp )
    {
      fileSize = Q_filelength(fp);
      fclose(fp);
      _printf("%s: %i\n", source, fileSize);
      LoadBSPFile(source);
      PrintBSPFileSizes(fileSize);
      _printf("---------------------\n");
    }
    else
    {
      Error("no bsp files with name '%s'\n", argv[i]);
    }
  }
}

/*
================
OnlyEnts

Re-emit entity data without recompiling BSP geometry.
================
*/
void OnlyEnts(void)
{
  char *ext;
  char bspPath[MAX_OS_PATH];

  ext = GetBSPFileExtension();
  sprintf(bspPath, "%s%s", source, ext);

  /* load existing bsp, re-parse entities, write back */
  LoadBSPFile(bspPath);
  num_entities = 0;
  LoadMapFile(name);
  SetModelNumbers();
  ProcessCoronaLights();
  UnparseEntitiesWithOrigins();
#line 383
  Assert( targetPlatform );
  WriteBSPFile(bspPath, targetPlatform->bigEndian);
}

/*
================
Com_FatalError

Error handler, prints error and exits.
================
*/
void Com_FatalError(const char *fmt, va_list args)
{
  vprintf(fmt, args);
  _printf("\r\n");
  exit(1);
}

static void BSP_InitErrorHandler(void)
{
  SetErrorHandler(Com_FatalError);
}

/*
================
ParseSmoothAngle

Parse angle string and convert to cosine threshold for smooth shading.
================
*/
float ParseSmoothAngle(char *str, const char *optionName)
{
  float angle;
  float result;

  angle = atof(str);

  if ( angle <= 0.0f )
  {
    /* zero or negative = no smoothing */
    printf("%s = 0\n", optionName);
    return 1.0f;
  }

  if ( angle >= 180.0f )
  {
    /* 180+ degrees = smooth everything */
    printf("%s = 180\n", optionName);
    return 1.0f;
  }

  /* convert angle to cosine threshold with small bias */
  printf("%s = %g\n", optionName, angle);
  result = (float)cos(angle * (float)DEG2RAD) - (float)PLANESIDE_EPSILON_F;
  if ( 0.0f > result )
    return 0.0f;
  return result;
}

static void BSP_SetFileExtensions(void)
{
  SetBSPFileExtensions("d3d");
}

/*
================
BSP_SetTargetPlatform

Set BSP file extensions based on target platform.
MUST NOT be inlined — original is standalone function.
================
*/
void BSP_SetTargetPlatform()
{
#line 445
  Assert( targetPlatform );

  /* PC and Xenon both use d3d extensions */
  switch ( targetPlatform->platformId )
  {
  case PLATFORM_XENON:
    BSP_SetFileExtensions();
    break;
  case PLATFORM_PC:
    BSP_SetFileExtensions();
    break;
  default:
#line 457
    AssertFailFatal( "unhandled case" );
    break;
  }
}

/*
================
BSP_ByteSwap

Byte-swap a BSP file between PC and Xenon formats
================
*/
static int BSP_ByteSwap(const CHAR *basePath)
{
  BSP_SetFileExtensions();
  CreatePathFromMaps(basePath);
  InitFilesystem(qdir, "", "");

  /* build source path */
  strcpy(source, ExpandArg(basePath));
  StripExtension(source);
  strcat(source, GetBSPFileExtension());

  /* build target path with swapped platform directory */
  strcpy(g_bspSwapPath, source);
  ReplacePathComponent(g_bspSwapPath, (char *)g_sourcePlatform->basePath, targetPlatform->basePath);

  printf("\nByte swapping: \n");
  printf("\t %s -> \n", source);
  printf("\t %s \n", g_bspSwapPath);
  LoadAndWriteBSPFile(source, g_bspSwapPath, targetPlatform->bigEndian);
  return 0;
}

/*
================
Opt_OnlyEnts

Enable -onlyEnts mode.
================
*/
int Opt_OnlyEnts()
{
  _printf("onlyents = true\n");
  onlyents = 1;
  return 1;
}

/*
================
Opt_Verbose
================
*/
int Opt_Verbose()
{
  verbose = 1;
  return 1;
}

/*
================
Opt_VerboseEntities
================
*/
int Opt_VerboseEntities()
{
  _printf("verboseentities = true\n");
  verboseentities = 1;
  return 1;
}

/*
================
Opt_NoWater
================
*/
int Opt_NoWater()
{
  _printf("nowater = true\n");
  nowater = 1;
  return 1;
}

/*
================
Opt_NoCurves
================
*/
int Opt_NoCurves()
{
  _printf("nocurves = true\n");
  noCurveBrushes = 1;
  return 1;
}

/*
================
Opt_NoDetail
================
*/
int Opt_NoDetail()
{
  _printf("nodetail = true\n");
  nodetail = 1;
  return 1;
}

/*
================
Opt_FullDetail
================
*/
int Opt_FullDetail()
{
  _printf("fulldetail = true\n");
  fulldetail = 1;
  return 1;
}

/*
================
Opt_NoSubdivide
================
*/
int Opt_NoSubdivide()
{
  _printf("nosubdivide = true\n");
  nosubdivide = 1;
  return 1;
}

/*
================
Opt_LeakTest
================
*/
int Opt_LeakTest()
{
  _printf("leaktest = true\n");
  leaktest = 1;
  return 1;
}

/*
================
Opt_ExpandPlayer
================
*/
int Opt_ExpandPlayer()
{
  _printf("Writing expanded.map for player collision.\n");
  testExpand = 1;
  return 1;
}

/*
================
Opt_ExpandBullet
================
*/
int Opt_ExpandBullet()
{
  _printf("Writing expanded.map for bullet collision.\n");
  testExpand = 2;
  return 1;
}

/*
================
Opt_DebugPortals
================
*/
int Opt_DebugPortals()
{
  debugPortals = 1;
  return 1;
}

/*
================
Opt_NoReorderTris
================
*/
int Opt_NoReorderTris()
{
  reorderTris = 0;
  return 1;
}

/*
================
Opt_PcToXenon
================
*/
int Opt_PcToXenon()
{
  byteswapMode = 1;
  g_sourcePlatform = GetPlatformById(PLATFORM_PC);
  targetPlatform = GetPlatformById(PLATFORM_XENON);
  return 1;
}

/*
================
Opt_XenonToPc
================
*/
int Opt_XenonToPc()
{
  byteswapMode = 1;
  g_sourcePlatform = GetPlatformById(PLATFORM_XENON);
  targetPlatform = GetPlatformById(PLATFORM_PC);
  return 1;
}

/*
================
PrintUsage

Print the usage text and quit.
================
*/
void PrintUsage(void)
{
  unsigned int i;

  _printf("USAGE: cod2map [options] mapname, where options are 0 or more of the following.\n");
  _printf("Options ignore capitalization; it is only present in the list for clarity.\n");
  for ( i = 0; i < 24; i++ )
    _printf("%-20s %s\n", optionsTable[i].name, optionsTable[i].description);
  exit(-1);
}

/*
================
ParseBSPOption

Look up a command-line option in the options table and call its handler
================
*/
static int ParseBSPOption(int argc, const char **argv)
{
  unsigned int i;

  for (i = 0; i < 24; i++)
  {
    if (stricmp(*argv, optionsTable[i].name) == 0)
      return optionsTable[i].handler(argc, argv);
  }

  _printf("\n\nUnknown argument '%s'\n\n", *argv);
  PrintUsage();
  return 0;
}

/*
================
ProcessBSPArguments

Iterate through command-line arguments and process each BSP option
================
*/
static void ProcessBSPArguments(int argc, const char **argv)
{
  int i;
  int argsUsed;

  /* consume arguments left to right */
  for ( i = argc; i > 0; argv += argsUsed )
  {
    argsUsed = ParseBSPOption(i, argv);

    /* handler must consume at least one argument */
#line 806
    AssertFatalMsg( argsUsed > 0, va("%i:%s", argsUsed, *argv) );
    i -= argsUsed;
  }
}

/*
================
main

Entry point — parse arguments, initialize subsystems, run BSP compilation.
================
*/
int main(int argc, const char **argv, const char **envp)
{
  double startTime, endTime;
  char *prtExt;
  char buf[MAX_OS_PATH];

  _printf("CoD2Map v1.1 (c) 2002 Id Software Inc. / Infinity Ward\n");

  BSP_InitErrorHandler();
  TrisTestWindingBin();

  if ( argc < 2 )
    PrintUsage();

  /* handle -info and -vis modes */
  if ( !strcmp(argv[1], "-info") )
  {
    Bspinfo(argc - 2, argv + 2);
    return 0;
  }
  if ( !strcmp(argv[1], "-vis") )
  {
    VisMain(argc - 1, argv + 1);
    return 0;
  }

  /* parse options and start BSP compilation */
  _printf("---- cod2map ----\n");
  tempsource[0] = 0;
  ProcessBSPArguments(argc - 2, argv + 1);
  startTime = I_FloatTime();
  ThreadSetDefault();

  if ( byteswapMode )
    return BSP_ByteSwap(argv[argc - 1]);

  if ( !ValidatePlatformSet() )
    return 0;

  BSP_SetTargetPlatform();
  CreatePathFromMaps(argv[argc - 1]);
  FS_Startup_Simple();

  /* set up output paths */
  strcpy(source, ExpandArg(argv[argc - 1]));
  StripExtension(source);

  /* remove stale output files */
  prtExt = GetPRTFileExtension();
  sprintf(buf, "%s%s", source, prtExt);
  remove(buf);
  sprintf(buf, "%s.lin", source);
  remove(buf);

  /* determine source map file */
  strcpy(name, ExpandArg(argv[argc - 1]));
  if ( strcmp(&name[strlen(name) - 4], ".reg") )
  {
    sprintf(buf, "%s.reg", source);
    remove(buf);
    DefaultExtension(name, ".map");
  }

  if ( onlyents )
  {
    OnlyEnts();
    return 0;
  }

  /* BSP compilation pipeline */
  if ( strlen(tempsource) )
    LoadMapFile(tempsource);
  else
    LoadMapFile(name);

  SetModelNumbers();
  ProcessCoronaLights();
  BeginBSPFile();
  ProcessModels();
  EndBSPFile();

  endTime = I_FloatTime();
  _printf("%5.0f seconds elapsed\n", endTime - startTime);

  return 0;
}

/*
================
Opt_loadFrom

Load map from alternate path.
================
*/
int Opt_loadFrom(int argc, char **argv)
{
  if ( argc < 2 )
    PrintUsage();
  strcpy(tempsource, argv[1]);
  return 2;
}

/*
================
Opt_blockSize

Set BSP block subdivision size.
================
*/
int Opt_blockSize(int argc, char **argv)
{
  if ( argc < 2 )
    PrintUsage();

  blockSize = (float)atof(argv[1]);

  /* clamp minimum */
  if ( blockSize > 0.0f && blockSize <= 64.0f )
    blockSize = 64.0f;

  if ( blockSize <= 0.0f )
  {
    blockSize = 0.0f;
    _printf("blocksize is disabled\n", 0.0);
  }
  else
  {
    _printf("blocksize is %g units\n", blockSize);
  }
  return 2;
}

/*
================
Opt_sampleScale

Set lightmap sample scale factor.
================
*/
int Opt_sampleScale(int argc, char **argv)
{
  float scaleF;

  if ( argc < 2 )
    PrintUsage();

  scaleF = (float)atof(argv[1]);
  if ( scaleF <= 0.0f )
    Error("sampleScale must be > 0");
  sampleScale = 1.0f / scaleF;
  _printf("each lightmap sample will be scaled by %g\n", scaleF);
  return 2;
}

/*
================
Opt_brushSmoothAngle

Set smooth shading angle threshold for brush surfaces.
================
*/
int Opt_brushSmoothAngle(int argc, char **argv)
{
  if ( argc < 2 )
    PrintUsage();
  brushSmoothAngle = ParseSmoothAngle(argv[1], "brushSmoothAngle");
  return 2;
}

/*
================
Opt_curveSmoothAngle

Set smooth shading angle threshold for curve surfaces.
================
*/
int Opt_curveSmoothAngle(int argc, char **argv)
{
  if ( argc < 2 )
    PrintUsage();
  curveSmoothAngle = ParseSmoothAngle(argv[1], "curveSmoothAngle");
  return 2;
}

/*
================
Opt_terrainSmoothAngle

Set smooth shading angle threshold for terrain surfaces.
================
*/
int Opt_terrainSmoothAngle(int argc, char **argv)
{
  if ( argc < 2 )
    PrintUsage();
  terrainSmoothAngle = ParseSmoothAngle(argv[1], "terrainSmoothAngle");
  return 2;
}

/*
================
Opt_subdivisions

Set automatic subdivision tessellation size.
================
*/
int Opt_subdivisions(int argc, char **argv)
{
  if ( argc < 2 )
    PrintUsage();

  g_matExpandRegion.defaultTessSize = (float)atof(argv[1]);
  if ( g_matExpandRegion.defaultTessSize < 0.0f )
    g_matExpandRegion.defaultTessSize = 0.0f;
  else if ( g_matExpandRegion.defaultTessSize != 0.0f )
  {
    _printf("automatically subdividing everything to %g x %g units\n", g_matExpandRegion.defaultTessSize, g_matExpandRegion.defaultTessSize);
    return 2;
  }
  _printf("automatic subdivision disabled\n");
  return 2;
}

/*
================
Opt_brushMethod

Set brush collision method (players, bullets, all, none).
================
*/
int Opt_brushMethod(int argc, char **argv)
{
  unsigned int j;
  unsigned int methodIdx;

  /* brush method lookup table */
  struct { const char *name; int value; } methods[NUM_BRUSH_METHODS];
  methods[0].name = "players";  methods[0].value = 2;
  methods[1].name = "bullets";  methods[1].value = 1;
  methods[2].name = "all";      methods[2].value = -1;
  methods[3].name = "none";     methods[3].value = 0;

  if ( argc < 2 )
    PrintUsage();

  /* find matching method */
  for ( methodIdx = 0; methodIdx < NUM_BRUSH_METHODS; methodIdx++ )
  {
    if ( !I_stricmp(argv[1], methods[methodIdx].name) )
    {
      brushMethod = methods[methodIdx].value;
      return 2;
    }
  }

  _printf("Invalid brush method '%s'.  Valid methods are:\n", argv[1]);
  for ( j = 0; j < 4; j++ )
    _printf("  %s\n", methods[j].name);
  exit(-1);
  return 2;
}

/*
================
HandlePlatformOption

Parse -platform argument and set target platform.
================
*/
int HandlePlatformOption(int argc, char **argv)
{
  if ( argc < 2 )
    PrintUsage();
  SetTargetPlatformByName(argv[1]);
  return 2;
}
