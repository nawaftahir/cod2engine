#include "cg_local.h"

#include <math.h>

extern const dvar_t *cg_hudCompassSize;
extern const dvar_t *cg_hudCompassMinRange;
extern const dvar_t *cg_hudCompassMinRadius;
extern const dvar_t *cg_hudCompassMaxRange;
extern const dvar_t *cg_hudCompassSoundPingFadeTime;
extern const dvar_t *hud_fade_compass;

extern float CG_FadeHudMenu(const dvar_t *fadeDvar, int displayStartTime, int duration);
extern void CG_UpdateCompPointerOrientation(void);
extern void UI_DrawHandlePic(float x, float y, float w, float h, int horzAlign, int vertAlign, const vec_t *color, Material *material);
extern void CG_DrawRotatedPic(float x, float y, float width, float height, int horzAlign, int vertAlign, float angle, const vec_t *color, Material *material);

extern float vectoyaw( const vec3_t vec );
extern float AngleNormalize360( float angle );

extern void G_GetClientActorIndexAndTeam(int iEntNum, int *actorIndex, int *team);
extern int G_GetClientActorFriendlyIndex(int iEntNum);
extern int G_GetClientTankIndex(int iEntNum);

void CG_CompassApplyPointerRadiusScale(float *radiusScale);
void CG_CompassAddWeaponPingInfo(centity_t *cent, const vec_t *origin, int msec);
void CG_DrawCompassActors(const rectDef_t *rect, Material *material, vec_t *color);
void CG_DrawCompassTanks(const rectDef_t *rect, Material *material, vec_t *color);

void CG_CompassAddWeaponPingInfo(centity_t *cent, const vec_t *origin, int msec)
{
    int actorIndex;
    int actorTeam;

    if (cent->nextState.eType == 11)
        return;

    G_GetClientActorIndexAndTeam(cent->nextState.number, &actorIndex, &actorTeam);
    if (actorTeam == 3 || actorTeam == 4)
        return;

    cg->compassActors[actorIndex].beginFadeTime = cg->time + msec;
    cg->compassActors[actorIndex].enemy = actorTeam == 1;
    if (actorTeam == 1)
    {
        cg->compassActors[actorIndex].lastPos[0] = origin[0];
        cg->compassActors[actorIndex].lastPos[1] = origin[1];
    }
}

void CG_CompassApplyPointerRadiusScale(float *radiusScale)
{
    *radiusScale *= cg_hudCompassSize->current.decimal * 43.75;
}
void CG_CalcCompassPointerRadius(float dist, float *radius)
{
    *radius = (dist - cg_hudCompassMinRange->current.decimal) / (cg_hudCompassMaxRange->current.decimal - cg_hudCompassMinRange->current.decimal);
    *radius *= 1.0f - cg_hudCompassMinRadius->current.decimal;
    *radius += cg_hudCompassMinRadius->current.decimal;
    CG_CompassApplyPointerRadiusScale(radius);
}

void CompassIconSize(float *w, float *h)
{
    *w = cg_hudCompassSize->current.decimal * 10.0f;
    *h = cg_hudCompassSize->current.decimal * 10.0f;
}

// consistent float precision from here on
#pragma optimize("p", on)

