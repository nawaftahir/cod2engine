#pragma once

#ifdef COD2MAP
extern "C" {
#endif
void TexturePlanesFromBasis(const vec3_t normal, vec3_t xv, vec3_t yv);
void TextureVecsForNormal(const vec3_t normal, vec3_t xv, vec3_t yv, int *s, int *t);
void ExtractTextureVecs(const vec3_t planeNormal, float planeDist, vec4_t *texVecs, vec2_t scale, vec2_t shift, float *rotate, float *skew);
void BuildTextureVecs(const vec3_t normal, const vec2_t scale, const vec2_t shift, float rotate, float skew, vec4_t *texVecs);
#ifdef COD2MAP
}
#endif
