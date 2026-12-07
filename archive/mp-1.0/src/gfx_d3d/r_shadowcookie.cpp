// Retail PC candidate selection 10027d00/573; name supported by KisakCOD.
#include <algorithm>
#include "gfx.h"
#include "r_scene_commands.h"

typedef char shadow_entity_size[(sizeof(GfxEntity) == 0x74) ? 1 : -1];
typedef char shadow_scene_entity_size[(sizeof(GfxSceneEntity) == 0x34) ? 1 : -1];
typedef char shadow_scene_entities[(offsetof(GfxScene, sceneEnts) == 0x5c4) ? 1 : -1];
typedef char shadow_origin_offset[(offsetof(GfxEntity, origin) == 0x3c) ? 1 : -1];

ShadowCookieGlob shadowCookieGlob;

// Retail 100016e9: inlined into R_LoadWorld.
void Com_Memset(void *dest, const int val, int count);

// Shadow-cookie command generation.
extern DxGlobals dx;
extern const dvar_t *sc_debugCasterCount;
extern const dvar_t *sc_debugReceiverCount;
extern const dvar_t *sc_blur;
extern const dvar_t *r_zFeather;
int R_BeginDrawGroupSection(int group);
void R_BeginDrawGroupLoop(int group, int view);
int R_EndDrawGroupLoop(int group, int view);
void R_EndDrawGroupSection(int group);
void R_AddCmdSetRenderTarget(GfxRenderTargetId renderTargetId);
void R_AddCmdSetViewport(int x, int y, int width, int height);
void R_AddCmdClearScreen(int whichToClear, const float *color, float depth, int stencil);
void R_AddCmdBeginView(int viewCount, const GfxSceneDef *sceneDef,
    const GfxViewParms *viewParms, const GfxLodParms *lodParms);
void R_AddCmdDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount,
    MaterialTechniqueType technique, GfxDrawSurfOrder order);
void R_AddCmdShadowCookie(const RcWords16 *data, int extra);
void R_AddCmdHeaderOnly1C();
void qsortDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount);

typedef char shadowDrawLayoutCheck[
    sizeof(ShadowCookie) == 108 && offsetof(ShadowCookie, fade) == 104 &&
    offsetof(ShadowCookie, shadowViewParms) == 100 &&
    offsetof(ShadowCookieList, cookieCount) == 0xa20 &&
    sizeof(RcWords16) == 64 ? 1 : -1];

