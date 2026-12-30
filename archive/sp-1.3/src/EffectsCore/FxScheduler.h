#pragma once

#include "FxPrimitives.h"

class FxArchive;

extern "C" void *Z_MallocInternal( int size );
extern "C" void Z_FreeInternal( void *ptr );

// An effect primitive whose spawn delay has not yet elapsed.
struct ScheduledEffect
{
	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

#ifndef EFFECTSED
	void Archive( FxArchive *arch );

#endif
	const EffectTemplate *mFx;
	int mPrimIndex;
	int mStartTime;
	FxBoltInfo mBolt;
	vec3_t mOrigin;
	vec3_t mAxis[3];
#ifndef COD2SP
#ifndef EFFECTSED
	int mSeed;
#endif
#endif // COD2SP
	int mIndexInBatch;
	ScheduledEffect *mScheduledNext;

	static FxMemMgr<ScheduledEffect> gmMemMgr;
};

struct FxScheduler
{
	static void *operator new( unsigned int size )
	{
		return Z_MallocInternal( sizeof( FxScheduler ) );
	}

	static void operator delete( void *p )
	{
		Z_FreeInternal( p );
	}

#ifdef EFFECTSED
	void SetLimitWarned()
	{
		mLimitWarned = true;
	}

	bool WasLimitWarned() const
	{
		return mLimitWarned;
	}
#endif

	FxScheduler();
#ifndef EFFECTSED
	void Archive( FxArchive *arch );
#endif
	void Clean( bool bRemoveTemplates, const EffectTemplate *fxToPreserve );
	void PlayEffect( const EffectTemplate *fx, const vec3_t origin, const vec3_t forward );
	void PlayEffect( const EffectTemplate *fx, const vec3_t origin, const vec3_t axis[3], const FxBoltInfo *bolt );
#ifdef EFFECTSED
	void AddEditorSegments( EffectTemplate *fx );
	void AddPrimitive( EffectTemplate *fx, PrimType type );
	void SyncDepthHack( EffectTemplate *fx );
	bool HasDepthHack( EffectTemplate *fx );
	void SetDepthHack( EffectTemplate *fx, bool flag );
	void RemovePrimitive( EffectTemplate *fx, PrimitiveTemplate *prim );
	void ReloadMedia( EffectTemplate *fx );
	void SaveMediaNames( EffectTemplate *fx );
	EffectTemplate *CreateUntitledEffect();
#endif
	void PlayEffect( const EffectTemplate *fx, const vec3_t origin );
	void PlayEffect( const EffectTemplate *fx, const vec3_t origin, const vec3_t forward, const vec3_t up );
	float GetEffectLength( const EffectTemplate *fx );
	void GetDecalColor( const PrimitiveTemplate *primTemp, vec3_t rgb );
	float GetDecalAlpha( const PrimitiveTemplate *primTemp );
	float GetDecalSize( const PrimitiveTemplate *primTemp );
	void CreateDecalEffect( const PrimitiveTemplate *primTemp, const vec3_t origin, const vec3_t axis[3] );
	void CreateEffect( const EffectTemplate *fx, const PrimitiveTemplate *primTemp, const FxBoltInfo *bolt, const vec3_t origin, const vec3_t axis[3], int lateTime, int indexInBatch );

#ifdef EFFECTSED
	bool mLimitWarned; // Original name unknown.
#else
#ifndef COD2SP
	int mSeed;
#endif // COD2SP
#endif
	ScheduledEffect *mScheduledHead;
	int mScheduledCount;
};

extern FxScheduler *theFxScheduler;

struct EffectTemplate;
class GenericParser2;

EffectTemplate *FX_RegisterEffect( const char *fileName );
EffectTemplate *FX_ParseEffect( class GenericParser2 *parser, const char *name );
void FX_CleanTemplate( EffectTemplate *fx );
#ifdef EFFECTSED
void *FX_AllocMem( int size );
void FX_FreeMem( void *ptr );
#else
void FX_CreateDefaultEffect();
#endif
EffectTemplate *FX_TryRegisterEffect( const char *name );
extern FxScheduler *fxSchedulers[1];
extern EffectTemplate *defaultEffect;
void FX_InitTemplates();
