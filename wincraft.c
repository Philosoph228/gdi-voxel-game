#define NOMINMAX
#include <windows.h>

#define _USE_MATH_DEFINES
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <float.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>
#include <stdint.h>

#define WINCRAFT_IMPL
#include "wincraft.h"

#define RECTWIDTH(rc) ((rc).right - (rc).left)
#define RECTHEIGHT(rc) ((rc).bottom - (rc).top)

/******************************************************************************\
*                                                                              *
*                                  MATH UTILS                                  *
*                                                                              *
\******************************************************************************/
#if 1

/*********************************** COMMON ***********************************/
#if 1
float fade(float t)
{
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

float lerp(float t, float a, float b)
{
    return a + t * (b - a);
}

float grad(int hash, float x, float y, float z)
{
    int h = hash & 15;
    float u = h < 8 ? x : y;
    float v = h < 4 ? y : (h == 12 || h == 14 ? x : z);
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}

int FloorDiv(int a, int b)
{
    return (a < 0) ? ((a - b + 1) / b) : (a / b);
}

float Frac(float x) {
    return x - floorf(x);
}

/**
 * @brief Clamps a float value to the specified [min, max] range.
 *
 * @param x The value to clamp.
 * @param min The lower bound.
 * @param max The upper bound.
 * @return The clamped value.
 */
float clamp(float x, float min, float max) {
    if (x < min) return min;
    if (x > max) return max;
    return x;
}
#endif  /* COMMON */

/******************************** VECTOR MATH *********************************/
#if 1
/**
 * @brief Computes the cross product of two 3D vectors.
 *
 * Given two input vectors `a` and `b`, this function returns a new vector
 * that is perpendicular (orthogonal) to both `a` and `b`, following the
 * right-hand rule.
 *
 * The cross product is defined as:
 *   res.x = a.y * b.z - a.z * b.y
 *   res.y = a.z * b.x - a.x * b.z
 *   res.z = a.x * b.y - a.y * b.x
 *
 * @param a The first input 3D vector.
 * @param b The second input 3D vector.
 * @return A new Vector3 that is the cross product of `a` and `b`.
 *
 * @note The cross product is essential in graphics and physics for computing
 *       surface normals, determining orientation, torque, and constructing
 *       orthonormal bases in 3D space.
 */
Vector3 CrossProduct(Vector3 a, Vector3 b) {
    Vector3 res;
    res.x = a.y * b.z - a.z * b.y;
    res.y = a.z * b.x - a.x * b.z;
    res.z = a.x * b.y - a.y * b.x;
    return res;
}

/**
 * @brief Adds two 3D vectors component-wise.
 *
 * This function performs a component-wise addition of two 3D vectors `a` and `b`,
 * returning a new vector where each component is the sum of the corresponding components
 * of `a` and `b`:
 *   result.x = a.x + b.x
 *   result.y = a.y + b.y
 *   result.z = a.z + b.z
 *
 * @param a The first input vector.
 * @param b The second input vector.
 * @return A new Vector3 representing the sum of `a` and `b`.
 *
 * @note Vector addition is a fundamental operation in graphics and physics, commonly used
 *       in position updates, velocity integration, and geometric computations.
 */
Vector3 Add(Vector3 a, Vector3 b) {
    return (Vector3) {
        a.x + b.x,
            a.y + b.y,
            a.z + b.z
    };
}

/**
 * @brief Subtracts one 3D vector from another component-wise.
 *
 * This function computes the difference between two 3D vectors `a` and `b`
 * by subtracting each component of `b` from the corresponding component of `a`:
 *   result.x = a.x - b.x
 *   result.y = a.y - b.y
 *   result.z = a.z - b.z
 *
 * @param a The vector to subtract from (minuend).
 * @param b The vector to subtract (subtrahend).
 * @return A new Vector3 representing the component-wise difference `a - b`.
 *
 * @note Vector subtraction is used in calculating direction vectors, offsets,
 *       relative positions, and input deltas in graphics and simulation logic.
 */
Vector3 Subtract(Vector3 a, Vector3 b) {
    Vector3 res = { a.x - b.x, a.y - b.y, a.z - b.z };
    return res;
}

/**
 * @brief Scales a 3D vector by a scalar value.
 *
 * This function multiplies each component of the vector `v` by the scalar `s`,
 * returning a new vector that points in the same (or opposite) direction but
 * with its magnitude scaled:
 *   result.x = v.x * s
 *   result.y = v.y * s
 *   result.z = v.z * s
 *
 * @param v The input vector to be scaled.
 * @param s The scalar value to scale the vector by.
 * @return A new Vector3 representing the scaled vector.
 *
 * @note Vector scaling is used in transformations, movement simulation,
 *       direction weighting, and projection calculations.
 */
Vector3 Scale(Vector3 v, float s) {
    return (Vector3) {
        v.x* s,
            v.y* s,
            v.z* s
    };
}

/**
 * @brief Computes the dot product of two 3D vectors.
 *
 * The dot product is a scalar value that measures the cosine of the angle
 * between two vectors and the product of their magnitudes. It is defined as:
 *   dot = a.x * b.x + a.y * b.y + a.z * b.z
 *
 * @param a The first input vector.
 * @param b The second input vector.
 * @return The dot product of vectors `a` and `b`.
 *
 * @note The dot product is widely used in graphics and physics to:
 *       - Determine angle similarity or orthogonality
 *       - Project one vector onto another
 *       - Compute lighting (e.g., Lambertian reflectance)
 */
float DotProduct(Vector3 a, Vector3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

/**
 * @brief Computes the length (magnitude) of a 3D vector.
 *
 * This function calculates the Euclidean norm (L2 norm) of the vector `v` using the formula:
 *   length = sqrt(v.x² + v.y² + v.z²)
 *
 * @param v The input vector.
 * @return The scalar length (magnitude) of the vector `v`.
 *
 * @note This is commonly used in normalization, distance calculations, and
 *       determining vector magnitudes in physics and graphics simulations.
 */
float VectorLength(Vector3 v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

/**
 * @brief Returns a normalized (unit length) version of a 3D vector.
 *
 * This function scales the input vector `v` so that it has a length of 1,
 * preserving its direction. If the vector is very close to zero length
 * (i.e., below a small threshold), the original vector is returned unmodified
 * to avoid division by zero.
 *
 * The normalization is performed as:
 *   v.x /= length;
 *   v.y /= length;
 *   v.z /= length;
 *
 * @param v The input vector to normalize.
 * @return A normalized Vector3 (unit length) if the input is non-zero;
 *         otherwise, the original vector.
 *
 * @note Normalized vectors are commonly used to represent directions,
 *       and are critical in lighting calculations, physics, and camera control.
 */
Vector3 Normalize(Vector3 v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 1e-6f) {
        v.x /= len;
        v.y /= len;
        v.z /= len;
    }
    return v;
}

/**
 * @brief Multiplies a 4x4 matrix by a 4D vector.
 *
 * This function performs standard matrix-vector multiplication using row-major order:
 *   r = M * v
 * where `M` is a 4x4 transformation matrix and `v` is a 4D vector. The resulting vector `r`
 * is computed as:
 *   r.x = m[0][0]*v.x + m[0][1]*v.y + m[0][2]*v.z + m[0][3]*v.w
 *   r.y = m[1][0]*v.x + m[1][1]*v.y + m[1][2]*v.z + m[1][3]*v.w
 *   r.z = m[2][0]*v.x + m[2][1]*v.y + m[2][2]*v.z + m[2][3]*v.w
 *   r.w = m[3][0]*v.x + m[3][1]*v.y + m[3][2]*v.z + m[3][3]*v.w
 *
 * @param m The 4x4 transformation matrix.
 * @param v The input 4D vector to be transformed.
 * @return The transformed 4D vector.
 *
 * @note This function is essential for performing transformations in 3D graphics,
 *       including translation, rotation, scaling, and perspective projection. It
 *       works in homogeneous coordinates and is used heavily in vertex shaders.
 */
Vector4 MultiplyMatrixVector(Matrix4x4 m, Vector4 v) {
    Vector4 r;
    r.x = m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z + m.m[0][3] * v.w;
    r.y = m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z + m.m[1][3] * v.w;
    r.z = m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z + m.m[2][3] * v.w;
    r.w = m.m[3][0] * v.x + m.m[3][1] * v.y + m.m[3][2] * v.z + m.m[3][3] * v.w;
    return r;
}

/**
 * @brief Creates a perspective projection matrix.
 *
 * This function generates a right-handed perspective projection matrix based on the
 * provided field of view, aspect ratio, and near/far clipping planes. It maps 3D points
 * into normalized device coordinates (NDC) suitable for rasterization.
 *
 * The resulting matrix has the form:
 * ```
 * [ f/aspect   0        0                          0 ]
 * [    0       f        0                          0 ]
 * [    0       0   (n+f)/(n−f)    (2nf)/(n−f)       ]
 * [    0       0       −1                          0 ]
 * ```
 * where:
 *   - `f = 1 / tan(fov / 2)`
 *   - `n` = near plane
 *   - `f` = far plane
 *
 * @param fovRadians Field of view in radians (vertical).
 * @param aspect Aspect ratio of the viewport (width / height).
 * @param nearPlane Distance to the near clipping plane (> 0).
 * @param farPlane Distance to the far clipping plane (> nearPlane).
 * @return A 4x4 Matrix4x4 representing the perspective projection transformation.
 *
 * @note This is a core operation in 3D rendering pipelines, used to simulate
 *       depth and field of view in a camera. It's typically applied to
 *       world-space or view-space coordinates before rasterization.
 *
 * @warning The function assumes a right-handed coordinate system and that
 *          `nearPlane != farPlane`.
 */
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

/**
 * @brief Determines if a triangle is front-facing relative to the camera.
 *
 * This function checks whether a triangle, defined by three 3D vertices, is
 * facing toward the camera. It uses the surface normal (via cross product)
 * and compares it with the camera's viewing direction using the dot product.
 *
 * - If the dot product between the triangle's normal and the view vector is positive,
 *   the triangle is considered front-facing (visible).
 * - If the dot product is zero or negative, the triangle is considered back-facing
 *   (not visible under back-face culling).
 *
 * @param pts Array of three Vector3 vertices representing the triangle.
 * @param cameraPos The camera's position in world space.
 * @return `true` if the triangle is front-facing (visible), `false` otherwise.
 *
 * @note This is typically used in software rasterizers or custom renderers for
 *       implementing back-face culling, which improves performance by not rendering
 *       triangles facing away from the camera.
 *
 * @warning Assumes the vertices are in **counter-clockwise (CCW)** winding order
 *          when viewed from the front.
 */
bool IsTriangleVisible(Vector3* pts, Vector3 cameraPos)
{
    Vector3 v0v1 = Subtract(pts[1], pts[0]);
    Vector3 v0v2 = Subtract(pts[2], pts[0]);
    Vector3 normal = Normalize(CrossProduct(v0v1, v0v2));

    Vector3 viewVec = Normalize(Subtract(cameraPos, pts[0]));

    float dot = DotProduct(normal, viewVec);

    return dot > 0.0f;  // front-facing if dot is positive
}

/**
 * @brief Rotates a 3D vertex around the X and Y axes.
 *
 * This function applies two sequential rotations to the input 3D vector `v`:
 * - First, it rotates the vector around the X-axis by angle `ax` (in radians).
 * - Then, it rotates the result around the Y-axis by angle `ay` (in radians).
 *
 * The rotation is applied in the following order:
 *   1. X-axis rotation:
 *      ```
 *      y' = y * cos(ax) - z * sin(ax)
 *      z' = y * sin(ax) + z * cos(ax)
 *      ```
 *   2. Y-axis rotation:
 *      ```
 *      x' = x * cos(ay) + z * sin(ay)
 *      z' = -x * sin(ay) + z * cos(ay)
 *      ```
 *
 * @param v The input vector to rotate.
 * @param ax Rotation angle around the X-axis in radians.
 * @param ay Rotation angle around the Y-axis in radians.
 * @return The rotated Vector3.
 *
 * @note This function is useful for manually transforming points in 3D space
 *       without using full transformation matrices—often used in simple engines,
 *       debugging, or custom procedural geometry.
 *
 * @warning This does not perform rotation around the Z-axis. Use a full rotation
 *          matrix or apply `RotationZ()` if needed.
 */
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

/**
 * @brief Computes the surface normal of a triangle defined by three 3D points.
 *
 * Given three points `a`, `b`, and `c` in 3D space, this function computes the
 * triangle's surface normal using the cross product of the edges `ab` and `ac`:
 *
 * ```
 *   ab = b - a
 *   ac = c - a
 *   normal = normalize(cross(ab, ac))
 * ```
 *
 * If the resulting normal vector is too close to zero (i.e., the triangle is
 * degenerate or nearly flat), the function returns the zero vector `{0, 0, 0}`
 * instead of attempting to normalize it.
 *
 * @param a The first vertex of the triangle.
 * @param b The second vertex of the triangle.
 * @param c The third vertex of the triangle.
 * @return A normalized surface normal vector, or zero vector if degenerate.
 *
 * @note This is a critical function in 3D rendering and lighting. Surface normals
 *       are used in shading (e.g., Lambert, Phong), back-face culling, and physics.
 *
 * @warning Degenerate triangles (very small area) produce invalid normals.
 *          This function guards against dividing by zero in such cases.
 */
Vector3 ComputeNormal(Vector3 a, Vector3 b, Vector3 c) {
    Vector3 ab = Subtract(b, a);
    Vector3 ac = Subtract(c, a);
    Vector3 normal = CrossProduct(ab, ac);

    // Added explicit tolerance check for degenerate triangles
    if (VectorLength(normal) < 1e-6f)
        return (Vector3) { 0, 0, 0 }; // Avoid normalizing zero vectors

    return Normalize(normal);
}

/**
 * @brief Constructs a 4x4 identity matrix.
 *
 * An identity matrix is a special matrix where all diagonal elements are 1 and all
 * off-diagonal elements are 0. It represents a "no transformation" state in linear algebra,
 * meaning it leaves vectors unchanged when multiplied:
 *
 * ```
 * [ 1  0  0  0 ]
 * [ 0  1  0  0 ]
 * [ 0  0  1  0 ]
 * [ 0  0  0  1 ]
 * ```
 *
 * @return A 4x4 identity matrix.
 *
 * @note The identity matrix is the neutral element for matrix multiplication. It's
 *       commonly used as the starting point when building transformation matrices for
 *       translation, rotation, scaling, etc.
 */
Matrix4x4 IdentityMatrix()
{
    Matrix4x4 mat = { 0 };
    for (int i = 0; i < 4; ++i)
        mat.m[i][i] = 1.0f;
    return mat;
}

/**
 * @brief Creates a 4x4 translation matrix for 3D transformations.
 *
 * This function constructs a matrix that translates (moves) 3D points by the given
 * `x`, `y`, and `z` offsets when applied to a position vector in homogeneous coordinates.
 *
 * The resulting matrix has the form:
 * ```
 * [ 1  0  0  x ]
 * [ 0  1  0  y ]
 * [ 0  0  1  z ]
 * [ 0  0  0  1 ]
 * ```
 *
 * @param x Translation along the X-axis.
 * @param y Translation along the Y-axis.
 * @param z Translation along the Z-axis.
 * @return A 4x4 Matrix4x4 representing the translation transformation.
 *
 * @note Translation matrices are used to move objects or camera positions in world space.
 *       They can be combined with scaling and rotation matrices to form composite transforms.
 */
Matrix4x4 TranslationMatrix(float x, float y, float z) {
    Matrix4x4 m = IdentityMatrix();
    m.m[0][3] = x;
    m.m[1][3] = y;
    m.m[2][3] = z;
    return m;
}

/**
 * @brief Creates a 4x4 scaling matrix for 3D transformations.
 *
 * This function constructs a matrix that scales objects along the X, Y, and Z axes
 * by the specified factors `sx`, `sy`, and `sz`, respectively. When applied to a
 * position vector in homogeneous coordinates, this matrix scales the vector accordingly.
 *
 * The resulting matrix has the form:
 * ```
 * [ sx  0   0   0 ]
 * [ 0   sy  0   0 ]
 * [ 0   0   sz  0 ]
 * [ 0   0   0   1 ]
 * ```
 *
 * @param sx Scale factor along the X-axis.
 * @param sy Scale factor along the Y-axis.
 * @param sz Scale factor along the Z-axis.
 * @return A 4x4 Matrix4x4 representing the scaling transformation.
 *
 * @note Scaling matrices are typically combined with translation and rotation matrices
 *       to build full transformation pipelines for object manipulation in 3D space.
 */
Matrix4x4 ScalingMatrix(float sx, float sy, float sz) {
    Matrix4x4 mat = { 0 };
    mat.m[0][0] = sx;
    mat.m[1][1] = sy;
    mat.m[2][2] = sz;
    mat.m[3][3] = 1.0f;
    return mat;
}

/**
 * @brief Creates a 4x4 matrix for rotation around the X-axis.
 *
 * This function generates a matrix that rotates points around the X-axis
 * by a given angle in radians. It preserves the X component and rotates
 * the Y and Z components using standard 2D rotation formulas.
 *
 * The resulting matrix has the form:
 * ```
 * [ 1   0    0   0 ]
 * [ 0  cos  sin  0 ]
 * [ 0 −sin  cos  0 ]
 * [ 0   0    0   1 ]
 * ```
 *
 * @param angleRad Rotation angle in radians.
 * @return A 4x4 Matrix4x4 that performs rotation around the X-axis.
 *
 * @note This is commonly used in 3D graphics to rotate objects or cameras
 *       around the horizontal (X) axis, such as for pitch in first-person view.
 */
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

/**
 * @brief Creates a 4x4 matrix for rotation around the Y-axis.
 *
 * This function generates a matrix that performs a rotation around the Y-axis
 * by the specified angle in radians. It preserves the Y component while rotating
 * the X and Z components using standard 2D rotation in the XZ plane.
 *
 * The resulting matrix has the form:
 * ```
 * [  cos  0  -sin  0 ]
 * [   0   1    0   0 ]
 * [  sin  0   cos  0 ]
 * [   0   0    0   1 ]
 * ```
 *
 * @param angleRad Rotation angle in radians.
 * @return A 4x4 Matrix4x4 that performs rotation around the Y-axis.
 *
 * @note Rotation around the Y-axis is commonly used to simulate yaw (left/right turning)
 *       in camera systems and to rotate objects horizontally in world space.
 */
Matrix4x4 RotationY(float angleRad) {
    Matrix4x4 mat = IdentityMatrix();
    float c = cosf(angleRad);
    float s = sinf(angleRad);

    mat.m[0][0] = c;
    mat.m[0][2] = s;
    mat.m[2][0] = -s;
    mat.m[2][2] = c;

    return mat;
}

/**
 * @brief Creates a 4x4 matrix for rotation around the Z-axis.
 *
 * This function generates a matrix that performs a counter-clockwise rotation
 * around the Z-axis by the given angle in radians. It rotates points in the XY plane
 * while preserving the Z component.
 *
 * The resulting matrix has the form:
 * ```
 * [  cos  sin   0   0 ]
 * [ -sin  cos   0   0 ]
 * [   0    0    1   0 ]
 * [   0    0    0   1 ]
 * ```
 *
 * @param angleRad Rotation angle in radians.
 * @return A 4x4 Matrix4x4 that performs rotation around the Z-axis.
 *
 * @note Rotation around the Z-axis is commonly used to simulate roll or
 *       to rotate 2D geometry embedded in 3D space.
 */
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

/**
 * @brief Multiplies two 4x4 matrices.
 *
 * This function performs standard matrix multiplication of two 4x4 matrices `a` and `b`,
 * producing a new matrix `result = a * b`. The multiplication is done in row-major order,
 * where each element at position (row, col) is computed as the dot product of the `row`
 * from matrix `a` and the `col` from matrix `b`:
 *
 * ```
 * result[row][col] = Σ (a[row][k] * b[k][col]) for k = 0 to 3
 * ```
 *
 * @param a The left-hand side matrix.
 * @param b The right-hand side matrix.
 * @return The product of matrices `a` and `b`.
 *
 * @note Matrix multiplication is a core operation in 3D graphics pipelines,
 *       used to combine transformation matrices (e.g., model, view, projection).
 *       The order of multiplication matters: `a * b != b * a`.
 */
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

/**
 * @brief Transforms a 3D position vector using a 4x4 matrix (ignoring perspective).
 *
 * This function applies a 4x4 transformation matrix `m` to a 3D vector `v`, treating `v` as a position
 * with an implicit w = 1 (i.e., using homogeneous coordinates). The matrix is applied in **column-major order**
 * assuming affine transformations (rotation, scale, translation), but **without perspective division**.
 *
 * The transformation is computed as:
 * ```
 * r.x = v.x * m[0][0] + v.y * m[1][0] + v.z * m[2][0] + m[3][0]
 * r.y = v.x * m[0][1] + v.y * m[1][1] + v.z * m[2][1] + m[3][1]
 * r.z = v.x * m[0][2] + v.y * m[1][2] + v.z * m[2][2] + m[3][2]
 * ```
 *
 * @param v The input 3D position vector.
 * @param m The transformation matrix to apply.
 * @return The transformed 3D vector.
 *
 * @note This is used for transforming points in world, view, or object space when
 *       perspective is not yet applied. For full 3D pipeline use, consider using
 *       `TransformVertex4()` and performing perspective division afterward.
 *
 * @warning This function does not include the w-component or perspective divide,
 *          and should not be used for camera projection directly.
 */
Vector3 TransformVertex(Vector3 v, Matrix4x4 m) {
    Vector3 r;
    r.x = m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z + m.m[0][3];
    r.y = m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z + m.m[1][3];
    r.z = m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z + m.m[2][3];
    return r;
}

/**
 * @brief Transforms a 3D vector into 4D clip space using a 4x4 matrix.
 *
 * This function extends the input 3D vector `v` to homogeneous coordinates
 * by setting `w = 1.0`, then multiplies it by the provided transformation
 * matrix `m`. The result is a 4D vector typically used for projection and
 * frustum clipping.
 *
 * This operation is equivalent to:
 * ```
 * Vector4 in = { v.x, v.y, v.z, 1.0f };
 * return MultiplyMatrixVector(m, in);
 * ```
 *
 * @param v The input 3D position vector.
 * @param m The 4x4 transformation matrix (model/view/projection).
 * @return A Vector4 representing the transformed vertex in clip space.
 *
 * @note This is commonly used as the final transformation step before
 *       perspective division and viewport mapping in a 3D rendering pipeline.
 */
Vector4 TransformVertex4(Vector3 v, Matrix4x4 m) {
    Vector4 in = { v.x, v.y, v.z, 1.0f };
    return MultiplyMatrixVector(m, in);
}

/**
 * @brief Constructs a view matrix that positions and orients a camera in 3D space.
 *
 * This function builds a right-handed "look-at" view matrix that transforms world-space
 * coordinates into view-space coordinates based on a camera positioned at `eye`,
 * looking toward `target`, with the `up` vector defining the vertical orientation.
 *
 * The resulting matrix orients the camera such that:
 * - The forward (−Z) axis points from `eye` to `target`
 * - The right (+X) axis is perpendicular to `forward` and `up`
 * - The up (+Y) axis is perpendicular to both
 *
 * It is mathematically equivalent to `view = inverse(cameraTransformMatrix)`.
 *
 * @param eye The position of the camera.
 * @param target The point the camera is looking at.
 * @param up The up direction (usually {0,1,0}).
 * @return A Matrix4x4 that transforms world-space to camera (view) space.
 *
 * @note This function is fundamental in camera setup for rendering systems,
 *       especially in software or OpenGL-style pipelines.
 *
 * @warning Assumes that `eye != target` and that `up` is not colinear with the
 *          view direction.
 */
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

/**
 * @brief Computes barycentric coordinates of a point within a triangle.
 *
 * This function calculates the barycentric weights (λ₁, λ₂, λ₃) for a point `p`
 * with respect to a triangle defined by vertices `a`, `b`, and `c` in 2D space.
 * These weights represent the contribution of each vertex to the point's position,
 * and they satisfy:
 * ```
 *   p = λ₁ * a + λ₂ * b + λ₃ * c
 *   λ₁ + λ₂ + λ₃ = 1
 * ```
 *
 * @param p The 2D point to evaluate.
 * @param a First vertex of the triangle.
 * @param b Second vertex of the triangle.
 * @param c Third vertex of the triangle.
 * @return A Barycentric struct containing λ₁, λ₂, and λ₃.
 *
 * @note Barycentric coordinates are used for:
 *       - Interpolating values (UVs, colors, normals)
 *       - Point-in-triangle tests
 *       - Perspective-correct rasterization
 *
 * @warning Degenerate triangles (zero area) can result in invalid barycentric values.
 */
Barycentric ComputeBarycentrics(Vector2 p, Vector2 a, Vector2 b, Vector2 c) {
    float denom = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
    if (fabsf(denom) < 1e-6f) {
        return (Barycentric) { -1.0f, -1.0f, -1.0f }; // Indicates degenerate triangle
    }
    float l1 = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / denom;
    float l2 = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / denom;
    float l3 = 1.0f - l1 - l2;
    return (Barycentric) { l1, l2, l3 };
}

/**
 * @brief Interpolates a UV coordinate using perspective-correct barycentric weights.
 *
 * This function performs perspective-correct interpolation of texture coordinates (UVs)
 * across a triangle. It uses precomputed barycentric weights and the inverse W values
 * from each vertex to correct for distortion caused by perspective projection.
 *
 * The interpolation is calculated as:
 * ```
 *   invW = λ₁ * invW₀ + λ₂ * invW₁ + λ₃ * invW₂
 *   u = (λ₁ * uv₀.x * invW₀ + λ₂ * uv₁.x * invW₁ + λ₃ * uv₂.x * invW₂) / invW
 *   v = (λ₁ * uv₀.y * invW₀ + λ₂ * uv₁.y * invW₁ + λ₃ * uv₂.y * invW₂) / invW
 * ```
 *
 * @param uvs Array of 3 UV coordinates at triangle vertices.
 * @param invWs Array of 1/W values at each vertex (for perspective correction).
 * @param bary Pointer to the barycentric coordinates for the pixel.
 * @return A 2D vector containing the interpolated UV coordinate.
 *
 * @note This is essential for accurate texture sampling in rasterization,
 *       especially when dealing with large perspective distortions.
 *
 * @warning If `invW` is near zero, the function may return (0, 0) or an average UV
 *          depending on implementation, to avoid division by zero.
 */
Vector2 InterpolateUV(Vector2 uvs[3], float invWs[3], Barycentric* bary)
{
    float invW = bary->lambda1 * invWs[0] + bary->lambda2 * invWs[1] + bary->lambda3 * invWs[2];
    if (invW < 1e-6f) invW = 1e-6f;

    float u = (bary->lambda1 * uvs[0].x * invWs[0] +
        bary->lambda2 * uvs[1].x * invWs[1] +
        bary->lambda3 * uvs[2].x * invWs[2]) / invW;

    float v = (bary->lambda1 * uvs[0].y * invWs[0] +
        bary->lambda2 * uvs[1].y * invWs[1] +
        bary->lambda3 * uvs[2].y * invWs[2]) / invW;

    return (Vector2) { u, v };
}

/// Identity quaternion (no rotation)
Quaternion Quaternion_Identity() {
    return (Quaternion) { 0, 0, 0, 1 };
}

/// Creates a quaternion from axis-angle (radians)
Quaternion Quaternion_FromAxisAngle(Vector3 axis, float angleRad) {
    Vector3 n = Normalize(axis);
    float half = angleRad * 0.5f;
    float s = sinf(half);
    return (Quaternion) {
        n.x* s,
            n.y* s,
            n.z* s,
            cosf(half)
    };
}

/// Normalizes a quaternion
Quaternion Quaternion_Normalize(Quaternion q) {
    float len = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len > 1e-6f) {
        float inv = 1.0f / len;
        q.x *= inv; q.y *= inv; q.z *= inv; q.w *= inv;
    }
    return q;
}

/// Multiplies two quaternions: q1 * q2 (composition of rotation)
Quaternion Quaternion_Mul(Quaternion a, Quaternion b) {
    return (Quaternion) {
        a.w* b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w* b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w* b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w* b.w - a.x * b.x - a.y * b.y - a.z * b.z
    };
}

/// Rotates a vector by a quaternion
Vector3 Quaternion_RotateVector(Quaternion q, Vector3 v) {
    Quaternion vq = { v.x, v.y, v.z, 0 };
    Quaternion inv = { -q.x, -q.y, -q.z, q.w }; // inverse for unit quaternion
    Quaternion res = Quaternion_Mul(Quaternion_Mul(q, vq), inv);
    return (Vector3) { res.x, res.y, res.z };
}

Quaternion Quaternion_Slerp(Quaternion a, Quaternion b, float t) {
    float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (dot < 0.0f) {
        b.x = -b.x; b.y = -b.y; b.z = -b.z; b.w = -b.w;
        dot = -dot;
    }

    const float EPSILON = 1e-5f;
    if (dot > 1.0f - EPSILON) {
        // Linear interpolation for near-identical quaternions
        return Quaternion_Normalize((Quaternion) {
            a.x + t * (b.x - a.x),
                a.y + t * (b.y - a.y),
                a.z + t * (b.z - a.z),
                a.w + t * (b.w - a.w)
        });
    }

    float theta0 = acosf(dot);
    float sinTheta = sinf(theta0);
    float theta = theta0 * t;

    float s0 = cosf(theta) - dot * sinf(theta) / sinTheta;
    float s1 = sinf(theta) / sinTheta;

    return (Quaternion) {
        a.x* s0 + b.x * s1,
            a.y* s0 + b.y * s1,
            a.z* s0 + b.z * s1,
            a.w* s0 + b.w * s1
    };
}

/**
 * @brief Converts a unit quaternion to a 4×4 rotation matrix (column-major, right-handed).
 *
 * This function converts a normalized quaternion into a 4×4 matrix suitable for
 * transforming vectors or building a view/projection pipeline. The matrix does not
 * include translation; it only encodes rotation.
 *
 * @param q A unit quaternion representing the desired rotation.
 * @return A 4×4 matrix equivalent to rotating by the quaternion `q`.
 *
 * @note This matrix can be composed with translation or scale matrices using `MatrixMultiply()`.
 */
Matrix4x4 RotationMatrixFromQuaternion(Quaternion q)
{
    float x = q.x, y = q.y, z = q.z, w = q.w;
    float xx = x * x, yy = y * y, zz = z * z;
    float xy = x * y, xz = x * z, yz = y * z;
    float wx = w * x, wy = w * y, wz = w * z;

    Matrix4x4 m = { 0 };

    m.m[0][0] = 1.0f - 2.0f * (yy + zz);
    m.m[0][1] = 2.0f * (xy - wz);
    m.m[0][2] = 2.0f * (xz + wy);
    m.m[0][3] = 0.0f;

    m.m[1][0] = 2.0f * (xy + wz);
    m.m[1][1] = 1.0f - 2.0f * (xx + zz);
    m.m[1][2] = 2.0f * (yz - wx);
    m.m[1][3] = 0.0f;

    m.m[2][0] = 2.0f * (xz - wy);
    m.m[2][1] = 2.0f * (yz + wx);
    m.m[2][2] = 1.0f - 2.0f * (xx + yy);
    m.m[2][3] = 0.0f;

    m.m[3][0] = 0.0f;
    m.m[3][1] = 0.0f;
    m.m[3][2] = 0.0f;
    m.m[3][3] = 1.0f;

    return m;
}

Quaternion Quaternion_FromEulerYX(float yaw, float pitch)
{
    // First: yaw around world Y
    Quaternion qYaw = Quaternion_FromAxisAngle((Vector3) { 0, 1, 0 }, yaw);

    // Then: pitch around local right axis after yaw — invert sign so positive pitch looks up
    Vector3 right = Quaternion_RotateVector(qYaw, (Vector3) { 1, 0, 0 });
    Quaternion qPitch = Quaternion_FromAxisAngle(right, -pitch);

    // Compose: pitch * yaw (apply yaw, then pitch)
    return Quaternion_Normalize(Quaternion_Mul(qPitch, qYaw));
}

/**
 * @brief Computes the inverse rotation matrix from a unit quaternion.
 *
 * Since unit quaternions represent orthonormal rotation matrices, their inverse
 * is equal to their conjugate. This function generates a rotation matrix from
 * the conjugate of the given quaternion.
 *
 * Use this for building a camera view matrix from a camera orientation quaternion.
 *
 * @param q A unit quaternion representing orientation.
 * @return A 4×4 matrix representing the inverse rotation of `q`.
 *
 * @see RotationMatrixFromQuaternion, Quaternion_Conjugate
 */
Matrix4x4 RotationMatrixFromQuaternionInverse(Quaternion q)
{
    Quaternion conj = { -q.x, -q.y, -q.z, q.w };
    return RotationMatrixFromQuaternion(conj);
}

Quaternion Quaternion_FromMatrix(Matrix4x4 m)
{
    Quaternion q;
    float trace = m.m[0][0] + m.m[1][1] + m.m[2][2];

    if (trace > 0.0f) {
        float s = sqrtf(trace + 1.0f) * 2.0f;
        q.w = 0.25f * s;
        q.x = (m.m[2][1] - m.m[1][2]) / s;
        q.y = (m.m[0][2] - m.m[2][0]) / s;
        q.z = (m.m[1][0] - m.m[0][1]) / s;
    }
    else {
        if (m.m[0][0] > m.m[1][1] && m.m[0][0] > m.m[2][2]) {
            float s = sqrtf(1.0f + m.m[0][0] - m.m[1][1] - m.m[2][2]) * 2.0f;
            q.w = (m.m[2][1] - m.m[1][2]) / s;
            q.x = 0.25f * s;
            q.y = (m.m[0][1] + m.m[1][0]) / s;
            q.z = (m.m[0][2] + m.m[2][0]) / s;
        }
        else if (m.m[1][1] > m.m[2][2]) {
            float s = sqrtf(1.0f + m.m[1][1] - m.m[0][0] - m.m[2][2]) * 2.0f;
            q.w = (m.m[0][2] - m.m[2][0]) / s;
            q.x = (m.m[0][1] + m.m[1][0]) / s;
            q.y = 0.25f * s;
            q.z = (m.m[1][2] + m.m[2][1]) / s;
        }
        else {
            float s = sqrtf(1.0f + m.m[2][2] - m.m[0][0] - m.m[1][1]) * 2.0f;
            q.w = (m.m[1][0] - m.m[0][1]) / s;
            q.x = (m.m[0][2] + m.m[2][0]) / s;
            q.y = (m.m[1][2] + m.m[2][1]) / s;
            q.z = 0.25f * s;
        }
    }

    return Quaternion_Normalize(q);
}

/**
 * @brief Determines if a vertex lies inside a specified clip plane.
 *
 * This function checks whether a 4D vertex (in clip space) is inside the viewing volume
 * defined by a given frustum plane. It is used during triangle clipping to the view frustum.
 *
 * The clip planes are:
 * - `PLANE_LEFT`:   −x ≤ w
 * - `PLANE_RIGHT`:   x ≤ w
 * - `PLANE_BOTTOM`: −y ≤ w
 * - `PLANE_TOP`:     y ≤ w
 * - `PLANE_NEAR`:   −z ≤ w
 * - `PLANE_FAR`:     z ≤ w
 *
 * @param v Pointer to the vertex in clip space.
 * @param plane The clip plane to test against.
 * @return `true` if the vertex is inside the specified plane; otherwise `false`.
 *
 * @note This is used in software rasterization and clipping pipelines, where
 *       vertices outside any frustum plane are removed or clipped.
 */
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

/**
 * @brief Computes the interpolation factor (t) for clipping a line segment against a clip plane.
 *
 * This function is used to find the point along the line segment from vertex `a` to vertex `b`
 * where it intersects a given clip plane. It calculates a parameter `t ∈ [0, 1]` such that:
 *
 * ```
 * interpolated = a + t * (b - a)
 * ```
 *
 * Each clip plane is defined by a linear equation in homogeneous clip space:
 * - Left:   x + w ≤ 0
 * - Right:  x − w ≤ 0
 * - Bottom: y + w ≤ 0
 * - Top:    y − w ≤ 0
 * - Near:   z + w ≤ 0 (OpenGL-style)
 * - Far:    z − w ≤ 0
 *
 * The function evaluates the clip equation at both `a` and `b`, then solves:
 * ```
 * t = f(a) / (f(a) - f(b))
 * ```
 *
 * @param a Pointer to the first vertex in clip space.
 * @param b Pointer to the second vertex in clip space.
 * @param plane The clip plane against which to test.
 * @return The interpolation factor `t` at which the line segment intersects the plane.
 *
 * @note Used in polygon clipping algorithms such as Sutherland–Hodgman or frustum clipping,
 *       where new vertices are generated at intersections with clip planes.
 *
 * @warning If the segment is nearly parallel to the plane (denominator near zero),
 *          the function returns `0.0f` to avoid division by zero.
 */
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

/**
 * @brief Linearly interpolates between two vertex attributes.
 *
 * This function performs linear interpolation (LERP) between two `VertexOut` structures
 * using an interpolation factor `t ∈ [0, 1]`. It interpolates the following components:
 * - `clipPos`: the 4D clip-space position
 * - `uv`: the texture coordinates
 * - `worldPos`: the original world-space position
 * - `invW`: the reciprocal of the original W value (for perspective correction)
 *
 * This is typically used during polygon clipping (e.g., frustum clipping) when
 * a new vertex must be generated between two existing vertices.
 *
 * @param a Pointer to the first vertex (t = 0).
 * @param b Pointer to the second vertex (t = 1).
 * @param t Interpolation factor (0 ≤ t ≤ 1).
 * @return A new `VertexOut` representing the interpolated vertex.
 *
 * @note This function does not perform perspective-correct interpolation itself,
 *       but the presence of `invW` allows for later use of such corrections (e.g., in UV).
 */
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

/**
 * @brief Clips a convex polygon against a single view frustum clip plane.
 *
 * This function implements a variation of the Sutherland–Hodgman polygon clipping algorithm,
 * specifically adapted for clipping triangle or convex polygon vertices in homogeneous clip space.
 * It generates a new list of vertices (`outVerts`) that remain after clipping the input polygon
 * (`inVerts`) against a single `ClipPlane`.
 *
 * Each edge of the polygon is tested against the specified plane, and new vertices may be inserted
 * at the intersection points when an edge crosses the plane boundary.
 *
 * The function supports cases where:
 * - Both vertices are inside → keep current
 * - Edge enters the visible region → emit intersection point
 * - Edge exits the visible region → emit intersection + current
 * - Both outside → discard
 *
 * @param inVerts Pointer to input vertices in homogeneous clip space.
 * @param inCount Number of input vertices (usually 3–6 for triangles).
 * @param plane The clip plane to clip against.
 * @param outVerts Output array to receive the clipped polygon vertices.
 * @param outCount Pointer to an integer that receives the number of output vertices.
 *
 * @note This function is typically used internally by `ClipTriangleAgainstFrustum` to clip
 *       triangles against all 6 frustum planes. It supports homogeneous coordinates, allowing
 *       interpolation of vertex attributes for perspective-correct rendering.
 *
 * @warning Ensure that `outVerts` has enough capacity to hold all possible outputs
 *          (up to 6 vertices for a clipped triangle).
 */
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

/**
 * @brief Clips a triangle against the view frustum’s side planes (left, right, top, bottom).
 *
 * This function clips a triangle defined by 3 vertices (`inVerts`) against the four
 * primary clip-space planes (LEFT, RIGHT, BOTTOM, TOP), generating zero or more new vertices.
 * It uses the Sutherland–Hodgman algorithm and a double-buffering approach to accumulate
 * clipped results plane-by-plane.
 *
 * Near and far plane clipping is omitted for performance or design reasons,
 * under the assumption that triangles are already inside the near/far bounds,
 * or handled separately (e.g. in z-buffer logic).
 *
 * @param inVerts Array of 3 input vertices in clip space (homogeneous coordinates).
 * @param outVerts Output array that will contain the clipped vertices (up to 10).
 * @return The number of vertices after clipping (0 if triangle is completely outside).
 *
 * @note This function is used in software rasterizers and custom rendering pipelines
 *       to prevent rendering of geometry that lies outside the view frustum.
 *       It's also helpful when performing rasterization in screen space without relying on hardware clipping.
 *
 * @warning `outVerts` must have space for at least 10 vertices. The input triangle
 *          must be in clip space and ready for further transformation (e.g. perspective divide).
 */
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

/************************** RANDOM NUMBER GENERATOR ***************************/
#if 1
/**
 * @brief Initializes a pseudo-random number generator with a given seed.
 *
 * This function sets the initial state of the RNG to the provided `seed` value.
 * If the seed is zero, a default non-zero fallback value (`0xDEADBEEF`) is used
 * to avoid degenerate or predictable sequences.
 *
 * @param rng Pointer to the RNG instance to initialize.
 * @param seed The seed value used to initialize the internal state.
 *
 * @note A non-zero seed ensures that the generator produces a unique and
 *       deterministic sequence. Using zero will fall back to a predefined constant.
 *
 * @warning If the same seed is used across multiple calls, the output sequence
 *          will be identical. For varying randomness, use different seeds (e.g., time-based).
 */
void RNG_Init(RNG* rng, uint32_t seed) {
    rng->state = seed ? seed : 0xdeadbeef;
}

/**
 * @brief Generates the next pseudo-random unsigned 32-bit integer.
 *
 * This function updates the internal state of the RNG using a simple xorshift algorithm
 * and returns the next value in the pseudo-random sequence. The xorshift method is known for
 * being fast and suitable for lightweight random number generation.
 *
 * The state transition uses:
 * ```
 * state ^= state << 13;
 * state ^= state >> 17;
 * state ^= state << 5;
 * ```
 *
 * @param rng Pointer to the RNG instance.
 * @return A 32-bit pseudo-random unsigned integer.
 *
 * @note This generator is non-cryptographic and not suitable for secure applications.
 *       It is, however, fast and useful for gameplay randomness, terrain generation, etc.
 *
 * @see RNG_Init for seeding the generator.
 */
uint32_t RNG_Next(RNG* rng) {
    rng->state ^= rng->state << 13;
    rng->state ^= rng->state >> 17;
    rng->state ^= rng->state << 5;
    return rng->state;
}

/**
 * @brief Returns a pseudo-random integer in the range [0, max).
 *
 * This function generates a random number using `RNG_Next` and reduces it
 * to a value within the specified range using the modulo operator.
 *
 * @param rng Pointer to the RNG instance.
 * @param max The upper bound (exclusive) for the result. Must be > 0.
 * @return A pseudo-random integer from 0 up to (but not including) `max`.
 *
 * @note This is a simple and efficient way to generate bounded random integers.
 *       However, it may introduce slight bias if `max` does not evenly divide
 *       the RNG's full output range. For most gameplay use cases, this is acceptable.
 *
 * @warning If `max <= 0`, the result is undefined (may return negative or crash).
 */
int RNG_NextInt(RNG* rng, int max) {
    return RNG_Next(rng) % max;
}
#endif  /* RANDOM NUMBER GENERATOR */

/******************************** PERLIN NOISE ********************************/
#if 1
#define PERLIN_TABLE_SIZE 256

static int permutations[PERLIN_TABLE_SIZE * 2];

/**
 * @brief Initializes the permutation table for Perlin noise with a given seed.
 *
 * This function sets up a deterministic pseudo-random permutation table used
 * in Perlin noise generation. It initializes the table with values [0..255],
 * shuffles them based on the seed, and duplicates the table to avoid overflow
 * during lookup (size becomes 512).
 *
 * The resulting table is used for gradient hashing in the Perlin noise algorithm.
 *
 * @param seed A seed value that determines the permutation pattern.
 *
 * @note Re-initializing with the same seed will always yield the same permutation,
 *       ensuring reproducibility (e.g., for terrain generation).
 *
 * @warning This implementation uses a simple modulo-based shuffle. For better randomness,
 *          consider using a stronger RNG (e.g., Fisher–Yates with RNG_Next).
 *
 * @see PerlinNoise for usage of the permutation table.
 */
void init_perlin_noise(int seed) {
    for (int i = 0; i < PERLIN_TABLE_SIZE; i++) {
        permutations[i] = i;
    }

    for (int i = PERLIN_TABLE_SIZE - 1; i > 0; i--) {
        int j = seed % (i + 1);
        int tmp = permutations[i];
        permutations[i] = permutations[j];
        permutations[j] = tmp;
    }

    // Repeat the permutation
    for (int i = 0; i < PERLIN_TABLE_SIZE; i++) {
        permutations[PERLIN_TABLE_SIZE + i] = permutations[i];
    }
}

/**
 * @brief Computes 3D Perlin noise at a given coordinate (x, y, z).
 *
 * This function implements Ken Perlin’s improved noise algorithm to return
 * a smooth, continuous pseudo-random value in the range [-1, 1], based on
 * the input coordinates in 3D space.
 *
 * The noise value is calculated by:
 * - Locating the unit cube containing the point
 * - Calculating fade curves for each coordinate
 * - Hashing the corner coordinates using a permutation table
 * - Computing dot products between gradient vectors and offset vectors
 * - Trilinearly interpolating the results using fade weights
 *
 * @param x The X-coordinate in 3D space.
 * @param y The Y-coordinate in 3D space.
 * @param z The Z-coordinate in 3D space.
 * @return A float value in the range [-1, 1] representing the Perlin noise at the point.
 *
 * @note Perlin noise is widely used for procedural texture generation, terrain generation,
 *       animation, and other natural-looking randomness in games and simulations.
 *
 * @warning You must call `init_perlin_noise(seed)` before using this function to ensure
 *          the permutation table is initialized correctly. The function is deterministic
 *          given a fixed seed.
 *
 * @see init_perlin_noise
 */
float PerlinNoise(float x, float y, float z) {
    int X = (int)floor(x) & 255;
    int Y = (int)floor(y) & 255;
    int Z = (int)floor(z) & 255;

    x -= floor(x);
    y -= floor(y);
    z -= floor(z);

    double u = fade(x);
    double v = fade(y);
    double w = fade(z);

    int A = permutations[X] + Y;
    int AA = permutations[A] + Z;
    int AB = permutations[A + 1] + Z;
    int B = permutations[X + 1] + Y;
    int BA = permutations[B] + Z;
    int BB = permutations[B + 1] + Z;

    return lerp(w,
        lerp(v,
            lerp(u,
                grad(permutations[AA], x, y, z),
                grad(permutations[BA], x - 1, y, z)),
            lerp(u,
                grad(permutations[AB], x, y - 1, z),
                grad(permutations[BB], x - 1, y - 1, z))),
        lerp(v,
            lerp(u,
                grad(permutations[AA + 1], x, y, z - 1),
                grad(permutations[BA + 1], x - 1, y, z - 1)),
            lerp(u,
                grad(permutations[AB + 1], x, y - 1, z - 1),
                grad(permutations[BB + 1], x - 1, y - 1, z - 1))));
}
#endif  /* PERLIN NOISE */

/*********************************** COLOR ************************************/
#if 1
/**
 * @brief Darkens or brightens a color based on the given intensity factor.
 *
 * This function applies a linear scalar `intensity` to the red, green, and blue
 * components of a color (of type `COLORREF`), resulting in a shaded version.
 * The intensity is clamped to the range [0.0, 1.0], where:
 * - `0.0` results in black (completely dark)
 * - `1.0` results in no change (full brightness)
 *
 * Rounding is used to preserve color accuracy when converting to integers.
 *
 * @param color The input color (in `COLORREF` format).
 * @param intensity A float in the range [0.0, 1.0] controlling brightness.
 * @return The shaded `COLORREF` color with brightness adjusted.
 *
 * @note This is typically used to simulate lighting effects in software renderers
 *       or for adjusting texture brightness based on normals or light direction.
 *
 * @warning Intensity values outside the [0, 1] range are clamped.
 */
COLORREF ShadeColor(COLORREF color, float intensity) {
    if (intensity < 0.0f) intensity = 0.0f;
    else if (intensity > 1.0f) intensity = 1.0f;

    // Fixed: Use rounding instead of truncation for accurate color conversion
    int r = (int)(GetRValue(color) * intensity + 0.5f);
    int g = (int)(GetGValue(color) * intensity + 0.5f);
    int b = (int)(GetBValue(color) * intensity + 0.5f);

    return RGB(r, g, b);
}

/**
 * @brief Converts a color from HSV (Hue, Saturation, Value) to RGB format.
 *
 * This function converts a color specified in the HSV color space into its equivalent
 * RGB representation. The output values are scaled to the [0, 255] range and returned
 * through the `outR`, `outG`, and `outB` pointers.
 *
 * The hue value `h` is assumed to be in the range [0, 1], where:
 * - `0.0` = red,
 * - `1.0/6.0` = yellow,
 * - `0.5` = cyan,
 * - `1.0` wraps back to red.
 *
 * @param h Hue value in the range [0.0, 1.0].
 * @param s Saturation in the range [0.0, 1.0].
 * @param v Value (brightness) in the range [0.0, 1.0].
 * @param outR Pointer to receive the red component (0–255).
 * @param outG Pointer to receive the green component (0–255).
 * @param outB Pointer to receive the blue component (0–255).
 *
 * @note HSV is commonly used for intuitive color manipulation, such as
 *       hue-based color cycling or saturation-based fading.
 *
 * @warning No clamping is done on `h`, `s`, or `v`. Inputs should be in [0, 1].
 */
void HSVtoRGB(float h, float s, float v, BYTE* outR, BYTE* outG, BYTE* outB)
{
    float r, g, b;
    int i = (int)(h * 6.0f);
    float f = h * 6.0f - i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - f * s);
    float t = v * (1.0f - (1.0f - f) * s);

    switch (i % 6) {
    case 0: r = v, g = t, b = p; break;
    case 1: r = q, g = v, b = p; break;
    case 2: r = p, g = v, b = t; break;
    case 3: r = p, g = q, b = v; break;
    case 4: r = t, g = p, b = v; break;
    case 5: r = v, g = p, b = q; break;
    }

    *outR = (BYTE)(r * 255.0f);
    *outG = (BYTE)(g * 255.0f);
    *outB = (BYTE)(b * 255.0f);
}
#endif