// Shadow selection and cookie creation.
extern const dvar_t *sc_length;
extern const dvar_t *sc_fadeRange;
extern const dvar_t *sc_wantCount;
extern const dvar_t *sc_wantCountMargin;
extern const dvar_t *sc_shadowInRate;
extern const dvar_t *sc_shadowOutRate;
void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_SkinXModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_SkinSceneDObj(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_SkinSceneEnt(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_AddXModelSurfaces(int entIndex);
void R_FrustumClipPlanes(const D3DMATRIX *viewProjection, const vec4_t *sides,
    int sideCount, DpvsPlane *planes);
void MatrixMultiply44(const float first[4][4], const float second[4][4], float out[4][4]);
void MatrixInverse44(const float *matrix, float *out);

// Retail 10027c80/116: the overlay is square and uses one quarter of video width.
extern vidConfig_t vidConfig;
void MatrixIdentity44(float matrix[4][4]);
void R_AddCmdDrawStretchPic(float x, float y, float width, float height,
    float s0, float t0, float s1, float t1, const vec_t *color, MaterialHandle material);
void R_PopulateCandidates(const float *viewOrigin, ShadowCandidate *candidates);
void R_ResetShadowCookies();
void R_EmitShadowCookieSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount, MaterialTechniqueType technique);
void R_ClearShadowReceiverTarget();
void R_ClearShadowCookieTarget(const float *color);
void R_DrawShadowCookies(int viewIndex, const GfxViewParms *viewParms,
    const ShadowCookieList *shadows);
static bool R_ShadowCandidatePred(const ShadowCandidate &a, const ShadowCandidate &b);
static void R_GetSunAxes(vec3_t *axis);
static void R_GenerateShadowCookieViewParms(GfxViewParms *view, const float *mins, const float *maxs);
static bool R_OutsideOfShadowFrustumPlanes(const DpvsPlane *planes, const float *bounds);
void R_DecomposeSort(unsigned int sortValue, int *entIndex, const Material **material, int *lmapIndex);
static void R_AddShadowReceivers(ShadowCookie *cookie, int sourceCount, int casterIndex);
static void R_AddShadowCookie(const GfxViewParms *viewParms, int sourceCount,
    int entIndex, float fade, ShadowCookieList *shadows);
void R_BuildShadowCookieList(const GfxViewParms *viewParms, const ShadowCandidate *candidates,
    ShadowCookieList *shadows);
void R_DrawShadowCookieOverlay();

// Retail 10027170/30; the original VC7.1 STL supplies the sort implementation.
static bool R_ShadowCandidatePred(const ShadowCandidate &a, const ShadowCandidate &b)
{
    return a.weight < b.weight;
}

// Retail 10027930/839: a new empty group still selects/clears its receiver target.
// CoD4 name; Retail out-of-line copy 10027190/27.
void R_EmitShadowCookieSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount, MaterialTechniqueType technique)
{
    qsortDrawSurfs(drawSurfs, drawSurfCount);
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, technique, (GfxDrawSurfOrder)0);
}

// Retail 100271b0/220: choose a stable perpendicular to the incoming sun ray.
#pragma optimize("p", on)

static void R_GetSunAxes(vec3_t *axis)
{
    VectorNegate(rgp.world->sunLight.position, axis[0]);
    if (axis[0][1] * axis[0][1] + axis[0][0] * axis[0][0] < 0.1f)
        VectorSet(axis[2], 1.0f, 0.0f, 0.0f);
    else
        VectorSet(axis[2], 0.0f, 0.0f, 1.0f);
    Vec3Cross(axis[2], axis[0], axis[1]);
    Vec3Normalize(axis[1]);
    Vec3Cross(axis[0], axis[1], axis[2]);
}

