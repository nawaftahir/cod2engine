#include "qcommon.h"

extern dvar_t *cl_shownet;
// Unused; original name unknown.
int msg_unreferenced[4];

#define FLOAT_INT_BITS      13
#define FLOAT_INT_BIAS      ( 1 << ( FLOAT_INT_BITS - 1 ) )

#define PSF( x ) # x, offsetof( playerState_t, x )

static const netField_t playerStateFields[] =
{
	{ PSF( commandTime ), 32 },
	{ PSF( pm_type ), 8 },
	{ PSF( bobCycle ), 8 },
	{ PSF( pm_flags ), 29 },
	{ PSF( pm_time ), -16 },
	{ PSF( origin[0] ), 0 },
	{ PSF( origin[1] ), 0 },
	{ PSF( origin[2] ), 0 },
	{ PSF( velocity[0] ), 0 },
	{ PSF( velocity[1] ), 0 },
	{ PSF( velocity[2] ), 0 },
	{ PSF( weaponTime ), -16 },
	{ PSF( weaponRestrictKickTime ), -16 },
	{ PSF( weaponDelay ), -16 },
	{ PSF( grenadeTimeLeft ), -16 },
	{ PSF( foliageSoundTime ), 32 },
	{ PSF( gravity ), 16 },
	{ PSF( leanf ), 0 },
	{ PSF( speed ), 16 },
	{ PSF( delta_angles[0] ), 16 },
	{ PSF( delta_angles[1] ), 16 },
	{ PSF( delta_angles[2] ), 16 },
	{ PSF( groundEntityNum ), 11 },
	{ PSF( vLadderVec[0] ), 0 },
	{ PSF( vLadderVec[1] ), 0 },
	{ PSF( vLadderVec[2] ), 0 },
	{ PSF( jumpTime ), 32 },
	{ PSF( jumpOriginZ ), 0 },
	{ PSF( movementDir ), -8 },
	{ PSF( eFlags ), 24 },
	{ PSF( eventSequence ), 32 },
	{ PSF( oldEventSequence ), 32 },
	{ PSF( entityEventSequence ), 32 },
	{ PSF( events[0] ), 8 },
	{ PSF( events[1] ), 8 },
	{ PSF( events[2] ), 8 },
	{ PSF( events[3] ), 8 },
	{ PSF( eventParms[0] ), 16 },
	{ PSF( eventParms[1] ), 16 },
	{ PSF( eventParms[2] ), 16 },
	{ PSF( eventParms[3] ), 16 },
	{ PSF( clientNum ), 8 },
	{ PSF( weapons[0] ), 32 },
	{ PSF( weapons[1] ), 32 },
	{ PSF( weapons[2] ), 32 },
	{ PSF( weapons[3] ), 32 },
	{ PSF( weaponslots[0] ), 32 },
	{ PSF( weaponslots[4] ), 32 },
	{ PSF( weaponrechamber[0] ), 32 },
	{ PSF( weaponrechamber[1] ), 32 },
	{ PSF( offHandIndex ), 7 },
	{ PSF( weapon ), 7 },
	{ PSF( weapAnim ), 10 },
	{ PSF( weaponstate ), 5 },
	{ PSF( fWeaponPosFrac ), 0 },
	{ PSF( viewangles[0] ), 0 },
	{ PSF( viewangles[1] ), 0 },
	{ PSF( viewangles[2] ), 0 },
	{ PSF( viewHeightTarget ), -8 },
	{ PSF( viewHeightCurrent ), 0 },
	{ PSF( viewHeightLerpTime ), 32 },
	{ PSF( viewHeightLerpTarget ), -8 },
	{ PSF( viewHeightLerpDown ), 1 },
	{ PSF( viewHeightLerpPosAdj ), 0 },
	{ PSF( damageEvent ), 8 },
	{ PSF( damageYaw ), 8 },
	{ PSF( damagePitch ), 8 },
	{ PSF( damageCount ), 7 },
	{ PSF( mins[0] ), 0 },
	{ PSF( mins[1] ), 0 },
	{ PSF( mins[2] ), 0 },
	{ PSF( maxs[0] ), 0 },
	{ PSF( maxs[1] ), 0 },
	{ PSF( maxs[2] ), 0 },
	{ PSF( proneDirection ), 0 },
	{ PSF( proneDirectionPitch ), 0 },
	{ PSF( proneTorsoPitch ), 0 },
	{ PSF( viewlocked ), 8 },
	{ PSF( viewlocked_entNum ), 16 },
	{ PSF( linkAngles[0] ), 0 },
	{ PSF( linkAngles[1] ), 0 },
	{ PSF( linkAngles[2] ), 0 },
	{ PSF( aimSpreadScale ), 0 },
	{ PSF( cursorHint ), 8 },
	{ PSF( cursorHintString ), -8 },
	{ PSF( cursorHintEntIndex ), 11 },
	{ PSF( viewmodelIndex ), 8 },
	{ PSF( shellshockIndex ), 4 },
	{ PSF( shellshockTime ), 32 },
	{ PSF( shellshockDuration ), 16 },
	{ PSF( holdBreathScale ), 0 },
	{ PSF( holdBreathTimer ), 16 },
	{ PSF( mantleState.yaw ), 0 },
	{ PSF( mantleState.timer ), 32 },
	{ PSF( mantleState.transIndex ), 4 },
	{ PSF( mantleState.flags ), 4 },
	{ PSF( viewAngleClampBase[0] ), 0 },
	{ PSF( viewAngleClampBase[1] ), 0 },
	{ PSF( viewAngleClampRange[0] ), 0 },
	{ PSF( viewAngleClampRange[1] ), 0 },
	{ PSF( adsDelayTime ), 32 },
	{ PSF( oldVelocity[0] ), 0 },
	{ PSF( oldVelocity[1] ), 0 },
};

