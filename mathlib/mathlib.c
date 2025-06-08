#include "mathlib.h"

/******************************************************************************
 * MATH                                                                       *
 ******************************************************************************/
#if 1
Vector3 CrossProduct(Vector3 a, Vector3 b) {
    Vector3 res;
    res.x = a.y * b.z - a.z * b.y;
    res.y = a.z * b.x - a.x * b.z;
    res.z = a.x * b.y - a.y * b.x;
    return res;
}

// Vector3 addition: result = a + b
Vector3 Add(Vector3 a, Vector3 b) {
    return (Vector3) {
        a.x + b.x,
            a.y + b.y,
            a.z + b.z
    };
}

Vector3 Subtract(Vector3 a, Vector3 b) {
    Vector3 res = { a.x - b.x, a.y - b.y, a.z - b.z };
    return res;
}

// Vector3 scaling: result = v * s
Vector3 Scale(Vector3 v, float s) {
    return (Vector3) {
        v.x* s,
            v.y* s,
            v.z* s
    };
}

float DotProduct(Vector3 a, Vector3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// Вспомогательная функция для длины вектора
float VectorLength(Vector3 v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

// Нормализация вектора
Vector3 Normalize(Vector3 v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 1e-6f) {
        v.x /= len;
        v.y /= len;
        v.z /= len;
    }
    return v;
}

Vector4 MultiplyMatrixVector(Matrix4x4 m, Vector4 v) {
    Vector4 r;
    r.x = m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z + m.m[0][3] * v.w;
    r.y = m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z + m.m[1][3] * v.w;
    r.z = m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z + m.m[2][3] * v.w;
    r.w = m.m[3][0] * v.x + m.m[3][1] * v.y + m.m[3][2] * v.z + m.m[3][3] * v.w;
    return r;
}

Matrix4x4 PerspectiveMatrix(float fovRadians, float aspect, float nearPlane, float farPlane) {
    float f = 1.0f / tanf(fovRadians * 0.5f);
    float rangeInv = 1.0f / (nearPlane - farPlane); // note the order

    Matrix4x4 mat = { 0 };

    mat.m[0][0] = f / aspect;
    mat.m[1][1] = f;
    mat.m[2][2] = (farPlane + nearPlane) * rangeInv;
    mat.m[2][3] = -1.0f;
    mat.m[3][2] = (2.0f * farPlane * nearPlane) * rangeInv;

    return mat;
}

// Backface culling
bool IsTriangleVisible(Vector3* pts, Vector3 cameraPos)
{
    Vector3 v0v1 = Subtract(pts[1], pts[0]);
    Vector3 v0v2 = Subtract(pts[2], pts[0]);
    Vector3 normal = Normalize(CrossProduct(v0v1, v0v2));

    Vector3 viewVec = Normalize(Subtract(cameraPos, pts[0]));

    float dot = DotProduct(normal, viewVec);

    return dot > 0.0f;  // front-facing if dot is positive
}

// Вращение вершины по углам ax и ay
Vector3 RotateVertex(Vector3 v, float ax, float ay) {
    Vector3 res = v;

    // Вращение вокруг X
    float cosX = cosf(ax);
    float sinX = sinf(ax);
    float y = res.y * cosX - res.z * sinX;
    float z = res.y * sinX + res.z * cosX;
    res.y = y;
    res.z = z;

    // Вращение вокруг Y
    float cosY = cosf(ay);
    float sinY = sinf(ay);
    float x = res.x * cosY + res.z * sinY;
    z = -res.x * sinY + res.z * cosY;
    res.x = x;
    res.z = z;

    return res;
}

// Вычисление нормали к треугольнику по трём вершинам (в мировых координатах)
Vector3 ComputeNormal(Vector3 a, Vector3 b, Vector3 c) {
    Vector3 ab = Subtract(b, a);
    Vector3 ac = Subtract(c, a);
    Vector3 normal = CrossProduct(ab, ac);

    // Added explicit tolerance check for degenerate triangles
    if (VectorLength(normal) < 1e-6f)
        return (Vector3) { 0, 0, 0 }; // Avoid normalizing zero vectors

    return Normalize(normal);
}

Matrix4x4 IdentityMatrix()
{
    Matrix4x4 mat = { 0 };
    for (int i = 0; i < 4; ++i)
        mat.m[i][i] = 1.0f;
    return mat;
}

Matrix4x4 TranslationMatrix(float x, float y, float z) {
    Matrix4x4 m = IdentityMatrix();
    m.m[0][3] = x;
    m.m[1][3] = y;
    m.m[2][3] = z;
    return m;
}

Matrix4x4 ScalingMatrix(float sx, float sy, float sz) {
    Matrix4x4 mat = { 0 };
    mat.m[0][0] = sx;
    mat.m[1][1] = sy;
    mat.m[2][2] = sz;
    mat.m[3][3] = 1.0f;
    return mat;
}

Matrix4x4 RotationX(float angleRad) {
    Matrix4x4 mat = IdentityMatrix();
    float c = cosf(angleRad);
    float s = sinf(angleRad);
    mat.m[1][1] = c;
    mat.m[1][2] = s;
    mat.m[2][1] = -s;
    mat.m[2][2] = c;
    return mat;
}

Matrix4x4 RotationY(float angleRad) {
    Matrix4x4 mat = IdentityMatrix();
    float c = cosf(angleRad);
    float s = sinf(angleRad);
    mat.m[0][0] = c;
    mat.m[0][2] = -s;
    mat.m[2][0] = s;
    mat.m[2][2] = c;
    return mat;
}

Matrix4x4 RotationZ(float angleRad) {
    Matrix4x4 mat = IdentityMatrix();
    float c = cosf(angleRad);
    float s = sinf(angleRad);
    mat.m[0][0] = c;
    mat.m[0][1] = s;
    mat.m[1][0] = -s;
    mat.m[1][1] = c;
    return mat;
}

Matrix4x4 MatrixMultiply(Matrix4x4 a, Matrix4x4 b) {
    Matrix4x4 result = { 0 };
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            for (int k = 0; k < 4; ++k) {
                result.m[row][col] += a.m[row][k] * b.m[k][col];
            }
        }
    }
    return result;
}

