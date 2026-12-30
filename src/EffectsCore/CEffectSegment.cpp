#include <string.h>
#include <string>
#include "../qcommon/qcommon.h"
#include "../universal/assertive.h"
#include "FxScheduler.h"
#include "CEffectSegment.h"
#include "EffectPlay.h"

struct SegmentTypeRow
{
	int segType;
	PrimType primType;
	const char *name;
	const char *description;
	unsigned int pageMask;
};

static SegmentTypeRow s_segmentTypes[] =
{
	{ 0, PT_PARTICLE, "Particle", "Moving sprite that always faces the camera.", 0x107d },
	{ 6, PT_FXRUNNER, "FxRunner", "Stationary source for spawning other effects.", 0x0405 },
	{ 7, PT_EMITTER, "Emitter", "Moving object with optional attached model, optionally emitting other effects.", 0x01bd },
	{ 3, PT_LINE, "Line", "Stationary line with specified or traced endpoint, optionally spawning effect at endpoint.", 0x1047 },
	{ 4, PT_TAIL, "Tail", "Moving object with line trailing behind.", 0x107d },
	{ 2, PT_DECAL, "Decal", "Projected impact mark.", 0x1045 },
	{ 1, PT_ORIENTEDPARTICLE, "OrientedParticle", "Moving sprite that can be oriented in any direction.", 0x107d },
	{ 8, PT_LIGHT, "Light", "Dynamic light that projects onto the world surrounding the light.", 0x1045 },
	{ 5, PT_CYLINDER, "Cylinder", "Stationary cylinder with variable size and length.", 0x1045 },
	{ 9, PT_CAMERASHAKE, "CameraShake", "Explosion or earthquake effect.", 0x0805 },
	{ 10, PT_SCREENFLASH, "Flash", "Full screen flash effect that attenuates based on view angles to flash and distance to flash.", 0x1045 },
	{ 11, PT_CLOUD, "Cloud", "Cloud of particles.", 0x105d },
	{ -1, PT_NONE, "Unknown", "Unknown", 1 }
};

const SegmentTypeInfo_t *SegmentType_GetInfo( int segType )
{
	int i;

	for ( i = 0; s_segmentTypes[i].segType != -1; i++ )
	{
		if ( s_segmentTypes[i].segType == segType )
			return (const SegmentTypeInfo_t *)&s_segmentTypes[i].name;
	}
#line 46
	assert( 0 );
	return (const SegmentTypeInfo_t *)&s_segmentTypes[i].name;
}

static const SegmentTypeRow *SegmentType_FindPrimType( PrimType primType )
{
	int i;

	for ( i = 0; s_segmentTypes[i].segType != -1; i++ )
	{
		if ( s_segmentTypes[i].primType == primType )
			return &s_segmentTypes[i];
	}
#line 63
	assert( 0 );
	return &s_segmentTypes[i];
}

const char *SegmentType_GetPrimName( PrimType primType )
{
	return SegmentType_FindPrimType( primType )->name;
}

PrimType SegmentType_GetPrimType( int segType )
{
	int i;

	for ( i = 0; s_segmentTypes[i].segType != -1; i++ )
	{
		if ( s_segmentTypes[i].segType == segType )
			return s_segmentTypes[i].primType;
	}
#line 85
	assert( 0 );
	return s_segmentTypes[i].primType;
}

int s_nextSegId;

void CEffectSegment_ResetIds()
{
	s_nextSegId = 0;
}

class CEffectSegmentImpl : public CEffectSegment
{
public:
	CEffectSegmentImpl( PrimitiveTemplate *prim )
	{
		const SegmentTypeRow *row = SegmentType_FindPrimType( prim->mType );
		m_prim = prim;
		m_segType = row->segType;
		m_id = s_nextSegId++;
		if ( prim->mName[0] == '\0' )
			m_name = va( "Unnamed %s %d", row->name, m_id );
		else
			m_name = prim->mName;
	}
	virtual ~CEffectSegmentImpl() {}
	virtual void RemoveFromEffect( EffectTemplate *fx )
	{
		theFxScheduler->RemovePrimitive( fx, m_prim );
	}
	virtual int GetId()
	{
		return m_id;
	}
	virtual const char *GetName()
	{
		return m_name.c_str();
	}
	virtual int GetType()
	{
		return m_segType;
	}
	virtual const char *GetDelayString()
	{
		float min = m_prim->mSpawnDelay.mMin;
		float max = m_prim->mSpawnDelay.mMax;
	
		if ( min == max )
			return va( "%4.2f", min );
		return va( "%4.2f - %4.2f", min, max );
	}
	virtual const char *GetLifeString()
	{
		float min = m_prim->mSpawnCount.mMin;
		float max = m_prim->mSpawnCount.mMax;
	
		if ( min == max )
			return va( "%4.2f", min );
		return va( "%4.2f - %4.2f", min, max );
	}
	virtual float GetAvgDelay()
	{
		return m_prim->mSpawnDelay.GetValPct( 0.5f );
	}
	virtual float GetAvgLife()
	{
		return m_prim->mSpawnCount.GetValPct( 0.5f );
	}
	virtual bool IsEnabled()
	{
		return m_prim->mEnabled;
	}
	virtual void SetName( const char *name )
	{
		strncpy( m_prim->mName, name, 32 );
		m_prim->mName[31] = '\0';
		m_name = m_prim->mName;
	}
	virtual void SetEnabled( bool b )
	{
		m_prim->mEnabled = b;
	}
	virtual PrimitiveTemplate *GetPrim()
	{
		return m_prim;
	}

	PrimitiveTemplate *m_prim;
	std::string m_name;
	int m_id;
	int m_segType;
};

void CEffectSegment_Create( PrimitiveTemplate *prim )
{
	if ( prim )
		GetEffectPlay()->AddSegment( new CEffectSegmentImpl( prim ) );
}
