// Engine types the renderer uses: platform, forward declarations and shared structs;
// each module's own types follow in its folder, in this order.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <setjmp.h>
  #define MAX_MSGLEN               0x4000

#define COD2_ALIGNED(n)

struct AntilagClientStore;
struct BreakStatementInfo;
struct BuiltInMaterialTable;
struct CardMemory;
struct CaseStatementInfo;
struct Cloud;
struct CodeConstantSource;
struct CodeSamplerSource;
struct CollisionAabbTree;
union CollisionAabbTreeIndex;
struct CollisionBorder;
struct CollisionEdge;
struct CollisionPartition;
struct CollisionTriangle;
struct CollisionVertex;
struct Console;
struct ContinueStatementInfo;
#ifndef COD2_SDK_TYPES
struct D3DDISPLAYMODE;
#endif
struct DObjAnimMat_s;
struct DObjModel_s;
struct DObjSkelMat_s;
struct DObjTrace_s;
struct DObj_s;
struct DSkel;
struct DSurface_s;
struct DebugGlobals;
struct DiskGfxAabbTree;
struct DiskGfxCell;
struct DiskGfxCullGroup;
struct DiskGfxOccluder;
struct DiskGfxOccluderEdge;
struct DiskGfxPortal;
struct DiskGfxVertex;
struct DiskLeaf;
struct DiskTriangleSoup;
struct DpvsDebug;
struct DpvsPlane;
union DpvsPlaneInfo;
struct DpvsScene;
union DvarLimits;
union DvarValue;
struct DxCapsCheckBits;
struct DxCapsCheckInteger;
struct DxGlobals;
struct DxState;
struct DxStencilDecode;
struct DxTextureOpDecode;
struct DxTextureStageEnums;
struct Effect;
struct FxEffectDef;
struct Emitter;
struct Font_s;
struct FxArchive;
struct FxBoltFrame;
struct FxBoltFramePtr;
struct FxBoltInfo;
struct FxCamera;
struct FxChannelInstance;
struct FxCurve;
struct FxCurveIterator;
struct FxGfxEntity;
struct FxHelper;
struct FxImpactTable;
struct FxMemMgr_Emitter;
struct GfxAabbTree;
struct GfxBackEndData;
struct GfxBackEndLightSettings;
struct GfxBrushModel;
struct GfxBspLoad;
struct GfxCachedShaderText;
struct GfxCell;
struct GfxCellWritable;
struct GfxCmdApplyLatePostEffects;
struct GfxCmdArray;
struct GfxCmdBeginView;
struct GfxCmdBlendSavedScreen;
struct GfxCmdCall;
struct GfxCmdClearScreen;
struct GfxCmdDrawFullScreenColoredQuad;
struct GfxCmdDrawLines;
struct GfxCmdDrawPoints;
struct GfxCmdDrawQuadPic;
struct GfxCmdDrawSprite;
struct GfxCmdDrawSunPostEffects;
struct GfxCmdDrawSurfs;
struct GfxCmdDrawText;
struct GfxCmdDrawTextInSpace;
struct GfxCmdDrawTriangles;
struct GfxCmdHeader;
struct GfxCmdSetClipPlanes;
struct GfxCmdSetLightProperties;
struct GfxCmdSetMaterialColor;
struct GfxCmdSetRenderTarget;
struct GfxCmdSetShadowCookie;
struct GfxCmdSetStencilRefValue;
struct GfxCmdSetViewport;
struct GfxCmdStencilPlanes;
struct GfxCmdStretchPic;
struct GfxCmdStretchPicRotate;
struct GfxCmdStretchRaw;
struct GfxCodeMatrices;
struct GfxCodeMatrix;
union GfxColor;
struct GfxCullGroup;
struct GfxCullGroupDynamic;
struct GfxDebugFrameGlob;
struct GfxDebugPlume;
struct GfxDebugPoly;
struct GfxDrawPrimArgs;
struct GfxDrawSurf;
struct GfxEntity;
struct GfxEntityLighting;
struct GfxFog;
struct GfxGammaRamp;
struct GfxImage;
struct GfxImageFileHeader;
struct GfxImageFilter;
struct GfxImageFilterPass;
struct GfxImageLoadDef;
struct GfxLight;
struct GfxLightDef;
struct GfxLightDir;
struct GfxLightGrid;
struct GfxLightGridColors;
struct GfxLightGridPoint;
struct GfxLightImage;
union GfxLightInfo;
struct GfxLodParms;
struct GfxMarkFragment;
union GfxModel;
struct GfxModelRigidSurface;
struct GfxModelSkinnedSurface;
struct GfxModelSurface;
struct GfxOccluder;
struct GfxOccluderEdge;
struct GfxPointVertex;
struct GfxPortal;
struct GfxPortalWritable;
struct GfxRenderCommandExecState;
struct GfxRenderTarget;
struct GfxSModelCachedVertex;
struct GfxSModelCachedVertexDx7;
struct GfxScene;
struct GfxSceneDef;
struct GfxSceneEntity;
struct GfxSceneModelCellRef;
struct GfxStateOverride;
struct GfxStaticModelDynamic;
struct GfxStaticModelInstance;
struct GfxSurface;
struct GfxSurfaceDynamic;
union GfxTexture;
struct GfxVertex;
struct GfxVertexDx7;
struct GfxViewParms;
struct GfxViewport;
struct GfxWindowParms;
struct GfxWindowTarget;
struct GfxWorld;
struct GfxWorldVertex;
struct GfxWorldVertexData;
struct GfxWorldVertexDx7;
struct Glyph;
struct HDC__;
struct HINSTANCE__;
struct HMONITOR__;
struct HWND__;
struct HashEntry;
#ifndef COD2_SDK_TYPES
struct ID3DXBuffer;
#endif
#ifndef COD2_SDK_TYPES
struct ID3DXConstantTable;
#endif
#ifndef COD2_SDK_TYPES
struct ID3DXInclude;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3D9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DBaseTexture9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DCubeTexture9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DDevice9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DIndexBuffer9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DPixelShader9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DQuery9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DSurface9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DSwapChain9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DTexture9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DVertexBuffer9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DVertexDeclaration9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DVertexShader9;
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DVolumeTexture9;
#endif
#ifndef COD2_SDK_TYPES
struct IUnknown;
#endif
struct ImageList;
struct Image_MemUsage;
struct IncludeClass;
struct ItemKeyHandler;
struct JHUFF_TBL;
struct JQUANT_TBL;
#ifndef COD2_SDK_TYPES
struct LARGE_INTEGER;
#endif
struct LargeLocal;
struct LegacyHacks;
struct Light;
struct Line;
struct MantleAnimTransition;
struct MantleResults;
struct MantleState;
struct Material;
struct MaterialArgumentCodeConst;
union MaterialArgumentDef;
struct MaterialConstantDefObj;
struct MaterialInfo;
struct MaterialMemory;
union MaterialPassArray;
struct MaterialPassDx7;
struct MaterialPassDx9;
struct MaterialShader;
struct MaterialShaderArgument;
union MaterialShaderPtr;
struct MaterialStateMap;
struct MaterialStateMapRule;
struct MaterialStateMapRuleSet;
struct MaterialStreamRouting;
struct MaterialTechnique;
struct MaterialTechniqueSet;
struct MaterialTextureDef;
union MaterialTextureDefInfo;
struct MaterialVertexDeclaration;
struct MaterialWaterDef;
struct MemoryFile;
struct MemoryNode;
struct MenuList;
struct MessageBuffer;
struct MessageLine;
struct MessageWindow;
struct MssSound;
struct MtlStateMapBitGroup;
struct MtlStateMapBitName;
struct MtlTextureFunctionDx7;
struct NetField;
struct ObjectInfo;
struct OpcodeLookup;
struct OrientedParticle;
struct OutdoorGlob;
struct ParseThreadInfo;
struct Particle;
struct PassOptionDx7;
struct Picmip;
struct PointLightPartition;
struct PortalHeapNode;
struct PrecacheEntry;
struct RefString;
struct SaveSourceBufferInfo;
struct Scr_SourcePos_t;
struct ShaderConstantRouting;
struct ShadowCandidate;
struct ShadowCookie;
struct ShadowCookieGlob;
struct ShadowCookieList;
struct SkinBuffers;
struct SkinRigidXModelCmd;
struct SkinXModelCmd;
struct SndCurve;
struct SoundFile;
struct SourceBufferInfo;
struct SourceLookup;
struct SpawnVar;
struct SunFlareDynamic;
struct SunLightParseParams;
struct Tail;
struct ThreadDebugInfo;
struct TraceCheckCount;
struct TraceExtents;
struct TraceThreadInfo;
struct Variable;
struct VariableCompileValue;
struct VariableStackBuffer;
union VariableUnion;
struct VariableValueInternal;
struct VariableValue_s;
struct VoicePacket_t;
struct WaterGlob;
struct WaterWritable;
struct WaveletDecode;
struct WaveletHuffmanDecode;
struct WeaponDef;
struct Window;
struct XAnimCalcAnimInfo;
struct XAnimDeltaPart;
struct XAnimDeltaPartQuat;
union XAnimDeltaPartQuatData;
struct XAnimDeltaPartQuatDataFrames;
struct XAnimDeltaPartTrans;
union XAnimDeltaPartTransData;
struct XAnimDeltaPartTransFrames;
union XAnimDynamicIndices;
struct XAnimEntry;
struct XAnimInfo;
struct XAnimNotifyInfo;
struct XAnimNotify_s;
struct XAnimParent;
struct XAnimPart;
struct XAnimPartQuat;
union XAnimPartQuatData;
struct XAnimPartQuatDataFrames;
union XAnimPartQuatFrames;
struct XAnimPartTrans;
union XAnimPartTransData;
struct XAnimPartTransFrames;
struct XAnimParts_s;
struct XAnimSimpleRotPos;
struct XAnimState;
struct XAnimTime;
struct XAnimToXModel;
struct XAnimTree_s;
typedef struct XAnimTree_s XAnimTree;
struct XAnim_s;
union XAssetHeader;
struct XBlendInfo_s;
struct XBoneHierarchy;
struct XBoneInfo_s;
struct XModel;
struct XModelCollSurf_s;
struct XModelCollTri_s;
struct XModelConfig;
struct XModelConfigEntry;
struct XModelLodInfo;
struct XModelParts_s;
struct XModelSurfs_s;
struct XRigidSurface;
struct XSurface_s;
struct XVertexBuffer;
struct XVertexInfo_s;
struct _AILSOUNDINFO;
struct _D3DADAPTER_IDENTIFIER9;
struct _D3DCAPS9;
struct _D3DCOLORVALUE;
struct _D3DLIGHT9;
struct _D3DLOCKED_BOX;
struct _D3DLOCKED_RECT;
struct _D3DMATERIAL9;
struct _D3DMATRIX;
struct _D3DPRESENT_PARAMETERS_;
struct _D3DPSHADERCAPS2_0;
struct _D3DRECT;
struct _D3DSURFACE_DESC;
struct _D3DVECTOR;
struct _D3DVERTEXELEMENT9;
struct _D3DVIEWPORT9;
struct _D3DVOLUME_DESC;
struct _D3DVSHADERCAPS2_0;
struct _D3DXMACRO;
struct _D3DXSHADER_CONSTANTINFO;
struct _D3DXSHADER_CONSTANTTABLE;
struct _D3DXSHADER_TYPEINFO;
struct _DDSCAPS2;
struct _GUID;
struct animScriptCommand_t;
struct animScriptCondition_t;
struct animScriptData_t;
struct animScriptItem_t;
struct animScript_t;
struct animStringItem_t;
struct animation_s;
struct archivedEntityShared_t;
struct archivedEntity_s;
struct archivedSnapshot_s;
struct areaParms_t;
struct backing_store_struct;
struct bgs_s;
struct bitread_perm_state;
struct bitread_working_state;
struct box;
struct cLeafBrushNodeChildren_t;
union cLeafBrushNodeData_t;
struct cLeafBrushNodeLeaf_t;
struct cLeafBrushNode_s;
struct cLeaf_t;
struct cNode_t;
struct cStaticModelWritable;
struct cStaticModel_s;
struct c_derived_tbl;
struct cachedClient_s;
struct cachedSnapshot_t;
struct cbrush_t;
struct cbrushside_t;
struct centity_s;
struct challenge_t;
struct clientConnection_t;
struct clientDebug_t;
struct clientInfo_s;
struct clientLogo_t;
struct clientSession_t;
struct clientSnapshot_t;
struct clientState_s;
struct clientStatic_t;
struct client_s;
struct clipMap_t;
struct cm_world_t;
struct cmodel_t;
struct columnInfo_s;
struct com_parse_mark_t;
struct complex_s;
struct controller_info_t;
struct corpseInfo_t;
struct corpse_ent_t;
struct cplane_s;
struct cspField_t;
struct d_derived_tbl;
struct dheader_s;
struct directory_t;
struct dmaterial_t;
struct dvar_s;
struct editFieldDef_s;
struct entityHandler_t;
struct entityShared_t;
struct entityState_s;
struct field_t;
struct fileData_s;
struct fileHandleData_t;
struct fileInPack_s;
struct file_in_zip_read_info_s;
struct function_frame_t;
struct function_stack_t;
struct gameTypeScript_t;
struct game_hudelem_field_t;
struct game_hudelem_s;
struct gclient_s;
struct gentity_s;
struct gitem_s;
struct grenade_ent_t;
union hudelem_color_t;
struct hudelem_s;
struct huff_entropy_decoder;
struct huff_entropy_encoder;
struct huff_t;
struct huffman_t;
struct hunkHeader_t;
struct hunkUsed_t;
struct inflate_blocks_state;
struct inflate_codes_state;
struct inflate_huft_s;
struct infoParm_t;
struct internal_state;
union itemDefData_t;
struct itemDef_s;
struct item_ent_t;
struct jpeg_alloc;
struct jpeg_c_coef_controller;
struct jpeg_c_main_controller;
struct jpeg_c_prep_controller;
struct jpeg_color_converter;
struct jpeg_color_deconverter;
struct jpeg_color_quantizer;
struct jpeg_common_struct;
struct jpeg_comp_master;
struct jpeg_component_info;
struct jpeg_compress_struct;
struct jpeg_d_coef_controller;
struct jpeg_d_main_controller;
struct jpeg_d_post_controller;
struct jpeg_decomp_master;
struct jpeg_decompress_struct;
struct jpeg_destination_mgr;
struct jpeg_downsampler;
struct jpeg_entropy_decoder;
struct jpeg_entropy_encoder;
struct jpeg_error_mgr;
struct jpeg_forward_dct;
struct jpeg_input_controller;
struct jpeg_inverse_dct;
struct jpeg_marker_reader;
struct jpeg_marker_struct;
struct jpeg_marker_writer;
struct jpeg_memory_mgr;
struct jpeg_progress_mgr;
struct jpeg_scan_info;
struct jpeg_source_mgr;
struct jpeg_upsampler;
struct jvirt_barray_control;
struct jvirt_sarray_control;
union large_pool_struct;
struct leafList_s;
struct lerpFrame_t;
struct level_locals_t;
struct listBoxDef_s;
struct loadAnim_t;
struct locTraceWork_t;
struct lump_t;
struct menuDef_t;
union mnode_info_t;
struct mnode_leaf_t;
struct mnode_node_t;
struct mnode_t;
struct moveclip_t;
struct mover_ent_t;
struct msg_t;
struct multiDef_s;
struct my_coef_controller;
struct my_color_converter;
struct my_color_deconverter;
struct my_comp_master;
struct my_cquantizer;
struct my_decomp_master;
struct my_destination_mgr;
struct my_downsampler;
struct my_fdct_controller;
struct my_idct_controller;
struct my_input_controller;
struct my_main_controller;
struct my_marker_reader;
struct my_marker_writer;
struct my_memory_mgr;
struct my_post_controller;
struct my_prep_controller;
struct my_upsampler;
struct netProfileInfo_s;
struct netProfilePacket_t;
struct netProfileStream_t;
struct netadr_t;
struct netchan_t;
struct nodetype;
struct objective_t;
struct pack_t;
struct parseInfo_t;
struct pc_token_s;
struct phuff_entropy_decoder;
struct phuff_entropy_encoder;
struct playerState_s;
struct playerTeamState_t;
struct pml_t;
struct pmoveHandler_t;
struct pmove_t;
struct pointtrace_t;
union qfile_gus;
struct qfile_us;
struct qtime_s;
struct r_backEndGlobals_t;
struct r_global_permanent_t;
struct r_globals_load_t;
struct r_globals_t;
struct r_ib_state_t;
struct r_lightmapGroup_t;
struct r_lightmapMerge_t;
struct r_vb_state_t;
struct rectDef_s;
struct refdef_s;
struct refimport_t;
struct savable_state;
struct scrAnimGlob_t;
struct scrAnimPub_t;
struct scrCompileGlob_t;
struct scrCompilePub_t;
struct scrMemTreeGlob_t;
struct scrMemTreePub_t;
struct scrParserGlob_t;
struct scrParserPub_t;
struct scrStringGlob_t;
struct scrVarGlob_t;
struct scrVarPub_t;
struct scrVmGlob_t;
struct scrVmPub_t;
struct scr_anim_s;
struct scr_animtree_t;
struct scr_block_s;
struct scr_classStruct_t;
struct scr_const_t;
struct scr_data_t;
struct scr_entref_t;
struct scr_localVar_t;
struct searchpath_s;
struct serverInfo_t;
struct serverStatic_t;
struct server_t;
struct sightclip_t;
struct sightpointtrace_t;
union small_pool_struct;
struct snapshotEntityNumbers_t;
struct snd_alias_list_s;
struct snd_alias_t;
struct spawn_t;
struct srfPoly_t;
struct srfTriangles_t;
struct staticmodeltrace_t;
struct stream_dest_info_t;
struct stream_source_info_t;
struct stype_t;
struct sunflare_t;
struct svEntity_s;
union sval_u;
struct svscmd_info_t;
struct sysEvent_t;
struct tagInfo_s;
struct tagPOINT;
struct tagRECT;
struct tempBanSlot_t;
struct tm_unz_s;
struct trDebugLine_t;
struct trDebugString_t;
struct trStatistics_t;
struct trXSkin_t;
struct traceWork_t;
struct trace_t;
struct trajectory_t;
struct trigger_ent_t;
struct trigger_info_t;
struct turretInfo_s;
struct unz_file_info_internal_s;
struct unz_file_info_s;
struct unz_global_info_s;
struct unz_s;
struct useList_t;
struct usercmd_s;
struct va_info_t;
struct vidConfig_t;
struct viewLerpWaypoint_s;
struct viewState_t;
struct water_t;
struct weaponParms;
struct weaponState_t;
struct working_state;
struct worldContents_s;
struct worldSector_s;
struct worldTree_s;
struct z_stream_s;

