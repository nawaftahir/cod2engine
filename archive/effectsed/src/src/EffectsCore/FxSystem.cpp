#include "fx_shared.h"
#include "../qcommon/qcommon.h"
#include "../universal/dvar.h"
#include "../universal/assertive.h"
int fxSystem_unreferenced; // unreferenced; its name is not known
struct GfxEntity;
struct centity_s;

// editor GfxInterface trace and entity hooks
void FX_TraceStub(float *results, const float *start, const float *mins, const float *maxs, const float *end, int skipNumber, int mask, int capsule);
void Gfx_AddEntity(const GfxEntity *ent, XModel *model, const centity_s *cent);

struct Material;
struct GfxWorldVertex;

#include "../renderer/tr_public.h"

#include "FxCamera.h"

#include "FxHelper.h"

// retail message text is this form, not the q_shared one
#undef ARRAY_COUNT
#define ARRAY_COUNT(array) (sizeof(array) / (sizeof(array[0]) * (sizeof(array) != 4 || sizeof(array[0]) <= 4)))

#include "FxPrimitives.h"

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
}

void FxHelper::AdjustTime( int intime )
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
	time = intime;
	mPrevCamera = mCamera;
}

void FxHelper::CalcFrustumPlanes( const refdef_t *refdef, float zfar )
{
	int planeIndex;
	float fAngle;
	float s;
	float c;

#line 172
	assert( refdef );
	VectorCopy(refdef->viewaxis[0], mCamera.frustum[0]);
	fAngle = refdef->fov_x * 0.008726646259971648f;
	FastSinCos(fAngle, &s, &c);
	VectorScale(refdef->viewaxis[0], s, mCamera.frustum[1]);
	VectorMA(mCamera.frustum[1], c, refdef->viewaxis[1], mCamera.frustum[1]);
	VectorScale(refdef->viewaxis[0], s, mCamera.frustum[2]);
	VectorMA(mCamera.frustum[2], -c, refdef->viewaxis[1], mCamera.frustum[2]);
	fAngle = refdef->fov_y * 0.008726646259971648f;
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
	const float *vieworg = mCamera.vieworg;
	for ( planeIndex = 0; planeIndex < mCamera.numPlanes; planeIndex++ )
	{
#line 203
		assertVec3( Vec3IsNormalized( mCamera.frustum[planeIndex] ), mCamera.frustum[planeIndex] );
		const float *plane = mCamera.frustum[planeIndex];
		float dist = vieworg[0] * plane[0];
		dist += plane[2] * vieworg[2];
		dist += plane[1] * vieworg[1];
		mCamera.frustum[planeIndex][3] = dist;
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
	{
		float halfFov = refdef->fov_x * 0.5f;
		adsZoomFactor = tan((double)0.69813174f) / tan(halfFov * (float)(M_PI / 180.0));
	}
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
		pointToPlaneDist = DotProduct(worldPos, theFxHelper->mCamera.frustum[planeIndex]) - theFxHelper->mCamera.frustum[planeIndex][3];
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
		pointToPlaneDist = DotProduct(worldPos, theFxHelper->mPrevCamera.frustum[planeIndex]) - theFxHelper->mPrevCamera.frustum[planeIndex][3];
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
		dist = DotProduct(worldPos0, theFxHelper->mCamera.frustum[planeIndex]) - theFxHelper->mCamera.frustum[planeIndex][3];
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
	FX_TraceStub((float *)tr, start, min, max, end, skipEntNum, flags, 0);
}

void FxHelper::AddFxToScene( GfxEntity *ent, XModel *model )
{
	Gfx_AddEntity(ent, model, NULL);
}

int FxHelper::GetMaterialSubimageCount( Material *handle )
{
#line 363
	assert( re.GetMaterialSubimageCount );
	return re.GetMaterialSubimageCount(handle);
}

bool FxHelper::IsMaterialRefractive( Material *handle )
{
#line 370
	assert( re.IsMaterialRefractive );
	return re.IsMaterialRefractive(handle);
}

void FxHelper::AddLightToScene( const vec3_t org, float radius, float red, float green, float blue )
{
#line 378
	assert( re.AddLightToScene );
	re.AddLightToScene(org, radius, red, green, blue);
}

// Never called; name follows the re slot (lmap 0x1f = none).
void FxHelper::AddPolyToScene( Material *material, int vertCount, const GfxWorldVertex *verts )
{
#line 385
	assert( re.AddPolyToScene );
	re.AddPolyToScene(material, 0x1f, vertCount, verts);
}

void FxHelper::CameraShake( const vec3_t origin, float intensity, int radius, int time )
{
}