#define HEF( x ) # x, offsetof( hudelem_t, x )

static netField_t hudElemFields[] =
{
	{ HEF( value ), 0 },
	{ HEF( text ), 9 },
	{ HEF( label ), 9 },
	{ HEF( time ), 32 },
	{ HEF( color.rgba ), 32 },
	{ HEF( fromColor.rgba ), 32 },
	{ HEF( fadeStartTime ), 32 },
	{ HEF( fadeTime ), 16 },
	{ HEF( materialIndex ), 8 },
	{ HEF( width ), 10 },
	{ HEF( height ), 10 },
	{ HEF( scaleStartTime ), 32 },
	{ HEF( scaleTime ), 16 },
	{ HEF( fromWidth ), 10 },
	{ HEF( fromHeight ), 10 },
	{ HEF( moveStartTime ), 32 },
	{ HEF( moveTime ), 16 },
	{ HEF( fromX ), 0 },
	{ HEF( fromY ), 0 },
	{ HEF( x ), 0 },
	{ HEF( y ), 0 },
	{ HEF( fromAlignOrg ), 4 },
	{ HEF( fromAlignScreen ), 6 },
	{ HEF( alignOrg ), 4 },
	{ HEF( alignScreen ), 6 },
	{ HEF( fontScale ), 0 },
	{ HEF( font ), 4 },
	{ HEF( type ), 4 },
	{ HEF( sort ), 0 },
	{ HEF( duration ), 32 },
	{ HEF( foreground ), 1 },
};

#define LOG( x ) if ( cl_shownet && cl_shownet->current.integer == 4 ) { Com_Printf( "%s ", x ); }

void MSG_Init( msg_t *buf, byte *data, int length )
{
	memset( buf, 0, sizeof( *buf ) );
	buf->data = data;
	buf->maxsize = length;
}

void MSG_BeginReading( msg_t *msg )
{
	msg->overflowed = qfalse;
	msg->readcount = 0;
	msg->bit = 0;
}

void MSG_Truncate( msg_t *msg )
{
	msg->cursize = msg->readcount;
}

void MSG_WriteBits( msg_t *msg, int value, int bits )
{
	int bit;

	if ( msg->maxsize - msg->cursize < 4 )
	{
		msg->overflowed = qtrue;
		return;
	}

	while ( bits )
	{
		bits--;

		bit = msg->bit & 7;

		if ( !bit )
		{
			msg->bit = msg->cursize << 3;
			msg->data[msg->cursize] = 0;
			msg->cursize++;
		}

		if ( value & 1 )
		{
			msg->data[msg->bit >> 3] |= 1 << bit;
		}

		msg->bit++;
		value = value >> 1;
	}
}

