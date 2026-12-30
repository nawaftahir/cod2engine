#include <math.h>
#include "../qcommon/qcommon.h"
#include "../universal/dvar.h"
#include "../renderer/tr_public.h"
#include "FxPrimitives.h"
#include "FxArchive.h"

int marker_FxSystem;

#ifdef EFFECTSED
struct centity_s;

void FX_TraceStub(float *results, const float *start, const float *mins, const float *maxs, const float *end, int skipNumber, int mask, int capsule);
void Gfx_AddEntity(const GfxEntity *ent, GfxModel sceneModel, const centity_s *cent);

// this file's messages show the short form of the macro
#undef ARRAY_COUNT
#define ARRAY_COUNT(array) (sizeof(array) / (sizeof(array[0]) * (sizeof(array) != 4 || sizeof(array[0]) <= 4)))
#else
extern dvar_t *fx_freeze;

#ifndef COD2SP
void FX_AddScheduledEffects();
void FX_UpdateAllNonBolt();
void FX_UpdateAllBolt();
#endif // COD2SP
#endif

FxHelper::FxHelper()
{
	mTime = 0;
	mOldTime = 0;
	mFrameTime = 0;
	mTimeFrozen = 0;
}

void FxHelper::Init()
{
	time = 0;
	mTime = 0;
	mOldTime = 0;
	mFrameTime = 0;
	mTimeFrozen = 0;
#ifndef COD2SP
#ifndef EFFECTSED
	mSeed = 0;
#endif
#endif // COD2SP
}

void FxHelper::AdjustTime( int intime )
{
#ifndef EFFECTSED
	if ( fx_freeze->current.boolean )
	{
		mFrameTime = 0;
	}
	else
#endif
	{
		if ( !time )
		{
			mFrameTime = 0;
		}
		else
		{
			mFrameTime = intime - time;
			if ( mFrameTime < 0 )
				mFrameTime = 0;
			else if ( mFrameTime > 200 )
				mFrameTime = 200;
		}
		mOldTime = mTime;
		mTime += mFrameTime;
	}
	time = intime;
#ifndef COD2SP
#ifndef EFFECTSED
	mSeed = time;
#endif
#endif // COD2SP
	mPrevCamera = mCamera;
}
#ifndef COD2SP

#ifndef EFFECTSED
void FxHelper::WarpTime( int intime )
{
	int frameTime;
	const int maxFrameTime = 200;

	if ( fx_freeze->current.boolean )
	{
		mFrameTime = 0;
	}
	else if ( !time )
	{
		mFrameTime = 0;
	}
	else
	{
		mOldTime = mTime;
		frameTime = intime - mTime;
		if ( frameTime < 0 )
		{
			frameTime = 1;
			mTime = intime;
		}
		else
		{
			mFrameTime = 0;
			while ( frameTime > maxFrameTime )
			{
				mFrameTime = maxFrameTime;
				FX_AddScheduledEffects();
				FX_UpdateAllNonBolt();
				FX_UpdateAllBolt();
				mOldTime = mTime;
				mTime += mFrameTime;
				frameTime -= maxFrameTime;
			}
			mFrameTime = frameTime;
			FX_AddScheduledEffects();
			FX_UpdateAllNonBolt();
			FX_UpdateAllBolt();
			mTime += mFrameTime;
		}
	}
	time = intime;
	mSeed = time;
}
#endif
#endif // COD2SP

void FxHelper::CalcFrustumPlanes( const refdef_t *refdef, float zfar )
{
	int planeIndex;
	float fAngle;
	float s;
	float c;

#line 172
	assert( refdef );
	VectorCopy(refdef->viewaxis[0], mCamera.frustum[0]);
	fAngle = refdef->fov_x * ( M_PI / 360.0f );
	FastSinCos(fAngle, &s, &c);
	VectorScale(refdef->viewaxis[0], s, mCamera.frustum[1]);
	VectorMA(mCamera.frustum[1], c, refdef->viewaxis[1], mCamera.frustum[1]);
	VectorScale(refdef->viewaxis[0], s, mCamera.frustum[2]);
	VectorMA(mCamera.frustum[2], -c, refdef->viewaxis[1], mCamera.frustum[2]);
	fAngle = refdef->fov_y * ( M_PI / 360.0f );
	FastSinCos(fAngle, &s, &c);
	VectorScale(refdef->viewaxis[0], s, mCamera.frustum[3]);
	VectorMA(mCamera.frustum[3], c, refdef->viewaxis[2], mCamera.frustum[3]);
	VectorScale(refdef->viewaxis[0], s, mCamera.frustum[4]);
	VectorMA(mCamera.frustum[4], -c, refdef->viewaxis[2], mCamera.frustum[4]);
	mCamera.numPlanes = 5;
	if ( zfar > 0.0f )
	{
		VectorNegate(refdef->viewaxis[0], mCamera.frustum[5]);
		mCamera.numPlanes = 6;
	}
#ifdef EFFECTSED
	const float *vieworg = mCamera.vieworg;
#endif
	for ( planeIndex = 0; planeIndex < mCamera.numPlanes; planeIndex++ )
	{
#line 203
		assertVec3( Vec3IsNormalized( mCamera.frustum[planeIndex] ), mCamera.frustum[planeIndex] );
#ifdef EFFECTSED
		// same sum as below; the original wording is not known
		const float *plane = mCamera.frustum[planeIndex];
		float dist = vieworg[0] * plane[0];
		dist += plane[2] * vieworg[2];
		dist += plane[1] * vieworg[1];
		mCamera.frustum[planeIndex][3] = dist;
#else
		mCamera.frustum[planeIndex][3] = DotProduct(mCamera.vieworg, mCamera.frustum[planeIndex]);
#endif
	}
	if ( zfar > 0.0f )
		mCamera.frustum[5][3] = mCamera.frustum[5][3] - zfar;
}

