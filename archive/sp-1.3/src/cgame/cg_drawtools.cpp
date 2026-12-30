#include "cg_local.h"

#include <string.h>

extern float fabsf(float x);

extern float sinf(float x);
extern float cosf(float x);
extern double atof(const char *s);

void CG_DrawStringExt(float x, float y, const char *string, const vec_t *setColor, qboolean forceColor, qboolean shadow, float charHeight, qboolean adjust);
int CG_DrawDevString(float x, float y, float xScale, float yScale, const char *s, const vec_t *color, int align, Font_s *font, int style);
int CG_DrawBigDevString(float x, float y, const char *s, float alpha, int align);
int CG_DrawBigDevStringColor(float x, float y, const char *s, const vec_t *color, int align);
int CG_DrawSmallDevStringColor(float x, float y, const char *s, const vec_t *color, int align);
void CG_TileClear(void);
float *CG_FadeColor(int startMsec, int totalMsec, int fadeMsec);
void CG_NorthDirectionChanged(void);
void CG_UpdateCompassOrientation(void);
void CG_UpdateCompPointerOrientation(void);
void CG_DrawRotatedPicPhysical(float x, float y, float width, float height, float angle, const vec_t *color, Material *material);
void CG_DrawRotatedPic(float x, float y, float width, float height, int horzAlign, int vertAlign, float angle, const vec_t *color, Material *material);
void CG_DrawRotatedQuadPic(float x, float y, vec2_t *verts, float angle, const vec_t *color, Material *material);

extern const dvar_t *cg_hudCompassSpringyPointers;
extern const dvar_t *cg_small_dev_string_fontscale;
extern const vec4_t colorWhite;
extern Font_s *UI_GetFontHandle(int type, float scale);
extern void UI_DrawText(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float scale, const vec_t *color, int style);
extern int CL_TextWidth(const char *text, int maxChars, Font_s *font);
extern int CL_TextHeight(Font_s *font);
extern void CL_DrawText(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float xScale, float yScale, const vec_t *color, int style);
extern refexport_t re;
extern const char *CL_GetConfigString(int index);
extern float AngleNormalize360( float angle );
extern float AngleNormalize180( float angle );
extern float AngleSubtract( float a1, float a2 );
extern void CL_SetFullScreenViewport(void);
extern void CL_SetViewport(int x, int y, int width, int height);
extern void CalcScreenPlacement(float *x, float *y, float *w, float *h, int horzAlign, int vertAlign);
extern void UI_FillRect(float x, float y, float width, float height, int horzAlign, int vertAlign, const vec_t *color);
extern void CL_DrawQuadPic(vec2_t *verts, const vec_t *color, Material *material);
static __forceinline int CG_FloatIsNegative(const float x)
{
    return *(const int *)&x < 0;
}

void CG_DrawRotatedPicPhysical(float x, float y, float width, float height, float angle, const vec_t *color, Material *material)
{
    static const float sign[4][2] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
    float c;
    float s;
    float halfW;
    float halfH;
    float center[2];
    float scale[2][2];
    vec2_t verts[4];
    int i;

    FastSinCos((angle * 0.017453292f), &s, &c);
    halfW = width * 0.5f;
    halfH = height * 0.5f;
    center[0] = x + halfW;
    center[1] = halfH + y;
    scale[0][0] = c * halfW;
    scale[0][1] = s * halfW;
    scale[1][0] = s * halfH;
    scale[1][1] = c * halfH;
    for (i = 0; i < 4; i++) {
        verts[i][0] = center[0] + scale[0][0] * sign[i][0] - scale[0][1] * sign[i][1];
        verts[i][1] = scale[1][0] * sign[i][0] + scale[1][1] * sign[i][1] + center[1];
    }

    CL_DrawQuadPic(verts, color, material);
}
void CG_DrawRotatedPic(float x, float y, float width, float height, int horzAlign, int vertAlign, float angle, const vec_t *color, Material *material)
{
    CalcScreenPlacement(&x, &y, &width, &height, horzAlign, vertAlign);
    CG_DrawRotatedPicPhysical(x, y, width, height, angle, color, material);
}

