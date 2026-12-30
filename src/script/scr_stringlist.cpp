#include "../universal/assertive.h"
#include "../qcommon/qcommon.h"
#ifdef NDEBUG
#include "script_public.h"
#else
#include "scr_stringlist.h"
#include <stdio.h>
#ifdef COD2RAD
#include "../universal/q_header_static.h"
#endif
#endif

#ifdef NDEBUG
static scrStringGlob_t scrStringGlob;
#endif
#ifdef COD2SP
// original name unknown
int slUnref1[32];
#endif

#ifndef NDEBUG
static
#endif

RefString *GetRefString(unsigned int stringValue)
{
#line 136
	assert(stringValue);
	assert(stringValue * MT_NODE_SIZE < MT_SIZE);
	return (RefString *)(scrMemTreePub.mt_buffer + stringValue * MT_NODE_SIZE);
}

#ifndef NDEBUG
scrStringGlob_t scrStringGlob;
#endif
#ifdef EFFECTSED
struct scrStringDebugGlob_t *scrStringDebugGlob;
#endif

#ifndef NDEBUG
static
#endif

RefString *GetRefString(const char *str)
{
#line 145
	assert(str >= scrMemTreePub.mt_buffer && str < scrMemTreePub.mt_buffer + MT_SIZE);
	return (RefString *)(str - REFSTRING_STRING_OFFSET);
}

const char *SL_ConvertToString(unsigned int stringValue)
{
#ifdef NDEBUG
	return stringValue ? GetRefString(stringValue)->str : 0;
#else
	if (stringValue)
		return GetRefString(stringValue)->str;
	return 0;
#endif
}

#ifndef NDEBUG
const char *SL_DebugConvertToString(unsigned int stringValue)
{
	RefString *refString;
	const char *str;
	int len;

	if (!stringValue)
		return "<NULL>";
	refString = GetRefString(stringValue);
	str = refString->str;
	len = (refString->data - 1) & 0xff;
	return str[len] == 0 ? str : "<BINARY>";
}
#endif

#ifndef W32_CLIENT
static
#endif
int SL_GetRefStringLen( RefString *refString )
{
	int len;
	int result;

	len = ( refString->byteLen - 1 ) & 0xff;

	while ( 1 )
	{
		if ( !refString->str[len] )
		{
			result = len;
			break;
		}

		len += 256;
	}

	return result;
}

int SL_GetStringLen( unsigned int stringValue )
{
#line 194
	assert(stringValue);
	RefString *refStr;

	refStr = GetRefString( stringValue );
	return SL_GetRefStringLen( refStr );
}

RAD_EXTERN int SL_ConvertFromRefString(RefString *refString)
{
	return ((char *)refString - scrMemTreePub.mt_buffer) / MT_NODE_SIZE;
}

unsigned int SL_ConvertFromString(const char *str)
{
	assert(str);
	return SL_ConvertFromRefString(GetRefString(str));
}

#ifndef W32_CLIENT
static
#endif
unsigned int GetHashCode( const char *str, unsigned int len )
{
	unsigned int hash;
	const char *p;
	int c;

	if ( len < 256 )
	{
		hash = 0;
		p = str;

		while ( len )
		{
			c = *p;
			hash *= 31;
			hash += c;
			p++;
			len--;
		}

		return hash % ( HASH_TABLE_SIZE - 1 ) + 1;
	}
	else
	{
		return ( len >> 2 ) % ( HASH_TABLE_SIZE - 1 ) + 1;
	}
}

void SL_Init()
{
	unsigned int hash;
	HashEntry *entry;
	unsigned int prev;

	MT_Init();

	scrStringGlob.hashTable[0].status_next = 0;
	prev = 0;

	for ( hash = 1; hash < HASH_TABLE_SIZE; hash++ )
	{
#line 264
		assert(!(hash & HASH_STAT_MASK));
		entry = &scrStringGlob.hashTable[hash];
		entry->status_next = 0;

		scrStringGlob.hashTable[prev].status_next |= hash;

		entry->prev = prev;
		prev = hash;
	}

#line 272
	assert(!(scrStringGlob.hashTable[prev].status_next & HASH_NEXT_MASK));
	scrStringGlob.hashTable[0].prev = prev;
	scrStringGlob.inited = true;
}

