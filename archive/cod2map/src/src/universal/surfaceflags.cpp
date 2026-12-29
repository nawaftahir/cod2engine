#include "../qcommon/qcommon.h"

infoParm_t infoParms[] =
{
  { "bark", 0, 0x00100000, 0x0, 0 },
  { "brick", 0, 0x00200000, 0x0, 0 },
  { "carpet", 0, 0x00300000, 0x0, 0 },
  { "cloth", 0, 0x00400000, 0x0, 0 },
  { "concrete", 0, 0x00500000, 0x0, 0 },
  { "dirt", 0, 0x00600000, 0x0, 0 },
  { "flesh", 0, 0x00700000, 0x0, 0 },
  { "foliage", 1, 0x00800000, 0x2, 0 },
  { "glass", 1, 0x00900000, 0x10, 0 },
  { "grass", 0, 0x00a00000, 0x0, 0 },
  { "gravel", 0, 0x00b00000, 0x0, 0 },
  { "ice", 0, 0x00c00000, 0x0, 0 },
  { "metal", 0, 0x00d00000, 0x0, 0 },
  { "mud", 0, 0x00e00000, 0x0, 0 },
  { "paper", 0, 0x00f00000, 0x0, 0 },
  { "plaster", 0, 0x01000000, 0x0, 0 },
  { "rock", 0, 0x01100000, 0x0, 0 },
  { "sand", 0, 0x01200000, 0x0, 0 },
  { "snow", 0, 0x01300000, 0x0, 0 },
  { "water", 1, 0x01400000, 0x20, 0 },
  { "wood", 0, 0x01500000, 0x0, 0 },
  { "asphalt", 0, 0x01600000, 0x0, 0 },
  { "opaqueglass", 0, 0x00900000, 0x0, 0 },
  { "clipmissile", 1, 0x00000000, 0x80, 0 },
  { "ai_nosight", 1, 0x00000000, 0x1000, 0 },
  { "clipshot", 1, 0x00000000, 0x2000, 0 },
  { "playerclip", 1, 0x00000000, 0x10000, 0 },
  { "monsterclip", 1, 0x00000000, 0x20000, 0 },
  { "vehicleclip", 1, 0x00000000, 0x200, 0 },
  { "itemclip", 1, 0x00000000, 0x400, 0 },
  { "nodrop", 1, 0x00000000, 0x80000000, 0 },
  { "nonsolid", 1, 0x00004000, 0x0, 0 },
  { "trans", 0, 0x00000000, 0x20000000, 0 },
  { "noncolliding", 1, 0x00000000, 0x4, 0 },
  { "detail", 0, 0x00000000, 0x8000000, 0 },
  { "structural", 0, 0x00000000, 0x10000000, 0 },
  { "portal", 1, 0x80000000, 0x0, 0 },
  { "canshootclip", 0, 0x00000000, 0x40, 0 },
  { "origin", 1, 0x00000000, 0x0, 4 },
  { "sky", 0, 0x00000004, 0x800, 0 },
  { "alphashadow", 0, 0x00010000, 0x0, 0 },
  { "nocastshadow", 0, 0x00040000, 0x0, 0 },
  { "slick", 0, 0x00000002, 0x0, 0 },
  { "noimpact", 0, 0x00000010, 0x0, 0 },
  { "nomarks", 0, 0x00000020, 0x0, 0 },
  { "ladder", 0, 0x00000008, 0x0, 0 },
  { "nodamage", 0, 0x00000001, 0x0, 0 },
  { "mantleOn", 0, 0x02000000, 0x1000000, 0 },
  { "mantleOver", 0, 0x04000000, 0x1000000, 0 },
  { "nosteps", 0, 0x00002000, 0x0, 0 },
  { "nodraw", 0, 0x00000080, 0x0, 0 },
  { "pointlight", 0, 0x00000800, 0x0, 0 },
  { "nolightmap", 0, 0x00000400, 0x0, 0 },
  { "nodlight", 0, 0x00020000, 0x0, 0 },
  { NULL, 0, 0, 0, 0 },
};

#define SURF_TYPEINDEX(x) (((int)(x) >> 20) & 0x1f)

int Com_SurfaceTypeFromName(const char *name)
{
  int i;

  if ( !stricmp(name, "default") )
    return 0;
  for ( i = 0; i < 22; i++ )
  {
    if ( !stricmp(name, infoParms[i].name) )
      return SURF_TYPEINDEX(infoParms[i].surfaceFlags);
  }
  return -1;
}

const char *Com_SurfaceTypeToName(int iTypeIndex)
{
  if ( iTypeIndex <= 0 || iTypeIndex >= 23 )
    return "default";
#line 129
  assert(SURF_TYPEINDEX( infoParms[iTypeIndex - 1].surfaceFlags ) == iTypeIndex);
  return infoParms[iTypeIndex - 1].name;
}

int marker_surfaceflags;
