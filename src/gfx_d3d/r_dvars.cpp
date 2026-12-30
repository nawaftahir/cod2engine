#include "gfx.h"

#include <float.h>
#include <limits.h>

const dvar_t *r_ignore;
const dvar_t *r_overbrightBits;
#ifndef GFX_TOOLS
const dvar_t *r_gamma;
const dvar_t *r_ignoreHwGamma;
#endif
const dvar_t *r_textureMode;
const dvar_t *r_anisotropy;
const dvar_t *r_fullbright;
const dvar_t *r_debugShader;
const dvar_t *r_debugEntCounts;
const dvar_t *r_optimize;
const dvar_t *r_optimizeLightmaps;
const dvar_t *r_optimizeXModels;
const dvar_t *r_gpuSync;
const dvar_t *r_multiGpu;
const dvar_t *r_skinCache;
#ifndef GFX_TOOLS
const dvar_t *r_smc_enable;
#endif
const dvar_t *r_lodScale;
const dvar_t *r_lodBias;
const dvar_t *r_znear;
const dvar_t *r_znear_depthhack;
const dvar_t *r_zfar;
const dvar_t *r_fog;
const dvar_t *r_polygonOffsetScale;
const dvar_t *r_polygonOffsetBias;
const dvar_t *r_picmip_manual;
const dvar_t *r_picmip;
const dvar_t *r_picmip_bump;
const dvar_t *r_picmip_spec;
const dvar_t *r_lightMap;
const dvar_t *r_colorMap;
const dvar_t *r_normalMap;
const dvar_t *r_specularMap;
const dvar_t *r_specularColorScale;
const dvar_t *r_cosinePowerMapShift;
const dvar_t *r_showTris;
const dvar_t *r_showTriCounts;
const dvar_t *r_showSurfCounts;
const dvar_t *r_showVertCounts;
const dvar_t *r_xdebug;
const dvar_t *r_railCoreWidth;
const dvar_t *r_vc_makelog;
const dvar_t *r_vc_showlog;
const dvar_t *r_showLightGrid;
const dvar_t *r_showMissingLightGrid;
const dvar_t *r_lightTweakAmbient;
const dvar_t *r_lightTweakDiffuseFraction;
const dvar_t *r_lightTweakSunLight;
const dvar_t *r_lightTweakAmbientColor;
const dvar_t *r_lightTweakSunColor;
const dvar_t *r_lightTweakSunDiffuseColor;
const dvar_t *r_lightTweakSunDirection;
const dvar_t *r_objectiveColorDx7Min;
const dvar_t *r_objectiveColorDx7Max;
const dvar_t *r_logFile;
const dvar_t *r_skipBackEnd;
#ifndef GFX_TOOLS
const dvar_t *r_smp_backend;
const dvar_t *r_smp_backend_allowed;
#endif
const dvar_t *r_norefresh;
const dvar_t *r_swapInterval;
const dvar_t *r_aaAlpha;
const dvar_t *r_aaSamples;
const dvar_t *r_clearColor;
const dvar_t *r_clearColor2;
const dvar_t *r_drawSun;
const dvar_t *r_drawWorld;
const dvar_t *r_drawDecals;
const dvar_t *r_drawEntities;
const dvar_t *r_drawBModels;
const dvar_t *r_drawSModels;
const dvar_t *r_drawXModels;
const dvar_t *r_dlightLimit;
const dvar_t *r_drawPrimCap;
const dvar_t *r_drawPrimFloor;
const dvar_t *r_drawWater;
const dvar_t *r_depthPrepassModels;
const dvar_t *r_lockPvs;
const dvar_t *r_skipPvs;
const dvar_t *r_pvsStats;
const dvar_t *r_portalFineCull;
const dvar_t *r_portalBevels;
const dvar_t *r_portalBevelsOnly;
// original names unknown
const dvar_t *r_unknownDvar87;
const dvar_t *r_singleCell;
const dvar_t *r_portalWalkLimit;
const dvar_t *r_portalMinClipArea;
const dvar_t *r_showPortals;
#ifdef GFX_TOOLS
const dvar_t *r_showAabbTrees;
#endif
const dvar_t *r_showSModelNames;
#ifdef GFX_TOOLS
const dvar_t *r_showCullBModels;
const dvar_t *r_showCullSModels;
const dvar_t *r_showCullXModels;
#endif
const dvar_t *r_mode;
const dvar_t *r_displayRefresh;
const dvar_t *r_showFbColorDebug;
const dvar_t *r_showFloatZDebug;
const dvar_t *r_showGroundLit;
#ifndef GFX_TOOLS
const dvar_t *r_zFeather;
#endif
const dvar_t *r_highLodDist;
const dvar_t *r_mediumLodDist;
const dvar_t *r_lowLodDist;
const dvar_t *r_lowestLodDist;
const dvar_t *r_forceLod;
const dvar_t *sc_enable;
const dvar_t *sc_blur;
const dvar_t *sc_count;
const dvar_t *sc_debugCasterCount;
const dvar_t *sc_debugReceiverCount;
const dvar_t *sc_showOverlay;
const dvar_t *sc_showDebug;
const dvar_t *sc_wantCount;
const dvar_t *sc_wantCountMargin;
const dvar_t *sc_fadeRange;
const dvar_t *sc_shadowInRate;
const dvar_t *sc_shadowOutRate;
const dvar_t *sc_length;
const dvar_t *sc_offscreenCasterLodBias;
const dvar_t *sc_offscreenCasterLodScale;
const dvar_t *r_blur;
const dvar_t *r_distortion;
const dvar_t *r_glow;
const dvar_t *r_glowRadius[2];
const dvar_t *r_glowSkyBleedIntensity[2];
const dvar_t *r_glowBloomIntensity[2];
const dvar_t *r_glowBloomCutoff;
const dvar_t *r_glowBloomDesaturation;
const dvar_t *r_outdoorAwayBias;
const dvar_t *r_outdoorDownBias;
const dvar_t *r_outdoorFeather;
const dvar_t *r_sun_from_dvars;
const dvar_t *r_testTransform;
const dvar_t *r_testFill;
const dvar_t *r_testFillEnable;
const dvar_t *fx_sort;
const dvar_t *vid_xpos;
const dvar_t *vid_ypos;
const dvar_t *developer;
const dvar_t *sv_cheats;
const dvar_t *com_statmon;
const dvar_t *sys_SSE;
const dvar_t *r_sse_skinning;
const dvar_t *r_fullscreen;
const dvar_t *r_monitor;
const dvar_t *r_rendererPreference;
const dvar_t *r_rendererInUse;
const dvar_t *r_aspectRatio;