void FxHelper::AdjustCamera( const refdef_t *refdef, float zfar )
{
#line 214
	assert( refdef );
	assertMsg( (refdef->fov_x > 0), "(refdef->fov_x) = %g", refdef->fov_x );
	VectorCopy(refdef->vieworg, mCamera.vieworg);
	CalcFrustumPlanes(refdef, zfar);
	if ( refdef->fov_x != 80.0f )
		adsZoomFactor = tan( 80.0f * 0.5f * ( M_PI / 180.0f ) ) / tan( ( refdef->fov_x * 0.5f ) * ( M_PI / 180.0f ) );
	else
		adsZoomFactor = 1.0f;
}

bool FxHelper::CullSphere( const vec3_t worldPos, float radius, int planeCount )
{
	int planeIndex;
	float pointToPlaneDist;

#line 233
	assert( theFxHelper );
	assertMsgExpanded( (theFxHelper->mCamera.numPlanes <= ARRAY_COUNT(theFxHelper->mCamera.frustum)), "(theFxHelper->mCamera.numPlanes) = %i", theFxHelper->mCamera.numPlanes );
	assertMsg( (radius >= 0), "(radius) = %g", radius );
	assertMsg( (planeCount > 0), "(planeCount) = %i", planeCount );
	assertMsg( (planeCount <= theFxHelper->mCamera.numPlanes), "(planeCount) = %i", planeCount );
	for ( planeIndex = 0; planeIndex < planeCount; planeIndex++ )
	{
#line 241
		assertVec3( Vec3IsNormalized( theFxHelper->mCamera.frustum[planeIndex] ), theFxHelper->mCamera.frustum[planeIndex] );
		pointToPlaneDist = DotProduct(theFxHelper->mCamera.frustum[planeIndex], worldPos) - theFxHelper->mCamera.frustum[planeIndex][3];
		if ( pointToPlaneDist < -radius )
			return true;
	}
	return false;
}

bool FxHelper::CullSpherePreviousFrame( const vec3_t worldPos, float radius )
{
	int planeIndex;
	float pointToPlaneDist;

#line 258
	assert( theFxHelper );
	assertMsgExpanded( (theFxHelper->mPrevCamera.numPlanes <= ARRAY_COUNT(theFxHelper->mPrevCamera.frustum)), "(theFxHelper->mPrevCamera.numPlanes) = %i", theFxHelper->mPrevCamera.numPlanes );
	assertMsg( (radius >= 0), "(radius) = %g", radius );
	assertMsg( (theFxHelper->mPrevCamera.numPlanes > 0), "(theFxHelper->mPrevCamera.numPlanes) = %i", theFxHelper->mPrevCamera.numPlanes );
	for ( planeIndex = 0; planeIndex < theFxHelper->mPrevCamera.numPlanes; planeIndex++ )
	{
#line 265
		assertVec3( Vec3IsNormalized( theFxHelper->mPrevCamera.frustum[planeIndex] ), theFxHelper->mPrevCamera.frustum[planeIndex] );
		pointToPlaneDist = DotProduct(theFxHelper->mPrevCamera.frustum[planeIndex], worldPos) - theFxHelper->mPrevCamera.frustum[planeIndex][3];
		if ( pointToPlaneDist < -radius )
			return true;
	}
	return false;
}

