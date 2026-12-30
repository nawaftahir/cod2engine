#pragma once
#include <stddef.h>
struct GfxEntity;
struct GfxSceneDef
{
    int time;
    float floatTime;
    int entityCount;
    GfxEntity *entities;
};
struct GfxLodParms
{
    float origin[3];
    float scale;
    float bias;
};

