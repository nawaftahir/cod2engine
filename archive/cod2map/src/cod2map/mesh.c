/*
mesh.c — Mesh and curve subdivision

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"

MeshVert_t expand[MAX_EXPANDED_AXIS][MAX_EXPANDED_AXIS] = { 0 };


mesh_t *TransposeMesh(mesh_t *inMesh);

void InvertMesh(mesh_t *mesh);


mesh_t *SubdivideMeshQuads(mesh_t *inMesh, float subdivSize, int maxsize, int *widthTable, int *heightTable, int *widthArr, int *heightArr);

void MakeMeshNormals(mesh_t *inMesh);

int GuessPatchPlane(mesh_t *inMesh, float *plane);


/*
================
LerpDrawVert

50/50 interpolation between two draw verts
================
*/
void LerpDrawVert(MeshVert_t *a, MeshVert_t *b, MeshVert_t *out)
{
  /* interpolate position */
  out->xyz[0] = (a->xyz[0] + b->xyz[0]) * 0.5f;
  out->xyz[1] = (a->xyz[1] + b->xyz[1]) * 0.5f;
  out->xyz[2] = (a->xyz[2] + b->xyz[2]) * 0.5f;

  /* interpolate texture coordinates */
  out->st[0] = (a->st[0] + b->st[0]) * 0.5f;
  out->st[1] = (a->st[1] + b->st[1]) * 0.5f;

  /* interpolate lightmap coordinates */
  out->lightmap[0] = (a->lightmap[0] + b->lightmap[0]) * 0.5f;
  out->lightmap[1] = (a->lightmap[1] + b->lightmap[1]) * 0.5f;

  /* average packed RGBA color bytes */
  out->color[0] = (a->color[0] + b->color[0]) >> 1;
  out->color[1] = (a->color[1] + b->color[1]) >> 1;
  out->color[2] = (a->color[2] + b->color[2]) >> 1;
  out->color[3] = (a->color[3] + b->color[3]) >> 1;
}


/*
================
FreeMesh

Frees a mesh allocation
================
*/
void FreeMesh(void *mesh)
{
  free(mesh);
}


/*
================
CopyMesh

Deep-copies a mesh (width, height, vertex data)
================
*/
mesh_t *CopyMesh(mesh_t *src)
{
  int vertSize;
  mesh_t *out;

  /* allocate header + vertex data in one block */
  vertSize = sizeof(MeshVert_t) * src->width * src->height;
  out = malloc(sizeof(mesh_t) + vertSize);
  out->width = src->width;
  out->height = src->height;
  out->verts = (MeshVert_t *)(out + 1);
  memcpy(out->verts, src->verts, vertSize);
  return out;
}


