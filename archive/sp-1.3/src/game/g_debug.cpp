#include "../qcommon/qcommon.h"
#include "g_shared.h"
#include "g_local.h"

// Unused; original name unknown.
int marker_g_debug;

void CL_AddDebugLine( const float *start, const float *end, const float *color, int depthTest, int duration, int fromServer );

/*
==============
G_DebugLine
==============
*/
void G_DebugLine( const float *start, const float *end, const float *color, qboolean depthTest, int duration )
{
	CL_AddDebugLine(start, end, color, depthTest, duration, qtrue);
}

/*
==============
G_DebugBox
==============
*/
void G_DebugBox( const float *origin, const float *mins, const float *maxs, float yaw, const float *color, qboolean depthTest, int duration )
{
	int i;
	int j;
	vec3_t v[8];
	float fSin;
	float fCos;
	vec3_t fRotated;
	static const int iEdgePairs[12][2] =
	{
		{ 0, 1 }, { 0, 2 }, { 0, 4 }, { 1, 3 }, { 1, 5 }, { 2, 3 },
		{ 2, 6 }, { 3, 7 }, { 4, 5 }, { 4, 6 }, { 5, 7 }, { 6, 7 },
	};

	FastSinCos(yaw * 0.017453292f, &fSin, &fCos);

	for ( i = 0; i < 8; i++ )
	{
		for ( j = 0; j < 3; j++ )
		{
			v[i][j] = ( i & ( 1 << j ) ) ? maxs[j] : mins[j];
		}

		fRotated[0] = v[i][0] * fCos - v[i][1] * fSin;
		fRotated[1] = v[i][0] * fSin + v[i][1] * fCos;
		Vector2Copy(fRotated, v[i]);
		VectorAdd(v[i], origin, v[i]);
	}

	for ( i = 0; i < ARRAY_COUNT(iEdgePairs); i++ )
	{
		G_DebugLine(v[iEdgePairs[i][0]], v[iEdgePairs[i][1]], color, depthTest, duration);
	}
}

/*
==============
G_DebugCircle
==============
*/
void G_DebugCircle( const float *center, float radius, const float *color, qboolean depthTest, qboolean onGround, int duration )
{
	vec3_t dir;
	vec3_t eye;

	if ( onGround )
	{
		VectorSet(dir, 0, 0, 1);
	}
	else
	{
		VectorCopy(level.clients->ps.origin, eye);
		eye[2] += level.clients->ps.viewHeightCurrent;
		VectorSubtract(center, eye, dir);
	}

	G_DebugCircleEx(center, radius, dir, color, depthTest, duration);
}

/*
==============
G_DebugCircleEx
==============
*/
void G_DebugCircleEx( const float *center, float radius, const float *dir, const float *color, qboolean depthTest, int duration )
{
	vec3_t v[16];
	vec3_t normal;
	vec3_t right;
	vec3_t up;
	int i;

	Vec3NormalizeTo(dir, normal);
	PerpendicularVector(normal, right);
	Vec3Cross(normal, right, up);

	for ( i = 0; i < ARRAY_COUNT(v); i++ )
	{
		float fSin;
		float fCos;
		FastSinCos((float)i * 0.39269909f, &fSin, &fCos);
		fSin *= radius;
		fCos *= radius;
		VectorMA(center, fSin, up, v[i]);
		VectorMA(v[i], fCos, right, v[i]);
	}

	for ( i = 0; i < ARRAY_COUNT(v); i++ )
	{
		G_DebugLine(v[i], v[(i + 1) % ARRAY_COUNT(v)], color, depthTest, duration);
	}
}

/*
==============
G_DebugArc
==============
*/
void G_DebugArc( const float *center, float radius, float angle0, float angle1, const float *color, qboolean depthTest, int duration )
{
	vec3_t v[16];
	int i;
	float scale;
	float fAngle;
	float fSin;
	float fCos;

	scale = ( angle1 - angle0 ) / 15.0f;

	if ( scale < 0.0f )
	{
		angle0 -= 360.0f;
		scale = ( angle1 - angle0 ) / 15.0f;
	}

	for ( i = 0; i < ARRAY_COUNT(v); i++ )
	{
		fAngle = ( ( angle0 + i * scale ) * 0.017453292f );
		FastSinCos(fAngle, &fSin, &fCos);
		v[i][0] = fCos * radius + center[0];
		v[i][1] = fSin * radius + center[1];
		v[i][2] = center[2];
	}

	for ( i = 0; i < ARRAY_COUNT(v) - 1; i++ )
	{
		G_DebugLine(v[i], v[i + 1], color, depthTest, duration);
	}
}
