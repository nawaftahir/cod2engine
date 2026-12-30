/* The linker dropped every function of this file; only the tables and some constants are left in the exes.
   Functions follow CoD4's harmonics.cpp (cod4engine, cod4rad). Both exes confirm the tables, the constants in this
   order and, on 64-bit, sqrt, sin, cos and atan2. The function names are not confirmed. */
#include "cod2rad.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define BMP_HALF_SIZE 32
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define SATURATE(v) (1.0f < max(0.0f, v) ? 1.0f : max(0.0f, v))

static const double factorial[17] =
{
	1.0, 1.0, 2.0, 6.0, 24.0, 120.0, 720.0, 5040.0, 40320.0, 362880.0, 3628800.0, 39916800.0,
	479001600.0, 6227020800.0, 87178291200.0, 130767436800.0, 2092278988800.0
};
static const double oddFactorial[9] =
{
	1.0, 1.0, 3.0, 15.0, 105.0, 945.0, 10395.0, 135135.0, 2027025.0
};

static double Harmonics_Normalization(int l, int m)
{
	return sqrt((2 * l + 1) * factorial[l - m] / factorial[l + m]);
}

static double Harmonics_Legendre(int l, int m, double x)
{
	double pmm;
	double pmmp1;
	double pll;
	double somx2;
	int i;

	pmm = oddFactorial[m];
	if (m > 0)
	{
		somx2 = 1.0 - x * x;
		if (m & 1)
			pmm *= sqrt(somx2);
		for (i = 2; i < m; i += 2)
			pmm *= somx2;
	}
	if (l == m)
		return pmm;
	pmmp1 = (2 * m + 1) * x * pmm;
	for (i = m + 2; i <= l; i++)
	{
		pll = ((2 * i - 1) * x * pmmp1 - (i + m - 1) * pmm) / (i - m);
		pmm = pmmp1;
		pmmp1 = pll;
	}
	return pmmp1;
}

static double Harmonics_Eval(int l, int m, double phi, double cosTheta)
{
	double scale;
	double legendre;
	int absM;

	absM = abs(m);
	scale = Harmonics_Normalization(l, absM);
	legendre = Harmonics_Legendre(l, absM, cosTheta);
	if (m == 0)
		return scale * legendre;
	if (m < 0)
		return sqrt(2.0) * scale * sin(-m * phi) * legendre;
	return sqrt(2.0) * scale * cos(m * phi) * legendre;
}

static void Harmonics_ColorToBgr(const float *color, byte *pixel)
{
	pixel[2] = I_fround(SATURATE(color[0]) * 255.0f);
	pixel[1] = I_fround(SATURATE(color[1]) * 255.0f);
	pixel[0] = I_fround(SATURATE(color[2]) * 255.0f);
}

void Harmonics_DrawHemisphereDir(const float *dir, byte (*pixels)[BMP_HALF_SIZE][3])
{
	float normal[3];
	float color[3];
	float zSq;
	int x, y;

	for (y = 0; y < BMP_HALF_SIZE; y++)
	{
		normal[1] = (2 * y + 1) / (float)BMP_HALF_SIZE - 1.0f;
		for (x = 0; x < BMP_HALF_SIZE; x++)
		{
			normal[0] = (2 * x + 1) / (float)BMP_HALF_SIZE - 1.0f;
			zSq = 1.0f - (normal[0] * normal[0] + normal[1] * normal[1]);
			if (zSq < 0.0f)
				continue;
			normal[2] = (float)sqrt((double)zSq);
			color[0] = dir[0] * normal[0] + dir[1] * normal[1] + dir[2] * normal[2];
			if (color[0] > 0.0f)
			{
				color[1] = color[0];
				color[2] = color[0];
				Harmonics_ColorToBgr(color, pixels[y][x]);
			}
		}
	}
}

