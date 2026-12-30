#pragma once

struct linmap_t
{
	double a[3][3];
	double lu[3][3];
	int pivot[3];
	int axis[3];
};

#ifdef COD2RAD
bool LinearMapping_Setup(const float *normal, const float *p0, const float *p1, const float *p2, linmap_t *solver);
void LinearMapping_Solve(linmap_t *solver, float b0, float b1, float b2, float *out);
#else
#ifdef COD2SP
bool LinearMapping_Setup(const float *normal, const float *p0, const float *p1, const float *p2, linmap_t *solver);
void LinearMapping_Solve(linmap_t *solver, float b0, float b1, float b2, float *out);
#else
bool LinearMapping_Setup(const float *p0, const float *p1, const float *p2, const float *normal, linmap_t *solver);
void LinearMapping_Solve(linmap_t *solver, float *out, float b0, float b1, float b2);
#endif
#endif
