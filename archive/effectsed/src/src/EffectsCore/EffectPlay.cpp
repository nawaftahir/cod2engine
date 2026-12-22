#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <list>
#include <string>
#include "../qcommon/qcommon.h"
#include "../universal/com_math.h"
#include "FxScheduler.h"
#include "CEffectSegment.h"
#include "EffectPlay.h"

// Editor/engine hooks
void Editor_SegmentAdded( CEffectSegment *seg, bool select );
void Editor_SegmentRemoved( CEffectSegment *seg );
void Registry_GetBool( const char *name, char *val );
void Registry_GetInt( const char *name, int *val );
void Registry_SetBool( const char *name, char val );
void Registry_SetInt( const char *name, int val );
void Registry_SetFloat( const char *name, float val );
void Registry_GetFloat( const char *name, float *val );
void Gfx_InitMarks();
void Gfx_UpdateScene( bool paused, int time );
void Gfx_BeginFrame();
void Gfx_RenderFrame();
#include "FxUtil.h"
#include "FxTemplate.h"
#include "FxUnparse.h"

#include "../cgame/cg_local.h"

// MainFrm.cpp
extern const char *g_regPlaybackDefaultRepeat;
extern bool g_playbackDefaultRepeat;

static vec3_t s_playAxes[3] =
{
	{ 0.0f, 0.0f, 1.0f },
	{ 1.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, -1.0f }
};

extern const char *const s_regAxis = "EffectPlay Axis";
extern const char *const s_regTimeScale = "EffectPlay TimeScale";
extern const char *const s_regRepeat = "EffectPlay Repeat";
extern const char *const s_regRepeatRate = "EffectPlay RepeatRate";
extern const char *const s_regPlayDuration = "EffectPlay PlayDuration";
extern const char *const s_regPerframeRespawn = "EffectPlay PerframeRespawn";
extern const char *const s_regAnimateSpawnPoint = "EffectPlay AnimateSpawnPoint";
extern const char *const s_regSpawnVelocityX = "EffectPlay SpawnVelocityX";
extern const char *const s_regSpawnVelocityY = "EffectPlay SpawnVelocityY";
extern const char *const s_regSpawnVelocityZ = "EffectPlay SpawnVelocityZ";
extern const char *const s_regSpawnResetDuration = "EffectPlay SpawnResetDuration";

class EffectPlay : public IEffectPlay
{
public:
	virtual void Clear()
	{
		std::list<CEffectSegment *>::iterator it;

		for ( it = m_segments.begin(); it != m_segments.end(); ++it )
		{
			Editor_SegmentRemoved( *it );
			delete *it;
		}
		m_segments.clear();
		m_hasEffect = false;
		m_playing = false;
		m_paused = false;
		FX_Free( true );
		FX_Init( true );
		CEffectSegment_ResetIds();
		m_lastTick = GetTickCount();
		m_simTime = 0;
		Gfx_InitMarks();
	}

	virtual ~EffectPlay()
	{
		Clear();
	}

	virtual void LoadSettings()
	{
		int axis;
		int repeat;

		axis = m_axis;
		Registry_GetInt( s_regAxis, &axis );
		if ( axis == 0 || axis == 1 || axis == 2 )
			m_axis = axis;
		else
			Registry_SetInt( s_regAxis, m_axis );

		Registry_GetFloat( s_regTimeScale, &m_timeScale );

		repeat = m_repeatMode;
		Registry_GetInt( s_regRepeat, &repeat );
		if ( repeat == 0 || repeat == 1 || repeat == 2 )
			m_repeatMode = repeat;
		else
			Registry_SetInt( s_regRepeat, m_repeatMode );

		Registry_GetBool( g_regPlaybackDefaultRepeat, (char *)&g_playbackDefaultRepeat );
		if ( g_playbackDefaultRepeat )
			m_repeatRate = 0.3f;
		else
			Registry_GetFloat( s_regRepeatRate, &m_repeatRate );

		Registry_GetFloat( s_regPlayDuration, &m_playDuration );
		Registry_GetBool( s_regPerframeRespawn, (char *)&m_perframeRespawn );
		Registry_GetBool( s_regAnimateSpawnPoint, (char *)&m_animateSpawnPoint );
		Registry_GetFloat( s_regSpawnVelocityX, &m_spawnVelocity[0] );
		Registry_GetFloat( s_regSpawnVelocityY, &m_spawnVelocity[1] );
		Registry_GetFloat( s_regSpawnVelocityZ, &m_spawnVelocity[2] );
		Registry_GetFloat( s_regSpawnResetDuration, &m_spawnResetDuration );
	}