void Harmonics_DrawSphereDir(const float *dir, byte (*pixels)[BMP_HALF_SIZE * 2][3])
{
	float normal[3];
	float color[3];
	float zSq;
	int x, y;

	for (y = 0; y < BMP_HALF_SIZE; y++)
	{
		normal[1] = (2 * y + 1) / (float)BMP_HALF_SIZE - 1.0f;
		for (x = 0; x < BMP_HALF_SIZE; x++)
		{
			normal[0] = (2 * x + 1) / (float)BMP_HALF_SIZE - 1.0f;
			zSq = 1.0f - (normal[0] * normal[0] + normal[1] * normal[1]);
			if (zSq < 0.0f)
				continue;
			normal[2] = (float)sqrt((double)zSq);
			color[0] = dir[0] * normal[0] + dir[1] * normal[1] + dir[2] * normal[2];
			if (color[0] > 0.0f)
			{
				color[1] = color[0];
				color[2] = color[0];
				Harmonics_ColorToBgr(color, pixels[y][x]);
			}
			normal[2] = -normal[2];
			color[0] = dir[0] * normal[0] + dir[1] * normal[1] + dir[2] * normal[2];
			if (color[0] > 0.0f)
			{
				color[1] = color[0];
				color[2] = color[0];
				Harmonics_ColorToBgr(color, pixels[y][x + BMP_HALF_SIZE]);
			}
		}
	}
}

void Harmonics_DrawSphere(const float *const *coeffs, int order, byte (*pixels)[BMP_HALF_SIZE * 2][3])
{
	double phi;
	double cosTheta;
	float normal[2];
	float color[2][3];
	float sh;
	float radiusSq;
	int x, y, l, m;

	for (y = 0; y < BMP_HALF_SIZE; y++)
	{
		normal[1] = (2 * y + 1) / (float)BMP_HALF_SIZE - 1.0f;
		for (x = 0; x < BMP_HALF_SIZE; x++)
		{
			normal[0] = (2 * x + 1) / (float)BMP_HALF_SIZE - 1.0f;
			radiusSq = normal[0] * normal[0] + normal[1] * normal[1];
			if (radiusSq > 1.0f)
				continue;
			cosTheta = sqrt(1.0 - radiusSq);
			phi = atan2((double)normal[1], (double)normal[0]);
			memset(color, 0, sizeof(color));
			for (l = 0; l < order; l++)
			{
				for (m = -l; m <= l; m++)
				{
					sh = (float)Harmonics_Eval(l, m, phi, cosTheta);
					color[0][0] += sh * coeffs[0][l * (l + 1) + m];
					color[0][1] += sh * coeffs[1][l * (l + 1) + m];
					color[0][2] += sh * coeffs[2][l * (l + 1) + m];
					sh = (float)Harmonics_Eval(l, m, phi, -cosTheta);
					color[1][0] += sh * coeffs[0][l * (l + 1) + m];
					color[1][1] += sh * coeffs[1][l * (l + 1) + m];
					color[1][2] += sh * coeffs[2][l * (l + 1) + m];
				}
			}
			Harmonics_ColorToBgr(color[0], pixels[y][x]);
			Harmonics_ColorToBgr(color[1], pixels[y][x + BMP_HALF_SIZE]);
		}
	}
}

void Harmonics_DrawHemisphere(const float *const *coeffs, int order, byte (*pixels)[BMP_HALF_SIZE][3])
{
	double phi;
	double cosTheta;
	float normal[2];
	float color[3];
	float sh;
	float radiusSq;
	int x, y, l, m;

	for (y = 0; y < BMP_HALF_SIZE; y++)
	{
		normal[1] = (2 * y + 1) / (float)BMP_HALF_SIZE - 1.0f;
		for (x = 0; x < BMP_HALF_SIZE; x++)
		{
			normal[0] = (2 * x + 1) / (float)BMP_HALF_SIZE - 1.0f;
			radiusSq = normal[0] * normal[0] + normal[1] * normal[1];
			if (radiusSq > 1.0f)
				continue;
			cosTheta = sqrt(1.0 - radiusSq);
			phi = atan2((double)normal[1], (double)normal[0]);
			memset(color, 0, sizeof(color));
			for (l = 0; l < order; l++)
			{
				for (m = -l; m <= l; m++)
				{
					sh = (float)Harmonics_Eval(l, m, phi, cosTheta);
					color[0] += sh * coeffs[0][l * (l + 1) + m];
					color[1] += sh * coeffs[1][l * (l + 1) + m];
					color[2] += sh * coeffs[2][l * (l + 1) + m];
				}
			}
			Harmonics_ColorToBgr(color, pixels[y][x]);
		}
	}
}
