// Direct3D 9 declarations for files built without the SDK headers (COD2_SDK_TYPES unset). Included from universal/q_types.h.
#pragma once
#ifndef COD2_SDK_TYPES
typedef enum D3DSTATEBLOCKTYPE _D3DSTATEBLOCKTYPE;
#endif
typedef struct HWND__ HWND__;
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
typedef struct IDirect3DVolumeTexture9 IDirect3DVolumeTexture9;
#endif
typedef struct _D3DADAPTER_IDENTIFIER9 _D3DADAPTER_IDENTIFIER9;
typedef struct _D3DCOLORVALUE _D3DCOLORVALUE;
typedef struct _D3DLIGHT9 _D3DLIGHT9;
typedef struct _D3DLOCKED_BOX _D3DLOCKED_BOX;
typedef struct _D3DLOCKED_RECT _D3DLOCKED_RECT;
typedef struct _D3DMATERIAL9 _D3DMATERIAL9;
typedef struct _D3DPRESENT_PARAMETERS_ _D3DPRESENT_PARAMETERS_;
typedef struct _D3DSURFACE_DESC _D3DSURFACE_DESC;
typedef struct _D3DVECTOR _D3DVECTOR;
typedef struct _D3DVERTEXELEMENT9 _D3DVERTEXELEMENT9;
typedef struct _D3DVOLUME_DESC _D3DVOLUME_DESC;
typedef struct _GUID _GUID;
typedef struct tagPOINT tagPOINT;
#ifndef COD2_SDK_TYPES
typedef enum D3DBACKBUFFER_TYPE D3DBACKBUFFER_TYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DLIGHTTYPE D3DLIGHTTYPE;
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
typedef enum D3DSAMPLERSTATETYPE D3DSAMPLERSTATETYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DSTATEBLOCKTYPE D3DSTATEBLOCKTYPE;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DSWAPEFFECT D3DSWAPEFFECT;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DTEXTURETRANSFORMFLAGS D3DTEXTURETRANSFORMFLAGS;
#endif
#ifndef COD2_SDK_TYPES
typedef enum D3DTRANSFORMSTATETYPE D3DTRANSFORMSTATETYPE;
#endif
typedef enum _D3DCUBEMAP_FACES _D3DCUBEMAP_FACES;
typedef enum _D3DTEXTUREFILTERTYPE _D3DTEXTUREFILTERTYPE;
#ifndef COD2_SDK_TYPES
typedef struct _D3DCOLORVALUE D3DCOLORVALUE;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DVECTOR D3DVECTOR;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _GUID GUID;
#endif
#ifndef COD2_SDK_TYPES
typedef struct ID3DXBuffer ID3DXBuffer;
#endif
#ifndef COD2_SDK_TYPES
typedef struct ID3DXInclude ID3DXInclude;
#endif
#ifndef COD2_SDK_TYPES
enum D3DBACKBUFFER_TYPE {
    D3DBACKBUFFER_TYPE_MONO = 0,
    D3DBACKBUFFER_TYPE_LEFT = 1,
    D3DBACKBUFFER_TYPE_RIGHT = 2,
    D3DBACKBUFFER_TYPE_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DLIGHTTYPE {
    D3DLIGHT_POINT = 1,
    D3DLIGHT_SPOT = 2,
    D3DLIGHT_DIRECTIONAL = 3,
    D3DLIGHT_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DPOOL {
    D3DPOOL_DEFAULT = 0,
    D3DPOOL_MANAGED = 1,
    D3DPOOL_SYSTEMMEM = 2,
    D3DPOOL_SCRATCH = 3,
    D3DPOOL_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DPRIMITIVETYPE {
    D3DPT_POINTLIST = 1,
    D3DPT_LINELIST = 2,
    D3DPT_LINESTRIP = 3,
    D3DPT_TRIANGLELIST = 4,
    D3DPT_TRIANGLESTRIP = 5,
    D3DPT_TRIANGLEFAN = 6,
    D3DPT_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DQUERYTYPE {
    D3DQUERYTYPE_VCACHE = 4,
    D3DQUERYTYPE_RESOURCEMANAGER = 5,
    D3DQUERYTYPE_VERTEXSTATS = 6,
    D3DQUERYTYPE_EVENT = 8,
    D3DQUERYTYPE_OCCLUSION = 9,
    D3DQUERYTYPE_TIMESTAMP = 10,
    D3DQUERYTYPE_TIMESTAMPDISJOINT = 11,
    D3DQUERYTYPE_TIMESTAMPFREQ = 12,
    D3DQUERYTYPE_PIPELINETIMINGS = 13,
    D3DQUERYTYPE_INTERFACETIMINGS = 14,
    D3DQUERYTYPE_VERTEXTIMINGS = 15,
    D3DQUERYTYPE_PIXELTIMINGS = 16,
    D3DQUERYTYPE_BANDWIDTHTIMINGS = 17,
    D3DQUERYTYPE_CACHEUTILIZATION = 18
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DSAMPLERSTATETYPE {
    D3DSAMP_ADDRESSU = 1,
    D3DSAMP_ADDRESSV = 2,
    D3DSAMP_ADDRESSW = 3,
    D3DSAMP_BORDERCOLOR = 4,
    D3DSAMP_MAGFILTER = 5,
    D3DSAMP_MINFILTER = 6,
    D3DSAMP_MIPFILTER = 7,
    D3DSAMP_MIPMAPLODBIAS = 8,
    D3DSAMP_MAXMIPLEVEL = 9,
    D3DSAMP_MAXANISOTROPY = 10,
    D3DSAMP_SRGBTEXTURE = 11,
    D3DSAMP_ELEMENTINDEX = 12,
    D3DSAMP_DMAPOFFSET = 13,
    D3DSAMP_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DSTATEBLOCKTYPE {
    D3DSBT_ALL = 1,
    D3DSBT_PIXELSTATE = 2,
    D3DSBT_VERTEXSTATE = 3,
    D3DSBT_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DSWAPEFFECT {
    D3DSWAPEFFECT_DISCARD = 1,
    D3DSWAPEFFECT_FLIP = 2,
    D3DSWAPEFFECT_COPY = 3,
    D3DSWAPEFFECT_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DTEXTURETRANSFORMFLAGS {
    D3DTTFF_DISABLE = 0,
    D3DTTFF_COUNT1 = 1,
    D3DTTFF_COUNT2 = 2,
    D3DTTFF_COUNT3 = 3,
    D3DTTFF_COUNT4 = 4,
    D3DTTFF_PROJECTED = 256,
    D3DTTFF_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum D3DTRANSFORMSTATETYPE {
    D3DTS_VIEW = 2,
    D3DTS_PROJECTION = 3,
    D3DTS_TEXTURE0 = 16,
    D3DTS_TEXTURE1 = 17,
    D3DTS_TEXTURE2 = 18,
    D3DTS_TEXTURE3 = 19,
    D3DTS_TEXTURE4 = 20,
    D3DTS_TEXTURE5 = 21,
    D3DTS_TEXTURE6 = 22,
    D3DTS_TEXTURE7 = 23,
    D3DTS_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum _D3DCUBEMAP_FACES {
    D3DCUBEMAP_FACE_POSITIVE_X = 0,
    D3DCUBEMAP_FACE_NEGATIVE_X = 1,
    D3DCUBEMAP_FACE_POSITIVE_Y = 2,
    D3DCUBEMAP_FACE_NEGATIVE_Y = 3,
    D3DCUBEMAP_FACE_POSITIVE_Z = 4,
    D3DCUBEMAP_FACE_NEGATIVE_Z = 5,
    D3DCUBEMAP_FACE_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
enum _D3DTEXTUREFILTERTYPE {
    D3DTEXF_NONE = 0,
    D3DTEXF_POINT = 1,
    D3DTEXF_LINEAR = 2,
    D3DTEXF_ANISOTROPIC = 3,
    D3DTEXF_PYRAMIDALQUAD = 6,
    D3DTEXF_GAUSSIANQUAD = 7,
    D3DTEXF_FORCE_DWORD = 2147483647
};
#endif
#ifndef COD2_SDK_TYPES
struct HWND__ {
    int unused;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3D9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DCubeTexture9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DDevice9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DQuery9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DSurface9 {
    long unsigned int min;
    long unsigned int max;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DSwapChain9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DTexture9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DVertexDeclaration9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DVolumeTexture9 {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DCOLORVALUE {
    float r;
    float g;
    float b;
    float a;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DLOCKED_BOX {
    INT RowPitch;
    INT SlicePitch;
    void *pBits;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DLOCKED_RECT {
    INT Pitch;
    void *pBits;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DMATERIAL9 {
    D3DCOLORVALUE Diffuse;
    D3DCOLORVALUE Ambient;
    D3DCOLORVALUE Specular;
    D3DCOLORVALUE Emissive;
    float Power;
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DVertexBuffer9;
#endif
#ifndef COD2_SDK_TYPES
struct _D3DPRESENT_PARAMETERS_ {
    UINT BackBufferWidth;
    UINT BackBufferHeight;
    D3DFORMAT BackBufferFormat;
    UINT BackBufferCount;
    D3DMULTISAMPLE_TYPE MultiSampleType;
    DWORD MultiSampleQuality;
    D3DSWAPEFFECT SwapEffect;
    HWND hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    D3DFORMAT AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT PresentationInterval;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DSURFACE_DESC {
    D3DFORMAT Format;
    D3DRESOURCETYPE Type;
    DWORD Usage;
    D3DPOOL Pool;
    D3DMULTISAMPLE_TYPE MultiSampleType;
    DWORD MultiSampleQuality;
    UINT Width;
    UINT Height;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DVECTOR {
    float x;
    float y;
    float z;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DLIGHT9 {
    D3DLIGHTTYPE Type;
    D3DCOLORVALUE Diffuse;
    D3DCOLORVALUE Specular;
    D3DCOLORVALUE Ambient;
    D3DVECTOR Position;
    D3DVECTOR Direction;
    float Range;
    float Falloff;
    float Attenuation0;
    float Attenuation1;
    float Attenuation2;
    float Theta;
    float Phi;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DVERTEXELEMENT9 {
    WORD Stream;
    WORD Offset;
    BYTE Type;
    BYTE Method;
    BYTE Usage;
    BYTE UsageIndex;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DVOLUME_DESC {
    D3DFORMAT Format;
    D3DRESOURCETYPE Type;
    DWORD Usage;
    D3DPOOL Pool;
    UINT Width;
    UINT Height;
    UINT Depth;
};
#endif
#ifndef COD2_SDK_TYPES
struct _GUID {
    long unsigned int Data1;
    short unsigned int Data2;
    short unsigned int Data3;
    unsigned char Data4[8];
};
#endif
#ifndef COD2_SDK_TYPES
struct IDirect3DBaseTexture9 {
    struct netProfileStream_t send;
    const D3DRECT recieve;
};
#endif
#ifndef COD2_SDK_TYPES
struct tagPOINT {
    LONG x;
    LONG y;
};
#endif
#ifndef COD2_SDK_TYPES
struct _D3DADAPTER_IDENTIFIER9 {
    char Driver[512];
    char Description[512];
    char DeviceName[32];
    struct LARGE_INTEGER DriverVersion;
    DWORD VendorId;
    DWORD DeviceId;
    DWORD SubSysId;
    DWORD Revision;
    GUID DeviceIdentifier;
    DWORD WHQLLevel;
};
#endif
#ifndef COD2_SDK_TYPES
struct ID3DXBuffer {
    int _placeholder;
};
#endif
#ifndef COD2_SDK_TYPES
struct ID3DXInclude {
    int _vptr$ID3DXInclude;
};
#endif

typedef struct GfxCmdApplyLatePostEffects GfxCmdApplyLatePostEffects;
typedef struct GfxCmdBeginView GfxCmdBeginView;
typedef struct GfxCmdBlendSavedScreen GfxCmdBlendSavedScreen;
typedef struct GfxCmdDrawFullScreenColoredQuad GfxCmdDrawFullScreenColoredQuad;
typedef struct GfxImageFilter GfxImageFilter;
typedef struct HDC__ HDC__;
typedef struct HMONITOR__ HMONITOR__;
#ifndef COD2_SDK_TYPES
typedef struct IUnknown IUnknown;
#endif
typedef enum _D3DTEXTUREADDRESS _D3DTEXTUREADDRESS;
#ifndef COD2_SDK_TYPES
typedef struct _D3DADAPTER_IDENTIFIER9 D3DADAPTER_IDENTIFIER9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DLIGHT9 D3DLIGHT9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DLOCKED_BOX D3DLOCKED_BOX;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DLOCKED_RECT D3DLOCKED_RECT;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DMATERIAL9 D3DMATERIAL9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DPRESENT_PARAMETERS_ D3DPRESENT_PARAMETERS;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DSURFACE_DESC D3DSURFACE_DESC;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DVERTEXELEMENT9 D3DVERTEXELEMENT9;
#endif
#ifndef COD2_SDK_TYPES
typedef struct _D3DVOLUME_DESC D3DVOLUME_DESC;
#endif
#ifndef COD2_SDK_TYPES
typedef struct tagPOINT POINT;
#endif
typedef long int (*Component)();
#ifndef COD2_SDK_TYPES
typedef _D3DCUBEMAP_FACES D3DCUBEMAP_FACES;
#endif
#ifndef COD2_SDK_TYPES
typedef HDC__ * HDC;
#endif
#ifndef COD2_SDK_TYPES
typedef HMONITOR__ * HMONITOR;
#endif
#ifndef COD2_SDK_TYPES
typedef long unsigned int ULONG;
#endif
#ifndef COD2_SDK_TYPES
typedef LONG HRESULT;
#endif
#ifndef COD2_SDK_TYPES
enum _D3DTEXTUREADDRESS {
    D3DTADDRESS_WRAP = 1,
    D3DTADDRESS_MIRROR = 2,
    D3DTADDRESS_CLAMP = 3,
    D3DTADDRESS_BORDER = 4,
    D3DTADDRESS_MIRRORONCE = 5,
    D3DTADDRESS_FORCE_DWORD = 2147483647
};
#endif
struct GfxCmdApplyLatePostEffects {
    GfxCmdHeader header;
    float blurRadius;
};
#ifndef COD2_SDK_TYPES
struct GfxCmdBlendSavedScreen {
    GfxCmdHeader header;
    int fadeMsec;
    const Material *material;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdDrawFullScreenColoredQuad {
    GfxCmdHeader header;
    const Material *material;
    float s0;
    float t0;
    float s1;
    float t1;
    GfxColor color;
};
#endif
struct GfxImageFilter {
    int passCount;
    GfxImageFilterPass passes[16];
    GfxImage *sourceImage;
    GfxRenderTargetId finalTarget;
    GfxRenderTargetId pingPongTargets[2];
};
#ifndef COD2_SDK_TYPES
struct GfxCmdBeginView {
    GfxCmdHeader header;
    struct GfxSceneDef sceneDef;
    const GfxViewParms *viewParms;
    struct GfxLodParms lodParms;
    int viewCount;
};
#endif
#ifndef COD2_SDK_TYPES
struct HDC__ {
    int unused;
};
#endif
#ifndef COD2_SDK_TYPES
struct HMONITOR__ {
    int unused;
};
#endif
#ifndef COD2_SDK_TYPES
struct IUnknown {
    int _vptr$IUnknown;
};
#endif