	virtual void Unparse( std::string *out )
	{
		if ( m_hasEffect )
			FX_UnparseEffect( m_effect, out );
	}

	virtual void PreReload()
	{
		if ( m_hasEffect )
		{
			FX_Reset();
			Gfx_InitMarks();
			theFxScheduler->SaveMediaNames( m_effect );
		}
		else
		{
			Clear();
		}
	}

	virtual void PostReload()
	{
		if ( m_hasEffect )
			theFxScheduler->ReloadMedia( m_effect );
	}

	virtual int GetAxis()
	{
		return m_axis;
	}

	virtual void SetAxis( int axis )
	{
		m_axis = axis;
		Registry_SetInt( s_regAxis, axis );
	}

	virtual bool IsPlaying()
	{
		return m_playing;
	}

	virtual bool CanPlay()
	{
		return HasSegments() || IsActive();
	}

	virtual bool IsPaused()
	{
		DWORD pid;

		if ( m_paused || m_extPaused )
			return true;
		GetWindowThreadProcessId( GetForegroundWindow(), &pid );
		return pid != GetCurrentProcessId();
	}

	virtual bool IsActive()
	{
		return m_playing || FX_EffectsActive();
	}

	virtual void TogglePlay()
	{
		if ( m_playing )
		{
			m_playing = false;
			return;
		}
		if ( HasSegments() )
		{
			m_curSpawnOrigin[0] = m_spawnOrigin[0];
			m_curSpawnOrigin[1] = m_spawnOrigin[1];
			m_curSpawnOrigin[2] = m_spawnOrigin[2];
			theFxScheduler->PlayEffect( m_effect, m_curSpawnOrigin, s_playAxes[m_axis] );
			m_playing = m_repeatMode != 0;
			m_repeatTimer = I_fround( m_repeatRate * 1000.0f );
			m_playTimer = I_fround( m_playDuration * 1000.0f );
			m_spawnResetTimer = I_fround( m_spawnResetDuration * 1000.0f );
		}
	}

	virtual void TogglePause()
	{
		m_paused = !m_paused;
	}

	virtual void Stop()
	{
		m_playing = false;
		m_paused = false;
		FX_Reset();
		Gfx_InitMarks();
	}

	virtual void SetExternalPause( bool b )
	{
		m_extPaused = b;
	}

	virtual int GetRepeatMode()
	{
		return m_repeatMode;
	}

	virtual void SetRepeatMode( int mode )
	{
		m_repeatMode = mode;
		Registry_SetInt( s_regRepeat, mode );
		if ( mode == 0 )
			m_playing = false;
	}

	virtual float GetRepeatRate()
	{
		return m_repeatRate;
	}

	virtual void SetRepeatRate( float rate )
	{
		if ( rate > 0.0f )
		{
			Registry_SetFloat( s_regRepeatRate, m_repeatRate );
			m_repeatRate = rate;
		}
	}

	virtual float GetPlayDuration()
	{
		return m_playDuration;
	}

	virtual void SetPlayDuration( float dur )
	{
		float delta;
		unsigned int sub;

		if ( dur > 0.0f )
		{
			delta = dur - m_playDuration;
			m_playDuration = dur;
			Registry_SetFloat( s_regPlayDuration, dur );
			if ( m_playing )
			{
				if ( delta >= 0.0f )
				{
					m_playTimer += I_fround( delta * 1000.0f );
				}
				else
				{
					sub = I_fround( delta * -1000.0f );
					if ( sub >= m_playTimer )
					{
						m_playTimer = 0;
						if ( m_repeatMode == 2 )
							m_playing = false;
					}
					else
					{
						m_playTimer -= sub;
					}
				}
			}
		}
	}

	virtual bool GetPerframeRespawn()
	{
		return m_perframeRespawn;
	}

	virtual void SetPerframeRespawn( bool b )
	{
		m_perframeRespawn = b;
		Registry_SetBool( s_regPerframeRespawn, b );
	}

	virtual bool GetAnimateSpawnPoint()
	{
		return m_animateSpawnPoint;
	}

	virtual void SetAnimateSpawnPoint( bool b )
	{
		m_animateSpawnPoint = b;
		Registry_SetBool( s_regAnimateSpawnPoint, b );
	}

	virtual void GetSpawnVelocity( float *x, float *y, float *z )
	{
		*x = m_spawnVelocity[0];
		*y = m_spawnVelocity[1];
		*z = m_spawnVelocity[2];
	}