// Retail 10027290/673: orthographic shadow projection includes the128px border.
static void R_GenerateShadowCookieViewParms(GfxViewParms *view, const float *mins, const float *maxs)
{
    // stand-in: a named double only sets the the compiler alignment level that pads R_AddShadowCookie's frame
    double unused = 0.0;
    vec3_t axis[3];
    R_GetSunAxes(axis);
    VectorNegate(axis[1], axis[1]);
    vec3_t projectedMaxs, projectedMins;
    for (int corner = 0; corner != 8; ++corner)
    {
        vec3_t point;
        if (corner & 1)
            point[0] = maxs[0];
        else
            point[0] = mins[0];
        if (corner & 2)
            point[1] = maxs[1];
        else
            point[1] = mins[1];
        if (corner & 4)
            point[2] = maxs[2];
        else
            point[2] = mins[2];
        for (int i = 0; i != 3; ++i)
        {
            // triple parens: retail schedule
            float coordinate = (((point[0] * axis[i][0] + point[1] * axis[i][1] + point[2] * axis[i][2])));
            if (!corner || coordinate > projectedMaxs[i])
                projectedMaxs[i] = coordinate;
            if (!corner || coordinate < projectedMins[i])
                projectedMins[i] = coordinate;
        }
    }
    for (int i = 0; i != 3; ++i)
    {
        int column = (i + 2) % 3;
        float scale = projectedMaxs[i] - projectedMins[i];
        scale = 2.0f / scale;
        scale *= 0.9375f;
        if (column != 2)
        {
            for (int row = 0; row < 3; ++row)
                view->viewMatrix.m[row][column] = axis[i][row] * scale;
            view->viewMatrix.m[3][column] = (projectedMins[i] + projectedMaxs[i]) * -0.5f * scale;
        }
        else
        {
            for (int row = 0; row < 3; ++row)
                view->viewMatrix.m[row][column] = axis[i][row];
            view->viewMatrix.m[3][column] = (projectedMins[i] + projectedMaxs[i]) * -0.5f;
            float invLength = 1.0f / sc_length->current.value;
            for (int row = 0; row < 4; ++row)
                view->viewMatrix.m[row][column] *= invLength;
        }
    }
    view->viewMatrix.m[0][3] = 0.0f;
    view->viewMatrix.m[1][3] = 0.0f;
    view->viewMatrix.m[2][3] = 0.0f;
    view->viewMatrix.m[3][3] = 1.0f;
    AxisCopy(axis, view->axis);
    VectorClear(view->origin);
    memset(&view->projectionMatrix, 0, sizeof(view->projectionMatrix));
    float (*projection)[4] = (float (*)[4])&view->projectionMatrix;
    projection[2][2] = 0.5f;
    projection[3][2] = 0.5f;
    projection[0][0] = 0.9843749403953552f;
    projection[1][1] = 0.9843749403953552f;
    projection[3][3] = 1.0f;
    view->depthHackNearClip = -view->projectionMatrix.m[3][2];
    MatrixMultiply44((const float (*)[4])&view->viewMatrix,
        (const float (*)[4])&view->projectionMatrix, (float (*)[4])&view->viewProjectionMatrix);
    MatrixInverse44((const float *)&view->viewProjectionMatrix, (float *)&view->inverseViewProjectionMatrix);
    view->viewport.X = 0;
    view->viewport.Y = 0;
    view->viewport.Width = 128;
    view->viewport.Height = 128;
    view->viewport.MinZ = 0.0f;
    view->viewport.MaxZ = 1.0f;
}

// Retail 10027540/69: all five planes test the far corner of receiver bounds.
#pragma optimize("p", off)
static bool R_OutsideOfShadowFrustumPlanes(const DpvsPlane *planes, const float *bounds)
{
    for (int i = 0; i != 5; ++i)
    {
        const DpvsPlane *plane = &planes[i];
        float dist = *(const float *)((const byte *)bounds + plane->side[0]) * plane->coeffs[0];
        dist += *(const float *)((const byte *)bounds + plane->side[1]) * plane->coeffs[1];
        dist += *(const float *)((const byte *)bounds + plane->side[2]) * plane->coeffs[2];
        dist += plane->coeffs[3];
        if (dist <= 0.0f)
            return true;
    }
    return false;
}
#pragma optimize("p", on)

// Retail 10027590/303: ignore the caster itself and surfaces without receiver technique32.
// KisakCOD name (likely); Retail 101904a8.
static const vec4_t shadowFrustumSidePlanes[5] = {{-1.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f},
    {0.0f, -1.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}};

static void R_AddShadowReceivers(ShadowCookie *cookie, int sourceCount, int casterIndex)
{
    cookie->firstReceiverDrawSurf = cookie->firstUnusedDrawSurf = scene.drawSurfCount;
    DpvsPlane planes[5];
    R_FrustumClipPlanes(&cookie->shadowViewParms->viewMatrix, shadowFrustumSidePlanes, 5, planes);
    for (int i = 0; i != sourceCount; ++i)
    {
        const GfxDrawSurf *surf = &scene.drawSurfs[i];
        unsigned int key = surf->sort;
        int entIndex;
        const Material *material;
        int lmapIndex;
        R_DecomposeSort(key, &entIndex, &material, &lmapIndex);
        if (!material->techniqueSet->techniques[32] || entIndex == casterIndex)
            continue;
        const float *bounds;
        if (*surf->surface == 6)
            bounds = (const float *)((const srfTriangles_t *)surf->surface)->bounds;
        else if (entIndex < 2046 && (scene.def.entities[entIndex].renderFxFlags & 0x100))
            bounds = scene.sceneEnts[entIndex].curMins;
        else
            continue;
        if (R_OutsideOfShadowFrustumPlanes(planes, bounds))
            continue;
        scene.drawSurfs[cookie->firstUnusedDrawSurf] = *surf;
        ++cookie->firstUnusedDrawSurf;
        ++scene.drawSurfCount;
        ++frontEndDataOut->drawSurfCount;
    }
}