void CG_DrawCompassActors(const rectDef_t *rect, Material *material, vec_t *color)
{
    int num;
    int index;
    float centerX;
    float centerY;
    float dist;
    float yawTo;
    float radius;
    float s;
    float c;
    float x;
    float y;
    float w;
    float h;
    float compassFadeOutAlpha;
    vec2_t posDelta;
    vec4_t fadedColor;
    centity_t *cent;
    compassactor_t *actor;
    Material *drawMaterial;

    compassFadeOutAlpha = CG_FadeHudMenu(hud_fade_compass, cg->compassFadeTime, I_fround(hud_fade_compass->current.decimal * 1000.0f));
    if (compassFadeOutAlpha == 0.0f)
        return;

    for (num = 0; num < cg->nextSnap->numEntities; num++)
    {
        cent = &cg_entities[cg->nextSnap->entityNums[num]];
        if (cent->nextState.eType != 9)
            continue;
        index = G_GetClientActorFriendlyIndex(cg->nextSnap->entityNums[num]);
        if (index < 0)
            continue;

        cg->compassActors[index].lastUpdate = cg->time;
        cg->compassActors[index].lastPos[0] = cent->lerpOrigin[0];
        cg->compassActors[index].lastPos[1] = cent->lerpOrigin[1];
        cg->compassActors[index].lastYaw = cent->lerpAngles[1];
    }

    CG_UpdateCompPointerOrientation();

    centerX = rect->x + rect->w * cg_hudCompassSize->current.decimal * 0.5f;
    centerY = rect->y + rect->h - ( cg_hudCompassSize->current.decimal * rect->h * 0.5f );

    fadedColor[0] = color[0];
    fadedColor[1] = color[1];
    fadedColor[2] = color[2];
    fadedColor[3] = color[3];

    for (num = 0, actor = cg->compassActors; num < 32; num++, actor++)
    {
        if (actor->lastUpdate > cg->time)
            actor->lastUpdate = 0;
        if (actor->lastUpdate < cg->time - 800)
            continue;

        const float *lastPos = cg->compassActors[num].lastPos;
        posDelta[0] = lastPos[0] - cg->refdef.vieworg[0];
        posDelta[1] = lastPos[1] - cg->refdef.vieworg[1];
        yawTo = AngleNormalize360(vectoyaw(posDelta) - cg->compPointerYaw);
        dist = Vec2Length(posDelta);
        if (dist > cg_hudCompassMaxRange->current.decimal)
            dist = cg_hudCompassMaxRange->current.decimal;

        CG_CalcCompassPointerRadius(dist, &radius);
        FastSinCos((yawTo * 0.017453292f), &s, &c);
        CompassIconSize(&w, &h);
        x = centerX - w * 0.5f - s * radius;
        y = centerY - h * 0.5f - c * radius;
        yawTo = AngleNormalize360(cg->refdefViewAngles[1] - cg->compassActors[num].lastYaw);

        drawMaterial = NULL;
        if ((float)actor->beginFadeTime + (cg_hudCompassSoundPingFadeTime->current.decimal * 1000.0f) >= (float)cg->time)
        {
            if (actor->beginFadeTime >= cg->time)
                fadedColor[3] = 1.0f;
            else
                fadedColor[3] = 1.0f - (float)(cg->time - actor->beginFadeTime) / (cg_hudCompassSoundPingFadeTime->current.decimal * 1000.0f);
            drawMaterial = cgs->media.compassping_friendlyfiring;
        }

        if (compassFadeOutAlpha < color[3])
            color[3] = compassFadeOutAlpha;
        if (compassFadeOutAlpha < fadedColor[3])
            fadedColor[3] = compassFadeOutAlpha;

        if (!drawMaterial || fadedColor[3] != 1.0f)
            CG_DrawRotatedPic(x, y, w, h, rect->horzAlign, rect->vertAlign, yawTo, color, material);
        if (drawMaterial)
            CG_DrawRotatedPic(x, y, w, h, rect->horzAlign, rect->vertAlign, yawTo, fadedColor, drawMaterial);
    }

    for (num = 0, actor = cg->compassActors; num < 32; num++, actor++)
    {
        if (!actor->enemy)
            continue;
        if (cg_hudCompassSoundPingFadeTime->current.decimal * 1000.0f + (float)actor->beginFadeTime < (float)cg->time)
            continue;
        if (!actor->beginFadeTime)
            continue;

        posDelta[0] = actor->lastPos[0] - cg->refdef.vieworg[0];
        posDelta[1] = actor->lastPos[1] - cg->refdef.vieworg[1];
        yawTo = AngleNormalize360(vectoyaw(posDelta) - cg->compPointerYaw);
        dist = Vec2Length(posDelta);
        if (dist > cg_hudCompassMaxRange->current.decimal)
            dist = cg_hudCompassMaxRange->current.decimal;

        CG_CalcCompassPointerRadius(dist, &radius);
        FastSinCos((yawTo * 0.017453292f), &s, &c);
        CompassIconSize(&w, &h);
        x = centerX - w * 0.5f - s * radius;
        y = centerY - h * 0.5f - c * radius;

        if (actor->beginFadeTime >= cg->time)
            fadedColor[3] = 1.0f;
        else
            fadedColor[3] = 1.0f - (float)(cg->time - actor->beginFadeTime) / (cg_hudCompassSoundPingFadeTime->current.decimal * 1000.0f);
        if (compassFadeOutAlpha < fadedColor[3])
            fadedColor[3] = compassFadeOutAlpha;

        UI_DrawHandlePic(x, y, w, h, rect->horzAlign, rect->vertAlign, fadedColor, cgs->media.compassping_enemyfiring);
    }
}