bool FxHelper::CullCylinder( const vec3_t worldPos0, const vec3_t worldPos1, float radius0, float radius1, int planeCount )
{
	int planeIndex;
	float dist;

#line 281
	assert( theFxHelper );
	assertMsgExpanded( (theFxHelper->mCamera.numPlanes <= ARRAY_COUNT(theFxHelper->mCamera.frustum)), "(theFxHelper->mCamera.numPlanes) = %i", theFxHelper->mCamera.numPlanes );
	assertMsg( (radius0 >= 0), "(radius0) = %g", radius0 );
	assertMsg( (radius1 >= 0), "(radius1) = %g", radius1 );
	assertMsg( (planeCount > 0), "(planeCount) = %i", planeCount );
	assertMsg( (planeCount <= theFxHelper->mCamera.numPlanes), "(planeCount) = %i", planeCount );
	for ( planeIndex = 0; planeIndex < planeCount; planeIndex++ )
	{
#line 290
		assertVec3( Vec3IsNormalized( theFxHelper->mCamera.frustum[planeIndex] ), theFxHelper->mCamera.frustum[planeIndex] );
		dist = DotProduct(theFxHelper->mCamera.frustum[planeIndex], worldPos0) - theFxHelper->mCamera.frustum[planeIndex][3];
		if ( dist > -radius0 )
			continue;
		dist = DotProduct(theFxHelper->mCamera.frustum[planeIndex], worldPos1) - theFxHelper->mCamera.frustum[planeIndex][3];
		if ( dist > -radius1 )
			continue;
		return true;
	}
	return false;
}

void FxHelper::Trace( trace_t *tr, const vec3_t start, const vec3_t min, const vec3_t max, const vec3_t end, int skipEntNum, int flags )
{
#ifdef EFFECTSED
	FX_TraceStub((float *)tr, start, min, max, end, skipEntNum, flags, 0);
#else
	CM_BoxTrace(tr, start, end, min, max, 0, flags);
	tr->entityNum = tr->fraction != 1.0 ? ENTITYNUM_NONE - 1 : ENTITYNUM_NONE;
#endif
}

void FxHelper::AddFxToScene( GfxEntity *ent, const XModel *model )
{
#ifndef DEDICATED
	GfxModel sceneModel;

	sceneModel.model = model;
#ifdef EFFECTSED
	Gfx_AddEntity(ent, sceneModel, NULL);
#else
	re.AddRefEntityToScene(ent, sceneModel, NULL);
#endif
#endif
}

#ifndef EFFECTSED
void FxHelper::SetIgnorePrecacheErrors( bool ignore )
{
#ifndef DEDICATED
	re.SetIgnorePrecacheErrors(ignore);
#endif
}

const char *FxHelper::GetMaterialName( Material *handle )
{
#ifdef DEDICATED
	return NULL;
#else
	return re.GetMaterialName(handle);
#endif
}

void FxHelper::Archive( FxArchive *arch )
{
	arch->ArchiveInt(&mTime);
	arch->ArchiveInt(&mOldTime);
	arch->ArchiveInt(&mFrameTime);
	arch->ArchiveInt(&mTimeFrozen);
	if ( arch->IsReading() )
		time = 0;
}
#endif

int FxHelper::GetMaterialSubimageCount( Material *handle )
{
#line 363
	assert( re.GetMaterialSubimageCount );
#ifdef DEDICATED
	return 0;
#else
	return re.GetMaterialSubimageCount(handle);
#endif
}

bool FxHelper::IsMaterialRefractive( Material *handle )
{
#line 370
	assert( re.IsMaterialRefractive );
#ifdef DEDICATED
	return false;
#else
	return re.IsMaterialRefractive(handle);
#endif
}

void FxHelper::AddLightToScene( const vec3_t org, float radius, float red, float green, float blue )
{
#line 378
	assert( re.AddLightToScene );
#ifndef DEDICATED
	re.AddLightToScene(org, radius, red, green, blue);
#endif
}

// Never called; name follows the re slot (lmap 0x1f = none).
void FxHelper::AddPolyToScene( Material *material, int vertCount, const GfxWorldVertex *verts )
{
#line 385
	assert( re.AddPolyToScene );
#ifndef DEDICATED
	re.AddPolyToScene(material, 0x1f, vertCount, verts);
#endif
}

void FxHelper::CameraShake( const vec3_t origin, float intensity, int radius, int time_ )
{
}

#ifndef COD2SP
#ifndef EFFECTSED
int FxHelper::GetSeed()
{
	int seed;

	seed = mSeed;
	mSeed *= 0x369D035;
	return seed;
}
#endif
#endif // COD2SP

#if !defined(EFFECTSED) && !defined(DEDICATED)
// Never called; its name is not known.
float FxHelper_fabs( float value )
{
	return I_fabs(value);
}
#endif