// Retail 100276d0/499: degenerate caster bounds do not allocate a cookie or view.
#pragma optimize("p", off)
GfxViewParms *R_AllocViewParms();
static void R_AddShadowCookie(const GfxViewParms *viewParms, int sourceCount,
    int entIndex, float fade, ShadowCookieList *shadows)
{
    GfxSceneEntity *sceneEnt = &scene.sceneEnts[entIndex];
    GfxEntity *ent = &scene.def.entities[entIndex];
    ri.CG_UsedDObjCalcPose(sceneEnt->cent);
    R_UpdateXModelBounds(sceneEnt, ent);
    vec3_t size;
    VectorSubtract(sceneEnt->curMaxs, sceneEnt->curMins, size);
    if (size[0] * size[0] + size[1] * size[1] + size[2] * size[2] == 0.0f)
        return;
    ShadowCookie *cookie = &shadows->cookies[shadows->cookieCount++];
    cookie->shadowViewParms = R_AllocViewParms();
    R_GenerateShadowCookieViewParms(cookie->shadowViewParms, sceneEnt->curMins, sceneEnt->curMaxs);
    cookie->fade = fade;
    cookie->shadowLookupMatrix = cookie->shadowViewParms->viewProjectionMatrix;
    cookie->shadowLookupMatrix.m[0][1] *= -1.0f;
    cookie->shadowLookupMatrix.m[1][1] *= -1.0f;
    cookie->shadowLookupMatrix.m[2][1] *= -1.0f;
    cookie->shadowLookupMatrix.m[3][1] *= -1.0f;
    for (int i = 0; i < 2; ++i)
    {
        for (int j = 0; j < 3; ++j)
            cookie->shadowLookupMatrix.m[j][i] *= 0.5f;
        cookie->shadowLookupMatrix.m[3][i] = (cookie->shadowLookupMatrix.m[3][i] + 1.0f) * 0.5f;
    }
    VectorCopy(sceneEnt->curMins, cookie->boxMin);
    VectorCopy(sceneEnt->curMaxs, cookie->boxMax);
    cookie->firstCasterDrawSurf = scene.drawSurfCount;
    if (shadows->cookieCount <= sc_debugCasterCount->current.integer)
    {
        rg.debugViewParms = viewParms;
        ri.CG_CullIn(sceneEnt->cent);
        if (ent->reType == 1)
            R_SkinXModel(sceneEnt, ent, -1);
        else
            R_SkinSceneDObj(sceneEnt, ent);
        R_AddXModelSurfaces(entIndex);
    }
    R_AddShadowReceivers(cookie, sourceCount, entIndex);
}
// Name unconfirmed; Retail out-of-line copy 100278d0/19 (color in eax).
void R_ClearShadowCookieTarget(const float *color)
{
    R_AddCmdClearScreen(7, color, 1.0f, 0);
}

// Name unconfirmed; Retail out-of-line copy 100278f0/53.
void R_ClearShadowReceiverTarget()
{
    if (r_rendererInUse->current.integer != 2 && r_zFeather->current.enabled
        && dx.renderTargets[6].colorSurface)
        R_AddCmdClearScreen(1, colorWhite, 0.0f, 0);
}