#endif  /* MATH UTILS */

/******************************************************************************
 *                                                                            *
 *                                    GAME                                    *
 *                                                                            *
 ******************************************************************************/
#if 1
 /**
  * @brief Allocates and zero-initializes a new GameState instance.
  *
  * This function dynamically allocates memory for a `GameState` structure and
  * zeroes its contents using `calloc`. It is the first step in initializing the
  * game's runtime state, including rendering, input, world data, and settings.
  *
  * The caller is responsible for subsequently calling `GameState_Init()` to set
  * up internal resources (textures, buffers, world state, etc.).
  *
  * @return A pointer to a newly allocated and zero-initialized `GameState`, or
  *         `NULL` if memory allocation fails.
  *
  * @note Always pair this with a corresponding cleanup routine when shutting down
  *       the game to avoid memory leaks.
  *
  * @see GameState_Init
  */
WINCRAFT_API GameState* GameState_Alloc()
{
    GameState* pGameState = calloc(1, sizeof(GameState));
    return pGameState;
}

WINCRAFT_API bool GameState_MinimalInit(GameState* pState)
{
    srand(65535);
    init_perlin_noise(65535);

    pState->gameMode = GAME_MODE_PLAYING;

    // Load textures
    static const struct {
        BlockId blockId;
        const char* path;
    } textureList[] = {
        {.blockId = BLOCK_STONE,                   .path = "stone.bmp"                     },
        {.blockId = BLOCK_GRASS,                   .path = "grass.bmp"                     },
        {.blockId = BLOCK_DIRT,                    .path = "dirt.bmp"                      },
        {.blockId = BLOCK_COBBLESTONE,             .path = "cobblestone.bmp"               },
        {.blockId = BLOCK_PLANKS,                  .path = "planks.bmp"                    },
        {.blockId = BLOCK_GOLD,                    .path = "gold.bmp"                      },
        {.blockId = BLOCK_IRON,                    .path = "iron.bmp"                      },
        {.blockId = BLOCK_DOUBLE_SLAB,             .path = "double_slab.bmp"               },
        {.blockId = BLOCK_BRICKS,                  .path = "bricks.bmp"                    },
        {.blockId = BLOCK_MOSSY_COBBLESTONE,       .path = "mossy_cobblestone.bmp"         },
        {.blockId = BLOCK_OBSIDIAN,                .path = "obsidian.bmp"                  },
        {.blockId = BLOCK_GRASS_SIDE,              .path = "grass_block_side.bmp"          },
        {.blockId = BLOCK_GLASS,                   .path = "glass.bmp"                     },
        {.blockId = BLOCK_LEAVES,                  .path = "leaves.bmp"                    },
        {.blockId = BLOCK_LOG,                     .path = "oak_log.bmp"                   },
        {.blockId = BLOCK_LOG_TOP,                 .path = "oak_log_top.bmp"               },
        {.blockId = BLOCK_GRASS_SIDE_OVERLAY,      .path = "grass_block_side_overlay.bmp"  },
    };

    pState->textures = calloc(BLOCK_COUNT, sizeof(BYTE*));
    if (!pState->textures)
        return FALSE;

    for (size_t nIdx = 0; nIdx < sizeof(textureList) / sizeof(*textureList); ++nIdx)
    {
        static const char format[] = ".\\textures\\%s";

        int w, h;
        char* fullPath = NULL;

        BlockId texId = textureList[nIdx].blockId;
        const char* filename = textureList[nIdx].path;

        if (pState->textures[texId] != NULL || !filename || *filename == '\0' || texId == BLOCK_AIR)
            return FALSE;

        int pathLen = snprintf(NULL, 0, format, filename);
        if (pathLen < 0)
            return FALSE;

        fullPath = malloc(pathLen + 1);
        if (!fullPath)
            return FALSE;

        sprintf(fullPath, format, filename);
        void* pTexture = LoadBMP(fullPath, &w, &h);
        if (!pTexture)
            // free(fullPath);
            return FALSE;

        pState->textures[texId] = pTexture;
        // free(fullPath);
    }

    // Mouse proc
    pState->mouseProc = Game_MouseProc;

    // Load settings
    LoadSettings(pState);

    // Set variables
    pState->placeBlockId = BLOCK_DIRT;
    pState->light = (Vector4){ 0.0f, -1.0f, 0.0f, 0.0f };
    pState->skipNextMouseDelta = false;
    pState->enableWireframe = false;
    pState->enableClipping = true;

    pState->yaw = 0.0f;
    pState->pitch = 0.0f;
    pState->orientation = Quaternion_Identity();
}

