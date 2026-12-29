#include "../qcommon/qcommon.h"

const vec4_t colorBlack    = { 0.0f, 0.0f, 0.0f, 1.0f };
const vec4_t colorRed      = { 1.0f, 0.0f, 0.0f, 1.0f };
const vec4_t colorGreen    = { 0.0f, 1.0f, 0.0f, 1.0f };
const vec4_t colorLtGreen  = { 0.0f, 0.7f, 0.0f, 1.0f };
const vec4_t colorBlue     = { 0.0f, 0.0f, 1.0f, 1.0f };
const vec4_t colorLtBlue   = { 0.0f, 0.0f, 0.75f, 1.0f };
const vec4_t colorYellow   = { 1.0f, 1.0f, 0.0f, 1.0f };
const vec4_t colorLtYellow = { 0.75f, 0.75f, 0.0f, 1.0f };
const vec4_t colorMdYellow = { 0.5f, 0.5f, 0.0f, 1.0f };
const vec4_t colorMagenta  = { 1.0f, 0.0f, 1.0f, 1.0f };
const vec4_t colorCyan     = { 0.0f, 1.0f, 1.0f, 1.0f };
const vec4_t colorLtCyan   = { 0.0f, 0.75f, 0.75f, 1.0f };
const vec4_t colorMdCyan   = { 0.0f, 0.5f, 0.5f, 1.0f };
const vec4_t colorDkCyan   = { 0.0f, 0.25f, 0.25f, 1.0f };
const vec4_t colorWhite    = { 1.0f, 1.0f, 1.0f, 1.0f };
const vec4_t colorLtGrey   = { 0.75f, 0.75f, 0.75f, 1.0f };
const vec4_t colorMdGrey   = { 0.5f, 0.5f, 0.5f, 1.0f };
const vec4_t colorDkGrey   = { 0.25f, 0.25f, 0.25f, 1.0f };
const vec4_t colorOrange   = { 1.0f, 0.7f, 0.0f, 1.0f };
const vec4_t colorLtOrange = { 0.75f, 0.525f, 0.0f, 1.0f };
void Com_AssembleFilepath( const char *folder, const char *name, const char *extension, char *path, int maxCharCount )
{
	int folderLen;
	int nameLen;
	int extensionLen;

#line 141
	assert( folder );
	assert( name );
	assert( extension );
	assert( path );
	assert( maxCharCount > 0 );
#line 67

	folderLen = strlen( folder );
	nameLen = strlen( name );
	extensionLen = strlen( extension );

	if ( folderLen + nameLen + extensionLen >= maxCharCount )
	{
		Com_Error( ERR_DROP, "filepath '%s%s%s' is longer than %i characters", folder, name, extension, maxCharCount - 1 );
	}

	memcpy( path, folder, folderLen );
	path += folderLen;
	memcpy( path, name, nameLen );
	path += nameLen;
	memcpy( path, extension, extensionLen + 1 );
}

#line 84















































































































#line 166
const char *Com_GetExtensionSubString( const char *filename )
{
	const char *substr;

	assert(filename);
	substr = NULL;
	while (*filename)
	{
		if (*filename == '.')
		{
			substr = filename;
		}
		else if (*filename == '/' || *filename == '\\')
		{
			substr = NULL;
		}
		++filename;
	}
	if (!substr)
	{
		substr = filename;
	}
	return substr;
}

void Com_StripExtension( const char *in, char *out )
{
	const char *extension;
	extension = Com_GetExtensionSubString(in);
	while (in != extension)
	{
		*out++ = *in++;
	}
	*out = 0;
}

#line 213
// two buffers so compares work without stomping on each other
char value1[2][BIG_INFO_VALUE];

// byte order handlers, bound once by Swap_Init
static short ( *_BigShort )( short l );
static short ( *_LittleShort )( short l );
static int ( *_BigLong )( int l );
static int ( *_LittleLong )( int l );
static int64_t ( *_LittleLong64 )( int64_t l );
static float ( *_LittleFloatRead )( int l );
static int ( *_LittleFloatWrite )( float l );


short LittleShort( short l )
{
	return _LittleShort( l );
}


int LittleLong( int l )
{
	return _LittleLong( l );
}


// retail 0x424fe0 jumps through the float-read pointer (Material_ByteSwap reads floats with it)
float LittleFloatRead_Util( int l )
{
	return _LittleFloatRead( l );
}


short ShortSwap( short l )
{
	byte b1, b2;

	b1 = l & 255;
	b2 = ( l >> 8 ) & 255;

	return ( b1 << 8 ) + b2;
}


short ShortNoSwap( short l )
{
	return l;
}


int LongSwap( int l )
{
	byte b1, b2, b3, b4;

	b1 = l & 255;
	b2 = ( l >> 8 ) & 255;
	b3 = ( l >> 16 ) & 255;
	b4 = ( l >> 24 ) & 255;

	return ( (int)b1 << 24 ) + ( (int)b2 << 16 ) + ( (int)b3 << 8 ) + b4;
}