Vector3 TransformVertex(Vector3 v, Matrix4x4 m) {
    Vector3 r;
    r.x = v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0] + m.m[3][0];
    r.y = v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1] + m.m[3][1];
    r.z = v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2] + m.m[3][2];
    return r;
}

Vector4 TransformVertex4(Vector3 v, Matrix4x4 m) {
    Vector4 in = { v.x, v.y, v.z, 1.0f };
    return MultiplyMatrixVector(m, in);
}

Matrix4x4 LookAt(Vector3 eye, Vector3 target, Vector3 up) {
    // 1) Compute camera axes in world‐space
    //    We want a right‐handed coordinate frame where:
    //      zaxis = normalize(eye – target)   (“backwards” direction)
    //      xaxis = normalize(up × zaxis)     (right direction)
    //      yaxis = zaxis × xaxis             (true “up”)
    Vector3 zaxis = Normalize(Subtract(eye, target));   // "back"
    Vector3 xaxis = Normalize(CrossProduct(up, zaxis)); // "right"
    Vector3 yaxis = CrossProduct(zaxis, xaxis);         // "up"

    // 2) Build a row‐major 4×4 view matrix so that
    //      (viewMatrix * [vx, vy, vz, 1]^T) =
    //        [ dot(xaxis, v–eye),  dot(yaxis, v–eye),  dot(zaxis, v–eye),  1 ]^T
    //    which puts 'eye' at the origin in view‐space, looking toward –Z (i.e. down –zaxis).
    Matrix4x4 view;
    // Row 0: transform world→Xview, plus translation
    view.m[0][0] = xaxis.x;
    view.m[0][1] = xaxis.y;
    view.m[0][2] = xaxis.z;
    view.m[0][3] = -DotProduct(xaxis, eye);

    // Row 1: transform world→Yview, plus translation
    view.m[1][0] = yaxis.x;
    view.m[1][1] = yaxis.y;
    view.m[1][2] = yaxis.z;
    view.m[1][3] = -DotProduct(yaxis, eye);

    // Row 2: transform world→Zview, plus translation
    view.m[2][0] = zaxis.x;
    view.m[2][1] = zaxis.y;
    view.m[2][2] = zaxis.z;
    view.m[2][3] = -DotProduct(zaxis, eye);

    // Row 3: because this is an affine transform, bottom row is (0,0,0,1)
    view.m[3][0] = 0.0f;
    view.m[3][1] = 0.0f;
    view.m[3][2] = 0.0f;
    view.m[3][3] = 1.0f;

    return view;
}

Barycentric ComputeBarycentrics(Vector2 p, Vector2 a, Vector2 b, Vector2 c) {
    float denom = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
    if (fabsf(denom) < 1e-6f) {
        return (Barycentric){ -1.0f, -1.0f, -1.0f }; // Indicates degenerate triangle
    }
    float l1 = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / denom;
    float l2 = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / denom;
    float l3 = 1.0f - l1 - l2;
    return (Barycentric){ l1, l2, l3 };
}

Vector2 InterpolateUV(Vector2 uvs[3], float invWs[3], Barycentric* bary)
{
    float invW = bary->lambda1 * invWs[0] + bary->lambda2 * invWs[1] + bary->lambda3 * invWs[2];
    float u = (bary->lambda1 * uvs[0].x * invWs[0] +
        bary->lambda2 * uvs[1].x * invWs[1] +
        bary->lambda3 * uvs[2].x * invWs[2]) / invW;

    float v = (bary->lambda1 * uvs[0].y * invWs[0] +
        bary->lambda2 * uvs[1].y * invWs[1] +
        bary->lambda3 * uvs[2].y * invWs[2]) / invW;

    return (Vector2){ u, v };
}