/**
 * @brief Initializes the core runtime state of the game engine.
 *
 * This function performs full initialization of a `GameState` structure, including:
 * - Setting default game mode and configuration
 * - Loading textures into memory
 * - Initializing random number generation and Perlin noise
 * - Setting up the camera's projection matrix
 * - Creating the software rendering backbuffer
 * - Loading or generating the world data
 * - Assigning input/mouse callbacks and rendering settings
 *
 * Texture paths are hardcoded to a specific directory and loaded from BMP files.
 * World data is either loaded from disk or generated procedurally on failure.
 *
 * @param pState A pointer to an already allocated `GameState` (see `GameState_Alloc`).
 * @return `TRUE` if initialization succeeds; `FALSE` if any critical step fails.
 *
 * @note This function must be called after `GameState_Alloc()` and before using
 *       the game state in rendering, input, or simulation. It prepares all
 *       fundamental systems for a functional runtime environment.
 *
 * @warning The function may return `FALSE` early if memory allocation or texture
 *          loading fails. It does not currently free resources on failure.
 *
 * @see GameState_Alloc, LoadBMP, LoadWorld, RecreateBackbuffer, PerspectiveMatrix
 */
WINCRAFT_API bool GameState_Init(GameState* pState)
{
    GameState_MinimalInit(pState);

    // Init projection
    float fovRadians = pState->fov * ((float)M_PI / 180.0f);
    float aspect = (float)WIDTH / (float)HEIGHT;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;
    pState->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);

    // Set buffer size
    pState->screenWidth = WIDTH;
    pState->screenHeight = HEIGHT;
    pState->renderWidth = WIDTH / 2;
    pState->renderHeight = HEIGHT / 2;

    // Create backbuffer
    if (!RecreateBackbuffer(pState, pState->screenWidth, pState->screenHeight, pState->renderWidth, pState->renderHeight))
        return FALSE;

    // Load world
    if (!LoadWorld(&pState->world))
    {
        InitWorld(&pState->world);
    }

    return TRUE;
}

/**
 * @brief Updates internal rendering buffers and projection matrix on window resize.
 *
 * This function should be called when the game window or client area is resized.
 * It performs the following operations:
 * - Updates `screenWidth` and `screenHeight` if the size changed
 * - Resizes the render target dimensions (`renderWidth`, `renderHeight`)
 * - Recreates the software rendering backbuffer with the new dimensions
 * - Recomputes the camera's projection matrix based on the new aspect ratio and FOV
 * - Prevents division by zero when height is 0
 *
 * @param pState Pointer to the game state object.
 * @param width The new screen width in pixels.
 * @param height The new screen height in pixels.
 *
 * @note The function ensures that internal buffers and the projection matrix
 *       remain consistent with the current display size. It must be called
 *       in response to window resize events (e.g. WM_SIZE on Windows).
 *
 * @warning If `height` is 0, it is clamped to 1 to prevent a divide-by-zero
 *          in aspect ratio or projection matrix calculations.
 *
 * @see RecreateBackbuffer, PerspectiveMatrix
 */
WINCRAFT_API void GameState_BufferSizeChange(GameState* pState, unsigned int width, unsigned int height)
{
    if (width != pState->screenWidth || height != pState->screenHeight)
    {
        pState->screenWidth = width;
        pState->screenHeight = height;
        pState->renderWidth = pState->screenWidth;
        pState->renderHeight = pState->screenHeight;
        RecreateBackbuffer(pState, pState->screenWidth, pState->screenHeight, pState->renderWidth, pState->renderHeight);
    }

    if (pState->renderHeight == 0)
        pState->renderHeight = 1; // prevent divide by zero

    float fovDegrees = pState->fov;
    float fovRadians = fovDegrees * ((float)M_PI / 180.0f);
    float aspect = (float)pState->renderWidth / (float)pState->renderHeight;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    pState->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);    
}

/**
 * @brief Draws a filled rectangle directly onto the backbuffer.
 *
 * This function fills a solid rectangle of the specified width and height,
 * starting at the top-left corner `(x, y)`, with the given `color`.
 * Pixels are written directly into the software backbuffer stored in `GameState`.
 *
 * The function performs bounds checking to ensure that drawing does not exceed
 * the screen dimensions (`screenWidth`, `screenHeight`), safely skipping pixels
 * that would fall outside the visible region.
 *
 * @param pState Pointer to the current game state containing the backbuffer.
 * @param x The X-coordinate of the rectangle’s top-left corner.
 * @param y The Y-coordinate of the rectangle’s top-left corner.
 * @param w The width of the rectangle in pixels.
 * @param h The height of the rectangle in pixels.
 * @param color The fill color in 32-bit RGB (or ARGB, depending on pixel format).
 *
 * @note This function is useful for drawing UI elements (e.g. buttons, panels)
 *       or debugging overlays in software-rendered engines.
 *
 * @warning This function assumes the pixel format is 32-bit per pixel and that
 *          `pPixels` points to a valid linear framebuffer.
 */
void DrawFilledRect(GameState* pState, int x, int y, int w, int h, uint32_t color)
{
    int maxX = pState->screenWidth;
    int maxY = pState->screenHeight;

    for (int py = y; py < y + h; ++py)
    {
        if (py < 0 || py >= maxY) continue;

        for (int px = x; px < x + w; ++px)
        {
            if (px < 0 || px >= maxX) continue;

            uint32_t* pixel = &((uint32_t*)pState->backbuffer.pPixels)[py * maxX + px];
            *pixel = color;
        }
    }
}

/**
 * @brief Fills a rectangular region with a scaled, repeating tile pattern.
 *
 * This function draws a repeating tile pattern into a destination pixel buffer
 * (`dstPixels`) over a rectangular area defined by `(fillX, fillY, fillW, fillH)`.
 * The tile is sourced from a 32-bit RGB(A) image (`tilePixels`), and can be scaled
 * using the `textureScale` parameter to increase or decrease the size of the tiles.
 *
 * Key behavior:
 * - Texture coordinates are scaled by `1 / textureScale`
 * - The tile pattern wraps (repeats) using modulo arithmetic
 * - Out-of-bounds pixels are safely skipped
 *
 * @param dstPixels Pointer to the destination pixel buffer (32-bit RGBA).
 * @param dstWidth Width of the destination buffer in pixels.
 * @param dstHeight Height of the destination buffer in pixels.
 * @param fillX X coordinate of the upper-left corner of the fill area.
 * @param fillY Y coordinate of the upper-left corner of the fill area.
 * @param fillW Width of the fill area in pixels.
 * @param fillH Height of the fill area in pixels.
 * @param tilePixels Pointer to the source tile pixel data (32-bit per pixel).
 * @param tileWidth Width of the tile image.
 * @param tileHeight Height of the tile image.
 * @param textureScale Scaling factor applied to the tile. Values > 1 make tiles larger,
 *                     values < 1 make them repeat more frequently. Must be > 0.
 *
 * @note This function is useful for background fills, UI textures, or patterned panels.
 *       It supports fractional texture scales and wraps both horizontally and vertically.
 *
 * @warning The `tilePixels` buffer must be at least `tileWidth * tileHeight * 4` bytes.
 *          If `textureScale <= 0`, it is automatically clamped to `1.0f`.
 */
void DrawTiledFill(
    uint32_t* dstPixels, int dstWidth, int dstHeight,
    int fillX, int fillY, int fillW, int fillH,
    const BYTE* tilePixels, int tileWidth, int tileHeight,
    float textureScale) // <--- New parameter
{
    if (textureScale <= 0.0f) textureScale = 1.0f; // Prevent divide-by-zero

    const uint32_t* tile32 = (const uint32_t*)tilePixels;

    for (int y = 0; y < fillH; ++y)
    {
        int dstY = fillY + y;
        if (dstY < 0 || dstY >= dstHeight) continue;

        // Scale Y
        int tileY = ((int)(y / textureScale)) % tileHeight;
        if (tileY < 0) tileY += tileHeight;

        for (int x = 0; x < fillW; ++x)
        {
            int dstX = fillX + x;
            if (dstX < 0 || dstX >= dstWidth) continue;

            // Scale X
            int tileX = ((int)(x / textureScale)) % tileWidth;
            if (tileX < 0) tileX += tileWidth;

            uint32_t pixel = tile32[tileY * tileWidth + tileX];
            dstPixels[dstY * dstWidth + dstX] = pixel;
        }
    }
}

/**
 * @brief Draws a simple UI button with centered text using software rendering.
 *
 * This function renders a rectangular button at position `(x, y)` with the specified
 * width and height, filled with a solid color (magenta). It then renders the given
 * wide-character text (`pszText`) centered both horizontally and vertically.
 *
 * The text is drawn using GDI functions (`SetTextColor`, `DrawText`) on the game's
 * software-rendered backbuffer (`pState->backbuffer.hdc`).
 *
 * @param pState Pointer to the current game state, which provides the backbuffer.
 * @param x The X-coordinate of the button's top-left corner.
 * @param y The Y-coordinate of the button's top-left corner.
 * @param w The width of the button in pixels.
 * @param h The height of the button in pixels.
 * @param pszText A null-terminated wide string to display as the button label.
 *
 * @note This is a minimal, non-interactive visual button. It does not handle
 *       input events or hover/press states. Used for static or debug UIs.
 *
 * @warning Assumes the GDI device context (`hdc`) is valid. If the window size
 *          changes, ensure the backbuffer and `hdc` are updated accordingly.
 *
 * @see DrawFilledRect
 */
void DrawButton(GameState* pState, int x, int y, int w, int h, PCWSTR pszText)
{
    DrawFilledRect(pState, x, y, w, h, 0xFFFF00FF); // Blue

    RECT rc = { 0 };
    rc.left = x;
    rc.top = y;
    rc.right = rc.left + w;
    rc.bottom = rc.top + h;

    SetTextColor(pState->backbuffer.hdc, RGB(255, 255, 255));
    SetBkMode(pState->backbuffer.hdc, TRANSPARENT);
    DrawText(pState->backbuffer.hdc, pszText, wcslen(pszText), &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

/**
 * @brief Draws a visually raised (3D-style) UI button with centered text.
 *
 * This function renders a raised button using a beveled box style:
 * - A solid background fill (light gray)
 * - A bright top-left edge (highlight)
 * - A dark bottom-right edge (shadow)
 *
 * The visual result gives the impression of a button protruding from the surface.
 * If a text `label` is provided, it is centered within the button using GDI text rendering.
 *
 * @param pState Pointer to the game state containing screen and backbuffer info.
 * @param x The X-coordinate of the button's top-left corner.
 * @param y The Y-coordinate of the button's top-left corner.
 * @param w The width of the button in pixels.
 * @param h The height of the button in pixels.
 * @param label Wide string to display as the button’s caption (optional).
 *
 * @note This is a simple, non-interactive visual element. It does not handle mouse input.
 *       Useful for rendering static UI panels, menus, or debug controls in software.
 *
 * @warning No bounds clipping is applied for text drawing. If the button is partially off-screen,
 *          text rendering may behave unexpectedly.
 *
 * @see DrawFilledRect, DrawButton
 */
void DrawRaisedButton(GameState* pState, int x, int y, int w, int h, PCWSTR label)
{
    const uint32_t COLOR_BG = 0xFFC0C0C0;  // Light gray
    const uint32_t COLOR_LIGHT = 0xFFFFFFFF;  // White (highlight)
    const uint32_t COLOR_SHADOW = 0xFF808080;  // Dark gray (shadow)

    // 1. Fill background
    for (int py = y; py < y + h; ++py)
    {
        if (py < 0 || py >= pState->screenHeight) continue;
        for (int px = x; px < x + w; ++px)
        {
            if (px < 0 || px >= pState->screenWidth) continue;
            ((uint32_t*)pState->backbuffer.pPixels)[py * pState->screenWidth + px] = COLOR_BG;
        }
    }

    // 2. Top and left border (highlight)
    for (int i = 0; i < w; ++i)
        ((uint32_t*)pState->backbuffer.pPixels)[y * pState->screenWidth + (x + i)] = COLOR_LIGHT;
    for (int i = 0; i < h; ++i)
        ((uint32_t*)pState->backbuffer.pPixels)[(y + i) * pState->screenWidth + x] = COLOR_LIGHT;

    // 3. Bottom and right border (shadow)
    for (int i = 0; i < w; ++i)
        ((uint32_t*)pState->backbuffer.pPixels)[(y + h - 1) * pState->screenWidth + (x + i)] = COLOR_SHADOW;
    for (int i = 0; i < h; ++i)
        ((uint32_t*)pState->backbuffer.pPixels)[(y + i) * pState->screenWidth + (x + w - 1)] = COLOR_SHADOW;

    // 4. Draw text (centered)
    if (label)
    {
        COLORREF prevTextColor = SetTextColor(pState->backbuffer.hdc, RGB(0, 0, 0));
        int prevTextMode = SetBkMode(pState->backbuffer.hdc, TRANSPARENT);
        RECT rc = { x, y, x + w, y + h };
        DrawText(pState->backbuffer.hdc, label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SetTextColor(pState->backbuffer.hdc, prevTextColor);
        SetBkMode(pState->backbuffer.hdc, prevTextMode);
    }
}

/**
 * @brief Performs a full frame render of the current game state, including world, GUI, and debug overlays.
 *
 * This function is the main rendering routine, responsible for drawing the entire frame based on the
 * active game mode (`GAME_MODE_PLAYING` or `GAME_MODE_MAIN_MENU`). It handles:
 *
 * - Frame timing (using high-resolution timers)
 * - Physics and world simulation updates (in playing mode)
 * - View and projection matrix computation
 * - Chunk rendering with backface and frustum culling
 * - Wireframe outlines for selected blocks
 * - HUD block preview rendering
 * - Debug overlays (camera info, poly count)
 * - GUI drawing (if enabled)
 * - Stretch-blit of the software-rendered image to the actual window
 *
 * In main menu mode, it also renders a tiled background and draws static UI buttons.
 *
 * @param pState Pointer to the current `GameState` containing simulation, rendering, and UI state.
 *
 * @note This function uses a software rendering pipeline, including its own backbuffer, z-buffer,
 *       and custom projection/view matrix setup. It supports multiple camera modes (free, HUD preview)
 *       and handles basic interaction feedback such as block targeting.
 *
 * @warning This function assumes the backbuffer, z-buffer, and world state are fully initialized.
 *          It does not perform NULL checks on `pState->textures`, `pState->backbuffer`, or camera data.
 *
 * @see UpdatePhysics, RenderVisibleChunks, DrawCube, DrawGUI, DrawRaisedButton, DrawTiledFill
 */
WINCRAFT_API void GameState_Draw(GameState* pState)
{
    pState->polyCount = 0;

    // --- Add this timing block ---
    static LARGE_INTEGER lastTime = { 0 };
    LARGE_INTEGER currentTime, freq;
    QueryPerformanceCounter(&currentTime);
    QueryPerformanceFrequency(&freq);

    float deltaTime = 0.016f; // fallback for first frame
    if (lastTime.QuadPart != 0) {
        deltaTime = (float)(currentTime.QuadPart - lastTime.QuadPart) / (float)freq.QuadPart;
        if (deltaTime > 0.05f) deltaTime = 0.05f; // clamp to prevent huge jumps
    }
    lastTime = currentTime;


    // RENDER
    ClearBackbufferWithWhite(pState);
    ClearZBuffer(pState);


    if (pState->gameMode == GAME_MODE_PLAYING)
    {
        // --- Call physics upStatee here ---
        UpdatePhysics(pState, deltaTime);
        UpdateRenderChunks(pState);

        // --- UpStatee sun direction ---
        static float totalTime = 0.0f;
        totalTime += deltaTime;
        UpdateSunDirection(pState, totalTime, 0.1f); // Adjust cycle speed (radians/sec)

        // Compute full direction vectors
        pState->forward = Quaternion_RotateVector(pState->orientation, (Vector3) { 0, 0, -1 });
        pState->right = Quaternion_RotateVector(pState->orientation, (Vector3) { -1, 0, 0 });

        // Movement on horizontal plane
        pState->flatForward = Normalize((Vector3) {
            pState->forward.x, 0.0f, pState->forward.z
        });
        pState->flatRight = Normalize((Vector3) {
            pState->right.x, 0.0f, pState->right.z
        });

        // View matrix = inverse of camera transform
        Matrix4x4 rotInv = RotationMatrixFromQuaternionInverse(pState->orientation);
        Vector3 headPos = pState->cameraPos;
        headPos.y += 1.0f; // head offset
        Matrix4x4 trans = TranslationMatrix(-headPos.x, -headPos.y, -headPos.z);
        Matrix4x4 view = MatrixMultiply(rotInv, trans);

        RenderVisibleChunks(pState, view);

        {
            Vector3 hitBlock, normal;
            Block* block = NULL;
            if (RaycastBlock(&pState->world, headPos, pState->forward, 10.0f, &hitBlock, &normal, &block)) {

                float x = hitBlock.x;
                float y = hitBlock.y;
                float z = hitBlock.z;

                int visibleFaces = 0;
                if (!World_GetBlockAt(&pState->world, x + 1, y, z) || World_GetBlockAt(&pState->world, x + 1, y, z)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 0); // +X
                if (!World_GetBlockAt(&pState->world, x - 1, y, z) || World_GetBlockAt(&pState->world, x - 1, y, z)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 1); // -X
                if (!World_GetBlockAt(&pState->world, x, y + 1, z) || World_GetBlockAt(&pState->world, x, y + 1, z)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 2); // +Y
                if (!World_GetBlockAt(&pState->world, x, y - 1, z) || World_GetBlockAt(&pState->world, x, y - 1, z)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 3); // -Y
                if (!World_GetBlockAt(&pState->world, x, y, z + 1) || World_GetBlockAt(&pState->world, x, y, z + 1)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 4); // +Z
                if (!World_GetBlockAt(&pState->world, x, y, z - 1) || World_GetBlockAt(&pState->world, x, y, z - 1)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 5); // -Z

                if (visibleFaces != 0)
                {
                    // Build model matrix (scale slightly larger to avoid Z-fighting)
                    Matrix4x4 S = ScalingMatrix(0.51f, 0.51f, 0.51f);
                    Matrix4x4 T = TranslationMatrix((float)x + 0.5f, (float)y + 0.5f, (float)z + 0.5f);
                    Matrix4x4 model = MatrixMultiply(T, S);

                    // Draw wireframe outline (you must implement this)
                    DrawCubeWireframe(pState, model, view, pState->projection, 0x000000, visibleFaces); // white outline
                }

            }
        }

        if (pState->placeBlockId != BLOCK_AIR) {
            float isoYaw = (float)M_PI / 4.0f;                  // 45°
            float isoPitch = atanf(1.0f / sqrtf(2.0f));        // ≈35.264°
            float radius = 3.0f;                             // Distance from center

            Vector3 isoCamPos = {
                cosf(isoYaw) * cosf(isoPitch) * radius,
                sinf(isoPitch) * radius,
                sinf(isoYaw) * cosf(isoPitch) * radius
            };

            Vector3 center = { 0.0f, 0.0f, 0.0f };
            Matrix4x4 view = MatrixMultiply(
                RotationMatrixFromQuaternionInverse(pState->orientation),
                TranslationMatrix(-pState->cameraPos.x, -pState->cameraPos.y, -pState->cameraPos.z)
            );


            // === 2. Use narrow FOV for isometric-like appearance ===
            float fov = 20.0f * ((float)M_PI / 180.0f); // 20 degree vertical FOV
            float aspect = pState->renderWidth / (float)pState->renderHeight;                     // Square viewport
            float nearZ = 0.1f;
            float farZ = 100.0f;
            Matrix4x4 projection = PerspectiveMatrix(fov, aspect, nearZ, farZ);

            // === 3. Translate to fixed screen-space corner (bottom right) ===
            float screenSize = 80.0f; // HUD block size in pixels

            // Center in screen corner
            float screenX = pState->renderWidth - screenSize - 10.0f;
            float screenY = pState->renderHeight - screenSize - 10.0f;

            Matrix4x4 translate = TranslationMatrix(0.2f, 0.0f, 0);
            Matrix4x4 scale = ScalingMatrix(0.01f, 0.01f, 0.01f);
            Matrix4x4 hudModel = MatrixMultiply(translate, scale);


            ClearZBuffer(pState);
            Block placeBlock = { 0 };
            placeBlock.blockId = pState->placeBlockId;

            // === 4. Draw the selected block in HUD ===
            DrawCube(
                pState,
                hudModel,
                view,
                projection,
                &placeBlock,
                0x000FFFFF, // show 3–5 faces: tweak if needed
                (Vector3) {
                0
            }
            );
        }

        StretchBlt(pState->backbuffer.hdc, 0, 0, pState->screenWidth, pState->screenHeight, pState->pixbufWorld.hdc, 0, 0, pState->renderWidth, pState->renderHeight, SRCCOPY);

        if (pState->showDebugScreen)
        {
            float x = pState->cameraPos.x;
            float y = pState->cameraPos.y;
            float z = pState->cameraPos.z;
            float yaw = pState->yaw;
            float pitch = pState->pitch;

            const wchar_t* format = L"x: %.2f, y: %.2f, z: %.2f\r\nyaw: %.2f, pitch: %.2f\r\nfov: %.2f\r\ntriangles: %u";
            int len = _scwprintf(format, x, y, z, yaw, pitch, pState->fov, pState->polyCount);
            if (len <= 0) return; // Handle formatting error

            wchar_t* buffer = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));

            swprintf_s(buffer, len + 1, format, x, y, z, yaw, pitch, pState->fov, pState->polyCount);

            RECT rcClient = { 0 };
            rcClient.right = pState->screenWidth;
            rcClient.bottom = pState->screenHeight;
            DrawText(pState->backbuffer.hdc, buffer, len, &rcClient, 0); // len is char count, not bytes



            // 6. Free the buffer
            free(buffer);
        }

        RECT rcRender = { 0 };
        rcRender.right = pState->screenWidth;
        rcRender.bottom = pState->screenHeight;
        DrawCrosshair(pState->backbuffer.hdc, &rcRender);
    }
    else if (pState->gameMode == GAME_MODE_MAIN_MENU)
    {
        
        for (size_t y = 0; y < pState->screenHeight; ++y)
        {
            for (size_t x = 0; x < pState->screenWidth; ++x)
            {
                uint32_t* pixel = &((uint32_t*)pState->backbuffer.pPixels)[y * pState->screenWidth + x];
                *pixel = 0xFFFFFFFF;
            }
        }

        RECT rc = { 0 };
        rc.right = pState->screenWidth;
        rc.bottom = pState->screenHeight;

        DrawTiledFill(pState->backbuffer.pPixels, pState->screenWidth, pState->screenHeight, 0, 0, pState->screenWidth, pState->screenHeight, pState->textures[BLOCK_DIRT], 16, 16, 4.0f);

        static const WCHAR* labels[4] = {
            L"Singleplayer",
            L"Multiplayer",
            L"Settings",
            L"Quit"
        };

        int rectW = 200;
        int rectH = 30;
        int spacing = 20;

        // Total height of all buttons and spacing
        int totalHeight = 4 * rectH + 3 * spacing;
        int startY = (pState->screenHeight - totalHeight) / 2;

        for (int i = 0; i < 4; ++i)
        {
            int x = (pState->screenWidth - rectW) / 2;
            int y = startY + i * (rectH + spacing);
            DrawRaisedButton(pState, x, y, rectW, rectH, labels[i]);

            // Optionally store button rects for click detection:
            // pState->menuButtons[i] = (RECT){ x, y, x + rectW, y + rectH };
        }
    }


    if (pState->fDrawGui)
    {
        DrawGUI(pState);
    }
}

/**
 * @brief Records a key press event in the game state.
 *
 * This function sets the key state corresponding to the given virtual key code (`vkCode`)
 * to `true`, indicating that the key is currently being held down.
 *
 * It is typically called in response to a `WM_KEYDOWN` or similar input event from the OS.
 * The `keyDown` array allows other parts of the engine (e.g., movement, camera, menus)
 * to query the state of individual keys each frame.
 *
 * @param pState Pointer to the game state that stores key input information.
 * @param vkCode The virtual key code of the pressed key (e.g., 'W', VK_LEFT).
 *
 * @note This function does not debounce or handle repeat behavior—it simply sets a flag.
 *       It is expected to be paired with `GameState_KeyUp()` for full input handling.
 *
 * @see GameState_KeyUp
 */
WINCRAFT_API void GameState_KeyDown(GameState* pState, unsigned char vkCode)
{
    pState->keyDown[vkCode] = true;
}

/**
 * @brief Records a key release event in the game state.
 *
 * This function sets the key state corresponding to the given virtual key code (`vkCode`)
 * to `false`, indicating that the key is no longer being held down.
 *
 * It is typically called in response to a `WM_KEYUP` or similar input event from the OS.
 * This complements `GameState_KeyDown()` and allows the engine to track which keys are
 * currently pressed or released at any point during the frame.
 *
 * @param pState Pointer to the game state that stores key input information.
 * @param vkCode The virtual key code of the released key.
 *
 * @see GameState_KeyDown
 */
WINCRAFT_API void GameState_KeyUp(GameState* pState, unsigned char vkCode)
{
    pState->keyDown[vkCode] = false;
}

/**
 * @brief Handles one-time key press actions for toggling game state and rendering features.
 *
 * This function processes keyboard input events that trigger single-action toggles or updates
 * in the game state. Unlike continuous key handling (e.g. movement), this function is intended
 * to be called only once per key press (i.e., on the key-down event, not held down).
 *
 * Supported actions:
 * - `VK_ESCAPE`: Releases mouse capture and shows the system cursor.
 * - `'Z' / 'X'`: Zooms camera in or out by adjusting the field of view (FOV).
 * - `'Q'`: Resets the camera position to a default elevated view.
 * - `'V'`: Toggles wireframe rendering mode.
 * - `'F'`: Toggles flying mode (no gravity).
 * - `'C'`: Toggles greedy meshing for optimized chunk rendering.
 * - `'R'`: Regenerates the current chunk (e.g. procedural terrain).
 * - `'G'`: Toggles advanced face culling logic.
 * - `'E'`: Toggles GUI visibility.
 * - `VK_F3`: Toggles the debug information overlay.
 *
 * @param pState Pointer to the game state instance.
 * @param vkCode The virtual key code that was pressed.
 *
 * @note This function allows feature toggling and debugging via keyboard during runtime.
 *       It complements `GameState_KeyDown/Up` for one-shot effects and feature flags.
 *
 * @warning Keys like `'Z'` and `'X'` adjust the FOV without clamping. It's recommended
 *          to add bounds checking if FOV extremes cause visual issues.
 *
 * @see GameState_KeyDown, GameState_KeyUp, PerspectiveMatrix, RegenerateCurrentChunk
 */
WINCRAFT_API void GameState_SingleKeyPress(GameState* pState, unsigned char vkCode)
{
    float moveSpeed = 2.0f;

    if (vkCode == VK_ESCAPE && pState->bMouseCaptured) {
        if (pState->platformCbk->SetCursorCapture)
        {
            pState->platformCbk->SetCursorCapture(pState, false);
        }

        if (pState->platformCbk->SetCursorVisible)
        {
            pState->platformCbk->SetCursorVisible(pState, true);
        }

        pState->bMouseCaptured = FALSE;
    }

    switch (vkCode) {
    case 'Z':
    {
        pState->fov -= 1.f;
        float fovRadians = pState->fov * ((float)M_PI / 180.0f);
        float aspect = (float)pState->renderWidth / (float)pState->renderHeight;
        float nearPlane = 0.1f;
        float farPlane = 100.0f;

        pState->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);
    }
    break;
    case 'X':
    {
        pState->fov += 1.f;
        float fovRadians = pState->fov * ((float)M_PI / 180.0f);
        float aspect = (float)pState->renderWidth / (float)pState->renderHeight;
        float nearPlane = 0.1f;
        float farPlane = 100.0f;

        pState->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);
    }
    break;
    case 'Q':
        pState->cameraPos = (Vector3){ 16.0f, 100.0f, 16.0f };
        break;
    case 'V':
        pState->enableWireframe = !pState->enableWireframe;
        break;
    case 'F':
        pState->flying = !pState->flying;
        break;
    case 'C':
        pState->greedyMeshRender = !pState->greedyMeshRender;
        break;
    case 'R':
        RegenerateCurrentChunk(pState);
        break;
    case 'G':
        pState->advancedFaceCulling = !pState->advancedFaceCulling;
        break;
    case 'E':
        pState->fDrawGui = !pState->fDrawGui;
        break;

    case VK_F3:
        pState->showDebugScreen = !pState->showDebugScreen;
        break;
    }
}

