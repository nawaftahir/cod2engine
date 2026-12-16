// Retail line numbers for the asserts below. The renderer has its own copies of the types.
#pragma once
#ifndef GFX_OC_TYPES
#include "xanim_types.h"
#endif
#include "../universal/assertive.h"
#include "../universal/com_math.h"










































































































































































































































































































inline void ConvertQuatToMat( const DObjAnimMat *mat, float axis[3][3] )
{
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;
	vec3_t scaledQuat;

	VectorScale(mat->quat, mat->transWeight, scaledQuat);
	xx = scaledQuat[0] * mat->quat[0];
	xy = scaledQuat[0] * mat->quat[1];
	xz = scaledQuat[0] * mat->quat[2];
	xw = scaledQuat[0] * mat->quat[3];
	yy = scaledQuat[1] * mat->quat[1];
	yz = scaledQuat[1] * mat->quat[2];
	yw = scaledQuat[1] * mat->quat[3];
	zz = scaledQuat[2] * mat->quat[2];
	zw = scaledQuat[2] * mat->quat[3];
	axis[0][0] = 1.0f - (yy + zz);
	axis[0][1] = xy + zw;
	axis[0][2] = xz - yw;
	axis[1][0] = xy - zw;
	axis[1][1] = 1.0f - (xx + zz);
	axis[1][2] = yz + xw;
	axis[2][0] = xz + yw;
	axis[2][1] = yz - xw;
	axis[2][2] = 1.0f - (xx + yy);
	assert( !IS_NAN((axis[0])[0]) && !IS_NAN((axis[0])[1]) && !IS_NAN((axis[0])[2]) );
	assert( !IS_NAN((axis[1])[0]) && !IS_NAN((axis[1])[1]) && !IS_NAN((axis[1])[2]) );
	assert( !IS_NAN((axis[2])[0]) && !IS_NAN((axis[2])[1]) && !IS_NAN((axis[2])[2]) );
}






inline void R_ConvertAnimMatToSkelMat( const DObjAnimMat *mat, DObjSkelMat *skelMat )
{
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;
	vec3_t scaledQuat;
	assert( !IS_NAN((mat->quat)[0]) && !IS_NAN((mat->quat)[1]) && !IS_NAN((mat->quat)[2]) && !IS_NAN((mat->quat)[3]) );
	VectorScale(mat->quat, mat->transWeight, scaledQuat);
	xx = scaledQuat[0] * mat->quat[0];
	xy = scaledQuat[0] * mat->quat[1];
	xz = scaledQuat[0] * mat->quat[2];
	xw = scaledQuat[0] * mat->quat[3];
	yy = scaledQuat[1] * mat->quat[1];
	yz = scaledQuat[1] * mat->quat[2];
	yw = scaledQuat[1] * mat->quat[3];
	zz = scaledQuat[2] * mat->quat[2];
	zw = scaledQuat[2] * mat->quat[3];








	skelMat->axis[0][0] = 1.0f - (yy + zz);
	skelMat->axis[0][1] = xy + zw;
	skelMat->axis[0][2] = xz - yw;
	skelMat->axis[0][3] = 0.0f;
	skelMat->axis[1][0] = xy - zw;
	skelMat->axis[1][1] = 1.0f - (xx + zz);
	skelMat->axis[1][2] = yz + xw;
	skelMat->axis[1][3] = 0.0f;
	skelMat->axis[2][0] = xz + yw;
	skelMat->axis[2][1] = yz - xw;
	skelMat->axis[2][2] = 1.0f - (xx + yy);
	skelMat->axis[2][3] = 0.0f;
	assert( !IS_NAN((skelMat->axis[0])[0]) && !IS_NAN((skelMat->axis[0])[1]) && !IS_NAN((skelMat->axis[0])[2]) );
	assert( !IS_NAN((skelMat->axis[1])[0]) && !IS_NAN((skelMat->axis[1])[1]) && !IS_NAN((skelMat->axis[1])[2]) );
	assert( !IS_NAN((skelMat->axis[2])[0]) && !IS_NAN((skelMat->axis[2])[1]) && !IS_NAN((skelMat->axis[2])[2]) );
	VectorCopy(mat->trans, skelMat->origin);


	skelMat->origin[3] = 1.0f;
}
inline void MatrixTransformVectorQuatTrans( const float *in, const DObjAnimMat *mat, float *out )
{
	float axis[3][3];

	ConvertQuatToMat(mat, axis);

	out[0] = in[0] * axis[0][0] + in[1] * axis[1][0] + in[2] * axis[2][0] + mat->trans[0];
	out[1] = in[0] * axis[0][1] + in[1] * axis[1][1] + in[2] * axis[2][1] + mat->trans[1];
	out[2] = in[0] * axis[0][2] + in[1] * axis[1][2] + in[2] * axis[2][2] + mat->trans[2];
}