/*
================
MakeMeshNormals

Computes vertex normals by averaging cross products of
8-directional neighbor vectors. Handles wrapping meshes.
================
*/
void MakeMeshNormals(mesh_t *inMesh)
{
  static const int neighbors[8][2] = {
    {0,1}, {1,1}, {1,0}, {1,-1}, {0,-1}, {-1,-1}, {-1,0}, {-1,1}
  };
  int i, j, k, dist;
  int x, y;
  vec3_t sum;
  int wrapWidth, wrapHeight;
  vec3_t temp;
  MeshVert_t *dv;
  vec3_t base;
  vec3_t normal;
  vec3_t delta;
  int good[NUM_NEIGHBORS];
  vec3_t around[NUM_NEIGHBORS];
  float len;

  /* check if mesh wraps in width */
  wrapWidth = 0;
  for ( i = 0; i < inMesh->height; i++ )
  {
    VectorSubtract(inMesh->verts[i * inMesh->width].xyz,
                   inMesh->verts[i * inMesh->width + inMesh->width - 1].xyz, delta);
    len = VectorLength(delta);
    if ( len > 1.0 )
      break;
  }
  if ( i == inMesh->height )
    wrapWidth = 1;

  /* check if mesh wraps in height */
  wrapHeight = 0;
  for ( i = 0; i < inMesh->width; i++ )
  {
    VectorSubtract(inMesh->verts[i].xyz,
                   inMesh->verts[i + (inMesh->height - 1) * inMesh->width].xyz, delta);
    len = VectorLength(delta);
    if ( len > 1.0 )
      break;
  }
  if ( i == inMesh->width )
    wrapHeight = 1;

  /* compute normals for each vertex */
  for ( i = 0; i < inMesh->width; i++ )
  {
    for ( j = 0; j < inMesh->height; j++ )
    {
      dv = &inMesh->verts[j * inMesh->width + i];
      VectorCopy(dv->xyz, base);

      /* find 8-directional neighbor vectors */
      for ( k = 0; k < 8; k++ )
      {
        around[k][0] = 0;
        around[k][1] = 0;
        around[k][2] = 0;
        good[k] = 0;

        for ( dist = 1; dist <= 3; dist++ )
        {
          x = neighbors[k][0] * dist + i;
          y = neighbors[k][1] * dist + j;

          if ( wrapWidth )
          {
            if ( x < 0 )
              x = inMesh->width - 1 + x;
            else if ( x >= inMesh->width )
              x = 1 - inMesh->width + x;
          }

          if ( wrapHeight )
          {
            if ( y < 0 )
              y = inMesh->height - 1 + y;
            else if ( y >= inMesh->height )
              y = 1 - inMesh->height + y;
          }

          if ( x < 0 || x >= inMesh->width || y < 0 || y >= inMesh->height )
            break;

          VectorSubtract(inMesh->verts[y * inMesh->width + x].xyz, base, temp);
          if ( (float)Vec3Normalize(temp) == 0.0f )
            continue;

          good[k] = 1;
          VectorCopy(temp, around[k]);
          break;
        }
      }

      /* sum cross products of adjacent good neighbor pairs */
      sum[0] = 0;
      sum[1] = 0;
      sum[2] = 0;
      for ( k = 0; k < 8; k++ )
      {
        if ( !good[k] || !good[(k + 1) & 7] )
          continue;

        Vec3Cross(around[(k + 1) & 7], around[k], normal);
        if ( (float)Vec3Normalize(normal) == 0.0f )
          continue;

        VectorAdd(normal, sum, sum);
      }

      Vec3NormalizeTo(sum, dv->normal);
    }
  }
}


/*
================
GuessPatchPlane

Finds best-fit plane for patch mesh by averaging triangle normals
================
*/
int GuessPatchPlane(mesh_t *inMesh, float *plane)
{
  int row, colIdx;
  MeshVert_t *v00, *v10, *v01, *v11;
  float edge1[3], edge2[3], faceNormal[3];
  float sumNormal[3];
  float sumPoint[3];
  float avgDist;
  float dotDist;
  int numPlanes;

  sumNormal[0] = 0.0f;
  sumNormal[1] = 0.0f;
  sumNormal[2] = 0.0f;
  sumPoint[0] = 0.0f;
  sumPoint[1] = 0.0f;
  sumPoint[2] = 0.0f;
  numPlanes = 0;

  /* accumulate face normals from mesh grid triangles */
  for ( row = 0; row < inMesh->height - 1; row++ )
  {
    for ( colIdx = 0; colIdx < inMesh->width - 1; colIdx++ )
    {
      v00 = &inMesh->verts[colIdx + row * inMesh->width];
      v10 = &inMesh->verts[colIdx + 1 + row * inMesh->width];
      v01 = &inMesh->verts[colIdx + (row + 1) * inMesh->width];

      /* triangle 1: v00-v10-v01 */
      VectorSubtract(v10->xyz, v00->xyz, edge1);
      VectorSubtract(v01->xyz, v00->xyz, edge2);
      Vec3Cross(edge1, edge2, faceNormal);
      if ( (float)Vec3Normalize(faceNormal) > MIN_NORMAL_LENGTH )
      {
        v00 = &inMesh->verts[colIdx + row * inMesh->width];
        sumNormal[0] = faceNormal[0] + sumNormal[0];
        sumNormal[1] = faceNormal[1] + sumNormal[1];
        sumNormal[2] = faceNormal[2] + sumNormal[2];
        sumPoint[0] = sumPoint[0] + v00->xyz[0];
        sumPoint[1] = sumPoint[1] + v00->xyz[1];
        sumPoint[2] = sumPoint[2] + v00->xyz[2];
        ++numPlanes;
      }

      /* triangle 2: v11-v01-v10 */
      v01 = &inMesh->verts[colIdx + (row + 1) * inMesh->width];
      v11 = &inMesh->verts[colIdx + 1 + (row + 1) * inMesh->width];
      v10 = &inMesh->verts[colIdx + 1 + row * inMesh->width];

      VectorSubtract(v01->xyz, v11->xyz, edge1);
      VectorSubtract(v10->xyz, v11->xyz, edge2);
      Vec3Cross(edge1, edge2, faceNormal);
      if ( (float)Vec3Normalize(faceNormal) > MIN_NORMAL_LENGTH )
      {
        v11 = &inMesh->verts[colIdx + 1 + (row + 1) * inMesh->width];
        sumNormal[0] = faceNormal[0] + sumNormal[0];
        sumNormal[1] = faceNormal[1] + sumNormal[1];
        sumNormal[2] = faceNormal[2] + sumNormal[2];
        sumPoint[0] = sumPoint[0] + v11->xyz[0];
        sumPoint[1] = sumPoint[1] + v11->xyz[1];
        sumPoint[2] = sumPoint[2] + v11->xyz[2];
        ++numPlanes;
      }
    }
  }

  if ( (float)Vec3Normalize(sumNormal) < MIN_NORMAL_LENGTH )
    return 0;

  /* compute average plane distance */
  avgDist = Vec3Dot(sumPoint, sumNormal) / numPlanes;

  /* validate all vertices lie within +/-1.0 of the plane */
  for ( colIdx = 0; colIdx < inMesh->width - 1; colIdx++ )
  {
    for ( row = 0; row < inMesh->height - 1; row++ )
    {
      MeshVert_t *cv = &inMesh->verts[colIdx + row * inMesh->width];
      dotDist = Vec3Dot(sumNormal, cv->xyz) - avgDist;
      if ( dotDist > 1.0f || dotDist < -1.0f )
        return 0;
    }
  }

  /* output the plane equation */
  if ( plane )
  {
    plane[0] = sumNormal[0];
    plane[1] = sumNormal[1];
    plane[2] = sumNormal[2];
    plane[3] = avgDist;
  }
  return 1;
}