/**
 * @brief Performs cleanup and saves game state before exiting.
 *
 * This function is called during game shutdown or when unloading the engine.
 * It performs the following operations:
 * - Saves persistent settings to disk (e.g. camera mode, FOV, flags)
 * - Saves the current world state (e.g. chunks, player block edits)
 * - Frees the software rendering backbuffer and associated resources
 *
 * @param pState Pointer to the game state structure to finalize and clean up.
 *
 * @note This function does not free the `GameState` structure itself; only its
 *       owned resources. The caller is responsible for deallocating `pState`.
 *
 * @warning Ensure that `GameState_End` is called before freeing `pState`, or
 *          resource leaks and data loss may occur.
 *
 * @see SaveSettings, SaveWorld, CleanupBackbuffer
 */
WINCRAFT_API void GameState_End(GameState* pState)
{
    SaveSettings(pState);
    SaveWorld(&pState->world);
    CleanupBackbuffer(pState);
}

/**
 * @brief Returns the GDI device context (HDC) for the game's software-rendered backbuffer.
 *
 * This function allows external systems (e.g. UI overlays, debug tools) to access the
 * current `HDC` used by the software renderer. The `HDC` is typically attached to an
 * in-memory bitmap and used for drawing text, shapes, or other GDI-based primitives.
 *
 * @param pState Pointer to the current game state.
 * @return The Windows device context (`HDC`) for the backbuffer.
 *
 * @note This is useful for integrating GDI text rendering or overlays directly into
 *       the software-rendered frame. Do not use outside the rendering thread.
 *
 * @warning The returned `HDC` is owned by the game engine. Do not delete or modify it.
 *
 * @see CreateCompatibleDC, SelectObject, GameState_Draw
 */
WINCRAFT_API HDC GameState_GetBackbuffer(GameState* pState)
{
    return pState->backbuffer.hdc;
}

/**
 * @brief Processes a raw input event and updates game state accordingly.
 *
 * This function handles all input events delivered to the game loop, including:
 * - Mouse movement for camera look control
 * - Mouse wheel scrolling to cycle block types
 * - Keyboard key down/up for action flags
 * - Mouse button press/release events for interaction
 *
 * It routes the input through the appropriate game state mechanisms and invokes
 * platform callbacks for mouse recentering if mouse capture is active.
 *
 * Input event types handled:
 * - `INPUT_MOUSE_MOVE`: adjusts yaw and pitch based on relative mouse delta
 * - `INPUT_MOUSE_WHEEL`: switches the currently selected block ID
 * - `INPUT_KEY_DOWN`: sets key state and invokes single key press toggles
 * - `INPUT_KEY_UP`: clears key state
 * - `INPUT_MOUSE_BUTTON_DOWN` and `UP`: delegates to `mouseProc` callback
 *
 * @param pState Pointer to the current game state.
 * @param event Pointer to the input event to handle.
 *
 * @note This function is the core of the game’s platform-agnostic input system.
 *       It expects `event->type` to be properly set and assumes valid event fields.
 *
 * @warning For `INPUT_MOUSE_MOVE`, `bMouseCaptured` must be true for camera control,
 *          or the function will ignore the event. Make sure `RecenterMouse` is set
 *          for correct recentralization on each frame.
 *
 * @see GameState_SingleKeyPress, RecenterMouse, InputEvent
 */
WINCRAFT_API void Game_PushInputEvent(GameState* pState, const InputEvent* event)
{
    switch (event->type) {
    case INPUT_MOUSE_MOVE:
        if (pState->bMouseCaptured)
        {
            if (pState->skipNextMouseDelta) {
                pState->skipNextMouseDelta = FALSE;
                return;
            }

            RECT rcClient = { 0 };
            rcClient.right = pState->screenWidth;
            rcClient.bottom = pState->screenHeight;
            POINT clientCenter = {
                RECTWIDTH(rcClient) / 2,
                RECTHEIGHT(rcClient) / 2
            };

            int dx = event->mousePos.x - clientCenter.x;
            int dy = event->mousePos.y - clientCenter.y;

            float sensitivity = 0.0025f;
            float yawDelta = -dx * sensitivity;    // POSITIVE = yaw right
            float pitchDelta = -dy * sensitivity;  // POSITIVE = look up

            // Step 1: Yaw around world Y axis
            Quaternion qYaw = Quaternion_FromAxisAngle((Vector3) { 0, 1, 0 }, yawDelta);
            Quaternion afterYaw = Quaternion_Mul(qYaw, pState->orientation);

            // Step 2: Pitch around camera's local right axis (after yaw)
            Vector3 right = Quaternion_RotateVector(afterYaw, (Vector3) { 1, 0, 0 });
            Quaternion qPitch = Quaternion_FromAxisAngle(right, pitchDelta);

            // Step 3: Build candidate orientation and compute forward
            Quaternion candidate = Quaternion_Mul(qPitch, afterYaw);
            candidate = Quaternion_Normalize(candidate);

            // Step 4: Clamp pitch based on rotated forward direction
            Vector3 forward = Quaternion_RotateVector(candidate, (Vector3) { 0, 0, -1 });  // -Z is forward
            float fy = clamp(forward.y, -1.0f, 1.0f);
            float pitchAngle = asinf(fy); // Extract actual pitch in radians

            const float maxPitch = (float)(M_PI / 2.0f);  // 90°
            if (fabsf(pitchAngle) <= maxPitch) {
                pState->orientation = candidate;
            }

            // Recenter cursor
            if (pState->platformCbk->RecenterMouse) {
                pState->platformCbk->RecenterMouse(pState->platformUserData,
                    clientCenter.x, clientCenter.y);
            }

            pState->lastMousePos = clientCenter;
        }
        break;

    case INPUT_MOUSE_WHEEL:
        if (event->mouseWheel.delta > 0)
        {
            // Scroll up = next block
            pState->placeBlockId = (pState->placeBlockId + 1) % BLOCK_COUNT;
        }
        else if (event->mouseWheel.delta < 0)
        {
            // Scroll down = previous block
            pState->placeBlockId = (pState->placeBlockId - 1 + BLOCK_COUNT) % BLOCK_COUNT;
        }
        break;

    case INPUT_KEY_DOWN:
        pState->keyDown[event->keyEvent.key] = true;
        GameState_SingleKeyPress(pState, event->keyEvent.key);
        break;

    case INPUT_KEY_UP:
        pState->keyDown[event->keyEvent.key] = false;
        break;

    case INPUT_MOUSE_BUTTON_DOWN:
        pState->mouseProc(pState, event, NULL);
        break;

    case INPUT_MOUSE_BUTTON_UP:
        pState->mouseProc(pState, event, NULL);
        break;
    }
}

/**
 * @brief Handles mouse button interactions in the game world, including block selection, placement, and removal.
 *
 * This function processes mouse button events (`INPUT_MOUSE_BUTTON_DOWN`) and performs actions depending
 * on which button is pressed:
 *
 * - **Left Mouse Button**:
 *   - If the mouse is already captured, perform a raycast from the camera to remove the targeted block (`BLOCK_AIR`).
 *   - If not captured, it enables mouse capture (hides the cursor, centers it, prevents next delta spike).
 *
 * - **Right Mouse Button**:
 *   - If the mouse is captured, performs a raycast and attempts to place a block adjacent to the hit surface,
 *     using the block type in `pState->placeBlockId`.
 *
 * - **Middle Mouse Button**:
 *   - Performs a raycast and "picks" the block under the cursor, setting it as the new `placeBlockId`.
 *
 * @param pState Pointer to the current game state.
 * @param evt Pointer to the input event describing the mouse action.
 * @param userdata Optional user-defined data (unused).
 * @return `TRUE` if the input was handled, `FALSE` otherwise.
 *
 * @note This function is part of the input event system. It integrates with a platform abstraction layer
 *       via callbacks like `SetCursorCapture`, `RecenterMouse`, and `SetCursorVisible`.
 *
 * @warning The function assumes `RaycastBlock` is reliable and that chunk/block memory is valid.
 *          It does not auto-create missing chunks (see TODO comment).
 *
 * @see RaycastBlock, MarkChunkDirtyAtWorldPos, SetCursorCapture, World_GetBlockAt
 */
BOOL Game_MouseProc(GameState* pState, InputEvent* evt, void* userdata)
{
    if (!pState) return FALSE;
    // if (!pState->hWnd || !IsWindow(pState->hWnd)) return FALSE;

    HWND hwnd = NULL; // pState->hWnd;

    switch (evt->type)
    {
    case INPUT_MOUSE_BUTTON_DOWN:
        switch (evt->keyEvent.key)
        {

        case MOUSE_BUTTON_LEFT:
        {
            if (pState->bMouseCaptured)
            {
                Vector3 hitBlock, normal;
                Block* block = NULL;

                Vector3 headPos = pState->cameraPos;
                headPos.y += 1.0f;
                if (RaycastBlock(&pState->world, headPos, pState->forward, 10.0f, &hitBlock, &normal, &block)) {
                    printf("Hit block at (%.1f, %.1f, %.1f)\n", hitBlock.x, hitBlock.y, hitBlock.z);

                    // Example: highlight it or remove it
                    block->blockId = BLOCK_AIR;
                    MarkChunkDirtyAtWorldPos(&pState->world, hitBlock.x, hitBlock.y, hitBlock.z);
                }
            }
            else {
                if (pState->platformCbk->SetCursorCapture)
                {
                    pState->platformCbk->SetCursorCapture(pState->platformUserData, true);
                }
                

                RECT rcClient = { 0 };
                rcClient.right = pState->screenWidth;
                rcClient.bottom = pState->screenHeight;

                POINT center = { RECTWIDTH(rcClient) / 2, RECTHEIGHT(rcClient) / 2 };
                
                if (pState->platformCbk->RecenterMouse)
                {
                    pState->platformCbk->RecenterMouse(pState->platformUserData, center.x, center.y);
                }

                pState->lastMousePos = center;


                pState->skipNextMouseDelta = TRUE;  // 🚨 prevent spike after regrab

                if (pState->platformCbk->SetCursorVisible)
                {
                    pState->platformCbk->SetCursorVisible(pState->platformUserData, false);
                }

                pState->bMouseCaptured = TRUE;
            }
        }
            break;

        case MOUSE_BUTTON_RIGHT:
        {
            if (!pState->bMouseCaptured)
                break;

            Vector3 hitBlock, normal;
            Block* hit = NULL;

            Vector3 headPos = pState->cameraPos;
            headPos.y += 1.0f;
            if (RaycastBlock(&pState->world, headPos, pState->forward, 10.0f, &hitBlock, &normal, &hit)) {

                // Calculate new block position on the face hit
                int nx = (int)(hitBlock.x + normal.x);
                int ny = (int)(hitBlock.y + normal.y);
                int nz = (int)(hitBlock.z + normal.z);

                // Y bounds check (chunks are flat and fixed-height)
                if (ny >= 0 && ny < CHUNK_HEIGHT) {
                    // Get block (or NULL if chunk doesn't exist)
                    Block* target = World_GetBlockAt(&pState->world, nx, ny, nz);

                    // Optionally: auto-create chunk if missing
                    if (!target) {
                        // You could add something like:
                        // Chunk* newChunk = World_FindOrCreateChunk(&pState->world, chunkX, chunkZ);
                        // Then get the block again
                        // target = Chunk_GetBlock(newChunk, localX, ny, localZ);
                    }

                    if (target && target->blockId == BLOCK_AIR) {


                        target->blockId = pState->placeBlockId;
                        MarkChunkDirtyAtWorldPos(&pState->world, nx, ny, nz);

                        // Mark chunk dirty if you use meshing/caching
                        // targetChunk->dirty = TRUE;

                        InvalidateRect(hwnd, NULL, FALSE);
                    }
                }
            }
        }
            break;

        case MOUSE_BUTTON_MIDDLE:
        {
            Vector3 hitBlock, normal;
            Block* block = NULL;
            Vector3 headPos = pState->cameraPos;
            headPos.y += 1.0f;
            if (RaycastBlock(&pState->world, headPos, pState->forward, 10.0f, &hitBlock, &normal, &block))
            {
                if (block && block->blockId != BLOCK_AIR)
                {
                    pState->placeBlockId = block->blockId;
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
        }
            break;

        }
        break;
    }
}

/**
 * @brief Stub input handler for GUI mouse events.
 *
 * This function is a placeholder for GUI-related mouse event handling. It currently
 * does nothing and simply returns `TRUE` to indicate the event has been consumed.
 *
 * It is intended to be installed as a mouse input callback when the in-game GUI
 * (e.g., menus, inventory, buttons) is active. Actual logic for interaction should
 * be added in the future based on the current GUI state and layout.
 *
 * @param pState Pointer to the game state.
 * @param message The Windows message code (e.g. `WM_LBUTTONDOWN`, `WM_MOUSEMOVE`).
 * @param wParam Additional message-specific information.
 * @param lParam Additional message-specific information.
 * @param userdata Optional user-defined pointer (currently unused).
 * @return Always returns `TRUE` to signal that the event has been handled.
 *
 * @note Replace or extend this stub with real GUI element hit testing and response logic.
 *
 * @see Game_MouseProc, Game_PushInputEvent
 */
BOOL GUI_MouseProc(GameState* pState, UINT message, WPARAM wParam, LPARAM lParam, void* userdata)
{
    return TRUE;
}
/********************************** SETTINGS **********************************/
#if 1

/**
 * @brief Saves the current camera and rendering settings to a binary file.
 *
 * This function captures the player's current camera position, orientation, and field of view (FOV)
 * from the game state and writes them to a binary file (`settings.dat`) on disk.
 * These settings can later be restored on startup to resume the player's view configuration.
 *
 * Values saved:
 * - `cameraPos`: Player/camera position in world space
 * - `yaw`: Horizontal rotation angle (in radians or degrees)
 * - `pitch`: Vertical rotation angle
 * - `fov`: Field of view for the perspective projection
 *
 * @param pState Pointer to the current game state containing camera configuration.
 *
 * @note This function creates or overwrites `settings.dat` in the working directory.
 *       It uses a simple binary serialization via `fwrite`, and assumes the layout of
 *       the `Settings` struct matches the file format.
 *
 * @warning If the file cannot be opened (e.g. due to permission issues), the function
 *          fails silently without saving. Consider logging errors in future versions.
 *
 * @see LoadSettings, GameState_End
 */
void SaveSettings(GameState* pState)
{
    Settings settings = { 0 };

    settings.cameraPos = pState->cameraPos;
    settings.yaw = pState->yaw;
    settings.pitch = pState->pitch;
    settings.fov = pState->fov;

    FILE* fp = fopen("settings.dat", "wb");
    if (fp == NULL)
    {
        return;
    }

    fwrite(&settings, sizeof(Settings), 1, fp);

    fclose(fp);
}

/**
 * @brief Loads camera and rendering settings from a previously saved binary file.
 *
 * This function reads camera configuration values (position, rotation, FOV) from
 * `settings.dat` and applies them to the current game state. The file is expected
 * to have been written by a prior call to `SaveSettings`.
 *
 * Values loaded:
 * - `cameraPos`: Restores camera position in world space
 * - `yaw`: Restores horizontal view angle
 * - `pitch`: Restores vertical view angle
 * - `fov`: Restores field of view
 *
 * @param pState Pointer to the game state that will receive the loaded settings.
 *
 * @note If the `settings.dat` file does not exist or fails to open, the function
 *       silently returns without modifying any state. This allows safe startup
 *       with default values when no settings file is present.
 *
 * @warning No versioning or format validation is performed. If the `Settings` struct
 *          changes, old files may cause undefined behavior.
 *
 * @see SaveSettings, GameState_Init
 */
void LoadSettings(GameState* pState)
{
    Settings settings = { 0 };

    FILE* fp = fopen("settings.dat", "rb");
    if (fp == NULL)
    {
        return;
    }

    fread(&settings, sizeof(Settings), 1, fp);

    pState->cameraPos = settings.cameraPos;
    pState->yaw = settings.yaw;
    pState->pitch = settings.pitch;
    pState->fov = settings.fov;

    fclose(fp);
}

/**
 * @brief Loads world chunk data from a saved file (`world.dat`) into the given world.
 *
 * This function loads serialized voxel chunk data from disk and populates the given
 * `World` structure’s chunk hash map. If chunks already exist, they are freed and the
 * map is reinitialized.
 *
 * The data layout in `world.dat` is expected to be:
 * - `size_t count`: number of chunks
 * - For each chunk:
 *   - `int worldX, worldY, worldZ`: chunk coordinates
 *   - `Block[] blocks`: voxel block data (fixed-size array)
 *
 * The function then inserts each chunk into the `world->chunks` hash map using
 * `HashChunkCoord(worldX, worldZ)` as the key.
 *
 * @param world Pointer to the `World` structure to populate with loaded data.
 * @return `TRUE` if loading succeeded, or `FALSE` if the file could not be opened.
 *
 * @note This function is used to restore persistent terrain or voxel state between sessions.
 *       It is typically called during game initialization or loading screens.
 *
 * @warning This implementation assumes the file is valid and does not perform bounds checking
 *          or format validation. Corrupted or mismatched files may result in undefined behavior.
 *
 * @see SaveWorld, Chunk, HashChunkCoord, kh_put, kh_destroy
 */
BOOL LoadWorld(World* world)
{
    FILE* fp = fopen("world.dat", "rb");
    if (!fp) return FALSE;

    // Free existing hash map
    if (world->chunks) {
        for (khiter_t k = kh_begin(world->chunks); k != kh_end(world->chunks); ++k) {
            if (kh_exist(world->chunks, k)) {
                Chunk* chunk = kh_value(world->chunks, k);
                free(chunk);
            }
        }
        kh_destroy(chunks_u64, world->chunks);
    }

    world->chunks = kh_init(chunks_u64);

    // Read number of chunks
    size_t count = 0;
    fread(&count, sizeof(size_t), 1, fp);

    // Load each chunk into the hash map
    for (size_t i = 0; i < count; ++i) {
        Chunk* chunk = (Chunk*)calloc(1, sizeof(Chunk));
        fread(&chunk->worldX, sizeof(int), 1, fp);
        fread(&chunk->worldY, sizeof(int), 1, fp);
        fread(&chunk->worldZ, sizeof(int), 1, fp);
        fread(chunk->blocks, sizeof(Block), CHUNK_SIZE * CHUNK_SIZE * CHUNK_HEIGHT, fp);

        uint64_t key = HashChunkCoord(chunk->worldX, chunk->worldZ);
        int ret;
        khiter_t k = kh_put(chunks_u64, world->chunks, key, &ret);
        kh_value(world->chunks, k) = chunk;
    }

    fclose(fp);

    return TRUE;
}

/**
 * @brief Saves all voxel chunks in the world to a binary file (`world.dat`).
 *
 * This function serializes the contents of the `World` structure’s chunk hash map
 * and writes them to disk in a compact binary format. Each chunk's position and
 * block data are saved so the world can be reloaded later via `LoadWorld()`.
 *
 * File format:
 * - `size_t count`: number of saved chunks
 * - For each chunk:
 *   - `int worldX, worldY, worldZ`: chunk coordinates
 *   - `Block blocks[CHUNK_SIZE * CHUNK_SIZE * CHUNK_HEIGHT]`: block data
 *
 * @param world Pointer to the `World` structure containing chunk data to save.
 *
 * @note This function only saves chunks that exist in the hash map. Empty slots
 *       or unused chunk entries are skipped.
 *
 * @warning If the file cannot be opened, the function fails silently and no data
 *          is written. It does not log errors or attempt fallback behavior.
 *
 * @see LoadWorld, Chunk, HashChunkCoord
 */
void SaveWorld(World* world)
{
    if (!world || !world->chunks) return;

    FILE* fp = fopen("world.dat", "wb");
    if (!fp) return;

    // Count valid entries
    size_t count = 0;
    for (khiter_t k = kh_begin(world->chunks); k != kh_end(world->chunks); ++k) {
        if (kh_exist(world->chunks, k)) count++;
    }

    fwrite(&count, sizeof(size_t), 1, fp);

    // Write each chunk
    for (khiter_t k = kh_begin(world->chunks); k != kh_end(world->chunks); ++k) {
        if (!kh_exist(world->chunks, k)) continue;

        Chunk* chunk = kh_value(world->chunks, k);
        fwrite(&chunk->worldX, sizeof(int), 1, fp);
        fwrite(&chunk->worldY, sizeof(int), 1, fp);
        fwrite(&chunk->worldZ, sizeof(int), 1, fp);
        fwrite(chunk->blocks, sizeof(Block), CHUNK_SIZE * CHUNK_SIZE * CHUNK_HEIGHT, fp);
    }

    fclose(fp);
}

/**
 * @brief Updates the directional light vector (sun) based on elapsed time and cycle speed.
 *
 * This function simulates the motion of the sun across the sky over time by rotating a base
 * light direction vector using time-dependent angles. The result is a dynamic light direction
 * that can be used for day-night cycles, real-time shading, or skybox updates.
 *
 * It works by:
 * - Starting with a downward-pointing light vector (like sunlight at noon)
 * - Computing a rotation angle based on `currentTimeSeconds * cycleSpeed`
 * - Rotating the vector around the Y and Z axes to simulate the arc of the sun
 * - Storing the result in `pState->light` as a directional light vector (w = 0)
 *
 * @param pState Pointer to the current game state where the light direction will be stored.
 * @param currentTimeSeconds Elapsed in-game or real time in seconds.
 * @param cycleSpeed Speed multiplier for the sun's rotation (higher = faster day cycle).
 *
 * @note This light vector should be normalized and used in lighting calculations
 *       (e.g. Lambertian shading) to simulate the effect of the sun on surfaces.
 *
 * @warning This function assumes that `light` in `pState` is a `Vector4` and is used
 *          as a directional vector (w = 0). If `w = 1`, lighting may behave incorrectly.
 *
 * @see RotationY, RotationZ, MultiplyMatrixVector
 */
void UpdateSunDirection(GameState* pState, float currentTimeSeconds, float cycleSpeed) {
    // Base light direction (e.g., overhead at noon)
    Vector4 baseSunDirection = { 0.0f, -1.0f, 0.0f, 0.0f }; // w = 0 means it's a direction

    // Compute rotation angle around X (simulate sun arc over time)
    float angle = fmodf(currentTimeSeconds * cycleSpeed, 2.0f * (float)M_PI);

    // Build rotation matrix around X axis
    Matrix4x4 rotY = RotationY(angle);
    Matrix4x4 rotZ = RotationZ(angle);

    Matrix4x4 rot = MatrixMultiply(rotY, rotZ);

    // Rotate base direction
    Vector4 rotatedLight = MultiplyMatrixVector(rot, baseSunDirection);

    // UpStatee light direction in pState
    pState->light = rotatedLight;
}

/**
 * @brief Reinitializes all rendering buffers for the game when the screen or render resolution changes.
 *
 * This function safely destroys and reallocates the backbuffer, render target, and depth (z) buffer
 * used in the software rendering pipeline. It must be called whenever the screen size or internal
 * render resolution changes (e.g. window resize, resolution toggle).
 *
 * Steps:
 * - Frees all existing buffers via `CleanupBackbuffer`
 * - Creates a new screen-sized pixel buffer for final display output
 * - Creates a lower-resolution pixel buffer for 3D rendering (for pixel scaling)
 * - Allocates a float z-buffer for depth testing during triangle rasterization
 * - Stores new resolution parameters in the `GameState`
 *
 * @param pState Pointer to the game state.
 * @param screenWidth Width of the actual display/backbuffer in pixels.
 * @param screenHeight Height of the actual display/backbuffer in pixels.
 * @param renderWidth Width of the internal render buffer (may be scaled).
 * @param renderHeight Height of the internal render buffer.
 * @return `TRUE` if all buffers were successfully created; `FALSE` if any step fails.
 *
 * @note This function is typically called from `GameState_BufferSizeChange()` or during engine startup.
 *       The screen and render sizes can differ for pixelated rendering or performance scaling.
 *
 * @warning If any allocation fails, all buffers are cleaned up and the function returns `FALSE`.
 *          The caller must check return status before proceeding to render.
 *
 * @see CleanupBackbuffer, CreatePixelBuffer, GameState_BufferSizeChange
 */
BOOL RecreateBackbuffer(GameState* pState,
    unsigned int screenWidth,
    unsigned int screenHeight,
    unsigned int renderWidth,
    unsigned int renderHeight)
{
    CleanupBackbuffer(pState);

    if (!CreatePixelBuffer(&pState->backbuffer, screenWidth, screenHeight))
    {
        CleanupBackbuffer(pState);
        return FALSE;
    }

    if (!CreatePixelBuffer(&pState->pixbufWorld, renderWidth, renderHeight))
    {
        CleanupBackbuffer(pState);
        return FALSE;
    }

    pState->zBuffer = (float*)malloc(renderWidth * renderHeight * sizeof(float));
    if (!pState->zBuffer) {
        CleanupBackbuffer(pState);
        return FALSE;
    }

    pState->screenWidth = screenWidth;
    pState->screenHeight = screenHeight;
    pState->renderWidth = renderWidth;
    pState->renderHeight = renderHeight;

    return TRUE;
}

/**
 * @brief Frees all dynamically allocated rendering buffers in the game state.
 *
 * This function releases memory associated with the software rendering system:
 * - The internal render target (`pixbufWorld`)
 * - The final display backbuffer (`backbuffer`)
 * - The floating-point z-buffer (`zBuffer`) used for depth testing
 *
 * It is typically called before reallocating buffers (e.g. in `RecreateBackbuffer`)
 * or when shutting down the game engine to prevent memory leaks.
 *
 * @param pState Pointer to the game state whose buffers should be freed.
 *
 * @note This function safely handles `NULL` pointers and sets the released pointers
 *       to `NULL` after deallocation to prevent dangling references.
 *
 * @warning Always call this before destroying or reallocating the `GameState`. If
 *          the function is skipped, memory leaks or invalid buffer accesses may occur.
 *
 * @see RecreateBackbuffer, ReleasePixelBuffer, GameState_End
 */
void CleanupBackbuffer(GameState* pState)
{
    if (pState == NULL) return;

    ReleasePixelBuffer(&pState->pixbufWorld);
    ReleasePixelBuffer(&pState->backbuffer);

    if (pState->zBuffer != NULL)
    {
        free(pState->zBuffer);
        pState->zBuffer = NULL;
    }
}

#endif  /* SETTINGS */

/******************************* IMAGE LOADING ********************************/
#if 1
/**
 * @brief Loads a 24-bit or 32-bit uncompressed BMP file into a 32bpp RGBA pixel buffer.
 *
 * This function reads a BMP image from disk and converts it to a 32-bit per pixel format
 * with RGBA channels. It supports both 24-bit and 32-bit BMPs with no compression (`BI_RGB`).
 * Output pixels are stored in bottom-to-top row order unless overridden.
 *
 * The returned buffer contains pixels in the following order:
 * - Byte 0: Blue
 * - Byte 1: Green
 * - Byte 2: Red
 * - Byte 3: Alpha (255 for 24-bit BMPs)
 *
 * @param filename Path to the BMP file to load.
 * @param width Pointer to receive the image width in pixels.
 * @param height Pointer to receive the image height in pixels.
 * @return A pointer to a newly allocated RGBA pixel buffer, or `NULL` on failure.
 *
 * @note The returned buffer must be freed by the caller using `free()`.
 *       The function currently assumes top-down orientation for simplicity.
 *
 * @warning Only uncompressed BMP files (`BI_RGB`) with 24 or 32 bits per pixel are supported.
 *          Other formats (e.g., RLE-compressed) will be rejected. File errors print to stdout.
 *
 * @see BITMAPFILEHEADER, BITMAPINFOHEADER
 */
BYTE* LoadBMP(const char* filename, int* width, int* height) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("Failed to open BMP: %s\n", filename);
        return NULL;
    }

    BITMAPFILEHEADER fileHeader;
    fread(&fileHeader, sizeof(BITMAPFILEHEADER), 1, file);

    if (fileHeader.bfType != 0x4D42) {
        printf("Not a BMP file: %s\n", filename);
        fclose(file);
        return NULL;
    }

    BITMAPINFOHEADER infoHeader;
    fread(&infoHeader, sizeof(BITMAPINFOHEADER), 1, file);

    if (infoHeader.biCompression != BI_RGB) {
        printf("Only uncompressed BMPs supported: %s\n", filename);
        fclose(file);
        return NULL;
    }

    *width = infoHeader.biWidth;
    *height = abs(infoHeader.biHeight);
    int isTopDown = true;// infoHeader.biHeight < 0;

    int bpp = infoHeader.biBitCount;
    if (bpp != 24 && bpp != 32) {
        printf("Only 24-bit and 32-bit BMPs are supported: %s\n", filename);
        fclose(file);
        return NULL;
    }

    int rowSizeIn = ((*width * bpp + 31) / 32) * 4;  // padded input row size
    int dataSizeIn = rowSizeIn * *height;

    BYTE* dataIn = (BYTE*)malloc(dataSizeIn);
    if (!dataIn) {
        fclose(file);
        return NULL;
    }

    fseek(file, fileHeader.bfOffBits, SEEK_SET);
    fread(dataIn, 1, dataSizeIn, file);
    fclose(file);

    // Allocate 32bpp output buffer
    BYTE* dataOut = (BYTE*)malloc((*width) * (*height) * 4);
    if (!dataOut) {
        free(dataIn);
        return NULL;
    }

    for (int y = 0; y < *height; ++y) {
        int srcY = isTopDown ? y : (*height - 1 - y);
        BYTE* src = dataIn + srcY * rowSizeIn;
        BYTE* dst = dataOut + y * (*width) * 4;

        for (int x = 0; x < *width; ++x) {
            dst[x * 4 + 0] = src[x * (bpp / 8) + 0]; // B
            dst[x * 4 + 1] = src[x * (bpp / 8) + 1]; // G
            dst[x * 4 + 2] = src[x * (bpp / 8) + 2]; // R
            dst[x * 4 + 3] = (bpp == 32) ? src[x * 4 + 3] : 255; // A (set 255 if 24-bit)
        }
    }

    free(dataIn);
    return dataOut;
}
#endif  /* IMAGE LOADING */

