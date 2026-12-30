#pragma once
#include "cod2rad.h"

struct XModel;

void ModelCollision_AddStaticModel(XModel *xmodel, const float *scale, const orientation_t *orient, float *outCenter, float *outBoxHeight);
void ModelCollision_BuildCellTree(const float *mins, const float *maxs);
bool ModelCollision_TraceLine(const float *start, const float *end);
