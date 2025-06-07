#include "pch.h"
#include "CppUnitTest.h"
extern "C" {
#include "../mathlib/mathlib.h"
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
            Matrix4x4 rot = RotationY(3.14159265f / 2.0f);
            Vector3 r = TransformVertex(v, rot);
            Assert::IsTrue(FloatEqual(r.x, 0.0f));
            Assert::IsTrue(FloatEqual(r.z, -1.0f));
        }
    };
}