void SL_Restart()
{
	if (scrStringGlob.inited)
		SL_Clear();
	else
		SL_Init();
}

void SL_Shutdown()
{
	if ( !scrStringGlob.inited )
	{
		return;
	}

	scrStringGlob.inited = false;
}

unsigned int SL_FindStringOfLen(const char *str, unsigned int len)
{
	HashEntry *entry;
	unsigned int prev;
	HashEntry *newEntry;
	RefString *refStr;
	unsigned int hash;
	unsigned int newIndex;
	int byteLen;
	unsigned int stringValue;

#line 324
	assert(str);
	hash = GetHashCode(str, len);
	entry = &scrStringGlob.hashTable[hash];

	if ((entry->status_next & HASH_STAT_MASK) == HASH_STAT_HEAD)
	{
		byteLen = (unsigned char)len;
		refStr = GetRefString(entry->prev);

		if (refStr->byteLen == byteLen && !memcmp(refStr->str, str, len))
		{
#line 341
			assert((entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE);
			stringValue = entry->str;

			assert(refStr->str == SL_ConvertToString( stringValue ));
			return stringValue;
		}

		prev = hash;
		newIndex = entry->status_next & HASH_NEXT_MASK;
		newEntry = &scrStringGlob.hashTable[newIndex];

		while (newEntry != entry)
		{
#line 358
			assert((newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_MOVABLE);
			refStr = GetRefString(newEntry->prev);

			if (refStr->byteLen == byteLen && !memcmp(refStr->str, str, len))
			{
				scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | newEntry->status_next & HASH_NEXT_MASK;
				newEntry->status_next = newEntry->status_next & HASH_STAT_MASK | entry->status_next & HASH_NEXT_MASK;

				entry->status_next = entry->status_next & HASH_STAT_MASK | newIndex;
				stringValue = newEntry->str;

				newEntry->prev = entry->prev;
				entry->str = stringValue;

#line 371
				assert((newEntry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE);
				assert((entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE);

				assert(refStr->str == SL_ConvertToString( stringValue ));

				return stringValue;
			}

			prev = newIndex;
			newIndex = newEntry->status_next & HASH_NEXT_MASK;
			newEntry = &scrStringGlob.hashTable[newIndex];
		}
	}

	return 0;
}

#ifdef NDEBUG
unsigned int SL_FindString( const char *str )
{
	return SL_FindStringOfLen( str, I_strlen( str ) + 1 );
}
#else
unsigned int SL_FindString(const char *str)
{
	return SL_FindStringOfLen(str, strlen(str) + 1);
}
#endif

#ifdef NDEBUG
unsigned int SL_FindLowercaseString( const char *str )
{
	char buf[8192];
	int i, len;

	len = I_strlen(str) + 1;

	if ( len > (int)sizeof(buf) )
	{
		return 0;
	}

	for ( i = 0; i < len; i++ )
	{
		buf[i] = tolower(str[i]);
	}

	return SL_FindStringOfLen(buf, len);
}
#else
unsigned int SL_FindLowercaseString(const char *str)
{
	int len, i;
	char newStr[8192];

	len = strlen(str) + 1;

	if (len > (int)sizeof(newStr))
		return 0;

	for (i = 0; i < len; i++)
		newStr[i] = tolower(str[i]);

	return SL_FindStringOfLen(newStr, len);
}
#endif

#ifndef NDEBUG
int SL_IsLowercaseString(unsigned int stringValue)
{
	const char *str;

#line 434
	assert(stringValue);
	str = SL_ConvertToString(stringValue);

	while (*str)
	{
		if (*str != (char)tolower(*str))
			return 0;
		str++;
	}

	return 1;
}
#endif

RAD_EXTERN void SL_AddUserInternal( RefString *refStr, unsigned int user )
{
	if ( user & refStr->user )
	{
		return;
	}

	refStr->user |= user;
	refStr->refCount++;
}

void SL_AddUser(unsigned int stringValue, unsigned int user)
{
	SL_AddUserInternal(GetRefString(stringValue), user);
}

#ifdef NDEBUG
unsigned int SL_GetStringOfLen( const char *str, unsigned int user, unsigned int len, int type )
{
	HashEntry *entry;
	unsigned int prev;
	unsigned int next;
	unsigned int nextFree;
	HashEntry *newEntry;
	RefString *refStr;
	unsigned int hash;
	unsigned int newIndex;
	unsigned int lenByte;
	unsigned int stringValue;

	hash = GetHashCode(str, len);
	entry = &scrStringGlob.hashTable[hash];
	lenByte = (unsigned char)len;

	if ( ( entry->status_next & HASH_STAT_MASK ) == HASH_STAT_HEAD )
	{
		refStr = GetRefString(entry->str);

		if ( refStr->byteLen == lenByte && !memcmp(refStr->str, str, len) )
		{
			SL_AddUserInternal(refStr, user);

			stringValue = entry->str;
			return stringValue;
		}

		prev = hash;
		newIndex = entry->status_next & HASH_NEXT_MASK;
		newEntry = &scrStringGlob.hashTable[newIndex];

		while ( newEntry != entry )
		{
			refStr = GetRefString(newEntry->prev);

			if ( refStr->byteLen == lenByte && !memcmp(refStr->str, str, len) )
			{
				scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | newEntry->status_next & HASH_NEXT_MASK;

				newEntry->status_next = newEntry->status_next & HASH_STAT_MASK | entry->status_next & HASH_NEXT_MASK;
				entry->status_next = entry->status_next & HASH_STAT_MASK | newIndex;

				stringValue = newEntry->str;
				newEntry->prev = entry->prev;
				entry->str = stringValue;

				SL_AddUserInternal(refStr, user);

				return stringValue;
			}

			prev = newIndex;
			newIndex = newEntry->status_next & HASH_NEXT_MASK;
			newEntry = &scrStringGlob.hashTable[newIndex];
		}

		newIndex = scrStringGlob.hashTable[0].status_next;

		if ( !newIndex )
		{
			Scr_DumpScriptThreads();
			Scr_DumpScriptVariables();
			Com_Error(ERR_DROP, "\x15" "exceeded maximum number of script strings\n");
		}

		stringValue = MT_AllocIndex( len + REFSTRING_STRING_OFFSET, type );
		newEntry = &scrStringGlob.hashTable[newIndex];

		nextFree = newEntry->status_next & HASH_NEXT_MASK;
		scrStringGlob.hashTable[0].status_next = nextFree;
		scrStringGlob.hashTable[nextFree].prev = 0;

		newEntry->status_next = entry->status_next & HASH_NEXT_MASK | HASH_STAT_MOVABLE;
		entry->status_next = entry->status_next & HASH_STAT_MASK | newIndex & HASH_NEXT_MASK;
		newEntry->prev = entry->prev;
	}
	else
	{
		if ( !( entry->status_next & HASH_STAT_MASK ) )
		{
			stringValue = MT_AllocIndex( len + REFSTRING_STRING_OFFSET, type );

			prev = entry->prev;
			next = entry->status_next & HASH_NEXT_MASK;

			scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | next;
			scrStringGlob.hashTable[next].prev = prev;
		}
		else
		{
			next = (unsigned short)entry->status_next & HASH_NEXT_MASK;
			prev = next;

			while ( 1 )
			{
				if ( ( scrStringGlob.hashTable[prev].status_next & HASH_NEXT_MASK ) == hash )
				{
					break;
				}

				prev = scrStringGlob.hashTable[prev].status_next & HASH_NEXT_MASK;
			}

			newIndex = scrStringGlob.hashTable[0].status_next;

			if ( !newIndex )
			{
				Scr_DumpScriptThreads();
				Scr_DumpScriptVariables();
				Com_Error(ERR_DROP, "\x15" "exceeded maximum number of script strings\n");
			}

			stringValue = MT_AllocIndex( len + REFSTRING_STRING_OFFSET, type );
			newEntry = &scrStringGlob.hashTable[newIndex];

			nextFree = newEntry->status_next & HASH_NEXT_MASK;
			scrStringGlob.hashTable[0].status_next = nextFree;
			scrStringGlob.hashTable[nextFree].prev = 0;
			scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | newIndex;

			newEntry->status_next = next | HASH_STAT_MOVABLE;
			newEntry->prev = entry->prev;
		}

		entry->status_next = hash | HASH_STAT_HEAD;
	}

	entry->str = stringValue;

	refStr = GetRefString(stringValue);
	memcpy(refStr->str, str, len);

	refStr->user = user;
	refStr->refCount = 1;
	refStr->byteLen = lenByte;

	return stringValue;
}
#else
unsigned int SL_GetStringOfLen(const char *str, unsigned int user, unsigned int len, int type)
{
	HashEntry *entry;
	unsigned int prev;
	unsigned int next;
	unsigned int newNext;
	HashEntry *newEntry;
	RefString *refStr;
	unsigned int hash;
	unsigned int newIndex;
	unsigned int byteLen;
	unsigned int stringValue;

#line 506
	assert(str);
	hash = GetHashCode(str, len);
	entry = &scrStringGlob.hashTable[hash];
	byteLen = (unsigned char)len;

	if ((entry->status_next & HASH_STAT_MASK) == HASH_STAT_HEAD)
	{
		refStr = GetRefString(entry->str);

		if (refStr->byteLen == byteLen && !memcmp(refStr->str, str, len))
		{
			SL_AddUserInternal(refStr, user);

#line 525
			assert((entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE);
			stringValue = entry->str;

			assert(refStr->str == SL_ConvertToString( stringValue ));
			return stringValue;
		}

		prev = hash;
		newIndex = entry->status_next & HASH_NEXT_MASK;
		newEntry = &scrStringGlob.hashTable[newIndex];

		while (newEntry != entry)
		{
#line 542
			assert((newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_MOVABLE);
			refStr = GetRefString(newEntry->prev);

			if (refStr->byteLen == byteLen && !memcmp(refStr->str, str, len))
			{
				scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | newEntry->status_next & HASH_NEXT_MASK;

				newEntry->status_next = newEntry->status_next & HASH_STAT_MASK | entry->status_next & HASH_NEXT_MASK;
				entry->status_next = entry->status_next & HASH_STAT_MASK | newIndex;

				stringValue = newEntry->str;
				newEntry->prev = entry->prev;
				entry->str = stringValue;

				SL_AddUserInternal(refStr, user);

#line 557
				assert((newEntry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE);
				assert((entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE);

				assert(refStr->str == SL_ConvertToString( stringValue ));

				return stringValue;
			}

			prev = newIndex;
			newIndex = newEntry->status_next & HASH_NEXT_MASK;
			newEntry = &scrStringGlob.hashTable[newIndex];
		}

		newIndex = scrStringGlob.hashTable[0].status_next;

		if (!newIndex)
			Com_Error(ERR_DROP, "exceeded maximum number of script strings\n");

		stringValue = MT_AllocIndex(len + REFSTRING_STRING_OFFSET, type);

		newEntry = &scrStringGlob.hashTable[newIndex];
#line 587
		assert((newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_FREE);

		newNext = newEntry->status_next & HASH_NEXT_MASK;
			scrStringGlob.hashTable[0].status_next = newNext;
		scrStringGlob.hashTable[newNext].prev = 0;

		newEntry->status_next = entry->status_next & HASH_NEXT_MASK | HASH_STAT_MOVABLE;
		entry->status_next = entry->status_next & HASH_STAT_MASK | newIndex & HASH_NEXT_MASK;
		newEntry->prev = entry->prev;
	}
	else
	{
		if (!(entry->status_next & HASH_STAT_MASK))
		{
			stringValue = MT_AllocIndex(len + REFSTRING_STRING_OFFSET, type);

			prev = entry->prev;
			next = entry->status_next & HASH_NEXT_MASK;

			scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | next;
			scrStringGlob.hashTable[next].prev = prev;
		}
		else
		{
#line 613
			assert((entry->status_next & HASH_STAT_MASK) == HASH_STAT_MOVABLE);
			next = entry->status_next & HASH_NEXT_MASK;
			prev = next;

			while ((scrStringGlob.hashTable[prev].status_next & HASH_NEXT_MASK) != hash)
				prev = scrStringGlob.hashTable[prev].status_next & HASH_NEXT_MASK;

			assert(prev);
			newIndex = scrStringGlob.hashTable[0].status_next;

			if (!newIndex)
				Com_Error(ERR_DROP, "exceeded maximum number of script strings\n");

			stringValue = MT_AllocIndex(len + REFSTRING_STRING_OFFSET, type);

			newEntry = &scrStringGlob.hashTable[newIndex];
#line 635
			assert((newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_FREE);

			newNext = newEntry->status_next & HASH_NEXT_MASK;
			scrStringGlob.hashTable[0].status_next = newNext;
			scrStringGlob.hashTable[newNext].prev = 0;
			scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | newIndex;

			newEntry->status_next = next | HASH_STAT_MOVABLE;
			newEntry->prev = entry->prev;
		}

#line 647
		assert(!(hash & HASH_STAT_MASK));
		entry->status_next = hash | HASH_STAT_HEAD;
	}

	assert(stringValue);
	entry->str = stringValue;

	refStr = GetRefString(stringValue);
	memcpy(refStr->str, str, len);

	refStr->user = user;
	assert(refStr->user == user);

	refStr->refCount = 1;
	refStr->byteLen = byteLen;

#line 673
	assert((entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE);
	assert(refStr->str == SL_ConvertToString( stringValue ));

	return stringValue;
}
#endif

#ifdef NDEBUG
unsigned int SL_GetString_( const char *str, unsigned int user, int type )
{
	return SL_GetStringOfLen( str, user, I_strlen( str ) + 1, type );
}
#else
unsigned int SL_GetString_(const char *str, unsigned int user, int type)
{
	return SL_GetStringOfLen(str, user, strlen(str) + 1, type);
}
#endif

unsigned int SL_GetString(const char *str, unsigned int user)
{
	return SL_GetString_(str, user, 6);
}

RAD_EXTERN unsigned int SL_GetLowercaseStringOfLen(const char *str, unsigned int user, unsigned int len, int type)
{
	char buf[8192];
	unsigned int i;

	if (len > sizeof(buf))
	{
		Com_Error(ERR_DROP, "max string length exceeded: \"%s\"", str);
		return 0;
	}

	for (i = 0; i < len; i++)
		buf[i] = tolower(str[i]);

	return SL_GetStringOfLen(buf, user, len, type);
}

#ifdef NDEBUG
unsigned int SL_GetLowercaseString_( const char *str, unsigned int user, int type )
{
	return SL_GetLowercaseStringOfLen( str, user, I_strlen( str ) + 1, type );
}
#else
unsigned int SL_GetLowercaseString_(const char *str, unsigned int user, int type)
{
	return SL_GetLowercaseStringOfLen(str, user, strlen(str) + 1, type);
}
#endif

unsigned int SL_GetLowercaseString(const char *str, unsigned int user)
{
	return SL_GetLowercaseString_(str, user, 6);
}

unsigned int SL_ConvertToLowercase( unsigned int stringValue, unsigned int user, int type )
{
	char newStr[8192];
	unsigned int i;
	const char *str;
	unsigned int newStringValue;
	unsigned int len;

	len = SL_GetStringLen(stringValue) + 1;

	if ( len > sizeof(newStr) )
	{
		return stringValue;
	}

	str = SL_ConvertToString(stringValue);

	for ( i = 0; i < len; i++ )
	{
		newStr[i] = tolower(str[i]);
	}

	newStringValue = SL_GetStringOfLen(newStr, user, len, type);
	SL_RemoveRefToString(stringValue);

	return newStringValue;
}

void SL_TransferRefToUser(unsigned int stringValue, unsigned int user)
{
	RefString *refStr = GetRefString(stringValue);

	if (user & refStr->user)
	{
#line 769
		assertMsg((refStr->refCount > 1), "(SL_DebugConvertToString( stringValue )) = '%s'", SL_DebugConvertToString(stringValue));
		refStr->refCount--;
		return;
	}

	refStr->user |= user;
}

void SL_AddRefToString(unsigned int stringValue)
{
	RefString *refStr = GetRefString(stringValue);

	refStr->refCount++;
}

#ifdef NDEBUG
#ifndef W32_CLIENT
static
#endif
void SL_FreeString( unsigned int stringValue, RefString *refStr, unsigned int len )
{
	HashEntry *entry, *newEntry;
	unsigned int index, newIndex, newNext, prev;
	const char *str;

	str = refStr->str;
	index = GetHashCode(str, len);
	entry = &scrStringGlob.hashTable[index];

	MT_FreeIndex(stringValue, len + REFSTRING_STRING_OFFSET);

	newIndex = entry->status_next & HASH_NEXT_MASK;
	newEntry = &scrStringGlob.hashTable[newIndex];

	if ( entry->str == stringValue )
	{
		if ( newEntry != entry )
		{
			entry->status_next = newEntry->status_next & HASH_NEXT_MASK | HASH_STAT_HEAD;
			entry->prev = newEntry->prev;

			scrStringGlob.nextFreeEntry = entry;
		}
		else
		{
			newEntry = entry;
			newIndex = index;
		}
	}
	else
	{
		prev = index;

		while ( 1 )
		{
			if ( newEntry->str == stringValue )
			{
				scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | newEntry->status_next & HASH_NEXT_MASK;
				break;
			}

			prev = newIndex;

			newIndex = newEntry->status_next & HASH_NEXT_MASK;
			newEntry = &scrStringGlob.hashTable[newIndex];
		}
	}

	newNext = scrStringGlob.hashTable[0].status_next;

	newEntry->status_next = newNext;
	newEntry->prev = 0;

	scrStringGlob.hashTable[newNext].prev = newIndex;
	scrStringGlob.hashTable[0].status_next = newIndex;
}
#else
static void SL_FreeString(unsigned int stringValue, RefString *refStr, unsigned int len)
{
	HashEntry *entry, *newEntry;
	unsigned int index, newIndex, newNext, prev;
	const char *str;

	str = refStr->str;

	index = GetHashCode(str, len);
	entry = &scrStringGlob.hashTable[index];

#line 872
	assert(!refStr->refCount);

#line 875
	assertMsg((!refStr->user), "(SL_DebugConvertToString( stringValue )) = '%s'", SL_DebugConvertToString(stringValue));
	MT_FreeIndex(stringValue, len + 4);

#line 879
	assertMsg(((entry->status_next & HASH_STAT_MASK) == HASH_STAT_HEAD), "(entry->status_next) = %i", entry->status_next);

	newIndex = entry->status_next & HASH_NEXT_MASK;
	newEntry = &scrStringGlob.hashTable[newIndex];
	if (entry->str == stringValue)
	{
		if (newEntry != entry)
		{
			entry->status_next = HASH_STAT_HEAD | (newEntry->status_next & HASH_NEXT_MASK);
			entry->str = newEntry->str;
			scrStringGlob.nextFreeEntry = entry;
		}
		else
		{
			newEntry = entry;
			newIndex = index;
		}
	}
	else
	{
		prev = index;
		while (1)
		{
			assert(newEntry != entry);
			assert((newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_MOVABLE);
			if (newEntry->str == stringValue)
			{
				scrStringGlob.hashTable[prev].status_next = scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK | newEntry->status_next & HASH_NEXT_MASK;
				break;
			}
			prev = newIndex;
			newIndex = newEntry->status_next & HASH_NEXT_MASK;
			newEntry = &scrStringGlob.hashTable[newIndex];
		}
	}

#line 917
	assert((newEntry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE);
	newNext = scrStringGlob.hashTable[0].status_next;

	assert((newNext & HASH_STAT_MASK) == HASH_STAT_FREE);
	newEntry->status_next = newNext;
	newEntry->prev = 0;
	scrStringGlob.hashTable[newNext].prev = newIndex;
	scrStringGlob.hashTable[0].status_next = newIndex;
}
#endif

void SL_RemoveRefToString( unsigned int stringValue )
{
	RefString *refStr;
	unsigned int len;

#ifdef COD2SP
	((void)0);
#endif
	refStr = GetRefString( stringValue );
	len = SL_GetRefStringLen( refStr ) + 1;
	SL_RemoveRefToStringOfLen( stringValue, len );
}

RAD_EXTERN void SL_RemoveAllRefToString(unsigned int stringValue)
{
	RefString *refStr = GetRefString(stringValue);

	if (refStr->user & 4)
	{
		refStr->refCount = 1;
		refStr->user = 4;
		return;
	}

	refStr->refCount = 0;
	refStr->user = 0;

	SL_FreeString(stringValue, refStr, SL_GetRefStringLen(refStr) + 1);
}

void SL_RemoveRefToStringOfLen( unsigned int stringValue, unsigned int len )
{
	RefString *refStr = GetRefString(stringValue);

	refStr->refCount--;

	if ( refStr->refCount )
	{
		return;
	}

	SL_FreeString(stringValue, refStr, len);
}

void Scr_SetString(unsigned short *to, unsigned int from)
{
	if (from)
		SL_AddRefToString(from);

	if (*to)
		SL_RemoveRefToString(*to);

	*to = from;
}

void Scr_SetStringFromCharString(unsigned short *to, const char *from)
{
	if (*to)
		SL_RemoveRefToString(*to);

	*to = SL_GetString(from, 0);
}

unsigned int Scr_AllocString(const char *s, int sys)
{
#line 1061
	assert(sys == SCR_SYS_GAME);
	return SL_GetString(s, 1);
}

unsigned int SL_GetStringForFloat(float f)
{
	char tempString[128];

	sprintf(tempString, "%g", f);
	return SL_GetString_(tempString, 0, 14);
}

unsigned int SL_GetStringForInt(int i)
{
	char tempString[128];

	sprintf(tempString, "%i", i);
	return SL_GetString_(tempString, 0, 14);
}

unsigned int SL_GetStringForVector(const float *v)
{
	char tempString[128];

	sprintf(tempString, "(%g, %g, %g)", v[0], v[1], v[2]);
	return SL_GetString_(tempString, 0, 14);
}

void SL_ShutdownSystem( unsigned int user )
{
	unsigned int hash;
	HashEntry *entry;
	RefString *refStr;

#line 1100
	assert(user);
	for ( hash = 1; hash < HASH_TABLE_SIZE; hash++ )
	{
		do
		{
			entry = &scrStringGlob.hashTable[hash];

			if ( !( entry->status_next & HASH_STAT_MASK ) )
			{
				break;
			}

			refStr = GetRefString(entry->str);

			if ( !( user & refStr->user ) )
			{
				break;
			}

			refStr->user &= ~user;
			scrStringGlob.nextFreeEntry = NULL;
			SL_RemoveRefToString(entry->str);
		}
		while ( scrStringGlob.nextFreeEntry );
	}
}

void Scr_ShutdownGameStrings()
{
	SL_ShutdownSystem(1);
}

void SL_TransferSystem(unsigned int from, unsigned int to)
{
	unsigned int hash;
	HashEntry *entry;
	RefString *refStr;

#line 1142
	assert(from);
	assert(to);

	for (hash = 1; hash < HASH_TABLE_SIZE; hash++)
	{
		entry = &scrStringGlob.hashTable[hash];

		if (!(entry->status_next & HASH_STAT_MASK))
			continue;

		refStr = GetRefString(entry->str);

		if (!(refStr->user & from))
			continue;

		refStr->user &= ~from;
		refStr->user |= to;
	}
}

#ifdef NDEBUG
void SL_Clear()
{
	unsigned int hash;
	HashEntry *entry;
	byte *allocBits;
	RefString *refStr;
	const char *str;
	int len;

	for ( hash = 1; hash < HASH_TABLE_SIZE; hash++ )
	{
		do
		{
			entry = &scrStringGlob.hashTable[hash];

			if ( !( entry->status_next & HASH_STAT_MASK ) )
			{
				break;
			}

			scrStringGlob.nextFreeEntry = NULL;
			SL_RemoveAllRefToString(entry->str);
		}
		while ( scrStringGlob.nextFreeEntry );
	}

	allocBits = MT_InitForceAlloc();

	for ( hash = 1; hash < HASH_TABLE_SIZE; hash++ )
	{
		entry = &scrStringGlob.hashTable[hash];

		if ( !( entry->status_next & HASH_STAT_MASK ) )
		{
			continue;
		}

		refStr = GetRefString(entry->str);

		if ( !( refStr->user & 4 ) )
		{
			continue;
		}

		str = SL_ConvertToString(entry->str);
		len = I_strlen(str) + 1;
		MT_ForceAllocIndex(allocBits, entry->str, len + REFSTRING_STRING_OFFSET);
	}

	MT_FinishForceAlloc(allocBits);
}
#else
void SL_Clear()
{
	unsigned int hash;
	HashEntry *entry;
	byte *allocBits;
	RefString *refStr;
	const char *str;
	int len;

	for (hash = 1; hash < HASH_TABLE_SIZE; hash++)
	{
		while (1)
		{
			entry = &scrStringGlob.hashTable[hash];

			if (!(entry->status_next & HASH_STAT_MASK))
				break;

			scrStringGlob.nextFreeEntry = 0;
			SL_RemoveAllRefToString(entry->str);

			if (!scrStringGlob.nextFreeEntry)
				break;
		}
	}

	allocBits = MT_InitForceAlloc();
#line 1201
	assert(allocBits);

	for (hash = 1; hash < HASH_TABLE_SIZE; hash++)
	{
		entry = &scrStringGlob.hashTable[hash];

		if (!(entry->status_next & HASH_STAT_MASK))
			continue;

		refStr = GetRefString(entry->str);

		if (!(refStr->user & 4))
			continue;

		str = SL_ConvertToString(entry->str);
		len = strlen(str) + 1;
		MT_ForceAllocIndex(allocBits, entry->str, len + REFSTRING_STRING_OFFSET);
	}

	MT_FinishForceAlloc(allocBits);
}
#endif

#ifdef NDEBUG
RAD_EXTERN void CreateCanonicalFilename( char *newFilename, const char *filename, int count )
{
	unsigned int c;

	do
	{
		do
		{
			do
			{
				c = *filename;
				*filename++;
			}
			while ( c == '\\' );
		}
		while ( c == '/' );
		while ( c >= ' ' )
		{
			*newFilename = tolower(c);
			*newFilename++;

			--count;

			if ( !count )
			{
				Com_Error(ERR_DROP, "\x15" "Filename '%s' exceeds maximum length of %d", filename, count);
			}

			if ( c == '/' )
			{
				break;
			}

			c = *filename;
			*filename++;

			if ( c == '\\' )
			{
				c = '/';
			}
		}
	}
	while ( c );

	*newFilename = 0;
}
#else
RAD_EXTERN void CreateCanonicalFilename(char *newFilename, const char *filename, int count)
{
	unsigned int c;

#line 1230
	assert(count);

	do
	{
		do
		{
			do
			{
				c = *filename;
				filename++;
			} while (c == '\\');
		} while (c == '/');

		while (c >= ' ')
		{
			*newFilename = tolower(c);
			newFilename++;

			--count;

			if (!count)
				Com_Error(ERR_DROP, "Filename '%s' exceeds maximum length of %d", filename, count);

			if (c == '/')
				break;

			c = *filename;
			filename++;

			if (c == '\\')
				c = '/';
		}
	} while (c);

	*newFilename = 0;
}
#endif

unsigned int Scr_CreateCanonicalFilename(const char *filename)
{
	char newFilename[1024];

	CreateCanonicalFilename(newFilename, filename, sizeof(newFilename));
	return SL_GetString_(newFilename, 0, 7);
}

#ifdef NDEBUG
// original name unknown
static int unusedStorage;
#endif