mesh_t *SubdivideMesh(mesh_t inMesh, float maxError, float minLength, int *widthTable, int *heightTable)
{
  int i, j, k, l;
  MeshVert_t prev, next, mid;
  vec3_t prevxyz, nextxyz, midxyz;
  vec3_t delta;
  float len;
  mesh_t out;

  out.width = inMesh.width;
  out.height = inMesh.height;

  for (i = 0; i < inMesh.width; i++)
  {
    for (j = 0; j < inMesh.height; j++)
    {
      expand[j][i] = inMesh.verts[j * inMesh.width + i];
    }
  }

  if (heightTable)
  {
    for (i = 0; i < inMesh.height; i++)
    {
      heightTable[i] = i;
    }
  }

  if (widthTable)
  {
    for (i = 0; i < inMesh.width; i++)
    {
      widthTable[i] = i;
    }
  }

  for (j = 0; j + 2 < out.width; j += 2)
  {
    for (i = 0; i < out.height; i++)
    {
      for (l = 0; l < 3; l++)
      {
        prevxyz[l] = expand[i][j + 1].xyz[l] - expand[i][j].xyz[l];
        nextxyz[l] = expand[i][j + 2].xyz[l] - expand[i][j + 1].xyz[l];
        midxyz[l] = (expand[i][j + 1].xyz[l] * 2 + expand[i][j + 2].xyz[l] + expand[i][j].xyz[l]) * 0.25f;
      }

      if ((float)sqrt(Vec3Dot(prevxyz, prevxyz)) > minLength || (float)sqrt(Vec3Dot(nextxyz, nextxyz)) > minLength)
      {
        break;
      }

      VectorSubtract(expand[i][j + 1].xyz, midxyz, delta);
      len = sqrt(Vec3Dot(delta, delta));
      if (len > maxError)
      {
        break;
      }
    }

    if (out.width + 2 >= MAX_EXPANDED_AXIS)
    {
      break;
    }

    if (i == out.height)
    {
      continue;
    }

    out.width += 2;

    if (widthTable)
    {
      for (k = out.width - 1; k > j + 3; k--)
      {
        widthTable[k] = widthTable[k - 2];
      }
      widthTable[j + 3] = widthTable[j + 1];
      widthTable[j + 2] = widthTable[j + 1];
      widthTable[j + 1] = widthTable[j];
    }

    for (i = 0; i < out.height; i++)
    {
      LerpDrawVert(&expand[i][j], &expand[i][j + 1], &prev);
      LerpDrawVert(&expand[i][j + 1], &expand[i][j + 2], &next);
      LerpDrawVert(&prev, &next, &mid);

      for (k = out.width - 1; k > j + 3; k--)
      {
        expand[i][k] = expand[i][k - 2];
      }
      expand[i][j + 1] = prev;
      expand[i][j + 2] = mid;
      expand[i][j + 3] = next;
    }

    j -= 2;
  }

  for (j = 0; j + 2 < out.height; j += 2)
  {
    for (i = 0; i < out.width; i++)
    {
      for (l = 0; l < 3; l++)
      {
        prevxyz[l] = expand[j + 1][i].xyz[l] - expand[j][i].xyz[l];
        nextxyz[l] = expand[j + 2][i].xyz[l] - expand[j + 1][i].xyz[l];
        midxyz[l] = (expand[j + 1][i].xyz[l] * 2 + expand[j + 2][i].xyz[l] + expand[j][i].xyz[l]) * 0.25f;
      }

      if ((float)sqrt(Vec3Dot(prevxyz, prevxyz)) > minLength || (float)sqrt(Vec3Dot(nextxyz, nextxyz)) > minLength)
      {
        break;
      }

      VectorSubtract(expand[j + 1][i].xyz, midxyz, delta);
      len = sqrt(Vec3Dot(delta, delta));
      if (len > maxError)
      {
        break;
      }
    }

    if (out.height + 2 >= MAX_EXPANDED_AXIS)
    {
      break;
    }

    if (i == out.width)
    {
      continue;
    }

    out.height += 2;

    if (heightTable)
    {
      for (k = out.height - 1; k > j + 3; k--)
      {
        heightTable[k] = heightTable[k - 2];
      }
      heightTable[j + 3] = heightTable[j + 1];
      heightTable[j + 2] = heightTable[j + 1];
      heightTable[j + 1] = heightTable[j];
    }

    for (i = 0; i < out.width; i++)
    {
      LerpDrawVert(&expand[j][i], &expand[j + 1][i], &prev);
      LerpDrawVert(&expand[j + 1][i], &expand[j + 2][i], &next);
      LerpDrawVert(&prev, &next, &mid);

      for (k = out.height - 1; k > j + 3; k--)
      {
        expand[k][i] = expand[k - 2][i];
      }
      expand[j + 1][i] = prev;
      expand[j + 2][i] = mid;
      expand[j + 3][i] = next;
    }

    j -= 2;
  }

  out.verts = &expand[0][0];
  for (i = 1; i < out.height; i++)
  {
    memmove(out.verts + i * out.width, &expand[i][0], out.width * sizeof(MeshVert_t));
  }

  return CopyMesh(&out);
}


