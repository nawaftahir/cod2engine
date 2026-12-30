#include "../qcommon/qcommon.h"
#include "FxScheduler.h"

volatile qboolean fx_camera_valid;
int marker_Fxexport;
// Unused; original name unknown.
int fxExportPad4, fxExportPad5, fxExportPad6, fxExportPad8;

extern int effectActiveCountBolt;
extern int effectActiveCountNonBolt;
extern int privateEffectActiveCountBolt;
extern int privateEffectActiveCountNonBolt;

DObj *Com_GetClientDObj( int handle, int localClientNum );
#ifdef DEDICATED
int Net_LocalClientNum();
#else
#ifdef COD2SP
inline int Net_LocalClientNum()
{
	return 0;
}
#else // !COD2SP
#define Net_LocalClientNum() 0
#endif // COD2SP
#endif
int DObjGetBoneIndex( const DObj *obj, unsigned int boneName );
int FX_Init( bool rendererExists );
void FX_Free( bool bRemoveTemplates );

// There is only one scheduler. Original name unknown.
#ifdef COD2SP
void FX_SwitchToScheduler( int index )
#else // !COD2SP
static void FX_SwitchToScheduler( int index )
#endif // COD2SP
{
}

#ifndef COD2SP
void Server_SwitchToValidFxScheduler()
{
	int i;

	for ( i = 0; i < 1; i++ )
	{
		if ( fxSchedulers[i] )
		{
			FX_SwitchToScheduler(i);
			return;
		}
	}
}
#endif // COD2SP

int FX_GetBoneIndex( int entNum, unsigned int bone )
{
	DObj *pObj;

	pObj = Com_GetClientDObj(entNum, Net_LocalClientNum());
	if ( !pObj )
		return -1;
	return DObjGetBoneIndex(pObj, bone);
}

void FX_PlaySimpleEffect( const EffectTemplate *fx, const float *org )
{
	theFxScheduler->PlayEffect(fx, org);
}

void FX_PlayEffect( const EffectTemplate *fx, const float *org, const float *fwd )
{
	theFxScheduler->PlayEffect(fx, org, fwd);
}

void FX_PlayEffect( const EffectTemplate *fx, const float *org, const float *fwd, const float *up )
{
	theFxScheduler->PlayEffect(fx, org, fwd, up);
}

void FX_PlayEntityEffect( const EffectTemplate *fx, const float *org, const vec3_t *axis, const FxBoltInfo *bolt )
{
	theFxScheduler->PlayEffect(fx, org, axis, bolt);
}

int FX_InitSystem( bool rendererExists )
{
	return FX_Init(rendererExists);
}

void FX_FreeSystem()
{
	FX_Free(true);
}

void FX_FreeActive()
{
	FX_Free(false);
}

void FX_AdjustCamera( const refdef_t *refdef, float zfar )
{
	theFxHelper->AdjustCamera(refdef, zfar);
	fx_camera_valid = qtrue;
}

void FX_AdjustTime( int time )
{
	fx_camera_valid = qfalse;
	theFxHelper->AdjustTime(time);
	privateEffectActiveCountBolt = effectActiveCountBolt;
	privateEffectActiveCountNonBolt = effectActiveCountNonBolt;
}

#ifndef COD2SP
void FX_WarpTime( int time )
{
	theFxHelper->WarpTime(time);
}

#endif // COD2SP
float FX_GetEffectLength( const EffectTemplate *fx )
{
	return theFxScheduler->GetEffectLength(fx);
}