void R_DrawShadowCookies(int viewIndex, const GfxViewParms *viewParms,
    const ShadowCookieList *shadows)
{
    bool first = !R_BeginDrawGroupSection(1);
    R_BeginDrawGroupLoop(1, viewIndex);
    float clearColor[4] = {0.5f, 0.5f, 0.5f, 0.0f};
    for (int i = 0; i != shadows->cookieCount; ++i)
    {
        {
            const ShadowCookie *cookie = &shadows->cookies[i];
            int receiverCount = cookie->firstUnusedDrawSurf - cookie->firstReceiverDrawSurf;
            int casterCount = cookie->firstReceiverDrawSurf - cookie->firstCasterDrawSurf;
            if (!receiverCount || !casterCount || i >= sc_debugCasterCount->current.integer)
                continue;
            {
                R_AddCmdShadowCookie((const RcWords16 *)&cookie->shadowLookupMatrix, *(const int *)&cookie->fade);
                R_AddCmdSetRenderTarget((GfxRenderTargetId)4);
                R_ClearShadowCookieTarget(clearColor);
                R_AddCmdBeginView(scene.viewCount, &scene.def, cookie->shadowViewParms, &rg.lodParms);
                R_AddCmdSetViewport(1, 1, 126, 126);
                GfxDrawSurf *drawSurfs = scene.drawSurfs + cookie->firstCasterDrawSurf;
                R_EmitShadowCookieSurfs(drawSurfs, casterCount, (MaterialTechniqueType)0x1f);
                R_AddCmdSetViewport(0, 0, 128, 128);
                if (sc_blur->current.integer)
                    R_AddCmdHeaderOnly1C();
                R_AddCmdSetRenderTarget((GfxRenderTargetId)3);
                if (first)
                {
                    first = false;
                    R_ClearShadowReceiverTarget();
                }
                R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
                if (i < sc_debugReceiverCount->current.integer)
                {
                    drawSurfs = scene.drawSurfs + cookie->firstReceiverDrawSurf;
                    R_EmitShadowCookieSurfs(drawSurfs, receiverCount, (MaterialTechniqueType)0x20);
                }
            }
        }
    }
    if (first)
    {
        R_AddCmdSetRenderTarget((GfxRenderTargetId)3);
        R_ClearShadowReceiverTarget();
    }
    R_EndDrawGroupLoop(1, viewIndex);
    R_EndDrawGroupSection(1);
}

void R_DrawShadowCookieOverlay()
{
    float size = (float)vidConfig.width * 0.25f;
    RcWords16 identity;
    MatrixIdentity44((float (*)[4])&identity);
    R_AddCmdShadowCookie(&identity, 0x3f800000);
    R_AddCmdDrawStretchPic(4.0f, 4.0f, size, size,
        0.0f, 0.0f, 1.0f, 1.0f, colorWhite, rgp.shadowCookieOverlayMaterial);
}

#pragma optimize("p", on)

void R_PopulateCandidates(const float *viewOrigin, ShadowCandidate *candidates)
{
    int candidateIndex;
    for (candidateIndex = 0; candidateIndex != 24; ++candidateIndex)
    {
        candidates[candidateIndex].entIndex = -1;
        candidates[candidateIndex].weight = 100000000.0f;
    }
    ShadowCandidate *worstCandidate = candidates;
    for (int entIndex = 0; entIndex < scene.def.entityCount; ++entIndex)
    {
        const GfxEntity *ent = &scene.def.entities[entIndex];
        int shadowHint;
        vec3_t mins, maxs, size, sizeSquared, diff;
        if (ent->reType != 0 || (ent->renderFxFlags & 8))
            continue;
        shadowHint = ent->renderFxFlags & 0xe00;
        if (shadowHint == 0x200)
            continue;
        ri.DObjGetBounds(scene.sceneEnts[entIndex].u.obj, mins, maxs);
        VectorSubtract(maxs, mins, size);
        Vec3Mul(size, size, sizeSquared);
        int majorAxis = sizeSquared[1] > sizeSquared[0] ? 1 : 0;
        if (sizeSquared[2] > sizeSquared[majorAxis])
            majorAxis = 2;
        float majorAxisLength = size[majorAxis];
        if (majorAxisLength == 0.0f)
            continue;
        VectorSubtract(ent->origin, viewOrigin, diff);
        float entityDistance = VectorLength(diff);
        float entityWeight = entityDistance / majorAxisLength;
        // The original cutoff and replacement branches accept unordered values.
        if (entityWeight >= 100000000.0f)
            continue;
        if (shadowHint == 0x800)
            entityWeight = 0.0f;
        else if (shadowHint == 0x600)
            entityWeight *= 0.25f;
        else if (shadowHint == 0x400)
            entityWeight *= 4.0f;
        if (!(entityWeight > worstCandidate->weight))
        {
            worstCandidate->entIndex = entIndex;
            worstCandidate->weight = entityWeight;
            worstCandidate = candidates;
            for (candidateIndex = 1; candidateIndex != 24; ++candidateIndex)
                if (candidates[candidateIndex].weight > worstCandidate->weight)
                    worstCandidate = &candidates[candidateIndex];
        }
    }
}