/*
================
TransposeMesh
================
*/
mesh_t *TransposeMesh(mesh_t *in)
{
	int			w, h;
	mesh_t		*out;

	out = malloc( sizeof( *out ) );
	out->width = in->height;
	out->height = in->width;
	out->verts = malloc( out->width * out->height * sizeof( MeshVert_t ) );

	for ( h = 0 ; h < in->height ; h++ ) {
		for ( w = 0 ; w < in->width ; w++ ) {
			out->verts[ w * in->height + h ] = in->verts[ h * in->width + w ];
		}
	}

	FreeMesh( in );

	return out;
}


/*
================
InvertMesh
================
*/
void InvertMesh(mesh_t *in)
{
	int			w, h;
	MeshVert_t	temp;

	for ( h = 0 ; h < in->height ; h++ ) {
		for ( w = 0 ; w < in->width / 2 ; w++ ) {
			temp = in->verts[ h * in->width + w ];
			in->verts[ h * in->width + w ] = in->verts[ h * in->width + in->width - 1 - w ];
			in->verts[ h * in->width + in->width - 1 - w ] = temp;
		}
	}
}


/*
================
PutMeshOnCurve

Drops approximating points onto the quadratic B-spline curve
================
*/
void PutMeshOnCurve(mesh_t mesh)
{
  MeshVert_t prev, next;
  int i, j;

  for (i = 0; i < mesh.width; i++)
  {
    for (j = 1; j < mesh.height; j += 2)
    {
      LerpDrawVert(&mesh.verts[j * mesh.width + i], &mesh.verts[(j + 1) * mesh.width + i], &prev);
      LerpDrawVert(&mesh.verts[j * mesh.width + i], &mesh.verts[(j - 1) * mesh.width + i], &next);
      LerpDrawVert(&prev, &next, &mesh.verts[j * mesh.width + i]);
    }
  }

  for (j = 0; j < mesh.height; j++)
  {
    for (i = 1; i < mesh.width; i += 2)
    {
      LerpDrawVert(&mesh.verts[j * mesh.width + i], &mesh.verts[j * mesh.width + i + 1], &prev);
      LerpDrawVert(&mesh.verts[j * mesh.width + i], &mesh.verts[j * mesh.width + i - 1], &next);
      LerpDrawVert(&prev, &next, &mesh.verts[j * mesh.width + i]);
    }
  }
}