bool IsInsideClipPlane(Vector4* v, ClipPlane plane) {
    switch (plane) {
    case PLANE_LEFT:   return v->x >= -v->w;
    case PLANE_RIGHT:  return v->x <= v->w;
    case PLANE_BOTTOM: return v->y >= -v->w;
    case PLANE_TOP:    return v->y <= v->w;
    case PLANE_NEAR:   return v->z >= -v->w;  // ← FIXED
    case PLANE_FAR:    return v->z <= v->w;   // ← FIXED
    default: return true;
    }
}

float IntersectT(const Vector4* a, const Vector4* b, ClipPlane plane)
{
    float aVal = 0.0f, bVal = 0.0f;

    switch (plane) {
    case PLANE_LEFT:   aVal = a->x + a->w; bVal = b->x + b->w; break;
    case PLANE_RIGHT:  aVal = a->x - a->w; bVal = b->x - b->w; break;
    case PLANE_BOTTOM: aVal = a->y + a->w; bVal = b->y + b->w; break;
    case PLANE_TOP:    aVal = a->y - a->w; bVal = b->y - b->w; break;
    case PLANE_NEAR:   aVal = a->z + a->w; bVal = b->z + b->w; break;  // z <= -w → z + w <= 0
    case PLANE_FAR:    aVal = a->z - a->w; bVal = b->z - b->w; break;  // z >= +w → z - w >= 0
    }

    float denom = aVal - bVal;
    if (fabsf(denom) < 1e-6f) return 0.0f;
    return aVal / denom;
}

VertexOut InterpolateVertex(const VertexOut* a, const VertexOut* b, float t) {
    VertexOut out;
    out.clipPos.x = a->clipPos.x + t * (b->clipPos.x - a->clipPos.x);
    out.clipPos.y = a->clipPos.y + t * (b->clipPos.y - a->clipPos.y);
    out.clipPos.z = a->clipPos.z + t * (b->clipPos.z - a->clipPos.z);
    out.clipPos.w = a->clipPos.w + t * (b->clipPos.w - a->clipPos.w);

    out.uv.x = a->uv.x + t * (b->uv.x - a->uv.x);
    out.uv.y = a->uv.y + t * (b->uv.y - a->uv.y);

    out.worldPos.x = a->worldPos.x + t * (b->worldPos.x - a->worldPos.x);
    out.worldPos.y = a->worldPos.y + t * (b->worldPos.y - a->worldPos.y);
    out.worldPos.z = a->worldPos.z + t * (b->worldPos.z - a->worldPos.z);
    out.invW = a->invW + t * (b->invW - a->invW);

    return out;
}

void ClipPolygonAgainstPlane(VertexOut* inVerts, int inCount, ClipPlane plane, VertexOut* outVerts, int* outCount) {
    *outCount = 0;

    for (int i = 0; i < inCount; ++i) {
        VertexOut* curr = &inVerts[i];
        VertexOut* prev = &inVerts[(i + inCount - 1) % inCount];

        bool currInside = IsInsideClipPlane(&curr->clipPos, plane);
        bool prevInside = IsInsideClipPlane(&prev->clipPos, plane);

        if (currInside && prevInside) {
            outVerts[(*outCount)++] = *curr;
        }
        else if (!currInside && prevInside) {
            float t = IntersectT(&prev->clipPos, &curr->clipPos, plane);
            outVerts[(*outCount)++] = InterpolateVertex(prev, curr, t);
        }
        else if (currInside && !prevInside) {
            float t = IntersectT(&curr->clipPos, &prev->clipPos, plane);
            outVerts[(*outCount)++] = InterpolateVertex(curr, prev, t);
            outVerts[(*outCount)++] = *curr;
        }
        // else both outside: discard
    }
}

int ClipTriangleAgainstFrustum(VertexOut inVerts[3], VertexOut outVerts[10]) {
    VertexOut buffer1[10];
    VertexOut buffer2[10];
    int inCount = 3;
    memcpy(buffer1, inVerts, sizeof(VertexOut) * 3);

    VertexOut* currIn = buffer1;
    VertexOut* currOut = buffer2;

    // Clip only against LEFT, RIGHT, BOTTOM, TOP planes (indices 0 to 3)
    for (int i = 0; i < 4; ++i) {
        int outCount = 0;
        ClipPolygonAgainstPlane(currIn, inCount, (ClipPlane)i, currOut, &outCount);
        if (outCount == 0) return 0;

        // Swap buffers
        VertexOut* tmp = currIn;
        currIn = currOut;
        currOut = tmp;
        inCount = outCount;
    }

    memcpy(outVerts, currIn, sizeof(VertexOut) * inCount);
    return inCount;
}
#endif