#endif  /* GAME STATE */

/******************************************************************************
 *                                                                            *
 *                                   WORLD                                    *
 *                                                                            *
 ******************************************************************************/
#if 1

 /*********************************** CHUNKS ***********************************/
#if 1
/**
 * @brief Initializes the game world by generating a fixed grid of chunks with terrain data.
 *
 * This function creates a hash map (`khash`) to store chunks, then procedurally generates
 * a flat 2D grid of chunks (8×8) using `GenerateChunkTerrain()`. Each chunk is initialized
 * with world-space coordinates and marked as dirty (for meshing). Successfully generated
 * chunks are inserted into the world’s chunk hash table using `HashChunkCoord(cx, cz)` as the key.
 *
 * If allocation or insertion fails, the chunk is discarded and skipped.
 *
 * @param world Pointer to the `World` structure to initialize.
 *
 * @note The default world grid covers a region of 8×8 chunks along the X and Z axes,
 *       starting at (0, 0). All chunks are generated at `worldY = 0`.
 *
 * @warning If memory allocation or hash insertion fails for a chunk, it is freed immediately
 *          and not retried. The function does not currently support multi-layer (Y>0) generation.
 *
 * @see Chunk, HashChunkCoord, GenerateChunkTerrain, kh_put, kh_init
 */
void InitWorld(World* world)
{
    world->chunks = kh_init(chunks_u64);  // initialize the hash table
    if (!world->chunks) return;

    const int sizeX = 8;
    const int sizeZ = 8;

    for (int cz = 0; cz < sizeZ; ++cz) {
        for (int cx = 0; cx < sizeX; ++cx) {
            // Allocate new chunk
            Chunk* chunk = (Chunk*)calloc(1, sizeof(Chunk));
            if (!chunk) continue;

            chunk->worldX = cx;
            chunk->worldY = 0;
            chunk->worldZ = cz;
            chunk->dirty = TRUE;

            GenerateChunkTerrain(chunk);  // Fill with content

            // Insert into hash map
            uint64_t key = HashChunkCoord(cx, cz);
            int ret;
            khiter_t k = kh_put(chunks_u64, world->chunks, key, &ret);
            if (ret >= 0) {
                kh_value(world->chunks, k) = chunk;
            }
            else {
                free(chunk); // insertion failed, cleanup
            }
        }
    }

    world->oldBlocks = NULL;
    world->worldType = WORLD_TYPE_TERRAIN;
}

/**
 * @brief Creates and inserts a new terrain chunk into the world at the given chunk coordinates.
 *
 * This function generates a chunk at the specified `(chunkX, chunkZ)` location and inserts it
 * into the world’s hash map of chunks. If a chunk already exists at that location, the function
 * does nothing and exits early.
 *
 * Steps:
 * - Checks if the chunk key already exists using `HashChunkCoord`
 * - If not, allocates and zero-initializes a new `Chunk` structure
 * - Sets world-space coordinates and marks the chunk as dirty (for meshing)
 * - Populates voxel data via `GenerateChunkTerrain`
 * - Inserts the chunk into the `khash`-based chunk table
 *
 * @param world Pointer to the `World` structure where the chunk will be added.
 * @param chunkX Chunk coordinate in the X-axis.
 * @param chunkZ Chunk coordinate in the Z-axis.
 *
 * @note This function sets `chunk->worldY = 0`, supporting flat worlds only.
 *       It is typically called during initial world generation or chunk streaming.
 *
 * @warning If allocation or hash insertion fails, the chunk is discarded and not retried.
 *          Duplicate chunks are not replaced or updated.
 *
 * @see HashChunkCoord, GenerateChunkTerrain, kh_put, kh_get
 */
void World_AddChunk(World* world, int chunkX, int chunkZ) {
    if (!world || !world->chunks) return;

    uint64_t key = HashChunkCoord(chunkX, chunkZ);

    // Check if chunk already exists
    khiter_t k = kh_get(chunks_u64, world->chunks, key);
    if (k != kh_end(world->chunks)) {
        // Already exists, do nothing
        return;
    }

    // Allocate and initialize new chunk
    Chunk* chunk = (Chunk*)calloc(1, sizeof(Chunk));
    if (!chunk) return;

    chunk->worldX = chunkX;
    chunk->worldY = 0;
    chunk->worldZ = chunkZ;
    chunk->dirty = TRUE;

    switch (world->worldType)
    {
    case WORLD_TYPE_FLAT:
        GenerateChunk(chunk);
        break;

    case WORLD_TYPE_TERRAIN:
        GenerateChunkTerrain(chunk);
        break;
    }
    
    // Insert into hash map
    int ret;
    k = kh_put(chunks_u64, world->chunks, key, &ret);
    if (ret >= 0) {
        kh_value(world->chunks, k) = chunk;
    }
    else {
        free(chunk); // insertion failed
    }
}

/**
 * @brief Checks whether a block at the given world-space coordinates is solid (non-air).
 *
 * This function queries the voxel block at position `(x, y, z)` and returns `true` if it exists
 * and is not air (i.e. has a `blockId` different from `BLOCK_AIR`). It is used for collision checks,
 * visibility testing, raycasting, and lighting.
 *
 * @param world Pointer to the world containing chunk/block data.
 * @param x X-coordinate in world space.
 * @param y Y-coordinate in world space.
 * @param z Z-coordinate in world space.
 * @return `true` if the block is solid (non-air); `false` if it's air or out of bounds.
 *
 * @note This is a convenience wrapper around `World_GetBlockAt`. The definition of "solid"
 *       can be extended by checking a block properties table (e.g. for liquids).
 *
 * @see World_GetBlockAt, BLOCK_AIR
 */
bool World_BlockSolidAt(World* world, int x, int y, int z)
{
    Block* block = World_GetBlockAt(world, x, y, z);
    return block && block->blockId != BLOCK_AIR;
}

Chunk* World_GetChunkAt(World* world, int cx, int cz) {
    if (!world || !world->chunks) return NULL;

    uint64_t key = HashChunkCoord(cx, cz);
    khiter_t k = kh_get(chunks_u64, world->chunks, key);
    if (k != kh_end(world->chunks)) {
        return kh_value(world->chunks, k);
    }

    return NULL; // not found
}

Block* World_GetBlockAt(World* world, int x, int y, int z) {
    if (y < 0 || y >= CHUNK_HEIGHT)
        return NULL;

    int chunkX = x >= 0 ? x / CHUNK_SIZE : (x - CHUNK_SIZE + 1) / CHUNK_SIZE;
    int chunkZ = z >= 0 ? z / CHUNK_SIZE : (z - CHUNK_SIZE + 1) / CHUNK_SIZE;

    Chunk* chunk = World_GetChunkAt(world, chunkX, chunkZ);
    if (!chunk)
        return NULL;

    int localX = x - chunkX * CHUNK_SIZE;
    int localZ = z - chunkZ * CHUNK_SIZE;

    return Chunk_GetBlock(chunk, localX, y, localZ);
}

bool World_IsAABBBlocked(World* world, Vector3 min, Vector3 max)
{
    int x0 = (int)floorf(min.x);
    int y0 = (int)floorf(min.y);
    int z0 = (int)floorf(min.z);
    int x1 = (int)floorf(max.x);
    int y1 = (int)floorf(max.y);
    int z1 = (int)floorf(max.z);

    for (int y = y0; y <= y1; ++y) {
        for (int z = z0; z <= z1; ++z) {
            for (int x = x0; x <= x1; ++x) {
                Block* block = World_GetBlockAt(world, x, y, z);
                if (block && block->blockId != BLOCK_AIR)
                    return true;
            }
        }
    }
    return false;
}

Block* Chunk_GetBlock(Chunk* chunk, int x, int y, int z) {
    if (x < 0 || x >= CHUNK_SIZE || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_SIZE)
        return NULL;
    return &chunk->blocks[x + z * CHUNK_SIZE + y * CHUNK_SIZE * CHUNK_SIZE];
}

uint64_t HashChunkCoord(int x, int z) {
    uint64_t hx = (uint32_t)x;
    uint64_t hz = (uint32_t)z;
    return (hx * 73856093) ^ (hz * 19349663);
}

Block GetBlockWithNeighbors(
    Chunk* chunk, Chunk** neighbors,
    int x, int y, int z)
{
    if (x >= 0 && x < CHUNK_SIZE &&
        y >= 0 && y < CHUNK_HEIGHT &&
        z >= 0 && z < CHUNK_SIZE)
    {
        return *Chunk_GetBlock(chunk, x, y, z);
    }

    Chunk* target = NULL;
    if (x < 0) target = neighbors[NEIGHBOR_NEG_X], x += CHUNK_SIZE;
    else if (x >= CHUNK_SIZE) target = neighbors[NEIGHBOR_POS_X], x -= CHUNK_SIZE;
    else if (y < 0) target = neighbors[NEIGHBOR_NEG_Y], y += CHUNK_HEIGHT;
    else if (y >= CHUNK_HEIGHT) target = neighbors[NEIGHBOR_POS_Y], y -= CHUNK_HEIGHT;
    else if (z < 0) target = neighbors[NEIGHBOR_NEG_Z], z += CHUNK_SIZE;
    else if (z >= CHUNK_SIZE) target = neighbors[NEIGHBOR_POS_Z], z -= CHUNK_SIZE;

    if (target)
        return *Chunk_GetBlock(target, x, y, z);

    return (Block) { .blockId = BLOCK_AIR };
}

void MarkChunkDirtyAtWorldPos(World* world, int wx, int wy, int wz)
{
    int chunkX = wx / CHUNK_SIZE;
    int chunkZ = wz / CHUNK_SIZE;

    // Convert to chunk-local block coordinates (optional, if needed)
    // int localX = wx % CHUNK_SIZE;
    // int localY = wy;
    // int localZ = wz % CHUNK_SIZE;

    Chunk* chunk = World_GetChunkAt(world, chunkX, chunkZ);
    if (chunk)
        chunk->dirty = true;
}

void ResolveCollision(GameState* pState, Vector3* currentPos, Vector3* nextPos, BOOL* outIsOnGround)
{
    const float width = 0.3f;
    const float height = 1.5f;
    const float hh = height * 0.5f;

    *outIsOnGround = FALSE;

    Vector3 pos = *currentPos;
    Vector3 velocity = {
        nextPos->x - currentPos->x,
        nextPos->y - currentPos->y,
        nextPos->z - currentPos->z
    };

    // Resolve movement axis-by-axis (x = 0, y = 1, z = 2)
    for (int axis = 0; axis < 3; ++axis) {
        // Move one axis
        if (axis == 0) pos.x += velocity.x;
        if (axis == 1) pos.y += velocity.y;
        if (axis == 2) pos.z += velocity.z;

        Vector3 min = {
            pos.x - width,
            pos.y - hh,
            pos.z - width
        };
        Vector3 max = {
            pos.x + width,
            pos.y + hh,
            pos.z + width
        };

        if (LocalCache_IsAABBBlocked(pState->renderChunks, min, max)) {
            // Undo movement on this axis
            if (axis == 0) pos.x -= velocity.x;
            if (axis == 1) {
                pos.y -= velocity.y;
                if (velocity.y < 0.0f)
                    *outIsOnGround = TRUE;
            }
            if (axis == 2) pos.z -= velocity.z;
        }
    }

    *nextPos = pos;
}

void UpdatePhysics(GameState* pState, float deltaTime)
{
    const float gravity = -9.8f;
    const float moveSpeed = 4.0f; // units per second

    // -- Compute movement from key state --
    Vector3 inputMove = { 0 };

    if (pState->keyDown['W']) {
        Vector3 fwd = { pState->forward.x, 0, pState->forward.z };
        inputMove = Add(inputMove, Normalize(fwd));
    }
    if (pState->keyDown['S']) {
        Vector3 back = { -pState->forward.x, 0, -pState->forward.z };
        inputMove = Add(inputMove, Normalize(back));
    }
    if (pState->keyDown['A']) {
        inputMove = Add(inputMove, pState->right);
    }
    if (pState->keyDown['D']) {

        inputMove = Add(inputMove, Scale(pState->right, -1.0f));
    }
    if (pState->flying) {
        if (pState->keyDown[VK_SPACE])
            inputMove.y += 1.0f;
        if (pState->keyDown[VK_SHIFT])
            inputMove.y -= 1.0f;
    }
    else {
        if (pState->keyDown[VK_SPACE] && pState->isOnGround) {
            pState->verticalVelocity = 5.0f;
            pState->isOnGround = FALSE;
        }
    }

    // Normalize and apply move speed
    if (VectorLength(inputMove) > 0.001f) {
        inputMove = Normalize(inputMove);
        inputMove = Scale(inputMove, moveSpeed);
    }

    // Apply gravity
    if (!pState->flying)
        pState->verticalVelocity += gravity * deltaTime;

    // Combine vertical and movement velocity
    Vector3 totalVelocity = {
        inputMove.x,
        pState->flying ? inputMove.y : pState->verticalVelocity,
        inputMove.z
    };

    // Predict next position
    Vector3 nextPos = Add(pState->cameraPos, Scale(totalVelocity, deltaTime));

    // Resolve collision
    ResolveCollision(pState, &pState->cameraPos, &nextPos, &pState->isOnGround);

    // Final position after collision
    pState->cameraPos = nextPos;

    // Stop falling on ground
    if (pState->isOnGround && !pState->flying)
        pState->verticalVelocity = 0.0f;

    EnsureChunksAroundCamera(&pState->world, pState->cameraPos);

    // --- Chunk tracking for rendering cache ---
    int camChunkX = (int)floorf(pState->cameraPos.x / CHUNK_SIZE);
    int camChunkZ = (int)floorf(pState->cameraPos.z / CHUNK_SIZE);

    if (camChunkX != pState->cachedChunkX || camChunkZ != pState->cachedChunkZ) {
        pState->localCacheReady = true;
        pState->cachedChunkX = camChunkX;
        pState->cachedChunkZ = camChunkZ;

        for (int dz = -1; dz <= 1; ++dz) {
            for (int dx = -1; dx <= 1; ++dx) {
                int cx = camChunkX + dx;
                int cz = camChunkZ + dz;
                pState->renderChunks[dz + 1][dx + 1] = World_GetChunkAt(&pState->world, cx, cz);
            }
        }
    }
}

bool RaycastBlock(
    World* world,
    Vector3 origin,
    Vector3 direction,
    float maxDistance,
    Vector3* hitPos,
    Vector3* hitNormal,
    Block** outBlock)
{
    direction = Normalize(direction);

    int x = (int)floorf(origin.x);
    int y = (int)floorf(origin.y);
    int z = (int)floorf(origin.z);

    int stepX = direction.x > 0 ? 1 : -1;
    int stepY = direction.y > 0 ? 1 : -1;
    int stepZ = direction.z > 0 ? 1 : -1;

    float txDelta = fabsf(1.0f / direction.x);
    float tyDelta = fabsf(1.0f / direction.y);
    float tzDelta = fabsf(1.0f / direction.z);

    float tMaxX = txDelta * ((stepX > 0 ? (1.0f - Frac(origin.x)) : Frac(origin.x)));
    float tMaxY = tyDelta * ((stepY > 0 ? (1.0f - Frac(origin.y)) : Frac(origin.y)));
    float tMaxZ = tzDelta * ((stepZ > 0 ? (1.0f - Frac(origin.z)) : Frac(origin.z)));

    float t = 0.0f;

    while (t <= maxDistance) {
        Block* block = World_GetBlockAt(world, x, y, z);
        if (block && block->blockId != BLOCK_AIR) {
            if (hitPos) *hitPos = (Vector3){ (float)x, (float)y, (float)z };
            if (outBlock) *outBlock = block;
            return true;
        }

        // Determine which voxel boundary is next
        if (tMaxX < tMaxY && tMaxX < tMaxZ) {
            x += stepX;
            t = tMaxX;
            tMaxX += txDelta;
            if (hitNormal) *hitNormal = (Vector3){ -stepX, 0, 0 };
        }
        else if (tMaxY < tMaxZ) {
            y += stepY;
            t = tMaxY;
            tMaxY += tyDelta;
            if (hitNormal) *hitNormal = (Vector3){ 0, -stepY, 0 };
        }
        else {
            z += stepZ;
            t = tMaxZ;
            tMaxZ += tzDelta;
            if (hitNormal) *hitNormal = (Vector3){ 0, 0, -stepZ };
        }
    }

    return false;
}