int MSG_ReadBits( msg_t *msg, int bits )
{
	int value = 0;
	int bit;
	int i;

	for ( i = 0; i < bits; i++ )
	{
		bit = msg->bit & 7;

		if ( !bit )
		{
			if ( msg->readcount >= msg->cursize )
			{
				msg->overflowed = qtrue;
				return -1;
			}

			msg->bit = msg->readcount * 8;
			msg->readcount++;
		}

		value |= ( msg->data[msg->bit >> 3] >> bit & 1 ) << i;
		msg->bit++;
	}

	return value;
}

void MSG_WriteByte( msg_t *msg, int c )
{
	if ( msg->cursize < msg->maxsize )
	{
		msg->data[msg->cursize] = c;
		msg->cursize++;
		return;
	}

	msg->overflowed = qtrue;
}

void MSG_WriteData( msg_t *msg, const void *data, int length )
{
	int i;

	for ( i = 0; i < length; i++ )
	{
		MSG_WriteByte( msg, ( (byte *)data )[i] );
	}
}

void MSG_WriteShort( msg_t *msg, int c )
{
	int newsize = msg->cursize + 2;

	if ( newsize <= msg->maxsize )
	{
		*(short *)&msg->data[msg->cursize] = LittleShort( c );
		msg->cursize = newsize;
		return;
	}

	msg->overflowed = qtrue;
}

void MSG_WriteLong( msg_t *msg, int c )
{
	int newsize = msg->cursize + 4;

	if ( newsize <= msg->maxsize )
	{
		*(int *)&msg->data[msg->cursize] = LittleLong( c );
		msg->cursize = newsize;
		return;
	}

	msg->overflowed = qtrue;
}

void MSG_WriteFloat( msg_t *sb, float f )
{
	union
	{
		float f;
		int l;
	} dat;

	dat.f = f;
	MSG_WriteBits( sb, dat.l, 32 );
}

void MSG_WriteString( msg_t *sb, const char *s )
{
	MSG_WriteData( sb, s, strlen( s ) + 1 );
}

void MSG_WriteAngle( msg_t *sb, float f )
{
	MSG_WriteByte( sb, (int)( f * 256.0f / 360.0f ) & 255 );
}

void MSG_WriteAngle16( msg_t *sb, float f )
{
	MSG_WriteShort( sb, ANGLE2SHORT( f ) );
}

int MSG_ReadByte( msg_t *msg )
{
	if ( msg->readcount < msg->cursize )
	{
		int c = msg->data[msg->readcount];
		msg->readcount++;
		return c;
	}

	msg->overflowed = qtrue;
	return -1;
}

int MSG_ReadShort( msg_t *msg )
{
	int c;
	int newcount = msg->readcount + 2;

	if ( newcount <= msg->cursize )
	{
		c = LittleShort( *(short *)&msg->data[msg->readcount] );
		msg->readcount = newcount;
		return c;
	}

	msg->overflowed = qtrue;
	return -1;
}

int MSG_ReadLong( msg_t *msg )
{
	int c;
	int newcount = msg->readcount + 4;

	if ( newcount <= msg->cursize )
	{
		c = LittleLong( *(int *)&msg->data[msg->readcount] );
		msg->readcount = newcount;
		return c;
	}

	msg->overflowed = qtrue;
	return -1;
}

float MSG_ReadFloat( msg_t *msg )
{
	union
	{
		float f;
		int l;
	} dat;

	dat.l = MSG_ReadBits( msg, 32 );

	if ( dat.l != -1 )
	{
		return dat.f;
	}

	msg->overflowed = qtrue;
	return -1.0f;
}