void CG_DrawCompassTanks(const rectDef_t *rect, Material *material, vec_t *color)
{
    int num;
    int index;
    float centerX;
    float centerY;
    float dist;
    float yawTo;
    float radius;
    float s;
    float c;
    float x;
    float y;
    float w;
    float h;
    float compassFadeOutAlpha;
    vec2_t posDelta;
    vec4_t fadedColor;
    centity_t *cent;
    compasstank_t *tank;

    compassFadeOutAlpha = CG_FadeHudMenu(hud_fade_compass, cg->compassFadeTime, I_fround(hud_fade_compass->current.decimal * 1000.0f));
    if (compassFadeOutAlpha == 0.0f)
        return;

    for (num = 0; num < cg->nextSnap->numEntities; num++)
    {
        cent = &cg_entities[cg->nextSnap->entityNums[num]];
        if (cent->nextState.eType != 12)
            continue;
        index = G_GetClientTankIndex(cg->nextSnap->entityNums[num]);
        if (index < 0)
            continue;

        cg->compassTanks[index].lastUpdate = cg->time;
        cg->compassTanks[index].lastPos[0] = cent->lerpOrigin[0];
        cg->compassTanks[index].lastPos[1] = cent->lerpOrigin[1];
        cg->compassTanks[index].lastYaw = cent->lerpAngles[1];
    }

    CG_UpdateCompPointerOrientation();

    centerX = rect->x + rect->w * cg_hudCompassSize->current.decimal * 0.5f;
    centerY = rect->y + cg_hudCompassSize->current.decimal * rect->h * 0.5f - (cg_hudCompassSize->current.decimal - 1.0f) * rect->h;

    fadedColor[0] = color[0];
    fadedColor[1] = color[1];
    fadedColor[2] = color[2];
    fadedColor[3] = color[3];

    for (num = 0, tank = cg->compassTanks; num < 64; num++, tank++)
    {
        if (tank->lastUpdate > cg->time)
            tank->lastUpdate = 0;
        if (tank->lastUpdate < cg->time - 800)
            continue;

        if (fabs(cg->compassTanks[num].lastPos[0]) <= 1.0f && fabs(cg->compassTanks[num].lastPos[1]) <= 1.0f)
        {
            yawTo = AngleNormalize360(vectoyaw(cg->compassTanks[num].lastPos) - cg->compPointerYaw);
            dist = cg_hudCompassMaxRange->current.decimal;
        }
        else
        {
            posDelta[0] = cg->compassTanks[num].lastPos[0] - cg->refdef.vieworg[0];
            posDelta[1] = cg->compassTanks[num].lastPos[1] - cg->refdef.vieworg[1];
            yawTo = AngleNormalize360(vectoyaw(posDelta) - cg->compPointerYaw);
            dist = Vec2Length(posDelta);
        }
        if (dist > cg_hudCompassMaxRange->current.decimal)
            dist = cg_hudCompassMaxRange->current.decimal;

        CG_CalcCompassPointerRadius(dist, &radius);
        FastSinCos((yawTo * 0.017453292f), &s, &c);
        w = cg_hudCompassSize->current.decimal * 16.0f;
        h = cg_hudCompassSize->current.decimal * 16.0f;
        x = centerX - w * 0.5f - s * radius;
        y = centerY - h * 0.5f - c * radius;
        yawTo = AngleNormalize360(cg->refdefViewAngles[1] - cg->compassTanks[num].lastYaw);

        if (compassFadeOutAlpha < fadedColor[3])
            fadedColor[3] = compassFadeOutAlpha;
        CG_DrawRotatedPic(x, y, w, h, rect->horzAlign, rect->vertAlign, yawTo, fadedColor, material);
    }
}
