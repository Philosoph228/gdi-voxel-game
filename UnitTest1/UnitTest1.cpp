#include "pch.h"
#include "CppUnitTest.h"

extern "C" {
    #define _USE_MATH_DEFINES
    #include "math.h"
    #include "../wincraft.h"
}

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace UnitTest1
{
    TEST_CLASS(UnitTest1)
    {
    public:

        const float EPSILON = 1e-5f;

        bool FloatEqual(float a, float b) {
            return fabsf(a - b) < EPSILON;
        }

        bool VectorEqual(Vector3 a, Vector3 b) {
            return FloatEqual(a.x, b.x) && FloatEqual(a.y, b.y) && FloatEqual(a.z, b.z);
        }

        bool Vector2Equal(Vector2 a, Vector2 b) {
            return FloatEqual(a.x, b.x) && FloatEqual(a.y, b.y);
        }

        TEST_METHOD(IsInsideClipPlane_BasicTests)
        {
            Vector4 v1 = { 0.0f, 0.0f, 0.0f, 1.0f };

            Assert::IsTrue(IsInsideClipPlane(&v1, PLANE_LEFT));
            Assert::IsTrue(IsInsideClipPlane(&v1, PLANE_RIGHT));
            Assert::IsTrue(IsInsideClipPlane(&v1, PLANE_BOTTOM));
            Assert::IsTrue(IsInsideClipPlane(&v1, PLANE_TOP));
            Assert::IsTrue(IsInsideClipPlane(&v1, PLANE_NEAR));
            Assert::IsTrue(IsInsideClipPlane(&v1, PLANE_FAR));

            Vector4 v2 = { -2.0f, 0.0f, 0.0f, 1.0f };
            Assert::IsFalse(IsInsideClipPlane(&v2, PLANE_LEFT));
        }

        TEST_METHOD(IntersectT_LeftPlane)
        {
            Vector4 a = { -2.0f, 0.0f, 0.0f, 1.0f }; // outside
            Vector4 b = { 0.0f, 0.0f, 0.0f, 1.0f };  // inside

            float t = IntersectT(&a, &b, PLANE_LEFT);
            Assert::IsTrue(t > 0.0f && t < 1.0f);
        }

        TEST_METHOD(InterpolateVertex_CheckUVs)
        {
            VertexOut a = {}, b = {};
            a.clipPos = { -2, 0, 0, 1 };
            b.clipPos = { 2, 0, 0, 1 };
            a.uv = { 0.0f, 0.0f };
            b.uv = { 1.0f, 1.0f };

            float t = 0.5f;
            VertexOut mid = InterpolateVertex(&a, &b, t);
            Assert::IsTrue(Vector2Equal(mid.uv, { 0.5f, 0.5f }));
        }

        TEST_METHOD(ClipTriangleAgainstFrustum_NoClipping)
        {
            VertexOut inTri[3];
            inTri[0].clipPos = Vector4{ -0.5f, -0.5f, -1.0f, 1.0f }; inTri[0].uv = { 0, 0    }; inTri[0].invW = 1.0f;
            inTri[1].clipPos = Vector4{ +0.5f, -0.5f, -1.0f, 1.0f }; inTri[1].uv = { 1, 0    }; inTri[1].invW = 1.0f;
            inTri[2].clipPos = Vector4{  0.0f, +0.5f, -1.0f, 1.0f }; inTri[2].uv = { 0.5f, 1 }; inTri[2].invW = 1.0f;

            VertexOut outTris[10]; // max 10 output vertices
            int outCount = ClipTriangleAgainstFrustum(inTri, outTris);

            Assert::AreEqual(3, outCount, L"Expected 1 triangle (3 vertices)");

            // Optionally verify that the resulting vertices are approximately equal
            for (int i = 0; i < 3; ++i)
            {
                Assert::IsTrue(fabsf(outTris[i].clipPos.x - inTri[i].clipPos.x) < 1e-5f);
                Assert::IsTrue(fabsf(outTris[i].clipPos.y - inTri[i].clipPos.y) < 1e-5f);
                Assert::IsTrue(fabsf(outTris[i].clipPos.z - inTri[i].clipPos.z) < 1e-5f);
                Assert::IsTrue(fabsf(outTris[i].clipPos.w - inTri[i].clipPos.w) < 1e-5f);
            }
        }

        TEST_METHOD(ClipPolygonAgainstPlane_SimpleCut)
        {
            VertexOut inVerts[3];
            inVerts[0].clipPos = Vector4{ -2.0f,  0.0f, 0.0f, 1.0f }; inVerts[0].uv = { 0, 0 }; // outside left
            inVerts[1].clipPos = Vector4{  0.0f,  1.0f, 0.0f, 1.0f }; inVerts[1].uv = { 0, 1 };
            inVerts[2].clipPos = Vector4{  0.0f, -1.0f, 0.0f, 1.0f }; inVerts[2].uv = { 1, 0 };

            VertexOut outVerts[10];
            int outCount;

            ClipPolygonAgainstPlane(inVerts, 3, PLANE_LEFT, outVerts, &outCount);
            Assert::AreEqual(4, outCount); // Should be a quad

            int clippedCount = 0;
            for (int i = 0; i < outCount; ++i)
            {
                if (FloatEqual(outVerts[i].clipPos.x, -1.0f))
                    ++clippedCount;
            }

            Assert::AreEqual(2, clippedCount); // Should have exactly 2 vertices at the left clip boundary
        }

        TEST_METHOD(ClipTriangleAgainstFrustum_TrivialInside)
        {
            VertexOut tri[3];
            tri[0].clipPos = Vector4{ -0.5f, -0.5f, 0.0f, 1.0f }; tri[0].uv = { 0, 0 }; // outside left
            tri[1].clipPos = Vector4{  0.5f, -0.5f, 0.0f, 1.0f }; tri[1].uv = { 1, 0 };
            tri[2].clipPos = Vector4{  0.0f,  0.5f, 0.0f, 1.0f }; tri[2].uv = { 0.5f, 1 };

            VertexOut clipped[10];
            int count = ClipTriangleAgainstFrustum(tri, clipped);
            Assert::AreEqual(3, count); // Fully inside
        }

        TEST_METHOD(ClipTriangleAgainstFrustum_PartiallyOutside)
        {
            VertexOut tri[3];
            tri[0].clipPos = Vector4{ -2.0f,  0.0f, 0.0f, 1.0f }; tri[0].uv = { 0, 0 }; // outside left
            tri[1].clipPos = Vector4{  0.0f,  1.0f, 0.0f, 1.0f }; tri[1].uv = { 0, 1 };
            tri[2].clipPos = Vector4{  0.0f, -1.0f, 0.0f, 1.0f }; tri[2].uv = { 1, 0 };

            VertexOut clipped[10];
            int count = ClipTriangleAgainstFrustum(tri, clipped);
            Assert::IsTrue(count >= 3); // Clipped polygon remains
        }

        TEST_METHOD(ClipTriangleAgainstFrustum_CompletelyOutside)
        {
            VertexOut tri[3];
            tri[0].clipPos = Vector4{ -5.0f,  0.0f, 0.0f, 1.0f }; tri[0].uv = { 0, 0 }; // outside left
            tri[1].clipPos = Vector4{ -6.0f,  1.0f, 0.0f, 1.0f }; tri[1].uv = { 0, 1 };
            tri[2].clipPos = Vector4{ -7.0f, -1.0f, 0.0f, 1.0f }; tri[2].uv = { 1, 0 };

            VertexOut clipped[10];
            int count = ClipTriangleAgainstFrustum(tri, clipped);
            Assert::AreEqual(0, count); // Fully culled
        }

        TEST_METHOD(InterpolateUV_CenterTest)
        {
            Vector2 uvs[3] = { {0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f} };
            float invWs[3] = { 1.0f, 1.0f, 1.0f };
            Barycentric bary = { 1.0f / 3, 1.0f / 3, 1.0f / 3 };

            Vector2 result = InterpolateUV(uvs, invWs, &bary);
            Assert::IsTrue(FloatEqual(result.x, 1.0f / 3));
            Assert::IsTrue(FloatEqual(result.y, 1.0f / 3));
        }

        TEST_METHOD(InterpolateUV_PerspectiveBiasTest)
        {
            Vector2 uvs[3] = { {0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f} };
            float invWs[3] = { 2.0f, 1.0f, 1.0f };
            Barycentric bary = { 0.5f, 0.25f, 0.25f };

            Vector2 result = InterpolateUV(uvs, invWs, &bary);

            // Expect closer to vertex 0's UV (0,0)
            Assert::IsTrue(result.x < 0.25f);
            Assert::IsTrue(result.y < 0.25f);
        }

        TEST_METHOD(CrossProductTest)
        {
            Vector3 a = { 1, 0, 0 };
            Vector3 b = { 0, 1, 0 };
            Vector3 r = CrossProduct(a, b);
            Assert::IsTrue(VectorEqual(r, Vector3 { 0, 0, 1 }));
        }

        TEST_METHOD(DotProductTest)
        {
            Vector3 a = { 1, 0, 0 };
            Vector3 b = { 0, 1, 0 };
            float dot = DotProduct(a, b);
            Assert::IsTrue(FloatEqual(dot, 0.0f));
        }

        TEST_METHOD(NormalizeTest)
        {
            Vector3 v = { 0, 3, 4 };
            Vector3 n = Normalize(v);
            float len = VectorLength(n);
            Assert::IsTrue(FloatEqual(len, 1.0f));
        }

        TEST_METHOD(SubtractTest)
        {
            Vector3 a = { 3, 4, 5 };
            Vector3 b = { 1, 2, 3 };
            Vector3 r = Subtract(a, b);
            Assert::IsTrue(VectorEqual(r, Vector3 { 2, 2, 2 }));
        }

        TEST_METHOD(VectorLengthTest)
        {
            Vector3 v = { 3, 4, 0 };
            float len = VectorLength(v);
            Assert::IsTrue(FloatEqual(len, 5.0f));
        }

        TEST_METHOD(ComputeNormalTest)
        {
            Vector3 a = { 0, 0, 0 };
            Vector3 b = { 1, 0, 0 };
            Vector3 c = { 0, 1, 0 };
            Vector3 n = ComputeNormal(a, b, c);
            Assert::IsTrue(VectorEqual(n, Vector3 { 0, 0, 1 }));
        }

        TEST_METHOD(MatrixMultiplyTest)
        {
            Matrix4x4 identity = IdentityMatrix();
            Matrix4x4 t = TranslationMatrix(1, 2, 3);
            Matrix4x4 result = MatrixMultiply(identity, t);
            Assert::IsTrue(FloatEqual(result.m[0][3], 1.0f));
            Assert::IsTrue(FloatEqual(result.m[1][3], 2.0f));
            Assert::IsTrue(FloatEqual(result.m[2][3], 3.0f));
        }

        TEST_METHOD(MultiplyMatrixVectorTest)
        {
            Matrix4x4 id = IdentityMatrix();
            Vector4 v = { 1, 2, 3, 1 };
            Vector4 r = MultiplyMatrixVector(id, v);
            Assert::IsTrue(FloatEqual(r.x, 1.0f));
            Assert::IsTrue(FloatEqual(r.y, 2.0f));
            Assert::IsTrue(FloatEqual(r.z, 3.0f));
            Assert::IsTrue(FloatEqual(r.w, 1.0f));
        }

        TEST_METHOD(RotationYTest)
        {
            Vector3 v = { 1, 0, 0 };
            Matrix4x4 rot = RotationY((float)M_PI / 2.0f);
            Vector3 r = TransformVertex(v, rot);
            Assert::IsTrue(FloatEqual(r.x, 0.0f));
            Assert::IsTrue(FloatEqual(r.z, -1.0f));
        }


    };

    TEST_CLASS(QuaternionTests)
    {
    public:
        const float EPSILON = 1e-5f;

        bool FloatEqual(float a, float b) {
            return fabsf(a - b) < EPSILON;
        }

        bool VectorEqual(Vector3 a, Vector3 b) {
            return FloatEqual(a.x, b.x) && FloatEqual(a.y, b.y) && FloatEqual(a.z, b.z);
        }

        bool MatrixEqual(Matrix4x4 a, Matrix4x4 b) {
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 4; ++j) {
                    if (!FloatEqual(a.m[i][j], b.m[i][j])) return false;
                }
            }
            return true;
        }

        // Helper to multiply two 4x4 matrices (row-major) if needed:
        Matrix4x4 MultiplyMat(const Matrix4x4& A, const Matrix4x4& B) {
            Matrix4x4 R = { 0 };
            for (int row = 0; row < 4; ++row) {
                for (int col = 0; col < 4; ++col) {
                    float sum = 0.0f;
                    for (int k = 0; k < 4; ++k) {
                        sum += A.m[row][k] * B.m[k][col];
                    }
                    R.m[row][col] = sum;
                }
            }
            return R;
        }

        // Identity matrix for comparison
        Matrix4x4 IdentityMat() {
            Matrix4x4 I = { 0 };
            for (int i = 0; i < 4; ++i) I.m[i][i] = 1.0f;
            return I;
        }

        TEST_METHOD(QuaternionIdentity_RotateVector)
        {
            // Quaternion identity should not change the vector
            Quaternion q = Quaternion_Identity();
            Vector3 v = { 1.23f, -4.56f, 7.89f };
            Vector3 r = Quaternion_RotateVector(q, v);
            Assert::IsTrue(VectorEqual(v, r), L"Identity quaternion should leave vector unchanged");
        }

        TEST_METHOD(Quaternion_FromAxisAngle_Rotation90deg)
        {
            // Rotate (0,0,1) around Y by +90° -> should become (1,0,0)
            float halfPi = (float)(M_PI / 2.0);
            Quaternion q = Quaternion_FromAxisAngle(Vector3 { 0, 1, 0 }, halfPi);
            Vector3 v = { 0, 0, 1 };
            Vector3 r = Quaternion_RotateVector(q, v);
            // Expect (1, 0, ~0)
            Assert::IsTrue(FloatEqual(r.x, 1.0f), L"X component should be ~1");
            Assert::IsTrue(FloatEqual(r.y, 0.0f), L"Y component should be ~0");
            Assert::IsTrue(FloatEqual(r.z, 0.0f), L"Z component should be ~0");
        }

        TEST_METHOD(Quaternion_Normalize_LengthOne)
        {
            // Normalize a non-unit quaternion
            Quaternion q = { 2.0f, -3.0f, 4.0f, -1.0f };
            Quaternion qn = Quaternion_Normalize(q);
            float lenSq = qn.x * qn.x + qn.y * qn.y + qn.z * qn.z + qn.w * qn.w;
            Assert::IsTrue(FloatEqual(lenSq, 1.0f), L"Normalized quaternion should have length 1");
        }

        TEST_METHOD(Quaternion_Mul_ComposeRotations)
        {
            // Compose two 90° yaw rotations around Y: total 180° yaw
            float halfPi = (float)(M_PI / 2.0);
            Quaternion q1 = Quaternion_FromAxisAngle(Vector3 { 0, 1, 0 }, halfPi);
            Quaternion q2 = Quaternion_FromAxisAngle(Vector3 { 0, 1, 0 }, halfPi);
            Quaternion q12 = Quaternion_Mul(q2, q1); // apply q1 then q2
            // Apply to forward (0,0,1): after 180° yaw should be (0,0,-1)
            Vector3 v = { 0, 0, 1 };
            Vector3 r = Quaternion_RotateVector(q12, v);
            Assert::IsTrue(FloatEqual(r.x, 0.0f), L"After 180° yaw, x ~ 0");
            Assert::IsTrue(FloatEqual(r.y, 0.0f), L"After 180° yaw, y ~ 0");
            Assert::IsTrue(FloatEqual(r.z, -1.0f), L"After 180° yaw, z ~ -1");
        }

        TEST_METHOD(Quaternion_RotateVector_ArbitraryAxis)
        {
            // Rotate (1,0,0) around Z by 180° -> (-1,0,0)
            float pi = (float)M_PI;
            Quaternion q = Quaternion_FromAxisAngle(Vector3 { 0, 0, 1 }, pi);
            Vector3 v = { 1, 0, 0 };
            Vector3 r = Quaternion_RotateVector(q, v);
            Assert::IsTrue(FloatEqual(r.x, -1.0f), L"X should be ~-1");
            Assert::IsTrue(FloatEqual(r.y, 0.0f), L"Y should be ~0");
            Assert::IsTrue(FloatEqual(r.z, 0.0f), L"Z should be ~0");
        }

        TEST_METHOD(RotationMatrixFromQuaternion_Consistency)
        {
            // For a rotation quaternion q, rotating v by quaternion vs multiplying by rotation matrix should match.
            // Test: yaw 45° around Y, pitch 30° around X (after yaw).
            float yaw = (float)(M_PI / 4.0);
            float pitch = (float)(M_PI / 6.0);
            // Build quaternion: yaw then pitch
            Quaternion qYaw = Quaternion_FromAxisAngle(Vector3 { 0, 1, 0 }, yaw);
            Vector3 rightAfterYaw = Quaternion_RotateVector(qYaw, Vector3 { 1, 0, 0 });
            Quaternion qPitch = Quaternion_FromAxisAngle(rightAfterYaw, pitch);
            Quaternion q = Quaternion_Mul(qPitch, qYaw);
            q = Quaternion_Normalize(q);
            // Build rotation matrix from quaternion
            Matrix4x4 m = RotationMatrixFromQuaternion(q);
            // Test on several vectors
            Vector3 testVecs[] = {
                {1,0,0},
                {0,1,0},
                {0,0,1},
                {1,2,3}
            };
            for (auto& v : testVecs) {
                // Rotate via quaternion:
                Vector3 rq = Quaternion_RotateVector(q, v);
                // Rotate via matrix: use TransformVertex (assumes TransformVertex treats rotation properly)
                Vector3 rm = TransformVertex(v, m);
                Assert::IsTrue(VectorEqual(rq, rm), L"Quaternion vs matrix rotation should match");
            }
        }

        TEST_METHOD(Quaternion_FromEulerYX_CorrectForward)
        {
            // Quaternion_FromEulerYX builds orientation from yaw (Y) then pitch (X), no roll.
            // Base forward is (0,0,1). After yaw=90°, pitch=0, forward should be (1,0,0).
            float yaw = (float)(M_PI / 2.0);
            float pitch = 0.0f;
            Quaternion q = Quaternion_FromEulerYX(yaw, pitch);
            Vector3 fwd = Quaternion_RotateVector(q, Vector3 { 0, 0, 1 });
            Assert::IsTrue(FloatEqual(fwd.x, 1.0f), L"Yaw 90° should point forward->(1,0,0)");
            Assert::IsTrue(FloatEqual(fwd.y, 0.0f), L"Forward Y should be 0");
            Assert::IsTrue(FloatEqual(fwd.z, 0.0f), L"Forward Z should be 0");

            // Now test pitch only: yaw=0, pitch=90° -> forward should be (0,1,0)
            yaw = 0.0f;
            pitch = (float)(M_PI / 2.0);
            q = Quaternion_FromEulerYX(yaw, pitch);
            fwd = Quaternion_RotateVector(q, Vector3 { 0, 0, 1 });
            Assert::IsTrue(FloatEqual(fwd.x, 0.0f), L"Pitch 90°: X ~ 0");
            Assert::IsTrue(FloatEqual(fwd.y, 1.0f), L"Pitch 90°: Y ~ 1");
            Assert::IsTrue(FloatEqual(fwd.z, 0.0f), L"Pitch 90°: Z ~ 0");
        }

        TEST_METHOD(RotationMatrixFromQuaternionInverse_InverseOfRotation)
        {
            // For a quaternion q, M = RotationMatrixFromQuaternion(q), Minv = RotationMatrixFromQuaternionInverse(q)
            // Then M * Minv ≈ I, and rotating a vector by q then applying Minv should return original.
            // Build a random rotation: yaw=30°, pitch=45°
            float yaw = (float)(M_PI / 6.0);
            float pitch = (float)(M_PI / 4.0);
            Quaternion qYaw = Quaternion_FromAxisAngle(Vector3 { 0, 1, 0 }, yaw);
            Vector3 rightAfterYaw = Quaternion_RotateVector(qYaw, Vector3 { 1, 0, 0 });
            Quaternion qPitch = Quaternion_FromAxisAngle(rightAfterYaw, pitch);
            Quaternion q = Quaternion_Mul(qPitch, qYaw);
            q = Quaternion_Normalize(q);

            Matrix4x4 M = RotationMatrixFromQuaternion(q);
            Matrix4x4 Minv = RotationMatrixFromQuaternionInverse(q);
            Matrix4x4 I = MultiplyMat(M, Minv);
            Matrix4x4 Id = IdentityMat();
            Assert::IsTrue(MatrixEqual(I, Id), L"Rotation matrix * its inverse should be identity");

            // Test on a vector
            Vector3 v = { 5.0f, -3.0f, 2.0f };
            // Rotate by quaternion, then apply inverse matrix
            Vector3 r1 = Quaternion_RotateVector(q, v);
            Vector3 r2 = TransformVertex(r1, Minv);
            Assert::IsTrue(VectorEqual(v, r2), L"Applying rotation then inverse should return original");
        }

        TEST_METHOD(Quaternion_FromMatrix_RoundTrip)
        {
            // Build a quaternion: yaw + pitch
            float yaw = (float)(M_PI / 3.0);   // 60°
            float pitch = (float)(M_PI / 8.0); // 22.5°

            // Construct original quaternion
            Quaternion qYaw = Quaternion_FromAxisAngle(Vector3{ 0, 1, 0 }, yaw);
            Vector3 rightAfterYaw = Quaternion_RotateVector(qYaw, Vector3{ 1, 0, 0 });
            Quaternion qPitch = Quaternion_FromAxisAngle(rightAfterYaw, pitch);
            Quaternion q = Quaternion_Normalize(Quaternion_Mul(qPitch, qYaw));

            // Create rotation matrix
            Matrix4x4 M = RotationMatrixFromQuaternion(q);

            // Convert matrix back to quaternion
            Quaternion q2 = Quaternion_Normalize(Quaternion_FromMatrix(M));

            // Compare by rotating a test vector
            Vector3 testVec = { 1.0f, 2.0f, 3.0f };
            Vector3 r1 = Quaternion_RotateVector(q, testVec);
            Vector3 r2 = Quaternion_RotateVector(q2, testVec);

            // Allow a small epsilon error margin
            float epsilon = 1e-5f;
            bool close = fabsf(r1.x - r2.x) < epsilon &&
                fabsf(r1.y - r2.y) < epsilon &&
                fabsf(r1.z - r2.z) < epsilon;

            Logger::WriteMessage(L"Original quaternion:");
            std::wstring qStr = std::to_wstring(q.x) + L"," + std::to_wstring(q.y) + L"," + std::to_wstring(q.z) + L"," + std::to_wstring(q.w);
            Logger::WriteMessage(qStr.c_str());

            Logger::WriteMessage(L"Extracted quaternion:");
            std::wstring q2Str = std::to_wstring(q2.x) + L"," + std::to_wstring(q2.y) + L"," + std::to_wstring(q2.z) + L"," + std::to_wstring(q2.w);
            Logger::WriteMessage(q2Str.c_str());

            Logger::WriteMessage(L"Rotated vectors:");
            std::wstring r1Str = std::to_wstring(r1.x) + L"," + std::to_wstring(r1.y) + L"," + std::to_wstring(r1.z);
            Logger::WriteMessage(r1Str.c_str());
            std::wstring r2Str = std::to_wstring(r2.x) + L"," + std::to_wstring(r2.y) + L"," + std::to_wstring(r2.z);
            Logger::WriteMessage(r2Str.c_str());

            Assert::IsTrue(close, L"Quaternion from matrix should rotate vector same as original quaternion");
        }
    };
}