// false when the message ends inside the string or the buffer is too small
qboolean MSG_ReadString( msg_t *msg, char *buffer, int bufsize )
{
	int l;
	int c;

	for ( l = 0; ; l++ )
	{
		c = MSG_ReadByte( msg );

		if ( l >= bufsize )
		{
			buffer[bufsize - 1] = 0;
			return qfalse;
		}

		if ( c == -1 )
		{
			buffer[l] = 0;
			return qfalse;
		}

		buffer[l] = c;

		if ( !c )
		{
			return qtrue;
		}
	}
}

float MSG_ReadAngle16( msg_t *msg )
{
	return SHORT2ANGLE( MSG_ReadShort( msg ) );
}

void MSG_ReadData( msg_t *msg, void *data, int len )
{
	int i;

	for ( i = 0; i < len; i++ )
	{
		( (byte *)data )[i] = MSG_ReadByte( msg );
	}
}

void MSG_WriteDelta( msg_t *msg, int oldV, int newV, int bits )
{
	if ( oldV == newV )
	{
		MSG_WriteBits( msg, 0, 1 );
		return;
	}

	MSG_WriteBits( msg, 1, 1 );
	MSG_WriteBits( msg, newV, bits );
}

int MSG_ReadDelta( msg_t *msg, int oldV, int bits )
{
	if ( MSG_ReadBits( msg, 1 ) )
	{
		return MSG_ReadBits( msg, bits );
	}

	return oldV;
}

void MSG_WriteDeltaFloat( msg_t *msg, float oldV, float newV )
{
	if ( oldV == newV )
	{
		MSG_WriteBits( msg, 0, 1 );
		return;
	}

	MSG_WriteBits( msg, 1, 1 );
	MSG_WriteBits( msg, *(int *)&newV, 32 );
}

float MSG_ReadDeltaFloat( msg_t *msg, float oldV )
{
	union
	{
		float f;
		int l;
	} dat;

	if ( MSG_ReadBits( msg, 1 ) )
	{
		dat.l = MSG_ReadBits( msg, 32 );
		return dat.f;
	}

	return oldV;
}

void MSG_WriteDeltaUsercmd( msg_t *msg, const usercmd_t *from, const usercmd_t *to )
{
	if ( to->serverTime - from->serverTime < 256 )
	{
		MSG_WriteBits( msg, 1, 1 );
		MSG_WriteBits( msg, to->serverTime - from->serverTime, 8 );
	}
	else
	{
		MSG_WriteBits( msg, 0, 1 );
		MSG_WriteBits( msg, to->serverTime, 32 );
	}

	if ( from->angles[0] == to->angles[0] &&
	        from->angles[1] == to->angles[1] &&
	        from->angles[2] == to->angles[2] &&
	        from->forwardmove == to->forwardmove &&
	        from->rightmove == to->rightmove &&
	        from->buttons == to->buttons &&
	        from->weapon == to->weapon &&
	        from->offHandIndex == to->offHandIndex &&
	        from->gunPitch == to->gunPitch &&
	        from->gunYaw == to->gunYaw &&
	        from->gunXOfs == to->gunXOfs &&
	        from->gunYOfs == to->gunYOfs &&
	        from->gunZOfs == to->gunZOfs )
	{
		MSG_WriteBits( msg, 0, 1 ); // no change
		return;
	}

	MSG_WriteBits( msg, 1, 1 );
	MSG_WriteDelta( msg, from->angles[0], to->angles[0], 16 );
	MSG_WriteDelta( msg, from->angles[1], to->angles[1], 16 );
	MSG_WriteDelta( msg, from->angles[2], to->angles[2], 16 );
	MSG_WriteDelta( msg, from->forwardmove, to->forwardmove, 8 );
	MSG_WriteDelta( msg, from->rightmove, to->rightmove, 8 );
	MSG_WriteDelta( msg, from->buttons, to->buttons, 18 );
	MSG_WriteDelta( msg, from->weapon, to->weapon, 8 );
	MSG_WriteDelta( msg, from->offHandIndex, to->offHandIndex, 8 );
	MSG_WriteDeltaFloat( msg, from->gunPitch, to->gunPitch );
	MSG_WriteDeltaFloat( msg, from->gunYaw, to->gunYaw );
	MSG_WriteDeltaFloat( msg, from->gunXOfs, to->gunXOfs );
	MSG_WriteDeltaFloat( msg, from->gunYOfs, to->gunYOfs );
	MSG_WriteDeltaFloat( msg, from->gunZOfs, to->gunZOfs );
}

