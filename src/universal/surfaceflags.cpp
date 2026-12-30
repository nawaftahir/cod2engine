#include "../qcommon/qcommon.h"
#include "surfaceflags.h"
#include "assertive.h"

infoParm_t infoParms[] =
{
	{ "bark", 0, SURF_BARK, 0, 0 },
	{ "brick", 0, SURF_BRICK, 0, 0 },
	{ "carpet", 0, SURF_CARPET, 0, 0 },
	{ "cloth", 0, SURF_CLOTH, 0, 0 },
	{ "concrete", 0, SURF_CONCRETE, 0, 0 },
	{ "dirt", 0, SURF_DIRT, 0, 0 },
	{ "flesh", 0, SURF_FLESH, 0, 0 },
	{ "foliage", 1, SURF_FOLIAGE, CONTENTS_FOILAGE, 0 },
	{ "glass", 1, SURF_GLASS, CONTENTS_GLASS, 0 },
	{ "grass", 0, SURF_GRASS, 0, 0 },
	{ "gravel", 0, SURF_GRAVEL, 0, 0 },
	{ "ice", 0, SURF_ICE, 0, 0 },
	{ "metal", 0, SURF_METAL, 0, 0 },
	{ "mud", 0, SURF_MUD, 0, 0 },
	{ "paper", 0, SURF_PAPER, 0, 0 },
	{ "plaster", 0, SURF_PLASTER, 0, 0 },
	{ "rock", 0, SURF_ROCK, 0, 0 },
	{ "sand", 0, SURF_SAND, 0, 0 },
	{ "snow", 0, SURF_SNOW, 0, 0 },
	{ "water", 1, SURF_WATER, CONTENTS_WATER, 0 },
	{ "wood", 0, SURF_WOOD, 0, 0 },
	{ "asphalt", 0, SURF_ASPHALT, 0, 0 },

	{ "opaqueglass", 0, SURF_OPAQUEGLASS, 0, 0 },

	{ "clipmissile", 1, 0, CONTENTS_MISSILECLIP, 0 },
	{ "ai_nosight", 1, 0, CONTENTS_AI_NOSIGHT, 0 },
	{ "clipshot", 1, 0, CONTENTS_CLIPSHOT, 0 },
	{ "playerclip", 1, 0, CONTENTS_PLAYERCLIP, 0 },
	{ "monsterclip", 1, 0, CONTENTS_MONSTERCLIP, 0 },
	{ "vehicleclip", 1, 0, CONTENTS_VEHICLECLIP, 0 },
	{ "itemclip", 1, 0, CONTENTS_ITEMCLIP, 0 },
	{ "nodrop", 1, 0, CONTENTS_NODROP, 0 },

	{ "nonsolid", 1, SURF_NONSOLID, 0, 0 },
#ifndef NDEBUG
	{ "trans", 0, 0, CONTENTS_TRANSLUCENT, 0 },
	{ "noncolliding", 1, 0, CONTENTS_NONCOLLIDING, 0 },
#endif
	{ "detail", 0, 0, CONTENTS_DETAIL, 0 },
	{ "structural", 0, 0, CONTENTS_STRUCTURAL, 0 },
	{ "portal", 1, SURF_PORTAL, 0, 0 },
	{ "canshootclip", 0, 0, CONTENTS_CANSHOTCLIP, 0 },
	{ "origin", 1, 0, 0, TOOL_ORIGIN },
	{ "sky", 0, SURF_SKY, CONTENTS_SKY, 0 },
	{ "alphashadow", 0, SURF_ALPHASHADOW, 0, 0 },
	{ "nocastshadow", 0, SURF_NOCASTSHADOW, 0, 0 },
	{ "slick", 0, SURF_SLICK, 0, 0 },
	{ "noimpact", 0, SURF_NOIMPACT, 0, 0 },
	{ "nomarks", 0, SURF_NOMARKS, 0, 0 },
	{ "ladder", 0, SURF_LADDER, 0, 0 },
	{ "nodamage", 0, SURF_NODAMAGE, 0, 0 },
	{ "mantleOn", 0, SURF_MANTLEON, CONTENTS_MANTLE, 0 },
	{ "mantleOver", 0, SURF_MANTLEOVER, CONTENTS_MANTLE, 0 },
	{ "nosteps", 0, SURF_NOSTEPS, 0, 0 },
	{ "nodraw", 0, SURF_NODRAW, 0, 0 },
	{ "pointlight", 0, SURF_POINTLIGHT, 0, 0 },
	{ "nolightmap", 0, SURF_NOLIGHTMAP, 0, 0 },
	{ "nodlight", 0, SURF_NODLIGHT, 0, 0 },
	{ NULL, 0, 0, 0, 0 },
};

int Com_SurfaceTypeFromName( const char *name )
{
	int i;

	if ( !stricmp( name, "default" ) )
	{
		return SURF_TYPE_NONE;
	}

	for ( i = 0; i < SURF_TYPECOUNT - 1; i++ )
	{
		if ( !stricmp( name, infoParms[i].name ) )
		{
			return (byte)( (int)( infoParms[i].surfaceFlags & 0x1f00000 ) >> SURF_START_BIT );
		}
	}

	return SURF_INVALID;
}

const char *Com_SurfaceTypeToName( int iTypeIndex )
{
	if ( iTypeIndex > SURF_TYPE_NONE && iTypeIndex < SURF_TYPECOUNT )
	{
#line 129
		assert( SURF_TYPEINDEX( infoParms[iTypeIndex - 1].surfaceFlags ) == iTypeIndex );
		return infoParms[iTypeIndex - 1].name;
	}

	return "default";
}

#if defined(GFX_DLL) || !defined(NDEBUG)
int marker_surfaceflags;
#endif