/*
================
RemoveLinearMeshColumnsRows

Removes columns and rows from a mesh that are just linear
interpolations of their neighbors, within a tolerance of 0.1 units.
================
*/
mesh_t *RemoveLinearMeshColumnsRows(mesh_t *inMesh, int *widthTable, int *heightTable)
{
  mesh_t out;
  vec3_t proj, dir;
  float maxLength;
  float len;
  int i, j, k;

  out.width = inMesh->width;
  out.height = inMesh->height;

  for (i = 0; i < inMesh->width; i++)
  {
    for (j = 0; j < inMesh->height; j++)
    {
      expand[j][i] = inMesh->verts[j * inMesh->width + i];
    }
  }

  for (i = 1; i < out.width - 1; i++)
  {
    maxLength = 0.0f;

    for (j = 0; j < out.height; j++)
    {
      ProjectPointOntoLine(expand[j][i].xyz, expand[j][i - 1].xyz, expand[j][i + 1].xyz, proj);
      VectorSubtract(expand[j][i].xyz, proj, dir);
      len = VectorLength(dir);
      if (len > maxLength)
      {
        maxLength = len;
      }
    }

    if (maxLength < MESH_MIN_EDGE_LENGTH)
    {
      out.width--;

      for (j = 0; j < out.height; j++)
      {
        for (k = i; k < out.width; k++)
        {
          expand[j][k] = expand[j][k + 1];
        }
      }

      if (widthTable)
      {
        for (k = i; k < out.width; k++)
        {
          widthTable[k] = widthTable[k + 1];
        }
      }

      i--;
    }
  }

  for (j = 1; j < out.height - 1; j++)
  {
    maxLength = 0.0f;

    for (i = 0; i < out.width; i++)
    {
      ProjectPointOntoLine(expand[j][i].xyz, expand[j - 1][i].xyz, expand[j + 1][i].xyz, proj);
      VectorSubtract(expand[j][i].xyz, proj, dir);
      len = VectorLength(dir);
      if (len > maxLength)
      {
        maxLength = len;
      }
    }

    if (maxLength < MESH_MIN_EDGE_LENGTH)
    {
      out.height--;

      for (i = 0; i < out.width; i++)
      {
        for (k = j; k < out.height; k++)
        {
          expand[k][i] = expand[k + 1][i];
        }
      }

      if (heightTable)
      {
        for (k = j; k < out.height; k++)
        {
          heightTable[k] = heightTable[k + 1];
        }
      }

      j--;
    }
  }

  out.verts = &expand[0][0];
  for (i = 1; i < out.height; i++)
  {
    memmove(out.verts + i * out.width, &expand[i][0], out.width * sizeof(MeshVert_t));
  }

  return CopyMesh(&out);
}


/*
================
LerpDrawVertAmount

Biased interpolation (amount=0 gives a, amount=1 gives b)
================
*/
void LerpDrawVertAmount(MeshVert_t *a, MeshVert_t *b, float amount, MeshVert_t *out)
{
  out->xyz[0] = a->xyz[0] + (b->xyz[0] - a->xyz[0]) * amount;
  out->xyz[1] = a->xyz[1] + (b->xyz[1] - a->xyz[1]) * amount;
  out->xyz[2] = a->xyz[2] + (b->xyz[2] - a->xyz[2]) * amount;
  out->st[0] = a->st[0] + (b->st[0] - a->st[0]) * amount;
  out->st[1] = a->st[1] + (b->st[1] - a->st[1]) * amount;
  out->lightmap[0] = a->lightmap[0] + (b->lightmap[0] - a->lightmap[0]) * amount;
  out->lightmap[1] = a->lightmap[1] + (b->lightmap[1] - a->lightmap[1]) * amount;
  out->color[0] = (unsigned char)(a->color[0] + (b->color[0] - a->color[0]) * amount);
  out->color[1] = (unsigned char)(a->color[1] + (b->color[1] - a->color[1]) * amount);
  out->color[2] = (unsigned char)(a->color[2] + (b->color[2] - a->color[2]) * amount);
  out->color[3] = (unsigned char)(a->color[3] + (b->color[3] - a->color[3]) * amount);
  out->normal[0] = a->normal[0] + (b->normal[0] - a->normal[0]) * amount;
  out->normal[1] = a->normal[1] + (b->normal[1] - a->normal[1]) * amount;
  out->normal[2] = a->normal[2] + (b->normal[2] - a->normal[2]) * amount;
  Vec3Normalize(out->normal);
}