void MSG_ReadDeltaUsercmd( msg_t *msg, const usercmd_t *from, usercmd_t *to )
{
	if ( MSG_ReadBits( msg, 1 ) )
	{
		to->serverTime = from->serverTime + MSG_ReadBits( msg, 8 );
	}
	else
	{
		to->serverTime = MSG_ReadBits( msg, 32 );
	}

	if ( MSG_ReadBits( msg, 1 ) )
	{
		to->angles[0] = MSG_ReadDelta( msg, from->angles[0], 16 );
		to->angles[1] = MSG_ReadDelta( msg, from->angles[1], 16 );
		to->angles[2] = MSG_ReadDelta( msg, from->angles[2], 16 );
		to->forwardmove = MSG_ReadDelta( msg, from->forwardmove, 8 );
		to->rightmove = MSG_ReadDelta( msg, from->rightmove, 8 );
		to->buttons = MSG_ReadDelta( msg, from->buttons, 18 );
		to->weapon = MSG_ReadDelta( msg, from->weapon, 8 );
		to->offHandIndex = MSG_ReadDelta( msg, from->offHandIndex, 8 );
		to->gunPitch = MSG_ReadDeltaFloat( msg, from->gunPitch );
		to->gunYaw = MSG_ReadDeltaFloat( msg, from->gunYaw );
		to->gunXOfs = MSG_ReadDeltaFloat( msg, from->gunXOfs );
		to->gunYOfs = MSG_ReadDeltaFloat( msg, from->gunYOfs );
		to->gunZOfs = MSG_ReadDeltaFloat( msg, from->gunZOfs );
	}
	else
	{
		to->angles[0] = from->angles[0];
		to->angles[1] = from->angles[1];
		to->angles[2] = from->angles[2];
		to->forwardmove = from->forwardmove;
		to->rightmove = from->rightmove;
		to->buttons = from->buttons;
		to->weapon = from->weapon;
		to->offHandIndex = from->offHandIndex;
		to->gunPitch = from->gunPitch;
		to->gunYaw = from->gunYaw;
		to->gunXOfs = from->gunXOfs;
		to->gunYOfs = from->gunYOfs;
		to->gunZOfs = from->gunZOfs;
	}
}

// bits 0: float, sent as a 13-bit biased integer when it is one
void MSG_WriteDeltaField( msg_t *msg, byte *to, const netField_t *field )
{
	int *toF;
	int trunc;
	float fullFloat;

	toF = (int *)( to + field->offset );

	if ( !*toF )
	{
		MSG_WriteBits( msg, 0, 1 );
		return;
	}

	MSG_WriteBits( msg, 1, 1 );

	if ( field->bits == 0 )
	{
		fullFloat = *(float *)toF;
		trunc = (int)fullFloat;

		if ( fullFloat == 0.0f )
		{
			MSG_WriteBits( msg, 0, 1 );
			return;
		}

		MSG_WriteBits( msg, 1, 1 );

		if ( trunc == fullFloat && trunc + FLOAT_INT_BIAS >= 0 && trunc + FLOAT_INT_BIAS < ( 1 << FLOAT_INT_BITS ) )
		{
			MSG_WriteBits( msg, 0, 1 );
			MSG_WriteBits( msg, trunc + FLOAT_INT_BIAS, FLOAT_INT_BITS );
		}
		else
		{
			MSG_WriteBits( msg, 1, 1 );
			MSG_WriteBits( msg, *toF, 32 );
		}
	}
	else
	{
		if ( !*toF )
		{
			MSG_WriteBits( msg, 0, 1 );
			return;
		}

		MSG_WriteBits( msg, 1, 1 );
		MSG_WriteBits( msg, *toF, field->bits );
	}
}

