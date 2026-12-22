#pragma once

struct EffectTemplate;
struct PrimitiveTemplate;

struct SegmentTypeInfo_t
{
	const char *name;
	const char *description;
	unsigned int pageMask; // property pages shown for this type
};

// One primitive of the edited effect. Method names are ours.
class CEffectSegment
{
public:
	virtual ~CEffectSegment() {}
	virtual void RemoveFromEffect( EffectTemplate *fx ) = 0;
	virtual int GetId() = 0;
	virtual const char *GetName() = 0;
	virtual int GetType() = 0;
	virtual const char *GetDelayString() = 0;
	virtual const char *GetLifeString() = 0;
	virtual float GetAvgDelay() = 0;
	virtual float GetAvgLife() = 0;
	virtual bool IsEnabled() = 0;
	virtual void SetName( const char *name ) = 0;
	virtual void SetEnabled( bool b ) = 0;
	virtual PrimitiveTemplate *GetPrim() = 0;
};

const SegmentTypeInfo_t *SegmentType_GetInfo( int segType );

void CEffectSegment_ResetIds();
