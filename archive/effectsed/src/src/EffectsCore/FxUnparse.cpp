#include "../universal/assertive.h"
#include <string>
#include <stdlib.h>
#include "fx_shared.h"
#include "../universal/q_shared.h"
#include "FxPrimitives.h"

#include "FxTemplate.h"
#include "FxCurve.h"

// External editor/core helpers (CEffectSegment, FxTemplate, MediaStore, FxCurve).

const char *Media_GetName( unsigned int handle );

// Writes an effect back to its text form. The original names are not known: the class and
// method names are ours.
class FxUnparseWriter
{
public:
	FxUnparseWriter( std::string *out );
	virtual ~FxUnparseWriter();
	void WriteIndent();
	void WriteValueTab();
	void WriteSeparator();
	void WriteText( const char *text );
	void WriteNewLine();
	void BeginBlock( const char *name );
	void EndBlock();
	void WriteString( const char *key, const char *value );
	void WriteRange( const char *key, const float *range );
	void WriteRange3( const char *key, const float *rangeX, const float *rangeY, const float *rangeZ );
	void WriteVector( const char *key, const float *vec );
	void WriteInt( const char *key, int value );
	void WriteFloat( const char *key, float value );
	void WriteFlags( const char *key, unsigned int flags, const FxFlagEntry *aFlags, int maskIndex );
	void WriteChannelFlags( const char *key, unsigned int flags );
	void BeginList( const char *name );
	void EndList();
	void WriteLine( const char *text );
	void ClearLineDone();

	std::string *m_pOut;
	int m_nIndent;
	int m_nCurColumn;
	bool m_bLineDone;
};

FxUnparseWriter::~FxUnparseWriter()
{
}

FxUnparseWriter::FxUnparseWriter( std::string *out )
{
	m_pOut = out;
	m_nIndent = 0;
	m_nCurColumn = 0;
	m_bLineDone = false;
}

// not called anywhere
void FxUnparseWriter::ClearLineDone()
{
	m_bLineDone = false;
}

static int FxRange_IsEqual( const FxRange *a, const FxRange *b )
{
	return a->mMin == b->mMin && a->mMax == b->mMax;
}

// Indents a fresh line by one tab per level.
void FxUnparseWriter::WriteIndent()
{
#line 76
	assert( m_nCurColumn == 0 );
	m_pOut->append( m_nIndent, '\t' );
	m_nCurColumn = m_nIndent * 4;
}

// Tabs out to the value column (24), at least one tab.
void FxUnparseWriter::WriteValueTab()
{
	int tabCount;

	tabCount = 24 - m_nCurColumn;
	if ( tabCount <= 0 )
		tabCount = 1;
	tabCount = ( tabCount + 3 ) / 4;
	m_pOut->append( tabCount, '\t' );
	m_nCurColumn = ( m_nCurColumn + tabCount * 4 ) / 4 * 4;
}

// Ends the previous key line, if one is open.
void FxUnparseWriter::WriteSeparator()
{
	if ( m_bLineDone )
		*m_pOut += "\r\n";
}

void FxUnparseWriter::WriteText( const char *text )
{
	*m_pOut += text;
	m_nCurColumn += strlen( text );
}

void FxUnparseWriter::WriteNewLine()
{
	*m_pOut += "\r\n";
	m_nCurColumn = 0;
}

// Opens a group: optional name line, then "{".
void FxUnparseWriter::BeginBlock( const char *name )
{
	WriteSeparator();
	if ( name )
	{
		WriteIndent();
		WriteText( name );
		WriteNewLine();
	}
	WriteIndent();
	WriteText( "{" );
	WriteNewLine();
	m_nIndent++;
	m_bLineDone = false;
}