	virtual void GetSpawnOrigin( float *x, float *y, float *z )
	{
		*x = m_spawnOrigin[0];
		*y = m_spawnOrigin[1];
		*z = m_spawnOrigin[2];
	}

	virtual void SetSpawnOrigin( float x, float y, float z )
	{
		m_spawnOrigin[0] = x;
		m_spawnOrigin[1] = y;
		m_spawnOrigin[2] = z;
	}

	virtual void SetSpawnVelocity( float x, float y, float z )
	{
		m_spawnVelocity[0] = x;
		m_spawnVelocity[1] = y;
		m_spawnVelocity[2] = z;
		Registry_SetFloat( s_regSpawnVelocityX, x );
		Registry_SetFloat( s_regSpawnVelocityY, m_spawnVelocity[1] );
		Registry_SetFloat( s_regSpawnVelocityZ, m_spawnVelocity[2] );
	}

	virtual float GetSpawnResetDuration()
	{
		return m_spawnResetDuration;
	}

	virtual void SetSpawnResetDuration( float dur )
	{
		float delta;
		unsigned int sub;

		if ( dur > 0.0f )
		{
			delta = dur - m_spawnResetDuration;
			m_spawnResetDuration = dur;
			Registry_SetFloat( s_regSpawnResetDuration, dur );
			if ( m_playing )
			{
				if ( delta >= 0.0f )
				{
					m_spawnResetTimer += I_fround( delta * 1000.0f );
				}
				else
				{
					sub = I_fround( delta * -1000.0f );
					if ( sub >= m_spawnResetTimer )
						m_spawnResetTimer = 0;
					else
						m_spawnResetTimer -= sub;
				}
			}
		}
	}

	virtual float GetTimeScale()
	{
		return m_timeScale;
	}

	virtual bool IsPreviewing()
	{
		return m_previewing;
	}

	virtual void SetPreviewing( bool b )
	{
		m_previewing = b;
	}

	virtual void SetPreviewMaterial( int v )
	{
		m_previewMaterial.handle = v;
	}

	virtual PreviewMaterial GetPreviewMaterial()
	{
		return m_previewMaterial;
	}

	virtual void SetTimeScale( float scale )
	{
		if ( scale > 0.0f )
		{
			m_timeScale = scale;
			Registry_SetFloat( s_regTimeScale, scale );
		}
	}

	virtual void ResetTick()
	{
		m_lastTick = GetTickCount();
	}

	virtual void AdvanceSpawn( unsigned int dt )
	{
		unsigned int elapsed;
		float secs;

		if ( !m_animateSpawnPoint )
		{
			m_curSpawnOrigin[0] = m_spawnOrigin[0];
			m_curSpawnOrigin[1] = m_spawnOrigin[1];
			m_curSpawnOrigin[2] = m_spawnOrigin[2];
			return;
		}
		elapsed = 0;
		while ( m_spawnResetTimer <= dt )
		{
			m_curSpawnOrigin[0] = m_spawnOrigin[1];
			m_curSpawnOrigin[1] = m_spawnOrigin[2];
			m_curSpawnOrigin[2] = m_spawnResetDuration;
			elapsed = m_spawnResetTimer;
			m_spawnResetTimer += I_fround( m_spawnResetDuration * 1000.0f );
		}
		secs = (float)(dt - elapsed) * 0.001f;
		m_spawnResetTimer -= dt;
		m_curSpawnOrigin[0] += secs * m_spawnVelocity[0];
		m_curSpawnOrigin[1] += secs * m_spawnVelocity[1];
		m_curSpawnOrigin[2] += secs * m_spawnVelocity[2];
	}