void MSG_ReadDeltaField( msg_t *msg, byte *to, const netField_t *field, qboolean print )
{
	int *toF;
	int trunc;

	toF = (int *)( to + field->offset );

	if ( !MSG_ReadBits( msg, 1 ) )
	{
		*toF = 0;
		return;
	}

	if ( field->bits == 0 )
	{
		if ( !MSG_ReadBits( msg, 1 ) )
		{
			*toF = 0;
			return;
		}

		if ( MSG_ReadBits( msg, 1 ) == 0 )
		{
			trunc = MSG_ReadBits( msg, FLOAT_INT_BITS );
			trunc -= FLOAT_INT_BIAS;
			*(float *)toF = trunc;

			if ( print )
			{
				Com_Printf( "%s:%i ", field->name, trunc );
			}
		}
		else
		{
			*toF = MSG_ReadBits( msg, 32 );

			if ( print )
			{
				Com_Printf( "%s:%f ", field->name, *(float *)toF );
			}
		}
	}
	else
	{
		if ( !MSG_ReadBits( msg, 1 ) )
		{
			*toF = 0;
		}
		else
		{
			*toF = MSG_ReadBits( msg, field->bits );

			if ( print )
			{
				Com_Printf( "%s:%i ", field->name, *toF );
			}
		}
	}
}

void MSG_WriteDeltaHudElems( msg_t *msg, hudelem_t *to, int count )
{
	int i;
	unsigned int j;
	int inuse;
	int lc;

	for ( inuse = 0; inuse < count; inuse++ )
	{
		if ( to[inuse].type == HE_TYPE_FREE )
		{
			break;
		}
	}

	MSG_WriteBits( msg, inuse, 8 );

	for ( i = 0; i < inuse; i++ )
	{
		lc = 0;

		for ( j = 0; j < ARRAY_COUNT( hudElemFields ); j++ )
		{
			if ( *(int *)( (byte *)&to[i] + hudElemFields[j].offset ) )
			{
				lc = j;
			}
		}

		MSG_WriteBits( msg, lc, 5 );

		for ( j = 0; (int)j <= lc; j++ )
		{
			MSG_WriteDeltaField( msg, (byte *)&to[i], &hudElemFields[j] );
		}
	}
}

void MSG_ReadDeltaHudElems( msg_t *msg, hudelem_t *to, int count )
{
	int i;
	unsigned int j;
	int inuse;
	int lc;

	inuse = MSG_ReadBits( msg, 8 );

	for ( i = 0; i < inuse; i++ )
	{
		lc = MSG_ReadBits( msg, 5 );

		for ( j = 0; (int)j <= lc; j++ )
		{
			MSG_ReadDeltaField( msg, (byte *)&to[i], &hudElemFields[j], qfalse );
		}

		for ( ; j < ARRAY_COUNT( hudElemFields ); j++ )
		{
			*(int *)( (byte *)&to[i] + hudElemFields[j].offset ) = 0;
		}
	}

	memset( &to[inuse], 0, sizeof( hudelem_t ) * ( count - inuse ) );
}