int LongNoSwap( int l )
{
	return l;
}

// same bytes as LongNoSwap; kept next to it so the folded copy sits at retail 0x425050 whichever name the linker keeps
int FloatWriteNoSwap( float f )
{
	return *(int *)&f;
}


int64_t Long64Swap( int64_t l )
{
	byte b1, b2, b3, b4, b5, b6, b7, b8;

	b1 = l;
	b2 = (uint64_t)l >> 8;
	b3 = (uint64_t)l >> 16;
	b4 = (uint64_t)l >> 24;
	b5 = (uint64_t)l >> 32;
	b6 = (uint64_t)l >> 40;
	b7 = (uint64_t)l >> 48;
	b8 = (uint64_t)l >> 56;

	return ( (uint64_t)b1 << 56 ) + ( (uint64_t)b2 << 48 ) + ( (uint64_t)b3 << 40 ) + ( (uint64_t)b4 << 32 )
	     + ( (uint64_t)b5 << 24 ) + ( (uint64_t)b6 << 16 ) + ( (uint64_t)b7 << 8 ) + b8;
}


int64_t Long64NoSwap( int64_t l )
{
	return l;
}


float FloatReadSwap( int n )
{
	union
	{
		int i;
		byte b[4];
	} dat1;
	union
	{
		float f;
		byte b[4];
	} dat2;

	dat1.i = n;
	dat2.b[0] = dat1.b[3];
	dat2.b[1] = dat1.b[2];
	dat2.b[2] = dat1.b[1];
	dat2.b[3] = dat1.b[0];
	return dat2.f;
}


float FloatReadNoSwap( int n )
{
	union
	{
		float f;
		int i;
	} u;

	u.i = n;
	return u.f;
}


int FloatWriteSwap( float f )
{
	union
	{
		float f;
		int i;
		byte b[4];
	} dat1, dat2;

	dat1.f = f;
	dat2.b[0] = dat1.b[3];
	dat2.b[1] = dat1.b[2];
	dat2.b[2] = dat1.b[1];
	dat2.b[3] = dat1.b[0];
	return dat2.i;
}




void Swap_InitBigEndian()
{
	_BigShort = ShortNoSwap;
	_LittleShort = ShortSwap;
	_BigLong = LongNoSwap;
	_LittleLong = LongSwap;
	_LittleLong64 = Long64Swap;
	_LittleFloatRead = FloatReadSwap;
	_LittleFloatWrite = FloatWriteSwap;
}


void Swap_Init()
{
	byte swaptest[2] = { 1, 0 };

	if ( *(short *)swaptest == 1 )
	{
		_BigShort = ShortSwap;
		_LittleShort = ShortNoSwap;
		_BigLong = LongSwap;
		_LittleLong = LongNoSwap;
		_LittleLong64 = Long64NoSwap;
		_LittleFloatRead = FloatReadNoSwap;
		_LittleFloatWrite = FloatWriteNoSwap;
	}
	else
	{
		Swap_InitBigEndian();
	}
}

bool I_islower( int c )
{
	return c >= 'a' && c <= 'z';
}





#line 478
int I_strnicmp( const char *s0, const char *s1, int n )
{
	int c0;
	int c1;

	do
	{
		c0 = *s0++;
		c1 = *s1++;

		if ( !n-- )
		{
			return 0; // strings are equal until end point
		}

		if ( c0 != c1 )
		{
			if ( I_islower( c0 ) )
			{
				c0 -= 'a' - 'A';
			}

			if ( I_islower( c1 ) )
			{
				c1 -= 'a' - 'A';
			}

			if ( c0 != c1 )
			{
				return c0 < c1 ? -1 : 1;
			}
		}
	}
	while ( c0 );

	return 0; // strings are equal
}


int I_strncmp( const char *s0, const char *s1, int n )
{
	int c0;
	int c1;

	do
	{
		c0 = *s0++;
		c1 = *s1++;

		if ( !n-- )
		{
			return 0; // strings are equal until end point
		}

		if ( c0 != c1 )
		{
			return c0 < c1 ? -1 : 1;
		}
	}
	while ( c0 );

	return 0; // strings are equal
}

































































#line 606
int I_stricmp( const char *s0, const char *s1 )
{
	assert( s0 );
	assert( s1 );

	return I_strnicmp( s0, s1, 0x7FFFFFFF );
}
#line 614
int I_strcmp( const char *s0, const char *s1 )
{
	assert( s0 );
	assert( s1 );
	return I_strncmp( s0, s1, 0x7FFFFFFF );
}