bool LocalCache_IsAABBBlocked(Chunk* renderChunks[3][3], Vector3 min, Vector3 max)
{
    // Early out: we must have a valid center chunk
    Chunk* center = renderChunks[1][1];
    if (!center)
        return true; // cannot determine relative chunk positions

    int x0 = (int)floorf(min.x);
    int y0 = (int)floorf(min.y);
    int z0 = (int)floorf(min.z);
    int x1 = (int)floorf(max.x);
    int y1 = (int)floorf(max.y);
    int z1 = (int)floorf(max.z);

    for (int y = y0; y <= y1; ++y) {
        for (int z = z0; z <= z1; ++z) {
            for (int x = x0; x <= x1; ++x) {

                int chunkX = x / CHUNK_SIZE;
                int chunkZ = z / CHUNK_SIZE;
                int localX = x % CHUNK_SIZE;
                int localZ = z % CHUNK_SIZE;

                if (localX < 0) { localX += CHUNK_SIZE; chunkX -= 1; }
                if (localZ < 0) { localZ += CHUNK_SIZE; chunkZ -= 1; }

                // Compute local index based on center chunk's world coords
                int cx = chunkX - center->worldX + 1;
                int cz = chunkZ - center->worldZ + 1;

                if (cx < 0 || cx >= 3 || cz < 0 || cz >= 3)
                    continue; // out of cache bounds

                Chunk* chunk = renderChunks[cz][cx];
                if (!chunk)
                    continue; // chunk not generated

                if (y < 0 || y >= CHUNK_HEIGHT)
                    continue;

                int index = y * CHUNK_SIZE * CHUNK_SIZE + localZ * CHUNK_SIZE + localX;
                Block* block = &chunk->blocks[index];
                if (block->blockId != BLOCK_AIR)
                    return true;
            }
        }
    }

    return false;
}

void ClearChunk(Chunk* chunk)
{
    for (int y = 0; y < CHUNK_HEIGHT; ++y) {
        for (int z = 0; z < CHUNK_SIZE; ++z) {
            for (int x = 0; x < CHUNK_SIZE; ++x) {
                int index = CHUNK_INDEX(x, y, z);
                chunk->blocks[index].blockId = BLOCK_AIR;
            }
        }
    }

    chunk->dirty = TRUE;
}

void RegenerateCurrentChunk(GameState* pState)
{
    int chunkX = pState->cachedChunkX;
    int chunkZ = pState->cachedChunkZ;

    Chunk* chunk = World_GetChunkAt(&pState->world, chunkX, chunkZ);
    if (chunk == NULL)
        return;

    ClearChunk(chunk);

    GenerateChunkTerrain(chunk);
}

void* GrowArray(void* array, size_t elemSize, size_t* capacity, size_t count) {
    if (count >= *capacity) {
        *capacity = (*capacity == 0) ? 1024 : *capacity * 2;
        array = realloc(array, elemSize * (*capacity));
        assert(array); // Crash early on out-of-memory
    }
    return array;
}

Object LoadOBJ(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) {
        perror("Failed to open OBJ");
        return (Object) { 0 };
    }

    Object obj = { 0 };
    size_t vCap = 0, uvCap = 0, nCap = 0;
    size_t viCap = 0, tiCap = 0, niCap = 0;

    Vector3* tmpVertices = NULL;
    Vector2* tmpUVs = NULL;
    Vector3* tmpNormals = NULL;

    int* vertexIndices = NULL;
    int* uvIndices = NULL;
    int* normalIndices = NULL;

    size_t vertexIndexCount = 0;
    size_t uvIndexCount = 0;
    size_t normalIndexCount = 0;

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "v ", 2) == 0) {
            Vector3 v;
            sscanf(line + 2, "%f %f %f", &v.x, &v.y, &v.z);
            tmpVertices = (Vector3*)GrowArray(tmpVertices, sizeof(Vector3), &vCap, obj.vertexBufferCount);
            tmpVertices[obj.vertexBufferCount++] = v;
        }
        else if (strncmp(line, "vt ", 3) == 0) {
            Vector2 uv;
            sscanf(line + 3, "%f %f", &uv.x, &uv.y);
            tmpUVs = (Vector2*)GrowArray(tmpUVs, sizeof(Vector2), &uvCap, obj.uvBufferCount);
            tmpUVs[obj.uvBufferCount++] = uv;
        }
        else if (strncmp(line, "vn ", 3) == 0) {
            Vector3 n;
            sscanf(line + 3, "%f %f %f", &n.x, &n.y, &n.z);
            tmpNormals = (Vector3*)GrowArray(tmpNormals, sizeof(Vector3), &nCap, obj.normalBufferCount);
            tmpNormals[obj.normalBufferCount++] = n;
        }
        else if (strncmp(line, "f ", 2) == 0) {
            // We’ll parse an arbitrary polygon (3 or more vertices) and then triangulate it as a fan.
            // First, split the line into tokens. Format is “f v1/t1/n1  v2/t2/n2  v3/t3/n3  v4/t4/n4 …”
            char* ptr = line + 2;  // skip over “f ”
            // We’ll store each group as a string like “v/t/n”
            // Then for each token we’ll sscanf it into (vertex, uv, normal) indices.
            char* tokens[16];  // support up to 16 vertices per face (you probably only have 4)
            int   tokCount = 0;

            // Tokenize by whitespace:
            while (*ptr != '\0' && tokCount < 16) {
                // Skip spaces
                while (*ptr == ' ') ptr++;
                if (*ptr == '\0' || *ptr == '\n') break;

                tokens[tokCount++] = ptr;
                // Advance to next space or end
                while (*ptr != ' ' && *ptr != '\0' && *ptr != '\n') ptr++;
                if (*ptr == ' ') *ptr++ = '\0';  // null‐terminate this token and move on
            }

            // If we got fewer than 3 tokens, ignore this line
            if (tokCount < 3) continue;

            // Now for each token[i], parse “v/t/n” (v,vt,vn). Some entries may omit “/t” or “//n”.
            // We’ll build three index arrays of length tokCount: vidx[i], tidx[i], nidx[i].
            int vidx[16], tidx[16], nidx[16];
            for (int i = 0; i < tokCount; ++i) {
                vidx[i] = tidx[i] = nidx[i] = -1;
                // Use sscanf with “%d/%d/%d” patterns. We’ll try all three variants.

                // 1) v/t/n
                int matched = sscanf(tokens[i], "%d/%d/%d",
                    &vidx[i], &tidx[i], &nidx[i]);
                if (matched == 3) {
                    // Convert OBJ’s 1‐based indices to 0‐based:
                    vidx[i]--; tidx[i]--; nidx[i]--;
                    continue;
                }
                // 2) v//n  (no texture)
                matched = sscanf(tokens[i], "%d//%d", &vidx[i], &nidx[i]);
                if (matched == 2) {
                    vidx[i]--; nidx[i]--;
                    // leave tidx[i] = -1
                    continue;
                }
                // 3) v/t   (no normal)
                matched = sscanf(tokens[i], "%d/%d", &vidx[i], &tidx[i]);
                if (matched == 2) {
                    vidx[i]--; tidx[i]--;
                    // leave nidx[i] = -1
                    continue;
                }
                // 4) v (just vertex, no uv, no normal)
                matched = sscanf(tokens[i], "%d", &vidx[i]);
                if (matched == 1) {
                    vidx[i]--;
                    continue;
                }
                // If we get here, the token didn’t parse. We’ll just skip it (vidx[i] stays -1).
            }

            // Now triangulate the polygon as a fan:
            // For a face with vertices [0,1,2,3,...], generate triangles:
            //   (0,1,2), (0,2,3), (0,3,4), …
            for (int tri = 1; tri < tokCount - 1; ++tri) {
                // The indices of our triangle are 0, tri, tri+1.
                // Append them into vertexIndices, uvIndices, normalIndices arrays exactly as before.

                // v‐index:
                vertexIndices = (int*)GrowArray(vertexIndices, sizeof(int), &viCap, vertexIndexCount);
                vertexIndices[vertexIndexCount++] = vidx[0];
                // if there is a valid vt:
                if (tidx[0] >= 0) {
                    uvIndices = (int*)GrowArray(uvIndices, sizeof(int), &tiCap, uvIndexCount);
                    uvIndices[uvIndexCount++] = tidx[0];
                }
                if (nidx[0] >= 0) {
                    normalIndices = (int*)GrowArray(normalIndices, sizeof(int), &niCap, normalIndexCount);
                    normalIndices[normalIndexCount++] = nidx[0];
                }

                // second vertex (i = tri)
                vertexIndices = (int*)GrowArray(vertexIndices, sizeof(int), &viCap, vertexIndexCount);
                vertexIndices[vertexIndexCount++] = vidx[tri];
                if (tidx[tri] >= 0) {
                    uvIndices = (int*)GrowArray(uvIndices, sizeof(int), &tiCap, uvIndexCount);
                    uvIndices[uvIndexCount++] = tidx[tri];
                }
                if (nidx[tri] >= 0) {
                    normalIndices = (int*)GrowArray(normalIndices, sizeof(int), &niCap, normalIndexCount);
                    normalIndices[normalIndexCount++] = nidx[tri];
                }

                // third vertex (i = tri+1)
                vertexIndices = (int*)GrowArray(vertexIndices, sizeof(int), &viCap, vertexIndexCount);
                vertexIndices[vertexIndexCount++] = vidx[tri + 1];
                if (tidx[tri + 1] >= 0) {
                    uvIndices = (int*)GrowArray(uvIndices, sizeof(int), &tiCap, uvIndexCount);
                    uvIndices[uvIndexCount++] = tidx[tri + 1];
                }
                if (nidx[tri + 1] >= 0) {
                    normalIndices = (int*)GrowArray(normalIndices, sizeof(int), &niCap, normalIndexCount);
                    normalIndices[normalIndexCount++] = nidx[tri + 1];
                }
            }
        }
    }
    fclose(f);

    obj.vertexBuffer = (Vector3*)malloc(sizeof(Vector3) * vertexIndexCount);
    obj.uvBuffer = (Vector2*)malloc(sizeof(Vector2) * vertexIndexCount);
    obj.normalBuffer = (Vector3*)malloc(sizeof(Vector3) * vertexIndexCount);
    obj.indexBuffer = (int*)malloc(sizeof(int) * vertexIndexCount);

    for (size_t i = 0; i < vertexIndexCount; ++i) {
        int vi = vertexIndices[i];
        obj.vertexBuffer[i] = tmpVertices[vi];
        obj.indexBuffer[i] = (int)i;

        if (uvIndices && i < uvIndexCount)
            obj.uvBuffer[i] = tmpUVs[uvIndices[i]];
        else
            obj.uvBuffer[i] = (Vector2){ 0, 0 };

        if (normalIndices && i < normalIndexCount)
            obj.normalBuffer[i] = tmpNormals[normalIndices[i]];
        else
            obj.normalBuffer[i] = (Vector3){ 0, 0, 1 };
    }

    obj.vertexBufferCount = vertexIndexCount;
    obj.uvBufferCount = vertexIndexCount;
    obj.normalBufferCount = vertexIndexCount;
    obj.indexBufferCount = vertexIndexCount;

    free(tmpVertices);
    free(tmpUVs);
    free(tmpNormals);
    free(vertexIndices);
    free(uvIndices);
    free(normalIndices);

    return obj;
}

#endif  /* CHUNKS */

#endif  /* WORLD */


/******************************************************************************
* MODEL LOADING                                                               *
*******************************************************************************/
#if 1
// Инициализация куба (координаты вершин и треугольников)

#endif

/******************************************************************************
* WORLD                                                                       *
*******************************************************************************/
#if 1

/***************************** TERRAIN GENERATION *****************************/
#if 1

void GenerateChunkTerrain(Chunk* chunk) {
    chunk->dirty = TRUE;
    float frequency = 0.05f;
    float amplitude = 12.0f;
    int baseHeight = 32;

    int originX = chunk->worldX * CHUNK_SIZE;
    int originZ = chunk->worldZ * CHUNK_SIZE;

    uint32_t chunkSeed = (chunk->worldX * 73428767u) ^ (chunk->worldZ * 912931u);
    RNG rng;
    RNG_Init(&rng, chunkSeed);

    // Generate heightmap and terrain blocks
    for (int z = 0; z < CHUNK_SIZE; ++z) {
        for (int x = 0; x < CHUNK_SIZE; ++x) {
            int worldX = originX + x;
            int worldZ = originZ + z;
            float noise = PerlinNoise(worldX * frequency, 0.0f, worldZ * frequency);
            int height = baseHeight + (int)(noise * amplitude);

            if (height < 1) height = 1;
            if (height >= CHUNK_HEIGHT) height = CHUNK_HEIGHT - 1;

            for (int y = 0; y < CHUNK_HEIGHT; ++y) {
                int index = CHUNK_INDEX(x, y, z);
                Block* block = &chunk->blocks[index];

                if (y < height - 4)
                    block->blockId = BLOCK_STONE;
                else if (y < height - 1)
                    block->blockId = BLOCK_DIRT;
                else if (y == height - 1)
                    block->blockId = BLOCK_GRASS;
                else
                    block->blockId = BLOCK_AIR;
            }
        }
    }

    // Tree generation over a 32x32 area centered on the chunk
    for (int dz = -CHUNK_SIZE; dz < CHUNK_SIZE * 2; ++dz) {
        for (int dx = -CHUNK_SIZE; dx < CHUNK_SIZE * 2; ++dx) {
            int worldX = originX + dx;
            int worldZ = originZ + dz;

            uint32_t treeSeed = (worldX * 374761393u) ^ (worldZ * 668265263u);
            RNG_Init(&rng, treeSeed);
            if (RNG_NextInt(&rng, 25) != 0) continue;

            float noise = PerlinNoise((float)worldX * frequency, 0.0f, (float)worldZ * frequency);
            int height = baseHeight + (int)(noise * amplitude);
            if (height + 6 >= CHUNK_HEIGHT) continue;

            int trunkHeight = 5;
            int top = height + trunkHeight;

            for (int t = 0; t < trunkHeight; ++t) {
                int y = height + t;
                if (dx >= 0 && dx < CHUNK_SIZE && dz >= 0 && dz < CHUNK_SIZE && y < CHUNK_HEIGHT)
                    chunk->blocks[CHUNK_INDEX(dx, y, dz)].blockId = BLOCK_LOG;
            }

            for (int dy = -2; dy <= 2; ++dy) {
                for (int dzl = -2; dzl <= 2; ++dzl) {
                    for (int dxl = -2; dxl <= 2; ++dxl) {
                        int lx = dx + dxl;
                        int ly = top + dy;
                        int lz = dz + dzl;
                        if (lx < 0 || lx >= CHUNK_SIZE || lz < 0 || lz >= CHUNK_SIZE || ly >= CHUNK_HEIGHT)
                            continue;
                        if (abs(dxl) == 2 && abs(dzl) == 2 && dy >= 0) continue;
                        int idx = CHUNK_INDEX(lx, ly, lz);
                        if (chunk->blocks[idx].blockId == BLOCK_AIR)
                            chunk->blocks[idx].blockId = BLOCK_LEAVES;
                    }
                }
            }

            for (int t = 1; t <= 2; ++t) {
                int ly = top - 2 + t;
                if (dx >= 0 && dx < CHUNK_SIZE && dz >= 0 && dz < CHUNK_SIZE && ly < CHUNK_HEIGHT)
                    chunk->blocks[CHUNK_INDEX(dx, ly, dz)].blockId = BLOCK_LOG;
            }
        }
    }

    CarveCaves(chunk);
}

void GenerateChunk(Chunk* chunk)
{
    chunk->dirty = TRUE;

    int baseY = 32; // Flat terrain height

    for (int y = 0; y < CHUNK_HEIGHT; ++y) {
        for (int z = 0; z < CHUNK_SIZE; ++z) {
            for (int x = 0; x < CHUNK_SIZE; ++x) {
                int index = CHUNK_INDEX(x, y, z);
                Block* block = &chunk->blocks[index];

                int worldY = chunk->worldY * CHUNK_HEIGHT + y;

                if (worldY < baseY - 4)
                    block->blockId = BLOCK_STONE;
                else if (worldY < baseY - 1)
                    block->blockId = BLOCK_DIRT;
                else if (worldY == baseY - 1)
                    block->blockId = BLOCK_GRASS;
                else
                    block->blockId = BLOCK_AIR;
            }
        }
    }
}

void CarveCaves(Chunk* chunk)
{
    float scale = 0.05f;       // Controls cave frequency
    float threshold = 0.5f;    // Threshold to carve out air
    int worldX, worldY, worldZ;

    for (int y = 0; y < CHUNK_HEIGHT; ++y) {
        for (int z = 0; z < CHUNK_SIZE; ++z) {
            for (int x = 0; x < CHUNK_SIZE; ++x) {
                int index = CHUNK_INDEX(x, y, z);
                Block* block = &chunk->blocks[index];

                worldX = chunk->worldX * CHUNK_SIZE + x;
                worldY = chunk->worldY * CHUNK_HEIGHT + y;
                worldZ = chunk->worldZ * CHUNK_SIZE + z;

                if (worldY < 4 || worldY > 64)
                    continue; // Avoid carving caves too shallow or too deep

                float n = PerlinNoise(worldX * scale, worldY * scale, worldZ * scale);

                if (n > threshold) {
                    if (block->blockId == BLOCK_STONE || block->blockId == BLOCK_DIRT)
                        block->blockId = BLOCK_AIR;
                }
            }
        }
    }

    chunk->dirty = TRUE;
}
#endif  /* TERRAIN GENERATION */

/*********************************** BUILD ************************************/
#if 1
void BuildHollowRectangularWall(World* world, Block wallBlock,
    int startX, int startY, int startZ,
    int width, int height, int depth)
{
    if (!world || !world->chunks)
        return;

    for (int y = startY; y < startY + height; ++y) {
        for (int x = startX; x < startX + width; ++x) {
            for (int z = startZ; z < startZ + depth; ++z) {
                // Place blocks only on edges
                if (x == startX || x == startX + width - 1 ||
                    z == startZ || z == startZ + depth - 1)
                {
                    Block* block = World_GetBlockAt(world, x, y, z);
                    if (block)
                        *block = wallBlock;
                }
            }
        }
    }
}

void BuildTriangularRoof(World* world, Block roofBlock,
    int startX, int startY, int startZ,
    int width, int depth, int wallHeight)
{
    if (!world || !world->chunks)
        return;

    int maxSlope = depth / 2; // Determines the height of the triangular roof

    for (int y = 0; y <= maxSlope; ++y) {
        int layerStartZ = startZ + y;
        int layerEndZ = startZ + depth - 1 - y;

        if (layerStartZ > layerEndZ)
            break; // Reached the tip of the triangle

        int roofY = startY + wallHeight + y;

        for (int z = layerStartZ; z <= layerEndZ; ++z) {
            for (int x = startX; x < startX + width; ++x) {
                Block* block = World_GetBlockAt(world, x, roofY, z);
                if (block) {
                    *block = roofBlock;
                }
            }
        }
    }
}

void BuildHouse(World* world, Block wallBlock, Block roofBlock)
{
    int startX = 3;
    int startY = 32;
    int startZ = 5;
    int width = 10;
    int height = 5;
    int depth = 8;

    // Build the hollow rectangular wall at specified position
    BuildHollowRectangularWall(world, wallBlock, startX, startY, startZ, width, height, depth);

    // Build a triangular roof slightly larger than the base
    BuildTriangularRoof(world, roofBlock, startX - 1, startY, startZ - 1, width + 2, depth + 2, height);
}
#endif  /* BUILD */

bool IsSolid(Block b) {
    return b.blockId != BLOCK_AIR;
}
 /******************************************************************************
  *                                                                            *
  *                              GRAPHICS LIBRARY                              *
  *                                                                            *
  ******************************************************************************/
#if 1

void ClearBackbufferWithWhite(GameState* pState) {
    if (pState->pixbufWorld.pPixels == NULL)
        return;

    // Каждый пиксель — 4 байта (BGRA), белый — RGB(255,255,255), альфа 255
    unsigned char* p = (unsigned char*)pState->pixbufWorld.pPixels;
    int totalPixels = pState->renderWidth * pState->renderHeight;
    for (int i = 0; i < totalPixels; i++) {
        p[4 * i + 0] = 255; // Blue
        p[4 * i + 1] = 183; // Green
        p[4 * i + 2] = 119; // Red
        p[4 * i + 3] = 255; // Alpha
    }
}

// Очистка Z-буфера
void ClearZBuffer(GameState* pState) {
    if (pState->zBuffer) {
        for (int i = 0; i < pState->renderWidth * pState->renderHeight; i++)
            pState->zBuffer[i] = FLT_MAX;
    }
}

void DrawLine3D_ZBuffer(GameState* pState, Matrix4x4 view, Matrix4x4 proj, Vector3 a, Vector3 b, COLORREF color)
{
    Matrix4x4 mvp = MatrixMultiply(proj, view);

    // Transform start and end points to clip space
    Vector4 a_clip = TransformVertex4(a, mvp);
    Vector4 b_clip = TransformVertex4(b, mvp);

    if (fabsf(a_clip.w) < 1e-6f || fabsf(b_clip.w) < 1e-6f) return;

    // Perspective divide (clip → NDC)
    Vector3 a_ndc = { a_clip.x / a_clip.w, a_clip.y / a_clip.w, a_clip.z / a_clip.w };
    Vector3 b_ndc = { b_clip.x / b_clip.w, b_clip.y / b_clip.w, b_clip.z / b_clip.w };

    // Convert NDC to screen coordinates
    int x0 = (int)((a_ndc.x * 0.5f + 0.5f) * pState->renderWidth);
    int y0 = (int)((1.0f - (a_ndc.y * 0.5f + 0.5f)) * pState->renderHeight);
    float z0 = a_ndc.z;

    int x1 = (int)((b_ndc.x * 0.5f + 0.5f) * pState->renderWidth);
    int y1 = (int)((1.0f - (b_ndc.y * 0.5f + 0.5f)) * pState->renderHeight);
    float z1 = b_ndc.z;

    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    int steps = max(abs(x1 - x0), abs(y1 - y0));
    float dz = (steps > 0) ? (z1 - z0) / steps : 0;

    int x = x0, y = y0;
    float z = z0;

    while (true) {
        DrawPixel(pState, x, y, z, color);

        if (x == x1 && y == y1) break;

        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; z += dz * sx; }
        if (e2 <= dx) { err += dx; y += sy; z += dz * sy; }
    }
}

void DrawLine(GameState* pState, int x0, int y0, int x1, int y1, BYTE r, BYTE g, BYTE b) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        if (x0 >= 0 && x0 < (int)pState->renderWidth && y0 >= 0 && y0 < (int)pState->renderHeight) {
            int idx = y0 * pState->renderWidth + x0;
            BYTE* pixel = (BYTE*)pState->pixbufWorld.pPixels + idx * 4;
            pixel[0] = b;  // Blue
            pixel[1] = g;  // Green
            pixel[2] = r;  // Red
            pixel[3] = 255; // Alpha
        }

        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

// Отрисовка пикселя с учетом Z-буфера
void DrawPixel(GameState* pState, int x, int y, float z, COLORREF color) {
    if (x < 0 || x >= pState->renderWidth || y < 0 || y >= pState->renderHeight)
        return;
    int index = y * pState->renderWidth + x;
    if (z < pState->zBuffer[index]) {
        pState->zBuffer[index] = z;

        // Пиксели хранятся как BGRA (Windows)
        unsigned char* p = (unsigned char*)pState->pixbufWorld.pPixels + index * 4;
        p[0] = GetBValue(color);
        p[1] = GetGValue(color);
        p[2] = GetRValue(color);
        p[3] = 255;  // Альфа всегда 255 (непрозрачный)
    }
}