void MSG_WriteDeltaPlayerstate( msg_t *msg, playerState_t *to )
{
	int i;
	int j;
	int statsbits;
	int ammobits[4];
	int clipbits;
	int numFields;
	const netField_t *field;
	int *toF;
	float fullFloat;
	int trunc;
	int startBit;
	int endBit;
	qboolean print;
	int value;
	int bits;
	int partialBits;

	if ( !msg->bit )
	{
		startBit = msg->cursize * 8 - GENTITYNUM_BITS;
	}
	else
	{
		startBit = ( msg->cursize - 1 ) * 8 + msg->bit - GENTITYNUM_BITS;
	}

	if ( cl_shownet && ( cl_shownet->current.integer >= 2 || cl_shownet->current.integer == -2 ) )
	{
		print = qtrue;
		Com_Printf( "W|%3i: playerstate ", msg->cursize );
	}
	else
	{
		print = qfalse;
	}

	numFields = ARRAY_COUNT( playerStateFields );

	for ( i = 0, field = playerStateFields; i < numFields; i++, field++ )
	{
		toF = (int *)( (byte *)to + field->offset );

		if ( !*toF )
		{
			MSG_WriteBits( msg, 0, 1 );
			continue;
		}

		MSG_WriteBits( msg, 1, 1 );

		if ( field->bits == 0 )
		{
			fullFloat = *(float *)toF;
			trunc = (int)fullFloat;

			if ( trunc == fullFloat && trunc + FLOAT_INT_BIAS >= 0 && trunc + FLOAT_INT_BIAS < ( 1 << FLOAT_INT_BITS ) )
			{
				MSG_WriteBits( msg, 0, 1 );
				MSG_WriteBits( msg, trunc + FLOAT_INT_BIAS, FLOAT_INT_BITS );

				if ( print )
				{
					Com_Printf( "%s:%i ", field->name, trunc );
				}
			}
			else
			{
				MSG_WriteBits( msg, 1, 1 );
				MSG_WriteBits( msg, *toF, 32 );

				if ( print )
				{
					Com_Printf( "%s:%f ", field->name, *(float *)toF );
				}
			}
		}
		else
		{
			value = *toF;
			bits = field->bits > 0 ? field->bits : -field->bits;
			partialBits = bits & 7;

			if ( partialBits )
			{
				MSG_WriteBits( msg, value, partialBits );
				bits -= partialBits;
				value >>= partialBits;
			}

			while ( bits )
			{
				MSG_WriteByte( msg, value );
				value >>= 8;
				bits -= 8;
			}

			if ( print )
			{
				Com_Printf( "%s:%i ", field->name, *toF );
			}
		}
	}

	// the stats loops run 16 entries and reach into ammo, as in the original
	statsbits = 0;

	for ( i = 0; i < 16; i++ )
	{
		if ( to->stats[i] )
		{
			statsbits |= 1 << i;
		}
	}

	if ( statsbits )
	{
		MSG_WriteBits( msg, 1, 1 );
		MSG_WriteShort( msg, statsbits );

		for ( i = 0; i < 16; i++ )
		{
			if ( statsbits & ( 1 << i ) )
			{
				MSG_WriteShort( msg, to->stats[i] );
			}
		}
	}
	else
	{
		MSG_WriteBits( msg, 0, 1 );
	}

	for ( j = 0; j < 4; j++ )
	{
		ammobits[j] = 0;

		for ( i = 0; i < 16; i++ )
		{
			if ( to->ammo[16 * j + i] )
			{
				ammobits[j] |= 1 << i;
			}
		}
	}

	if ( ammobits[0] || ammobits[1] || ammobits[2] || ammobits[3] )
	{
		MSG_WriteBits( msg, 1, 1 );

		for ( j = 0; j < 4; j++ )
		{
			if ( ammobits[j] )
			{
				MSG_WriteBits( msg, 1, 1 );
				MSG_WriteShort( msg, ammobits[j] );

				for ( i = 0; i < 16; i++ )
				{
					if ( ammobits[j] & ( 1 << i ) )
					{
						MSG_WriteShort( msg, to->ammo[16 * j + i] );
					}
				}
			}
			else
			{
				MSG_WriteBits( msg, 0, 1 );
			}
		}
	}
	else
	{
		MSG_WriteBits( msg, 0, 1 );
	}

	for ( j = 0; j < 4; j++ )
	{
		clipbits = 0;

		for ( i = 0; i < 16; i++ )
		{
			if ( to->ammoclip[16 * j + i] )
			{
				clipbits |= 1 << i;
			}
		}

		if ( clipbits )
		{
			MSG_WriteBits( msg, 1, 1 );
			MSG_WriteShort( msg, clipbits );

			for ( i = 0; i < 16; i++ )
			{
				if ( clipbits & ( 1 << i ) )
				{
					MSG_WriteShort( msg, to->ammoclip[16 * j + i] );
				}
			}
		}
		else
		{
			MSG_WriteBits( msg, 0, 1 );
		}
	}

	MSG_WriteDeltaHudElems( msg, to->hud.elem, MAX_HUDELEMENTS );

	if ( print )
	{
		if ( !msg->bit )
		{
			endBit = msg->cursize * 8 - GENTITYNUM_BITS;
		}
		else
		{
			endBit = ( msg->cursize - 1 ) * 8 + msg->bit - GENTITYNUM_BITS;
		}

		Com_Printf( " (%i bits)\n", endBit - startBit );
	}
}