void CG_DrawRotatedQuadPic(float x, float y, vec2_t *verts, float angle, const vec_t *color, Material *material)
{
    float c;
    float s;
    vec2_t xy[4];
    int i;

    FastSinCos((angle * 0.017453292f), &s, &c);
    for (i = 0; i < 4; i++) {
        xy[i][0] = c * verts[i][0] + x - s * verts[i][1];
        xy[i][1] = s * verts[i][0] + c * verts[i][1] + y;
    }

    CL_DrawQuadPic(xy, color, material);
}
void CG_DrawStringExt(float x, float y, const char *string, const vec_t *setColor, qboolean forceColor, qboolean shadow, float charHeight, qboolean adjust)
{
    float baselineY = y + charHeight * 0.8f;
    float fontScale = charHeight / 48.0f;

    if (!setColor) {
        setColor = colorWhite;
    }

    Font_s *font = UI_GetFontHandle(5, fontScale);
    int style = shadow ? 3 : 0;

    UI_DrawText(string, 0x7fffffff, font, x, baselineY, 1, 1, fontScale, setColor, style);
}

int CG_DrawDevString(float x, float y, float xScale, float yScale, const char *s, const vec_t *color, int align, Font_s *font, int style)
{
    float height;
    float step;
    float defaultScale;

    defaultScale = cg_small_dev_string_fontscale->current.decimal;
    yScale *= defaultScale;
    xScale *= defaultScale;

    if ((align & 3) != 1)
        CL_TextWidth(s, 0, font);

    step = (float)CL_TextHeight(font) * yScale;
    height = step;
    if ((align & 0xc) != 8) {
        if ((align & 0xc) == 0xc)
            step *= 0.5f;
        y += step;
    }

    x = (float)CL_TextWidth(s, 0, font) * xScale;
    CL_DrawText(s, 0x7fffffff, font, -x, y, 3, 1, xScale, yScale, color, style);
    return (int)height;
}
int CG_DrawBigDevString(float x, float y, const char *s, float alpha, int align)
{
    vec4_t c;
    c[0] = 1.0f;
    c[1] = 1.0f;
    c[2] = 1.0f;
    c[3] = alpha;

    return CG_DrawDevString(x, y, 1.0f, 1.0f, s, c, align, cgs->media.bigDevFont, 0);
}
int CG_DrawBigDevStringColor(float x, float y, const char *s, const vec_t *color, int align)
{
    return CG_DrawDevString(x, y, 1.0f, 1.0f, s, color, align, cgs->media.bigDevFont, 0);
}
int CG_DrawSmallDevString(float x, float y, const char *s, float alpha, int align)
{
    vec4_t c;
    c[0] = 1.0f;
    c[1] = 1.0f;
    c[2] = 1.0f;
    c[3] = alpha;

    return CG_DrawDevString(x, y, 1.0f, 1.0f, s, c, align, cgs->media.smallDevFont, 0);
}
int CG_DrawSmallDevStringColor(float x, float y, const char *s, const vec_t *color, int align)
{
    return CG_DrawDevString(x, y, 1.0f, 1.0f, s, color, align, cgs->media.smallDevFont, 0);
}
// Unused; original name unknown.
int CG_DrawDevStringScaled(float x, float y, float xScale, float yScale, const char *s, const vec_t *color, int align, Font_s *font)
{
    return CG_DrawDevString(x, y, xScale, yScale, s, color, align, font, 0);
}

bool CG_IsFullViewportRendering(void)
{
    if (cgs->viewX == cg->refdef.x
        && cgs->viewY == cg->refdef.y
        && cgs->viewWidth == cg->refdef.width
        && cgs->viewHeight == cg->refdef.height) {
        return 1;
    }
    if (!cg->cubemapShot)
        return false;
    return true;
}

