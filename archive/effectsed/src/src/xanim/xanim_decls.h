#pragma once
#include "xanim_public.h"
extern "C" int DObjBad(const DObj_s *obj);
struct Material *XModelGetSkins(const XModel *model);
int XModelGetMemUsage(const XModel *model);
const char *XModelGetLodName(const XModel *model, int lod);
void *DObjGetModelSurface(const DObj *obj, int modelIndex, int surfIndex, int lod);
int DObjGetNumModels(const DObj_s *obj);
int DObjGetSurfaceCount(const DObj_s *obj, const char *lods);
int DObjGetSurfaceList(const DObj *obj, DObjSurfRef *list, unsigned int *surfPartBits, const char *lods);
const char *DObjGetModelSurfaceName(const DObj *obj, int modelIndex, int subMatIndex, int lod);
void DObjGetMatrixArray(const DObj_s *obj, const int *partBits, DObjSkelMat *skelMat);
int DObjGetMatOffset(const DObj_s *obj, int modelIndex);
void DObjGetBoneInfo(const DObj *obj, XBoneInfo **boneInfo);
int DObjGetModelLodForDist(const DObj_s *obj, int modelIndex, float dist);
float DObjGetMaxLodOutDist(const DObj_s *obj);
void DObjSetModel(DObj_s *obj, XModel *model);
void DObjCompleteHierarchyBits(DObj_s *obj, int *partBits);
void XModelSetLodOverride(int lodLevel, float dist);
const char *XModelGetSurfaceName(const XModel *model, int subMatIndex, int lod);
char *XModelGetBasePoseOffset(const XModel *model, int skelMatBoneOffset);
