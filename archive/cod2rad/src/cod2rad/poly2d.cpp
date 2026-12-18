#include <string.h>
#include <math.h>
#include <windows.h>
#include "../src/universal/q_shared.h"
#include "../src/universal/com_math.h"
#include "radassert.h"
#include "poly2d.h"


// print.cpp owns the C++ Error
void Error(const char *fmt, ...);

float Poly2dAreaAndCentroid(const float (*coords)[2], int vertCount, float *centroidOut)
{
	int i;
	double doubleArea;
	double sum[2];

	i = vertCount - 1;

	doubleArea = coords[0][0] * (coords[i][1] - coords[1][1])
		+ coords[i][0] * (coords[i - 1][1] - coords[0][1]);

	sum[0] = coords[0][1] * (coords[1][0] - coords[i][0])
		* (coords[1][0] + coords[0][0] + coords[i][0])
		+ coords[i][1] * (coords[0][0] - coords[i - 1][0])
		* (coords[0][0] + coords[i][0] + coords[i - 1][0]);

	sum[1] = coords[0][0] * (coords[i][1] - coords[1][1])
		* (coords[1][1] + coords[0][1] + coords[i][1])
		+ coords[i][0] * (coords[i - 1][1] - coords[0][1])
		* (coords[0][1] + coords[i][1] + coords[i - 1][1]);

	for (i = 1; i < vertCount - 1; i++)
	{
		doubleArea = coords[i][0] * (coords[i - 1][1] - coords[i + 1][1]) + doubleArea;

		sum[0] = coords[i][1] * (coords[i + 1][0] - coords[i - 1][0])
			* (coords[i + 1][0] + coords[i][0] + coords[i - 1][0]) + sum[0];

		sum[1] = coords[i][0] * (coords[i - 1][1] - coords[i + 1][1])
			* (coords[i + 1][1] + coords[i][1] + coords[i - 1][1]) + sum[1];
	}

	centroidOut[0] = sum[0] / (doubleArea * 3.0);
	centroidOut[1] = sum[1] / (doubleArea * 3.0);

	return doubleArea;
}

void Poly2dSplitByAxis(const float (*coords)[2], int vertCount, int axis, float dist, float (*coordsFront)[2], int *frontCountOut, float (*coordsBack)[2], int *backCountOut)
{
	static char ign_0 = 0, ign_1 = 0, ign_2 = 0, ign_3 = 0, ign_4 = 0, ign_5 = 0, ign_6 = 0, ign_7 = 0, ign_8 = 0, ign_9 = 0;
	int i;
	int sides[MAX_VERTS_PER_POLY];
	int j;
	float mid[2];
	float frontDist;
	int backCount;
	int frontCount;
	float backDist;

#line 77
	radAssert(coords, ign_0);
	radAssert(vertCount >= 3 && vertCount <= MAX_VERTS_PER_POLY, ign_1);
	radAssert(axis == 0 || axis == 1, ign_2);
	radAssert(coordsFront, ign_3);
	radAssert(frontCountOut, ign_4);
	radAssert(coordsBack, ign_5);
	radAssert(backCountOut, ign_6);

	radAssert(coords != coordsFront, ign_7);
	radAssert(coords != coordsBack, ign_8);
	radAssert(coordsFront != coordsBack, ign_9);

	*frontCountOut = 0;
	*backCountOut = 0;

	frontCount = 0;
	backCount = 0;

	frontDist = dist + 0.001f;
	backDist = dist - 0.001f;

	for (j = 0; j < vertCount; j++)
	{
		sides[j] = 2;

		if (coords[j][axis] > frontDist)
		{
			sides[j] = 0;
			frontCount++;
		}
		else if (coords[j][axis] < backDist)
		{
			sides[j] = 1;
			backCount++;
		}
	}

	if (backCount == 0)
	{
		memcpy(coordsFront, coords, vertCount * sizeof(float[2]));
		*frontCountOut = vertCount;
	}
	else if (frontCount == 0)
	{
		memcpy(coordsBack, coords, vertCount * sizeof(float[2]));
		*backCountOut = vertCount;
	}
	else
	{
		j = vertCount - 1;

		for (i = 0; i < vertCount; j = i, i++)
		{
			if (sides[j] == 2)
			{
				Vector2Copy(coords[j], coordsFront[*frontCountOut]);
				(*frontCountOut)++;
				Vector2Copy(coords[j], coordsBack[*backCountOut]);
				(*backCountOut)++;
			}
			else
			{
				if (sides[j] == 0)
				{
					Vector2Copy(coords[j], coordsFront[*frontCountOut]);
					(*frontCountOut)++;
				}
				else if (sides[j] == 1)
				{
					Vector2Copy(coords[j], coordsBack[*backCountOut]);
					(*backCountOut)++;
				}

				if (sides[i] != 2 && sides[i] != sides[j])
				{
					mid[1 - axis] = (coords[i][1 - axis] - coords[j][1 - axis]) * ((coords[j][axis] - dist) / (coords[j][axis] - coords[i][axis])) + coords[j][1 - axis];
					mid[axis] = dist;

					Vector2Copy(mid, coordsFront[*frontCountOut]);
					(*frontCountOut)++;
					Vector2Copy(mid, coordsBack[*backCountOut]);
					(*backCountOut)++;
				}
			}
		}

		if (*frontCountOut > MAX_VERTS_PER_POLY || *backCountOut > MAX_VERTS_PER_POLY)
			Error("MAX_VERTS_PER_POLY exceeded on 2d poly\n");
	}
}