void CG_TileClear(void)
{

    if (CG_IsFullViewportRendering()) {
        return;
    }

    CL_SetFullScreenViewport();
    CL_SetViewport(
        cg->refdef.x,
        cg->refdef.y,
        cg->refdef.width,
        cg->refdef.height);
}

float *CG_FadeColor(int startMsec, int totalMsec, int fadeMsec)
{
    static vec4_t color;

    if (!startMsec) {
        return NULL;
    }

    int t = cg->time - startMsec;

    if (t >= totalMsec) {
        return NULL;
    }

    int remaining = totalMsec - t;

    if (remaining < fadeMsec) {
        color[3] = (float)remaining / (float)fadeMsec;
    } else {
        color[3] = 1.0f;
    }

    color[2] = 1.0f;
    color[1] = 1.0f;
    color[0] = 1.0f;
    return color;
}

void CG_NorthDirectionChanged(void)
{
    const char *pszString = CL_GetConfigString(10);
    cg->compassNorthYaw = (float)atof(pszString);
}

void CG_UpdateCompassOrientation(void)
{
    float fTargetYaw = AngleNormalize360(cg->refdefViewAngles[1] - cg->compassNorthYaw);

    int lastTime = cg->compassLastTime;
    int currentTime = cg->time;

    if (lastTime > currentTime || (float)(currentTime - lastTime) > 500.0f) {
        cg->compassLastTime = currentTime;
        cg->compassYaw = fTargetYaw;
        cg->compassSpeed = 0.0f;
        return;
    }

    int iTotalTime = currentTime - lastTime;
    cg->compassLastTime = currentTime;
    float fDiff = AngleSubtract(cg->compassYaw, fTargetYaw);

    while (iTotalTime > 0) {
        int step;
        if (iTotalTime > 5) {
            step = 5;
            iTotalTime -= 5;
        } else {
            step = iTotalTime;
            iTotalTime = 0;
        }
        float fTimeStep = (float)step * 0.001f;

        if (I_fabs(fDiff) < 0.25f) {
            if (I_fabs(cg->compassSpeed) < 1.0f) {
                cg->compassYaw = fTargetYaw;
                cg->compassSpeed = 0.0f;
                return;
            }
        }

        fDiff = AngleNormalize180(fDiff + fTimeStep * cg->compassSpeed);

        if (fDiff > 0.0f) {
            cg->compassSpeed -= fTimeStep * 1000.0f;
        } else if (fDiff < 0.0f) {
            cg->compassSpeed += fTimeStep * 1000.0f;
        }

        cg->compassSpeed = cg->compassSpeed - fTimeStep * cg->compassSpeed * 2.0f;

        if (cg->compassSpeed > 0.0f) {
            if (fDiff > 0.0f) {
                cg->compassSpeed = cg->compassSpeed - fTimeStep * cg->compassSpeed * 3.5f;
            }
            cg->compassSpeed = cg->compassSpeed - fTimeStep;
            if (cg->compassSpeed < 0.0f) {
                cg->compassSpeed = 0.0f;
            }
        } else {
            if (fDiff < 0.0f) {
                cg->compassSpeed = cg->compassSpeed - fTimeStep * cg->compassSpeed * 3.5f;
            }
            cg->compassSpeed = fTimeStep + cg->compassSpeed;
            if (cg->compassSpeed > 0.0f) {
                cg->compassSpeed = 0.0f;
            }
        }

        if (cg->compassSpeed > 30000.0f) {
            cg->compassSpeed = 30000.0f;
        } else if (cg->compassSpeed < -30000.0f) {
            cg->compassSpeed = -30000.0f;
        }
    }

    cg->compassYaw = AngleNormalize360(fDiff + fTargetYaw);
}

