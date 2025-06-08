#ifndef MATHLIB_H
#define MATHLIB_H

#include <Windows.h>
#include <stdbool.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    union {
        float x, u;
    };
    union {
        float y, v;
    };
} Vector2;

typedef struct {
    float x, y, z;
} Vector3;

typedef struct {
    float x, y, z, w;
} Vector4;

typedef struct {
    float m[4][4];
} Matrix4x4;

typedef struct {
    int v1, v2, v3;
    COLORREF color;
} Triangle;

typedef struct {
    Vector3 worldPos;
    Vector4 clipPos;
    Vector2 uv;
    float invW;
} VertexOut;

typedef struct {
    float lambda1, lambda2, lambda3;
} Barycentric;

typedef enum {
    PLANE_LEFT, PLANE_RIGHT,
    PLANE_BOTTOM, PLANE_TOP,
    PLANE_NEAR, PLANE_FAR
} ClipPlane;



// Math forward declarations
#if 1
Vector3 CrossProduct(Vector3 a, Vector3 b);
Vector3 Add(Vector3 a, Vector3 b);
Vector3 Subtract(Vector3 a, Vector3 b);
Vector3 Scale(Vector3 v, float s);
float DotProduct(Vector3 a, Vector3 b);
float VectorLength(Vector3 v);
Vector3 Normalize(Vector3 v);
Vector4 MultiplyMatrixVector(Matrix4x4 m, Vector4 v);
Matrix4x4 PerspectiveMatrix(float fovRadians, float aspect, float nearPlane, float farPlane);
bool IsTriangleVisible(Vector3* pts, Vector3 cameraPos);
Vector3 RotateVertex(Vector3 v, float ax, float ay);
Vector3 ComputeNormal(Vector3 a, Vector3 b, Vector3 c);
Matrix4x4 IdentityMatrix();
Matrix4x4 TranslationMatrix(float x, float y, float z);
Matrix4x4 ScalingMatrix(float sx, float sy, float sz);
Matrix4x4 RotationX(float angleRad);
Matrix4x4 RotationY(float angleRad);
Matrix4x4 RotationZ(float angleRad);
Matrix4x4 MatrixMultiply(Matrix4x4 a, Matrix4x4 b);
Vector3 TransformVertex(Vector3 v, Matrix4x4 m);
Vector4 TransformVertex4(Vector3 v, Matrix4x4 m);
Matrix4x4 LookAt(Vector3 eye, Vector3 target, Vector3 up);
Barycentric ComputeBarycentrics(Vector2 p, Vector2 a, Vector2 b, Vector2 c);
Vector2 InterpolateUV(Vector2 uvs[3], const float invWs[3], Barycentric* bary);

bool IsInsideClipPlane(Vector4* v, ClipPlane plane);
float IntersectT(const Vector4* a, const Vector4* b, ClipPlane plane);
VertexOut InterpolateVertex(const VertexOut* a, const VertexOut* b, float t);
void ClipPolygonAgainstPlane(VertexOut* inVerts, int inCount, ClipPlane plane, VertexOut* outVerts, int* outCount);
int ClipTriangleAgainstFrustum(VertexOut inVerts[3], VertexOut outVerts[10]);
#endif

#ifdef __cplusplus
}
#endif

#endif  /* MATHLIB_H */