void RasterizeTriangleTextured(
    GameState* pState,
    Vector3 pts[3],      // screen coords (x,y in pixels), z = NDC.z [-1..1]
    float invWs[3],      // 1/clip.w at each vertex for perspective correction
    Vector2 uvs[3],      // UV coords [0..1]
    BYTE* texture,       // 24-bit BGR texture data, row aligned
    int texWidth,
    int texHeight,
    float intensity)
{
    // Compute bounding box
    int minX = (int)fmaxf(0.0f, floorf(fminf(fminf(pts[0].x, pts[1].x), pts[2].x)));
    int maxX = (int)fminf(pState->renderWidth - 1.0f, ceilf(fmaxf(fmaxf(pts[0].x, pts[1].x), pts[2].x)));
    int minY = (int)fmaxf(0.0f, floorf(fminf(fminf(pts[0].y, pts[1].y), pts[2].y)));
    int maxY = (int)fminf(pState->renderHeight - 1.0f, ceilf(fmaxf(fmaxf(pts[0].y, pts[1].y), pts[2].y)));

    Vector2 a = { pts[0].x, pts[0].y };
    Vector2 b = { pts[1].x, pts[1].y };
    Vector2 c = { pts[2].x, pts[2].y };

    // Precompute edge function coefficients: E(p) = Ax + By + C
    float Aab = b.y - a.y;
    float Bab = a.x - b.x;
    float Cab = b.x * a.y - b.y * a.x;

    float Abc = c.y - b.y;
    float Bbc = b.x - c.x;
    float Cbc = c.x * b.y - c.y * b.x;

    float Aca = a.y - c.y;
    float Bca = c.x - a.x;
    float Cca = a.x * c.y - a.y * c.x;

    // Compute denominator (double area of the triangle)
    float denom = Aca * b.x + Bca * b.y + Cca;
    if (fabsf(denom) < 1e-1f)
        return; // Degenerate triangle

    float invDenom = 1.0f / denom;

    // Evaluate edge functions at top-left corner of bounding box
    // Use half-pixel offset for pixel center sampling
    float startX = (float)minX + 0.5f;
    float startY = (float)minY + 0.5f;

    // Precompute initial edge function values at (startX, startY)
    float edgeAB_row = Aab * startX + Bab * startY + Cab;
    float edgeBC_row = Abc * startX + Bbc * startY + Cbc;
    float edgeCA_row = Aca * startX + Bca * startY + Cca;

    for (int y = minY; y <= maxY; ++y) {
        // Initialize edge values for this row
        float edgeAB = edgeAB_row;
        float edgeBC = edgeBC_row;
        float edgeCA = edgeCA_row;

        for (int x = minX; x <= maxX; ++x) {
            // If point is inside or on triangle edges
            if (edgeAB >= 0 && edgeBC >= 0 && edgeCA >= 0) {
                // Compute barycentric coordinates
                float lambda1 = edgeBC * invDenom;
                float lambda2 = edgeCA * invDenom;
                float lambda3 = edgeAB * invDenom;

                // Interpolate depth (NDC.z)
                float ndcZ =
                    lambda1 * pts[0].z +
                    lambda2 * pts[1].z +
                    lambda3 * pts[2].z;

                int idx = y * pState->renderWidth + x;

                if (ndcZ >= pState->zBuffer[idx]) {
                    // Pixel is occluded
                    // Skip
                }
                else {
                    // Perspective correct interpolation of UV
                    // Calculate interpolated 1/w
                    float wInterp =
                        lambda1 * invWs[0] +
                        lambda2 * invWs[1] +
                        lambda3 * invWs[2];
                    float invW = 1.0f / wInterp;

                    // Interpolate UV / w, then multiply by invW
                    float u =
                        (lambda1 * uvs[0].x * invWs[0] +
                            lambda2 * uvs[1].x * invWs[1] +
                            lambda3 * uvs[2].x * invWs[2]) * invW;

                    float v =
                        (lambda1 * uvs[0].y * invWs[0] +
                            lambda2 * uvs[1].y * invWs[1] +
                            lambda3 * uvs[2].y * invWs[2]) * invW;

                    // Old stretch code
                    // Clamp UV to [0..1]
                    // if (u < 0) u = 0;
                    // if (u > 1) u = 1;
                    // if (v < 0) v = 0;
                    // if (v > 1) v = 1;

                    // New texture tiling
                    u = u - floorf(u);
                    v = v - floorf(v);

                    int texX = (int)(u * (texWidth));
                    int texY = (int)((1.0f - v) * (texHeight)); // flip V

                    BYTE* texel = &texture[(texY * texWidth + texX) * 4]; // BGRA

                    float scaledIntensity = 128.0f + (intensity * 127.0f);
                    float scale = scaledIntensity / 255.0f;

                    BYTE r = (BYTE)(texel[2] * scale);
                    BYTE g = (BYTE)(texel[1] * scale);
                    BYTE b = (BYTE)(texel[0] * scale);
                    BYTE a = texel[3];  // Alpha channel

                    float alpha = a / 255.0f;
                    //if (a == 0) continue;



                    unsigned char* dst = (unsigned char*)pState->pixbufWorld.pPixels + idx * 4;

                    BYTE dstB = dst[0];
                    BYTE dstG = dst[1];
                    BYTE dstR = dst[2];

                    // Alpha blending: src * alpha + dst * (1 - alpha)
                    dst[0] = (BYTE)(b * alpha + dstB * (1.0f - alpha));
                    dst[1] = (BYTE)(g * alpha + dstG * (1.0f - alpha));
                    dst[2] = (BYTE)(r * alpha + dstR * (1.0f - alpha));
                    dst[3] = 255; // opaque output

                    if (alpha >= 1.0f) {
                        // Fully opaque
                        pState->zBuffer[idx] = ndcZ;
                    }
                }
            }

            // Move to next pixel in x: increment edge functions by A and B coefficients
            edgeAB += Aab;
            edgeBC += Abc;
            edgeCA += Aca;
        }

        // Move to next row: increment edge functions in y direction by Bab, Bbc, Bca coefficients
        edgeAB_row += Bab;
        edgeBC_row += Bbc;
        edgeCA_row += Bca;
    }
}

bool IsTriangleInsideFrustum(const VertexOut vs[3]) {
    for (int plane = 0; plane < 6; ++plane) {
        int outside = 0;
        for (int i = 0; i < 3; ++i) {
            if (!IsInsideClipPlane(&vs[i].clipPos, (ClipPlane)plane))
                outside++;
        }
        if (outside == 3)
            return false; // triangle is outside this plane
    }
    return true; // not rejected by any plane
}

void EmitTriangle(GameState* pState, VertexOut tri[3], BYTE* texture, Vector3 lightDir) {
    // flat shading in view space
    Vector3 N = ComputeNormal(tri[0].worldPos, tri[1].worldPos, tri[2].worldPos);
    float intensity = DotProduct(N, (Vector3) { pState->light.x, pState->light.y, pState->light.z });

    if (intensity < 0.1f) intensity = 0.1f;

    Vector3 screen[3];
    float invW[3];
    Vector2 uv[3];

    for (int i = 0; i < 3; ++i) {
        float iw = 1.0f / tri[i].clipPos.w;
        invW[i] = iw;
        Vector4 c = tri[i].clipPos;
        Vector3 ndc = { c.x * iw, c.y * iw, c.z * iw };
        screen[i].x = (ndc.x * 0.5f + 0.5f) * pState->renderWidth;
        screen[i].y = (1.0f - (ndc.y * 0.5f + 0.5f)) * pState->renderHeight;
        screen[i].z = ndc.z;
        uv[i] = tri[i].uv;
    }

    if (pState->enableWireframe) {
        for (int i = 0; i < 3; ++i) {
            int j = (i + 1) % 3;
            DrawLine(pState,
                (int)screen[i].x, (int)screen[i].y,
                (int)screen[j].x, (int)screen[j].y,
                255, 255, 255);
        }
    }
    else {
        RasterizeTriangleTextured(pState, screen, invW, uv, texture, 16, 16, intensity);
    }

    ++pState->polyCount;
}

COLORREF GetFoliageColor(Vector3 worldPos)
{
    float noise = (float)PerlinNoise(worldPos.x * 0.01, worldPos.y * 0.01f, worldPos.z * 0.01f) * 5.0f;
    float hue = fmodf((noise + 1.0f) * 0.5f, 1.0f);
    if (hue < 0.0f) hue += 1.0f;

    BYTE rHue, gHue, bHue;
    HSVtoRGB(hue * 0.5f, 1.0f, 1.0f, &rHue, &gHue, &bHue);

    return RGB(rHue, gHue, bHue);
}

void ColorBlendTexture(BYTE* pSource, BYTE* pDest, COLORREF color)
{
    if (pSource == NULL || pDest == NULL)
        return;

    uint8_t rMod = GetRValue(color);
    uint8_t gMod = GetGValue(color);
    uint8_t bMod = GetBValue(color);

    for (int i = 0; i < 16 * 16; ++i)
    {
        uint8_t* src = &pSource[i * 4];
        uint8_t* dst = &pDest[i * 4];

        uint16_t tmpB = src[0] * bMod;
        uint16_t tmpG = src[1] * gMod;
        uint16_t tmpR = src[2] * rMod;

        dst[0] = (uint8_t)((tmpB + (tmpB >> 8)) >> 8);  // Blue
        dst[1] = (uint8_t)((tmpG + (tmpG >> 8)) >> 8);  // Green
        dst[2] = (uint8_t)((tmpR + (tmpR >> 8)) >> 8);  // Red
        dst[3] = src[3];                                // Alpha unchanged
    }
}

void AlphaBlendTexture(BYTE* pSource, BYTE* pDest)
{
    for (int i = 0; i < 16 * 16; ++i)
    {
        BYTE* dst = &pDest[i * 4];  // BGRA
        BYTE* src = &pSource[i * 4];

        uint8_t a0 = src[3];          // Alpha of overlay pixel
        uint8_t a1 = 255 - a0;        // Inverse alpha

        for (int c = 0; c < 3; ++c)   // Blue, Green, Red
        {
            uint16_t tmp = a0 * src[c] + a1 * dst[c] + 0x80;
            dst[c] = (uint8_t)((tmp + (tmp >> 8)) >> 8);
        }

        dst[3] = 255;  // Set result alpha to fully opaque
    }
}

void DrawCube(GameState* pState,
    Matrix4x4   model,          // model-to-world transform
    Matrix4x4   view,           // world-to-view tranform
    Matrix4x4   projection,     // view-to-clip (perspective)
    Block* block,
    int visibleFaces,
    Vector3 worldPos)
{
    // 1) build MVP
    Matrix4x4 modelView = MatrixMultiply(view, model);
    Matrix4x4 mvp = MatrixMultiply(projection, modelView);

    // 2) camera in view space for backface culling
    Vector4 camWorld4 = { pState->cameraPos.x, pState->cameraPos.y + 1.0f, pState->cameraPos.z, 1.0f };
    Vector4 camView4 = MultiplyMatrixVector(view, camWorld4);
    Vector3 camView = { camView4.x / camView4.w,
                            camView4.y / camView4.w,
                            camView4.z / camView4.w };

    // 3) light in view space
    Vector4 lightView4 = MultiplyMatrixVector(view, (Vector4) { pState->light.x, pState->light.y, pState->light.z, 0.0f });
    Vector3 lightDir = Normalize((Vector3) { lightView4.x, lightView4.y, lightView4.z });

    // cube data
    static const Vector3 cubeVerts[] = {
        {+0.5f, -0.5f, -0.5f}, {+0.5f, +0.5f, -0.5f}, {+0.5f, +0.5f, +0.5f}, {+0.5f, -0.5f, +0.5f}, // +X
        {-0.5f, -0.5f, +0.5f}, {-0.5f, +0.5f, +0.5f}, {-0.5f, +0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f}, // -X
        {-0.5f, +0.5f, -0.5f}, {-0.5f, +0.5f, +0.5f}, {+0.5f, +0.5f, +0.5f}, {+0.5f, +0.5f, -0.5f}, // +Y
        {-0.5f, -0.5f, +0.5f}, {-0.5f, -0.5f, -0.5f}, {+0.5f, -0.5f, -0.5f}, {+0.5f, -0.5f, +0.5f}, // -Y
        {+0.5f, -0.5f, +0.5f}, {+0.5f, +0.5f, +0.5f}, {-0.5f, +0.5f, +0.5f}, {-0.5f, -0.5f, +0.5f}, // +Z
        {-0.5f, -0.5f, -0.5f}, {-0.5f, +0.5f, -0.5f}, {+0.5f, +0.5f, -0.5f}, {+0.5f, -0.5f, -0.5f}, // -Z
    };

    static const Vector2 cubeUVs[] = {
        {1, 1}, {1, 0}, {0, 0}, {0, 1},
        {1, 1}, {1, 0}, {0, 0}, {0, 1},
        {0, 1}, {0, 0}, {1, 0}, {1, 1},
        {0, 1}, {0, 0}, {1, 0}, {1, 1},
        {0, 1}, {0, 0}, {1, 0}, {1, 1},
        {0, 1}, {0, 0}, {1, 0}, {1, 1},
    };

    static const int faceIndices[6][6] = {
        {0, 1, 2, 0, 2, 3},       // +X
        {4, 5, 6, 4, 6, 7},       // -X
        {8, 9,10, 8,10,11},       // +Y
        {12,13,14,12,14,15},     // -Y
        {16,17,18,16,18,19},     // +Z
        {20,21,22,20,22,23},     // -Z
    };

    // temporary for clipping
    VertexOut clipPoly[16];

    BYTE* pTexture = NULL;
    BYTE* pColoredTexture = NULL;
    BYTE* pGrassSideTexture = NULL;
    BOOL bFreeLater = FALSE;

    pTexture = pState->textures[block->blockId];

    static BYTE tempTex[4][16 * 16 * 4];

    if (block->blockId == BLOCK_LEAVES || block->blockId == BLOCK_GRASS)
    {
        COLORREF foliageColor = GetFoliageColor(worldPos);

        if (block->blockId == BLOCK_LEAVES)
        {
            memcpy(tempTex[0], pState->textures[BLOCK_DIRT], 16 * 16 * 4);
            ColorBlendTexture(pState->textures[BLOCK_LEAVES], tempTex[0], foliageColor);
            pTexture = tempTex[0];
        }
        else if (block->blockId == BLOCK_GRASS)
        {
            BYTE* pOriginal = pState->textures[BLOCK_DIRT];

            // Copy dirt into temp
            memcpy(tempTex[0], pState->textures[BLOCK_DIRT], 16 * 16 * 4);
            ColorBlendTexture(pState->textures[BLOCK_GRASS_SIDE_OVERLAY], tempTex[1], foliageColor);
            AlphaBlendTexture(tempTex[1], tempTex[0]);

            ColorBlendTexture(pState->textures[BLOCK_GRASS], tempTex[2], foliageColor);
        }
    }

    // for each visible face
    for (int face = 0; face < 6; ++face)
    {
        // if (!(visibleFaces & (1 << iCubeFace))) continue;
        if ((visibleFaces & (1 << face)) == 0) continue;


        if (block->blockId == BLOCK_GRASS)
        {
            if (face == 2)       // +Y (Top)
                pTexture = tempTex[2];
            else if (face == 3)  // -Y (Bottom)
                pTexture = pState->textures[BLOCK_DIRT];
            else                 // Sides
                pTexture = tempTex[0];
        }
        else if (block->blockId == BLOCK_LOG)
        {
            if (face == 2 || face == 3)
                pTexture = pState->textures[BLOCK_LOG_TOP];
            else
                pTexture = pState->textures[BLOCK_LOG];
        }

        // two triangles per face
        for (int i = 0; i < 6; i += 3)
        {
            VertexOut vs[3];
            bool skip = false;

            // build input triangle
            for (int j = 0; j < 3; ++j)
            {
                int idx = faceIndices[face][i + j];
                Vector3 v = cubeVerts[idx];
                Vector2 uv = cubeUVs[idx];

                // clip‐space
                // Vector4 clip = MultiplyMatrixVector(mvp, (Vector4) { v.x, v.y, v.z, 1.0f });
                Vector4 clip = TransformVertex4(v, mvp);
                // if (fabsf(clip.w) < 0.1f) { skip = true; break; }
                vs[j].clipPos = clip;
                vs[j].invW = 1.0f / clip.w;
                vs[j].uv = uv;

                // view‐space worldPos
                // Vector4 view4 = MultiplyMatrixVector(modelView, (Vector4) { v.x, v.y, v.z, 1.0f });
                Vector4 view4 = TransformVertex4(v, modelView);
                vs[j].worldPos = (Vector3){ view4.x, view4.y, view4.z };
            }
            if (skip) continue;

            // backface
            Vector3 ptsVS[3] = { vs[0].worldPos, vs[1].worldPos, vs[2].worldPos };
            if (!IsTriangleVisible(ptsVS, camView)) continue;

            // check if any vertex is outside clip‐space
            bool needClip = !IsTriangleInsideFrustum(ptsVS);
            for (int j = 0; j < 3 && !needClip; j++) {
                Vector4* clipPos = &vs[j].clipPos;
                if (clipPos->x < -clipPos->w || clipPos->x > clipPos->w ||
                    clipPos->y < -clipPos->w || clipPos->y > clipPos->w ||
                    clipPos->z < -clipPos->w || clipPos->z > clipPos->w)
                {
                    needClip = true;
                }
            }

            if (!pState->enableClipping || !needClip) {
                // just draw it
                EmitTriangle(pState, vs, pTexture, lightDir);
            }
            else {
                // clip polygon
                int np = ClipTriangleAgainstFrustum(vs, clipPoly);
                if (np < 3) continue;
                // recompute invW for each
                for (int i = 0; i < np; i++)
                    clipPoly[i].invW = 1.0f / clipPoly[i].clipPos.w;
                // fan into triangles
                for (int i = 1; i + 1 < np; i++) {
                    VertexOut fan[3] = {
                      clipPoly[0],
                      clipPoly[i],
                      clipPoly[i + 1]
                    };
                    EmitTriangle(pState, fan, pTexture, lightDir);
                }
            }
        }
    }
}

void DrawTriangles(GameState* pState,
    Matrix4x4   model,        // model-to-world transform
    Matrix4x4   view,         // world-to-view transform
    Matrix4x4   projection,   // view-to-clip (perspective)
    BYTE* texture)
{
    // 1) Build modelView and modelViewProjection (MVP)
    Matrix4x4 modelView = MatrixMultiply(view, model);
    Matrix4x4 mvp = MatrixMultiply(projection, modelView);

    // 2) Compute camera position in VIEW SPACE for culling
    Vector4 camWorld4 = { pState->cameraPos.x, pState->cameraPos.y, pState->cameraPos.z, 1.0f };
    Vector4 camView4 = MultiplyMatrixVector(view, camWorld4);
    Vector3 camView = { camView4.x / camView4.w,
                        camView4.y / camView4.w,
                        camView4.z / camView4.w };

    // 3) Transform world-space light into VIEW SPACE (w=0 for direction)
    Vector4 lightView4 = MultiplyMatrixVector(view, (Vector4) { pState->light.x, pState->light.y, pState->light.z, 0.0f });
    Vector3 lightDir = Normalize((Vector3) { lightView4.x, lightView4.y, lightView4.z });

    // 4) Iterate triangles
    for (int i = 0; i < (int)pState->object.indexBufferCount; i += 3)
    {
        // a) Vertex shader stage: transform to clip space & view space
        VertexOut vs[3];
        bool skipTriangle = false;
        for (int j = 0; j < 3; ++j)
        {
            int     idx = pState->object.indexBuffer[i + j];
            Vector3 v = pState->object.vertexBuffer[idx];
            Vector2 uv = pState->object.uvBuffer[idx];

            // Clip-space transform
            Vector4 clip = TransformVertex4(v, mvp);
            if (fabsf(clip.w) < 0.1f || fabsf(clip.w) > 20.f) {
                skipTriangle = true;
                break;
            }
            vs[j].clipPos = clip;
            vs[j].invW = 1.0f / clip.w;
            vs[j].uv = uv;

            // if (fabsf(vs[j].invW) > 1000)
            // {
            //     DebugBreak();
            // }

            // View-space position for culling/shading
            Vector4 view4 = TransformVertex4(v, modelView);
            if (fabsf(view4.w) < 1e-6f) {
                skipTriangle = true;
                break;
            }
            vs[j].worldPos = (Vector3){ view4.x, view4.y, view4.z };
        }
        if (skipTriangle) continue;

        // b) Backface culling in view space
        Vector3 ptsVS[3] = { vs[0].worldPos, vs[1].worldPos, vs[2].worldPos };
        if (!IsTriangleVisible(ptsVS, camView)) continue;

        // c) Clipping: either clip or skip clipping based on flag
        VertexOut* tris;
        int triCount;
        static VertexOut temp[10];
        if (pState->enableClipping) {
            // Clip triangle against 6 frustum planes
            triCount = ClipTriangleAgainstFrustum(vs, temp);
            if (triCount == 0) continue; // fully culled
            tris = temp;
        }
        else {
            // No clipping: draw original triangle only
            tris = vs;
            triCount = 3;
        }

        if (triCount % 3 != 0)
            continue; // Safety: skip malformed output

        // d) For each output triangle (after clipping)
        for (int t = 0; t < triCount; t += 3)
        {
            VertexOut* tri = &tris[t];

            // Compute face normal and intensity for flat shading
            Vector3 normal = ComputeNormal(tri[0].worldPos, tri[1].worldPos, tri[2].worldPos);
            float intensity = DotProduct(normal, lightDir);
            if (intensity < 0.1f) intensity = 0.1f;

            // Perspective divide and viewport transform
            Vector3  screenPts[3] = { 0 };
            float    invWs[3] = { 0 };
            Vector2  triUVs[3] = { 0 };
            for (int j = 0; j < 3; ++j)
            {
                Vector4 c = tri[j].clipPos;
                float invW = tri[j].invW;

                // NDC coordinates
                Vector3 ndc = { c.x * invW, c.y * invW, c.z * invW };
                if (!isfinite(ndc.x) || !isfinite(ndc.y) || !isfinite(ndc.z))
                    continue;
                // ndc.x = fmaxf(-1.0f, fminf(1.0f, ndc.x));
                // ndc.y = fmaxf(-1.0f, fminf(1.0f, ndc.y));
                // ndc.z = fmaxf(-1.0f, fminf(1.0f, ndc.z));

                // if (ndc.x > 1.0f || ndc.x < -1.0f || ndc.y > 1.0f || ndc.y < -1.0f )
                //     return;

                // Map to screen
                screenPts[j].x = (ndc.x * 0.5f + 0.5f) * pState->renderWidth;
                screenPts[j].y = (1.0f - (ndc.y * 0.5f + 0.5f)) * pState->renderHeight;
                screenPts[j].z = ndc.z;
                invWs[j] = invW;
                triUVs[j] = tri[j].uv;
            }


            if (fabsf(invWs[0]) > 1000.0f) {
                printf("Suspicious vertex: screen=(%.1f, %.1f), invW=%.1f\n",
                    screenPts[0].x, screenPts[0].y, invWs[0]);
            }

            // e) Rasterize the triangle with texture and lighting
            if (pState->enableWireframe) {
                for (int j = 0; j < 3; ++j) {
                    int k = (j + 1) % 3;
                    int x0 = (int)screenPts[j].x;
                    int y0 = (int)screenPts[j].y;
                    int x1 = (int)screenPts[k].x;
                    int y1 = (int)screenPts[k].y;
                    DrawLine(pState, x0, y0, x1, y1, 255, 255, 255); // White wireframe
                }
            }
            else {
                RasterizeTriangleTextured(
                    pState,
                    screenPts,
                    invWs,
                    triUVs,
                    texture,
                    16,
                    16,
                    intensity
                );
            }
        }
    }
}

