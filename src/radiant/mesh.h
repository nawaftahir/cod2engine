#pragma once

typedef struct drawVert_t drawVert_t;
typedef struct mesh_t mesh_t;

struct drawVert_t
{
    float xyz[3];
    float st[2];
    float lightmap[2];
    float normal[3];
    unsigned char color[4];
};

struct mesh_t
{
    int width;
    int height;
    int unused08;
    drawVert_t *verts;
    int unused10;
};

#ifdef __cplusplus
extern "C" {
#endif
mesh_t *CopyMesh(mesh_t *mesh);
void Mesh_MakeNormals(mesh_t *in);
int Mesh_AveragePlane(mesh_t *m, vec4_t plane);
void PutMeshOnCurve(mesh_t in);
mesh_t *SubdivideMesh(mesh_t in, float maxError, float minLength, int *originalWidths, int *originalHeights);
mesh_t *RemoveLinearMeshColumnsRows(mesh_t *in, int *originalWidths, int *originalHeights);
mesh_t *SubdivideMeshQuads(mesh_t *in, float minLength, int maxsize, int widthtable[], int heighttable[], int originalWidths[], int originalHeights[]);
#ifdef __cplusplus
}
#endif