void CG_UpdateCompPointerOrientation(void)
{
    if (cg_hudCompassSpringyPointers->current.boolean == 0) {
        cg->compPointerYaw = cg->refdefViewAngles[1];
        return;
    }

    int lastTime = cg->compassLastTime;
    int currentTime = cg->time;

    if (lastTime == currentTime) {
        return;
    }

    if (lastTime > currentTime || (float)(currentTime - lastTime) > 500.0f) {
        cg->compassLastTime = currentTime;
        cg->compPointerYaw = cg->refdefViewAngles[1];
        cg->compPointerSpeed = 0.0f;
        return;
    }

    int iTotalTime = currentTime - lastTime;
    cg->compassLastTime = currentTime;
    float fDiff = AngleSubtract(cg->compPointerYaw, cg->refdefViewAngles[1]);

    if (I_fabs(fDiff) > 10.0f) {
        fDiff = CG_FloatIsNegative(fDiff) ? -10.0f : 10.0f;
    }

    while (iTotalTime > 0) {
        int step;
        if (iTotalTime > 5) {
            step = 5;
            iTotalTime -= 5;
        } else {
            step = iTotalTime;
            iTotalTime = 0;
        }
        float fTimeStep = (float)step * 0.001f;

        if (I_fabs(fDiff) < 0.5f) {
            if (I_fabs(cg->compPointerSpeed) < 2.0f) {
                cg->compPointerYaw = cg->refdefViewAngles[1];
                cg->compPointerSpeed = 0.0f;
                return;
            }
        }

        fDiff = AngleNormalize180(fDiff + fTimeStep * cg->compPointerSpeed);

        if (fDiff > 0.0f) {
            cg->compPointerSpeed -= fTimeStep * 1500.0f;
        } else if (fDiff < 0.0f) {
            cg->compPointerSpeed += fTimeStep * 1500.0f;
        }

        cg->compPointerSpeed = cg->compPointerSpeed - fTimeStep * cg->compPointerSpeed * 3.0f;

        if (cg->compPointerSpeed > 0.0f) {
            if (fDiff > 0.0f) {
                cg->compPointerSpeed = cg->compPointerSpeed - fTimeStep * cg->compPointerSpeed * 5.0f;
            }
            cg->compPointerSpeed = cg->compPointerSpeed - (fTimeStep + fTimeStep);
            if (cg->compPointerSpeed < 0.0f) {
                cg->compPointerSpeed = 0.0f;
            }
        } else {
            if (fDiff < 0.0f) {
                cg->compPointerSpeed = cg->compPointerSpeed - fTimeStep * cg->compPointerSpeed * 5.0f;
            }
            cg->compPointerSpeed = fTimeStep + fTimeStep + cg->compPointerSpeed;
            if (cg->compPointerSpeed > 0.0f) {
                cg->compPointerSpeed = 0.0f;
            }
        }

        if (cg->compPointerSpeed > 2000.0f) {
            cg->compPointerSpeed = 2000.0f;
        } else if (cg->compPointerSpeed < -2000.0f) {
            cg->compPointerSpeed = -2000.0f;
        }
    }

    cg->compPointerYaw = AngleNormalize360(fDiff + cg->refdefViewAngles[1]);
}

void Vector2Copy(const vec2_t a, vec2_t b);
void VectorAdd(const vec3_t a, const vec3_t b, vec3_t c);
void VectorMA(const vec3_t v, const float s, const vec3_t b, vec3_t o);
extern "C" vec_t Vec3NormalizeTo(const vec3_t v, vec3_t out);
extern "C" void Vec3Cross(const vec3_t v0, const vec3_t v1, vec3_t cross);

extern "C" void PerpendicularVector( const vec3_t src, vec3_t dst );
void CG_DebugCircle( const float *center, float radius, const float *dir, const float *color, int depthTest, int duration );

void CL_AddDebugLine( const float *start, const float *end, const float *color, int depthTest, int duration, int fromServer );

void CG_DebugLine( const float *start, const float *end, const float *color, int depthTest, int duration )
{
	CL_AddDebugLine(start, end, color, depthTest, duration, 0);
}