#define COD2_ASSERT_FIELD(T, field, off)      typedef char cod2_off_assert[(offsetof(T, field) == (off)) ? 1 : -1]
#define COD2_ASSERT_SIZE(T, size)      typedef char cod2_size_assert[(sizeof(T) == (size)) ? 1 : -1]
#ifndef COD2_SDK_TYPES
typedef int BOOL;
#endif
#ifndef COD2_SDK_TYPES
typedef unsigned char byte;
#endif
typedef unsigned short word;
typedef unsigned int dword;
typedef int qboolean;
struct orientation_t {
    float origin[3];
    float axis[3][3];
};
enum CubemapShot {
    CUBEMAPSHOT_NONE = 0,
    CUBEMAPSHOT_UP = 1,
    CUBEMAPSHOT_DOWN = 2,
    CUBEMAPSHOT_LEFT = 3,
    CUBEMAPSHOT_RIGHT = 4,
    CUBEMAPSHOT_FRONT = 5,
    CUBEMAPSHOT_BACK = 6,
    CUBEMAPSHOT_COUNT = 7
};
#ifndef COD2_SDK_TYPES
enum D3DDEVTYPE {
    D3DDEVTYPE_HAL = 1,
    D3DDEVTYPE_REF = 2,
    D3DDEVTYPE_SW = 3,
    D3DDEVTYPE_NULLREF = 4,
    D3DDEVTYPE_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DFOGMODE {
    D3DFOG_NONE = 0,
    D3DFOG_EXP = 1,
    D3DFOG_EXP2 = 2,
    D3DFOG_LINEAR = 3,
    D3DFOG_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DMULTISAMPLE_TYPE {
    D3DMULTISAMPLE_NONE = 0,
    D3DMULTISAMPLE_NONMASKABLE = 1,
    D3DMULTISAMPLE_2_SAMPLES = 2,
    D3DMULTISAMPLE_3_SAMPLES = 3,
    D3DMULTISAMPLE_4_SAMPLES = 4,
    D3DMULTISAMPLE_5_SAMPLES = 5,
    D3DMULTISAMPLE_6_SAMPLES = 6,
    D3DMULTISAMPLE_7_SAMPLES = 7,
    D3DMULTISAMPLE_8_SAMPLES = 8,
    D3DMULTISAMPLE_9_SAMPLES = 9,
    D3DMULTISAMPLE_10_SAMPLES = 10,
    D3DMULTISAMPLE_11_SAMPLES = 11,
    D3DMULTISAMPLE_12_SAMPLES = 12,
    D3DMULTISAMPLE_13_SAMPLES = 13,
    D3DMULTISAMPLE_14_SAMPLES = 14,
    D3DMULTISAMPLE_15_SAMPLES = 15,
    D3DMULTISAMPLE_16_SAMPLES = 16,
    D3DMULTISAMPLE_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DRENDERSTATETYPE {
    D3DRS_ZENABLE = 7,
    D3DRS_FILLMODE = 8,
    D3DRS_SHADEMODE = 9,
    D3DRS_ZWRITEENABLE = 14,
    D3DRS_ALPHATESTENABLE = 15,
    D3DRS_LASTPIXEL = 16,
    D3DRS_SRCBLEND = 19,
    D3DRS_DESTBLEND = 20,
    D3DRS_CULLMODE = 22,
    D3DRS_ZFUNC = 23,
    D3DRS_ALPHAREF = 24,
    D3DRS_ALPHAFUNC = 25,
    D3DRS_DITHERENABLE = 26,
    D3DRS_ALPHABLENDENABLE = 27,
    D3DRS_FOGENABLE = 28,
    D3DRS_SPECULARENABLE = 29,
    D3DRS_FOGCOLOR = 34,
    D3DRS_FOGTABLEMODE = 35,
    D3DRS_FOGSTART = 36,
    D3DRS_FOGEND = 37,
    D3DRS_FOGDENSITY = 38,
    D3DRS_RANGEFOGENABLE = 48,
    D3DRS_STENCILENABLE = 52,
    D3DRS_STENCILFAIL = 53,
    D3DRS_STENCILZFAIL = 54,
    D3DRS_STENCILPASS = 55,
    D3DRS_STENCILFUNC = 56,
    D3DRS_STENCILREF = 57,
    D3DRS_STENCILMASK = 58,
    D3DRS_STENCILWRITEMASK = 59,
    D3DRS_TEXTUREFACTOR = 60,
    D3DRS_WRAP0 = 128,
    D3DRS_WRAP1 = 129,
    D3DRS_WRAP2 = 130,
    D3DRS_WRAP3 = 131,
    D3DRS_WRAP4 = 132,
    D3DRS_WRAP5 = 133,
    D3DRS_WRAP6 = 134,
    D3DRS_WRAP7 = 135,
    D3DRS_CLIPPING = 136,
    D3DRS_LIGHTING = 137,
    D3DRS_AMBIENT = 139,
    D3DRS_FOGVERTEXMODE = 140,
    D3DRS_COLORVERTEX = 141,
    D3DRS_LOCALVIEWER = 142,
    D3DRS_NORMALIZENORMALS = 143,
    D3DRS_DIFFUSEMATERIALSOURCE = 145,
    D3DRS_SPECULARMATERIALSOURCE = 146,
    D3DRS_AMBIENTMATERIALSOURCE = 147,
    D3DRS_EMISSIVEMATERIALSOURCE = 148,
    D3DRS_VERTEXBLEND = 151,
    D3DRS_CLIPPLANEENABLE = 152,
    D3DRS_POINTSIZE = 154,
    D3DRS_POINTSIZE_MIN = 155,
    D3DRS_POINTSPRITEENABLE = 156,
    D3DRS_POINTSCALEENABLE = 157,
    D3DRS_POINTSCALE_A = 158,
    D3DRS_POINTSCALE_B = 159,
    D3DRS_POINTSCALE_C = 160,
    D3DRS_MULTISAMPLEANTIALIAS = 161,
    D3DRS_MULTISAMPLEMASK = 162,
    D3DRS_PATCHEDGESTYLE = 163,
    D3DRS_DEBUGMONITORTOKEN = 165,
    D3DRS_POINTSIZE_MAX = 166,
    D3DRS_INDEXEDVERTEXBLENDENABLE = 167,
    D3DRS_COLORWRITEENABLE = 168,
    D3DRS_TWEENFACTOR = 170,
    D3DRS_BLENDOP = 171,
    D3DRS_POSITIONDEGREE = 172,
    D3DRS_NORMALDEGREE = 173,
    D3DRS_SCISSORTESTENABLE = 174,
    D3DRS_SLOPESCALEDEPTHBIAS = 175,
    D3DRS_ANTIALIASEDLINEENABLE = 176,
    D3DRS_MINTESSELLATIONLEVEL = 178,
    D3DRS_MAXTESSELLATIONLEVEL = 179,
    D3DRS_ADAPTIVETESS_X = 180,
    D3DRS_ADAPTIVETESS_Y = 181,
    D3DRS_ADAPTIVETESS_Z = 182,
    D3DRS_ADAPTIVETESS_W = 183,
    D3DRS_ENABLEADAPTIVETESSELLATION = 184,
    D3DRS_TWOSIDEDSTENCILMODE = 185,
    D3DRS_CCW_STENCILFAIL = 186,
    D3DRS_CCW_STENCILZFAIL = 187,
    D3DRS_CCW_STENCILPASS = 188,
    D3DRS_CCW_STENCILFUNC = 189,
    D3DRS_COLORWRITEENABLE1 = 190,
    D3DRS_COLORWRITEENABLE2 = 191,
    D3DRS_COLORWRITEENABLE3 = 192,
    D3DRS_BLENDFACTOR = 193,
    D3DRS_SRGBWRITEENABLE = 194,
    D3DRS_DEPTHBIAS = 195,
    D3DRS_WRAP8 = 198,
    D3DRS_WRAP9 = 199,
    D3DRS_WRAP10 = 200,
    D3DRS_WRAP11 = 201,
    D3DRS_WRAP12 = 202,
    D3DRS_WRAP13 = 203,
    D3DRS_WRAP14 = 204,
    D3DRS_WRAP15 = 205,
    D3DRS_SEPARATEALPHABLENDENABLE = 206,
    D3DRS_SRCBLENDALPHA = 207,
    D3DRS_DESTBLENDALPHA = 208,
    D3DRS_BLENDOPALPHA = 209,
    D3DRS_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DTEXTURESTAGESTATETYPE {
    D3DTSS_COLOROP = 1,
    D3DTSS_COLORARG1 = 2,
    D3DTSS_COLORARG2 = 3,
    D3DTSS_ALPHAOP = 4,
    D3DTSS_ALPHAARG1 = 5,
    D3DTSS_ALPHAARG2 = 6,
    D3DTSS_BUMPENVMAT00 = 7,
    D3DTSS_BUMPENVMAT01 = 8,
    D3DTSS_BUMPENVMAT10 = 9,
    D3DTSS_BUMPENVMAT11 = 10,
    D3DTSS_TEXCOORDINDEX = 11,
    D3DTSS_BUMPENVLSCALE = 22,
    D3DTSS_BUMPENVLOFFSET = 23,
    D3DTSS_TEXTURETRANSFORMFLAGS = 24,
    D3DTSS_COLORARG0 = 26,
    D3DTSS_ALPHAARG0 = 27,
    D3DTSS_RESULTARG = 28,
    D3DTSS_CONSTANT = 32,
    D3DTSS_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DXPARAMETER_CLASS {
    D3DXPC_SCALAR = 0,
    D3DXPC_VECTOR = 1,
    D3DXPC_MATRIX_ROWS = 2,
    D3DXPC_MATRIX_COLUMNS = 3,
    D3DXPC_OBJECT = 4,
    D3DXPC_STRUCT = 5,
    D3DXPC_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DXPARAMETER_TYPE {
    D3DXPT_VOID = 0,
    D3DXPT_BOOL = 1,
    D3DXPT_INT = 2,
    D3DXPT_FLOAT = 3,
    D3DXPT_STRING = 4,
    D3DXPT_TEXTURE = 5,
    D3DXPT_TEXTURE1D = 6,
    D3DXPT_TEXTURE2D = 7,
    D3DXPT_TEXTURE3D = 8,
    D3DXPT_TEXTURECUBE = 9,
    D3DXPT_SAMPLER = 10,
    D3DXPT_SAMPLER1D = 11,
    D3DXPT_SAMPLER2D = 12,
    D3DXPT_SAMPLER3D = 13,
    D3DXPT_SAMPLERCUBE = 14,
    D3DXPT_PIXELSHADER = 15,
    D3DXPT_VERTEXSHADER = 16,
    D3DXPT_PIXELFRAGMENT = 17,
    D3DXPT_VERTEXFRAGMENT = 18,
    D3DXPT_FORCE_DWORD = 2147483647
};
#endif
enum DpvsForceBevels {
    DPVS_DONT_FORCE_BEVELS = 0,
    DPVS_FORCE_BEVELS = 1
};
enum DvarSetSource {
    DVAR_SOURCE_INTERNAL = 0,
    DVAR_SOURCE_EXTERNAL = 1,
    DVAR_SOURCE_SCRIPT = 2
};
enum DxCapsResponse {
    DX_CAPS_RESPONSE_QUIT = 0,
    DX_CAPS_RESPONSE_WARN = 1,
    DX_CAPS_RESPONSE_INFO = 2,
    DX_CAPS_RESPONSE_FORBID_DX7 = 3,
    DX_CAPS_RESPONSE_FORBID_DX9 = 4
};
enum Format {
    ARGB = 0,
    ABGR = 1
};
enum GfxDrawSurfOrder {
    GFX_DRAW_SURFS_ITER_FORWARD = 0,
    GFX_DRAW_SURFS_ITER_BACKWARD = 1
};
enum GfxFogOffset {
    FOG_OFFSET_NONE = 0,
    FOG_OFFSET_LINEAR = 1,
    FOG_OFFSET_EXP = 2,
    FOG_OFFSET_COUNT = 3
};
enum GfxLightType {
    GFX_LIGHT_TYPE_SUN = 0,
    GFX_LIGHT_TYPE_SKY = 1,
    GFX_LIGHT_TYPE_POINT = 2,
    GFX_LIGHT_TYPE_COUNT = 3
};
#ifndef COD2_SDK_TYPES
enum GfxRenderTargetId {
    R_RENDERTARGET_FRAME_BUFFER = 0,
    R_RENDERTARGET_RESOLVED_POST_SUN = 1,
    R_RENDERTARGET_RESOLVED_SCENE = 2,
    R_RENDERTARGET_DYNAMICSHADOWS = 3,
    R_RENDERTARGET_SHADOWCOOKIE = 4,
    R_RENDERTARGET_SHADOWCOOKIE_BLUR = 5,
    R_RENDERTARGET_FLOAT_Z = 6,
    R_RENDERTARGET_SAVED_SCREEN = 7,
    R_RENDERTARGET_BLURRED_SCREEN = 8,
    R_RENDERTARGET_GLOW_0 = 9,
    R_RENDERTARGET_GLOW_1 = 10,
    R_RENDERTARGET_PINGPONG_0 = 11,
    R_RENDERTARGET_PINGPONG_1 = 12,
    R_RENDERTARGET_COUNT = 13,
    R_RENDERTARGET_NONE = 14
};
#endif
#ifndef COD2_SDK_TYPES
enum GfxViewportBehavior {
    GFX_USE_VIEWPORT_FOR_VIEW = 0,
    GFX_USE_VIEWPORT_FULL = 1
};
#endif
enum JPEG_MARKER {
    M_SOF0 = 192,
    M_SOF1 = 193,
    M_SOF2 = 194,
    M_SOF3 = 195,
    M_SOF5 = 197,
    M_SOF6 = 198,
    M_SOF7 = 199,
    M_JPG = 200,
    M_SOF9 = 201,
    M_SOF10 = 202,
    M_SOF11 = 203,
    M_SOF13 = 205,
    M_SOF14 = 206,
    M_SOF15 = 207,
    M_DHT = 196,
    M_DAC = 204,
    M_RST0 = 208,
    M_RST1 = 209,
    M_RST2 = 210,
    M_RST3 = 211,
    M_RST4 = 212,
    M_RST5 = 213,
    M_RST6 = 214,
    M_RST7 = 215,
    M_SOI = 216,
    M_EOI = 217,
    M_SOS = 218,
    M_DQT = 219,
    M_DNL = 220,
    M_DRI = 221,
    M_DHP = 222,
    M_EXP = 223,
    M_APP0 = 224,
    M_APP1 = 225,
    M_APP2 = 226,
    M_APP3 = 227,
    M_APP4 = 228,
    M_APP5 = 229,
    M_APP6 = 230,
    M_APP7 = 231,
    M_APP8 = 232,
    M_APP9 = 233,
    M_APP10 = 234,
    M_APP11 = 235,
    M_APP12 = 236,
    M_APP13 = 237,
    M_APP14 = 238,
    M_APP15 = 239,
    M_JPG0 = 240,
    M_JPG13 = 253,
    M_COM = 254,
    M_TEM = 1,
    M_ERROR = 256
};
enum J_BUF_MODE {
    JBUF_PASS_THRU = 0,
    JBUF_SAVE_SOURCE = 1,
    JBUF_CRANK_DEST = 2,
    JBUF_SAVE_AND_PASS = 3
};
enum J_COLOR_SPACE {
    JCS_UNKNOWN = 0,
    JCS_GRAYSCALE = 1,
    JCS_RGB = 2,
    JCS_YCbCr = 3,
    JCS_CMYK = 4,
    JCS_YCCK = 5
};
enum J_DCT_METHOD {
    JDCT_ISLOW = 0,
    JDCT_IFAST = 1,
    JDCT_FLOAT = 2
};
enum J_DITHER_MODE {
    JDITHER_NONE = 0,
    JDITHER_ORDERED = 1,
    JDITHER_FS = 2
};
enum MaterialTechniqueType {
    TECHNIQUE_DEPTH_PREPASS = 0,
    TECHNIQUE_SKY = 1,
    TECHNIQUE_BUILD_FLOAT_Z = 2,
    TECHNIQUE_FOGABLE_FIRST = 3,
    TECHNIQUE_UNLIT = 3,
    TECHNIQUE_UNLIT_FOG_LINEAR = 4,
    TECHNIQUE_UNLIT_FOG_EXP = 5,
    TECHNIQUE_LIGHTING_FIRST = 6,
    TECHNIQUE_LIGHTMAP = 6,
    TECHNIQUE_LIGHTMAP_FOG_LINEAR = 7,
    TECHNIQUE_LIGHTMAP_FOG_EXP = 8,
    TECHNIQUE_LIGHTPROBE_NOT_CACHED_FIRST = 9,
    TECHNIQUE_LIGHTPROBE = 9,
    TECHNIQUE_LIGHTPROBE_FOG_LINEAR = 10,
    TECHNIQUE_LIGHTPROBE_FOG_EXP = 11,
    TECHNIQUE_LIGHTPROBE_SMODEL = 12,
    TECHNIQUE_LIGHTPROBE_SMODEL_FOG_LINEAR = 13,
    TECHNIQUE_LIGHTPROBE_SMODEL_FOG_EXP = 14,
    TECHNIQUE_LIGHTPROBE_NOT_CACHED_LAST = 14,
    TECHNIQUE_LIGHTPROBE_SMODEL_CACHED = 15,
    TECHNIQUE_LIGHTPROBE_SMODEL_CACHED_FOG_LINEAR = 16,
    TECHNIQUE_LIGHTPROBE_SMODEL_CACHED_FOG_EXP = 17,
    TECHNIQUE_LIGHTING_LAST = 17,
    TECHNIQUE_POINTLIGHT = 18,
    TECHNIQUE_POINTLIGHT_FOG_LINEAR = 19,
    TECHNIQUE_POINTLIGHT_FOG_EXP = 20,
    TECHNIQUE_EMISSIVE = 21,
    TECHNIQUE_EMISSIVE_FOG_LINEAR = 22,
    TECHNIQUE_EMISSIVE_FOG_EXP = 23,
    TECHNIQUE_EMISSIVE_FEATHERED = 24,
    TECHNIQUE_EMISSIVE_FEATHERED_FOG_LINEAR = 25,
    TECHNIQUE_EMISSIVE_FEATHERED_FOG_EXP = 26,
    TECHNIQUE_FOGABLE_LAST = 26,
    TECHNIQUE_FAKELIGHT_NORMAL = 27,
    TECHNIQUE_FAKELIGHT_VIEW = 28,
    TECHNIQUE_WIREFRAME_SOLID = 29,
    TECHNIQUE_WIREFRAME_SHADED = 30,
    TECHNIQUE_SHADOWCOOKIE_CASTER = 31,
    TECHNIQUE_SHADOWCOOKIE_RECEIVER = 32,
    TECHNIQUE_DEBUG_BUMPMAP = 33,
    TECHNIQUE_COUNT = 34,
    TECHNIQUE_TOTAL_COUNT = 35,
    TECHNIQUE_NONE = -1
};
enum MaterialTextureSource {
    TEXTURE_SRC_CODE_BLACK = 0,
    TEXTURE_SRC_CODE_WHITE = 1,
    TEXTURE_SRC_CODE_IDENTITY_NORMAL_MAP = 2,
    TEXTURE_SRC_CODE_SPECULARITY = 3,
    TEXTURE_SRC_CODE_SMODEL_LIGHTING = 4,
    TEXTURE_SRC_CODE_LIGHT_GRID_WEIGHTS_0 = 5,
    TEXTURE_SRC_CODE_LIGHT_GRID_WEIGHTS_1 = 6,
    TEXTURE_SRC_CODE_LIGHTMAP_WEIGHTS = 7,
    TEXTURE_SRC_CODE_LIGHTMAP_0 = 8,
    TEXTURE_SRC_CODE_LIGHTMAP_1 = 9,
    TEXTURE_SRC_CODE_LIGHTMAP_2 = 10,
    TEXTURE_SRC_CODE_LIGHTMAP_3 = 11,
    TEXTURE_SRC_CODE_SHADOWCOOKIE = 12,
    TEXTURE_SRC_CODE_FEEDBACK = 13,
    TEXTURE_SRC_CODE_RESOLVED_POST_SUN = 14,
    TEXTURE_SRC_CODE_RESOLVED_SCENE = 15,
    TEXTURE_SRC_CODE_SKY = 16,
    TEXTURE_SRC_CODE_LIGHT0_ATTENUATION = 17,
    TEXTURE_SRC_CODE_LIGHT1_ATTENUATION = 18,
    TEXTURE_SRC_CODE_DYNAMIC_SHADOWS = 19,
    TEXTURE_SRC_CODE_OUTDOOR = 20,
    TEXTURE_SRC_CODE_SUN_HALF_ANGLE = 21,
    TEXTURE_SRC_CODE_WATER_COLOR = 22
};
enum MtlTextureFunctionValidDx7 {
    MTL_TEXFUNC_VALID_COLOR = 1,
    MTL_TEXFUNC_VALID_ALPHA = 2,
    MTL_TEXFUNC_VALID_BOTH = 3
};
enum OffhandClass {
    OFFHAND_CLASS_NONE = 0,
    OFFHAND_CLASS_FRAG_GRENADE = 1,
    OFFHAND_CLASS_SMOKE_GRENADE = 2,
    OFFHAND_CLASS_COUNT = 3
};
#ifndef COD2_SDK_TYPES
enum _D3DFORMAT {
    D3DFMT_UNKNOWN = 0,
    D3DFMT_R8G8B8 = 20,
    D3DFMT_A8R8G8B8 = 21,
    D3DFMT_X8R8G8B8 = 22,
    D3DFMT_R5G6B5 = 23,
    D3DFMT_X1R5G5B5 = 24,
    D3DFMT_A1R5G5B5 = 25,
    D3DFMT_A4R4G4B4 = 26,
    D3DFMT_R3G3B2 = 27,
    D3DFMT_A8 = 28,
    D3DFMT_A8R3G3B2 = 29,
    D3DFMT_X4R4G4B4 = 30,
    D3DFMT_A2B10G10R10 = 31,
    D3DFMT_A8B8G8R8 = 32,
    D3DFMT_X8B8G8R8 = 33,
    D3DFMT_G16R16 = 34,
    D3DFMT_A2R10G10B10 = 35,
    D3DFMT_A16B16G16R16 = 36,
    D3DFMT_A8P8 = 40,
    D3DFMT_P8 = 41,
    D3DFMT_L8 = 50,
    D3DFMT_A8L8 = 51,
    D3DFMT_A4L4 = 52,
    D3DFMT_V8U8 = 60,
    D3DFMT_L6V5U5 = 61,
    D3DFMT_X8L8V8U8 = 62,
    D3DFMT_Q8W8V8U8 = 63,
    D3DFMT_V16U16 = 64,
    D3DFMT_A2W10V10U10 = 67,
    D3DFMT_UYVY = 1498831189,
    D3DFMT_R8G8_B8G8 = 1195525970,
    D3DFMT_YUY2 = 844715353,
    D3DFMT_G8R8_G8B8 = 1111970375,
    D3DFMT_DXT1 = 827611204,
    D3DFMT_DXT2 = 844388420,
    D3DFMT_DXT3 = 861165636,
    D3DFMT_DXT4 = 877942852,
    D3DFMT_DXT5 = 894720068,
    D3DFMT_D16_LOCKABLE = 70,
    D3DFMT_D32 = 71,
    D3DFMT_D15S1 = 73,
    D3DFMT_D24S8 = 75,
    D3DFMT_D24X8 = 77,
    D3DFMT_D24X4S4 = 79,
    D3DFMT_D16 = 80,
    D3DFMT_D32F_LOCKABLE = 82,
    D3DFMT_D24FS8 = 83,
    D3DFMT_L16 = 81,
    D3DFMT_VERTEXDATA = 100,
    D3DFMT_INDEX16 = 101,
    D3DFMT_INDEX32 = 102,
    D3DFMT_Q16W16V16U16 = 110,
    D3DFMT_MULTI2_ARGB8 = 827606349,
    D3DFMT_R16F = 111,
    D3DFMT_G16R16F = 112,
    D3DFMT_A16B16G16R16F = 113,
    D3DFMT_R32F = 114,
    D3DFMT_G32R32F = 115,
    D3DFMT_A32B32G32R32F = 116,
    D3DFMT_CxV8U8 = 117,
    D3DFMT_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum _D3DRESOURCETYPE {
    D3DRTYPE_SURFACE = 1,
    D3DRTYPE_VOLUME = 2,
    D3DRTYPE_TEXTURE = 3,
    D3DRTYPE_VOLUMETEXTURE = 4,
    D3DRTYPE_CUBETEXTURE = 5,
    D3DRTYPE_VERTEXBUFFER = 6,
    D3DRTYPE_INDEXBUFFER = 7,
    D3DRTYPE_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DSTATEBLOCKTYPE _D3DSTATEBLOCKTYPE;
#endif
enum animScriptParseMode_t {
    PARSEMODE_DEFINES = 0,
    PARSEMODE_ANIMATION = 1,
    PARSEMODE_CANNED_ANIMATIONS = 2,
    PARSEMODE_STATECHANGES = 3,
    PARSEMODE_EVENTS = 4,
    NUM_PARSEMODES = 5
};
enum c_pass_type {
    main_pass = 0,
    huff_opt_pass = 1,
    output_pass = 2
};
enum clientConnected_t {
    CON_DISCONNECTED = 0,
    CON_CONNECTING = 1,
    CON_CONNECTED = 2
};
enum connstate_t {
    CA_DISCONNECTED = 0,
    CA_CINEMATIC = 1,
    CA_LOGO = 2,
    CA_CONNECTING = 3,
    CA_CHALLENGING = 4,
    CA_CONNECTED = 5,
    CA_LOADING = 6,
    CA_PRIMED = 7,
    CA_ACTIVE = 8
};
#ifndef COD2_SDK_TYPES
enum e_status {
    FMV_IDLE = 0,
    FMV_PLAY = 1,
    FMV_EOF = 2,
    FMV_ID_BLT = 3,
    FMV_ID_IDLE = 4,
    FMV_LOOPED = 5,
    FMV_ID_WAIT = 6
};
#endif
enum fieldtype_t {
    F_INT = 0,
    F_FLOAT = 1,
    F_LSTRING = 2,
    F_STRING = 3,
    F_VECTOR = 4,
    F_ENTITY = 5,
    F_VECTORHACK = 6,
    F_OBJECT = 7,
    F_MODEL = 8
};
#ifndef COD2_SDK_TYPES
enum fsMode_t {
    FS_READ = 0,
    FS_WRITE = 1,
    FS_APPEND = 2,
    FS_APPEND_SYNC = 3
};
#endif
enum he_type_t {
    HE_TYPE_FREE = 0,
    HE_TYPE_TEXT = 1,
    HE_TYPE_VALUE = 2,
    HE_TYPE_PLAYERNAME = 3,
    HE_TYPE_MAPNAME = 4,
    HE_TYPE_GAMETYPE = 5,
    HE_TYPE_MATERIAL = 6,
    HE_TYPE_TIMER_DOWN = 7,
    HE_TYPE_TIMER_UP = 8,
    HE_TYPE_TENTHS_TIMER_DOWN = 9,
    HE_TYPE_TENTHS_TIMER_UP = 10,
    HE_TYPE_CLOCK_DOWN = 11,
    HE_TYPE_CLOCK_UP = 12,
    HE_TYPE_WAYPOINT = 13,
    HE_TYPE_COUNT = 14
};
enum inflate_block_mode {
    TYPE = 0,
    LENS = 1,
    STORED = 2,
    TABLE = 3,
    BTREE = 4,
    DTREE = 5,
    CODES = 6,
    DRY = 7,
    DONE = 8,
    BAD = 9
};
enum inflate_codes_mode {
    START = 0,
    LEN = 1,
    LENEXT = 2,
    DIST = 3,
    DISTEXT = 4,
    COPY = 5,
    LIT = 6,
    WASH = 7,
    END = 8,
    BADCODE = 9
};
typedef int inflate_mode;
enum itemType_t {
    IT_BAD = 0,
    IT_WEAPON = 1,
    IT_AMMO = 2,
    IT_HEALTH = 3
};
enum netadrtype_t {
    NA_BOT = 0,
    NA_BAD = 1,
    NA_LOOPBACK = 2,
    NA_BROADCAST = 3,
    NA_IP = 4,
    NA_IPX = 5,
    NA_BROADCAST_IPX = 6
};
enum netsrc_t {
    NS_CLIENT1 = 0,
    NS_SERVER = 1,
    NS_MAXCLIENTS = 1,
    NS_PACKET = 2
};
enum objectiveState_t {
    OBJST_EMPTY = 0,
    OBJST_ACTIVE = 1,
    OBJST_INVISIBLE = 2,
    OBJST_DONE = 3,
    OBJST_CURRENT = 4,
    OBJST_FAILED = 5,
    OBJST_NUMSTATES = 6
};
enum print_msg_type_t {
    PMSG_CONSOLE = 0,
    PMSG_GAME = 1,
    PMSG_BOLDGAME = 2,
    PMSG_SUBTITLE = 3,
    PMSG_LOGFILE = 4
};
#ifndef COD2_SDK_TYPES
enum refEntityType_t {
    RT_DOBJ = 0,
    RT_XMODEL = 1,
    RT_STATICMODEL = 2,
    RT_BRUSHMODEL = 3,
    RT_SPRITE = 4,
    RT_RAIL_CORE = 5,
    RT_PARTICLE_CLOUD = 6,
    RT_ORIENTED_QUAD = 7,
    RT_LINE = 8,
    RT_CYLINDER = 9,
    RT_MAX_REF_ENTITY_TYPE = 10
};
#endif
enum serverState_t {
    SS_DEAD = 0,
    SS_LOADING = 1,
    SS_GAME = 2
};
enum sessionState_t {
    SESS_STATE_PLAYING = 0,
    SESS_STATE_DEAD = 1,
    SESS_STATE_SPECTATOR = 2,
    SESS_STATE_INTERMISSION = 3
};
enum snd_alias_type_t {
    SAT_UNKNOWN = 0,
    SAT_LOADED = 1,
    SAT_STREAMED = 2,
    SAT_PRIMED = 3,
    SAT_COUNT = 4
};
enum surfaceType_t {
    SF_BAD = 0,
    SF_POLY = 1,
    SF_ENTITY = 2,
    SF_XMODEL_SKINNED = 3,
    SF_XMODEL_RIGID = 4,
    SF_STATICMODEL_CACHED = 5,
    SF_TRIANGLES = 6,
    SF_RAW_GEOMETRY = 7,
    SF_NUM_SURFACE_TYPES = 8,
    SF_MAX = 4294967295
};
enum svscmd_type {
    SV_CMD_CAN_IGNORE = 0,
    SV_CMD_RELIABLE = 1
};
enum sysEventType_t {
    SE_NONE = 0,
    SE_KEY = 1,
    SE_CHAR = 2,
    SE_GAMEPAD_AXIS = 3,
    SE_CONSOLE = 4,
    SE_PACKET = 5
};
enum team_t {
    TEAM_FREE = 0,
    TEAM_AXIS = 1,
    TEAM_ALLIES = 2,
    TEAM_SPECTATOR = 3,
    TEAM_NUM_TEAMS = 4
};
enum trType_t {
    TR_STATIONARY = 0,
    TR_INTERPOLATE = 1,
    TR_LINEAR = 2,
    TR_LINEAR_STOP = 3,
    TR_SINE = 4,
    TR_GRAVITY = 5,
    TR_GRAVITY_PAUSED = 6,
    TR_ACCELERATE = 7,
    TR_DECELERATE = 8
};
enum weapClass_t {
    WEAPCLASS_RIFLE = 0,
    WEAPCLASS_MG = 1,
    WEAPCLASS_SMG = 2,
    WEAPCLASS_SPREAD = 3,
    WEAPCLASS_PISTOL = 4,
    WEAPCLASS_GRENADE = 5,
    WEAPCLASS_ROCKETLAUNCHER = 6,
    WEAPCLASS_TURRET = 7,
    WEAPCLASS_NON_PLAYER = 8,
    WEAPCLASS_ITEM = 9,
    WEAPCLASS_NUM = 10
};
enum weapOverlayReticle_t {
    WEAPOVERLAYRETICLE_NONE = 0,
    WEAPOVERLAYRETICLE_CROSSHAIR = 1,
    WEAPOVERLAYRETICLE_FG42 = 2,
    WEAPOVERLAYRETICLE_SPRINGFIELD = 3,
    WEAPOVERLAYRETICLE_BINOCULARS = 4,
    WEAPOVERLAYRETICLE_NUM = 5
};
enum weapProjExposion_t {
    WEAPPROJEXP_GRENADE = 0,
    WEAPPROJEXP_ROCKET = 1,
    WEAPPROJEXP_NONE = 2,
    WEAPPROJEXP_NUM = 3
};
enum weapSlot_t {
    WEAPSLOT_NONE = 0,
    WEAPSLOT_PRIMARY = 1,
    WEAPSLOT_PRIMARYB = 2,
    WEAPSLOT_NUM = 3
};
enum weapStance_t {
    WEAPSTANCE_STAND = 0,
    WEAPSTANCE_DUCK = 1,
    WEAPSTANCE_PRONE = 2,
    WEAPSTANCE_NUM = 3
};
enum weapType_t {
    WEAPTYPE_BULLET = 0,
    WEAPTYPE_GRENADE = 1,
    WEAPTYPE_PROJECTILE = 2,
    WEAPTYPE_BINOCULARS = 3,
    WEAPTYPE_NUM = 4
};
typedef int Bits;
typedef int Exop;
typedef int LocalizeEntry;
typedef int Offset;
typedef int RawFile;
typedef int SndDriverGlobals;
#ifndef COD2_SDK_TYPES
typedef int UINT;
#endif
typedef int _11;
typedef int _12;
typedef int _13;
typedef int _14;
typedef int _21;
typedef int _22;
typedef int _23;
typedef int _24;
typedef int _31;
typedef int _32;
typedef int _33;
typedef int _34;
typedef int _41;
typedef int _42;
typedef int _43;
typedef int _44;
typedef int archival;
typedef int baseCoords;
typedef int baseIndex;
typedef int baseVertex;
typedef int bb;
typedef int blens;
#ifndef COD2_SDK_TYPES
typedef int boolean;
#endif
typedef int brushmodel;
typedef int byteLen;
typedef int bytes_left;
typedef int bytes_used;
typedef int channels;
typedef int check;
typedef int classnum;
#ifndef COD2_SDK_TYPES
typedef int code;
#endif
typedef int codes;
typedef int colorForDir;
typedef int copy;
typedef int corpse;
typedef int current;
typedef int data;
typedef int decode;
typedef int density;
typedef int dist;
typedef int duration;
typedef int dwCaps4;
typedef int dwVolumeDepth;
typedef int dx7;
typedef int dx9;
typedef int end;
typedef int entnum;
typedef int eventParm2;
typedef int fadeTime;
typedef int firstChildIndex;
typedef int get;
typedef int grenade;
typedef int handle;
typedef int iNumGameTypes;
typedef int item;
typedef int left;
typedef int legs;
typedef int list;
typedef int lit;
typedef int marker;
typedef int max;
typedef int method;
typedef int min;
typedef int mode;
typedef int mover;
typedef int need;
typedef int next;
typedef int nextEntId;
typedef int nextFree;
typedef int notifyName;
typedef int offset;
typedef int origin;
typedef int pad;
typedef int parent;
typedef int parentLocalId;
typedef int partitionIndex;
typedef int parts;
typedef int pathnode_t;
typedef int pathnode_tree_t;
typedef int planeNum;
typedef int playerconnect;
typedef int playerdamage;
typedef int playerdisconnect;
typedef int playerkilled;
typedef int playervote;
typedef int pm;
typedef int prev;
typedef int prevSibling;
typedef int rate;
typedef int refCount;
typedef int root;
typedef int scale;
typedef int second;
typedef int self;
typedef int size;
typedef int startupgametype;
typedef int status;
typedef int stride;
typedef int stringCount;
typedef int strings;
typedef int sunVisibility;
typedef int table;
typedef int tb;
typedef int torso;
typedef int tree;
typedef int trees;
typedef int trigger;
typedef int tris;
typedef int turning;
typedef int type;
typedef int use;
typedef int user;
typedef int variant;
typedef int vb;
typedef int vertexStride;
typedef int votecalled;
typedef int waitTime;
typedef int was;
typedef int what;
typedef int width;
typedef int world;
typedef int xmodel;
typedef struct AntilagClientStore AntilagClientStore;
typedef struct BreakStatementInfo BreakStatementInfo;
typedef struct BuiltInMaterialTable BuiltInMaterialTable;
typedef struct CardMemory CardMemory;
typedef struct CaseStatementInfo CaseStatementInfo;
typedef struct CodeConstantSource CodeConstantSource;
typedef struct CodeSamplerSource CodeSamplerSource;
typedef struct CollisionAabbTree CollisionAabbTree;
typedef union CollisionAabbTreeIndex CollisionAabbTreeIndex;
typedef struct CollisionBorder CollisionBorder;
typedef struct CollisionEdge CollisionEdge;
typedef struct CollisionPartition CollisionPartition;
typedef struct CollisionTriangle CollisionTriangle;
typedef struct CollisionVertex CollisionVertex;
typedef struct Console Console;
typedef struct ContinueStatementInfo ContinueStatementInfo;
#ifndef COD2_SDK_TYPES
typedef struct D3DDISPLAYMODE D3DDISPLAYMODE;
#endif
typedef struct DObjAnimMat_s DObjAnimMat_s;
typedef struct DObjModel_s DObjModel_s;
typedef struct DObjSkelMat_s DObjSkelMat_s;
typedef struct DObjTrace_s DObjTrace_s;
typedef struct DObj_s DObj_s;
typedef struct DSkel DSkel;
typedef struct DSurface_s DSurface_s;
typedef struct DebugGlobals DebugGlobals;
typedef struct DiskGfxAabbTree DiskGfxAabbTree;
typedef struct DiskGfxCell DiskGfxCell;
typedef struct DiskGfxCullGroup DiskGfxCullGroup;
typedef struct DiskGfxOccluder DiskGfxOccluder;
typedef struct DiskGfxOccluderEdge DiskGfxOccluderEdge;
typedef struct DiskGfxPortal DiskGfxPortal;
typedef struct DiskGfxVertex DiskGfxVertex;
typedef struct DiskLeaf DiskLeaf;
typedef struct DiskTriangleSoup DiskTriangleSoup;
typedef struct DpvsDebug DpvsDebug;
typedef struct DpvsPlane DpvsPlane;
typedef union DpvsPlaneInfo DpvsPlaneInfo;
typedef struct DpvsScene DpvsScene;
typedef union DvarLimits DvarLimits;
typedef union DvarValue DvarValue;
typedef struct DxCapsCheckBits DxCapsCheckBits;
typedef struct DxCapsCheckInteger DxCapsCheckInteger;
typedef struct DxGlobals DxGlobals;
typedef struct DxState DxState;
typedef struct DxStencilDecode DxStencilDecode;
typedef struct DxTextureOpDecode DxTextureOpDecode;
typedef struct DxTextureStageEnums DxTextureStageEnums;
typedef struct Effect Effect;
typedef struct Font_s Font_s;
typedef struct FxArchive FxArchive;
typedef struct FxBoltFramePtr FxBoltFramePtr;
typedef struct FxBoltInfo FxBoltInfo;
typedef struct FxCamera FxCamera;
typedef struct FxChannelInstance FxChannelInstance;
typedef struct FxCurve FxCurve;
typedef struct FxCurveIterator FxCurveIterator;
typedef struct FxGfxEntity FxGfxEntity;
typedef struct FxImpactTable FxImpactTable;
typedef struct FxMemMgr_Emitter FxMemMgr_Emitter;
typedef struct GfxAabbTree GfxAabbTree;
typedef struct GfxBackEndData GfxBackEndData;
typedef struct GfxBackEndLightSettings GfxBackEndLightSettings;
typedef struct GfxBrushModel GfxBrushModel;
typedef struct GfxBspLoad GfxBspLoad;
typedef struct GfxCachedShaderText GfxCachedShaderText;
typedef struct GfxCell GfxCell;
typedef struct GfxCellWritable GfxCellWritable;
typedef struct GfxCmdArray GfxCmdArray;
typedef struct GfxCmdCall GfxCmdCall;
typedef struct GfxCmdClearScreen GfxCmdClearScreen;
typedef struct GfxCmdDrawSunPostEffects GfxCmdDrawSunPostEffects;
typedef struct GfxCmdDrawSurfs GfxCmdDrawSurfs;
typedef struct GfxCmdDrawText GfxCmdDrawText;
typedef struct GfxCmdHeader GfxCmdHeader;
typedef struct GfxCmdSetClipPlanes GfxCmdSetClipPlanes;
typedef struct GfxCmdSetLightProperties GfxCmdSetLightProperties;
typedef struct GfxCmdSetMaterialColor GfxCmdSetMaterialColor;
typedef struct GfxCmdSetRenderTarget GfxCmdSetRenderTarget;
typedef struct GfxCmdSetShadowCookie GfxCmdSetShadowCookie;
typedef struct GfxCmdSetViewport GfxCmdSetViewport;
typedef struct GfxCmdStretchPic GfxCmdStretchPic;
typedef struct GfxCmdStretchRaw GfxCmdStretchRaw;
typedef struct GfxCodeMatrices GfxCodeMatrices;
typedef struct GfxCodeMatrix GfxCodeMatrix;
typedef union GfxColor GfxColor;
typedef struct GfxCullGroup GfxCullGroup;
typedef struct GfxCullGroupDynamic GfxCullGroupDynamic;
typedef struct GfxDebugFrameGlob GfxDebugFrameGlob;
typedef struct GfxDebugPlume GfxDebugPlume;
typedef struct GfxDebugPoly GfxDebugPoly;
typedef struct GfxDrawSurf GfxDrawSurf;
typedef struct GfxEntity GfxEntity;
typedef struct GfxEntityLighting GfxEntityLighting;
typedef struct GfxFog GfxFog;
typedef struct GfxImage GfxImage;
typedef struct GfxImageFileHeader GfxImageFileHeader;
typedef struct GfxImageFilterPass GfxImageFilterPass;
typedef struct GfxImageLoadDef GfxImageLoadDef;
typedef struct GfxLight GfxLight;
typedef struct GfxLightDef GfxLightDef;
typedef struct GfxLightDir GfxLightDir;
typedef struct GfxLightGrid GfxLightGrid;
typedef struct GfxLightGridColors GfxLightGridColors;
typedef struct GfxLightGridPoint GfxLightGridPoint;
typedef struct GfxLightImage GfxLightImage;
typedef union GfxLightInfo GfxLightInfo;
typedef struct GfxLodParms GfxLodParms;
typedef union GfxModel GfxModel;
typedef struct GfxModelRigidSurface GfxModelRigidSurface;
typedef struct GfxModelSkinnedSurface GfxModelSkinnedSurface;
typedef struct GfxModelSurface GfxModelSurface;
typedef struct GfxOccluder GfxOccluder;
typedef struct GfxOccluderEdge GfxOccluderEdge;
typedef struct GfxPointVertex GfxPointVertex;
typedef struct GfxPortal GfxPortal;
typedef struct GfxPortalWritable GfxPortalWritable;
typedef struct GfxRenderCommandExecState GfxRenderCommandExecState;
typedef struct GfxRenderTarget GfxRenderTarget;
typedef struct GfxSModelCachedVertex GfxSModelCachedVertex;
typedef struct GfxSModelCachedVertexDx7 GfxSModelCachedVertexDx7;
typedef struct GfxScene GfxScene;
typedef struct GfxSceneDef GfxSceneDef;
typedef struct GfxSceneEntity GfxSceneEntity;
typedef struct GfxSceneModelCellRef GfxSceneModelCellRef;
typedef struct GfxStateOverride GfxStateOverride;
typedef struct GfxStaticModelDynamic GfxStaticModelDynamic;
typedef struct GfxStaticModelInstance GfxStaticModelInstance;
typedef struct GfxSurface GfxSurface;
typedef struct GfxSurfaceDynamic GfxSurfaceDynamic;
typedef union GfxTexture GfxTexture;
typedef struct GfxVertex GfxVertex;
typedef struct GfxVertexDx7 GfxVertexDx7;
typedef struct GfxViewParms GfxViewParms;
typedef struct GfxViewport GfxViewport;
typedef struct GfxWindowParms GfxWindowParms;
typedef struct GfxWindowTarget GfxWindowTarget;
typedef struct GfxWorld GfxWorld;
typedef struct GfxWorldVertex GfxWorldVertex;
typedef struct GfxWorldVertexData GfxWorldVertexData;
typedef struct GfxWorldVertexDx7 GfxWorldVertexDx7;
typedef struct Glyph Glyph;
typedef struct HINSTANCE__ HINSTANCE__;
typedef struct HWND__ HWND__;
typedef struct HashEntry HashEntry;
#ifndef COD2_SDK_TYPES
typedef struct ID3DXBuffer ID3DXBuffer;
#endif
#ifndef COD2_SDK_TYPES
typedef struct ID3DXConstantTable ID3DXConstantTable;
#endif
#ifndef COD2_SDK_TYPES
typedef struct ID3DXInclude ID3DXInclude;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3D9 IDirect3D9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DBaseTexture9 IDirect3DBaseTexture9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DCubeTexture9 IDirect3DCubeTexture9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DDevice9 IDirect3DDevice9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DIndexBuffer9 IDirect3DIndexBuffer9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DPixelShader9 IDirect3DPixelShader9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DQuery9 IDirect3DQuery9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DSurface9 IDirect3DSurface9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DSwapChain9 IDirect3DSwapChain9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DTexture9 IDirect3DTexture9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DVertexBuffer9 IDirect3DVertexBuffer9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DVertexDeclaration9 IDirect3DVertexDeclaration9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DVertexShader9 IDirect3DVertexShader9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct IDirect3DVolumeTexture9 IDirect3DVolumeTexture9;
#endif
typedef struct ImageList ImageList;
typedef struct Image_MemUsage Image_MemUsage;
typedef struct IncludeClass IncludeClass;
typedef struct ItemKeyHandler ItemKeyHandler;
typedef struct JHUFF_TBL JHUFF_TBL;
typedef struct JQUANT_TBL JQUANT_TBL;
#ifndef COD2_SDK_TYPES
typedef struct LARGE_INTEGER LARGE_INTEGER;
#endif
typedef struct LargeLocal LargeLocal;
typedef struct LegacyHacks LegacyHacks;
typedef struct MantleAnimTransition MantleAnimTransition;
typedef struct MantleState MantleState;
typedef struct Material Material;
typedef struct MaterialArgumentCodeConst MaterialArgumentCodeConst;
typedef union MaterialArgumentDef MaterialArgumentDef;
typedef struct MaterialConstantDefObj MaterialConstantDefObj;
typedef struct MaterialInfo MaterialInfo;
typedef struct MaterialMemory MaterialMemory;
typedef union MaterialPassArray MaterialPassArray;
typedef struct MaterialPassDx7 MaterialPassDx7;
typedef struct MaterialPassDx9 MaterialPassDx9;
typedef struct MaterialShader MaterialShader;
typedef struct MaterialShaderArgument MaterialShaderArgument;
typedef union MaterialShaderPtr MaterialShaderPtr;
typedef struct MaterialStateMap MaterialStateMap;
typedef struct MaterialStateMapRule MaterialStateMapRule;
typedef struct MaterialStateMapRuleSet MaterialStateMapRuleSet;
typedef struct MaterialStreamRouting MaterialStreamRouting;
typedef struct MaterialTechnique MaterialTechnique;
typedef struct MaterialTechniqueSet MaterialTechniqueSet;
typedef struct MaterialTextureDef MaterialTextureDef;
typedef union MaterialTextureDefInfo MaterialTextureDefInfo;
typedef struct MaterialVertexDeclaration MaterialVertexDeclaration;
typedef struct MaterialWaterDef MaterialWaterDef;
typedef struct MemoryFile MemoryFile;
typedef struct MemoryNode MemoryNode;
typedef struct MenuList MenuList;
typedef struct MessageBuffer MessageBuffer;
typedef struct MessageLine MessageLine;
typedef struct MessageWindow MessageWindow;
typedef struct MssSound MssSound;
typedef struct MtlStateMapBitGroup MtlStateMapBitGroup;
typedef struct MtlStateMapBitName MtlStateMapBitName;
typedef struct MtlTextureFunctionDx7 MtlTextureFunctionDx7;
typedef struct NetField NetField;
typedef struct ObjectInfo ObjectInfo;
typedef struct OpcodeLookup OpcodeLookup;
typedef struct OutdoorGlob OutdoorGlob;
typedef struct ParseThreadInfo ParseThreadInfo;
typedef struct Particle Particle;
typedef struct PassOptionDx7 PassOptionDx7;
typedef struct Picmip Picmip;
typedef struct PointLightPartition PointLightPartition;
typedef struct PortalHeapNode PortalHeapNode;
typedef struct PrecacheEntry PrecacheEntry;
typedef struct RefString RefString;
typedef struct SaveSourceBufferInfo SaveSourceBufferInfo;
typedef struct Scr_SourcePos_t Scr_SourcePos_t;
typedef struct ShaderConstantRouting ShaderConstantRouting;
typedef struct ShadowCandidate ShadowCandidate;
typedef struct ShadowCookie ShadowCookie;
typedef struct ShadowCookieGlob ShadowCookieGlob;
typedef struct ShadowCookieList ShadowCookieList;
typedef struct SkinRigidXModelCmd SkinRigidXModelCmd;
typedef struct SkinXModelCmd SkinXModelCmd;
typedef struct SndCurve SndCurve;
typedef struct SoundFile SoundFile;
typedef struct SourceBufferInfo SourceBufferInfo;
typedef struct SourceLookup SourceLookup;
typedef struct SpawnVar SpawnVar;
typedef struct SunLightParseParams SunLightParseParams;
typedef struct ThreadDebugInfo ThreadDebugInfo;
typedef struct TraceCheckCount TraceCheckCount;
typedef struct TraceExtents TraceExtents;
typedef struct TraceThreadInfo TraceThreadInfo;
typedef struct Variable Variable;
typedef struct VariableCompileValue VariableCompileValue;
typedef struct VariableStackBuffer VariableStackBuffer;
typedef union VariableUnion VariableUnion;
typedef struct VariableValueInternal VariableValueInternal;
typedef struct VariableValue_s VariableValue_s;
typedef struct VoicePacket_t VoicePacket_t;
typedef struct WaterGlob WaterGlob;
typedef struct WaterWritable WaterWritable;
typedef struct WaveletDecode WaveletDecode;
typedef struct WaveletHuffmanDecode WaveletHuffmanDecode;
typedef struct WeaponDef WeaponDef;
typedef struct Window Window;
typedef struct XAnimCalcAnimInfo XAnimCalcAnimInfo;
typedef struct XAnimDeltaPart XAnimDeltaPart;
typedef struct XAnimDeltaPartQuat XAnimDeltaPartQuat;
typedef union XAnimDeltaPartQuatData XAnimDeltaPartQuatData;
typedef struct XAnimDeltaPartQuatDataFrames XAnimDeltaPartQuatDataFrames;
typedef struct XAnimDeltaPartTrans XAnimDeltaPartTrans;
typedef union XAnimDeltaPartTransData XAnimDeltaPartTransData;
typedef struct XAnimDeltaPartTransFrames XAnimDeltaPartTransFrames;
typedef union XAnimDynamicIndices XAnimDynamicIndices;
typedef struct XAnimEntry XAnimEntry;
typedef struct XAnimInfo XAnimInfo;
typedef struct XAnimNotifyInfo XAnimNotifyInfo;
typedef struct XAnimNotify_s XAnimNotify_s;
typedef struct XAnimParent XAnimParent;
typedef struct XAnimPart XAnimPart;
typedef struct XAnimPartQuat XAnimPartQuat;
typedef union XAnimPartQuatData XAnimPartQuatData;
typedef struct XAnimPartQuatDataFrames XAnimPartQuatDataFrames;
typedef union XAnimPartQuatFrames XAnimPartQuatFrames;
typedef struct XAnimPartTrans XAnimPartTrans;
typedef union XAnimPartTransData XAnimPartTransData;
typedef struct XAnimPartTransFrames XAnimPartTransFrames;
typedef struct XAnimParts_s XAnimParts_s;
typedef struct XAnimSimpleRotPos XAnimSimpleRotPos;
typedef struct XAnimState XAnimState;
typedef struct XAnimTime XAnimTime;
typedef struct XAnimToXModel XAnimToXModel;
typedef struct XAnim_s XAnim_s;
typedef union XAssetHeader XAssetHeader;
typedef struct XBlendInfo_s XBlendInfo_s;
typedef struct XBoneHierarchy XBoneHierarchy;
typedef struct XBoneInfo_s XBoneInfo_s;
typedef struct XModel XModel;
typedef struct XModelCollSurf_s XModelCollSurf_s;
typedef struct XModelCollTri_s XModelCollTri_s;
typedef struct XModelConfigEntry XModelConfigEntry;
typedef struct XModelLodInfo XModelLodInfo;
typedef struct XModelParts_s XModelParts_s;
typedef struct XModelSurfs_s XModelSurfs_s;
typedef struct XRigidSurface XRigidSurface;
typedef struct XSurface_s XSurface_s;
typedef struct XVertexBuffer XVertexBuffer;
typedef struct XVertexInfo_s XVertexInfo_s;
typedef struct _AILSOUNDINFO _AILSOUNDINFO;
typedef struct _D3DADAPTER_IDENTIFIER9 _D3DADAPTER_IDENTIFIER9;
typedef struct _D3DCAPS9 _D3DCAPS9;
typedef struct _D3DCOLORVALUE _D3DCOLORVALUE;
typedef struct _D3DLIGHT9 _D3DLIGHT9;
typedef struct _D3DLOCKED_BOX _D3DLOCKED_BOX;
typedef struct _D3DLOCKED_RECT _D3DLOCKED_RECT;
typedef struct _D3DMATERIAL9 _D3DMATERIAL9;
typedef struct _D3DMATRIX _D3DMATRIX;
typedef struct _D3DPRESENT_PARAMETERS_ _D3DPRESENT_PARAMETERS_;
typedef struct _D3DPSHADERCAPS2_0 _D3DPSHADERCAPS2_0;
typedef struct _D3DRECT _D3DRECT;
typedef struct _D3DSURFACE_DESC _D3DSURFACE_DESC;
typedef struct _D3DVECTOR _D3DVECTOR;
typedef struct _D3DVERTEXELEMENT9 _D3DVERTEXELEMENT9;
typedef struct _D3DVIEWPORT9 _D3DVIEWPORT9;
typedef struct _D3DVOLUME_DESC _D3DVOLUME_DESC;
typedef struct _D3DVSHADERCAPS2_0 _D3DVSHADERCAPS2_0;
typedef struct _D3DXMACRO _D3DXMACRO;
typedef struct _D3DXSHADER_CONSTANTINFO _D3DXSHADER_CONSTANTINFO;
typedef struct _D3DXSHADER_CONSTANTTABLE _D3DXSHADER_CONSTANTTABLE;
typedef struct _D3DXSHADER_TYPEINFO _D3DXSHADER_TYPEINFO;
typedef struct _DDSCAPS2 _DDSCAPS2;
typedef struct _GUID _GUID;
typedef struct animScriptCommand_t animScriptCommand_t;
typedef struct animScriptCondition_t animScriptCondition_t;
typedef struct animScriptData_t animScriptData_t;
typedef struct animScriptItem_t animScriptItem_t;
typedef struct animScript_t animScript_t;
typedef struct animStringItem_t animStringItem_t;
typedef struct animation_s animation_s;
typedef struct archivedEntityShared_t archivedEntityShared_t;
typedef struct archivedEntity_s archivedEntity_s;
typedef struct archivedSnapshot_s archivedSnapshot_s;
typedef struct areaParms_t areaParms_t;
typedef struct backing_store_struct backing_store_struct;
typedef struct bgs_t bgs_t;
typedef struct bitread_perm_state bitread_perm_state;
typedef struct bitread_working_state bitread_working_state;
typedef struct box box;
typedef struct cLeafBrushNodeChildren_t cLeafBrushNodeChildren_t;
typedef union cLeafBrushNodeData_t cLeafBrushNodeData_t;
typedef struct cLeafBrushNodeLeaf_t cLeafBrushNodeLeaf_t;
typedef struct cLeafBrushNode_s cLeafBrushNode_s;
typedef struct cLeaf_t cLeaf_t;
typedef struct cNode_t cNode_t;
typedef struct cStaticModelWritable cStaticModelWritable;
typedef struct cStaticModel_s cStaticModel_s;
typedef struct c_derived_tbl c_derived_tbl;
typedef struct cachedClient_s cachedClient_s;
typedef struct cachedSnapshot_t cachedSnapshot_t;
typedef struct cbrush_t cbrush_t;
typedef struct cbrushside_t cbrushside_t;
typedef struct centity_s centity_s;
typedef struct challenge_t challenge_t;
typedef struct clientConnection_t clientConnection_t;
typedef struct clientDebug_t clientDebug_t;
typedef struct clientInfo_t clientInfo_t;
typedef struct clientLogo_t clientLogo_t;
typedef struct clientSession_t clientSession_t;
typedef struct clientSnapshot_t clientSnapshot_t;
typedef struct clientState_s clientState_s;
typedef struct clientStatic_t clientStatic_t;
typedef struct client_s client_s;
typedef struct clipMap_t clipMap_t;
typedef struct cm_world_t cm_world_t;
typedef struct cmodel_t cmodel_t;
typedef struct columnInfo_s columnInfo_s;
typedef struct com_parse_mark_t com_parse_mark_t;
typedef struct complex_s complex_s;
typedef struct controller_info_t controller_info_t;
typedef struct corpseInfo_t corpseInfo_t;
typedef struct corpse_ent_t corpse_ent_t;
typedef struct cplane_s cplane_s;
typedef struct cspField_t cspField_t;
typedef struct d_derived_tbl d_derived_tbl;
typedef struct dheader_s dheader_s;
typedef struct directory_t directory_t;
typedef struct dirent dirent;
typedef struct dmaterial_t dmaterial_t;
typedef struct dvar_s dvar_s;
typedef struct editFieldDef_s editFieldDef_s;
typedef struct entityHandler_t entityHandler_t;
typedef struct entityShared_t entityShared_t;
typedef struct entityState_s entityState_s;
typedef struct field_t field_t;
typedef struct fileData_s fileData_s;
typedef struct fileHandleData_t fileHandleData_t;
typedef struct fileInPack_s fileInPack_s;
typedef struct file_in_zip_read_info_s file_in_zip_read_info_s;
typedef struct function_frame_t function_frame_t;
typedef struct function_stack_t function_stack_t;
typedef struct gameTypeScript_t gameTypeScript_t;
typedef struct game_hudelem_field_t game_hudelem_field_t;
typedef struct game_hudelem_s game_hudelem_s;
typedef struct gclient_s gclient_s;
typedef struct gentity_s gentity_s;
typedef struct gitem_s gitem_s;
typedef struct grenade_ent_t grenade_ent_t;
typedef union hudelem_color_t hudelem_color_t;
typedef struct hudelem_s hudelem_s;
typedef struct huff_entropy_decoder huff_entropy_decoder;
typedef struct huff_entropy_encoder huff_entropy_encoder;
typedef struct huff_t huff_t;
typedef struct huffman_t huffman_t;
typedef struct hunkHeader_t hunkHeader_t;
typedef struct hunkUsed_t hunkUsed_t;
typedef struct inflate_blocks_state inflate_blocks_state;
typedef struct inflate_codes_state inflate_codes_state;
typedef struct inflate_huft_s inflate_huft_s;
typedef struct infoParm_t infoParm_t;
typedef struct internal_state internal_state;
typedef union itemDefData_t itemDefData_t;
typedef struct itemDef_s itemDef_s;
typedef struct item_ent_t item_ent_t;
typedef struct jpeg_alloc jpeg_alloc;
typedef struct jpeg_c_coef_controller jpeg_c_coef_controller;
typedef struct jpeg_c_main_controller jpeg_c_main_controller;
typedef struct jpeg_c_prep_controller jpeg_c_prep_controller;
typedef struct jpeg_color_converter jpeg_color_converter;
typedef struct jpeg_color_deconverter jpeg_color_deconverter;
typedef struct jpeg_color_quantizer jpeg_color_quantizer;
typedef struct jpeg_common_struct jpeg_common_struct;
typedef struct jpeg_comp_master jpeg_comp_master;
typedef struct jpeg_component_info jpeg_component_info;
typedef struct jpeg_compress_struct jpeg_compress_struct;
typedef struct jpeg_d_coef_controller jpeg_d_coef_controller;
typedef struct jpeg_d_main_controller jpeg_d_main_controller;
typedef struct jpeg_d_post_controller jpeg_d_post_controller;
typedef struct jpeg_decomp_master jpeg_decomp_master;
typedef struct jpeg_decompress_struct jpeg_decompress_struct;
typedef struct jpeg_destination_mgr jpeg_destination_mgr;
typedef struct jpeg_downsampler jpeg_downsampler;
typedef struct jpeg_entropy_decoder jpeg_entropy_decoder;
typedef struct jpeg_entropy_encoder jpeg_entropy_encoder;
typedef struct jpeg_error_mgr jpeg_error_mgr;
typedef struct jpeg_forward_dct jpeg_forward_dct;
typedef struct jpeg_input_controller jpeg_input_controller;
typedef struct jpeg_inverse_dct jpeg_inverse_dct;
typedef struct jpeg_marker_reader jpeg_marker_reader;
typedef struct jpeg_marker_struct jpeg_marker_struct;
typedef struct jpeg_marker_writer jpeg_marker_writer;
typedef struct jpeg_memory_mgr jpeg_memory_mgr;
typedef struct jpeg_progress_mgr jpeg_progress_mgr;
typedef struct jpeg_scan_info jpeg_scan_info;
typedef struct jpeg_source_mgr jpeg_source_mgr;
typedef struct jpeg_upsampler jpeg_upsampler;
typedef struct jvirt_barray_control jvirt_barray_control;
typedef struct jvirt_sarray_control jvirt_sarray_control;
typedef union large_pool_struct large_pool_struct;
typedef struct leafList_s leafList_s;
typedef struct lerpFrame_t lerpFrame_t;
typedef struct level_locals_t level_locals_t;
typedef struct listBoxDef_s listBoxDef_s;
typedef struct loadAnim_t loadAnim_t;
typedef struct lump_t lump_t;
typedef struct menuDef_t menuDef_t;
typedef union mnode_info_t mnode_info_t;
typedef struct mnode_leaf_t mnode_leaf_t;
typedef struct mnode_node_t mnode_node_t;
typedef struct mnode_t mnode_t;
typedef struct mover_ent_t mover_ent_t;
typedef struct msg_t msg_t;
typedef struct multiDef_s multiDef_s;
typedef struct my_coef_controller my_coef_controller;
typedef struct my_color_converter my_color_converter;
typedef struct my_color_deconverter my_color_deconverter;
typedef struct my_comp_master my_comp_master;
typedef struct my_cquantizer my_cquantizer;
typedef struct my_decomp_master my_decomp_master;
typedef struct my_destination_mgr my_destination_mgr;
typedef struct my_downsampler my_downsampler;
typedef struct my_fdct_controller my_fdct_controller;
typedef struct my_idct_controller my_idct_controller;
typedef struct my_input_controller my_input_controller;
typedef struct my_main_controller my_main_controller;
typedef struct my_marker_reader my_marker_reader;
typedef struct my_marker_writer my_marker_writer;
typedef struct my_memory_mgr my_memory_mgr;
typedef struct my_post_controller my_post_controller;
typedef struct my_prep_controller my_prep_controller;
typedef struct my_upsampler my_upsampler;
typedef struct netProfileInfo_t netProfileInfo_t;
typedef struct netProfilePacket_t netProfilePacket_t;
typedef struct netProfileStream_t netProfileStream_t;
typedef struct netadr_t netadr_t;
typedef struct netchan_t netchan_t;
typedef struct nodetype nodetype;
typedef struct objective_t objective_t;
typedef struct orientation_t orientation_t;
typedef struct pack_t pack_t;
typedef struct parseInfo_t parseInfo_t;
typedef struct pc_token_s pc_token_s;
typedef struct phuff_entropy_decoder phuff_entropy_decoder;
typedef struct phuff_entropy_encoder phuff_entropy_encoder;
typedef struct playerState_s playerState_s;
typedef struct playerTeamState_t playerTeamState_t;
typedef struct pmoveHandler_t pmoveHandler_t;
typedef union qfile_gus qfile_gus;
typedef struct qfile_us qfile_us;
typedef struct qtime_s qtime_s;
typedef struct r_global_permanent_t r_global_permanent_t;
typedef struct r_globals_load_t r_globals_load_t;
typedef struct r_globals_t r_globals_t;
typedef struct r_ib_state_t r_ib_state_t;
typedef struct r_lightmapGroup_t r_lightmapGroup_t;
typedef struct r_lightmapMerge_t r_lightmapMerge_t;
typedef struct r_vb_state_t r_vb_state_t;
typedef struct rectDef_s rectDef_s;
typedef struct refdef_s refdef_s;
typedef struct savable_state savable_state;
typedef struct scrAnimGlob_t scrAnimGlob_t;
typedef struct scrAnimPub_t scrAnimPub_t;
typedef struct scrCompileGlob_t scrCompileGlob_t;
typedef struct scrCompilePub_t scrCompilePub_t;
typedef struct scrMemTreeGlob_t scrMemTreeGlob_t;
typedef struct scrMemTreePub_t scrMemTreePub_t;
typedef struct scrParserGlob_t scrParserGlob_t;
typedef struct scrParserPub_t scrParserPub_t;
typedef struct scrStringGlob_t scrStringGlob_t;
typedef struct scrVarGlob_t scrVarGlob_t;
typedef struct scrVarPub_t scrVarPub_t;
typedef struct scrVmGlob_t scrVmGlob_t;
typedef struct scrVmPub_t scrVmPub_t;
typedef struct scr_anim_s scr_anim_s;
typedef struct scr_animtree_t scr_animtree_t;
typedef struct scr_block_s scr_block_s;
typedef struct scr_classStruct_t scr_classStruct_t;
typedef struct scr_const_t scr_const_t;
typedef struct scr_data_t scr_data_t;
typedef struct scr_entref_t scr_entref_t;
typedef struct scr_localVar_t scr_localVar_t;
typedef struct searchpath_s searchpath_s;
typedef struct serverInfo_t serverInfo_t;
typedef struct serverStatic_t serverStatic_t;
typedef struct server_t server_t;
typedef union small_pool_struct small_pool_struct;
typedef struct snapshotEntityNumbers_t snapshotEntityNumbers_t;
typedef struct snd_alias_list_t snd_alias_list_t;
typedef struct snd_alias_t snd_alias_t;
typedef struct spawn_t spawn_t;
typedef struct srfPoly_t srfPoly_t;
typedef struct srfTriangles_t srfTriangles_t;
typedef struct staticmodeltrace_t staticmodeltrace_t;
typedef struct stream_dest_info_t stream_dest_info_t;
typedef struct stream_source_info_t stream_source_info_t;
typedef struct sunflare_t sunflare_t;
typedef struct svEntity_s svEntity_s;
typedef union sval_u sval_u;
typedef struct svscmd_info_t svscmd_info_t;
typedef struct sysEvent_t sysEvent_t;
typedef struct tagInfo_s tagInfo_s;
typedef struct tagPOINT tagPOINT;
typedef struct tagRECT tagRECT;
typedef struct tempBanSlot_t tempBanSlot_t;
typedef struct tm tm;
typedef struct tm_unz_s tm_unz_s;
typedef struct trDebugLine_t trDebugLine_t;
typedef struct trDebugString_t trDebugString_t;
typedef struct trStatistics_t trStatistics_t;
typedef struct trXSkin_t trXSkin_t;
typedef struct trace_t trace_t;
typedef struct trajectory_t trajectory_t;
typedef struct trigger_ent_t trigger_ent_t;
typedef struct trigger_info_t trigger_info_t;
typedef struct turretInfo_s turretInfo_s;
typedef struct unz_file_info_internal_s unz_file_info_internal_s;
typedef struct unz_file_info_s unz_file_info_s;
typedef struct unz_global_info_s unz_global_info_s;
typedef struct unz_s unz_s;
typedef struct useList_t useList_t;
typedef struct usercmd_s usercmd_s;
typedef struct va_info_t va_info_t;
typedef struct vidConfig_t vidConfig_t;
typedef struct viewLerpWaypoint_s viewLerpWaypoint_s;
typedef struct water_t water_t;
typedef struct working_state working_state;
typedef struct worldContents_s worldContents_s;
typedef struct worldSector_s worldSector_s;
typedef struct worldTree_s worldTree_s;
typedef struct z_stream_s z_stream_s;
typedef enum CubemapShot CubemapShot;
#ifndef COD2_SDK_TYPES
typedef enum D3DBACKBUFFER_TYPE D3DBACKBUFFER_TYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DDEVTYPE D3DDEVTYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DFOGMODE D3DFOGMODE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DLIGHTTYPE D3DLIGHTTYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DMULTISAMPLE_TYPE D3DMULTISAMPLE_TYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DPOOL D3DPOOL;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DPRIMITIVETYPE D3DPRIMITIVETYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DQUERYTYPE D3DQUERYTYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DRENDERSTATETYPE D3DRENDERSTATETYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DSAMPLERSTATETYPE D3DSAMPLERSTATETYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DSTATEBLOCKTYPE D3DSTATEBLOCKTYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DSWAPEFFECT D3DSWAPEFFECT;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DTEXTURESTAGESTATETYPE D3DTEXTURESTAGESTATETYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DTEXTURETRANSFORMFLAGS D3DTEXTURETRANSFORMFLAGS;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DTRANSFORMSTATETYPE D3DTRANSFORMSTATETYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DXINCLUDE_TYPE D3DXINCLUDE_TYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DXPARAMETER_CLASS D3DXPARAMETER_CLASS;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DXPARAMETER_TYPE D3DXPARAMETER_TYPE;
#endif
typedef enum DpvsClipChildren DpvsClipChildren;
typedef enum DpvsForceBevels DpvsForceBevels;
typedef enum DvarSetSource DvarSetSource;
typedef enum DxCapsResponse DxCapsResponse;
typedef enum FogColorSrcEnum FogColorSrcEnum;
typedef enum Format Format;
typedef enum FsListBehavior FsListBehavior;
typedef enum GfxDrawGroupType GfxDrawGroupType;
typedef enum GfxDrawSurfOrder GfxDrawSurfOrder;
typedef enum GfxFogOffset GfxFogOffset;
typedef enum GfxLightType GfxLightType;
typedef enum GfxOptimizedVertexSource GfxOptimizedVertexSource;
typedef enum GfxRenderTargetId GfxRenderTargetId;
typedef enum GfxViewportBehavior GfxViewportBehavior;
typedef enum JPEG_MARKER JPEG_MARKER;
typedef enum J_BUF_MODE J_BUF_MODE;
typedef enum J_COLOR_SPACE J_COLOR_SPACE;
typedef enum J_DCT_METHOD J_DCT_METHOD;
typedef enum J_DITHER_MODE J_DITHER_MODE;
typedef enum MaterialShaderType MaterialShaderType;
typedef enum MaterialTechniqueType MaterialTechniqueType;
typedef enum MaterialTextureSource MaterialTextureSource;
typedef enum MaterialVertexDeclType MaterialVertexDeclType;
typedef enum MtlParseSuccess MtlParseSuccess;
typedef enum MtlTextureFunctionValidDx7 MtlTextureFunctionValidDx7;
typedef enum OffhandClass OffhandClass;
typedef enum RenderTargetUsage RenderTargetUsage;
typedef enum _D3DCUBEMAP_FACES _D3DCUBEMAP_FACES;
typedef enum _D3DFORMAT _D3DFORMAT;
typedef enum _D3DRESOURCETYPE _D3DRESOURCETYPE;
typedef enum _D3DTEXTUREFILTERTYPE _D3DTEXTUREFILTERTYPE;
typedef enum aistateEnum_t aistateEnum_t;
typedef enum animBodyPart_t animBodyPart_t;
typedef enum animScriptParseMode_t animScriptParseMode_t;
typedef enum c_pass_type c_pass_type;
typedef enum clientConnected_t clientConnected_t;
typedef enum connstate_t connstate_t;
typedef enum e_status e_status;
typedef enum fieldtype_t fieldtype_t;
typedef enum fsMode_t fsMode_t;
typedef enum he_type_t he_type_t;
typedef enum hudelem_update_t hudelem_update_t;
typedef enum inflate_block_mode inflate_block_mode;
typedef enum inflate_codes_mode inflate_codes_mode;
typedef enum itemType_t itemType_t;
typedef enum netadrtype_t netadrtype_t;
typedef enum netsrc_t netsrc_t;
typedef enum objectiveState_t objectiveState_t;
typedef enum print_msg_type_t print_msg_type_t;
typedef enum proneCheckType_t proneCheckType_t;
typedef enum refEntityType_t refEntityType_t;
typedef enum scriptAnimEventTypes_t scriptAnimEventTypes_t;
typedef enum scriptAnimMoveTypes_t scriptAnimMoveTypes_t;
typedef enum serverState_t serverState_t;
typedef enum sessionState_t sessionState_t;
typedef enum snd_alias_type_t snd_alias_type_t;
typedef enum surfaceType_t surfaceType_t;
typedef enum svscmd_type svscmd_type;
typedef enum sysEventType_t sysEventType_t;
typedef enum team_t team_t;
typedef enum trType_t trType_t;
typedef enum weapClass_t weapClass_t;
typedef enum weapOverlayReticle_t weapOverlayReticle_t;
typedef enum weapProjExposion_t weapProjExposion_t;
typedef enum weapSlot_t weapSlot_t;
typedef enum weapStance_t weapStance_t;
typedef enum weapType_t weapType_t;
typedef struct _AILSOUNDINFO AILSOUNDINFO;
#ifndef COD2_SDK_TYPES
typedef struct _D3DCAPS9 D3DCAPS9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DCOLORVALUE D3DCOLORVALUE;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DMATRIX D3DMATRIX;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DPSHADERCAPS2_0 D3DPSHADERCAPS2_0;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DRECT D3DRECT;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DVECTOR D3DVECTOR;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DVIEWPORT9 D3DVIEWPORT9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DVSHADERCAPS2_0 D3DVSHADERCAPS2_0;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DXMACRO D3DXMACRO;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DXSHADER_CONSTANTTABLE D3DXSHADER_CONSTANTTABLE;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DXSHADER_TYPEINFO D3DXSHADER_TYPEINFO;
#endif
typedef struct _DDSCAPS2 DDSCAPS2;
#ifndef COD2_SDK_TYPES
typedef struct DObjAnimMat_s DObjAnimMat;
#endif
typedef struct DObjSkelMat_s DObjSkelMat;
typedef struct Font_s Font;
#ifndef COD2_SDK_TYPES
typedef struct _GUID GUID;
#endif
typedef struct MaterialConstantDefObj MaterialConstantDef;
#ifndef COD2_SDK_TYPES
typedef struct tagRECT RECT;
#endif
typedef struct VariableValue_s VariableValue;
typedef struct XBlendInfo_s XBlendInfo;
#ifndef COD2_SDK_TYPES
typedef struct XBoneInfo_s XBoneInfo;
#endif
typedef struct XModelCollSurf_s XModelCollSurf;
typedef struct XModelCollTri_s XModelCollTri;
typedef struct XModelParts_s XModelParts;
typedef struct XModelSurfs_s XModelSurfs;
#ifndef COD2_SDK_TYPES
typedef struct XSurface_s XSurface;
#endif
typedef struct XVertexInfo_s XVertexInfo;
typedef struct animation_s animation_t;
typedef struct archivedEntity_s archivedEntity_t;
typedef struct archivedSnapshot_s archivedSnapshot_t;
typedef struct backing_store_struct backing_store_info;
typedef struct cLeafBrushNode_s cLeafBrushNode_t;
typedef struct cStaticModel_s cStaticModel_t;
typedef struct cachedClient_s cachedClient_t;
typedef struct clientState_s clientState_t;
typedef struct client_s client_t;
typedef struct columnInfo_s columnInfo_t;
typedef struct complex_s complex_t;
typedef struct cplane_s cplane_t;
typedef struct dheader_s dheader_t;
typedef struct editFieldDef_s editFieldDef_t;
typedef struct entityState_s entityState_t;
typedef struct fileData_s fileData_t;
typedef struct fileInPack_s fileInPack_t;
typedef struct game_hudelem_s game_hudelem_t;
typedef struct gclient_s gclient_t;
typedef struct gentity_s gentity_t;
typedef struct gitem_s gitem_t;
typedef struct hudelem_s hudelem_t;
typedef struct inflate_blocks_state inflate_blocks_statef;
typedef struct inflate_codes_state inflate_codes_statef;
typedef struct inflate_huft_s inflate_huft;
typedef struct itemDef_s itemDef_t;
typedef struct listBoxDef_s listBoxDef_t;
typedef struct multiDef_s multiDef_t;
typedef struct nodetype node_t;
typedef struct pc_token_s pc_token_t;
typedef struct playerState_s playerState_t;
typedef union qfile_gus qfile_gut;
typedef struct qfile_us qfile_ut;
typedef struct rectDef_s rectDef_t;
typedef struct refdef_s refdef_t;
typedef struct scr_anim_s scr_anim_t;
typedef struct scr_block_s scr_block_t;
typedef struct searchpath_s searchpath_t;
typedef struct svEntity_s svEntity_t;
typedef union sval_u sval_t;
typedef struct tm_unz_s tm_unz;
typedef struct turretInfo_s turretInfo_t;
typedef struct unz_file_info_s unz_file_info;
typedef struct unz_file_info_internal_s unz_file_info_internal;
typedef struct unz_global_info_s unz_global_info;
typedef struct usercmd_s usercmd_t;
typedef struct worldContents_s worldContents_t;
typedef struct worldSector_s worldSector_t;
typedef struct worldTree_s worldTree_t;
typedef struct z_stream_s z_stream;
#ifndef COD2_SDK_TYPES
typedef unsigned char BYTE;
#endif
#ifndef COD2_SDK_TYPES
typedef unsigned char Bool;
#endif
typedef unsigned char Boolean;
typedef unsigned char Bytef;
#ifndef COD2_SDK_TYPES
typedef char CHAR;
#endif
#ifndef COD2_SDK_TYPES
typedef _D3DFORMAT D3DFORMAT;
#endif
#ifndef COD2_SDK_TYPES
typedef _D3DRESOURCETYPE D3DRESOURCETYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef _D3DXSHADER_CONSTANTINFO D3DXSHADER_CONSTANTINFO;
#endif
typedef int DCTELEM;
#ifndef COD2_SDK_TYPES
typedef long unsigned int DWORD;
#endif
typedef float FLOAT_MULT_TYPE;
typedef unsigned int GfxDrawSurfSort;
typedef unsigned char GfxImageCategory;
typedef GfxImage * GfxImagePtr;
typedef IDirect3DPixelShader9 GfxPixelShader;
typedef byte GfxSamplerState;
typedef IDirect3DVertexShader9 GfxVertexShader;
#ifndef COD2_SDK_TYPES
typedef jpeg_alloc * HANDLE;
#endif
#ifndef COD2_SDK_TYPES
typedef HINSTANCE__ * HINSTANCE;
#endif
#ifndef COD2_SDK_TYPES
typedef HWND__ * HWND;
#endif
typedef short unsigned int HashIndex;
typedef int IFAST_MULT_TYPE;
#ifndef COD2_SDK_TYPES
typedef int INT;
#endif
#ifndef COD2_SDK_TYPES
typedef short int INT16;
#endif
#ifndef COD2_SDK_TYPES
typedef int INT32;
#endif
typedef int ISLOW_MULT_TYPE;
typedef void (*JBLOCKROW)();
typedef short int JCOEF;
typedef unsigned int JDIMENSION;
typedef unsigned char JOCTET;
typedef boolean (*JSAMPARRAY)();
typedef unsigned char JSAMPLE;
typedef int LOCFSERROR;
#ifndef COD2_SDK_TYPES
typedef long int LONG;
#endif
#ifndef COD2_SDK_TYPES
typedef const jpeg_alloc * LPCVOID;
#endif
#ifndef COD2_SDK_TYPES
typedef tagRECT * LPRECT;
#endif
#ifndef COD2_SDK_TYPES
typedef jpeg_alloc * LPVOID;
#endif
typedef unsigned char MaterialConstantSource;
typedef struct Material * MaterialHandle;
typedef unsigned char MaterialStreamDest;
typedef unsigned char MaterialStreamSource;
typedef int (*ODITHER_MATRIX_PTR)[16];
typedef void (*ScriptCallbackHudElem)();
typedef short unsigned int ScriptString;
typedef long int Size;
typedef byte SoundAlias;
typedef byte TextureSemantic;
#ifndef COD2_SDK_TYPES
typedef short unsigned int UINT16;
#endif
#ifndef COD2_SDK_TYPES
typedef unsigned char UINT8;
#endif
typedef unsigned char UInt8;
#ifndef COD2_SDK_TYPES
typedef short unsigned int WORD;
#endif
typedef XAnimParts_s XAnimParts;
typedef int XPartBits[4];
typedef short int XQuat[4];
typedef short int XQuat2[2];
typedef char * __builtin_va_list;
typedef float __m128[4];
typedef backing_store_struct * backing_store_ptr;
typedef box * boxptr;
typedef void (*downsample1_ptr)();
#ifndef COD2_SDK_TYPES
typedef int fileHandle_t;
#endif
typedef float float16;
typedef void (*float_DCT_method_ptr)();
typedef int (*fn_think)();
typedef void (*fn_touch)(struct gentity_s *, struct gentity_s *, int);
typedef unsigned int (*fn_use)();
typedef void (*forward_DCT_method_ptr)();
typedef double (*free_func)();
typedef huff_entropy_decoder * huff_entropy_ptr;
typedef void (*inverse_DCT_method_ptr)();
typedef jpeg_common_struct * j_common_ptr;
typedef jpeg_compress_struct * j_compress_ptr;
typedef jpeg_decompress_struct * j_decompress_ptr;
typedef boolean (*jpeg_marker_parser_method)();
typedef jpeg_marker_struct * jpeg_saved_marker_ptr;
typedef struct jvirt_barray_control * jvirt_barray_ptr;
typedef struct jvirt_sarray_control * jvirt_sarray_ptr;
typedef large_pool_struct * large_pool_ptr;
typedef my_color_deconverter * my_cconvert_ptr;
typedef my_coef_controller * my_coef_ptr;
typedef my_cquantizer * my_cquantize_ptr;
typedef my_destination_mgr * my_dest_ptr;
typedef my_downsampler * my_downsample_ptr;
typedef my_idct_controller * my_idct_ptr;
typedef my_input_controller * my_inputctl_ptr;
typedef my_main_controller * my_main_ptr;
typedef short unsigned int (*my_marker_ptr)[256];
typedef my_decomp_master * my_master_ptr;
typedef my_memory_mgr * my_mem_ptr;
typedef my_post_controller * my_post_ptr;
typedef my_prep_controller * my_prep_ptr;
typedef my_upsampler * my_upsample_ptr;
typedef phuff_entropy_decoder * phuff_entropy_ptr;
typedef void (*pmove_PlayerEvent)();
typedef int (*pmove_pointcontents)();
typedef void (*pmove_trace)(struct trace_t *, const float *, const float *, const float *, const float *, int, int);
typedef short unsigned int r_index_t;
typedef int scr_func_t;
typedef short unsigned int scr_string_t;
typedef small_pool_struct * small_pool_ptr;
typedef unsigned int uInt;
typedef long unsigned int uLong;
typedef void (*upsample1_ptr)();
#ifndef COD2_SDK_TYPES
typedef float vec_t;
#endif
typedef unsigned char * voidp;
typedef unsigned char * voidpf;
#ifndef COD2_SDK_TYPES
typedef void (*xcommand_t)();
#endif
typedef z_stream * z_streamp;
typedef Boolean (*string)();
#ifndef COD2_SDK_TYPES
typedef const CHAR * LPCSTR;
#endif
#ifndef COD2_SDK_TYPES
typedef CHAR * LPSTR;
#endif
#ifndef COD2_SDK_TYPES
typedef DWORD D3DCOLOR;
#endif
typedef Font * FontHandle;
typedef GfxImagePtr GfxLightmapArray[4];
typedef INT16 FSERROR;
typedef INT32 bit_buf_type;
typedef JBLOCKROW * JBLOCKARRAY;
typedef JCOEF JBLOCK[64];
typedef JCOEF * JCOEFPTR;
typedef JSAMPARRAY * JSAMPIMAGE;
typedef JSAMPARRAY (*hist3d)[257];
typedef JSAMPLE * JSAMPROW;
typedef UINT16 histcell;
typedef UInt8 Byte;
typedef __builtin_va_list __gnuc_va_list;
typedef rectDef_t UiRectangle;
typedef uInt uIntf;
typedef uLong (*check_func)();
typedef uLong uLongf;
#ifndef COD2_SDK_TYPES
typedef vec_t vec2_t[2];
#endif
#ifndef COD2_SDK_TYPES
typedef vec_t vec3_t[3];
#endif
#ifndef COD2_SDK_TYPES
typedef vec_t vec4_t[4];
#endif
typedef voidp unzFile;
typedef voidpf (*alloc_func)();
typedef FSERROR * FSERRPTR;
typedef histcell hist1d[32];
#ifndef COD2_SDK_TYPES
typedef __gnuc_va_list va_list;
#endif
typedef vec3_t GfxPackedVector;
struct AntilagClientStore {
    vec3_t realClientPositions[64];
    Bool clientMoved[64];
};
#ifndef COD2_SDK_TYPES
struct CardMemory {
    int platform[2];
};
#endif
struct CodeConstantSource {
    const char *name;
    MaterialConstantSource source;
    intptr_t subtable;
    int arrayCount;
    int arrayStride;
};
struct CodeSamplerSource {
    const char *name;
    MaterialTextureSource source;
    intptr_t subtable;
    int arrayCount;
    int arrayStride;
};
union CollisionAabbTreeIndex {
    int firstChildIndex;
    int partitionIndex;
};
struct DObjAnimMat_s {
    float quat[4];
    float trans[3];
    float transWeight;
};
struct DObjModel_s {
    struct XModel *model;
    const char *boneName;
    qboolean ignoreCollision;
};
struct DObjSkelMat_s {
    float axis[3][4];
    float origin[4];
};
struct DObjTrace_s {
    float fraction;
    int surfaceflags;
    vec3_t normal;
    short unsigned int partName;
    short unsigned int partGroup;
};
struct DObj_s {
    XAnimTree *tree;
    DSkel *skel;
    int timeStamp;
    short unsigned int *animToModel;
    short unsigned int duplicateParts;
    volatile int locked;
    unsigned char numModels;
    unsigned char numBones;
    unsigned char ignoreCollision;
    XModel * models[8];
    unsigned char modelParents[8];
    unsigned char matOffset[8];
    vec3_t mins;
    vec3_t maxs;
};
struct DSkel {
    int animPartBits[4];
    int controlPartBits[4];
    int skelPartBits[4];
    DObjAnimMat mat[1];
};
struct DebugGlobals {
    vec3_t *verts;
    int vertCount;
    int vertLimit;
    GfxDebugPoly *polys;
    int polyCount;
    int polyLimit;
    trDebugString_t *strings;
    int stringCount;
    int stringLimit;
    trDebugString_t *externStrings;
    int externStringCount;
    int externMaxStringCount;
    trDebugLine_t *lines;
    int lineCount;
    int lineLimit;
    trDebugLine_t *externLines;
    int externLineCount;
    int externMaxLineCount;
    GfxDebugPlume *plumes;
    int plumeCount;
    int plumeLimit;
};
struct DiskGfxAabbTree {
    int firstSurface;
    int surfaceCount;
    int childCount;
};
struct DiskGfxCell {
    vec3_t mins;
    vec3_t maxs;
    int aabbTreeIndex;
    int firstPortal;
    int portalCount;
    int firstCullGroup;
    int cullGroupCount;
    int firstOccluder;
    int occluderCount;
};
struct DiskGfxCullGroup {
    vec3_t mins;
    vec3_t maxs;
    int firstSurface;
    int surfaceCount;
};
struct DiskGfxOccluder {
    int firstPlane;
    short int planeCount;
    short int edgeCount;
    int firstEdge;
    int firstPortalVertex;
    short int portalVertexCount;
};
struct DiskGfxOccluderEdge {
    byte planeIndex[2];
    byte vertexIndex[2];
};
struct DiskGfxPortal {
    int planeIndex;
    int cellIndex;
    int firstPortalVertex;
    int portalVertexCount;
};
struct DiskLeaf {
    int cluster;
    int area;
    int firstCollAabbIndex;
    int collAabbCount;
    int firstLeafBrush;
    int numLeafBrushes;
    int cellNum;
    int firstLightIndex;
    int numLights;
};
struct DpvsDebug {
    Bool drawWorld;
    Bool drawEntities;
    Bool drawSModels;
    Bool drawXModels;
    Bool drawBModels;
};
union DpvsPlaneInfo {
    byte frontal;
    byte ignoreStackLevel;
};
struct DpvsPlane {
    vec4_t coeffs;
    byte side[3];
    union DpvsPlaneInfo u;
};
struct DpvsGlobals {
    struct DpvsPlane eyePlane;
    struct DpvsPlane farPlane;
    struct DpvsPlane *clipPlanes;
    struct DpvsPlane *farPlanePtr;
    const D3DMATRIX *viewProjectionMatrix;
    const D3DMATRIX *inverseViewProjectionMatrix;
    int occluderCount;
    GfxOccluder **occluderList;
    int viewPlaneCount;
    struct DpvsPlane *viewPlanes;
    vec3_t eyePos;
    float eyeW;
    int portalQueueCount;
    GfxPortal **portalQueue;
    void *portalPool;
    byte drawWorld;
    byte drawEntities;
    byte drawSmodels;
    byte drawXmodels;
    byte drawBmodels;
    byte _tail[119];
};
COD2_ASSERT_FIELD(struct DpvsGlobals, eyePlane,                    0x00);
COD2_ASSERT_FIELD(struct DpvsGlobals, farPlane,                    0x14);
COD2_ASSERT_FIELD(struct DpvsGlobals, clipPlanes,                  0x28);
COD2_ASSERT_FIELD(struct DpvsGlobals, farPlanePtr,                 0x2c);
COD2_ASSERT_FIELD(struct DpvsGlobals, viewProjectionMatrix,        0x30);
COD2_ASSERT_FIELD(struct DpvsGlobals, inverseViewProjectionMatrix, 0x34);
COD2_ASSERT_FIELD(struct DpvsGlobals, occluderCount,               0x38);
COD2_ASSERT_FIELD(struct DpvsGlobals, occluderList,                0x3c);
COD2_ASSERT_FIELD(struct DpvsGlobals, viewPlaneCount,              0x40);
COD2_ASSERT_FIELD(struct DpvsGlobals, viewPlanes,                  0x44);
COD2_ASSERT_FIELD(struct DpvsGlobals, eyePos,                      0x48);
COD2_ASSERT_FIELD(struct DpvsGlobals, eyeW,                        0x54);
COD2_ASSERT_FIELD(struct DpvsGlobals, portalQueueCount,            0x58);
COD2_ASSERT_FIELD(struct DpvsGlobals, portalQueue,                 0x5c);
COD2_ASSERT_FIELD(struct DpvsGlobals, portalPool,                  0x60);
COD2_ASSERT_FIELD(struct DpvsGlobals, drawWorld,                   0x64);
COD2_ASSERT_FIELD(struct DpvsGlobals, drawBmodels,                 0x68);
COD2_ASSERT_SIZE (struct DpvsGlobals, 224);
#ifndef COD2_SDK_TYPES
union DvarLimits {
    struct { int stringCount; const char * *strings; } enumeration;
    struct { int min; int max; } integer;
    struct { float min; float max; } value;
    struct { vec_t min; vec_t max; } vector;
};
#endif
#ifndef COD2_SDK_TYPES
union DvarValue {
    Bool enabled;
    int integer;
    float value;
    vec_t *vector;
    const char *string;
    byte color[4];
};
#endif
struct FxArchive {
    struct MemoryFile *memFile;
    char isReading;
    char unusedFlag;
    char pad[2];
    int byteCounter;
    int repeatCount;
    int zeroCount;
    int startPos;
};
struct FxBoltFramePtr {
    union {
        struct FxBoltFrame *value;
        int _placeholder;
    };
};
struct FxBoltInfo {
    int dobjHandle;
    int boneIndex;
};
#include "EffectsCore/FxCamera.h"
struct FxCurveIterator {
    const FxCurve *master;
    int currentKeyIndex;
};
struct FxChannelInstance {
    struct FxCurveIterator curveIterator;
    float scale;
};
struct FxImpactTable {
    const char *name;
    struct FxEffectDef **table;
};
struct GfxBrushModel {
    vec3_t bounds[2];
    int surfaceCount;
    int startSurfIndex;
};
struct GfxCellWritable {
    int markCount;
};
struct GfxCmdArray {
    byte cmds[0x1800000];
    int usedTotal;
    int usedCritical;
    GfxCmdHeader *lastCmd;
};
#ifndef COD2_SDK_TYPES
struct GfxCmdHeader {
    short unsigned int id;
    short unsigned int byteCount;
};
#endif
union GfxColor {
    unsigned int packed;
    byte array[4];
};
struct GfxCullGroupDynamic {
    int viewCount;
};
struct GfxDrawSurf {
    GfxDrawSurfSort sort;
    const surfaceType_t *surface;
};
struct GfxFog {
    GfxFogOffset techniqueOffset;
    int startTime;
    int finishTime;
    union GfxColor color;
    float fogStart;
    float fogEnd;
    float density;
    Bool registered;
    Bool drawSky;
    Bool clearScreen;
};
struct GfxImageFilterPass {
    const Material *material;
    float srcWidth;
    float srcHeight;
    int dstWidth;
    int dstHeight;
    int tapHalfCount;
    vec4_t tapOffsetsAndWeights[8];
};
struct GfxImageLoadDef {
    byte format;
    byte flags;
    short int dimensions[3];
    byte *data;
    int resourceSize;
};
struct GfxLightDir {
    vec3_t ambientColor;
};
struct GfxLightGrid {
    int pointCount;
    GfxLightGridPoint *points;
    int colorCount;
    GfxLightGridColors *colors;
};
#ifndef COD2_SDK_TYPES
struct GfxLightImage {
    GfxImage *image;
    GfxSamplerState samplerState;
};
#endif
union GfxLightInfo {
    struct GfxLightDir dir;
};
struct GfxLight {
    GfxLightDef *def;
    vec4_t position;
    vec3_t color;
    union GfxLightInfo u;
};
#ifndef COD2_SDK_TYPES
struct GfxLodParms {
    vec3_t origin;
    float scale;
    float bias;
};
#endif
union GfxModel {
    const struct DObj_s *obj;
    const struct XModel *model;
    const struct GfxBrushModel *bmodel;
    const void *data;
};
struct GfxModelSurface {
    surfaceType_t surfType;
    XSurface *xsurf;
};
struct GfxPortalWritable {
    Bool isQueued;
    Bool isAncestor;
    GfxPortal *queuedParent;
};
#ifndef COD2_SDK_TYPES
struct GfxRenderTarget {
    GfxImage *image;
    IDirect3DSurface9 *colorSurface;
    IDirect3DSurface9 *depthStencilSurface;
    int width;
    int height;
};
#endif
struct GfxSModelCachedVertex {
    vec3_t xyz;
    vec3_t normal;
    GfxColor color;
    vec2_t texCoord;
    short unsigned int baseLightingCoords[2];
    vec3_t binormal;
    vec3_t tangent;
};
struct GfxSModelCachedVertexDx7 {
    vec3_t xyz;
    GfxColor color;
    vec2_t texCoord;
};
#ifndef COD2_SDK_TYPES
struct GfxSceneDef {
    int time;
    float floatTime;
    int entityCount;
    GfxEntity *entities;
};
#endif
struct GfxSceneEntity {
    int refCount;
    union GfxModel u;
    const struct centity_s *cent;
    volatile int cullState;
    int surfCount;
    vec3_t curMins;
    vec3_t curMaxs;
    const Material * *materials;
    surfaceType_t *surfs;
};
struct GfxSceneModelCellRef {
    int entIndex;
    vec3_t mins;
    vec3_t maxs;
    intptr_t next;
};
struct GfxSurfaceDynamic {
    int viewCount;
};
#ifndef COD2_SDK_TYPES
union GfxTexture {
    IDirect3DBaseTexture9 *basemap;
    IDirect3DTexture9 *map;
    IDirect3DVolumeTexture9 *volmap;
    IDirect3DCubeTexture9 *cubemap;
    GfxImageLoadDef *loadDef;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxViewport {
    int x;
    int y;
    int width;
    int height;
};
#endif
struct GfxWorldVertex {
    vec3_t xyz;
    GfxPackedVector normal;
    union GfxColor color;
    vec2_t texCoord;
    vec2_t lmapCoord;
    GfxPackedVector binormal;
    GfxPackedVector tangent;
};
struct GfxWorldVertexData {
    GfxWorldVertex *vertices;
    IDirect3DVertexBuffer9 *worldVb;
};
#ifndef COD2_SDK_TYPES
struct HINSTANCE__ {
    int unused;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxWindowParms {
    HWND hwnd;
    int hz;
    Bool fullscreen;
    int x;
    int y;
    int width;
    int height;
    int tileCount;
    int aaSamples;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxWindowTarget {
    HWND hwnd;
    IDirect3DSwapChain9 *swapChain;
    int width;
    int height;
};
#endif
struct HashEntry {
    HashIndex status_next;
    union { HashIndex prev; HashIndex str; } u;
};
#ifndef COD2_SDK_TYPES
struct ID3DXConstantTable {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DIndexBuffer9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DVertexShader9 {
    int _placeholder;
};
#endif
struct Image_MemUsage {
    int total;
    int lightmap;
    int minspec;
};
struct IncludeClass {
    int _placeholder;
};
struct JHUFF_TBL {
    UINT8 bits[17];
    UINT8 huffval[256];
    boolean sent_table;
};
struct JQUANT_TBL {
    UINT16 quantval[64];
    boolean sent_table;
};
struct LargeLocal {
    LargeLocal(int size);
    ~LargeLocal();
    void *GetBuf();
private:
    int pos;
    int reserved[3];
};
#include "qcommon/legacyhacks.h"
struct MantleState {
    float yaw;
    int timer;
    int transIndex;
    int flags;
};
struct MaterialArgumentCodeConst {
    short unsigned int index;
    byte firstRow;
    byte rowCount;
};
union MaterialArgumentDef {
    const float16 *literalConst;
    struct MaterialArgumentCodeConst codeConst;
    int codeSampler;
    const char *name;
};
struct MaterialInfo {
    const char *name;
    const char *refImageName;
    short unsigned int hashIndex;
    short unsigned int sortedIndex;
    byte gameFlags;
    byte sortKey;
    byte textureAtlasRowCount;
    byte textureAtlasColumnCount;
    float maxDeformMove;
    byte deformFlags;
    byte usage;
    short unsigned int toolFlags;
    unsigned int locale;
    short unsigned int autoTexScaleWidth;
    short unsigned int autoTexScaleHeight;
    float tessSize;
    int surfaceFlags;
    int contents;
};
struct Material {
    struct MaterialInfo info;
    int stateBits[2];
    short unsigned int textureCount;
    short unsigned int constantCount;
    MaterialTechniqueSet *techniqueSet;
    MaterialTextureDef *textures;
    MaterialConstantDef *constants;
};
struct FxGfxEntity {
    MaterialHandle customMaterial;
    float rotation;
    vec3_t axis[3];
    vec3_t dlightColor;
    float materialTime;
    vec3_t origin;
    float radius[2];
    byte materialRGBA[4];
    int materialSubimageIndex;
    float scale;
    vec3_t endpos;
};
struct Effect {

    int _vptr$Effect;
    vec3_t origin;
    int field_0x10;
    vec3_t axis[2];

    struct Effect *deathEffect;
    struct Effect *emitEffect;
    struct Effect *impactEffect;
    int field_0x38;
    float normTime;
    struct FxGfxEntity mRefEnt;
    int mFlags;
    int mClusterId;
    int mSortGroup;
    struct XModel *mModelPtr;
    int mTimeStart;
    int mTimeEnd;
    struct FxBoltFramePtr mBolt;

};
COD2_ASSERT_FIELD(struct Effect, origin,      0x04);
COD2_ASSERT_FIELD(struct Effect, axis,        0x14);
COD2_ASSERT_FIELD(struct Effect, normTime,    0x3c);
COD2_ASSERT_FIELD(struct Effect, mRefEnt,     0x40);
COD2_ASSERT_FIELD(struct Effect, mFlags,      0xa8);
COD2_ASSERT_FIELD(struct Effect, mClusterId,  0xac);
COD2_ASSERT_FIELD(struct Effect, mSortGroup,  0xb0);
COD2_ASSERT_FIELD(struct Effect, mModelPtr,   0xb4);
COD2_ASSERT_FIELD(struct Effect, mTimeStart,  0xb8);
COD2_ASSERT_FIELD(struct Effect, mTimeEnd,    0xbc);
COD2_ASSERT_FIELD(struct Effect, mBolt,       0xc0);
COD2_ASSERT_SIZE (struct Effect, 0xc4);
#ifndef COD2_SDK_TYPES
struct GfxEntity {
    refEntityType_t reType;
    int renderFxFlags;
    union { struct { FxMemMgr_Emitter * (*colorForDir)[2]; float sunVisibility; } dx7; vec3_t baseCoords; vec3_t origin; } lighting;
    vec3_t axis[3];
    float scale;
    vec3_t origin;
    vec3_t endpos;
    MaterialHandle customMaterial;
    byte materialRGBA[4];
    float materialTime;
    int materialSubimageIndex;
    vec2_t radius;
    float rotation;
    float minScreenRadius;
};
#endif
struct MaterialMemory {
    const Material *material;
    int memory;
};
struct MaterialPassDx9 {
    MaterialStateMap *stateMap;
    MaterialVertexDeclaration *vertexDecl;
    MaterialShader *vertexShader;
    MaterialShader *pixelShader;
    short unsigned int vertexArgCount;
    short unsigned int pixelArgCount;
    MaterialShaderArgument *vertexArgs;
    MaterialShaderArgument *pixelArgs;
};
struct MaterialShaderArgument {
    short unsigned int type;
    short unsigned int dest;
    union MaterialArgumentDef u;
};
struct MaterialPassDx7 {
    MaterialStateMap *stateMap;
    Bool gridLighting;
    Bool projectToInfinity;
    Bool ambientLighting;
    Bool objectiveGlow;
    Bool fogToBlack;
    byte genTexCoords[2];
    MaterialShaderArgument samplers[2];
    int colorStageBits[8];
    int alphaStageBits[8];
};
union MaterialPassArray {
    MaterialPassDx7 dx7[1];
    MaterialPassDx9 dx9[1];
};
#ifndef COD2_SDK_TYPES
union MaterialShaderPtr {
    GfxVertexShader *vs;
    GfxPixelShader *ps;
};
#endif
struct MaterialStateMapRule {
    int stateBitsMask[2];
    int stateBitsValue[2];
    int stateBitsSet[2];
    int stateBitsClear[2];
};
union MaterialTextureDefInfo {
    GfxImage *image;
    MaterialWaterDef *water;
};
#ifndef COD2_SDK_TYPES
struct MaterialTextureDef {
    const char *name;
    GfxSamplerState samplerState;
    TextureSemantic semantic;
    byte unused_0;
    byte unused_1;
    union MaterialTextureDefInfo u;
};
#endif
struct MemoryFile {
    byte *buffer;
    int bufferSize;
    int bytesUsed;
    Bool errorOnOverflow;
    Bool memoryOverflow;
    jpeg_component_info (*archiveProc)();
};
struct MemoryNode {
    short unsigned int prev;
    short unsigned int next;
    unsigned int padding;
};
struct MenuList {
    int menuCount;
    menuDef_t * *menus;
};
struct MessageLine {
    short int textBuffer[78];
    int startTime;
    int endTime;
};
struct MessageWindow {
    MessageLine *lines;
    int current_line;
    int count;
    int padding;
    int scrolltime;
    int fadein;
    int fadeout;
};
struct MessageBuffer {
    MessageWindow gamemsg;
    MessageLine gamemsg_lines[8];
    MessageWindow boldgamemsg;
    MessageLine boldgamemsg_lines[8];
    MessageWindow subtitle;
    MessageLine subtitle_lines[8];
    MessageWindow minicon;
    MessageLine minicon_lines[100];
};
struct Console {
    qboolean initialized;
    short int textBuffer[65536];
    int currentLine;
    int lineOffset;
    int display;
    print_msg_type_t prevType;
    int linewidth;
    int totallines;
    Bool outputVisible;
    vec2_t screenMin;
    vec2_t screenMax;
    MessageBuffer *messageBuffer;
    MessageBuffer messageBufferArray[1];
    vec4_t color;
};
struct ObjectInfo {
    short unsigned int refCount;
    union { short unsigned int size; short unsigned int entnum; short unsigned int nextEntId; short unsigned int self; } u;
};
struct Particle {
    struct Effect base;

    int subclassField0;
    int subclassField1;
    int subclassField2;
    float displayAxis[3][3];
    float gravity;
    float windModifier;
    int _unk_0xfc;
    float elasticity;
    byte nonUniformScale;
    byte _pad_0x105[3];
    int startFrame;
    float frameRate;
    int sequenceLoopMode;
    int sequenceLoopTimes;
    float blendWeight[5];
    float velocityWeightX;
    float velocityWeightY;
    float velocityWeightZ;
    float velocity2WeightX;
    float velocity2WeightY;
    float velocity2WeightZ;
    FxChannelInstance colorChannelInstance;
    FxChannelInstance colorRandChannelInstance;
    FxChannelInstance alphaChannelInstance;
    FxChannelInstance alphaRandChannelInstance;
    FxChannelInstance sizeChannelInstance;
    FxChannelInstance sizeRandChannelInstance;
    FxChannelInstance size2ChannelInstance;
    FxChannelInstance size2RandChannelInstance;
    FxChannelInstance rotationDeltaChannelInstance;
    FxChannelInstance rotationDeltaRandChannelInstance;
    FxChannelInstance velocityXChannelInstance;
    FxChannelInstance velocityYChannelInstance;
    FxChannelInstance velocityZChannelInstance;
    FxChannelInstance velocityXRandChannelInstance;
    FxChannelInstance velocityYRandChannelInstance;
    FxChannelInstance velocityZRandChannelInstance;
    FxChannelInstance velocity2XChannelInstance;
    FxChannelInstance velocity2YChannelInstance;
    FxChannelInstance velocity2ZChannelInstance;
    FxChannelInstance velocity2XRandChannelInstance;
    FxChannelInstance velocity2YRandChannelInstance;
    FxChannelInstance velocity2ZRandChannelInstance;

};
#ifndef COD2_SDK_TYPES
struct Picmip {
    byte platform[2];
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxImage {
    int mapType;
    union GfxTexture texture;
    struct Picmip picmip;
    TextureSemantic semantic;
    Bool noPicmip;
    byte track;
    struct CardMemory cardMemory;
    short unsigned int width;
    short unsigned int height;
    short unsigned int depth;
    GfxImageCategory category;
    const char *name;
};
#endif
struct PortalHeapNode {
    GfxPortal *portal;
    float dist;
};
struct RefString {
    union { struct { unsigned int byteLen; unsigned int user; unsigned int refCount; }; };
    char str[1];
};
struct Scr_SourcePos_t {
    int bufferIndex;
    int lineNum;
    unsigned int sourcePos;
};
struct ShaderConstantRouting {
    const char *name;
    byte firstElem;
    byte elemCount;
    D3DXSHADER_CONSTANTINFO *constantInfo;
    LPCVOID (*typeInfo)[512];
};
struct ShadowCandidate {
    int entIndex;
    float weight;
};
struct SndCurve {
    const char *filename;
    int knotCount;
    vec2_t knots[8];
};
struct SoundFile {
    const char *soundName;
    struct MssSound *fileMem;
    byte isStreamFound;
    snd_alias_type_t type;
};
struct SpawnVar {
    Bool spawnVarsValid;
    int numSpawnVars;
    char * spawnVars[64][2];
    int numSpawnVarChars;
    char spawnVarChars[2048];
};
struct SunLightParseParams {
    char name[64];
    float ambientScale;
    vec3_t ambientColor;
    float diffuseFraction;
    float sunLight;
    vec3_t sunColor;
    vec3_t diffuseColor;
    Bool diffuseColorHasBeenSet;
    vec3_t angles;
};
struct ThreadDebugInfo {
    const char * pos[32];
    int posSize;
    float varUsage;
    float endonUsage;
};
struct TraceCheckCount {
    int global;
    int *edges;
    int *verts;
    short unsigned int *partitions;
};
struct TraceExtents {
    vec3_t start;
    vec3_t end;
    vec3_t invDelta;
};
struct TraceThreadInfo {
    struct TraceCheckCount checkcount;
    cbrush_t *box_brush;
    cmodel_t *box_model;
};
struct Variable {
    short unsigned int id;
    union { short unsigned int prev; short unsigned int prevSibling; } u;
};
union VariableUnion {
    int intValue;
    float floatValue;
    unsigned int stringValue;
    const float *vectorValue;
    const char *codePosValue;
    unsigned int pointerValue;
    VariableStackBuffer *stackValue;
    unsigned int entityOffset;
};
struct VariableValueInternal {
    struct Variable hash;
    union { short unsigned int next; union VariableUnion u; struct ObjectInfo o; } u;
    union { unsigned int status; unsigned int type; unsigned int name; unsigned int classnum; unsigned int notifyName; unsigned int waitTime; unsigned int parentLocalId; } w;
    union { short unsigned int next; short unsigned int index; } v;
    short unsigned int nextSibling;
};
struct VariableValue_s {
    union VariableUnion u;
    int type;
};
#pragma pack(push, 1)
struct VoicePacket_t {
    byte talker;
    byte data[256];
    int dataSize;
} __attribute__((__packed__));
#pragma pack(pop)
struct WaterWritable {
    int frameCount;
};
struct WeaponDef {
    const char *szInternalName;
    char *szDisplayName;
    char *szOverlayName;
    char *szGunXModel;
    char *szHandXModel;
    char * szXAnims[23];
    char *szModeName;
    int playerAnimType;
    weapType_t weapType;
    weapClass_t weapClass;
    weapSlot_t weapSlot;
    OffhandClass offhandClass;
    qboolean bSlotStackable;
    weapStance_t stance;
    char *szViewFlashEffect;
    char *szWorldFlashEffect;
    char *szPickupSound;
    char *szAmmoPickupSound;
    char *szProjectileSound;
    char *szPullbackSound;
    char *szFireSound;
    char *szFireSoundPlayer;
    char *szFireLoopSound;
    char *szFireLoopSoundPlayer;
    char *szFireStopSound;
    char *szFireStopSoundPlayer;
    char *szFireLastSound;
    char *szFireLastSoundPlayer;
    char *meleeSwipeSound;
    char *szRechamberSound;
    char *szRechamberSoundPlayer;
    char *szReloadSound;
    char *szReloadSoundPlayer;
    char *szReloadEmptySound;
    char *szReloadEmptySoundPlayer;
    char *szReloadStartSound;
    char *szReloadStartSoundPlayer;
    char *szReloadEndSound;
    char *szReloadEndSoundPlayer;
    char *szRaiseSound;
    char *szAltSwitchSound;
    char *szPutawaySound;
    char *szNoteTrackSoundA;
    char *szNoteTrackSoundB;
    char *szNoteTrackSoundC;
    char *szNoteTrackSoundD;
    char *szShellEjectEffect;
    char *szLastShotEjectEffect;
    char *szReticleCenter;
    char *szReticleSide;
    int iReticleCenterSize;
    int iReticleSideSize;
    int iReticleMinOfs;
    vec3_t vStandMove;
    vec3_t vStandRot;
    vec3_t vDuckedOfs;
    vec3_t vDuckedMove;
    vec3_t vDuckedRot;
    vec3_t vProneOfs;
    vec3_t vProneMove;
    vec3_t vProneRot;
    float fPosMoveRate;
    float fPosProneMoveRate;
    float fStandMoveMinSpeed;
    float fDuckedMoveMinSpeed;
    float fProneMoveMinSpeed;
    float fPosRotRate;
    float fPosProneRotRate;
    float fStandRotMinSpeed;
    float fDuckedRotMinSpeed;
    float fProneRotMinSpeed;
    char *szWorldModel;
    char *szHudIcon;
    char *szModeIcon;
    int iStartAmmo;
    char *szAmmoName;
    int iAmmoIndex;
    char *szClipName;
    int iClipIndex;
    int iMaxAmmo;
    int iClipSize;
    int shotCount;
    char *szSharedAmmoCapName;
    int iSharedAmmoCapIndex;
    int iSharedAmmoCap;
    int damage;
    int playerDamage;
    int iMeleeDamage;
    int iDamageType;
    int iFireDelay;
    int iMeleeDelay;
    int iFireTime;
    int iRechamberTime;
    int iRechamberBoltTime;
    int iHoldFireTime;
    int iMeleeTime;
    int iReloadTime;
    int iReloadEmptyTime;
    int iReloadAddTime;
    int iReloadStartTime;
    int iReloadStartAddTime;
    int iReloadEndTime;
    int iDropTime;
    int iRaiseTime;
    int iAltDropTime;
    int iAltRaiseTime;
    int quickDropTime;
    int quickRaiseTime;
    int iFuseTime;
    float autoAimRange;
    float slowdownAimRange;
    float slowdownAimRangeAds;
    float lockonAimRange;
    float lockonAimRangeAds;
    float enemyCrosshairRange;
    float fMoveSpeedScale;
    float fAdsZoomFov;
    float fAdsZoomInFrac;
    float fAdsZoomOutFrac;
    char *szOverlayMaterial;
    weapOverlayReticle_t overlayReticle;
    float overlayWidth;
    float overlayHeight;
    float fAdsBobFactor;
    float fAdsViewBobMult;
    float fHipSpreadStandMin;
    float fHipSpreadDuckedMin;
    float fHipSpreadProneMin;
    float hipSpreadStandMax;
    float hipSpreadDuckedMax;
    float hipSpreadProneMax;
    float fHipSpreadDecayRate;
    float fHipSpreadFireAdd;
    float fHipSpreadTurnAdd;
    float fHipSpreadMoveAdd;
    float fHipSpreadDuckedDecay;
    float fHipSpreadProneDecay;
    float fHipReticleSidePos;
    int iAdsTransInTime;
    int iAdsTransOutTime;
    float fAdsIdleAmount;
    float fHipIdleAmount;
    float adsIdleSpeed;
    float hipIdleSpeed;
    float fIdleCrouchFactor;
    float fIdleProneFactor;
    float fGunMaxPitch;
    float fGunMaxYaw;
    float swayMaxAngle;
    float swayLerpSpeed;
    float swayPitchScale;
    float swayYawScale;
    float swayHorizScale;
    float swayVertScale;
    float swayShellShockScale;
    float adsSwayMaxAngle;
    float adsSwayLerpSpeed;
    float adsSwayPitchScale;
    float adsSwayYawScale;
    float adsSwayHorizScale;
    float adsSwayVertScale;
    qboolean bRifleBullet;
    qboolean armorPiercing;
    qboolean bSemiAuto;
    qboolean bBoltAction;
    qboolean bADSPositionInfo;
    qboolean bRechamberWhileAds;
    float adsViewErrorMin;
    float adsViewErrorMax;
    qboolean bCookOffHold;
    qboolean bClipOnly;
    qboolean bWideListIcon;
    qboolean bADSFire;
    char *killIcon;
    qboolean wideKillIcon;
    qboolean flipKillIcon;
    qboolean bNoPartialReload;
    qboolean bSegmentedReload;
    int iReloadAmmoAdd;
    int iReloadStartAdd;
    char *szAltWeaponName;
    int iAltWeaponIndex;
    int iDropAmmoMin;
    int iDropAmmoMax;
    int iExplosionRadius;
    int iExplosionInnerDamage;
    int iExplosionOuterDamage;
    int iProjectileSpeed;
    int iProjectileSpeedUp;
    char *szProjectileModel;
    weapProjExposion_t projExplosion;
    char *szProjExplosionEffect;
    char *szProjExplosionSound;
    qboolean bProjImpactExplode;
    float parallelBounce[23];
    float perpendicularBounce[23];
    char *szProjTrailEffect;
    int iProjectileDLight;
    vec3_t vProjectileColor;
    float fAdsAimPitch;
    float fAdsCrosshairInFrac;
    float fAdsCrosshairOutFrac;
    int adsGunKickReducedKickBullets;
    float adsGunKickReducedKickPercent;
    float fAdsGunKickPitchMin;
    float fAdsGunKickPitchMax;
    float fAdsGunKickYawMin;
    float fAdsGunKickYawMax;
    float fAdsGunKickAccel;
    float fAdsGunKickSpeedMax;
    float fAdsGunKickSpeedDecay;
    float fAdsGunKickStaticDecay;
    float fAdsViewKickPitchMin;
    float fAdsViewKickPitchMax;
    float fAdsViewKickYawMin;
    float fAdsViewKickYawMax;
    float fAdsViewKickCenterSpeed;
    float fAdsViewScatterMin;
    float fAdsViewScatterMax;
    float fAdsSpread;
    int hipGunKickReducedKickBullets;
    float hipGunKickReducedKickPercent;
    float fHipGunKickPitchMin;
    float fHipGunKickPitchMax;
    float fHipGunKickYawMin;
    float fHipGunKickYawMax;
    float fHipGunKickAccel;
    float fHipGunKickSpeedMax;
    float fHipGunKickSpeedDecay;
    float fHipGunKickStaticDecay;
    float fHipViewKickPitchMin;
    float fHipViewKickPitchMax;
    float fHipViewKickYawMin;
    float fHipViewKickYawMax;
    float fHipViewKickCenterSpeed;
    float fHipViewScatterMin;
    float fHipViewScatterMax;
    float fightDist;
    float maxDist;
    char * accuracyGraphName[2];
    vec2_t * accuracyGraphKnots[2];
    int accuracyGraphKnotCount[2];
    int iPositionReloadTransTime;
    float leftArc;
    float rightArc;
    float topArc;
    float bottomArc;
    float accuracy;
    float aiSpread;
    float playerSpread;
    float minTurnSpeed[2];
    float maxTurnSpeed[2];
    float pitchConvergenceTime;
    float yawConvergenceTime;
    float suppressTime;
    float maxRange;
    float fAnimHorRotateInc;
    float fPlayerPositionDist;
    char *szUseHintString;
    char *dropHintString;
    int iUseHintStringIndex;
    int dropHintStringIndex;
    float horizViewJitter;
    float vertViewJitter;
    char *szScript;
    float fOOPosAnimLength[2];
    int minDamage;
    int minPlayerDamage;
    float fMaxDamageRange;
    float fMinDamageRange;
    float destabilizationBaseTime;
    float destabilizationTimeReductionRatio;
    float destabilizationAngleMax;
    int destabilizeDistance;
    float locationDamageMultipliers[19];
    char *fireRumble;
    char *meleeImpactRumble;
};
union XAnimDynamicIndices {
    byte _1[1];
    short unsigned int _2[1];
};
struct XAnimDeltaPartQuatDataFrames {
    XQuat2 *frames;
    XAnimDynamicIndices indices;
};
union XAnimDeltaPartQuatData {
    struct XAnimDeltaPartQuatDataFrames frames;
    XQuat2 frame0;
};
struct XAnimDeltaPartTransFrames {
    vec3_t *frames;
    XAnimDynamicIndices indices;
};
union XAnimDeltaPartTransData {
    struct XAnimDeltaPartTransFrames frames;
    vec3_t frame0;
};
struct XAnimNotify_s {
    const char *name;
    unsigned int type;
    float timeFrac;
};
struct XAnimParent {
    short unsigned int flags;
    short unsigned int children;
};
struct XAnimEntry {
    short unsigned int numAnims;
    short unsigned int parent;
    union { XAnimParts *parts; struct XAnimParent s; } u;
};
struct XAnimPart {
    XAnimPartTrans *trans;
    XAnimPartQuat *quat;
};
union XAnimPartQuatFrames {
    XQuat *frames;
    XQuat2 *frames2;
};
struct XAnimPartQuatDataFrames {
    union XAnimPartQuatFrames u;
    XAnimDynamicIndices indices;
};
union XAnimPartQuatData {
    struct XAnimPartQuatDataFrames frames;
    XQuat frame0;
    XQuat2 frame02;
};
struct XAnimPartTransFrames {
    vec3_t *frames;
    union XAnimDynamicIndices indices;
};
union XAnimPartTransData {
    struct XAnimPartTransFrames frames;
    vec3_t frame0;
};
struct XAnimParts_s {
    short unsigned int numframes;
    Bool bLoop;
    Bool bDelta;
    float framerate;
    float frequency;
    byte notifyCount;
    short int boneCount;
    short unsigned int *names;
    char *simpleQuatBits;
    XAnimPart *parts;
    XAnimNotifyInfo *notify;
    XAnimDeltaPart *deltaPart;
    const char *name;
    Bool isDefault;
};
struct XAnimState {
    float time;
    float oldTime;
    short int timeCount;
    short int oldTimeCount;
    float goalTime;
    float goalWeight;
    float weight;
    float rate;
};
struct XAnimTime {
    float time;
    int frameCount;
    float frameFrac;
    int frameIndex;
};
struct XAnim_s {
    const char *debugName;
    unsigned int size;
    const char * *debugAnimNames;
    XAnimEntry entries[1];
};
union XAssetHeader {
    struct XAnimParts_s *parts;
    struct XModel *model;
    struct Material *material;
    struct GfxImage *image;
    struct snd_alias_list_s *sound;
    struct SndCurve *sndCurve;
    struct clipMap_t *clipMap;
    struct GfxWorld *world;
    struct GfxLightDef *lightDef;
    struct XAnimParts_s * (*font)[64];
    struct MenuList *menuList;
    struct menuDef_t *menu;
    LocalizeEntry *localize;
    struct WeaponDef *weapon;
    SndDriverGlobals *sndDriverGlobals;
    struct FxEffectDef *fx;
    struct FxImpactTable *impactFx;
    RawFile *rawfile;
    void *data;
};
struct XBlendInfo_s {
    vec3_t offset;
    short int boneOffset;
    short unsigned int boneWeight;
};
struct XBoneHierarchy {
    short unsigned int *names;
    unsigned char parentList[1];
};
struct XBoneInfo_s {
    vec3_t bounds[2];
    vec3_t offset;
    float radiusSquared;
};
struct XModelLodInfo {
    float dist;
    const char *filename;
    short int numsurfs;
    short unsigned int *surfNames;
    XModelSurfs *surfs;
};
struct XModel {
    XModelParts_s *parts;
    XModelLodInfo lodInfo[4];
    XModelCollSurf *collSurfs;
    int numCollSurfs;
    int contents;
    XBoneInfo_s *boneInfo;
    vec3_t mins;
    vec3_t maxs;
    short int numLods;
    short int collLod;
    struct trXSkin_t *xskins;
    int memUsage;
    const char *name;
    unsigned char flags;
    Bool bad;
};
struct XModelParts_s {
    short int numBones;
    short int numRootBones;
    XBoneHierarchy *hierarchy;
    short int *quats;
    float *trans;
    unsigned char *partClassification;
    DSkel skel;
};
struct XModelSurfs_s {
    XSurface **surfs;
    XPartBits partBits;
};
#ifndef GFX_XSURFACE_TYPES
struct XRigidSurface {
    IDirect3DVertexBuffer9 *vb;
};
#endif
struct XVertexInfo_s {
    vec3_t normal;
    byte color[4];
    vec3_t binormal;
    float texCoordX;
    vec3_t tangent;
    float texCoordY;
    vec3_t offset;
    byte numWeights;
    byte boneWeight;
    short int boneOffset;
};
struct _AILSOUNDINFO {
    long int format;
    const void *data_ptr;
    long unsigned int data_len;
    long unsigned int rate;
    long int bits;
    long int channels;
    long unsigned int samples;
    long unsigned int block_size;
    const void *initial_ptr;
};
#ifndef COD2_SDK_TYPES
struct _D3DMATRIX {
    union { struct { float _11; float _12; float _13; float _14; float _21; float _22; float _23; float _24; float _31; float _32; float _33; float _34; float _41; float _42; float _43; float _44; }; float m[4][4]; };
};
#endif
#ifndef COD2_SDK_TYPES
__declspec(align(16))
struct GfxCodeMatrix {
    D3DMATRIX matrix[4];
    Bool valid[4];
} COD2_ALIGNED(16);
#endif
#ifndef COD2_SDK_TYPES
struct GfxCodeMatrices {
    float worldScale;
    struct GfxCodeMatrix world;
    GfxCodeMatrix normalizedWorld;
    GfxCodeMatrix view;
    GfxCodeMatrix projection;
    GfxCodeMatrix worldView;
    GfxCodeMatrix normalizedWorldView;
    GfxCodeMatrix viewProjection;
    GfxCodeMatrix worldViewProjection;
    GfxCodeMatrix normalizedWorldViewProjection;
    GfxCodeMatrix shadowLookupMatrix;
    GfxCodeMatrix lightGridLookupMatrix;
    GfxCodeMatrix worldOutdoorLookup;
};
#endif
struct ShadowCookie {
    int firstCasterDrawSurf;
    int firstReceiverDrawSurf;
    int firstUnusedDrawSurf;
    D3DMATRIX shadowLookupMatrix;
    vec3_t boxMin;
    vec3_t boxMax;
    GfxViewParms *shadowViewParms;
    float fade;
};
struct ShadowCookieList {
    ShadowCookie cookies[24];
    int cookieCount;
};
#ifndef COD2_SDK_TYPES
struct _D3DPSHADERCAPS2_0 {
    DWORD Caps;
    INT DynamicFlowControlDepth;
    INT NumTemps;
    INT StaticFlowControlDepth;
    INT NumInstructionSlots;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DRECT {
    LONG x1;
    LONG y1;
    LONG x2;
    LONG y2;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DVIEWPORT9 {
    DWORD X;
    DWORD Y;
    DWORD Width;
    DWORD Height;
    float MinZ;
    float MaxZ;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxViewParms {
    vec3_t origin;
    vec3_t axis[3];
    D3DVIEWPORT9 viewport;
    D3DMATRIX viewMatrix;
    D3DMATRIX projectionMatrix;
    D3DMATRIX viewProjectionMatrix;
    D3DMATRIX inverseViewProjectionMatrix;
    float depthHackNearClip;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DVSHADERCAPS2_0 {
    DWORD Caps;
    INT DynamicFlowControlDepth;
    INT NumTemps;
    INT StaticFlowControlDepth;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DCAPS9 {
    D3DDEVTYPE DeviceType;
    UINT AdapterOrdinal;
    DWORD Caps;
    DWORD Caps2;
    DWORD Caps3;
    DWORD PresentationIntervals;
    DWORD CursorCaps;
    DWORD DevCaps;
    DWORD PrimitiveMiscCaps;
    DWORD RasterCaps;
    DWORD ZCmpCaps;
    DWORD SrcBlendCaps;
    DWORD DestBlendCaps;
    DWORD AlphaCmpCaps;
    DWORD ShadeCaps;
    DWORD TextureCaps;
    DWORD TextureFilterCaps;
    DWORD CubeTextureFilterCaps;
    DWORD VolumeTextureFilterCaps;
    DWORD TextureAddressCaps;
    DWORD VolumeTextureAddressCaps;
    DWORD LineCaps;
    DWORD MaxTextureWidth;
    DWORD MaxTextureHeight;
    DWORD MaxVolumeExtent;
    DWORD MaxTextureRepeat;
    DWORD MaxTextureAspectRatio;
    DWORD MaxAnisotropy;
    float MaxVertexW;
    float GuardBandLeft;
    float GuardBandTop;
    float GuardBandRight;
    float GuardBandBottom;
    float ExtentsAdjust;
    DWORD StencilCaps;
    DWORD FVFCaps;
    DWORD TextureOpCaps;
    DWORD MaxTextureBlendStages;
    DWORD MaxSimultaneousTextures;
    DWORD VertexProcessingCaps;
    DWORD MaxActiveLights;
    DWORD MaxUserClipPlanes;
    DWORD MaxVertexBlendMatrices;
    DWORD MaxVertexBlendMatrixIndex;
    float MaxPointSize;
    DWORD MaxPrimitiveCount;
    DWORD MaxVertexIndex;
    DWORD MaxStreams;
    DWORD MaxStreamStride;
    DWORD VertexShaderVersion;
    DWORD MaxVertexShaderConst;
    DWORD PixelShaderVersion;
    float PixelShader1xMaxValue;
    DWORD DevCaps2;
    float MaxNpatchTessellationLevel;
    DWORD Reserved5;
    UINT MasterAdapterOrdinal;
    UINT AdapterOrdinalInGroup;
    UINT NumberOfAdaptersInGroup;
    DWORD DeclTypes;
    DWORD NumSimultaneousRTs;
    DWORD StretchRectFilterCaps;
    D3DVSHADERCAPS2_0 VS20Caps;
    D3DPSHADERCAPS2_0 PS20Caps;
    DWORD VertexTextureFilterCaps;
    DWORD MaxVShaderInstructionsExecuted;
    DWORD MaxPShaderInstructionsExecuted;
    DWORD MaxVertexShader30InstructionSlots;
    DWORD MaxPixelShader30InstructionSlots;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DXMACRO {
    LPCSTR Name;
    LPCSTR Definition;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DXSHADER_CONSTANTINFO {
    DWORD Name;
    WORD RegisterSet;
    WORD RegisterIndex;
    WORD RegisterCount;
    WORD Reserved;
    DWORD TypeInfo;
    DWORD DefaultValue;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DXSHADER_CONSTANTTABLE {
    DWORD Size;
    DWORD Creator;
    DWORD Version;
    DWORD Constants;
    DWORD ConstantInfo;
    DWORD Flags;
    DWORD Target;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DXSHADER_TYPEINFO {
    WORD Class;
    WORD Type;
    WORD Rows;
    WORD Columns;
    WORD Elements;
    WORD StructMembers;
    DWORD StructMemberInfo;
};
#endif
struct _DDSCAPS2 {
    DWORD dwCaps;
    DWORD dwCaps2;
    DWORD dwCaps3;
    union { DWORD dwCaps4; DWORD dwVolumeDepth; };
};
struct animScriptCommand_t {
    short int bodyPart[2];
    short int animIndex[2];
    short int animDuration[2];
    snd_alias_list_t *soundAlias;
};
struct animScriptCondition_t {
    int index;
    int value[2];
};
struct animScriptItem_t {
    int numConditions;
    animScriptCondition_t conditions[9];
    int numCommands;
    animScriptCommand_t commands[8];
};
struct animScript_t {
    int numItems;
    animScriptItem_t * items[128];
};
struct animation_s {
    char name[64];
    int initialLerp;
    float moveSpeed;
    int duration;
    int nameHash;
    int flags;
    long long int movetype;
    int noteType;
};
struct archivedEntityShared_t {
    int svFlags;
    int clientMask[2];
    vec3_t absmin;
    vec3_t absmax;
};
struct archivedSnapshot_s {
    int start;
    int size;
};
struct backing_store_struct {
    void (*read_backing_store)();
    void (*write_backing_store)();
    void (*close_backing_store)();
    FILE *temp_file;
    char temp_name[64];
};
struct bitread_perm_state {
    bit_buf_type get_buffer;
    int bits_left;
};
struct box {
    int c0min;
    int c0max;
    int c1min;
    int c1max;
    int c2min;
    int c2max;
    INT32 volume;
    long int colorcount;
};
struct cLeafBrushNodeChildren_t {
    float dist;
    float range;
    short unsigned int childOffset[2];
};
struct cLeafBrushNodeLeaf_t {
    short unsigned int *brushes;
};
union cLeafBrushNodeData_t {
    struct cLeafBrushNodeLeaf_t leaf;
    struct cLeafBrushNodeChildren_t children;
};
struct cLeaf_t {
    short unsigned int firstCollAabbIndex;
    short unsigned int collAabbCount;
    int brushContents;
    int terrainContents;
    vec3_t mins;
    vec3_t maxs;
    int leafBrushNode;
    short int cluster;
};
struct cStaticModelWritable {
    short unsigned int nextModelInWorldSector;
};
struct c_derived_tbl {
    unsigned int ehufco[256];
    char ehufsi[256];
};
struct clientDebug_t {
    int maxStrings;
    int numStrings;
    trDebugString_t *strings;
    byte *stringFromServer;
    int maxLines;
    int numLines;
    trDebugLine_t *lines;
    byte *lineFromServer;
    int *lineDuration;
};
struct clientLogo_t {
    int startTime;
    int duration;
    int fadein;
    int fadeout;
    MaterialHandle material[2];
};
struct clientState_s {
    int clientIndex;
    team_t team;
    int modelindex;
    int attachModelIndex[6];
    int attachTagIndex[6];
    char name[32];
};
struct cmodel_t {
    vec3_t mins;
    vec3_t maxs;
    float radius;
    struct cLeaf_t leaf;
};
struct columnInfo_s {
    int pos;
    int width;
    int maxChars;
};
struct com_parse_mark_t {
    int lines;
    const char *text;
    qboolean ungetToken;
    int backup_lines;
    const char *backup_text;
};
struct complex_s {
    float real;
    float imag;
};
struct controller_info_t {
    vec3_t angles[6];
    vec3_t tag_origin_angles;
    vec3_t tag_origin_offset;
};
struct corpse_ent_t {
    int deathAnimStartTime;
};
struct cplane_s {
    vec3_t normal;
    float dist;
    byte type;
    byte signbits;
    byte pad[2];
};
struct cspField_t {
    const char *szName;
    int iOffset;
    int iFieldType;
};
struct d_derived_tbl {
    INT32 maxcode[18];
    INT32 valoffset[17];
    JHUFF_TBL *pub;
    int look_nbits[256];
    UINT8 look_sym[256];
};
struct dmaterial_t {
    char material[64];
    int surfaceFlags;
    int contentFlags;
};
#ifndef COD2_SDK_TYPES
struct dvar_s {
    const char *name;
    short unsigned int flags;
    byte type;
    Bool modified;
    union DvarValue current;
    DvarValue latched;
    DvarValue reset;
    union DvarLimits domain;
    dvar_s *next;
    dvar_s *hashNext;
};
#endif
struct editFieldDef_s {
    float minVal;
    float maxVal;
    float defVal;
    float range;
    int maxChars;
    qboolean maxCharsGotoNext;
    int maxPaintChars;
    int paintOffset;
};
struct entityShared_t {
    byte linked;
    byte bmodel;
    byte svFlags;
    int clientMask[2];
    byte inuse;
    int broadcastTime;
    vec3_t mins;
    vec3_t maxs;
    int contents;
    vec3_t absmin;
    vec3_t absmax;
    vec3_t currentOrigin;
    vec3_t currentAngles;
    int ownerNum;
    int eventTime;
};
struct field_t {
    int cursor;
    int scroll;
    int drawWidth;
    int widthInPixels;
    float charHeight;
    qboolean fixedSize;
    char buffer[256];
};
struct fileData_s {
    void *data;
    intptr_t next;
    byte type;
    char name[1];
};
struct fileInPack_s {
    long unsigned int pos;
    char *name;
    intptr_t next;
};
struct function_stack_t {
    const char *pos;
    unsigned int localId;
    unsigned int localVarCount;
    VariableValue_s *top;
    VariableValue_s *startTop;
};
struct function_frame_t {
    function_stack_t fs;
    int topType;
};
struct gameTypeScript_t {
    char pszScript[64];
    char pszName[64];
    qboolean bTeamBased;
};
struct gitem_s {
    char *classname;
    char *pickup_sound;
    char * world_model[2];
    char *icon;
    char *pickup_name;
    int quantity;
    itemType_t giType;
    int giTag;
    int giAmmoIndex;
    int giClipIndex;
};
struct grenade_ent_t {
    float time;
};
union hudelem_color_t {
    struct { byte r; byte g; byte b; byte a; };
    int rgba;
};
struct hudelem_s {
    he_type_t type;
    float x;
    float y;
    float z;
    float fontScale;
    int font;
    int alignOrg;
    int alignScreen;
    union hudelem_color_t color;
    hudelem_color_t fromColor;
    int fadeStartTime;
    int fadeTime;
    int label;
    int width;
    int height;
    int materialIndex;
    int fromWidth;
    int fromHeight;
    int scaleStartTime;
    int scaleTime;
    float fromX;
    float fromY;
    int fromAlignOrg;
    int fromAlignScreen;
    int moveStartTime;
    int moveTime;
    int time;
    int duration;
    float value;
    int text;
    float sort;
    qboolean foreground;
};
struct hunkHeader_t {
    unsigned int magic;
    int size;
    int dummy[2];
};
struct inflate_blocks_state {
    inflate_block_mode mode;
    union { uInt left; struct { uInt table; uInt index; uIntf *blens; uInt bb; inflate_huft *tb; } trees; struct { inflate_codes_statef *codes; } decode; } sub;
    uInt last;
    uInt bitk;
    uLong bitb;
    inflate_huft *hufts;
    Bytef *window;
    Bytef *end;
    Bytef *read;
    Bytef *write;
    check_func checkfn;
    uLong check;
};
struct inflate_codes_state {
    inflate_codes_mode mode;
    uInt len;
    union { struct { inflate_huft *tree; uInt need; } code; uInt lit; struct { uInt get; uInt dist; } copy; } sub;
    Byte lbits;
    Byte dbits;
    inflate_huft *ltree;
    inflate_huft *dtree;
};
struct inflate_huft_s {
    union { struct { Byte Exop; Byte Bits; } what; uInt pad; } word;
    uInt base;
};
struct internal_state {
    inflate_mode mode;
    union { uInt method; struct { uLong was; uLong need; } check; uInt marker; } sub;
    int nowrap;
    uInt wbits;
    inflate_blocks_statef *blocks;
};
union itemDefData_t {
    listBoxDef_t *listBox;
    editFieldDef_t *editField;
    multiDef_t *multi;
    const char *enumDvarName;
    void *data;
};
struct item_ent_t {
    int count2;
    short unsigned int index;
};
struct jpeg_alloc {
    void * (*malloc)();
    void (*free)();
};
struct jpeg_c_coef_controller {
    void (*start_pass)();
    boolean (*compress_data)();
};
struct jpeg_c_main_controller {
    void (*start_pass)();
    void (*process_data)();
};
struct jpeg_c_prep_controller {
    void (*start_pass)();
    void (*pre_process_data)();
};
struct jpeg_color_converter {
    void (*start_pass)();
    void (*color_convert)();
};
struct jpeg_color_deconverter {
    void (*start_pass)();
    void (*color_convert)();
};
struct jpeg_color_quantizer {
    void (*start_pass)();
    void (*color_quantize)();
    void (*finish_pass)();
    void (*new_color_map)();
};
struct jpeg_common_struct {
    jpeg_error_mgr *err;
    jpeg_memory_mgr *mem;
    jpeg_progress_mgr *progress;
    void *client_data;
    boolean is_decompressor;
    int global_state;
    struct jpeg_alloc alloc;
};
struct jpeg_comp_master {
    void (*prepare_for_pass)();
    void (*pass_startup)();
    void (*finish_pass)();
    boolean call_pass_startup;
    boolean is_last_pass;
};
struct jpeg_component_info {
    int component_id;
    int component_index;
    int h_samp_factor;
    int v_samp_factor;
    int quant_tbl_no;
    int dc_tbl_no;
    int ac_tbl_no;
    JDIMENSION width_in_blocks;
    JDIMENSION height_in_blocks;
    int DCT_scaled_size;
    JDIMENSION downsampled_width;
    JDIMENSION downsampled_height;
    boolean component_needed;
    int MCU_width;
    int MCU_height;
    int MCU_blocks;
    int MCU_sample_width;
    int last_col_width;
    int last_row_height;
    JQUANT_TBL *quant_table;
    void *dct_table;
};
struct jpeg_compress_struct {
    jpeg_error_mgr *err;
    jpeg_memory_mgr *mem;
    jpeg_progress_mgr *progress;
    void *client_data;
    boolean is_decompressor;
    int global_state;
    struct jpeg_alloc alloc;
    jpeg_destination_mgr *dest;
    JDIMENSION image_width;
    JDIMENSION image_height;
    int input_components;
    J_COLOR_SPACE in_color_space;
    double input_gamma;
    int data_precision;
    int num_components;
    J_COLOR_SPACE jpeg_color_space;
    jpeg_component_info *comp_info;
    JQUANT_TBL * quant_tbl_ptrs[4];
    JHUFF_TBL * dc_huff_tbl_ptrs[4];
    JHUFF_TBL * ac_huff_tbl_ptrs[4];
    UINT8 arith_dc_L[16];
    UINT8 arith_dc_U[16];
    UINT8 arith_ac_K[16];
    int num_scans;
    const jpeg_scan_info *scan_info;
    boolean raw_data_in;
    boolean arith_code;
    boolean optimize_coding;
    boolean CCIR601_sampling;
    int smoothing_factor;
    J_DCT_METHOD dct_method;
    unsigned int restart_interval;
    int restart_in_rows;
    boolean write_JFIF_header;
    UINT8 JFIF_major_version;
    UINT8 JFIF_minor_version;
    UINT8 density_unit;
    UINT16 X_density;
    UINT16 Y_density;
    boolean write_Adobe_marker;
    JDIMENSION next_scanline;
    boolean progressive_mode;
    int max_h_samp_factor;
    int max_v_samp_factor;
    JDIMENSION total_iMCU_rows;
    int comps_in_scan;
    jpeg_component_info * cur_comp_info[4];
    JDIMENSION MCUs_per_row;
    JDIMENSION MCU_rows_in_scan;
    int blocks_in_MCU;
    int MCU_membership[10];
    int Ss;
    int Se;
    int Ah;
    int Al;
    jpeg_comp_master *master;
    jpeg_c_main_controller *main;
    jpeg_c_prep_controller *prep;
    jpeg_c_coef_controller *coef;
    jpeg_marker_writer *marker;
    jpeg_color_converter *cconvert;
    jpeg_downsampler *downsample;
    jpeg_forward_dct *fdct;
    jpeg_entropy_encoder *entropy;
    jpeg_scan_info *script_space;
    int script_space_size;
};
struct jpeg_d_coef_controller {
    void (*start_input_pass)();
    int (*consume_data)();
    void (*start_output_pass)();
    int (*decompress_data)();
    void (*coef_arrays)();
};
struct jpeg_d_main_controller {
    void (*start_pass)();
    void (*process_data)();
};
struct jpeg_d_post_controller {
    void (*start_pass)();
    void (*post_process_data)();
};
struct jpeg_decomp_master {
    void (*prepare_for_output_pass)();
    void (*finish_output_pass)();
    boolean is_dummy_pass;
};
struct jpeg_destination_mgr {
    JOCTET *next_output_byte;
    size_t free_in_buffer;
    void (*init_destination)();
    boolean (*empty_output_buffer)();
    void (*term_destination)();
};
struct jpeg_downsampler {
    void (*start_pass)();
    void (*downsample)();
    boolean need_context_rows;
};
struct jpeg_entropy_decoder {
    void (*start_pass)();
    boolean (*decode_mcu)();
    boolean insufficient_data;
};
struct jpeg_entropy_encoder {
    void (*start_pass)();
    boolean (*encode_mcu)();
    void (*finish_pass)();
};
struct jpeg_error_mgr {
    void (*error_exit)();
    void (*emit_message)();
    void (*output_message)();
    void (*format_message)();
    void (*reset_error_mgr)();
    int msg_code;
    union { int i[8]; char s[80]; } msg_parm;
    int trace_level;
    long int num_warnings;
    const const char * *jpeg_message_table;
    int last_jpeg_message;
    const const char * *addon_message_table;
    int first_addon_message;
    int last_addon_message;
    void (*exit)();
    void (*printf)();
};
struct jpeg_forward_dct {
    void (*start_pass)();
    void (*forward_DCT)();
};
struct jpeg_input_controller {
    int (*consume_input)();
    void (*reset_input_controller)();
    void (*start_input_pass)();
    void (*finish_input_pass)();
    boolean has_multiple_scans;
    boolean eoi_reached;
};
struct jpeg_inverse_dct {
    void (*start_pass)();
    inverse_DCT_method_ptr inverse_DCT[10];
};
struct jpeg_marker_reader {
    void (*reset_marker_reader)();
    int (*read_markers)();
    jpeg_marker_parser_method read_restart_marker;
    boolean saw_SOI;
    boolean saw_SOF;
    int next_restart_num;
    unsigned int discarded_bytes;
};
struct jpeg_marker_struct {
    int next;
    UINT8 marker;
    unsigned int original_length;
    unsigned int data_length;
    JOCTET *data;
};
struct jpeg_decompress_struct {
    jpeg_error_mgr *err;
    jpeg_memory_mgr *mem;
    jpeg_progress_mgr *progress;
    void *client_data;
    boolean is_decompressor;
    int global_state;
    jpeg_alloc alloc;
    jpeg_source_mgr *src;
    JDIMENSION image_width;
    JDIMENSION image_height;
    int num_components;
    J_COLOR_SPACE jpeg_color_space;
    J_COLOR_SPACE out_color_space;
    unsigned int scale_num;
    unsigned int scale_denom;
    double output_gamma;
    boolean buffered_image;
    boolean raw_data_out;
    J_DCT_METHOD dct_method;
    boolean do_fancy_upsampling;
    boolean do_block_smoothing;
    boolean quantize_colors;
    J_DITHER_MODE dither_mode;
    boolean two_pass_quantize;
    int desired_number_of_colors;
    boolean enable_1pass_quant;
    boolean enable_external_quant;
    boolean enable_2pass_quant;
    JDIMENSION output_width;
    JDIMENSION output_height;
    int out_color_components;
    int output_components;
    int rec_outbuf_height;
    int actual_number_of_colors;
    JSAMPARRAY colormap;
    JDIMENSION output_scanline;
    int input_scan_number;
    JDIMENSION input_iMCU_row;
    int output_scan_number;
    JDIMENSION output_iMCU_row;
    int (*coef_bits)[64];
    JQUANT_TBL * quant_tbl_ptrs[4];
    JHUFF_TBL * dc_huff_tbl_ptrs[4];
    JHUFF_TBL * ac_huff_tbl_ptrs[4];
    int data_precision;
    jpeg_component_info *comp_info;
    boolean progressive_mode;
    boolean arith_code;
    UINT8 arith_dc_L[16];
    UINT8 arith_dc_U[16];
    UINT8 arith_ac_K[16];
    unsigned int restart_interval;
    boolean saw_JFIF_marker;
    UINT8 JFIF_major_version;
    UINT8 JFIF_minor_version;
    UINT8 density_unit;
    UINT16 X_density;
    UINT16 Y_density;
    boolean saw_Adobe_marker;
    UINT8 Adobe_transform;
    boolean CCIR601_sampling;
    jpeg_saved_marker_ptr marker_list;
    int max_h_samp_factor;
    int max_v_samp_factor;
    int min_DCT_scaled_size;
    JDIMENSION total_iMCU_rows;
    JSAMPLE *sample_range_limit;
    int comps_in_scan;
    jpeg_component_info * cur_comp_info[4];
    JDIMENSION MCUs_per_row;
    JDIMENSION MCU_rows_in_scan;
    int blocks_in_MCU;
    int MCU_membership[10];
    int Ss;
    int Se;
    int Ah;
    int Al;
    int unread_marker;
    jpeg_decomp_master *master;
    jpeg_d_main_controller *main;
    jpeg_d_coef_controller *coef;
    jpeg_d_post_controller *post;
    jpeg_input_controller *inputctl;
    jpeg_marker_reader *marker;
    jpeg_entropy_decoder *entropy;
    jpeg_inverse_dct *idct;
    jpeg_upsampler *upsample;
    jpeg_color_deconverter *cconvert;
    jpeg_color_quantizer *cquantize;
};
struct bitread_working_state {
    const JOCTET *next_input_byte;
    size_t bytes_in_buffer;
    bit_buf_type get_buffer;
    int bits_left;
    j_decompress_ptr cinfo;
};
struct jpeg_marker_writer {
    void (*write_file_header)();
    void (*write_frame_header)();
    void (*write_scan_header)();
    void (*write_file_trailer)();
    void (*write_tables_only)();
    void (*write_marker_header)();
    void (*write_marker_byte)();
};
struct jpeg_memory_mgr {
    void * (*alloc_small)();
    void * (*alloc_large)();
    JSAMPARRAY (*alloc_sarray)();
    JBLOCKARRAY (*alloc_barray)();
    jvirt_sarray_ptr (*request_virt_sarray)();
    jvirt_barray_ptr (*request_virt_barray)();
    void (*realize_virt_arrays)();
    JSAMPARRAY (*access_virt_sarray)();
    JBLOCKARRAY (*access_virt_barray)();
    void (*free_pool)();
    void (*self_destruct)();
    long int max_memory_to_use;
    long int max_alloc_chunk;
};
struct jpeg_progress_mgr {
    void (*progress_monitor)();
    long int pass_counter;
    long int pass_limit;
    int completed_passes;
    int total_passes;
};
struct jpeg_scan_info {
    int comps_in_scan;
    int component_index[4];
    int Ss;
    int Se;
    int Ah;
    int Al;
};
struct jpeg_source_mgr {
    const JOCTET *next_input_byte;
    size_t bytes_in_buffer;
    void (*init_source)();
    boolean (*fill_input_buffer)();
    void (*skip_input_data)();
    boolean (*resync_to_restart)();
    void (*term_source)();
};
struct jpeg_upsampler {
    void (*start_pass)();
    void (*upsample)();
    boolean need_context_rows;
};
struct jvirt_barray_control {
    JBLOCKARRAY mem_buffer;
    JDIMENSION rows_in_array;
    JDIMENSION blocksperrow;
    JDIMENSION maxaccess;
    JDIMENSION rows_in_mem;
    JDIMENSION rowsperchunk;
    JDIMENSION cur_start_row;
    JDIMENSION first_undef_row;
    boolean pre_zero;
    boolean dirty;
    boolean b_s_open;
    int next;
    backing_store_info b_s_info;
};
struct jvirt_sarray_control {
    JSAMPARRAY mem_buffer;
    JDIMENSION rows_in_array;
    JDIMENSION samplesperrow;
    JDIMENSION maxaccess;
    JDIMENSION rows_in_mem;
    JDIMENSION rowsperchunk;
    JDIMENSION cur_start_row;
    JDIMENSION first_undef_row;
    boolean pre_zero;
    boolean dirty;
    boolean b_s_open;
    int next;
    backing_store_info b_s_info;
};
union large_pool_struct {
    int hdr;
    double dummy;
};
struct leafList_s {
    int count;
    int maxcount;
    qboolean overflowed;
    int *list;
    vec3_t bounds[2];
    int lastLeaf;
};
struct lerpFrame_t {
    float yawAngle;
    qboolean yawing;
    float pitchAngle;
    qboolean pitching;
    int animationNumber;
    animation_t *animation;
    int animationTime;
    vec3_t oldFramePos;
    float animSpeedScale;
    int oldFrameSnapshotTime;
};
struct clientInfo_t {
    qboolean infoValid;
    qboolean nextValid;
    int clientNum;
    char name[32];
    team_t team;
    team_t oldteam;
    int score;
    int location;
    int health;
    char model[64];
    char attachModelNames[6][64];
    char attachTagNames[6][64];
    struct lerpFrame_t legs;
    lerpFrame_t torso;
    float lerpMoveDir;
    float lerpLean;
    vec3_t playerAngles;
    qboolean leftHandGun;
    qboolean dobjDirty;
    vec3_t angles[6];
    vec3_t tag_origin_angles;
    vec3_t tag_origin_offset;
    int clientConditions[9][2];
    struct XAnimTree_s *pXAnimTree;
    int iDObjWeapon;
    int stanceTransitionTime;
    int turnAnimEndTime;
    char turnAnimType;
};
struct corpseInfo_t {
    struct XAnimTree_s *tree;
    int entnum;
    int time;
    struct clientInfo_t ci;
    Bool falling;
};
struct listBoxDef_s {
    int startPos[4];
    int endPos[4];
    int drawPadding;
    int cursorPos[4];
    float elementWidth;
    float elementHeight;
    int elementStyle;
    int numColumns;
    columnInfo_t columnInfo[16];
    const char *doubleClick;
    qboolean notselectable;
    qboolean noScrollBars;
};
struct lump_t {
    int filelen;
    int fileofs;
};
struct dheader_s {
    int ident;
    int version;
    lump_t lumps[39];
};
struct mnode_leaf_t {
    int cluster;
};
struct mnode_node_t {
    cplane_t *plane;
    mnode_t * children[2];
};
union mnode_info_t {
    struct mnode_node_t node;
    struct mnode_leaf_t leaf;
};
struct mover_ent_t {
    float decelTime;
    float aDecelTime;
    float speed;
    float aSpeed;
    float midTime;
    float aMidTime;
    vec3_t pos1;
    vec3_t pos2;
    vec3_t pos3;
    vec3_t apos1;
    vec3_t apos2;
    vec3_t apos3;
};
struct msg_t {
    qboolean overflowed;
    byte *data;
    int maxsize;
    int cursize;
    int readcount;
    int bit;
};
struct multiDef_s {
    const char * dvarList[32];
    const char * dvarStr[32];
    float dvarValue[32];
    int count;
    qboolean strDef;
};
struct my_coef_controller {
    jpeg_d_coef_controller pub;
    JDIMENSION MCU_ctr;
    int MCU_vert_offset;
    int MCU_rows_per_iMCU_row;
    JBLOCKROW MCU_buffer[10];
    jvirt_barray_ptr whole_image[10];
    int *coef_bits_latch;
};
struct my_color_converter {
    jpeg_color_converter pub;
    INT32 *rgb_ycc_tab;
};
struct my_color_deconverter {
    jpeg_color_deconverter pub;
    int *Cr_r_tab;
    int *Cb_b_tab;
    void (*Cr_g_tab)();
    void (*Cb_g_tab)();
};
struct my_comp_master {
    jpeg_comp_master pub;
    c_pass_type pass_type;
    int pass_number;
    int total_passes;
    int scan_number;
};
struct my_cquantizer {
    jpeg_color_quantizer pub;
    JSAMPARRAY sv_colormap;
    int sv_actual;
    JSAMPARRAY colorindex;
    boolean is_padded;
    int Ncolors[4];
    int row_index;
    ODITHER_MATRIX_PTR odither[4];
    FSERRPTR fserrors[4];
    boolean on_odd_row;
};
struct my_decomp_master {
    jpeg_decomp_master pub;
    int pass_number;
    boolean using_merged_upsample;
    jpeg_color_quantizer *quantizer_1pass;
    jpeg_color_quantizer *quantizer_2pass;
};
struct my_destination_mgr {
    struct jpeg_destination_mgr pub;
    byte *outfile;
    int size;
};
struct my_downsampler {
    jpeg_downsampler pub;
    downsample1_ptr methods[10];
};
struct my_fdct_controller {
    jpeg_forward_dct pub;
    forward_DCT_method_ptr do_dct;
    jpeg_component_info * (*divisors[4])();
    float_DCT_method_ptr do_float_dct;
    float * float_divisors[4];
};
struct my_idct_controller {
    jpeg_inverse_dct pub;
    int cur_method[10];
};
struct my_input_controller {
    jpeg_input_controller pub;
    boolean inheaders;
};
struct my_main_controller {
    jpeg_d_main_controller pub;
    JSAMPARRAY buffer[10];
    boolean buffer_full;
    JDIMENSION rowgroup_ctr;
    JSAMPIMAGE xbuffer[2];
    int whichptr;
    int context_state;
    JDIMENSION rowgroups_avail;
    JDIMENSION iMCU_row_ctr;
};
struct my_marker_reader {
    jpeg_marker_reader pub;
    jpeg_marker_parser_method process_COM;
    jpeg_marker_parser_method process_APPn[16];
    unsigned int length_limit_COM;
    unsigned int length_limit_APPn[16];
    jpeg_saved_marker_ptr cur_marker;
    unsigned int bytes_read;
};
struct my_marker_writer {
    jpeg_marker_writer pub;
    unsigned int last_restart_interval;
};
struct my_post_controller {
    jpeg_d_post_controller pub;
    jvirt_sarray_ptr whole_image;
    JSAMPARRAY buffer;
    JDIMENSION strip_height;
    JDIMENSION starting_row;
    JDIMENSION next_row;
};
struct my_prep_controller {
    jpeg_c_prep_controller pub;
    JSAMPARRAY color_buf[10];
    JDIMENSION rows_to_go;
    int next_buf_row;
    int this_row_group;
    int next_buf_stop;
};
struct my_upsampler {
    jpeg_upsampler pub;
    void (*upmethod)();
    int *Cr_r_tab;
    int *Cb_b_tab;
    J_DCT_METHOD (*Cr_g_tab)[8];
    J_DCT_METHOD (*Cb_g_tab)[8];
    JSAMPROW spare_row;
    boolean spare_full;
    JDIMENSION out_row_width;
    JDIMENSION rows_to_go;
};
struct netProfilePacket_t {
    int iTime;
    int iSize;
    qboolean bFragment;
};
struct netProfileStream_t {
    netProfilePacket_t packets[60];
    int iCurrPacket;
    int iBytesPerSecond;
    int iLastBPSCalcTime;
    int iCountedPackets;
    int iCountedFragments;
    int iFragmentPercentage;
    int iLargestPacket;
    int iSmallestPacket;
};
struct netProfileInfo_s {
    struct netProfileStream_t send;
    netProfileStream_t recieve;
};
struct netadr_t {
    netadrtype_t type;
    byte ip[4];
    short unsigned int port;
    byte ipx[10];
};
COD2_ASSERT_FIELD(netadr_t, type, 0x0);
COD2_ASSERT_FIELD(netadr_t, ip, 0x4);
COD2_ASSERT_FIELD(netadr_t, port, 0x8);
COD2_ASSERT_FIELD(netadr_t, ipx, 0xa);
COD2_ASSERT_SIZE(netadr_t, 0x14);
struct challenge_t {
    netadr_t adr;
    int challenge;
    int time;
    int pingTime;
    int firstTime;
    int firstPing;
    qboolean connected;
    int guid;
};
COD2_ASSERT_FIELD(challenge_t, adr, 0x0);
COD2_ASSERT_FIELD(challenge_t, challenge, 0x14);
COD2_ASSERT_FIELD(challenge_t, guid, 0x2c);
COD2_ASSERT_SIZE(challenge_t, 0x30);
struct netchan_t {
    int outgoingSequence;
    netsrc_t sock;
    int incomingSequence;
    int dropped;
    struct netadr_t remoteAddress;
    int qport;
    int fragmentSequence;
    int fragmentLength;

    byte fragmentBuffer[MAX_MSGLEN];
    qboolean unsentFragments;
    int unsentFragmentStart;
    int unsentLength;
    byte unsentBuffer[MAX_MSGLEN];
    netProfileInfo_t *pProf;
};
COD2_ASSERT_FIELD(netchan_t, outgoingSequence, 0x0);
COD2_ASSERT_FIELD(netchan_t, sock, 0x4);
COD2_ASSERT_FIELD(netchan_t, incomingSequence, 0x8);
COD2_ASSERT_FIELD(netchan_t, dropped, 0xc);
COD2_ASSERT_FIELD(netchan_t, remoteAddress, 0x10);
COD2_ASSERT_FIELD(netchan_t, qport, 0x24);
COD2_ASSERT_FIELD(netchan_t, fragmentSequence, 0x28);
COD2_ASSERT_FIELD(netchan_t, fragmentLength, 0x2c);
COD2_ASSERT_FIELD(netchan_t, fragmentBuffer, 0x30);
COD2_ASSERT_FIELD(netchan_t, unsentFragments, 0x4030);
COD2_ASSERT_FIELD(netchan_t, unsentFragmentStart, 0x4034);
COD2_ASSERT_FIELD(netchan_t, unsentLength, 0x4038);
COD2_ASSERT_FIELD(netchan_t, unsentBuffer, 0x403c);
COD2_ASSERT_FIELD(netchan_t, pProf, 0x803c);
COD2_ASSERT_SIZE(netchan_t, 0x8040);
struct nodetype {
    intptr_t left;
    intptr_t right;
    intptr_t parent;
    intptr_t next;
    intptr_t prev;
    intptr_t head;
    int weight;
    int symbol;
};
struct huff_t {
    int blocNode;
    int blocPtrs;
    node_t *tree;
    node_t *lhead;
    node_t *ltail;
    node_t * loc[257];
    node_t * *freelist;
    node_t nodeList[768];
    node_t * nodePtrs[768];
};
struct objective_t {
    objectiveState_t state;
    vec3_t origin;
    int entNum;
    int teamNum;
    int icon;
};
struct pack_t {
    char iwdFilename[256];
    char iwdBasename[256];
    char iwdGamename[256];
    unzFile handle;
    int checksum;
    int pure_checksum;
    int numfiles;
    byte referenced;
    int hashSize;
    fileInPack_t * *hashTable;
    fileInPack_t *buildBuffer;
};
struct parseInfo_t {
    char token[1024];
    int lines;
    Bool ungetToken;
    Bool spaceDelimited;
    Bool keepStringQuotes;
    Bool csv;
    Bool negativeNumbers;
    const char *errorPrefix;
    const char *warningPrefix;
    int backup_lines;
    const char *backup_text;
    char parseFile[64];
};
struct pc_token_s {
    int type;
    int subtype;
    int intvalue;
    float floatvalue;
    char string[1024];
};
struct phuff_entropy_encoder {
    jpeg_entropy_encoder pub;
    boolean gather_statistics;
    JOCTET *next_output_byte;
    size_t free_in_buffer;
    INT32 put_buffer;
    int put_bits;
    j_compress_ptr cinfo;
    int last_dc_val[4];
    int ac_tbl_no;
    unsigned int EOBRUN;
    unsigned int BE;
    char *bit_buffer;
    unsigned int restarts_to_go;
    int next_restart_num;
    void (*derived_tbls[4])();
    long int * count_ptrs[4];
};
struct playerState_s {
    int commandTime;
    int pm_type;
    int bobCycle;
    int pm_flags;
    int pm_time;
    vec3_t origin;
    vec3_t velocity;
    vec2_t oldVelocity;
    int weaponTime;
    int weaponDelay;
    int grenadeTimeLeft;
    int weaponRestrictKickTime;
    int foliageSoundTime;
    int gravity;
    float leanf;
    int speed;
    int delta_angles[3];
    int groundEntityNum;
    vec3_t vLadderVec;
    int jumpTime;
    float jumpOriginZ;
    int legsTimer;
    int legsAnim;
    int torsoTimer;
    int torsoAnim;
    int legsAnimDuration;
    int torsoAnimDuration;
    int damageTimer;
    int damageDuration;
    int flinchYaw;
    int movementDir;
    int eFlags;
    int eventSequence;
    int events[4];
    int eventParms[4];
    int oldEventSequence;
    int clientNum;
    int offHandIndex;
    int weapon;
    int weaponstate;
    float fWeaponPosFrac;
    int adsDelayTime;
    int viewmodelIndex;
    vec3_t viewangles;
    int viewHeightTarget;
    float viewHeightCurrent;
    int viewHeightLerpTime;
    int viewHeightLerpTarget;
    qboolean viewHeightLerpDown;
    float viewHeightLerpPosAdj;
    vec2_t viewAngleClampBase;
    vec2_t viewAngleClampRange;
    int damageEvent;
    int damageYaw;
    int damagePitch;
    int damageCount;
    int stats[6];
    int ammo[128];
    int ammoclip[128];
    int weapons[4];
    char weaponslots[8];
    int weaponrechamber[4];
    vec3_t mins;
    vec3_t maxs;
    float proneDirection;
    float proneDirectionPitch;
    float proneTorsoPitch;
    int viewlocked;
    int viewlocked_entNum;
    int cursorHint;
    int cursorHintString;
    int cursorHintEntIndex;
    int iCompassFriendInfo;
    float fTorsoHeight;
    float fTorsoPitch;
    float fWaistPitch;
    float holdBreathScale;
    int holdBreathTimer;
    struct MantleState mantleState;
    int entityEventSequence;
    int weapAnim;
    float aimSpreadScale;
    int shellshockIndex;
    int shellshockTime;
    int shellshockDuration;
    objective_t objective[16];
    int deltaTime;
    struct { hudelem_t current[31]; hudelem_t archival[31]; } hud;
};
struct clientSnapshot_t {
    playerState_t ps;
    int num_entities;
    int num_clients;
    int first_entity;
    int first_client;
    int messageSent;
    int messageAcked;
    int messageSize;
};
struct playerTeamState_t {
    int location;
};
union qfile_gus {
    FILE *o;
    unzFile z;
};
struct qfile_us {
    qfile_gut file;
    qboolean unique;
};
struct fileHandleData_t {
    qfile_ut handleFiles;
    qboolean handleSync;
    int fileSize;
    int zipFilePos;
    pack_t *zipFile;
    qboolean streamed;
    char name[256];
};
struct qtime_s {
    int tm_sec;
    int tm_min;
    int tm_hour;
    int tm_mday;
    int tm_mon;
    int tm_year;
    int tm_wday;
    int tm_yday;
    int tm_isdst;
};
#ifndef COD2_SDK_TYPES
struct r_ib_state_t {
    int used;
    int total;
    IDirect3DIndexBuffer9 *buffer;
};
#endif
struct r_lightmapMerge_t {
    short int index;
    float shift[2];
    float scale[2];
};
#ifndef COD2_SDK_TYPES
struct r_vb_state_t {
    int used;
    int total;
    IDirect3DVertexBuffer9 *buffer;
};
#endif
struct rectDef_s {
    float x;
    float y;
    float w;
    float h;
    int horzAlign;
    int vertAlign;
};
struct Window {
    UiRectangle rect[4];
    UiRectangle rectClient[4];
    const char *name;
    const char *group;
    const char *cinematicName;
    int cinematic;
    int style;
    int border;
    int ownerDraw;
    int ownerDrawFlags;
    float borderSize;
    int staticFlags;
    int dynamicFlags[4];
    UiRectangle rectEffects0[4];
    UiRectangle rectEffects1[4];
    int offsetTime[4];
    int nextTime;
    vec4_t foreColor;
    vec4_t backColor;
    vec4_t borderColor;
    vec4_t outlineColor;
    MaterialHandle background;
};
struct itemDef_s {
    Window window;
    UiRectangle textRect[4];
    int type;
    int dataType;
    int alignment;
    int fontEnum;
    int textalignment;
    float textalignx;
    float textaligny;
    float textscale;
    int textStyle;
    const char *text;
    qboolean textSavegameInfo;
    menuDef_t *parent;
    const char *mouseEnterText;
    const char *mouseExitText;
    const char *mouseEnter;
    const char *mouseExit;
    const char *action;
    const char *onAccept;
    const char *onFocus;
    const char *leaveFocus;
    const char *dvar;
    const char *dvarTest;
    ItemKeyHandler *onKey;
    const char *enableDvar;
    int dvarFlags;
    snd_alias_list_t *focusSound;
    float special;
    int cursorPos[4];
    union itemDefData_t typeData;
    int imageTrack;
};
struct menuDef_t {
    struct Window window;
    const char *font;
    qboolean fullScreen;
    int itemCount;
    int fontIndex;
    int cursorItem[4];
    int fadeCycle;
    float fadeClamp;
    float fadeAmount;
    float fadeInAmount;
    float blurRadius;
    const char *onOpen;
    const char *onClose;
    const char *onESC;
    ItemKeyHandler *onKey;
    const char *soundName;
    int imageTrack;
    vec4_t focusColor;
    vec4_t disableColor;
    itemDef_t * *items;
};
struct refdef_s {
    int x;
    int y;
    int width;
    int height;
    float fov_x;
    float fov_y;
    vec3_t vieworg;
    vec3_t viewaxis[3];
    int time;
    float zNear;
    float blurRadius;
    int viewIndex;
};
struct savable_state {
    INT32 put_buffer;
    int put_bits;
    int last_dc_val[4];
};
struct huff_entropy_decoder {
    jpeg_entropy_decoder pub;
    struct bitread_perm_state bitstate;
    struct savable_state saved;
    unsigned int restarts_to_go;
    d_derived_tbl * dc_derived_tbls[4];
    d_derived_tbl * ac_derived_tbls[4];
    d_derived_tbl * dc_cur_tbls[10];
    d_derived_tbl * ac_cur_tbls[10];
    boolean dc_needed[10];
    boolean ac_needed[10];
};
struct huff_entropy_encoder {
    jpeg_entropy_encoder pub;
    struct savable_state saved;
    unsigned int restarts_to_go;
    int next_restart_num;
    c_derived_tbl * dc_derived_tbls[4];
    c_derived_tbl * ac_derived_tbls[4];
    long int * dc_count_ptrs[4];
    long int * ac_count_ptrs[4];
};
struct phuff_entropy_decoder {
    jpeg_entropy_decoder pub;
    struct bitread_perm_state bitstate;
    struct savable_state saved;
    unsigned int restarts_to_go;
    d_derived_tbl * derived_tbls[4];
    d_derived_tbl *ac_derived_tbl;
};
struct scrStringGlob_t {
    HashEntry hashTable[16384];
    Bool inited;
    HashEntry *nextFreeEntry;
};
struct scrVarGlob_t {
    VariableValueInternal variableList[65534];
};
struct scr_anim_s {
    short unsigned int index;
    short unsigned int tree;
};
struct scr_animtree_t {
    struct XAnim_s *anims;
};
struct animScriptData_t {
    animation_t animations[512];
    int numAnimations;
    animScript_t scriptAnims[4][41];
    animScript_t scriptCannedAnims[4][41];
    animScript_t scriptStateChange[4][4];
    animScript_t scriptEvents[19];
    animScriptItem_t scriptItems[2048];
    int numScriptItems;
    struct scr_animtree_t animTree;
    short unsigned int torsoAnim;
    short unsigned int legsAnim;
    short unsigned int turningAnim;
    snd_alias_list_t * (*soundAlias)(const char *);
    int (*playSoundAlias)(int, snd_alias_list_t *);
};
struct bgs_t {
    struct animScriptData_t animScriptData;
    struct { scr_animtree_t tree; scr_anim_t root; scr_anim_t torso; scr_anim_t legs; scr_anim_t turning; } generic_human;
    int time;
    int latestSnapshotTime;
    int frametime;
    int anim_user;
    struct XModel * (*GetXModel)(const char *);
    void (*CreateDObj)(void *, unsigned short, void *, int, void *);
    void (*SafeDObjFree)(int);
    void * (*AllocXAnim)();
    clientInfo_t clientinfo[64];
};
struct scr_const_t {
    scr_string_t _;
    scr_string_t allies;
    scr_string_t axis;
    scr_string_t current;
    scr_string_t damage;
    scr_string_t death;
    scr_string_t dlight;
    scr_string_t done;
    scr_string_t empty;
    scr_string_t entity;
    scr_string_t failed;
    scr_string_t fraction;
    scr_string_t goal;
    scr_string_t grenade;
    scr_string_t info_notnull;
    scr_string_t invisible;
    scr_string_t key1;
    scr_string_t key2;
    scr_string_t killanimscript;
    scr_string_t left;
    scr_string_t movedone;
    scr_string_t noclass;
    scr_string_t normal;
    scr_string_t pistol;
    scr_string_t plane_waypoint;
    scr_string_t player;
    scr_string_t position;
    scr_string_t primary;
    scr_string_t primaryb;
    scr_string_t prone;
    scr_string_t right;
    scr_string_t rocket;
    scr_string_t rotatedone;
    scr_string_t script_brushmodel;
    scr_string_t script_model;
    scr_string_t script_origin;
    scr_string_t spectator;
    scr_string_t stand;
    scr_string_t surfacetype;
    scr_string_t target_script_trigger;
    scr_string_t tempEntity;
    scr_string_t touch;
    scr_string_t trigger;
    scr_string_t trigger_use;
    scr_string_t trigger_use_touch;
    scr_string_t trigger_damage;
    scr_string_t trigger_lookat;
    scr_string_t truck_cam;
    scr_string_t worldspawn;
    scr_string_t binocular_enter;
    scr_string_t binocular_exit;
    scr_string_t binocular_fire;
    scr_string_t binocular_release;
    scr_string_t binocular_drop;
    scr_string_t begin;
    scr_string_t intermission;
    scr_string_t menuresponse;
    scr_string_t playing;
    scr_string_t none;
    scr_string_t dead;
    scr_string_t auto_change;
    scr_string_t manual_change;
    scr_string_t freelook;
    scr_string_t call_vote;
    scr_string_t vote;
    scr_string_t snd_enveffectsprio_level;
    scr_string_t snd_enveffectsprio_shellshock;
    scr_string_t snd_channelvolprio_holdbreath;
    scr_string_t snd_channelvolprio_pain;
    scr_string_t snd_channelvolprio_shellshock;
    scr_string_t tag_flash;
    scr_string_t tag_flash_11;
    scr_string_t tag_flash_2;
    scr_string_t tag_flash_22;
    scr_string_t tag_brass;
    scr_string_t j_head;
    scr_string_t tag_weapon;
    scr_string_t tag_player;
    scr_string_t tag_camera;
    scr_string_t tag_aim;
    scr_string_t tag_aim_animated;
    scr_string_t tag_origin;
    scr_string_t tag_butt;
    scr_string_t tag_weapon_right;
    scr_string_t back_low;
    scr_string_t back_mid;
    scr_string_t back_up;
    scr_string_t neck;
    scr_string_t head;
    scr_string_t pelvis;
};
struct scr_entref_t {
    short unsigned int entnum;
    short unsigned int classnum;
};
struct scr_localVar_t {
    unsigned int name;
};
struct searchpath_s {
    intptr_t next;
    pack_t *pack;
    directory_t *dir;
    qboolean bLocalized;
    int language;
};
struct serverInfo_t {
    netadr_t adr;
    byte netType;
    byte clients;
    byte maxClients;
    byte dirty;
    byte allowAnonymous;
    byte bPassword;
    byte pure;
    char friendlyfire;
    char killcam;
    char consoleDisabled;
    byte hardware;
    byte mod;
    byte voice;
    byte requestCount;
    short int minPing;
    short int maxPing;
    short int ping;
    char hostName[32];
    char mapName[32];
    char game[24];
    char gameType[16];
};
COD2_ASSERT_FIELD(serverInfo_t, adr, 0x0);
COD2_ASSERT_FIELD(serverInfo_t, netType, 0x14);
COD2_ASSERT_FIELD(serverInfo_t, requestCount, 0x21);
COD2_ASSERT_FIELD(serverInfo_t, minPing, 0x22);
COD2_ASSERT_FIELD(serverInfo_t, hostName, 0x28);
COD2_ASSERT_FIELD(serverInfo_t, gameType, 0x80);
COD2_ASSERT_SIZE(serverInfo_t, 0x90);
union small_pool_struct {
    int hdr;
    double dummy;
};
struct my_memory_mgr {
    jpeg_memory_mgr pub;
    small_pool_ptr small_list[2];
    large_pool_ptr large_list[2];
    jvirt_sarray_ptr virt_sarray_list;
    jvirt_barray_ptr virt_barray_list;
    long int total_space_allocated;
    JDIMENSION last_rowsperchunk;
};
struct snd_alias_list_t {
    const char *aliasName;
    snd_alias_t *head;
    int count;
    intptr_t pHashNext;
};
struct snd_alias_t {
    const char *pszAliasName;
    const char *pszSubtitle;
    const char *pszSecondaryAliasName;
    SoundFile *soundFile;
    int iSequence;
    float fVolMin;
    float fVolMax;
    float fPitchMin;
    float fPitchMax;
    float fDistMin;
    float fDistMax;
    int flags;
    float fSlavePercentage;
    float fProbability;
    float fLfePercentage;
    int startDelay;
    SndCurve *volumeFalloffCurve;
};
struct srfPoly_t {
    surfaceType_t surfaceType;
    MaterialHandle material;
    short unsigned int lmapIndex;
    short unsigned int vertCount;
    GfxWorldVertex *verts;
};
struct GfxBackEndData {
    int frameCount;
    int drawSurfCount;
    GfxDrawSurf drawSurfs[65536];
    int surfPos;
    byte surfsBuffer[131072];
    int entityCount;
    GfxEntity entities[2046];
    int polyCount;
    srfPoly_t polys[2048];
    int polyVertCount;
    GfxWorldVertex polyVerts[8192];
    r_vb_state_t *skinnedCacheVb;
    byte *tempSkinBuf;
    int tempSkinPos;
    int viewParmCount;
    GfxViewParms viewParms[25];
    struct GfxFog fogSettings;
    struct GfxCmdArray commands;
    DebugGlobals debugGlobals;
};
struct sunflare_t {
    Bool hasValidData;
    Material *spriteMaterial;
    Material *flareMaterial;
    float spriteSize;
    float flareMinSize;
    float flareMinDot;
    float flareMaxSize;
    float flareMaxDot;
    float flareMaxAlpha;
    int flareFadeInTime;
    int flareFadeOutTime;
    float blindMinDot;
    float blindMaxDot;
    float blindMaxDarken;
    int blindFadeInTime;
    int blindFadeOutTime;
    float glareMinDot;
    float glareMaxDot;
    float glareMaxLighten;
    int glareFadeInTime;
    int glareFadeOutTime;
    vec3_t sunFxPosition;
};
struct GfxWorld {
    const char *name;
    const char *baseName;
    int nodeCount;
    mnode_t *nodes;
    int surfaceCount;
    GfxSurface *surfaces;
    int skySurfCount;
    int *skyStartSurfs;
    GfxImage *skyImage;
    GfxSamplerState skySamplerState;
    int vertexCount;
    struct GfxWorldVertexData vd;
    struct SunLightParseParams sunParse;
    struct GfxLight sunLight;
    vec3_t sunColorFromBsp;
    int cullGroupCount;
    GfxCullGroup *cullGroups;
    int smodelCount;
    GfxStaticModelInstance *smodelInsts;
    int cellCount;
    GfxCell *cells;
    int lightmapCount;
    GfxLightmapArray *lightmaps;
    GfxImage *smodelLightingImage;
    vec3_t smodelLightingLookupScale;
    struct GfxLightGrid lightGrid;
    vec4_t (*smodelLightingColorTable)[6];
    float *smodelLightingSunVisTable;
    int modelCount;
    GfxBrushModel *models;
    vec3_t mins;
    vec3_t maxs;
    unsigned int checksum;
    int materialMemoryCount;
    MaterialMemory *materialMemory;
    struct sunflare_t sun;
    vec4_t outdoorLookupMatrix[4];
    GfxImage *outdoorImage;
};
union sval_u {
    int type;
    unsigned int stringValue;
    unsigned int idValue;
    float floatValue;
    int intValue;
    intptr_t node;
    unsigned int sourcePosValue;
    const char *codePosValue;
    const char *debugString;
    scr_block_s *block;
};
struct VariableCompileValue {
    VariableValue value;
    sval_t sourcePos;
};
struct svscmd_info_t {
    char cmd[1024];
    int time;
    int type;
};
struct sysEvent_t {
    int evTime;
    sysEventType_t evType;
    int evValue;
    int evValue2;
    int evPtrLength;
    void *evPtr;
};
#ifndef COD2_SDK_TYPES
struct tagRECT {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
};
#endif
#ifndef COD2_SDK_TYPES
struct LARGE_INTEGER {
    void (*Format)();
    netProfilePacket_t Type;
    D3DRESOURCETYPE Usage;
    _D3DSTATEBLOCKTYPE *Pool;
    void (*MultiSampleType)();
    D3DRESOURCETYPE MultiSampleQuality;
    IDirect3DBaseTexture9 *Width;
    IDirect3DBaseTexture9 *Height;
};
#endif
struct tempBanSlot_t {
    int guid;
    int banTime;
};
struct tm_unz_s {
    uInt tm_sec;
    uInt tm_min;
    uInt tm_hour;
    uInt tm_mday;
    uInt tm_mon;
    uInt tm_year;
};
struct trStatistics_t {
    int c_indexes;
    int c_fxIndexes;
    int c_viewIndexes;
    int c_shadowIndexes;
    int c_vertexes;
    int c_batches;
    int c_refents;
    float dc;
    struct Image_MemUsage c_imageUsage;
};
struct trXSkin_t {
    MaterialHandle *materialHandles;
};
struct trace_t {
    float fraction;
    vec3_t normal;
    int surfaceFlags;
    int contents;
    const char *material;
    short unsigned int entityNum;
    short unsigned int partName;
    short unsigned int partGroup;
    byte allsolid;
    byte startsolid;
};
struct trajectory_t {
    trType_t trType;
    int trTime;
    int trDuration;
    vec3_t trBase;
    vec3_t trDelta;
};
struct entityState_s {
    int number;
    int eType;
    int eFlags;
    struct trajectory_t pos;
    trajectory_t apos;
    int time;
    int time2;
    vec3_t origin2;
    vec3_t angles2;
    int otherEntityNum;
    int attackerEntityNum;
    int groundEntityNum;
    int constantLight;
    int loopSound;
    int surfType;
    union { int brushmodel; int item; int xmodel; } index;
    int clientNum;
    int iHeadIcon;
    int iHeadIconTeam;
    int solid;
    int eventParm;
    int eventSequence;
    int events[4];
    int eventParms[4];
    int weapon;
    int legsAnim;
    int torsoAnim;
    float leanf;
    union { int scale; int eventParm2; };
    int dmgFlags;
    int animMovetype;
    float fTorsoHeight;
    float fTorsoPitch;
    float fWaistPitch;
};
struct archivedEntity_s {
    entityState_t s;
    struct archivedEntityShared_t r;
};
struct centity_s {
    entityState_t currentState;
    entityState_t nextState;
    Bool nextValid;
    byte cullIn;
    Bool bMuzzleFlash;
    Bool bTrailMade;
    int previousEventSequence;
    int miscTime;
    vec3_t lerpOrigin;
    vec3_t lerpAngles;
    vec3_t lightingOrigin;
    int dl_time;
    MaterialHandle voiceChatSprite;
    int voiceChatSpriteTime;
    struct XAnimTree_s *tree;
    int localClientNum;
};
struct svEntity_s {
    short unsigned int worldSector;
    short unsigned int nextEntityInWorldSector;
    archivedEntity_t baseline;
    int numClusters;
    int clusternums[16];
    int lastCluster;
    int linkcontents;
    vec2_t linkmin;
    vec2_t linkmax;
};
struct server_t {
    serverState_t state;
    qboolean restarting;
    int start_frameTime;
    int checksumFeed;
    int timeResidual;
    int nextFrameTime;
    struct cmodel_t * models[256];
    char * configstrings[2048];
    svEntity_t svEntities[1024];
    const char *entityParsePoint;
    gentity_t *gentities;
    int gentitySize;
    int num_entities;
    playerState_t *gameClients;
    int gameClientSize;
    int skelTimeStamp;
    int skelMemPos;
    int bpsWindow[20];
    int bpsWindowSteps;
    int bpsTotalBytes;
    int bpsMaxBytes;
    int ubpsWindow[20];
    int ubpsTotalBytes;
    int ubpsMaxBytes;
    float ucompAve;
    int ucompNum;
    char gametype[64];
};
struct trigger_ent_t {
    int threshold;
    int accumulate;
    int timestamp;
    int singleUserEntIndex;
};
struct gentity_s {
    entityState_t s;
    struct entityShared_t r;
    gclient_t *client;
    turretInfo_t *pTurretInfo;
    byte physicsObject;
    byte takedamage;
    byte active;
    byte nopickup;
    byte model;
    byte attachIgnoreCollision;
    byte handler;
    byte team;
    scr_string_t classname;
    scr_string_t target;
    scr_string_t targetname;
    int spawnflags;
    int flags;
    int eventTime;
    qboolean freeAfterEvent;
    qboolean unlinkAfterEvent;
    int clipmask;
    int processedFrame;
    int parent;
    int nextthink;
    int health;
    int maxHealth;
    int damage;
    int count;
    int chain;
    union { struct item_ent_t item; struct trigger_ent_t trigger; struct mover_ent_t mover; struct corpse_ent_t corpse; struct grenade_ent_t grenade; };
    int tagInfo;
    int tagChildren;
    byte attachModelNames[7];
    scr_string_t attachTagNames[7];
    int useCount;
    int nextFree;
};
struct trigger_info_t {
    short unsigned int entnum;
    short unsigned int otherEntnum;
    int useCount;
    int otherUseCount;
};
#ifndef COD2_SDK_TYPES
struct D3DDISPLAYMODE {
    UINT Width;
    UINT Height;
    UINT RefreshRate;
    D3DFORMAT Format;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DPixelShader9 {
    MaterialShaderArgument *adr;
    MaterialPassDx9 netType;
    MaterialPassDx9 clients;
    MaterialPassDx9 maxClients;
    MaterialPassDx9 dirty;
    MaterialPassDx9 allowAnonymous;
    MaterialPassDx9 bPassword;
    MaterialPassDx9 pure;
    int friendlyfire[2];
    int killcam[2];
    int consoleDisabled[2];
    MaterialPassDx9 hardware;
    MaterialPassDx9 mod;
    MaterialPassDx9 voice;
    MaterialPassDx9 requestCount;
    IDirect3D9 *minPing;
    IDirect3D9 *maxPing;
    IDirect3D9 *ping;
    WaterWritable hostName;
    WaterWritable mapName;
    D3DCAPS9 game;
    D3DDISPLAYMODE gameType;
};
#endif
struct unz_file_info_internal_s {
    uLong offset_curfile;
};
struct unz_file_info_s {
    uLong version;
    uLong version_needed;
    uLong flag;
    uLong compression_method;
    uLong dosDate;
    uLong crc;
    uLong compressed_size;
    uLong uncompressed_size;
    uLong size_filename;
    uLong size_file_extra;
    uLong size_file_comment;
    uLong disk_num_start;
    uLong internal_fa;
    uLong external_fa;
    tm_unz tmu_date;
};
struct unz_global_info_s {
    uLong number_entry;
    uLong size_comment;
};
struct unz_s {
    FILE *file;
    unz_global_info gi;
    uLong byte_before_the_zipfile;
    uLong num_file;
    uLong pos_in_central_dir;
    uLong current_file_ok;
    uLong central_pos;
    uLong size_central_dir;
    uLong offset_central_dir;
    unz_file_info cur_file_info;
    unz_file_info_internal cur_file_info_internal;
    file_in_zip_read_info_s *pfile_in_zip_read;
};
struct usercmd_s {
    int serverTime;
    int buttons;
    byte weapon;
    byte offHandIndex;
    int angles[3];
    signed char forwardmove;
    signed char rightmove;
};
struct clientSession_t {
    sessionState_t sessionState;
    int forceSpectatorClient;
    int status_icon;
    int archiveTime;
    int score;
    int deaths;
    short unsigned int scriptPersId;
    clientConnected_t connected;
    usercmd_t cmd;
    usercmd_t oldcmd;
    qboolean localClient;
    qboolean predictItemPickup;
    char newnetname[32];
    int maxHealth;
    int enterTime;
    struct playerTeamState_t teamState;
    int voteCount;
    int teamVoteCount;
    int viewmodelIndex;
    int noSpectate;
    qboolean teamInfo;
    clientState_t cs;
    int psOffsetTime;
};
struct client_s {
    int state;
    qboolean sendAsActive;
    const char *dropReason;
    char userinfo[1024];
    svscmd_info_t reliableCommandInfo[128];
    int reliableSequence;
    int reliableAcknowledge;
    int reliableSent;
    int messageAcknowledge;
    int gamestateMessageNum;
    int challenge;
    usercmd_t lastUsercmd;
    int lastClientCommand;
    char lastClientCommandString[1024];
    unsigned char * (*gentity)[16];
    char name[32];
    char downloadName[64];
    fileHandle_t download;
    int downloadSize;
    int downloadCount;
    int downloadClientBlock;
    int downloadCurrentBlock;
    int downloadXmitBlock;
    unsigned char * downloadBlocks[8];
    int downloadBlockSize[8];
    qboolean downloadEOF;
    int downloadSendTime;
    int deltaMessage;
    int nextReliableTime;
    int lastPacketTime;
    int lastConnectTime;
    int nextSnapshotTime;
    qboolean rateDelayed;
    int timeoutCount;
    clientSnapshot_t frames[32];
    int ping;
    int rate;
    int snapshotMsec;
    int pureAuthentic;
    struct netchan_t netchan;
    int guid;
    short unsigned int scriptId;
    qboolean bIsTestClient;
    int serverId;
    VoicePacket_t voicePackets[40];
    int voicePacketCount;
    Bool muteList[64];
    Bool sendVoice;
};
#pragma pack(push, 4)
#pragma pack(pop)
#ifndef COD2_SDK_TYPES
struct vidConfig_t {
    int width;
    int height;
    int displayFrequency;
    qboolean isFullscreen;
    float aspectRatioWindow;
    float aspectRatioPixel;
    int maxTextureSize;
    int maxTextureMaps;
    int maxTextureCoords;
    int maxActiveLights;
    Bool deviceSupportsGamma;
};
#endif
struct clientStatic_t {
    qboolean quit;
    qboolean hunkUsersStarted;
    char servername[256];
    qboolean rendererStarted;
    qboolean soundStarted;
    qboolean uiStarted;
    int frametime;
    int realtime;
    int realFrametime;
    struct clientLogo_t logo;
    int numlocalservers;
    serverInfo_t localServers[128];
    qboolean waitglobalserverresponse;
    int numglobalservers;
    serverInfo_t globalServers[20000];
    int numfavoriteservers;
    serverInfo_t favoriteServers[128];
    int pingUpdateSource;
    netadr_t authorizeServer;
    MaterialHandle whiteMaterial;
    MaterialHandle consoleMaterial;
    FontHandle consoleFont;
    struct vidConfig_t vidConfig;
    struct clientDebug_t debug;
};
COD2_ASSERT_FIELD(clientStatic_t, localServers, 0x13c);
COD2_ASSERT_FIELD(clientStatic_t, globalServers, 0x4944);
COD2_ASSERT_FIELD(clientStatic_t, favoriteServers, 0x2c3b48);
COD2_ASSERT_FIELD(clientStatic_t, authorizeServer, 0x2c834c);
COD2_ASSERT_SIZE(clientStatic_t, 0x2c83bc);
struct water_t {
    struct WaterWritable writable;
    complex_t *H0;
    float *wTerm;
    int M;
    int N;
    float Lx;
    float Lz;
    float gravity;
    float windvel;
    vec2_t winddir;
    float amplitude;
    vec4_t codeConstant;
    GfxImage *image;
};
struct working_state {
    JOCTET *next_output_byte;
    size_t free_in_buffer;
    savable_state cur;
    j_compress_ptr cinfo;
};
struct worldContents_s {
    int contentsStaticModels;
    int contentsEntities;
    short unsigned int entities;
    short unsigned int staticModels;
};
struct worldTree_s {
    float dist;
    short unsigned int axis;
    union { short unsigned int parent; short unsigned int nextFree; } u;
    short unsigned int child[2];
};
struct worldSector_s {
    worldContents_t contents;
    worldTree_t tree;
};
struct z_stream_s {
    Bytef *next_in;
    uInt avail_in;
    uLong total_in;
    Bytef *next_out;
    uInt avail_out;
    uLong total_out;
    char *msg;
    struct internal_state *state;
    alloc_func zalloc;
    free_func zfree;
    voidpf opaque;
    int data_type;
    uLong adler;
    uLong reserved;
};
struct file_in_zip_read_info_s {
    char *read_buffer;
    z_stream stream;
    uLong pos_in_zipfile;
    uLong stream_initialised;
    uLong offset_local_extrafield;
    uInt size_local_extrafield;
    uLong pos_local_extrafield;
    uLong rest_read_compressed;
    uLong rest_read_uncompressed;
    FILE *file;
    uLong compression_method;
    uLong byte_before_the_zipfile;
};
typedef jpeg_decompress_struct (*hist2d)[64];
typedef jpeg_d_post_controller (*histptr)[4];
typedef jpeg_component_info * (*my_fdct_ptr)[10];
COD2_ASSERT_FIELD(struct DpvsGlobals, drawEntities, 0x65);
COD2_ASSERT_FIELD(struct DpvsGlobals, drawSmodels, 0x66);
COD2_ASSERT_FIELD(struct DpvsGlobals, drawXmodels, 0x67);
COD2_ASSERT_FIELD(struct DpvsGlobals, _tail, 0x69);
COD2_ASSERT_FIELD(struct FxArchive, memFile, 0x00);
COD2_ASSERT_FIELD(struct FxArchive, isReading, 0x04);
COD2_ASSERT_FIELD(struct FxArchive, unusedFlag, 0x05);
COD2_ASSERT_FIELD(struct FxArchive, pad, 0x06);
COD2_ASSERT_FIELD(struct FxArchive, byteCounter, 0x08);
COD2_ASSERT_FIELD(struct FxArchive, repeatCount, 0x0c);
COD2_ASSERT_FIELD(struct FxArchive, zeroCount, 0x10);
COD2_ASSERT_FIELD(struct FxArchive, startPos, 0x14);
COD2_ASSERT_FIELD(struct Effect, field_0x10, 0x10);
COD2_ASSERT_FIELD(struct Effect, deathEffect, 0x2c);
COD2_ASSERT_FIELD(struct Effect, emitEffect, 0x30);
COD2_ASSERT_FIELD(struct Effect, impactEffect, 0x34);
COD2_ASSERT_FIELD(struct Effect, field_0x38, 0x38);
COD2_ASSERT_FIELD(struct Particle, base, 0x000);
COD2_ASSERT_FIELD(struct Particle, subclassField0, 0xc4);
COD2_ASSERT_FIELD(struct Particle, subclassField1, 0xc8);
COD2_ASSERT_FIELD(struct Particle, subclassField2, 0xcc);
COD2_ASSERT_FIELD(struct Particle, windModifier, 0xf8);
COD2_ASSERT_FIELD(struct Particle, _unk_0xfc, 0xfc);
COD2_ASSERT_FIELD(struct Particle, nonUniformScale, 0x104);
COD2_ASSERT_FIELD(struct Particle, startFrame, 0x108);
COD2_ASSERT_FIELD(struct Particle, frameRate, 0x10c);
COD2_ASSERT_FIELD(struct Particle, sequenceLoopMode, 0x110);
COD2_ASSERT_FIELD(struct Particle, sequenceLoopTimes, 0x114);
COD2_ASSERT_FIELD(struct Particle, blendWeight, 0x118);
COD2_ASSERT_FIELD(struct Particle, colorChannelInstance, 0x144);
COD2_ASSERT_FIELD(struct Particle, colorRandChannelInstance, 0x150);
COD2_ASSERT_FIELD(struct Particle, alphaChannelInstance, 0x15c);
COD2_ASSERT_FIELD(struct Particle, alphaRandChannelInstance, 0x168);
COD2_ASSERT_FIELD(struct Particle, sizeChannelInstance, 0x174);
COD2_ASSERT_FIELD(struct Particle, sizeRandChannelInstance, 0x180);
COD2_ASSERT_FIELD(struct Particle, size2ChannelInstance, 0x18c);
COD2_ASSERT_FIELD(struct Particle, size2RandChannelInstance, 0x198);
COD2_ASSERT_FIELD(struct Particle, rotationDeltaChannelInstance, 0x1a4);
COD2_ASSERT_FIELD(struct Particle, rotationDeltaRandChannelInstance, 0x1b0);
COD2_ASSERT_FIELD(struct Particle, velocityXChannelInstance, 0x1bc);
COD2_ASSERT_FIELD(struct Particle, velocityYChannelInstance, 0x1c8);
COD2_ASSERT_FIELD(struct Particle, velocityZChannelInstance, 0x1d4);
COD2_ASSERT_FIELD(struct Particle, velocityXRandChannelInstance, 0x1e0);
COD2_ASSERT_FIELD(struct Particle, velocityYRandChannelInstance, 0x1ec);
COD2_ASSERT_FIELD(struct Particle, velocityZRandChannelInstance, 0x1f8);
COD2_ASSERT_FIELD(struct Particle, velocity2XChannelInstance, 0x204);
COD2_ASSERT_FIELD(struct Particle, velocity2YChannelInstance, 0x210);
COD2_ASSERT_FIELD(struct Particle, velocity2ZChannelInstance, 0x21c);
COD2_ASSERT_FIELD(struct Particle, velocity2XRandChannelInstance, 0x228);
COD2_ASSERT_FIELD(struct Particle, velocity2YRandChannelInstance, 0x234);
COD2_ASSERT_FIELD(struct Particle, velocity2ZRandChannelInstance, 0x240);

#include "universal/com_vector.h"
#include "universal/com_types.h"
#include "EffectsCore/fx_types.h"
#include "gfx_d3d/r_d3d9_types.h"
#include "universal/q_shared_types.h"
#include "gfx_d3d/gfx_types.h"
#include "script/scr_types.h"
#include "xanim/xanim_shared_types.h"
#include "qcommon/qcommon_types.h"
#include "game/g_types.h"
#include "bgame/bg_types.h"
#include "ui_mp/ui_types.h"
#include "server_mp/sv_types.h"
#include "client_mp/cl_types.h"
#include "win32/win_types.h"
#include "universal/q_misc_types.h"
