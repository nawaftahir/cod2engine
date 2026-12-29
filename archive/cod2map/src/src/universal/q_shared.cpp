/*
q_shared.c — Shared quake utilities

Reconstructed from cod2map.exe by Rose.
Functions follow retail address order; #line N before an assert sets its retail line.
*/

#include "cod2map.h"

extern "C" {



/* retail assert shape: own "ignore" flag per assert, switch on the handler result */
#define AssertSw(cond) \
    if ( 1 ) { static char s_disable; if (!(cond) && !s_disable) { \
        switch (MyAssertHandler(#cond, __FILE__, __LINE__, 0, 1)) { \
        case 0: DebugBreak(); break; \
        case 2: s_disable = 1; break; \
        } \
    } } else (void)0

/* same, with a "%s\n\t(arg) = %i" message */
#define AssertSwMsg(cond, fmt, a1) \
    if ( 1 ) { static char s_disable; if (!(cond) && !s_disable) { \
        switch (MyAssertHandler(va("%s\n\t" fmt, "(" #cond ")", a1), __FILE__, __LINE__, 0, 1)) { \
        case 0: DebugBreak(); break; \
        case 2: s_disable = 1; break; \
        } \
    } } else (void)0

#define AssertSwMsgText(cond, text, fmt, a1) \
    if ( 1 ) { static char s_disable; if (!(cond) && !s_disable) { \
        switch (MyAssertHandler(va("%s\n\t" fmt, text, a1), __FILE__, __LINE__, 0, 1)) { \
        case 0: DebugBreak(); break; \
        case 2: s_disable = 1; break; \
        } \
    } } else (void)0

/* unconditional assert (unless asserts are off) */
#define AssertFailSw(type, msg) \
    if ( 1 ) { static char s_disable; if (!g_assertsDisabled && !s_disable) { \
        switch (MyAssertHandler(msg, __FILE__, __LINE__, type, 1)) { \
        case 0: DebugBreak(); break; \
        case 2: s_disable = 1; break; \
        } \
    } } else (void)0


int ColorIndex(unsigned char c)
{
  unsigned char index = (unsigned char)(c - '0');

  if ( index < 10 )
    return index;
  return 7;
}

const char *Com_SkipPath(const char *pathname)
{
  const char *last;

  last = pathname;
  while ( *pathname )
  {
    if ( *pathname == '/' )
      last = pathname + 1;
    pathname++;
  }
  return last;
}

/* Com_GetExtensionSubString in the Mac debug info */
char *COM_GetExtension(char *filename)
{
  char *substr;

#line 170
  AssertSw(filename);
  substr = NULL;
  while ( *filename )
  {
    if ( *filename == '.' )
      substr = filename;
    else if ( *filename == '/' || *filename == '\\' )
      substr = NULL;
    ++filename;
  }
  if ( !substr )
    substr = filename;
  return substr;
}

void Com_StripExtension(const char *in, char *out)
{
  const char *extension;

  extension = COM_GetExtension((char *)in);
  while ( in != extension )
    *out++ = *in++;
  *out = 0;
}

void Com_StripFilename(const char *in, char *out)
{
  const char *filename;
  int len;

  filename = Com_SkipPath(in);
  len = filename - in;
  memcpy(out, in, len);
  out[len] = 0;
}

/* byte order handlers, bound once by Swap_Init */
static unsigned short (*_BigShort)(unsigned short);
static short (*_LittleShort)(short);
static int (*_BigLong)(int);
static int (*_LittleLong)(int);
static __int64 (*_LittleLong64)(__int64);
static float (*_LittleFloatRead)(int);
static int (*_LittleFloatWrite)(float);

unsigned short BigShort(unsigned short l)
{
  return _BigShort(l);
}

int BigLong(int l)
{
  return _BigLong(l);
}

__int64 LittleLong64(__int64 l)
{
  return _LittleLong64(l);
}

short LittleShort(short l)
{
  return _LittleShort(l);
}

int LittleLong(int l)
{
  return _LittleLong(l);
}

float LittleFloatRead_Util(int l)
{
  return _LittleFloatRead(l);
}

int LittleFloatWrite_Util(float l)
{
  return _LittleFloatWrite(l);
}

// a second set with the same bodies; the first two names are unknown
short UNNAMED_00459e70(short l)
{
  return _LittleShort(l);
}

int UNNAMED_00459e80(int l)
{
  return _LittleLong(l);
}

float LittleFloatRead(int l)
{
  return _LittleFloatRead(l);
}

int LittleFloatWrite(float l)
{
  return _LittleFloatWrite(l);
}

int ShortSwap(short l)
{
  byte b1, b2;

  b1 = l & 255;
  b2 = (l >> 8) & 255;
  return (b1 << 8) + b2;
}

short ShortNoSwap(short l)
{
  return l;
}

int LongSwap(int l)
{
  byte b1, b2, b3, b4;

  b1 = l & 255;
  b2 = (l >> 8) & 255;
  b3 = (l >> 16) & 255;
  b4 = (l >> 24) & 255;
  return ((int)b1 << 24) + ((int)b2 << 16) + ((int)b3 << 8) + b4;
}

int LongNoSwap(int l)
{
  return l;
}

unsigned long long Long64Swap(long long l)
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

long long Long64NoSwap(long long l)
{
  return l;
}

float FloatReadSwap(int n)
{
  union { int i; byte b[4]; } dat1;
  union { float f; byte b[4]; } dat2;

  dat1.i = n;
  dat2.b[0] = dat1.b[3];
  dat2.b[1] = dat1.b[2];
  dat2.b[2] = dat1.b[1];
  dat2.b[3] = dat1.b[0];
  return dat2.f;
}

int FloatWriteSwap(float f)
{
  union { float f; int i; byte b[4]; } dat1, dat2;

  dat1.f = f;
  dat2.b[0] = dat1.b[3];
  dat2.b[1] = dat1.b[2];
  dat2.b[2] = dat1.b[1];
  dat2.b[3] = dat1.b[0];
  return dat2.i;
}

float FloatReadNoSwap(int n);
int FloatWriteNoSwap(float f);

void Swap_InitBigEndian(void)
{
  _BigShort = (unsigned short (*)(unsigned short))ShortNoSwap;
  _LittleShort = (short (*)(short))ShortSwap;
  _BigLong = LongNoSwap;
  _LittleLong = LongSwap;
  _LittleLong64 = (__int64 (*)(__int64))Long64Swap;
  _LittleFloatRead = FloatReadSwap;
  _LittleFloatWrite = FloatWriteSwap;
}

int Q_isprint(int c)
{
  if ( c >= 0x20 && c <= 0x7E )
    return 1;
  return 0;
}

int I_islower(int c)
{
	return c >= 'a' && c <= 'z';
}

int Q_isupper(int c)
{
	return c >= 'A' && c <= 'Z';
}

int Q_isalpha(int c)
{
	return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' );
}

int Q_isdigit(int c)
{
  if ( c >= '0' && c <= '9' )
    return 1;
  return 0;
}

int Q_isalnum(int c)
{
  if ( Q_isalpha(c) || Q_isdigit(c) )
    return 1;
  return 0;
}

int Q_isforfilename(int c)
{
  if ( (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' )
    return 1;
  return 0;
}

int I_strnicmp(const char *s0, const char *s1, int n)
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

int I_strncmp(const char *s0, const char *s1, int n)
{
  int c0;
  int c1;

  do
  {
    c0 = *s0++;
    c1 = *s1++;
    if ( !n-- )
      return 0;
    if ( c0 != c1 )
      return c0 < c1 ? -1 : 1;
  }
  while ( c0 );
  return 0;
}

#line 606
int I_stricmp(const char *s0, const char *s1)
{
	assert( s0 );
	assert( s1 );

	return I_strnicmp( s0, s1, 0x7FFFFFFF );
}

#line 614
int I_strcmp(const char *s0, const char *s1)
{
	assert( s0 );
	assert( s1 );
	return I_strncmp( s0, s1, 0x7FFFFFFF );
}

int I_stricmpwild(const char *wild, const char *s)
{
  char c;
  char cs;
  int diff;

#line 628
  AssertSw(wild);
  AssertSw(s);
  while ( 1 )
  {
    c = *wild++;
    if ( c == '*' )
    {
      if ( !*wild )
        return 0;
      if ( *s && !I_stricmpwild(wild - 1, s + 1) )
        return 0;
    }
    else
    {
      cs = *s++;
      if ( c != cs && c != '?' )
      {
        diff = tolower(c) - tolower(cs);
        if ( diff )
          return diff < 0 ? -1 : 1;
      }
      if ( !c )
        return 0;
    }
  }
}

char *I_strlwr(char *s)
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

char *I_strupr(char *s)
{
  char *iter;

  for ( iter = s; *iter; iter++ )
  {
    if ( I_islower(*iter) )
      *iter -= 'a' - 'A';
  }
  return s;
}

int I_DrawStrlen(const char *str)
{
  const char *s;
  int count;

  s = str;
  count = 0;
  while ( *s )
  {
    if ( s && *s == '^' && s[1] && s[1] != '^' && s[1] >= '0' && s[1] <= '9' )
    {
      s += 2;
    }
    else
    {
      count++;
      s++;
    }
  }
  return count;
}

int Com_sprintf(char *dest, size_t size, const char *format, ...)
{
  int result;
  va_list argptr;

  va_start(argptr, format);
  result = _vsnprintf(dest, size, format, argptr);
  va_end(argptr);
  dest[size - 1] = 0;
  return result;
}

static char va_string[32000];      // 0x14bc5b88
static char va_temp_buffer[32000]; // 0x14bcd898

int CanKeepStringPointer(uintptr_t string)
{
  int stackLocal;

  if ( string >= (uintptr_t)&stackLocal && string < (uintptr_t)&stackLocal + 0x2000 )
    return 0;
  if ( string >= (uintptr_t)va_string && string < (uintptr_t)&va_string[sizeof(va_string)] )
    return 0;
  return 1;
}

char *va(const char *format, ...)
{
  static int index = 0;
  va_list argptr;
  int len;
  char *buf;

  va_start(argptr, format);
  len = _vsnprintf(va_temp_buffer, sizeof(va_temp_buffer), format, argptr);
  va_end(argptr);
  va_temp_buffer[sizeof(va_temp_buffer) - 1] = 0;
  if ( len < 0 || len >= (int)sizeof(va_temp_buffer) )
    Com_Error(1, "Attempted to overrun string in call to va()\n");
  if ( index + len >= (int)sizeof(va_string) - 1 )
    index = 0;
  buf = &va_string[index];
  memcpy(buf, va_temp_buffer, len + 1);
  index += len + 1;
  return buf;
}

void Com_WideToNarrow(const char *in, char *out, int len)
{
  int i;

  for ( i = 0; i < len; i++ )
    out[i] = in[2 * i + 1];
  out[len - 1] = 0;
}

#define MAX_INFO_STRING 1024
#define MAX_INFO_KEY    1024
#define MAX_INFO_VALUE  1024
#define BIG_INFO_KEY    8192
#define BIG_INFO_VALUE  8192

static char value1[2][BIG_INFO_VALUE];

char *Info_ValueForKey(const char *s, const char *key)
{
  char pkey[BIG_INFO_KEY];
  static int valueindex;
  char *dst;
  char *o;

  if ( !s || !key )
    return "";
  if ( strlen(s) >= BIG_INFO_STRING )
    Com_Error(1, "Info_ValueForKey: oversize infostring");
  valueindex ^= 1;
  if ( *s == '\\' )
    s++;
nextPair:
  o = pkey;
  while ( *s != '\\' )
  {
    if ( !*s )
      return "";
    *o++ = *s++;
  }
  *o = 0;
  s++;
  dst = value1[valueindex];
  o = dst;
  while ( *s != '\\' && *s )
    *o++ = *s++;
  *o = 0;
  if ( !I_stricmp(key, pkey) )
    return dst;
  if ( !*s )
    return "";
  s++;
  goto nextPair;
}

float GetLeanFraction(const float fFrac)
{
  return fFrac;
}

void Info_NextPair(const char **head, char *key, char *value)
{
  char *o;
  const char *s;

  s = *head;
  if ( *s == '\\' )
    s++;
  key[0] = 0;
  value[0] = 0;
  o = key;
  while ( *s != '\\' )
  {
    if ( !*s )
    {
      *o = 0;
      *head = s;
      return;
    }
    *o++ = *s++;
  }
  *o = 0;
  s++;
  o = value;
  while ( *s != '\\' && *s )
    *o++ = *s++;
  *o = 0;
  *head = s;
}

void Info_RemoveKey(const char *s, const char *key)
{
  const char *start;
  char pkey[MAX_INFO_KEY];
  char value[MAX_INFO_VALUE];
  char *o;

  if ( strlen(s) >= MAX_INFO_STRING )
    Com_Error(1, "Info_RemoveKey: oversize infostring");
  if ( strchr(key, '\\') )
    return;
  while ( 1 )
  {
    start = s;
    if ( *s == '\\' )
      s++;
    o = pkey;
    while ( *s != '\\' )
    {
      if ( !*s )
        return;
      *o++ = *s++;
    }
    *o = 0;
    s++;
    o = value;
    while ( *s != '\\' && *s )
    {
      if ( !*s )
        return;
      *o++ = *s++;
    }
    *o = 0;
    if ( !strcmp(key, pkey) )
    {
      strcpy((char *)start, s);
      return;
    }
    if ( !*s )
      return;
  }
}

void Info_RemoveKey_Big(const char *s, const char *key)
{
  const char *start;
  char pkey[BIG_INFO_KEY];
  char value[BIG_INFO_VALUE];
  char *o;

  if ( strlen(s) >= BIG_INFO_STRING )
    Com_Error(1, "Info_RemoveKey_Big: oversize infostring");
  if ( strchr(key, '\\') )
    return;
  while ( 1 )
  {
    start = s;
    if ( *s == '\\' )
      s++;
    o = pkey;
    while ( *s != '\\' )
    {
      if ( !*s )
        return;
      *o++ = *s++;
    }
    *o = 0;
    s++;
    o = value;
    while ( *s != '\\' && *s )
    {
      if ( !*s )
        return;
      *o++ = *s++;
    }
    *o = 0;
    if ( !strcmp(key, pkey) )
    {
      strcpy((char *)start, s);
      return;
    }
    if ( !*s )
      return;
  }
}

int Info_Validate(const char *s)
{
	if ( strchr( s, '\"' ) )
	{
		return qfalse;
	}

	if ( strchr( s, ';' ) )
	{
		return qfalse;
	}

	return qtrue;
}

#line 1196
void Info_SetValueForKey(char *s, const char *key, const char *value)
{
  char newi[MAX_INFO_STRING];
  char cleanValue[MAX_INFO_STRING];
  int i;
  int j;
  int len;
  char c;

#line 1196
  AssertSw(value);
  if ( strlen(s) >= MAX_INFO_STRING )
  {
    Com_Printf("Info_SetValueForKey: oversize infostring");
    return;
  }
  j = 0;
  for ( i = 0; i < MAX_INFO_STRING - 1; i++ )
  {
    c = value[i];
    if ( !c )
      break;
    if ( c != '\\' && c != ';' && c != '"' )
    {
#line 1212
      AssertSw(j < MAX_INFO_STRING);
      cleanValue[j] = c;
      j++;
    }
  }
#line 1217
  AssertSw(j < MAX_INFO_STRING);
  cleanValue[j] = 0;
  if ( strchr(key, '\\') )
  {
    Com_Printf("Can't use keys with a \\\nkey: '%s'\nvalue: '%s'", key, value);
    return;
  }
  if ( strchr(key, ';') )
  {
    Com_Printf("Can't use keys with a semicolon\nkey: '%s'\nvalue: '%s'", key, value);
    return;
  }
  if ( strchr(key, '"') )
  {
    Com_Printf("Can't use keys with a \"\nkey: '%s'\nvalue: '%s'", key, value);
    return;
  }
  Info_RemoveKey(s, key);
  if ( !cleanValue[0] )
    return;
  len = Com_sprintf(newi, sizeof(newi), "\\%s\\%s", key, cleanValue);
  if ( len <= 0 )
  {
    Com_Printf("Info buffer length exceeded, not including key/value pair in response\n");
    return;
  }
  if ( strlen(newi) + strlen(s) > MAX_INFO_STRING )
  {
    Com_Printf("Info string length exceeded\nkey: '%s'\nvalue: '%s'\nInfo string:\n%s\n", key, value, s);
    return;
  }
  strcat(s, newi);
}

void Info_SetValueForKey_Big(char *s, const char *key, const char *value)
{
  char newi[BIG_INFO_STRING];
  char cleanValue[BIG_INFO_STRING];
  int i;
  int j;
  int len;
  char c;

#line 1276
  AssertSw(value);
  if ( strlen(s) >= BIG_INFO_STRING )
  {
    Com_Printf("Info_SetValueForKey: oversize infostring");
    return;
  }
  j = 0;
  for ( i = 0; i < BIG_INFO_STRING - 1; i++ )
  {
    c = value[i];
    if ( !c )
      break;
    if ( c != '\\' && c != ';' && c != '"' )
    {
#line 1292
      AssertSw(j < BIG_INFO_STRING);
      cleanValue[j] = c;
      j++;
    }
  }
#line 1297
  AssertSw(j < BIG_INFO_STRING);
  cleanValue[j] = 0;
  if ( strchr(key, '\\') )
  {
    Com_Printf("Can't use keys with a \\\nkey: '%s'\nvalue: '%s'", key, value);
    return;
  }
  if ( strchr(key, ';') )
  {
    Com_Printf("Can't use keys with a semicolon\nkey: '%s'\nvalue: '%s'", key, value);
    return;
  }
  if ( strchr(key, '"') )
  {
    Com_Printf("Can't use keys with a \"\nkey: '%s'\nvalue: '%s'", key, value);
    return;
  }
  Info_RemoveKey_Big(s, key);
  if ( !cleanValue[0] )
    return;
  len = Com_sprintf(newi, sizeof(newi), "\\%s\\%s", key, cleanValue);
  if ( len <= 0 )
  {
    Com_Printf("Info buffer length exceeded, not including key/value pair in response\n");
    return;
  }
  if ( strlen(newi) + strlen(s) > MAX_INFO_STRING )
  {
    Com_Printf("Info string length exceeded\nkey: '%s'\nvalue: '%s'\nInfo string:\n%s\n", key, value, s);
    return;
  }
  strcat(s, newi);
}

// not referenced here; type and name from the Mac debug info
struct TraceCheckCount { int global; int *edges; int *verts; unsigned short *partitions; };
struct TraceThreadInfo { TraceCheckCount checkcount; struct cbrush_t *box_brush; struct cmodel_t *box_model; };
TraceThreadInfo g_traceThreadInfo[1];
int marker_q_shared;


/* names from the Mac debug info */
void OrientationPosToWorldPos(const orientation_t *orient, const float *pos, float *out)
{
#line 1493
  AssertSw(pos != out);
  out[0] = orient->axis[0][0] * pos[0] + orient->axis[1][0] * pos[1] + orient->axis[2][0] * pos[2] + orient->origin[0];
  out[1] = orient->axis[0][1] * pos[0] + orient->axis[1][1] * pos[1] + orient->axis[2][1] * pos[2] + orient->origin[1];
  out[2] = orient->axis[0][2] * pos[0] + orient->axis[1][2] * pos[1] + orient->axis[2][2] * pos[2] + orient->origin[2];
}

void OrientationDirToWorldDir(const orientation_t *orient, const float *dir, float *out)
{
#line 1502
  AssertSw(dir != out);
  out[0] = orient->axis[0][0] * dir[0] + orient->axis[1][0] * dir[1] + orient->axis[2][0] * dir[2];
  out[1] = orient->axis[0][1] * dir[0] + orient->axis[1][1] * dir[1] + orient->axis[2][1] * dir[2];
  out[2] = orient->axis[0][2] * dir[0] + orient->axis[1][2] * dir[1] + orient->axis[2][2] * dir[2];
}

void OrientationPlaneToWorldPlane(const orientation_t *orient, const float *plane, float *out)
{
#line 1511
  AssertSw(plane != out);
  OrientationDirToWorldDir(orient, plane, out);
  out[3] = orient->origin[0] * out[0] + orient->origin[1] * out[1] + orient->origin[2] * out[2] + plane[3];
}

void OrientationPosFromWorldPos(const orientation_t *orient, const float *pos, float *out)
{
  float d[3];

#line 1522
  AssertSw(pos != out);
  d[0] = pos[0] - orient->origin[0];
  d[1] = pos[1] - orient->origin[1];
  d[2] = pos[2] - orient->origin[2];
  out[0] = d[0] * orient->axis[0][0] + d[1] * orient->axis[0][1] + d[2] * orient->axis[0][2];
  out[1] = d[0] * orient->axis[1][0] + d[1] * orient->axis[1][1] + d[2] * orient->axis[1][2];
  out[2] = d[0] * orient->axis[2][0] + d[1] * orient->axis[2][1] + d[2] * orient->axis[2][2];
}

void OrientationDirFromWorldDir(const orientation_t *orient, const float *dir, float *out)
{
#line 1536
  AssertSw(dir != out);
  out[0] = dir[0] * orient->axis[0][0] + dir[1] * orient->axis[0][1] + dir[2] * orient->axis[0][2];
  out[1] = dir[0] * orient->axis[1][0] + dir[1] * orient->axis[1][1] + dir[2] * orient->axis[1][2];
  out[2] = dir[0] * orient->axis[2][0] + dir[1] * orient->axis[2][1] + dir[2] * orient->axis[2][2];
}

/* OrientationConcatenate in the Mac debug info; map.c calls it TransformPoint */
void TransformPoint(const orientation_t *orFirst, const orientation_t *orSecond, orientation_t *out)
{
#line 1545
  AssertSw(out != orFirst);
  AssertSw(out != orSecond);
  OrientationDirToWorldDir(orSecond, orFirst->axis[0], out->axis[0]);
  OrientationDirToWorldDir(orSecond, orFirst->axis[1], out->axis[1]);
  OrientationDirToWorldDir(orSecond, orFirst->axis[2], out->axis[2]);
  OrientationPosToWorldPos(orSecond, orFirst->origin, out->origin);
}

void OrientationPlaneFromWorldPlane(const orientation_t *orient, const float *plane, float *out)
{
#line 1557
  AssertSw(plane != out);
  OrientationDirFromWorldDir(orient, plane, out);
  out[3] = plane[3] - (orient->origin[0] * plane[0] + orient->origin[1] * plane[1] + orient->origin[2] * plane[2]);
}


void ScaledOrientationPosToWorldPos(const orientation_t *orient, float scale, const float *pos, float *out)
{
#line 1565
  AssertSw(pos != out);
  out[0] = orient->origin[0] + (pos[0] * orient->axis[0][0] + pos[1] * orient->axis[1][0] + pos[2] * orient->axis[2][0]) * scale;
  out[1] = orient->origin[1] + (pos[0] * orient->axis[0][1] + pos[1] * orient->axis[1][1] + pos[2] * orient->axis[2][1]) * scale;
  out[2] = orient->origin[2] + (pos[0] * orient->axis[0][2] + pos[1] * orient->axis[1][2] + pos[2] * orient->axis[2][2]) * scale;
}


void ScaledOrientationPlaneToWorldPlane(const orientation_t *orient, float scale, const float *plane, float *out)
{
#line 1574
  AssertSw(plane != out);
  OrientationDirToWorldDir(orient, plane, out);
  out[3] = orient->origin[0] * out[0] + orient->origin[1] * out[1] + orient->origin[2] * out[2] + scale * plane[3];
}

void ScaledOrientationPosFromWorldPos(const orientation_t *orient, float scale, const float *pos, float *out)
{
  float d[3];

#line 1586
  AssertSw(pos != out);
  AssertSw(scale);
  d[0] = pos[0] - orient->origin[0];
  d[1] = pos[1] - orient->origin[1];
  d[2] = pos[2] - orient->origin[2];
  scale = 1.0f / scale;
  out[0] = (d[0] * orient->axis[0][0] + d[1] * orient->axis[0][1] + d[2] * orient->axis[0][2]) * scale;
  out[1] = (d[0] * orient->axis[1][0] + d[1] * orient->axis[1][1] + d[2] * orient->axis[1][2]) * scale;
  out[2] = (d[0] * orient->axis[2][0] + d[1] * orient->axis[2][1] + d[2] * orient->axis[2][2]) * scale;
}

void ScaledOrientationPlaneFromWorldPlane(const orientation_t *orient, float scale, const float *plane, float *out)
{
#line 1602
  AssertSw(plane != out);
  OrientationDirFromWorldDir(orient, plane, out);
  out[3] = (plane[3] - (orient->origin[0] * plane[0] + orient->origin[1] * plane[1] + orient->origin[2] * plane[2])) / scale;
}

void Com_AssembleFilepath(const char *folder, const char *name, const char *extension, char *path, int maxCharCount)
{
  int folderLen;
  int nameLen;
  int extensionLen;

#line 141
  AssertSw(folder);
  AssertSw(name);
  AssertSw(extension);
  AssertSw(path);
  AssertSw(maxCharCount > 0);
  folderLen = strlen(folder);
  nameLen = strlen(name);
  extensionLen = strlen(extension);
  if ( folderLen + nameLen + extensionLen >= maxCharCount )
    Com_Error(1, "filepath '%s%s%s' is longer than %i characters", folder, name, extension, maxCharCount - 1);
  memcpy(path, folder, folderLen);
  path += folderLen;
  memcpy(path, name, nameLen);
  path += nameLen;
  memcpy(path, extension, extensionLen + 1);
}

float FloatReadNoSwap(int n)
{
  union { float f; int i; } u;

  u.i = n;
  return u.f;
}

int FloatWriteNoSwap(float f)
{
  return *(int *)&f;
}

void Swap_InitLittleEndian(void)
{
  _BigShort = (unsigned short (*)(unsigned short))ShortSwap;
  _LittleShort = ShortNoSwap;
  _BigLong = LongSwap;
  _LittleLong = LongNoSwap;
  _LittleLong64 = (__int64 (*)(__int64))Long64NoSwap;
  _LittleFloatRead = FloatReadNoSwap;
  _LittleFloatWrite = FloatWriteNoSwap;
}

void Swap_Init(void)
{
  byte swaptest[2] = { 1, 0 };

  if ( *(short *)swaptest == 1 )
    Swap_InitLittleEndian();
  else
    Swap_InitBigEndian();
}

void I_strncpyz(char *dest, const char *src, int destsize)
{
#line 548
  AssertSw(src);
  AssertSw(dest);
  AssertSwMsg(destsize >= 1, "(destsize) = %i", destsize);
  strncpy(dest, src, destsize - 1);
  dest[destsize - 1] = 0;
}

void I_strncat(char *dest, int size, const char *src)
{
  int l1;

#line 695
  AssertSwMsgText(size != sizeof(char *), "size != sizeof( char * )", "%s", "Chances are really high that you passed in a sizeof( pointer )");
  l1 = strlen(dest);
  if ( l1 >= size )
    Com_Error(0, "I_strncat: already overflowed");
  I_strncpyz(dest + l1, src, size - l1);
}

typedef struct
{
  const char *szName;
  int iOffset;
  int iFieldType;
} cspField_t;

enum
{
  CSPFT_STRING, CSPFT_STRING_MAX_STRING_CHARS, CSPFT_STRING_MAX_QPATH, CSPFT_STRING_MAX_OSPATH,
  CSPFT_INT, CSPFT_QBOOLEAN, CSPFT_FLOAT, CSPFT_MILLISECONDS, CSPFT_NUM_BASE_FIELD_TYPES
};

int ParseConfigStringToStruct(unsigned char *pStruct, const cspField_t *pFieldList, int iNumFields, const char *pszBuffer, int iMaxFieldTypes,
                              int (*parseSpecialFieldType)(unsigned char *, const char *, const int), void (*parseStrCpy)(unsigned char *, const char *))
{
  int iField;
  const char *pszKeyValue;
  const cspField_t *pField;

  for ( iField = 0, pField = pFieldList; iField < iNumFields; iField++, pField++ )
  {
    pszKeyValue = Info_ValueForKey(pszBuffer, pField->szName);
    if ( !*pszKeyValue )
      continue;
    if ( pField->iFieldType < CSPFT_NUM_BASE_FIELD_TYPES )
    {
      switch ( pField->iFieldType )
      {
      case CSPFT_STRING:
        parseStrCpy(&pStruct[pField->iOffset], pszKeyValue);
        break;
      case CSPFT_STRING_MAX_STRING_CHARS:
        I_strncpyz((char *)&pStruct[pField->iOffset], pszKeyValue, 1024);
        break;
      case CSPFT_STRING_MAX_QPATH:
        I_strncpyz((char *)&pStruct[pField->iOffset], pszKeyValue, 64);
        break;
      case CSPFT_STRING_MAX_OSPATH:
        I_strncpyz((char *)&pStruct[pField->iOffset], pszKeyValue, 256);
        break;
      case CSPFT_INT:
        *(int *)&pStruct[pField->iOffset] = atoi(pszKeyValue);
        break;
      case CSPFT_QBOOLEAN:
        *(int *)&pStruct[pField->iOffset] = atoi(pszKeyValue) != 0;
        break;
      case CSPFT_FLOAT:
        *(float *)&pStruct[pField->iOffset] = (float)atof(pszKeyValue);
        break;
      case CSPFT_MILLISECONDS:
        *(int *)&pStruct[pField->iOffset] = (int)((float)atof(pszKeyValue) * 1000.0f);
        break;
      default:
        if ( pField->iFieldType < 0 )
        {
#line 1391
          AssertFailSw(0, va("Negative field type %i given to ParseConfigStringToStruct\n", pField->iFieldType));
        }
        else
        {
#line 1393
          AssertFailSw(0, "ParseConfigStringToStruct is out of sync with the csParseFieldType_t enum list\n");
        }
        break;
      }
    }
    else if ( iMaxFieldTypes > 0 && pField->iFieldType < iMaxFieldTypes )
    {
#line 1398
      AssertSw(parseSpecialFieldType != NULL);
      if ( !parseSpecialFieldType(pStruct, pszKeyValue, pField->iFieldType) )
        return 0;
    }
    else
    {
#line 1404
      AssertFailSw(0, va("Bad field type %i\n", pField->iFieldType));
      Com_Error(1, "Bad field type %i\n", pField->iFieldType);
    }
  }
  if ( iField != iNumFields )
    return 0;
  return 1;
}

void Com_DefaultExtension(char *path, int maxSize, const char *extension)
{
  char oldPath[64];
  const char *src;

  src = path + strlen(path) - 1;
  while ( *src != '/' && src != path )
  {
    if ( *src == '.' )
      return;
    src--;
  }
  I_strncpyz(oldPath, path, sizeof(oldPath));
  Com_sprintf(path, maxSize, "%s%s", oldPath, extension);
}


} // extern "C"

// retail .rdata color table (cod2rad q_shared.cpp)
extern const vec4_t colorBlack    = { 0.0f, 0.0f, 0.0f, 1.0f };
extern const vec4_t colorRed      = { 1.0f, 0.0f, 0.0f, 1.0f };
extern const vec4_t colorGreen    = { 0.0f, 1.0f, 0.0f, 1.0f };
extern const vec4_t colorLtGreen  = { 0.0f, 0.7f, 0.0f, 1.0f };
extern const vec4_t colorBlue     = { 0.0f, 0.0f, 1.0f, 1.0f };
extern const vec4_t colorLtBlue   = { 0.0f, 0.0f, 0.75f, 1.0f };
extern const vec4_t colorYellow   = { 1.0f, 1.0f, 0.0f, 1.0f };
extern const vec4_t colorLtYellow = { 0.75f, 0.75f, 0.0f, 1.0f };
extern const vec4_t colorMdYellow = { 0.5f, 0.5f, 0.0f, 1.0f };
extern const vec4_t colorMagenta  = { 1.0f, 0.0f, 1.0f, 1.0f };
extern const vec4_t colorCyan     = { 0.0f, 1.0f, 1.0f, 1.0f };
extern const vec4_t colorLtCyan   = { 0.0f, 0.75f, 0.75f, 1.0f };
extern const vec4_t colorMdCyan   = { 0.0f, 0.5f, 0.5f, 1.0f };
extern const vec4_t colorDkCyan   = { 0.0f, 0.25f, 0.25f, 1.0f };
extern const vec4_t colorWhite    = { 1.0f, 1.0f, 1.0f, 1.0f };
extern const vec4_t colorLtGrey   = { 0.75f, 0.75f, 0.75f, 1.0f };
extern const vec4_t colorMdGrey   = { 0.5f, 0.5f, 0.5f, 1.0f };
extern const vec4_t colorDkGrey   = { 0.25f, 0.25f, 0.25f, 1.0f };
extern const vec4_t colorOrange   = { 1.0f, 0.7f, 0.0f, 1.0f };
extern const vec4_t colorLtOrange = { 0.75f, 0.525f, 0.0f, 1.0f };
