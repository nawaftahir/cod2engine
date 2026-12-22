#pragma once

#include <xstring>

class CEffectSegment;

// Material shown by the media browser preview.
struct PreviewMaterial
{
	int handle;
};

// Playback of the edited effect. Method names are ours.
class IEffectPlay
{
public:
	virtual ~IEffectPlay() {}
	virtual void LoadSettings() = 0;
	virtual void Clear() = 0;
	virtual void AddSegmentType( int segType ) = 0;
	virtual void AddSegment( CEffectSegment *seg ) = 0;
	virtual void RemoveSegment( CEffectSegment *seg ) = 0;
	virtual bool LoadEffect( const char *name ) = 0;
	virtual void Unparse( std::string *out ) = 0;
	virtual void PreReload() = 0;
	virtual void PostReload() = 0;
	virtual int GetAxis() = 0;
	virtual void SetAxis( int axis ) = 0;
	virtual bool HasSegments() = 0;
	virtual bool IsPlaying() = 0;
	virtual bool CanPlay() = 0;
	virtual bool IsPaused() = 0;
	virtual bool IsActive() = 0;
	virtual void TogglePlay() = 0;
	virtual void TogglePause() = 0;
	virtual void Stop() = 0;
	virtual void SetExternalPause( bool b ) = 0;
	virtual int GetRepeatMode() = 0;
	virtual void SetRepeatMode( int mode ) = 0;
	virtual float GetRepeatRate() = 0;
	virtual void SetRepeatRate( float rate ) = 0;
	virtual float GetPlayDuration() = 0;
	virtual void SetPlayDuration( float dur ) = 0;
	virtual bool GetPerframeRespawn() = 0;
	virtual void SetPerframeRespawn( bool b ) = 0;
	virtual bool GetAnimateSpawnPoint() = 0;
	virtual void SetAnimateSpawnPoint( bool b ) = 0;
	virtual void GetSpawnOrigin( float *x, float *y, float *z ) = 0;
	virtual void SetSpawnOrigin( float x, float y, float z ) = 0;
	virtual void GetSpawnVelocity( float *x, float *y, float *z ) = 0;
	virtual void SetSpawnVelocity( float x, float y, float z ) = 0;
	virtual float GetSpawnResetDuration() = 0;
	virtual void SetSpawnResetDuration( float dur ) = 0;
	virtual float GetTimeScale() = 0;
	virtual void SetTimeScale( float scale ) = 0;
	virtual bool IsPreviewing() = 0;
	virtual void SetPreviewing( bool b ) = 0;
	virtual void SetPreviewMaterial( int v ) = 0;
	virtual PreviewMaterial GetPreviewMaterial() = 0;
	virtual void ResetTick() = 0;
	virtual void Tick() = 0;
	virtual bool CheckValid() = 0;
	virtual void SetFlag( int b ) = 0;
};

IEffectPlay *GetEffectPlay();
