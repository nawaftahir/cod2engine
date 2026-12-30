#include <math.h>
#include <string.h>
#include "q_shared.h"
#include "assertive.h"
#include "linearmapping.h"

#undef IS_NAN
static const int nanmask = 255 << 23;
#define IS_NAN(x) (((*(int *)&(x)) & nanmask) == nanmask)

extern "C" int Vec3MajorAxis( const float *dir );

static bool LUDecompose( double ( *a )[3], int *pivot ) // original name unknown
{
	double scale[3];
	int i, j, k, imax;
	double big, sum, tmp, inv;

	for ( i = 0; i < 3; i++ )
	{
		big = 0.0;
		for ( j = 0; j < 3; j++ )
		{
			tmp = fabs( a[i][j] );
			if ( big < tmp )
				big = tmp;
		}
		if ( big == 0.0 )
			return false;
		scale[i] = 1.0 / big;
	}

	imax = 0;
	for ( j = 0; ; j++ )
	{
		for ( i = 0; i < j; i++ )
		{
			sum = a[i][j];
			for ( k = 0; k < i; k++ )
				sum -= a[i][k] * a[k][j];
			a[i][j] = sum;
		}

		big = 0.0;
		for ( i = j; i < 3; i++ )
		{
			sum = a[i][j];
			for ( k = 0; k < j; k++ )
				sum -= a[i][k] * a[k][j];
			a[i][j] = sum;

			tmp = fabs( sum ) * scale[i];
			if ( big < tmp )
			{
				big = tmp;
				imax = i;
			}
		}

		if ( a[imax][j] == 0.0 )
			return false;

		if ( j != imax )
		{
			for ( k = 0; k < 3; k++ )
			{
				double t = a[imax][k];
				a[imax][k] = a[j][k];
				a[j][k] = t;
			}
			scale[imax] = scale[j];
		}

		pivot[j] = imax;
		if ( j == 2 )
			return true;

		inv = 1.0 / a[j][j];
		for ( i = j + 1; i < 3; i++ )
			a[i][j] *= inv;
	}
}

static void LUSolve( const double *lu, const int *pivot, double *b ) // original name unknown
{
	int i, j, first;
	double sum;

	first = -1;
	for ( i = 0; i < 3; i++ )
	{
		sum = b[pivot[i]];
		b[pivot[i]] = b[i];
		if ( first >= 0 )
		{
			for ( j = first; j <= i - 1; j++ )
				sum -= lu[i * 3 + j] * b[j];
		}
		else if ( sum != 0.0 )
		{
			first = i;
		}
		b[i] = sum;
	}

	for ( i = 2; i >= 0; i-- )
	{
		sum = b[i];
		for ( j = i + 1; j < 3; j++ )
			sum -= lu[i * 3 + j] * b[j];
		b[i] = sum / lu[i * 3 + i];
	}
}

static void LinearMapping_Refine( const double ( *a )[3], const double *b, double *x, const double ( *lu )[3], const int *pivot )
{
	double r[3];
	int i, j;

	for ( i = 0; i < 3; i++ )
	{
		r[i] = -b[i];
		for ( j = 0; j < 3; j++ )
			r[i] += a[i][j] * x[j];
	}

	LUSolve( lu[0], pivot, r );

	for ( i = 0; i < 3; i++ )
		x[i] -= r[i];
}

static void LinearMapping_Apply( const double ( *a )[3], const double ( *lu )[3], const int *pivot, float b0, float b1, float b2, float *vec, int ix, int iy, int iz )
{
	double x[3];
	double b[3];

	x[0] = b0;
	x[1] = b1;
	x[2] = b2;
	b[0] = b0;
	b[1] = b1;
	b[2] = b2;

	LUSolve( lu[0], pivot, x );
	LinearMapping_Refine( a, b, x, lu, pivot );

	vec[ix] = (float)x[0];
	vec[iy] = (float)x[1];
	vec[iz] = 0.0f;
	vec[3] = (float)x[2];

#line 159
	assert(!IS_NAN((vec)[0]) && !IS_NAN((vec)[1]) && !IS_NAN((vec)[2]) && !IS_NAN((vec)[3]));
}

#ifdef COD2RAD
bool LinearMapping_Setup( const float *normal, const float *p0, const float *p1, const float *p2, linmap_t *solver )
#else
bool LinearMapping_Setup( const float *p0, const float *p1, const float *p2, const float *normal, linmap_t *solver )
#endif
{
	solver->axis[2] = Vec3MajorAxis( normal );
	solver->axis[0] = ~solver->axis[2] & 1;
	solver->axis[1] = ~solver->axis[2] & 2;

	solver->a[0][0] = p0[solver->axis[0]];
	solver->a[0][1] = p0[solver->axis[1]];
	solver->a[0][2] = 1.0;
	solver->a[1][0] = p1[solver->axis[0]];
	solver->a[1][1] = p1[solver->axis[1]];
	solver->a[1][2] = 1.0;
	solver->a[2][0] = p2[solver->axis[0]];
	solver->a[2][1] = p2[solver->axis[1]];
	solver->a[2][2] = 1.0;

	memcpy( solver->lu, solver->a, sizeof( solver->a ) );
	if ( !LUDecompose( solver->lu, solver->pivot ) )
		return false;
	return true;
}

#ifdef COD2RAD
void LinearMapping_Solve( linmap_t *solver, float b0, float b1, float b2, float *out ) // original name unknown
#else
void LinearMapping_Solve( linmap_t *solver, float *out, float b0, float b1, float b2 )
#endif
{
#line 189
	assert( solver );

	LinearMapping_Apply( solver->a, solver->lu, solver->pivot, b0, b1, b2, out, solver->axis[0], solver->axis[1], solver->axis[2] );
}