	virtual void Tick()
	{
		DWORD now;
		unsigned int dt;
		unsigned int elapsed;

		now = GetTickCount();
		Gfx_BeginFrame();
		if ( !IsPaused() )
		{
			dt = I_fround( (float)(now - m_lastTick) * m_timeScale );
			m_simTime += dt;
			cg->clientFrame++;
			theFxHelper->AdjustTime( m_simTime );
			theFxHelper->AdjustCamera( &cg->refdef, 0.0f );
			Gfx_UpdateScene( false, theFxHelper->mTime );
			if ( m_playing )
			{
				if ( m_perframeRespawn )
				{
					AdvanceSpawn( dt );
					theFxScheduler->PlayEffect( m_effect, m_curSpawnOrigin, s_playAxes[m_axis] );
				}
				else
				{
					elapsed = 0;
					while ( m_repeatTimer <= dt && ( m_playTimer > m_repeatTimer || m_repeatMode != 2 ) )
					{
						AdvanceSpawn( m_repeatTimer - elapsed );
						elapsed = m_repeatTimer;
						theFxScheduler->PlayEffect( m_effect, m_curSpawnOrigin, s_playAxes[m_axis] );
						m_repeatTimer += I_fround( m_repeatRate * 1000.0f );
					}
					AdvanceSpawn( dt - elapsed );
					m_repeatTimer -= dt;
				}
				if ( m_playTimer <= dt )
				{
					if ( m_repeatMode == 2 )
						m_playing = false;
					else
						m_playTimer = 0;
				}
				else
				{
					m_playTimer -= dt;
				}
			}
			if ( !m_previewing )
			{
				CG_AddMarks();
				FX_DrawScheduledEffects();
				Gfx_RenderFrame();
				m_lastTick = now;
				return;
			}
		}
		else if ( !m_previewing )
		{
			Gfx_UpdateScene( true, theFxHelper->mTime );
			CG_AddMarks();
			privateEffectActiveCountBolt = effectActiveCountBolt;
			privateEffectActiveCountNonBolt = effectActiveCountNonBolt;
			FX_DrawAll();
		}
		Gfx_RenderFrame();
		m_lastTick = now;
	}

	virtual bool CheckValid()
	{
		if ( !m_hasEffect )
			return false;
		return theFxScheduler->HasDepthHack( m_effect );
	}

	virtual void SetFlag( BOOL b )
	{
		if ( m_hasEffect )
			theFxScheduler->SetDepthHack( m_effect, b != 0 );
	}

	virtual void AddSegmentType( int segType )
	{
		if ( !m_hasEffect )
		{
			m_effect = theFxScheduler->CreateUntitledEffect();
			if ( !m_effect )
				return;
			m_hasEffect = true;
		}
		theFxScheduler->AddPrimitive( m_effect, SegmentType_GetPrimType( segType ) );
		if ( m_hasEffect )
			theFxScheduler->SyncDepthHack( m_effect );
	}

	virtual bool LoadEffect( const char *name )
	{
		m_effect = FX_RegisterEffect( name );
		theFxScheduler->AddEditorSegments( m_effect );
		if ( m_effect )
		{
			m_hasEffect = true;
			theFxScheduler->SyncDepthHack( m_effect );
			return true;
		}
		return false;
	}

	virtual bool HasSegments()
	{
		return m_hasEffect && m_segments.size() != 0;
	}

	virtual void RemoveSegment( CEffectSegment *seg )
	{
		Editor_SegmentRemoved( seg );
		m_segments.remove( seg );
		seg->RemoveFromEffect( m_effect );
		delete seg;
		if ( !HasSegments() )
			m_playing = false;
	}

	EffectPlay()
	{
		m_axis = 0;
		m_timeScale = 1.0f;
		m_paused = false;
		m_extPaused = false;
		m_hasEffect = false;
		m_repeatMode = 0;
		m_playing = false;
		m_repeatRate = 0.5f;
		m_playDuration = 2.0f;
		m_perframeRespawn = false;
		m_animateSpawnPoint = false;
		VectorClear( m_spawnOrigin );
		m_spawnVelocity[0] = 0.0f;
		m_spawnVelocity[1] = 0.0f;
		m_spawnVelocity[2] = 0.0f;
		m_spawnResetDuration = 1.0f;
		m_previewing = false;
		m_previewMaterial.handle = 0;
		FX_Init( true );
		m_lastTick = GetTickCount();
		m_simTime = 0;
	}

	virtual void AddSegment( CEffectSegment *seg )
	{
		m_segments.push_back( seg );
		Editor_SegmentAdded( seg, true );
	}

	int m_axis;
	float m_timeScale;
	bool m_paused;
	bool m_extPaused;
	std::list<CEffectSegment *> m_segments;
	int m_repeatMode;
	bool m_playing;
	float m_repeatRate;
	float m_playDuration;
	bool m_perframeRespawn;
	unsigned int m_repeatTimer;
	unsigned int m_playTimer;
	bool m_animateSpawnPoint;
	vec3_t m_spawnVelocity;
	vec3_t m_spawnOrigin;
	float m_spawnResetDuration;
	vec3_t m_curSpawnOrigin;
	unsigned int m_spawnResetTimer;
	EffectTemplate *m_effect;
	bool m_hasEffect;
	DWORD m_lastTick;
	unsigned int m_simTime;
	bool m_previewing;
	PreviewMaterial m_previewMaterial;
};

IEffectPlay *GetEffectPlay()
{
	static EffectPlay s_effectPlay;
	return &s_effectPlay;
}