static void SwapInt(int *a, int *b)
{
	int temp;

	temp = *a;
	*a = *b;
	*b = temp;
}

void Poly2dSubdivideGrid(poly2dBuf_t *scratch, int vertCount, int countX, int countY, float startX, float startY, float stepX, float stepY, Poly2dGridCallback_t callback, void *userData)
{
	int y;
	int rowVertCount;
	float area;
	float curX;
	int curVertCount;
	int idxD;
	int idxA;
	float center[2];
	float maxArea;
	int i;
	float minArea;
	int x;
	int frontCount;
	float curY;
	int idxB;
	int idxC;
	int cellVertCount;
	double inv;

	minArea = stepX * stepY * 2.0000002e-06f;
	maxArea = stepX * stepY * 0.5f;

	idxA = 0;
	curVertCount = vertCount;
	idxB = 1;
	idxC = 2;
	idxD = 3;
	curY = startY;

	for (y = 0; y < countY && curVertCount != 0; y++)
	{
		if (y == countY - 1)
		{
			idxB = idxA;
			rowVertCount = curVertCount;
		}
		else
		{
			curY = curY + stepY;

			Poly2dSplitByAxis(scratch[idxA], curVertCount, 1, curY, scratch[idxD], &frontCount, scratch[idxB], &rowVertCount);

			SwapInt(&idxA, &idxD);
			curVertCount = frontCount;
		}

		curX = startX;

		for (x = 0; x < countX && rowVertCount != 0; x++)
		{
			if (x == countX - 1)
			{
				SwapInt(&idxB, &idxC);
				cellVertCount = rowVertCount;
			}
			else
			{
				curX = curX + stepX;

				Poly2dSplitByAxis(scratch[idxB], rowVertCount, 0, curX, scratch[idxD], &frontCount, scratch[idxC], &cellVertCount);

				SwapInt(&idxB, &idxD);
				rowVertCount = frontCount;
			}

			if (cellVertCount >= 3)
			{
				area = (float)fabs(Poly2dAreaAndCentroid(scratch[idxC], cellVertCount, center));

				if (!(area < minArea))
				{
					if (area < maxArea)
					{
						center[0] = 0;
						center[1] = 0;

						for (i = 0; i < cellVertCount; i++)
						{
							center[0] = center[0] + scratch[idxC][i][0];
							center[1] = center[1] + scratch[idxC][i][1];
						}

						inv = 1.0f / cellVertCount;
						center[0] = center[0] * inv;
						center[1] = center[1] * inv;
					}

					callback(area, center, scratch[idxC], cellVertCount, userData);
				}
			}
		}
	}
}