// '*' matches any run of characters, '?' any single character
int I_stricmpwild( const char *wild, const char *s )
{
	char c;
	int diff;

#line 628
	assert( wild );
	assert( s );
#line 631

	while ( 1 )
	{
		c = *wild++;
		if ( c == '*' )
		{
			if ( !*wild )
			{
				return 0;
			}
			if ( *s && !I_stricmpwild( wild - 1, s + 1 ) )
			{
				return 0;
			}
		}
		else
		{
			char cs = *s++;
			if ( c != cs && c != '?' )
			{
				diff = tolower( c ) - tolower( cs );
				if ( diff )
				{
					return ( diff < 0 ) ? -1 : 1;
				}
			}
			if ( !c )
			{
				return 0;
			}
		}
	}
}

#line 667
char *I_strlwr( char *s )
{
	char *iter;

	for ( iter = s; *iter; iter++ )
	{
		int c = *iter;
		if ( c >= 'A' && c <= 'Z' )
		{
			*iter += 'a' - 'A';
		}
	}

	return s;
}


int Com_sprintf( char *dest, size_t size, const char *format, ... )
{
	int result;
	va_list argptr;

	va_start( argptr, format );
	result = _vsnprintf( dest, size, format, argptr );
	va_end( argptr );

	dest[size - 1] = 0;

	return result;
}

// false when the string lives on the current stack or in this thread's va() buffer
static char va_string[32000]; static char va_temp_buffer[32000]; // va() buffers, file scope in retail (CanKeepStringPointer reads va_string)

qboolean CanKeepStringPointer( const char *string )
{
	int stackLocal;

	if ( string >= (const char *)&stackLocal && string < (const char *)&stackLocal + 0x2000 )
	{
		return qfalse;
	}
	if ( string >= va_string && string < &va_string[sizeof( va_string )] )
	{
		return qfalse;
	}
	return qtrue;
}

char *va( const char *format, ... )
{
	static int index = 0;

	va_list argptr;
	int len;
	char *buf;

	va_start( argptr, format );
	len = _vsnprintf( va_temp_buffer, sizeof( va_temp_buffer ), format, argptr );
	va_end( argptr );
	va_temp_buffer[sizeof( va_temp_buffer ) - 1] = 0;

	if ( len < 0 || len >= (int)sizeof( va_temp_buffer ) )
	{
		Com_Error( ERR_DROP, "Attempted to overrun string in call to va()\n" );
	}

	if ( index + len >= (int)sizeof( va_string ) - 1 )
	{
		index = 0;
	}

	buf = &va_string[index];
	memcpy( buf, va_temp_buffer, len + 1 );
	index += len + 1;
	return buf;
}

// not referenced here; type and name from the Mac debug info
struct TraceCheckCount { int global; int *edges; int *verts; unsigned short *partitions; };
struct TraceThreadInfo { TraceCheckCount checkcount; struct cbrush_t *box_brush; struct cmodel_t *box_model; };
TraceThreadInfo g_traceThreadInfo[1];
int marker_q_shared;
#line 1488



void OrientationPosToWorldPos( const orientation_t *orient, const float *pos, float *out )
{
	assert(pos != out);
	out[0] = orient->axis[0][0] * pos[0] + orient->axis[1][0] * pos[1] + orient->axis[2][0] * pos[2] + orient->origin[0];
	out[1] = orient->axis[0][1] * pos[0] + orient->axis[1][1] * pos[1] + orient->axis[2][1] * pos[2] + orient->origin[1];
	out[2] = orient->axis[0][2] * pos[0] + orient->axis[1][2] * pos[1] + orient->axis[2][2] * pos[2] + orient->origin[2];
}


void OrientationDirToWorldDir( const orientation_t *orient, const float *dir, float *out )
{
	assert(dir != out);
	out[0] = orient->axis[0][0] * dir[0] + orient->axis[1][0] * dir[1] + orient->axis[2][0] * dir[2];
	out[1] = orient->axis[0][1] * dir[0] + orient->axis[1][1] * dir[1] + orient->axis[2][1] * dir[2];
	out[2] = orient->axis[0][2] * dir[0] + orient->axis[1][2] * dir[1] + orient->axis[2][2] * dir[2];
}


#line 546
void I_strncpyz( char *dest, const char *src, int destsize )
{
	assert( src );
	assert( dest );
	assertMsg( (destsize >= 1), "(destsize) = %i", destsize );
	strncpy( dest, src, destsize - 1 );
	dest[destsize - 1] = 0;
}


// referenced elsewhere, retail has no copy here

void I_strncat( char *dest, int size, const char *src )
{
	int l1;

#line 695
	assertMsg( size != sizeof( char * ), "%s", "Chances are really high that you passed in a sizeof( pointer )" );
#line 706

	l1 = strlen( dest );
	if ( l1 >= size )
	{
		Com_Error( ERR_FATAL, "I_strncat: already overflowed" );
	}
	I_strncpyz( dest + l1, src, size - l1 );
}

