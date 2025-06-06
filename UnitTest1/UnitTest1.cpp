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