void CG_DebugBox( const float *origin, const float *mins, const float *maxs, float yaw, const float *color, int depthTest, int duration )
{
	static const int iEdgePairs[12][2] =
	{
		{ 0, 1 }, { 0, 2 }, { 0, 4 }, { 1, 3 }, { 1, 5 }, { 2, 3 },
		{ 2, 6 }, { 3, 7 }, { 4, 5 }, { 4, 6 }, { 5, 7 }, { 6, 7 },
	};
	int i;
	int j;
	vec3_t v[8];
	float fSin;
	float fCos;
	vec3_t fRotated;

	FastSinCos(yaw * 0.017453292f, &fSin, &fCos);

	for ( i = 0; i < 8; i++ )
	{
		for ( j = 0; j < 3; j++ )
		{
			v[i][j] = ( i & ( 1 << j ) ) ? maxs[j] : mins[j];
		}
		fRotated[0] = v[i][0] * fCos - v[i][1] * fSin;
		fRotated[1] = v[i][0] * fSin + v[i][1] * fCos;
		Vector2Copy(fRotated, v[i]);
		VectorAdd(v[i], origin, v[i]);
	}

	for ( i = 0; i < sizeof(iEdgePairs) / sizeof(iEdgePairs[0]); i++ )
	{
		CG_DebugLine(v[iEdgePairs[i][0]], v[iEdgePairs[i][1]], color, depthTest, duration);
	}
}

void CG_DebugCircle( const float *center, float radius, const float *dir, const float *color, int depthTest, int duration )
{
	vec3_t verts[16];
	vec3_t normal;
	vec3_t right;
	vec3_t up;
	int i;

	Vec3NormalizeTo(dir, normal);
	PerpendicularVector(normal, right);
	Vec3Cross(normal, right, up);

	for ( i = 0; i < sizeof(verts) / sizeof(verts[0]); i++ )
	{
		float s;
		float c;

		FastSinCos((float)i * 0.39269909f, &s, &c);
		s *= radius;
		c *= radius;
		VectorMA(center, s, up, verts[i]);
		VectorMA(verts[i], c, right, verts[i]);
	}

	for ( i = 0; i < sizeof(verts) / sizeof(verts[0]); i++ )
	{
		CG_DebugLine(verts[i], verts[(i + 1) % (sizeof(verts) / sizeof(verts[0]))], color, depthTest, duration);
	}
}

void CG_DebugArc( const float *center, float radius, float angle0, float angle1, const float *color, int depthTest, int duration )
{
	vec3_t verts[16];
	int i;
	float angleStep;
	float angle;
	float unused;	// never referenced
	float s;
	float c;

	angleStep = ( angle1 - angle0 ) / 15.0f;
	if ( angleStep < 0.0f )
	{
		angle0 -= 360.0f;
		angleStep = ( angle1 - angle0 ) / 15.0f;
	}

	for ( i = 0; i < sizeof(verts) / sizeof(verts[0]); i++ )
	{
		angle = (( angle0 + i * angleStep ) * 0.017453292f);
		FastSinCos(angle, &s, &c);
		verts[i][0] = center[0] + c * radius;
		verts[i][1] = center[1] + s * radius;
		verts[i][2] = center[2];
	}

	for ( i = 0; i < sizeof(verts) / sizeof(verts[0]) - 1; i++ )
	{
		CG_DebugLine(verts[i], verts[i + 1], color, depthTest, duration);
	}
}

float *CG_TeamColor(int team)
{
    static vec4_t red = { 1.0f, 0.2f, 0.2f, 1.0f };
    static vec4_t blue = { 0.2f, 0.2f, 1.0f, 1.0f };
    static vec4_t other = { 1.0f, 1.0f, 1.0f, 1.0f };

    switch (team) {
    case 1:
        return red;
    case 2:
        return blue;
    default:
        return other;
    }
}