void MSG_ReadDeltaPlayerstate( msg_t *msg, playerState_t *to )
{
	int i;
	int j;
	int bits;
	const netField_t *field;
	int numFields;
	int startBit;
	int endBit;
	qboolean print;
	int *toF;
	int trunc;
	int value;
	int partialBits;
	qboolean isSigned;

	memset( to, 0, sizeof( *to ) );

	if ( !msg->bit )
	{
		startBit = msg->readcount * 8 - GENTITYNUM_BITS;
	}
	else
	{
		startBit = ( msg->readcount - 1 ) * 8 + msg->bit - GENTITYNUM_BITS;
	}

	if ( cl_shownet && ( cl_shownet->current.integer >= 2 || cl_shownet->current.integer == -2 ) )
	{
		print = qtrue;
		Com_Printf( "%3i: playerstate ", msg->readcount );
	}
	else
	{
		print = qfalse;
	}

	numFields = ARRAY_COUNT( playerStateFields );

	for ( i = 0, field = playerStateFields; i < numFields; i++, field++ )
	{
		toF = (int *)( (byte *)to + field->offset );

		if ( !MSG_ReadBits( msg, 1 ) )
		{
			*toF = 0;
		}
		else if ( field->bits == 0 )
		{
			if ( MSG_ReadBits( msg, 1 ) == 0 )
			{
				trunc = MSG_ReadBits( msg, FLOAT_INT_BITS );
				trunc -= FLOAT_INT_BIAS;
				*(float *)toF = trunc;

				if ( print )
				{
					Com_Printf( "%s:%i ", field->name, trunc );
				}
			}
			else
			{
				*toF = MSG_ReadBits( msg, 32 );

				if ( print )
				{
					Com_Printf( "%s:%f ", field->name, *(float *)toF );
				}
			}
		}
		else
		{
			isSigned = field->bits < 0;
			bits = isSigned ? -field->bits : field->bits;
			partialBits = bits & 7;
			value = partialBits ? MSG_ReadBits( msg, partialBits ) : 0;

			for ( j = partialBits; j < bits; j += 8 )
			{
				value |= MSG_ReadByte( msg ) << j;
			}

			if ( isSigned && ( value & ( 1 << ( bits - 1 ) ) ) )
			{
				value |= ~( ( 1 << bits ) - 1 );
			}

			*toF = value;

			if ( print )
			{
				Com_Printf( "%s:%i ", field->name, value );
			}
		}
	}

	if ( MSG_ReadBits( msg, 1 ) )
	{
		LOG( "PS_STATS" );
		bits = MSG_ReadShort( msg );

		for ( i = 0; i < 16; i++ )
		{
			if ( bits & ( 1 << i ) )
			{
				to->stats[i] = MSG_ReadShort( msg );
			}
		}
	}

	if ( MSG_ReadBits( msg, 1 ) )
	{
		for ( j = 0; j < 4; j++ )
		{
			if ( MSG_ReadBits( msg, 1 ) )
			{
				LOG( "PS_AMMO" );
				bits = MSG_ReadShort( msg );

				for ( i = 0; i < 16; i++ )
				{
					if ( bits & ( 1 << i ) )
					{
						to->ammo[16 * j + i] = MSG_ReadShort( msg );
					}
				}
			}
		}
	}

	for ( j = 0; j < 4; j++ )
	{
		if ( MSG_ReadBits( msg, 1 ) )
		{
			LOG( "PS_AMMOCLIP" );
			bits = MSG_ReadShort( msg );

			for ( i = 0; i < 16; i++ )
			{
				if ( bits & ( 1 << i ) )
				{
					to->ammoclip[16 * j + i] = MSG_ReadShort( msg );
				}
			}
		}
	}

	MSG_ReadDeltaHudElems( msg, to->hud.elem, MAX_HUDELEMENTS );

	if ( print )
	{
		if ( !msg->bit )
		{
			endBit = msg->readcount * 8 - GENTITYNUM_BITS;
		}
		else
		{
			endBit = ( msg->readcount - 1 ) * 8 + msg->bit - GENTITYNUM_BITS;
		}

		Com_Printf( " (%i bits)\n", endBit - startBit );
	}
}