#pragma optimize("p", off)
// Retail 10027f40/408: weight cap adapts to requested count and elapsed scene time.
void R_BuildShadowCookieList(const GfxViewParms *viewParms, const ShadowCandidate *candidates,
    ShadowCookieList *shadows)
{
    shadows->cookieCount = 0;
    int sourceCount = scene.drawSurfCount;
    float fullFade = (1.0f - sc_fadeRange->current.value) * shadowCookieGlob.weightCap;
    float fadeScale = 1.0f / (shadowCookieGlob.weightCap * sc_fadeRange->current.value);
    int change = 0;
    // retail sets change = -1 on the loop exit edge, skipped by the breaks
    for (int i = 0; i != 24 || (change = -1, false); ++i)
    {
        int entIndex = candidates[i].entIndex;
        if (entIndex == -1)
            break;
        float weight = candidates[i].weight;
        if (weight > shadowCookieGlob.weightCap)
        {
            if (i > sc_wantCount->current.integer + sc_wantCountMargin->current.integer)
                change = -1;
            else if (i < sc_wantCount->current.integer - sc_wantCountMargin->current.integer)
                change = 1;
            break;
        }
        float fade;
        if (weight > fullFade && weight != 0.0f)
            fade = (shadowCookieGlob.weightCap - weight) * fadeScale;
        else
            fade = 1.0f;
        R_AddShadowCookie(viewParms, sourceCount, entIndex, fade, shadows);
    }
    float seconds;
    if (shadowCookieGlob.lastTime == -1)
        seconds = 0.0f;
    else
    {
        seconds = (scene.def.time - shadowCookieGlob.lastTime) * 0.001f;
        if (seconds < 0.0f)
            seconds = 0.0f;
    }
    shadowCookieGlob.lastTime = scene.def.time;
    if (change > 0)
        shadowCookieGlob.weightCap += seconds * sc_shadowOutRate->current.value;
    else if (change < 0)
        shadowCookieGlob.weightCap -= seconds * sc_shadowInRate->current.value;
    if (shadowCookieGlob.weightCap < 0.0001f)
        shadowCookieGlob.weightCap = 0.0001f;
}

#pragma optimize("p", on)

// Mac name; Retail 100280e0/59: retail keeps this copy, inlined in R_GenerateSceneCommands.
void R_GenerateShadowCookies(const GfxViewParms *viewParms, ShadowCookieList *shadows)
{
    ShadowCandidate candidates[24];
    R_PopulateCandidates(viewParms->origin, candidates);
    std::sort(candidates, candidates + 24, R_ShadowCandidatePred);
    R_BuildShadowCookieList(viewParms, candidates, shadows);
}

#pragma optimize("p", off)
// Retail 10028120/35
void R_ResetShadowCookies()
{
    // Original bug: value and size swapped, so nothing is cleared.
    memset(&shadowCookieGlob, sizeof(shadowCookieGlob), 0);
    shadowCookieGlob.weightCap = 10.0f;
    shadowCookieGlob.lastTime = -1;
}