/*
================
SubdivideMeshQuads

Unused.
================
*/
mesh_t *SubdivideMeshQuads(mesh_t *inMesh, float subdivSize, int maxsize, int *widthTable, int *heightTable, int *widthArr, int *heightArr)
{
  mesh_t out;
  vec3_t delta;
  float maxLength;
  float len;
  float frac;
  int maxSplits;
  int splits;
  int i, j, k, w, h;

  out.width = inMesh->width;
  out.height = inMesh->height;

  for (i = 0; i < inMesh->width; i++)
  {
    for (j = 0; j < inMesh->height; j++)
    {
      expand[j][i] = inMesh->verts[j * inMesh->width + i];
    }
  }

  if (maxsize > MAX_EXPANDED_AXIS)
  {
    Error("SubdivideMeshQuads: maxsize > MAX_EXPANDED_AXIS");
  }

  maxSplits = (maxsize - inMesh->width) / (inMesh->width - 1);
  for (w = 0, j = 0; w < inMesh->width - 1; w++, j += splits + 1)
  {
    maxLength = 0.0f;

    for (i = 0; i < out.height; i++)
    {
      VectorSubtract(expand[i][j + 1].xyz, expand[i][j].xyz, delta);
      len = VectorLength(delta);
      if (len > maxLength)
      {
        maxLength = len;
      }
    }

    splits = (int)((1.0f / subdivSize) * maxLength);
    if (splits > maxSplits)
    {
      splits = maxSplits;
    }

    widthTable[w] = splits + 1;

    if (splits <= 0)
    {
      continue;
    }

    {
      out.width += splits;

      if (widthArr)
      {
        for (k = out.width - 1; k >= j + splits; k--)
        {
          widthArr[k] = widthArr[k - splits];
        }
        for (k = 1; k <= splits; k++)
        {
          widthArr[j + k] = widthArr[j];
        }
      }

      for (i = 0; i < out.height; i++)
      {
        for (k = out.width - 1; k > j + splits; k--)
        {
          expand[i][k] = expand[i][k - splits];
        }

        for (k = 1; k <= splits; k++)
        {
          frac = (float)k / (float)(splits + 1);
          LerpDrawVertAmount(&expand[i][j], &expand[i][j + splits + 1], frac, &expand[i][j + k]);
        }
      }
    }

  }

  maxSplits = (maxsize - inMesh->height) / (inMesh->height - 1);
  for (h = 0, j = 0; h < inMesh->height - 1; h++, j += splits + 1)
  {
    maxLength = 0.0f;

    for (i = 0; i < out.width; i++)
    {
      VectorSubtract(expand[j + 1][i].xyz, expand[j][i].xyz, delta);
      len = VectorLength(delta);
      if (len > maxLength)
      {
        maxLength = len;
      }
    }

    splits = (int)((1.0f / subdivSize) * maxLength);
    if (splits > maxSplits)
    {
      splits = maxSplits;
    }

    heightTable[h] = splits + 1;

    if (splits <= 0)
    {
      continue;
    }

    {
      out.height += splits;

      if (heightArr)
      {
        for (k = out.height - 1; k >= j + splits; k--)
        {
          heightArr[k] = heightArr[k - splits];
        }
        for (k = 1; k <= splits; k++)
        {
          heightArr[j + k] = heightArr[j];
        }
      }

      for (i = 0; i < out.width; i++)
      {
        for (k = out.height - 1; k > j + splits; k--)
        {
          expand[k][i] = expand[k - splits][i];
        }

        for (k = 1; k <= splits; k++)
        {
          frac = (float)k / (float)(splits + 1);
          LerpDrawVertAmount(&expand[j][i], &expand[j + splits + 1][i], frac, &expand[j + k][i]);
        }
      }
    }

  }

  out.verts = &expand[0][0];
  for (i = 1; i < out.height; i++)
  {
    memmove(out.verts + i * out.width, &expand[i][0], out.width * sizeof(MeshVert_t));
  }

  return CopyMesh(&out);
}