void DrawQuad(
    GameState* pState,
    Matrix4x4    model,          // object→world
    Matrix4x4    view,           // world→view
    Matrix4x4    projection,     // view→clip
    BYTE* baseTexture,    // raw 16×16 RGBA
    int          face,           // 0:+X,1:-X,2:+Y,3:-Y,4:+Z,5:-Z
    enum BlockId blockId,        // which block type
    Vector3      worldPos,       // block coords (for tinting foliage)
    int          dx, int dy, int dz      // quad dimensions along X,Y,Z
) {
    // ----------------------------------------------------------------------------
    // 1) Build Model-View and Model-View-Projection
    // ----------------------------------------------------------------------------
    Matrix4x4 modelView = MatrixMultiply(view, model);
    Matrix4x4 mvp = MatrixMultiply(projection, modelView);

    // ----------------------------------------------------------------------------
    // 2) Bring camera and light into VIEW-space
    // ----------------------------------------------------------------------------
    // Camera: w=1 so translation applies
    Vector4 camWorld = { pState->cameraPos.x, pState->cameraPos.y + 1.0f, pState->cameraPos.z, 1.0f };
    Vector4 camView4 = MultiplyMatrixVector(view, camWorld);
    Vector3 camViewPos = {
        camView4.x / camView4.w,
        camView4.y / camView4.w,
        camView4.z / camView4.w
    };

    // Light: w=0 so only rotation applies
    Vector4 lightWorld = { pState->light.x, pState->light.y, pState->light.z, 0.0f };
    Vector4 lightView4 = MultiplyMatrixVector(view, lightWorld);
    Vector3 lightDir = Normalize((Vector3) { lightView4.x, lightView4.y, lightView4.z });

    // ----------------------------------------------------------------------------
    // 3) Compute per-face normal in VIEW-space for correct Lambertian lighting
    // ----------------------------------------------------------------------------
    static const Vector3 faceNormalsModel[6] = {
        {+1,  0,  0},  // +X
        {-1,  0,  0},  // -X
        { 0, +1,  0},  // +Y
        { 0, -1,  0},  // -Y
        { 0,  0, +1},  // +Z
        { 0,  0, -1},  // -Z
    };
    Vector4 n4 = MultiplyMatrixVector(view,
        (Vector4) {
        faceNormalsModel[face].x,
            faceNormalsModel[face].y,
            faceNormalsModel[face].z,
            0.0f
    }
    );
    Vector3 faceNormalView = Normalize((Vector3) { n4.x, n4.y, n4.z });

    // ----------------------------------------------------------------------------
    // 4) Pick & tint the right texture for grass, leaves, logs, etc.
    // ----------------------------------------------------------------------------
    BYTE* pTexture = baseTexture;
    static BYTE tmp[16 * 16 * 4];
    if (blockId == BLOCK_GRASS) {
        COLORREF tint = GetFoliageColor(worldPos);
        if (face == 3) {
            // bottom → dirt
            pTexture = pState->textures[BLOCK_DIRT];
        }
        else if (face == 2) {
            // top → grass + tint
            ColorBlendTexture(pState->textures[BLOCK_GRASS], tmp, tint);
            pTexture = tmp;
        }
        else {
            // sides → dirt base + grass overlay tinted
            memcpy(tmp, pState->textures[BLOCK_DIRT], 16 * 16 * 4);
            // ColorBlendTexture(pState->textures[BLOCK_GRASS_SIDE_OVERLAY], tmp + 16 * 16 * 4, tint);
            AlphaBlendTexture(tmp + 16 * 16 * 4, tmp);
            pTexture = tmp;
        }
    }
    else if (blockId == BLOCK_LEAVES) {
        COLORREF tint = GetFoliageColor(worldPos);
        ColorBlendTexture(pState->textures[BLOCK_LEAVES], tmp, tint);
        pTexture = tmp;
    }
    else if (blockId == BLOCK_LOG) {
        // log top/bottom vs. sides
        pTexture = (face == 2 || face == 3)
            ? pState->textures[BLOCK_LOG_TOP]
            : pState->textures[BLOCK_LOG];
    }

    // ----------------------------------------------------------------------------
    // 5) Define unit-cube vertex positions & UVs per face
    // ----------------------------------------------------------------------------
    static const Vector3 cubeVerts[24] = {
        /* +X */ {+.5f,-.5f,-.5f},{+.5f,+.5f,-.5f},{+.5f,+.5f,+.5f},{+.5f,-.5f,+.5f},
        /* -X */ {-.5f,-.5f,+.5f},{-.5f,+.5f,+.5f},{-.5f,+.5f,-.5f},{-.5f,-.5f,-.5f},
        /* +Y */ {-.5f,+.5f,-.5f},{-.5f,+.5f,+.5f},{+.5f,+.5f,+.5f},{+.5f,+.5f,-.5f},
        /* -Y */ {-.5f,-.5f,+.5f},{-.5f,-.5f,-.5f},{+.5f,-.5f,-.5f},{+.5f,-.5f,+.5f},
        /* +Z */ {+.5f,-.5f,+.5f},{+.5f,+.5f,+.5f},{-.5f,+.5f,+.5f},{-.5f,-.5f,+.5f},
        /* -Z */ {-.5f,-.5f,-.5f},{-.5f,+.5f,-.5f},{+.5f,+.5f,-.5f},{+.5f,-.5f,-.5f},
    };
    static const Vector2 cubeUVs[24] = {
        {1,1},{1,0},{0,0},{0,1},
        {1,1},{1,0},{0,0},{0,1},
        {0,1},{0,0},{1,0},{1,1},
        {0,1},{0,0},{1,0},{1,1},
        {0,1},{0,0},{1,0},{1,1},
        {0,1},{0,0},{1,0},{1,1},
    };
    static const int faceIdx[6][6] = {
        {0,1,2,0,2,3},
        {4,5,6,4,6,7},
        {8,9,10,8,10,11},
        {12,13,14,12,14,15},
        {16,17,18,16,18,19},
        {20,21,22,20,22,23},
    };

    // ----------------------------------------------------------------------------
    // 6) Emit both triangles of this quad (using either raw or clipped)
    // ----------------------------------------------------------------------------
    for (int t = 0; t < 6; t += 3) {
        VertexOut vs[3];
        for (int k = 0; k < 3; ++k) {
            int idx = faceIdx[face][t + k];
            Vector3 v = cubeVerts[idx];
            Vector2 uv = cubeUVs[idx];

            // 7) Tile UVs to span the actual quad size
            float tileU = 1, tileV = 1;
            switch (face) {
            case 0: case 1: tileU = dz; tileV = dy; break;
            case 2: case 3: tileU = dx; tileV = dz; break;
            case 4: case 5: tileU = dx; tileV = dy; break;
            }
            uv.x *= tileU;
            uv.y *= tileV;

            // 8) Project to clip space
            Vector4 c = TransformVertex4(v, mvp);
            vs[k].clipPos = c;
            vs[k].invW = 1.0f / c.w;
            vs[k].uv = uv;

            // 9) Also store view-space position for back-face test
            Vector4 vw = TransformVertex4(v, modelView);
            vs[k].worldPos = (Vector3){ vw.x, vw.y, vw.z };
        }

        // 10) Back-face cull in view-space
        Vector3 triVS[3] = { vs[0].worldPos, vs[1].worldPos, vs[2].worldPos };
        if (!IsTriangleVisible(triVS, camViewPos)) continue;

        // 11) Frustum-clipping test in homogeneous clip-space
        bool needClip = false;
        for (int k = 0; k < 3; ++k) {
            Vector4 c = vs[k].clipPos;
            if (c.x < -c.w || c.x > c.w ||
                c.y < -c.w || c.y > c.w ||
                c.z < -c.w || c.z > c.w) {
                needClip = true;
                break;
            }
        }

        // 12) Emit raw or clipped
        if (!pState->enableClipping || !needClip) {
            EmitTriangle(pState, vs, pTexture, faceNormalView);
        }
        else {
            VertexOut clipPoly[16];
            int np = ClipTriangleAgainstFrustum(vs, clipPoly);
            if (np < 3) continue;
            for (int k = 0; k < np; ++k)
                clipPoly[k].invW = 1.0f / clipPoly[k].clipPos.w;
            for (int k = 1; k + 1 < np; ++k) {
                VertexOut fan[3] = { clipPoly[0], clipPoly[k], clipPoly[k + 1] };
                EmitTriangle(pState, fan, pTexture, faceNormalView);
            }
        }
    }
}

void DrawCubeWireframe(GameState* pState,
    Matrix4x4 model,
    Matrix4x4 view,
    Matrix4x4 projection,
    DWORD color,
    int visibleFaces)
{
    // Per-face edge definitions (4 edges per face)
    static const int faceEdges[6][4][2] = {
        {{1,5},{5,6},{6,2},{2,1}}, // +X
        {{0,4},{4,7},{7,3},{3,0}}, // -X
        {{4,5},{5,6},{6,7},{7,4}}, // +Y
        {{0,1},{1,2},{2,3},{3,0}}, // -Y
        {{3,2},{2,6},{6,7},{7,3}}, // +Z
        {{0,1},{1,5},{5,4},{4,0}}, // -Z
    };

    // Unit cube corners in model space
    static const Vector3 cubeCorners[8] = {
        {-1.0f,-1.0f,-1.0f}, {+1.0f,-1.0f,-1.0f},
        {+1.0f,-1.0f,+1.0f}, {-1.0f,-1.0f,+1.0f},
        {-1.0f,+1.0f,-1.0f}, {+1.0f,+1.0f,-1.0f},
        {+1.0f,+1.0f,+1.0f}, {-1.0f,+1.0f,+1.0f},
    };

    // Transform cube corners to world space
    Vector3 worldCorners[8];
    for (int i = 0; i < 8; ++i) {
        Vector4 transformed = TransformVertex4(cubeCorners[i], model);
        worldCorners[i] = (Vector3){ transformed.x, transformed.y, transformed.z };
    }

    // Draw only visible face edges using 3D line rasterization with z-buffer
    for (int face = 0; face < 6; ++face) {
        if ((visibleFaces & (1 << face)) == 0) continue;

        for (int e = 0; e < 4; ++e) {
            int a = faceEdges[face][e][0];
            int b = faceEdges[face][e][1];
            DrawLine3D_ZBuffer(pState, view, projection, worldCorners[a], worldCorners[b], color);
        }
    }
}

BOOL CreatePixelBuffer(Pixbuf* pPixBuf, unsigned int width, unsigned int height)
{
    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = (short)width;
    bmi.bmiHeader.biHeight = -(LONG)(short)height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    pPixBuf->hbm = CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, &pPixBuf->pPixels, NULL, 0);
    if (pPixBuf->hbm == NULL || pPixBuf->pPixels == NULL)
        return FALSE;

    pPixBuf->hdc = CreateCompatibleDC(NULL);
    if (pPixBuf->hdc == NULL)
    {
        DeleteObject(pPixBuf->hbm);
        pPixBuf->hbm = NULL;
        pPixBuf->pPixels = NULL;
        return FALSE;
    }

    pPixBuf->hbmPrev = (HBITMAP)SelectObject(pPixBuf->hdc, pPixBuf->hbm);
}

void ReleasePixelBuffer(Pixbuf* pPixBuf)
{
    if (pPixBuf->hdc) {
        if (pPixBuf->hbmPrev)
            SelectObject(pPixBuf->hdc, pPixBuf->hbmPrev);
        DeleteDC(pPixBuf->hdc);
        pPixBuf->hdc = NULL;
        pPixBuf->hbmPrev = NULL;
    }
    if (pPixBuf->hbm) {
        DeleteObject(pPixBuf->hbm);
        pPixBuf->hbm = NULL;
    }
    pPixBuf->pPixels = NULL;
}
#endif  /* GRAPHICS LIBRARY */

/******************************************************************************
 *                                                                            *
 *                                   RENDER                                   *
 *                                                                            *
 ******************************************************************************/
#if 1

/* --- LOCAL CHUNK CACHE -----------------------------------------------------*/
void UpdateRenderChunks(GameState* pState)
{
    int camChunkX = FloorDiv((int)pState->cameraPos.x, CHUNK_SIZE);
    int camChunkZ = FloorDiv((int)pState->cameraPos.z, CHUNK_SIZE);

    // if (camChunkX == pState->cachedChunkX && camChunkZ == pState->cachedChunkZ)
    //     return;

    pState->cachedChunkX = camChunkX;
    pState->cachedChunkZ = camChunkZ;

    for (int dz = -1; dz <= 1; ++dz) {
        for (int dx = -1; dx <= 1; ++dx) {
            int chunkX = camChunkX + dx;
            int chunkZ = camChunkZ + dz;

            Chunk* chunk = World_GetChunkAt(&pState->world, chunkX, chunkZ);
            pState->renderChunks[dz + 1][dx + 1] = chunk;

            if (!chunk) continue;

            // Allocate and generate mesh if needed
            if (!chunk->mesh || chunk->dirty) {
                if (!chunk->mesh)
                    chunk->mesh = malloc(sizeof(ChunkMesh));


                Chunk* neighbors[6] = {
                    /* POS_X */ (dx < 1) ? pState->renderChunks[dz + 1][dx + 2] : NULL,
                    /* NEG_X */ (dx > -1) ? pState->renderChunks[dz + 1][dx] : NULL,
                    /* POS_Y */ NULL, // vertical neighbors not available right now
                    /* NEG_Y */ NULL,
                    /* POS_Z */ (dz < 1) ? pState->renderChunks[dz + 2][dx + 1] : NULL,
                    /* NEG_Z */ (dz > -1) ? pState->renderChunks[dz][dx + 1] : NULL,
                };

                *chunk->mesh = GreedyMeshChunk(chunk, neighbors);
                chunk->dirty = FALSE;
            }
        }
    }
}

void EnsureChunksAroundCamera(World* world, Vector3 cameraPos) {
    int camChunkX = (int)floorf(cameraPos.x / CHUNK_SIZE);
    int camChunkZ = (int)floorf(cameraPos.z / CHUNK_SIZE);

    const int radius = 4; // 4 chunks in each direction = 9x9 area

    for (int dz = -radius; dz <= radius; ++dz) {
        for (int dx = -radius; dx <= radius; ++dx) {
            int chunkX = camChunkX + dx;
            int chunkZ = camChunkZ + dz;

            if (!World_GetChunkAt(world, chunkX, chunkZ)) {
                World_AddChunk(world, chunkX, chunkZ);
            }
        }
    }
}

Block* LocalCache_GetBlock(GameState* pState, int wx, int wy, int wz)
{
    if (!pState || wy < 0 || wy >= CHUNK_HEIGHT)
        return NULL;

    // Central chunk world pos
    int centerChunkX = pState->renderChunks[1][1] ? pState->renderChunks[1][1]->worldX : 0;
    int centerChunkZ = pState->renderChunks[1][1] ? pState->renderChunks[1][1]->worldZ : 0;

    // Proper floor division
    int chunkX = FloorDiv(wx, CHUNK_SIZE);
    int chunkZ = FloorDiv(wz, CHUNK_SIZE);

    int relChunkX = chunkX - centerChunkX + 1;
    int relChunkZ = chunkZ - centerChunkZ + 1;

    if (relChunkX < 0 || relChunkX >= 3 || relChunkZ < 0 || relChunkZ >= 3)
        return NULL;

    Chunk* chunk = pState->renderChunks[relChunkZ][relChunkX];
    if (!chunk) return NULL;

    int localX = wx - chunk->worldX * CHUNK_SIZE;
    int localZ = wz - chunk->worldZ * CHUNK_SIZE;

    if (localX < 0 || localX >= CHUNK_SIZE ||
        localZ < 0 || localZ >= CHUNK_SIZE)
        return NULL;

    return Chunk_GetBlock(chunk, localX, wy, localZ);
}

bool LocalCache_BlockSolid(GameState* pState, int wx, int wy, int wz)
{
    Block* block = LocalCache_GetBlock(pState, wx, wy, wz);
    return block && block->blockId != BLOCK_AIR;
}

void RenderVisibleChunksNew(GameState* pState, Matrix4x4 view)
{
    for (int cz = 0; cz < 3; ++cz) {
        for (int cx = 0; cx < 3; ++cx) {
            Chunk* chunk = pState->renderChunks[cz][cx];
            if (!chunk || !chunk->mesh) continue;

            int baseX = chunk->worldX * CHUNK_SIZE;
            int baseZ = chunk->worldZ * CHUNK_SIZE;

            for (size_t i = 0; i < chunk->mesh->count; ++i) {
                Quad* q = &chunk->mesh->quads[i];

                float px = baseX + q->x + q->dx * 0.5f;
                float py = q->y + q->dy * 0.5f;
                float pz = baseZ + q->z + q->dz * 0.5f;

                float sx = (q->dx > 0) ? q->dx : 1.0f;
                float sy = (q->dy > 0) ? q->dy : 1.0f;
                float sz = (q->dz > 0) ? q->dz : 1.0f;

                Matrix4x4 model = MatrixMultiply(
                    TranslationMatrix(px, py, pz),
                    ScalingMatrix(sx, sy, sz)
                );

                Vector3 worldPos = { baseX + q->x, q->y, baseZ + q->z };

                DrawQuad(pState, model, view, pState->projection,
                    pState->textures[q->blockId],
                    q->face,
                    q->blockId,
                    (Vector3) {
                    baseX + q->x, q->y, baseZ + q->z
                },
                    q->dx, q->dy, q->dz);
            }
        }
    }
}

void RenderVisibleChunksOld(GameState* pState, Matrix4x4 view)
{
    for (int cz = 0; cz < 3; ++cz) {
        for (int cx = 0; cx < 3; ++cx) {
            Chunk* chunk = pState->renderChunks[cz][cx];
            if (!chunk) continue;

            int baseX = chunk->worldX * CHUNK_SIZE;
            int baseZ = chunk->worldZ * CHUNK_SIZE;

            for (int y = 0; y < CHUNK_HEIGHT; ++y) {
                for (int z = 0; z < CHUNK_SIZE; ++z) {
                    for (int x = 0; x < CHUNK_SIZE; ++x) {
                        int wx = baseX + x;
                        int wy = y;
                        int wz = baseZ + z;

                        Block* block = Chunk_GetBlock(chunk, x, y, z);
                        if (block->blockId == BLOCK_AIR)
                            continue;

                        // --- Face culling using helper ---
                        int visibleFaces = 0;

                        if (block->blockId == BLOCK_LEAVES)
                        {
                            visibleFaces = 0xFFFFFFFF;
                        }
                        else {
                            if (pState->advancedFaceCulling)
                            {
                                Block* currentBlock = block;
                                BOOL currentTransparent = Block_IsTransparentBlockId(currentBlock->blockId);

                                // Neighbor test helper
#define CHECK_FACE(dx, dy, dz, faceBit)                                                     \
                            {                                                                                           \
                                Block* neighbor = LocalCache_GetBlock(pState, wx + dx, wy + dy, wz + dz);   \
                                BOOL neighborTransparent = neighbor ? Block_IsTransparentBlockId(neighbor->blockId) : TRUE;    \
                                if (!neighbor || neighbor->blockId == BLOCK_AIR || currentTransparent != neighborTransparent) \
                                    visibleFaces |= (1 << faceBit);                                                     \
                            }

                                CHECK_FACE(+1, 0, 0, 0); // +X
                                CHECK_FACE(-1, 0, 0, 1); // -X
                                CHECK_FACE(0, +1, 0, 2); // +Y
                                CHECK_FACE(0, -1, 0, 3); // -Y
                                CHECK_FACE(0, 0, +1, 4); // +Z
                                CHECK_FACE(0, 0, -1, 5); // -Z

#undef CHECK_FACE
                            }
                            else {
                                if (!LocalCache_BlockSolid(pState, wx + 1, wy, wz)) visibleFaces |= (1 << 0); // +X
                                if (!LocalCache_BlockSolid(pState, wx - 1, wy, wz)) visibleFaces |= (1 << 1); // -X
                                if (!LocalCache_BlockSolid(pState, wx, wy + 1, wz)) visibleFaces |= (1 << 2); // +Y
                                if (!LocalCache_BlockSolid(pState, wx, wy - 1, wz)) visibleFaces |= (1 << 3); // -Y
                                if (!LocalCache_BlockSolid(pState, wx, wy, wz + 1)) visibleFaces |= (1 << 4); // +Z
                                if (!LocalCache_BlockSolid(pState, wx, wy, wz - 1)) visibleFaces |= (1 << 5); // -Z
                            }
                        }

                        if (visibleFaces == 0) continue;

                        // --- Frustum culling ---
                        Vector4 center = { wx + 0.5f, wy + 0.5f, wz + 0.5f, 1.0f };
                        Vector4 clip = MultiplyMatrixVector(pState->projection, MultiplyMatrixVector(view, center));
                        if (fabsf(clip.w) < 1e-6f) continue;
                        float invW = 1.0f / clip.w;
                        float cx = clip.x * invW, cy = clip.y * invW, cz = clip.z * invW;

                        // --- Transform and draw ---
                        Matrix4x4 S = ScalingMatrix(1.0f, 1.0f, 1.0f);
                        Matrix4x4 T = TranslationMatrix(wx + 0.5f, wy + 0.5f, wz + 0.5f);
                        Matrix4x4 model = MatrixMultiply(T, S);

                        DrawCube(
                            pState,
                            model,
                            view,
                            pState->projection,
                            block,
                            visibleFaces,
                            (Vector3) {
                            wx, wy, wz
                        }
                        );
                    }
                }
            }
        }
    }
}

void RenderVisibleChunks(GameState* pState, Matrix4x4 view)
{
    if (pState->greedyMeshRender)
    {
        RenderVisibleChunksNew(pState, view);
    }
    else
    {
        RenderVisibleChunksOld(pState, view);
    }
}

/* --- GREEDY MESHING --------------------------------------------------------*/
ChunkMesh GreedyMeshChunk(Chunk* chunk, Chunk* neighbors[6]) {
    ChunkMesh mesh;
    mesh.count = 0;
    mesh.capacity = INITIAL_QUADS_CAPACITY;
    mesh.quads = malloc(sizeof(Quad) * mesh.capacity);
    if (!mesh.quads) abort(); // Bail out on memory allocation failure

    const int chunkDims[3] = { CHUNK_SIZE, CHUNK_HEIGHT, CHUNK_SIZE };
    uint8_t* visibilityMask = NULL;
    uint8_t* materialIds = NULL;
    int originCoords[3];

    // Sweep through each axis to determine exposed faces
    for (Axis primaryAxis = AXIS_X; primaryAxis <= AXIS_Z; ++primaryAxis) {
        Axis axisU = (primaryAxis + 1) % 3;
        Axis axisV = (primaryAxis + 2) % 3;
        int planeSize = chunkDims[axisU] * chunkDims[axisV];

        visibilityMask = calloc(planeSize, 1);
        materialIds = calloc(planeSize, 1);

        // Iterate through the slices on the current axis
        for (int sliceIndex = -1; sliceIndex < chunkDims[primaryAxis]; ++sliceIndex) {
            memset(visibilityMask, 0, planeSize);

            // Generate the visibility mask and material IDs for this slice
            for (int vCoord = 0; vCoord < chunkDims[axisV]; ++vCoord) {
                for (int uCoord = 0; uCoord < chunkDims[axisU]; ++uCoord) {
                    int coordA[3] = { 0 }, coordB[3] = { 0 };
                    coordA[primaryAxis] = sliceIndex;
                    coordB[primaryAxis] = sliceIndex + 1;
                    coordA[axisU] = coordB[axisU] = uCoord;
                    coordA[axisV] = coordB[axisV] = vCoord;

                    Block blockA = GetBlockWithNeighbors(chunk, neighbors, coordA[0], coordA[1], coordA[2]);
                    Block blockB = GetBlockWithNeighbors(chunk, neighbors, coordB[0], coordB[1], coordB[2]);

                    bool solidA = blockA.blockId != BLOCK_AIR;
                    bool solidB = blockB.blockId != BLOCK_AIR;

                    if (solidA == solidB) continue; // Skip if both are solid or both are transparent

                    int maskIndex = uCoord + vCoord * chunkDims[axisU];
                    visibilityMask[maskIndex] = 1;
                    materialIds[maskIndex] = solidA ? blockA.blockId : blockB.blockId;
                }
            }

            // Greedily merge quads in the mask
            for (int vCoord = 0; vCoord < chunkDims[axisV]; ++vCoord) {
                for (int uCoord = 0; uCoord < chunkDims[axisU]; ) {
                    int maskIndex = uCoord + vCoord * chunkDims[axisU];
                    if (!visibilityMask[maskIndex]) {
                        ++uCoord;
                        continue;
                    }

                    // Calculate maximum width of the current quad
                    int quadWidth = 1;
                    while (uCoord + quadWidth < chunkDims[axisU] &&
                        visibilityMask[maskIndex + quadWidth] &&
                        materialIds[maskIndex + quadWidth] == materialIds[maskIndex]) {
                        ++quadWidth;
                    }

                    // Calculate maximum height of the current quad
                    int quadHeight = 1;
                    bool stopExpanding = false;
                    while (vCoord + quadHeight < chunkDims[axisV]) {
                        stopExpanding = false;
                        for (int offsetU = 0; offsetU < quadWidth; ++offsetU) {
                            int index = (uCoord + offsetU) + (vCoord + quadHeight) * chunkDims[axisU];
                            if (!visibilityMask[index] || materialIds[index] != materialIds[maskIndex]) {
                                stopExpanding = true;
                                break;
                            }
                        }
                        if (stopExpanding) break;
                        ++quadHeight;
                    }

                    // Determine origin coordinates of the quad in 3D space
                    originCoords[axisU] = uCoord;
                    originCoords[axisV] = vCoord;
                    bool isFrontFaceSolid = (
                        (sliceIndex + 1 >= 0 && sliceIndex + 1 < chunkDims[primaryAxis])
                        ? Chunk_GetBlock(chunk,
                            (primaryAxis == AXIS_X ? sliceIndex + 1 : originCoords[0]),
                            (primaryAxis == AXIS_Y ? sliceIndex + 1 : originCoords[1]),
                            (primaryAxis == AXIS_Z ? sliceIndex + 1 : originCoords[2]))->blockId
                        : BLOCK_AIR
                        ) != BLOCK_AIR;
                    originCoords[primaryAxis] = sliceIndex + (isFrontFaceSolid ? 1 : 0);

                    int x0 = originCoords[0];
                    int y0 = originCoords[1];
                    int z0 = originCoords[2];

                    // Compute the size of the quad based on primary axis
                    int dx = 1, dy = 1, dz = 1;
                    if (primaryAxis == AXIS_X) {
                        dy = quadWidth;
                        dz = quadHeight;
                    }
                    else if (primaryAxis == AXIS_Y) {
                        dx = quadHeight;
                        dz = quadWidth;
                    }
                    else if (primaryAxis == AXIS_Z) {
                        dx = quadWidth;
                        dy = quadHeight;
                    }

                    // Determine which face index this quad corresponds to
                    FaceDirection face;
                    if (primaryAxis == AXIS_Y) {
                        face = isFrontFaceSolid ? FACE_NEG_Y : FACE_POS_Y;
                    }
                    else if (primaryAxis == AXIS_X) {
                        face = isFrontFaceSolid ? FACE_NEG_X : FACE_POS_X;
                    }
                    else {
                        face = isFrontFaceSolid ? FACE_NEG_Z : FACE_POS_Z;
                    }

                    // Emit the finalized quad
                    EmitQuad(&mesh, x0, y0, z0, dx, dy, dz, face, materialIds[maskIndex]);

                    // Clear merged cells in the mask to avoid reprocessing
                    for (int offsetV = 0; offsetV < quadHeight; ++offsetV) {
                        for (int offsetU = 0; offsetU < quadWidth; ++offsetU) {
                            visibilityMask[(uCoord + offsetU) + (vCoord + offsetV) * chunkDims[axisU]] = 0;
                        }
                    }

                    uCoord += quadWidth;
                }
            }
        }

        free(visibilityMask);
        free(materialIds);
    }

    return mesh;
}


void EmitQuad(ChunkMesh* mesh,
    int x, int y, int z,
    int dx, int dy, int dz,
    int face, uint8_t blockId)
{
    if (mesh->count + 1 > mesh->capacity) {
        // double capacity
        size_t newCap = mesh->capacity * 2;
        Quad* p = (Quad*)realloc(mesh->quads, sizeof(Quad) * newCap);
        if (!p) abort();  // OOM — choose your own error handling
        mesh->quads = p;
        mesh->capacity = newCap;
    }
    mesh->quads[mesh->count++] = (Quad){ x, y, z, dx, dy, dz, face, blockId };
}


/* --- GUI -------------------------------------------------------------------*/
void DrawCrosshair(HDC hdc, RECT* rcClient)
{
    int x = (RECTWIDTH(*rcClient) - 16) / 2;
    int y = (RECTHEIGHT(*rcClient) - 16) / 2;

    int oldMode = SetROP2(hdc, R2_NOT);

    LOGBRUSH lb = { 0 };
    lb.lbStyle = BS_SOLID;
    lb.lbColor = RGB(255, 255, 255); // Color is ignored in R2_NOT

    HPEN hPen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_FLAT, 2, &lb, 0, NULL);
    HPEN hPrevPen = SelectObject(hdc, hPen);
    MoveToEx(hdc, x + 8, y, NULL);
    LineTo(hdc, x + 8, y + 16);
    MoveToEx(hdc, x, y + 8, NULL);
    LineTo(hdc, x + 16, y + 8);
    SelectObject(hdc, hPrevPen);

    SetROP2(hdc, oldMode);
}

void DrawGUI(GameState* pState)
{
    RECT rc = { 0 };
    rc.right = pState->screenWidth;
    rc.bottom = pState->screenHeight;

    InflateRect(&rc, -64, -64);
    Rectangle(pState->backbuffer.hdc, rc.left, rc.top, rc.right, rc.bottom);
}

#endif  /* RENDER */

#endif