void FxUnparseWriter::EndBlock()
{
	m_nIndent--;
	WriteIndent();
	WriteText( "}" );
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::WriteString( const char *key, const char *value )
{
	WriteSeparator();
	WriteIndent();
	WriteText( key );
	WriteValueTab();
	*m_pOut += value;
	WriteNewLine();
	m_bLineDone = true;
}

// A range is written as one value when both ends agree.
void FxUnparseWriter::WriteRange( const char *key, const float *range )
{
	WriteSeparator();
	WriteIndent();
	WriteText( key );
	WriteValueTab();
	if ( range[0] == range[1] )
		*m_pOut += va( "%1.4g", range[0] );
	else
		*m_pOut += va( "%1.4g %1.4g", range[0], range[1] );
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::WriteRange3( const char *key, const float *rangeX, const float *rangeY, const float *rangeZ )
{
	WriteSeparator();
	WriteIndent();
	WriteText( key );
	WriteValueTab();
	if ( rangeX[0] == rangeX[1] && rangeY[0] == rangeY[1] && rangeZ[0] == rangeZ[1] )
		*m_pOut += va( "%1.4g %1.4g %1.4g", rangeX[0], rangeY[0], rangeZ[0] );
	else
		*m_pOut += va( "%1.4g %1.4g %1.4g %1.4g %1.4g %1.4g", rangeX[0], rangeY[0], rangeZ[0], rangeX[1], rangeY[1], rangeZ[1] );
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::WriteVector( const char *key, const float *vec )
{
	WriteSeparator();
	WriteIndent();
	WriteText( key );
	WriteValueTab();
	*m_pOut += va( "%1.4g %1.4g %1.4g", vec[0], vec[1], vec[2] );
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::WriteInt( const char *key, int value )
{
	WriteSeparator();
	WriteIndent();
	WriteText( key );
	WriteValueTab();
	*m_pOut += va( "%d", value );
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::WriteFloat( const char *key, float value )
{
	WriteSeparator();
	WriteIndent();
	WriteText( key );
	WriteValueTab();
	*m_pOut += va( "%f", value );
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::WriteFlags( const char *key, unsigned int flags, const FxFlagEntry *aFlags, int maskIndex )
{
	const FxFlagEntry *entry;
	bool any;

#line 237
	assert( aFlags != NULL );
#line 238
	assertMsg( (maskIndex >= 0 && maskIndex < 2), "(maskIndex) = %i", maskIndex );
	unsigned int origFlags = flags;
	any = false;
	entry = aFlags;
	while ( flags && entry->masks[maskIndex] && entry->flag )
	{
		if ( ( entry->masks[maskIndex] & flags ) == entry->masks[maskIndex] )
		{
			any = true;
			flags &= ~entry->masks[maskIndex];
		}
		entry++;
	}
	if ( flags )
		FX_Print( "FxUnparse.cpp is out of date!  Unknown bit for %s\n", key );
	if ( !any )
		return;
	flags = origFlags;
	WriteSeparator();
	WriteIndent();
	WriteText( key );
	WriteValueTab();
	entry = aFlags;
	while ( flags && entry->masks[maskIndex] && entry->flag )
	{
		if ( ( entry->masks[maskIndex] & flags ) == entry->masks[maskIndex] )
		{
			*m_pOut += entry->flag;
			flags &= ~entry->masks[maskIndex];
			if ( flags )
				*m_pOut += ' ';
		}
		entry++;
	}
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::WriteChannelFlags( const char *key, unsigned int flags )
{
	WriteSeparator();
	WriteIndent();
	WriteText( key );
	WriteValueTab();
	if ( flags & FX_RAND )
	{
		flags &= ~FX_RAND;
		*m_pOut += "random";
		if ( flags )
			*m_pOut += ' ';
	}
	if ( flags & FX_LINEAR )
	{
		flags &= ~FX_LINEAR;
		*m_pOut += "linear";
		if ( flags )
			*m_pOut += ' ';
	}
	flags &= FX_CLAMP;
	if ( flags == FX_NONLINEAR )
		*m_pOut += "nonlinear";
	else if ( flags == FX_WAVE )
		*m_pOut += "wave";
	else if ( flags == FX_CLAMP )
		*m_pOut += "clamp";
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::BeginList( const char *name )
{
	WriteSeparator();
	if ( name )
	{
		WriteIndent();
		WriteText( name );
		WriteNewLine();
	}
	WriteIndent();
	WriteText( "[" );
	WriteNewLine();
	m_nIndent++;
	m_bLineDone = false;
}

void FxUnparseWriter::EndList()
{
	m_nIndent--;
	WriteIndent();
	WriteText( "]" );
	WriteNewLine();
	m_bLineDone = true;
}

void FxUnparseWriter::WriteLine( const char *text )
{
	WriteSeparator();
	WriteIndent();
	WriteText( text );
	WriteNewLine();
	m_bLineDone = true;
}

class FxUnparse
{
public:
	FxUnparse( std::string *out );
	virtual ~FxUnparse();
	void UnparseRange( const char *key, const FxRange *range, const FxRange *def );
	void UnparseRange3( const char *key, const FxRange *x, const FxRange *y, const FxRange *z, const FxRange *defX, const FxRange *defY, const FxRange *defZ );
	void UnparseVector( const char *key, const float *vec, const float *def );
	void UnparseChannelFlags( unsigned int flags );
	void UnparseChannel( const char *name, const FxChannel *channel, int dimensions );
	void UnparseMedia( const char *name, const MediaHandles *handles, int mediaType );
	void UnparsePrimitive( const PrimitiveTemplate *prim );

	FxUnparseWriter m_Writer;
	PrimitiveTemplate m_DefaultPrim;
};

FxUnparse::~FxUnparse()
{
}

FxUnparse::FxUnparse( std::string *out ) : m_Writer( out )
{
	memset( &m_DefaultPrim, 0, sizeof( m_DefaultPrim ) );
	m_DefaultPrim.Init();
}

void FxUnparse::UnparseRange( const char *key, const FxRange *range, const FxRange *def )
{
	if ( !FxRange_IsEqual( range, def ) )
		m_Writer.WriteRange( key, &range->mMin );
}

void FxUnparse::UnparseRange3( const char *key, const FxRange *x, const FxRange *y, const FxRange *z, const FxRange *defX, const FxRange *defY, const FxRange *defZ )
{
	if ( !FxRange_IsEqual( x, defX ) || !FxRange_IsEqual( y, defY ) || !FxRange_IsEqual( z, defZ ) )
		m_Writer.WriteRange3( key, &x->mMin, &y->mMin, &z->mMin );
}

void FxUnparse::UnparseVector( const char *key, const float *vec, const float *def )
{
	if ( vec[0] != def[0] || vec[1] != def[1] || vec[2] != def[2] )
		m_Writer.WriteVector( key, vec );
}

void FxUnparse::UnparseChannelFlags( unsigned int flags )
{
	if ( flags )
		m_Writer.WriteChannelFlags( "flags", flags );
}

void FxUnparse::UnparseChannel( const char *name, const FxChannel *channel, int dimensions )
{
	int keyCount;
	int keySize;
	bool hasScale;
	float *keys;
	float *key;
	int returnedKeys;
	int i;
	const char *line;
	float val;

#line 424
	assert( dimensions > 0 );
	keySize = dimensions + 1;
	keyCount = FxCurve_GetKeyCount( channel->curve );
	hasScale = channel->scaleRange.mMin != 1.0f || channel->scaleRange.mMax != 1.0f;
	if ( !keyCount && !hasScale )
		return;
	m_Writer.BeginBlock( name );
	if ( keyCount )
	{
		m_Writer.BeginList( "curve" );
		keys = new float[keyCount * keySize];
		returnedKeys = FxCurve_GetKeys( channel->curve, keys, dimensions, keyCount );
#line 442
		assert( returnedKeys == keyCount );
		for ( int keyIndex = 0; keyIndex != keyCount; keyIndex++ )
		{
			key = keys + keyIndex * keySize;
			line = va( "%1.4g", key[0] );
			for ( i = 0; i != 3; i++ )
			{
				val = i < dimensions ? key[i + 1] : 0.0f;
				line = va( "%s %1.4g", line, val );
			}
			m_Writer.WriteLine( line );
			m_Writer.m_bLineDone = false;
		}
		delete[] keys;
		m_Writer.EndList();
	}
	if ( hasScale )
		m_Writer.WriteRange( "scale", &channel->scaleRange.mMin );
	m_Writer.EndBlock();
}

void FxUnparse::UnparseMedia( const char *name, const MediaHandles *handles, int mediaType )
{
	int i;
	char buf[64];

	if ( !handles->mMediaList.size )
		return;
	m_Writer.BeginList( name );
	for ( i = 0; i < handles->mMediaList.size; i++ )
	{
		if ( mediaType == 2 )
		{
			Com_sprintf( buf, sizeof( buf ), "/fx/%s", handles->mMediaList.elements[i].effect->mEffectName );
			m_Writer.WriteLine( buf );
		}
		else
		{
			m_Writer.WriteLine( Media_GetName( (unsigned int)handles->mMediaList.elements[i].data ) );
		}
		m_Writer.m_bLineDone = false;
	}
	m_Writer.EndList();
}

void FxUnparse::UnparsePrimitive( const PrimitiveTemplate *prim )
{
	unsigned int attrMask;

	m_Writer.BeginBlock( SegmentType_GetPrimName( prim->mType ) );
#line 501
	assert( m_DefaultPrim.mName[0] == '\0' );
	if ( prim->mName[0] )
		m_Writer.WriteString( "name", prim->mName );
	if ( prim->mMaterialImpact[0] )
		m_Writer.WriteString( "materialImpact", prim->mMaterialImpact );
#line 509
	assert( m_DefaultPrim.mAttributeFlags == 0 );
#line 510
	assert( m_DefaultPrim.mSpawnFlags == 0 );
#line 511
	assert( m_DefaultPrim.mGroupFlags == 0 );
	attrMask = FX_GetAttributeFlagMask();
	if ( prim->mAttributeFlags & attrMask )
		m_Writer.WriteFlags( "flags", prim->mAttributeFlags & attrMask, fxAttributeFlags, 0 );
	if ( prim->mSpawnFlags )
		m_Writer.WriteFlags( "spawnFlags", prim->mSpawnFlags, fxSpawnFlags, 1 );
	if ( prim->mNonUniformScale )
		m_Writer.WriteInt( "nonUniformScale", 1 );
	if ( prim->useLength )
		m_Writer.WriteInt( "useLength", 1 );
	UnparseRange( "count", &prim->mSpawnCount, &m_DefaultPrim.mSpawnCount );
	UnparseRange( "life", &prim->mLife, &m_DefaultPrim.mLife );
	UnparseRange( "delay", &prim->mSpawnDelay, &m_DefaultPrim.mSpawnDelay );
	UnparseRange( "spawnRange", &prim->mSpawnRange, &m_DefaultPrim.mSpawnRange );
	if ( prim->mAttributeFlags & FX_USE_PHYSICS )
		UnparseRange( "bounce", &prim->mElasticity, &m_DefaultPrim.mElasticity );
	if ( ( prim->mAttributeFlags & FX_USE_PHYSICS ) && ( prim->mAttributeFlags & FX_USE_BBOX ) )
	{
		UnparseVector( "min", prim->mMin, m_DefaultPrim.mMin );
		UnparseVector( "max", prim->mMax, m_DefaultPrim.mMax );
	}
	UnparseRange3( "origin", &prim->mOrigin1X, &prim->mOrigin1Y, &prim->mOrigin1Z, &m_DefaultPrim.mOrigin1X, &m_DefaultPrim.mOrigin1Y, &m_DefaultPrim.mOrigin1Z );
	UnparseRange3( "origin2", &prim->mOrigin2X, &prim->mOrigin2Y, &prim->mOrigin2Z, &m_DefaultPrim.mOrigin2X, &m_DefaultPrim.mOrigin2Y, &m_DefaultPrim.mOrigin2Z );
	UnparseRange( "radius", &prim->mRadius, &m_DefaultPrim.mRadius );
	UnparseRange( "height", &prim->mHeight, &m_DefaultPrim.mHeight );
	UnparseRange( "wind", &prim->mWindModifier, &m_DefaultPrim.mWindModifier );
	UnparseRange( "rotation", &prim->mRotation, &m_DefaultPrim.mRotation );
	UnparseRange3( "angle", &prim->mAngle1, &prim->mAngle2, &prim->mAngle3, &m_DefaultPrim.mAngle1, &m_DefaultPrim.mAngle2, &m_DefaultPrim.mAngle3 );
	UnparseRange3( "angleDelta", &prim->mAngle1Delta, &prim->mAngle2Delta, &prim->mAngle3Delta, &m_DefaultPrim.mAngle1Delta, &m_DefaultPrim.mAngle2Delta, &m_DefaultPrim.mAngle3Delta );
	UnparseRange( "gravity", &prim->mGravity, &m_DefaultPrim.mGravity );
	UnparseRange( "density", &prim->mDensity, &m_DefaultPrim.mDensity );
	UnparseRange( "variance", &prim->mVariance, &m_DefaultPrim.mVariance );
	if ( prim->mSequenceStartFrameMode != SFM_FIXED_FRAME )
		m_Writer.WriteInt( "sequenceStartFrameMode", prim->mSequenceStartFrameMode );
	if ( prim->mSequenceFixedFrameValue != 1 )
		m_Writer.WriteInt( "sequenceFixedFrameValue", prim->mSequenceFixedFrameValue );
	if ( prim->mSequencePlayRateMode != PRM_FIXED_FPS )
		m_Writer.WriteInt( "sequencePlayRateMode", prim->mSequencePlayRateMode );
	if ( prim->mSequenceFixedFpsValue != 1.0f )
		m_Writer.WriteFloat( "sequenceFixedFpsValue", prim->mSequenceFixedFpsValue );
	if ( prim->mSequenceLoopMode != LM_FOREVER )
		m_Writer.WriteInt( "sequenceLoopMode", prim->mSequenceLoopMode );
	if ( prim->mSequenceLoopTimes != 1 )
		m_Writer.WriteInt( "sequenceLoopTimes", prim->mSequenceLoopTimes );
	if ( prim->spawnFrustumCullRadius != 0.0f )
		m_Writer.WriteFloat( "spawnFrustumCullRadius", prim->spawnFrustumCullRadius );
	UnparseChannel( "rgb", &prim->mFxChannels[FXCHAN_COLOR], 3 );
	UnparseChannel( "rgbRand", &prim->mFxChannels[FXCHAN_COLOR_RAND], 3 );
	UnparseChannel( "alpha", &prim->mFxChannels[FXCHAN_ALPHA], 1 );
	UnparseChannel( "alphaRand", &prim->mFxChannels[FXCHAN_ALPHA_RAND], 1 );
	UnparseChannel( "size", &prim->mFxChannels[FXCHAN_SIZE], 1 );
	UnparseChannel( "sizeRand", &prim->mFxChannels[FXCHAN_SIZE_RAND], 1 );
	UnparseChannel( "size2", &prim->mFxChannels[FXCHAN_SIZE2], 1 );
	UnparseChannel( "size2Rand", &prim->mFxChannels[FXCHAN_SIZE2_RAND], 1 );
	UnparseChannel( "length", &prim->mFxChannels[FXCHAN_LENGTH], 1 );
	UnparseChannel( "lengthRand", &prim->mFxChannels[FXCHAN_LENGTH_RAND], 1 );
	UnparseChannel( "rotationDelta", &prim->mFxChannels[FXCHAN_ROTATION_DELTA], 1 );
	UnparseChannel( "rotationDeltaRand", &prim->mFxChannels[FXCHAN_ROTATION_DELTA_RAND], 1 );
	UnparseChannel( "velocityX", &prim->mFxChannels[FXCHAN_VELOCITY_X], 1 );
	UnparseChannel( "velocityY", &prim->mFxChannels[FXCHAN_VELOCITY_Y], 1 );
	UnparseChannel( "velocityZ", &prim->mFxChannels[FXCHAN_VELOCITY_Z], 1 );
	UnparseChannel( "velocityXRand", &prim->mFxChannels[FXCHAN_VELOCITY_X_RAND], 1 );
	UnparseChannel( "velocityYRand", &prim->mFxChannels[FXCHAN_VELOCITY_Y_RAND], 1 );
	UnparseChannel( "velocityZRand", &prim->mFxChannels[FXCHAN_VELOCITY_Z_RAND], 1 );
	UnparseChannel( "velocity2X", &prim->mFxChannels[FXCHAN_VELOCITY2_X], 1 );
	UnparseChannel( "velocity2Y", &prim->mFxChannels[FXCHAN_VELOCITY2_Y], 1 );
	UnparseChannel( "velocity2Z", &prim->mFxChannels[FXCHAN_VELOCITY2_Z], 1 );
	UnparseChannel( "velocity2XRand", &prim->mFxChannels[FXCHAN_VELOCITY2_X_RAND], 1 );
	UnparseChannel( "velocity2YRand", &prim->mFxChannels[FXCHAN_VELOCITY2_Y_RAND], 1 );
	UnparseChannel( "velocity2ZRand", &prim->mFxChannels[FXCHAN_VELOCITY2_Z_RAND], 1 );
#line 600
	assert( !m_DefaultPrim.mMediaHandles.GetHandleArray().size );
#line 601
	assert( !m_DefaultPrim.mImpactFxHandles.GetHandleArray().size );
#line 602
	assert( !m_DefaultPrim.mDeathFxHandles.GetHandleArray().size );
#line 603
	assert( !m_DefaultPrim.mEmitterFxHandles.GetHandleArray().size );
#line 604
	assert( !m_DefaultPrim.mPlayFxHandles.GetHandleArray().size );
	if ( prim->mType == PT_EMITTER )
		UnparseMedia( "models", &prim->mMediaHandles, 1 );
	else
		UnparseMedia( "shaders", &prim->mMediaHandles, 0 );
	if ( prim->mType == PT_LINE || ( ( prim->mAttributeFlags & FX_IMPACT_FX ) && ( prim->mAttributeFlags & FX_USE_PHYSICS ) ) )
		UnparseMedia( "impactfx", &prim->mImpactFxHandles, 2 );
	if ( prim->mAttributeFlags & FX_DEATH_FX )
		UnparseMedia( "deathfx", &prim->mDeathFxHandles, 2 );
	if ( prim->mAttributeFlags & FX_EMIT_FX )
		UnparseMedia( "emitfx", &prim->mEmitterFxHandles, 2 );
	UnparseMedia( "playfx", &prim->mPlayFxHandles, 2 );
	m_Writer.EndBlock();
}

void FX_UnparseEffect( const EffectTemplate *fx, std::string *out )
{
	FxUnparse unparse( out );
	int i;

#line 639
	assert( fx );
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
#line 643
		assert( fx->mPrimitives[i] != NULL );
		unparse.UnparsePrimitive( fx->mPrimitives[i] );
	}
}