const char *s_technologyNames[] = { "none", "dx9", "dx7", NULL };
const char *s_aspectRatioNames[] = { "auto", "standard", "wide 16:10", "wide 16:9", NULL };
const char *s_aaAlphaNames[] = { "off", "dither (fast)", "supersample (nice)", NULL };
const char *textureModeNames[] = { "nearest", "linear", "bilinear", "trilinear", "anisotropic", NULL };
const char *xdebugNames[] = { "", "boxes", "axes", "both", NULL };
const char *gpuSyncNames[] = { "off", "beginning", "beforePresent", "adaptive", NULL };
const char *colorMapNames[] = { "Unchanged", "White", "Black", NULL };
const char *normalMapNames[] = { "Unchanged", "Flat", NULL };
const char *fbColorDebugNames[] = { "None", "Screen", "Feedback", NULL };
const char *debugShaderNames[] = { "none", "normal", "basisTangent", "basisBinormal", "basisNormal", NULL };
const char *g_profile_mode_values[] = { "default", NULL };
const char *r_forceLodNames[] = { "high", "medium", "low", "lowest", "none", NULL };

void R_RegisterSunDvars();

void R_RegisterDvars()
{
#line 433
	assert( ri.Dvar_RegisterBool );
	assert( ri.Dvar_RegisterInt );
	assert( ri.Dvar_RegisterFloat );
	assert( ri.Dvar_RegisterString );
	assert( ri.Dvar_RegisterEnum );
	assert( ri.Dvar_RegisterColor );
	assert( ri.Dvar_RegisterVec2 );
	assert( ri.Dvar_RegisterVec3 );
	assert( ri.Dvar_RegisterVec4 );
	R_RegisterSunDvars();
	r_ignore = ri.Dvar_RegisterInt("r_ignore", 0, INT_MIN, INT_MAX, 0x2000);
	r_overbrightBits = ri.Dvar_RegisterInt("r_overbrightBits", 1, 0, 1, 0x2021);
#ifndef GFX_TOOLS
	r_gamma = ri.Dvar_RegisterFloat("r_gamma", 1.0f, 0.5f, 3.0f, 0x2001);
	r_ignoreHwGamma = ri.Dvar_RegisterBool("r_ignorehwgamma", 0, 0x2021);
#endif
	r_textureMode = ri.Dvar_RegisterEnum("r_textureMode", textureModeNames, 2, 0x2001);
	r_anisotropy = ri.Dvar_RegisterInt("r_anisotropy", 8, 2, 16, 0x2001);
	r_fullbright = ri.Dvar_RegisterBool("r_fullbright", 0, 0x2080);
	r_debugShader = ri.Dvar_RegisterEnum("r_debugShader", debugShaderNames, 0, 0x2080);
	r_debugEntCounts = ri.Dvar_RegisterInt("r_debugEntCounts", 0, 0, 2046, 0x2000);
	r_optimize = ri.Dvar_RegisterBool("r_optimize", 1, 0x2020);
	r_optimizeLightmaps = ri.Dvar_RegisterBool("r_optimizeLightmaps", 1, 0x2020);
	r_optimizeXModels = ri.Dvar_RegisterInt("r_optimizeXModels", 100, 0, 1000, 0x2020);
#ifdef GFX_TOOLS
	r_gpuSync = ri.Dvar_RegisterEnum("r_gpuSync", gpuSyncNames, 0, 0x2000);
#else
	r_gpuSync = ri.Dvar_RegisterEnum("r_gpuSync", gpuSyncNames, 3, 0x2000);
#endif
	r_multiGpu = ri.Dvar_RegisterBool("r_multiGpu", 0, 0x2000);
	r_skinCache = ri.Dvar_RegisterBool("r_skinCache", 1, 0x2000);
#ifndef GFX_TOOLS
	r_smc_enable = ri.Dvar_RegisterBool("r_smc_enable", 1, 0x2000);
#endif
#ifdef GFX_TOOLS
	r_lodScale = ri.Dvar_RegisterFloat("r_lodScale", 1.0f, 0.0f, FLT_MAX, 0x2001);
	r_lodBias = ri.Dvar_RegisterFloat("r_lodBias", 0.0f, -FLT_MAX, FLT_MAX, 0x2001);
#else
	r_lodScale = ri.Dvar_RegisterFloat("r_lodScale", 1.0f, 1.0f, 4.0f, 0x2080);
	r_lodBias = ri.Dvar_RegisterFloat("r_lodBias", 0.0f, -1000.0f, 0.0f, 0x2080);
#endif
	r_znear = ri.Dvar_RegisterFloat("r_znear", 4.0f, 0.001f, 16.0f, 0x2080);
	r_znear_depthhack = ri.Dvar_RegisterFloat("r_znear_depthhack", 0.1f, 0.001f, 16.0f, 0x2080);
	r_zfar = ri.Dvar_RegisterFloat("r_zfar", 0.0f, 0.0f, FLT_MAX, 0x2080);
	r_fog = ri.Dvar_RegisterBool("r_fog", 1, 0x2080);
	r_polygonOffsetScale = ri.Dvar_RegisterFloat("r_polygonOffsetScale", -1.0f, -4.0f, 4.0f, 0x2001);
	r_polygonOffsetBias = ri.Dvar_RegisterFloat("r_polygonOffsetBias", -1.0f, -16.0f, 16.0f, 0x2001);
	r_picmip_manual = ri.Dvar_RegisterBool("r_picmip_manual", 0, 0x2001);
	r_picmip = ri.Dvar_RegisterInt("r_picmip", 0, 0, 3, 0x2001);
	r_picmip_bump = ri.Dvar_RegisterInt("r_picmip_bump", 0, 0, 3, 0x2001);
	r_picmip_spec = ri.Dvar_RegisterInt("r_picmip_spec", 0, 0, 3, 0x2001);
	r_lightMap = ri.Dvar_RegisterEnum("r_lightMap", colorMapNames, 0, 0x2080);
	r_colorMap = ri.Dvar_RegisterEnum("r_colorMap", colorMapNames, 0, 0x2080);
	r_normalMap = ri.Dvar_RegisterEnum("r_normalMap", normalMapNames, 0, 0x2080);
	r_specularMap = ri.Dvar_RegisterEnum("r_specularMap", colorMapNames, 0, 0x2080);
#if defined(GFX_TOOLS) || defined(COD2SP)
	r_specularColorScale = ri.Dvar_RegisterFloat("r_specularColorScale", 1.0f, 0.01f, 100.0f, 0x2480);
	r_cosinePowerMapShift = ri.Dvar_RegisterFloat("r_cosinePowerMapShift", 0.0f, -1.0f, 1.0f, 0x2480);
#else
	r_specularColorScale = ri.Dvar_RegisterFloat("r_specularColorScale", 1.0f, 0.01f, 100.0f, 0x2080);
	r_cosinePowerMapShift = ri.Dvar_RegisterFloat("r_cosinePowerMapShift", 0.0f, -1.0f, 1.0f, 0x2080);
#endif
	r_showTris = ri.Dvar_RegisterInt("r_showTris", 0, 0, 2, 0x2080);
	r_showTriCounts = ri.Dvar_RegisterBool("r_showTriCounts", 0, 0x2080);
	r_showSurfCounts = ri.Dvar_RegisterBool("r_showSurfCounts", 0, 0x2080);
	r_showVertCounts = ri.Dvar_RegisterBool("r_showVertCounts", 0, 0x2080);
	r_xdebug = ri.Dvar_RegisterEnum("r_xdebug", xdebugNames, 0, 0x2080);
	r_railCoreWidth = ri.Dvar_RegisterFloat("r_railCoreWidth", 1.0f, 0.0f, 16.0f, 0x2001);
	r_vc_makelog = ri.Dvar_RegisterInt("r_vc_makelog", 0, 0, 2, 0x2020);
	r_vc_showlog = ri.Dvar_RegisterInt("r_vc_showlog", 0, 0, 1024, 0x2000);
	r_showLightGrid = ri.Dvar_RegisterBool("r_showLightGrid", 0, 0x2080);
#ifdef GFX_TOOLS
	r_showMissingLightGrid = ri.Dvar_RegisterBool("r_showMissingLightGrid", 0, 0x2000);
#else
	r_showMissingLightGrid = ri.Dvar_RegisterBool("r_showMissingLightGrid", 0, 0x2080);
#endif
	r_lightTweakAmbient = ri.Dvar_RegisterFloat("r_lightTweakAmbient", 0.1f, 0.0f, 4.0f, 0x2280);
	r_lightTweakDiffuseFraction = ri.Dvar_RegisterFloat("r_lightTweakDiffuseFraction", 0.5f, 0.0f, 1.0f, 0x2280);
	r_lightTweakSunLight = ri.Dvar_RegisterFloat("r_lightTweakSunLight", 1.0f, 0.0f, 4.0f, 0x2280);
	r_lightTweakAmbientColor = ri.Dvar_RegisterColor("r_lightTweakAmbientColor", 1.0f, 0.0f, 0.0f, 1.0f, 0x2280);
	r_lightTweakSunColor = ri.Dvar_RegisterColor("r_lightTweakSunColor", 0.0f, 1.0f, 0.0f, 1.0f, 0x2280);
	r_lightTweakSunDiffuseColor = ri.Dvar_RegisterColor("r_lightTweakSunDiffuseColor", 0.0f, 0.0f, 1.0f, 1.0f, 0x2280);
	r_lightTweakSunDirection = ri.Dvar_RegisterVec3("r_lightTweakSunDirection", 0.0f, 0.0f, 0.0f, -360.0f, 360.0f, 0x2280);
	r_objectiveColorDx7Min = ri.Dvar_RegisterColor("r_objectiveColorDx7Min", 0.55f, 0.38f, 0.0f, 1.0f, 0x2000);
	r_objectiveColorDx7Max = ri.Dvar_RegisterColor("r_objectiveColorDx7Max", 1.0f, 0.7f, 0.2f, 1.0f, 0x2000);
	r_logFile = ri.Dvar_RegisterInt("r_logFile", 0, 0, INT_MAX, 0x2000);
	r_skipBackEnd = ri.Dvar_RegisterBool("r_skipBackEnd", 0, 0x2080);
#ifndef GFX_TOOLS
	r_smp_backend = ri.Dvar_RegisterBool("r_smp_backend", 1, 0x2000);
#endif
	r_norefresh = ri.Dvar_RegisterBool("r_norefresh", 0, 0x2080);
	r_swapInterval = ri.Dvar_RegisterBool("r_swapInterval", 0, 0x2021);
	r_aaAlpha = ri.Dvar_RegisterEnum("r_aaAlpha", s_aaAlphaNames, 1, 0x2001);
	r_aaSamples = ri.Dvar_RegisterInt("r_aaSamples", 1, 1, 4, 0x2021);
	r_clearColor = ri.Dvar_RegisterColor("r_clearColor", 0.0f, 0.0f, 0.0f, 0.0f, 0x2000);
	r_clearColor2 = ri.Dvar_RegisterColor("r_clearColor2", 0.0f, 0.0f, 0.0f, 0.0f, 0x2000);
	r_drawSun = ri.Dvar_RegisterBool("r_drawSun", 1, 0x2001);
	r_drawWorld = ri.Dvar_RegisterBool("r_drawWorld", 1, 0x2080);
	r_drawDecals = ri.Dvar_RegisterBool("r_drawDecals", 1, 0x2080);
	r_drawEntities = ri.Dvar_RegisterBool("r_drawEntities", 1, 0x2080);
	r_drawBModels = ri.Dvar_RegisterBool("r_drawBModels", 1, 0x2080);
	r_drawSModels = ri.Dvar_RegisterBool("r_drawSModels", 1, 0x2080);
	r_drawXModels = ri.Dvar_RegisterBool("r_drawXModels", 1, 0x2080);
	r_dlightLimit = ri.Dvar_RegisterInt("r_dlightLimit", 4, 0, 32, 0x2000);
	r_drawPrimCap = ri.Dvar_RegisterInt("r_drawPrimCap", 0, -1, 10000, 0x2080);
	r_drawPrimFloor = ri.Dvar_RegisterInt("r_drawPrimFloor", 0, 0, 10000, 0x2080);
	r_drawWater = ri.Dvar_RegisterBool("r_drawWater", 1, 0x2080);
	r_depthPrepassModels = ri.Dvar_RegisterBool("r_depthPrepassModels", 0, 0x2000);
	r_lockPvs = ri.Dvar_RegisterBool("r_lockPvs", 0, 0x2080);
	r_skipPvs = ri.Dvar_RegisterBool("r_skipPvs", 0, 0x2080);
	r_pvsStats = ri.Dvar_RegisterBool("r_pvsStats", 0, 0x2000);
	r_portalFineCull = ri.Dvar_RegisterBool("r_portalFineCull", 1, 0x2080);
	r_portalBevels = ri.Dvar_RegisterFloat("r_portalBevels", 0.7f, 0.0f, 1.0f, 0x2001);
	r_portalBevelsOnly = ri.Dvar_RegisterBool("r_portalBevelsOnly", 0, 0x2000);
	r_singleCell = ri.Dvar_RegisterBool("r_singleCell", 0, 0x2080);
	r_portalWalkLimit = ri.Dvar_RegisterInt("r_portalWalkLimit", 0, 0, 100, 0x2080);
	r_portalMinClipArea = ri.Dvar_RegisterFloat("r_portalMinClipArea", 0.02f, 0.0f, 1.0f, 0x2000);
	r_showPortals = ri.Dvar_RegisterInt("r_showPortals", 0, 0, 3, 0x2080);
#ifdef GFX_TOOLS
	r_showAabbTrees = ri.Dvar_RegisterInt("r_showAabbTrees", 0, 0, 2, 0x2080);
#endif
	r_showSModelNames = ri.Dvar_RegisterBool("r_showSModelNames", 0, 0x2080);
#ifdef GFX_TOOLS
	r_showCullBModels = ri.Dvar_RegisterBool("r_showCullBModels", 0, 0x2080);
	r_showCullSModels = ri.Dvar_RegisterBool("r_showCullSModels", 0, 0x2080);
	r_showCullXModels = ri.Dvar_RegisterBool("r_showCullXModels", 0, 0x2080);
#endif
	r_showFbColorDebug = ri.Dvar_RegisterEnum("r_showFbColorDebug", fbColorDebugNames, 0, 0x2080);
	r_showFloatZDebug = ri.Dvar_RegisterBool("r_showFloatZDebug", 0, 0x2080);
	r_showGroundLit = ri.Dvar_RegisterBool("r_showGroundLit", 0, 0x20a0);
#ifndef GFX_TOOLS
	r_zFeather = ri.Dvar_RegisterBool("r_zFeather", 1, 0x2000);
#endif
	r_highLodDist = ri.Dvar_RegisterFloat("r_highLodDist", -1.0f, -1.0f, FLT_MAX, 0x2080);
	r_mediumLodDist = ri.Dvar_RegisterFloat("r_mediumLodDist", -1.0f, -1.0f, FLT_MAX, 0x2080);
	r_lowLodDist = ri.Dvar_RegisterFloat("r_lowLodDist", -1.0f, -1.0f, FLT_MAX, 0x2080);
	r_lowestLodDist = ri.Dvar_RegisterFloat("r_lowestLodDist", -1.0f, -1.0f, FLT_MAX, 0x2080);
	r_forceLod = ri.Dvar_RegisterEnum("r_forceLod", r_forceLodNames, 4, 0x2080);
	sc_enable = ri.Dvar_RegisterBool("sc_enable", 1, 0x2000);
	sc_blur = ri.Dvar_RegisterInt("sc_blur", 2, 0, 4, 0x2080);
	sc_count = ri.Dvar_RegisterInt("sc_count", 24, 0, 24, 0x2080);
	sc_debugCasterCount = ri.Dvar_RegisterInt("sc_debugCasterCount", 24, 0, 24, 0x2080);
	sc_debugReceiverCount = ri.Dvar_RegisterInt("sc_debugReceiverCount", 24, 0, 24, 0x2080);
	sc_showOverlay = ri.Dvar_RegisterBool("sc_showOverlay", 0, 0x2080);
	sc_showDebug = ri.Dvar_RegisterBool("sc_showDebug", 0, 0x2080);
	sc_wantCount = ri.Dvar_RegisterInt("sc_wantCount", 12, 0, 24, 0x2080);
	sc_wantCountMargin = ri.Dvar_RegisterInt("sc_wantCountMargin", 1, 0, 24, 0x2080);
	sc_fadeRange = ri.Dvar_RegisterFloat("sc_fadeRange", 0.25f, 0.0f, 1.0f, 0x2080);
	sc_shadowInRate = ri.Dvar_RegisterFloat("sc_shadowInRate", 2.0f, 0.0f, 20.0f, 0x2080);
	sc_shadowOutRate = ri.Dvar_RegisterFloat("sc_shadowOutRate", 5.0f, 0.0f, 20.0f, 0x2080);
	sc_length = ri.Dvar_RegisterFloat("sc_length", 400.0f, 1.0f, 2000.0f, 0x2080);
	sc_offscreenCasterLodBias = ri.Dvar_RegisterFloat("sc_offscreenCasterLodBias", 0.0f, -FLT_MAX, FLT_MAX, 0x2080);
	sc_offscreenCasterLodScale = ri.Dvar_RegisterFloat("sc_offscreenCasterLodScale", 20.0f, 0.0f, FLT_MAX, 0x2080);
	r_blur = ri.Dvar_RegisterFloat("r_blur", 0.0f, 0.0f, 32.0f, 0x2080);
	r_distortion = ri.Dvar_RegisterBool("r_distortion", 1, 0x2001);
	r_glow = ri.Dvar_RegisterBool("r_glow", 1, 0x2001);
#if defined(GFX_TOOLS) || defined(COD2SP)
	r_glowRadius[0] = ri.Dvar_RegisterFloat("r_glowRadius0", 5.0f, 0.0f, 32.0f, 0x2400);
	r_glowRadius[1] = ri.Dvar_RegisterFloat("r_glowRadius1", 12.0f, 0.0f, 32.0f, 0x2400);
	r_glowSkyBleedIntensity[0] = ri.Dvar_RegisterFloat("r_glowSkyBleedIntensity0", 0.5f, 0.0f, 1.0f, 0x2400);
	r_glowSkyBleedIntensity[1] = ri.Dvar_RegisterFloat("r_glowSkyBleedIntensity1", 0.0f, 0.0f, 1.0f, 0x2400);
	r_glowBloomIntensity[0] = ri.Dvar_RegisterFloat("r_glowBloomIntensity0", 1.0f, 0.0f, 8.0f, 0x2400);
	r_glowBloomIntensity[1] = ri.Dvar_RegisterFloat("r_glowBloomIntensity1", 1.0f, 0.0f, 8.0f, 0x2400);
	r_glowBloomCutoff = ri.Dvar_RegisterFloat("r_glowBloomCutoff", 0.9f, 0.0f, 1.0f, 0x2400);
	r_glowBloomDesaturation = ri.Dvar_RegisterFloat("r_glowBloomDesaturation", 0.75f, 0.0f, 1.0f, 0x2400);
	r_outdoorAwayBias = ri.Dvar_RegisterFloat("r_outdoorAwayBias", 32.0f, -FLT_MAX, FLT_MAX, 0x2400);
	r_outdoorDownBias = ri.Dvar_RegisterFloat("r_outdoorDownBias", 0.0f, -FLT_MAX, FLT_MAX, 0x2400);
	r_outdoorFeather = ri.Dvar_RegisterFloat("r_outdoorFeather", 8.0f, -FLT_MAX, FLT_MAX, 0x2400);
#else
	r_glowRadius[0] = ri.Dvar_RegisterFloat("r_glowRadius0", 5.0f, 0.0f, 32.0f, 0x2000);
	r_glowRadius[1] = ri.Dvar_RegisterFloat("r_glowRadius1", 12.0f, 0.0f, 32.0f, 0x2000);
	r_glowSkyBleedIntensity[0] = ri.Dvar_RegisterFloat("r_glowSkyBleedIntensity0", 0.5f, 0.0f, 1.0f, 0x2000);
	r_glowSkyBleedIntensity[1] = ri.Dvar_RegisterFloat("r_glowSkyBleedIntensity1", 0.0f, 0.0f, 1.0f, 0x2000);
	r_glowBloomIntensity[0] = ri.Dvar_RegisterFloat("r_glowBloomIntensity0", 1.0f, 0.0f, 8.0f, 0x2000);
	r_glowBloomIntensity[1] = ri.Dvar_RegisterFloat("r_glowBloomIntensity1", 1.0f, 0.0f, 8.0f, 0x2000);
	r_glowBloomCutoff = ri.Dvar_RegisterFloat("r_glowBloomCutoff", 0.9f, 0.0f, 1.0f, 0x2000);
	r_glowBloomDesaturation = ri.Dvar_RegisterFloat("r_glowBloomDesaturation", 0.75f, 0.0f, 1.0f, 0x2000);
	r_outdoorAwayBias = ri.Dvar_RegisterFloat("r_outdoorAwayBias", 32.0f, -FLT_MAX, FLT_MAX, 0x2000);
	r_outdoorDownBias = ri.Dvar_RegisterFloat("r_outdoorDownBias", 0.0f, -FLT_MAX, FLT_MAX, 0x2000);
	r_outdoorFeather = ri.Dvar_RegisterFloat("r_outdoorFeather", 8.0f, -FLT_MAX, FLT_MAX, 0x2000);
#endif
	ri.Dvar_SetModified(r_outdoorFeather);
	r_sun_from_dvars = ri.Dvar_RegisterBool("r_sun_from_dvars", 0, 0x2080);
	r_testTransform = ri.Dvar_RegisterInt("r_testTransform", 0, 0, 1, 0x2000);
	r_testFill = ri.Dvar_RegisterInt("r_testFill", 0, 0, 500, 0x2000);
	r_testFillEnable = ri.Dvar_RegisterBool("r_testFillEnable", 0, 0x2020);
	fx_sort = ri.Dvar_RegisterBool("fx_sort", 1, 0x2000);
	vid_xpos = ri.Dvar_RegisterInt("vid_xpos", 3, -4096, 4096, 0x2001);
	vid_ypos = ri.Dvar_RegisterInt("vid_ypos", 22, -4096, 4096, 0x2001);
	developer = ri.Dvar_RegisterInt("developer", 0, 0, 2, 0x2000);
	sv_cheats = ri.Dvar_RegisterBool("sv_cheats", 0, 0x2048);
	com_statmon = ri.Dvar_RegisterBool("com_statmon", 0, 0x2000);
	sys_SSE = ri.Dvar_RegisterBool("sys_SSE", 0, 0x2000);
	r_sse_skinning = ri.Dvar_RegisterBool("r_sse_skinning", 1, 0x2000);
#if defined(GFX_TOOLS) || defined(COD2SP)
	r_fullscreen = ri.Dvar_RegisterBool("r_fullscreen", 1, 0x2021);
#else
	r_fullscreen = ri.Dvar_RegisterBool("r_fullscreen", 1, 0x2040);
#endif
	r_monitor = ri.Dvar_RegisterInt("r_monitor", 0, 0, 8, 0x2021);
	r_rendererPreference = ri.Dvar_RegisterEnum("r_rendererPreference", s_technologyNames, 0, 0x2021);
	r_rendererInUse = ri.Dvar_RegisterEnum("r_rendererInUse", s_technologyNames, 0, 0x2040);
	r_aspectRatio = ri.Dvar_RegisterEnum("r_aspectRatio", s_aspectRatioNames, 0, 0x2021);
}

void R_UnregisterDvars()
{
#line 737
	assert( ri.Dvar_UnregisterSystem );
	ri.Dvar_UnregisterSystem(0x2000);
}

int marker_r_dvars;
