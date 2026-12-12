#pragma once

// polygon windings

bool Plane_Equal(const plane_t *a, const plane_t *b, bool flip);
bool Plane_FromPoints(const vec3_t p1, const vec3_t p2, const vec3_t p3, plane_t *plane);
bool Point_Equal(const vec3_t p1, const vec3_t p2, float epsilon);
winding_t *Winding_BaseForPlane(const plane_t *p);
winding_t *Winding_Alloc(int points);
winding_t *Winding_Clone(const winding_t *w);
winding_t *Winding_Reverse(winding_t *w);
void Winding_RemovePoint(winding_t *w, int point);
bool Winding_PlanesConcave(const winding_t *w1, const winding_t *w2, const vec3_t normal1, const vec3_t normal2, float dist1, float dist2);
winding_t *Winding_ClipSide(winding_t *in, const plane_t *split, int keepon);
int Winding_Clip(const winding_t *in, const vec3_t normal, double dist, float epsilon, winding_t **front, winding_t **back);
winding_t *Winding_TryMerge(const winding_t *f1, const winding_t *f2, const vec3_t planenormal, bool keep);
