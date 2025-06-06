#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <float.h>
#include <stdlib.h>
#include <assert.h>

// Константы окна и параметры куба
#define WIDTH 640
#define HEIGHT 480

// Структуры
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

typedef struct _tagObject {
    Vector3* vertexBuffer;
    Vector2* uvBuffer;
    Vector3* normalBuffer;
    int* indexBuffer;

    size_t vertexBufferCount;
    size_t uvBufferCount;
    size_t normalBufferCount;
    size_t indexBufferCount;
} Object;

static float angleX = 0.0f;
static float angleY = 0.0f;

#define RECTWIDTH(rc) ((rc).right - (rc).left)
#define RECTHEIGHT(rc) ((rc).bottom - (rc).top)

typedef struct _WindowData {
    HWND hWnd;
    HDC hdcMem;
    HBITMAP hBitmap;
    HBITMAP hPrevBitmap;
    float* zBuffer;
    void* pPixels;
    unsigned int width;
    unsigned int height;
    BYTE* dirtTexture;
    Object object;
    Vector3 cameraPos;
    Vector3 forward;
    Vector3 right;
    BOOL bMouseCaptured;
    POINT lastMousePos;
    float yaw;
    float pitch;
    Matrix4x4 projection;
} WindowData;

/******************************************************************************
 * FORWARD DECLARATIONS                                                       *
 ******************************************************************************/
#if 1
// GUI forward declarations
#if 1
int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ PWSTR pCmdLine, _In_ int nCmdShow);
BOOL RegisterSpinCubeClass(HINSTANCE hInstance);
BYTE* LoadBMP(const char* filename, int* width, int* height);
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void CALLBACK TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime);
#endif

// Color util forward declarations
#if 1
COLORREF ShadeColor(COLORREF color, float intensity);
#endif

// Math forward declarations
#if 1
Vector3 CrossProduct(Vector3 a, Vector3 b);
Vector3 Subtract(Vector3 a, Vector3 b);
float DotProduct(Vector3 a, Vector3 b);
float VectorLength(Vector3 v);
Vector3 Normalize(Vector3 v);
Vector4 MultiplyMatrixVector(Matrix4x4 m, Vector4 v);
Matrix4x4 PerspectiveMatrix(float fovRadians, float aspect, float nearPlane, float farPlane);
Vector3 Project(WindowData* pDat, Vector3 v);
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
#endif

void* GrowArray(void* array, size_t elemSize, size_t* capacity, size_t count);

// Backbuffer forward declarations
#if 1
bool CreateBackbuffer(WindowData* pDat, HWND hwnd);
bool ReinitBackbuffer(WindowData* pDat, HWND hwnd);
void CleanupBackbuffer(WindowData* pDat);
#endif

// Model loading forward declarations
#if 1
Object LoadOBJ(const char* filename);
Object InitCube();
#endif

// Rendering forward declarations
#if 1
void ClearBackbufferWithWhite(WindowData* pDat);
void ClearZBuffer(WindowData* pDat);
void DrawLine(WindowData* pDat, int x0, int y0, int x1, int y1, COLORREF color);
void DrawPixel(WindowData* pDat, int x, int y, float z, COLORREF color);
void RasterizeTriangle(WindowData* pDat, Vector3* pts, float* zvals, COLORREF color);
void RasterizeTriangleTextured(WindowData* pDat, Vector3* pts, float* invWs, Vector2* uvs, BYTE* texture, int texWidth, int texHeight);
// void DrawCube(WindowData* pDat);
void DrawTriangleStrip(WindowData* pDat);
void DrawTriangleStripWireframe(WindowData* pDat);
void DrawTriangles(WindowData* pDat, Matrix4x4 model, Matrix4x4 view, Matrix4x4 projection);
#endif

#endif

/******************************************************************************
 * GUI                                                                        *
 ******************************************************************************/

static const WCHAR g_cszClassName[] = L"{49e3530c-3647-4a9d-a970-a002fb0bac74}";

#if 1
 // WinMain
int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ PWSTR pCmdLine, _In_ int nCmdShow) {
    RegisterSpinCubeClass(hInstance);

    RECT rcWindow = { 0 };
    rcWindow.right = WIDTH;
    rcWindow.bottom = HEIGHT;
    AdjustWindowRect(&rcWindow, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hWnd = CreateWindowEx(0, g_cszClassName, g_cszClassName, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, RECTWIDTH(rcWindow), RECTHEIGHT(rcWindow),
        NULL, NULL, hInstance, NULL);

    if (!hWnd)
        return 0;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // Таймер 16 мс ~ 60 FPS
    SetTimer(hWnd, 1, 16, TimerProc);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    KillTimer(hWnd, 1);
    return (int)msg.wParam;
}

BOOL RegisterSpinCubeClass(HINSTANCE hInstance)
{
    WNDCLASSEX wcex = { 0 };
    if (!GetClassInfoEx(hInstance, g_cszClassName, &wcex))
    {
        ZeroMemory(&wcex, sizeof(WNDCLASSEX));
        wcex.cbSize = sizeof(WNDCLASSEX);
        wcex.style = CS_VREDRAW | CS_HREDRAW;
        wcex.lpfnWndProc = (WNDPROC)WndProc;
        wcex.cbWndExtra = sizeof(WindowData*);
        wcex.hInstance = hInstance;
        wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);
        wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
        wcex.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wcex.lpszClassName = g_cszClassName;
        BOOL bRegistered = RegisterClassEx(&wcex) ? TRUE : FALSE;
        return bRegistered;
    }

    return TRUE;
}

// Returns raw BGR pixel buffer (bottom-up), outputs width/height
BYTE* LoadBMP(const char* filename, int* width, int* height) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("Failed to open BMP: %s\n", filename);
        return NULL;
    }

    BITMAPFILEHEADER fileHeader;
    fread(&fileHeader, sizeof(BITMAPFILEHEADER), 1, file);

    if (fileHeader.bfType != 0x4D42) { // 'BM'
        printf("Not a BMP file: %s\n", filename);
        fclose(file);
        return NULL;
    }

    BITMAPINFOHEADER infoHeader;
    fread(&infoHeader, sizeof(BITMAPINFOHEADER), 1, file);

    if (infoHeader.biBitCount != 24 || infoHeader.biCompression != BI_RGB) {
        printf("Only uncompressed 24-bit BMPs are supported: %s\n", filename);
        fclose(file);
        return NULL;
    }

    *width = infoHeader.biWidth;
    *height = abs(infoHeader.biHeight);

    int rowSize = ((*width * 3 + 3) & ~3);  // 4-byte aligned rows
    int dataSize = rowSize * *height;

    BYTE* data = (BYTE*)malloc(dataSize);
    if (!data) {
        fclose(file);
        return NULL;
    }

    fseek(file, fileHeader.bfOffBits, SEEK_SET);
    fread(data, 1, dataSize, file);
    fclose(file);

    return data;
}

 // Главное окно и цикл сообщений
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {

    WindowData* pDat = NULL;
    if (msg == WM_CREATE)
    {
        pDat = (WindowData*)GetWindowLongPtr(hwnd, 0);
        if (!pDat)
        {
            pDat = malloc(sizeof(WindowData));
            if (!pDat)
                return FALSE;

            ZeroMemory(pDat, sizeof(WindowData));
            SetWindowLongPtr(hwnd, 0, (LONG_PTR)pDat);
        }

        {
            int w, h;
            pDat->dirtTexture = LoadBMP("bricks.bmp", &w, &h);
        }


        float fovDegrees = 70.0f;
        float fovRadians = fovDegrees * (3.1415f / 180.0f);
        float aspect = (float)WIDTH / (float)HEIGHT;
        float nearPlane = 0.1f;
        float farPlane = 1000.0f;

        pDat->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);

        pDat->cameraPos = (Vector3){ -6.0f, 6.0f, 6.0f };
        {
            Vector3 toTarget = Normalize((Vector3) {
                0.0f - pDat->cameraPos.x,
                    0.0f - pDat->cameraPos.y,
                    0.0f - pDat->cameraPos.z
            });
            pDat->pitch = asinf(toTarget.y);
            pDat->yaw = atan2f(toTarget.x, toTarget.z);
        }

        if (!CreateBackbuffer(pDat, hwnd)) {
            MessageBox(hwnd, L"Failed to create backbuffer!", L"Error", MB_ICONERROR);
            return FALSE;
        }

        pDat->object = LoadOBJ("cube.obj");

        return TRUE;
    }
    else {
        pDat = (WindowData*)GetWindowLongPtr(hwnd, 0);
    }

    switch (msg) {
    case WM_SIZE:
    {
        float fovDegrees = 70.0f;
        float fovRadians = fovDegrees * (3.1415f / 180.0f);
        float aspect = (float)pDat->width / (float)pDat->height;
        float nearPlane = 0.1f;
        float farPlane = 1000.0f;

        pDat->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);
    }
        ReinitBackbuffer(pDat, hwnd);
        return 0;

    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        pDat->bMouseCaptured = TRUE;
        pDat->lastMousePos.x = (int)(short)LOWORD(lParam);
        pDat->lastMousePos.y = (int)(short)HIWORD(lParam);
        ShowCursor(FALSE);
        return 0;

    case WM_MOUSEMOVE:
        if (pDat->bMouseCaptured) {
            int x = (int)(short)LOWORD(lParam);
            int y = (int)(short)HIWORD(lParam);

            int dx = x - pDat->lastMousePos.x;
            int dy = y - pDat->lastMousePos.y;

            float sensitivity = 0.005f;

            pDat->yaw -= dx * sensitivity;
            pDat->pitch += -dy * sensitivity; // invert Y axis if needed

            // Clamp pitch to [-89°, 89°] in radians approx. [-1.55, 1.55]
            if (pDat->pitch > 1.55f) pDat->pitch = 1.55f;
            if (pDat->pitch < -1.55f) pDat->pitch = -1.55f;

            pDat->lastMousePos.x = x;
            pDat->lastMousePos.y = y;

            InvalidateRect(hwnd, NULL, FALSE); // trigger repaint to update view
        }
        return 0;

    case WM_KEYDOWN: {
        float moveStep = 0.2f;

        if (wParam == VK_ESCAPE && pDat->bMouseCaptured) {
            ReleaseCapture();
            pDat->bMouseCaptured = FALSE;
            ShowCursor(TRUE);
            return 0;
        }

        // Always recompute forward & right from the latest yaw/pitch
        pDat->forward = (Vector3){
            cosf(pDat->pitch) * sinf(pDat->yaw),
            sinf(pDat->pitch),
            cosf(pDat->pitch) * cosf(pDat->yaw)
        };
        pDat->right = Normalize((Vector3) {
            sinf(pDat->yaw - 3.14159265f / 2.0f),
                0.0f,
                cosf(pDat->yaw - 3.14159265f / 2.0f)
        });

        switch (wParam) {
        case 'W':  // move forward (along full forward direction, including Y)
            pDat->cameraPos.x += pDat->forward.x * moveStep;
            pDat->cameraPos.y += pDat->forward.y * moveStep;
            pDat->cameraPos.z += pDat->forward.z * moveStep;
            break;
        case 'S':  // move backward
            pDat->cameraPos.x -= pDat->forward.x * moveStep;
            pDat->cameraPos.y -= pDat->forward.y * moveStep;
            pDat->cameraPos.z -= pDat->forward.z * moveStep;
            break;
        case 'A':  // strafe left
            pDat->cameraPos.x -= pDat->right.x * moveStep;
            pDat->cameraPos.z -= pDat->right.z * moveStep;
            break;
        case 'D':  // strafe right
            pDat->cameraPos.x += pDat->right.x * moveStep;
            pDat->cameraPos.z += pDat->right.z * moveStep;
            break;
        case 'Q':  // move down (world‐space Y)
            pDat->cameraPos.y -= moveStep;
            break;
        case 'E':  // move up (world‐space Y)
            pDat->cameraPos.y += moveStep;
            break;
        case VK_LEFT:   // yaw left
            pDat->yaw -= 0.02f;
            break;
        case VK_RIGHT:  // yaw right
            pDat->yaw += 0.02f;
            break;
        case VK_UP:     // pitch up
            pDat->pitch += 0.02f;
            if (pDat->pitch > 1.55f) pDat->pitch = 1.55f;
            break;
        case VK_DOWN:   // pitch down
            pDat->pitch -= 0.02f;
            if (pDat->pitch < -1.55f) pDat->pitch = -1.55f;
            break;
        }

        InvalidateRect(hwnd, NULL, FALSE); // redraw with updated camera
        break;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        ClearBackbufferWithWhite(pDat);
        ClearZBuffer(pDat);

        // Compute forward vector with pitch and yaw
        pDat->forward = (Vector3){
            cosf(pDat->pitch) * sinf(pDat->yaw),
            sinf(pDat->pitch),
            cosf(pDat->pitch) * cosf(pDat->yaw)
        };

        // Compute right vector perpendicular to forward on horizontal plane
        pDat->right = (Vector3){
            sinf(pDat->yaw - 3.14159265f / 2.0f),
            0.0f,
            cosf(pDat->yaw - 3.14159265f / 2.0f)
        };

        Vector3 target = {
            pDat->cameraPos.x + pDat->forward.x,
            pDat->cameraPos.y + pDat->forward.y,
            pDat->cameraPos.z + pDat->forward.z
        };
        Vector3 up = { 0.0f, 1.0f, 0.0f };
        Matrix4x4 view = LookAt(pDat->cameraPos, target, up);

        float spacing = 1.0f;
        int baseCount = 5;
        float cubeHeight = 2.0f;

        if (1) {
            for (int layer = 0; layer < baseCount; ++layer) {
                int cubesPerSide = baseCount - layer;
                float y = cubeHeight * layer;      // Pyramid grows up

                float offset = (cubesPerSide - 1) * spacing * 0.5f;

                for (int row = 0; row < cubesPerSide; ++row) {
                    for (int col = 0; col < cubesPerSide; ++col) {
                        float x = (row * spacing) - offset;
                        float z = (col * spacing) - offset;

                        Matrix4x4 T = TranslationMatrix(x, y, z);
                        Matrix4x4 S = ScalingMatrix(1.0f, 1.0f, 1.0f);
                        Matrix4x4 model = MatrixMultiply(S, T);

                        Matrix4x4 identity = IdentityMatrix();

                        DrawTriangles(pDat, identity, view, pDat->projection);
                    }
                }
            }
        }
        else
        {
            Matrix4x4 modelIdent = TranslationMatrix(0.5f, 0.0f, 0.0f);
            DrawTriangles(pDat, modelIdent, view, pDat->projection);
            // This should at least draw *one* cube at the origin.
        }

        BitBlt(hdc, 0, 0, pDat->width, pDat->height, pDat->hdcMem, 0, 0, SRCCOPY);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        
        CleanupBackbuffer(pDat);

        if (pDat)
            free(pDat);
        pDat = NULL;
        SetWindowLongPtr(hwnd, 0, (LONG_PTR)NULL);

        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// Таймер для обновления углов вращения и перерисовки
void CALLBACK TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) {
    angleX += 0.05f;
    angleY += 0.03f;

    // Ограничиваем углы по модулю 2*PI для аккуратности
    if (angleX > 6.2831853f) angleX -= 6.2831853f;
    if (angleY > 6.2831853f) angleY -= 6.2831853f;

    InvalidateRect(hwnd, NULL, FALSE);
}
#endif

/******************************************************************************
 * COLOR UTIL                                                                 *
 ******************************************************************************/
#if 1
// Функция для затемнения цвета по коэффициенту от 0 до 1
COLORREF ShadeColor(COLORREF color, float intensity) {
    if (intensity < 0.0f) intensity = 0.0f;
    else if (intensity > 1.0f) intensity = 1.0f;

    // Fixed: Use rounding instead of truncation for accurate color conversion
    int r = (int)(GetRValue(color) * intensity + 0.5f);
    int g = (int)(GetGValue(color) * intensity + 0.5f);
    int b = (int)(GetBValue(color) * intensity + 0.5f);

    return RGB(r, g, b);
}
#endif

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

Vector3 Subtract(Vector3 a, Vector3 b) {
    Vector3 res = { a.x - b.x, a.y - b.y, a.z - b.z };
    return res;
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

static Vector4 MultiplyMatrixVector(Matrix4x4 m, Vector4 v) {
    Vector4 r;
    r.x = m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z + m.m[0][3] * v.w;
    r.y = m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z + m.m[1][3] * v.w;
    r.z = m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z + m.m[2][3] * v.w;
    r.w = m.m[3][0] * v.x + m.m[3][1] * v.y + m.m[3][2] * v.z + m.m[3][3] * v.w;
    return r;
}

Matrix4x4 PerspectiveMatrix(float fovRadians, float aspect, float nearPlane, float farPlane) {
    float f = 1.0f / tanf(fovRadians / 2.0f);
    float nf = 1.0f / (nearPlane - farPlane);

    Matrix4x4 mat = { 0 };

    mat.m[0][0] = f / aspect;
    mat.m[1][1] = f;
    mat.m[2][2] = (farPlane + nearPlane) * nf;
    mat.m[2][3] = -1.0f;
    mat.m[3][2] = (2.0f * farPlane * nearPlane) * nf;

    return mat;
}

// Проекция с проверкой деления на ноль и отрицательных значений
Vector3 Project(WindowData* pDat, Vector3 v) {
    // Convert Vector3 to Vector4 for matrix multiplication
    Vector4 vec = { v.x, v.y, v.z, 1.0f };
    Vector4 p = MultiplyMatrixVector(pDat->projection, vec);

    // Perspective divide
    if (p.w == 0.0f) p.w = 0.0001f;  // prevent division by zero

    float inv_w = 1.0f / p.w;

    // NDC coordinates [-1..1]
    float ndcX = p.x * inv_w;
    float ndcY = p.y * inv_w;
    float ndcZ = p.z * inv_w; // may be used for depth testing

    // Map to screen coords
    float screenX = (ndcX * 0.5f + 0.5f) * pDat->width;
    float screenY = (1.0f - (ndcY * 0.5f + 0.5f)) * pDat->height;

    return (Vector3) { screenX, screenY, ndcZ };
}

// Backface culling
bool IsTriangleVisible(Vector3* pts, Vector3 cameraPos)
{
    Vector3 v0v1 = Subtract(pts[1], pts[0]);
    Vector3 v0v2 = Subtract(pts[2], pts[0]);
    Vector3 normal = Normalize(CrossProduct(v0v1, v0v2));

    Vector3 viewVec = Normalize(Subtract(cameraPos, pts[0]));
    float   dot = DotProduct(normal, viewVec);

    // If dot < 0 ⇒ front‐face (the normal “points toward” the camera)
    return (dot < 0.0f);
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
    Matrix4x4 mat = IdentityMatrix();
    mat.m[3][0] = x;
    mat.m[3][1] = y;
    mat.m[3][2] = z;
    return mat;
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


#endif

/******************************************************************************
* BACKBUFFER                                                                  *
*******************************************************************************/
#if 1
// Создание бэкбуфера
bool CreateBackbuffer(WindowData* pDat, HWND hwnd) {
    // Освобождаем старые ресурсы
    CleanupBackbuffer(pDat);

    pDat->width = WIDTH;
    pDat->height = HEIGHT;

    HDC hdcWindow = GetDC(hwnd);
    if (!hdcWindow)
        return false;

    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = pDat->width;
    bmi.bmiHeader.biHeight = -(LONG)pDat->height;  // Отрицательное — для топ-даун DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    pDat->hBitmap = CreateDIBSection(hdcWindow, &bmi, DIB_RGB_COLORS, &pDat->pPixels, NULL, 0);
    ReleaseDC(hwnd, hdcWindow);
    if (!pDat->hBitmap || !pDat->pPixels)
        return false;

    pDat->hdcMem = CreateCompatibleDC(NULL);
    if (!pDat->hdcMem) {
        DeleteObject(pDat->hBitmap);
        pDat->hBitmap = NULL;
        pDat->pPixels = NULL;
        return false;
    }

    pDat->hPrevBitmap = (HBITMAP)SelectObject(pDat->hdcMem, pDat->hBitmap);

    // Выделяем Z-буфер
    pDat->zBuffer = (float*)malloc(pDat->width * pDat->height * sizeof(float));
    if (!pDat->zBuffer) {
        CleanupBackbuffer(pDat);
        return false;
    }

    return true;
}

bool ReinitBackbuffer(WindowData* pDat, HWND hwnd) {
    // Освобождаем старые ресурсы
    CleanupBackbuffer(pDat);

    RECT rcClient = { 0 };
    GetClientRect(hwnd, &rcClient);

    pDat->width = RECTWIDTH(rcClient);
    pDat->height = RECTHEIGHT(rcClient);

    HDC hdcWindow = GetDC(hwnd);
    if (!hdcWindow)
        return false;

    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = pDat->width;
    bmi.bmiHeader.biHeight = -(LONG)pDat->height;  // Отрицательное — для топ-даун DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    pDat->hBitmap = CreateDIBSection(hdcWindow, &bmi, DIB_RGB_COLORS, &pDat->pPixels, NULL, 0);
    ReleaseDC(hwnd, hdcWindow);
    if (!pDat->hBitmap || !pDat->pPixels)
        return false;

    pDat->hdcMem = CreateCompatibleDC(NULL);
    if (!pDat->hdcMem) {
        DeleteObject(pDat->hBitmap);
        pDat->hBitmap = NULL;
        pDat->pPixels = NULL;
        return false;
    }

    pDat->hPrevBitmap = (HBITMAP)SelectObject(pDat->hdcMem, pDat->hBitmap);

    // Выделяем Z-буфер
    pDat->zBuffer = (float*)malloc(pDat->width * pDat->height * sizeof(float));
    if (!pDat->zBuffer) {
        CleanupBackbuffer(pDat);
        return false;
    }

    return true;
}

// Освобождение ресурсов
void CleanupBackbuffer(WindowData* pDat) {
    if (pDat->hdcMem) {
        if (pDat->hPrevBitmap)
            SelectObject(pDat->hdcMem, pDat->hPrevBitmap);
        DeleteDC(pDat->hdcMem);
        pDat->hdcMem = NULL;
        pDat->hPrevBitmap = NULL;
    }
    if (pDat->hBitmap) {
        DeleteObject(pDat->hBitmap);
        pDat->hBitmap = NULL;
    }
    if (pDat->zBuffer) {
        free(pDat->zBuffer);
        pDat->zBuffer = NULL;
    }
    pDat->pPixels = NULL;
}
#endif

/******************************************************************************
* MODEL LOADING                                                               *
*******************************************************************************/
#if 1
// Инициализация куба (координаты вершин и треугольников)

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
            tmpVertices = GrowArray(tmpVertices, sizeof(Vector3), &vCap, obj.vertexBufferCount);
            tmpVertices[obj.vertexBufferCount++] = v;
        }
        else if (strncmp(line, "vt ", 3) == 0) {
            Vector2 uv;
            sscanf(line + 3, "%f %f", &uv.x, &uv.y);
            tmpUVs = GrowArray(tmpUVs, sizeof(Vector2), &uvCap, obj.uvBufferCount);
            tmpUVs[obj.uvBufferCount++] = uv;
        }
        else if (strncmp(line, "vn ", 3) == 0) {
            Vector3 n;
            sscanf(line + 3, "%f %f %f", &n.x, &n.y, &n.z);
            tmpNormals = GrowArray(tmpNormals, sizeof(Vector3), &nCap, obj.normalBufferCount);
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
                vertexIndices = GrowArray(vertexIndices, sizeof(int), &viCap, vertexIndexCount);
                vertexIndices[vertexIndexCount++] = vidx[0];
                // if there is a valid vt:
                if (tidx[0] >= 0) {
                    uvIndices = GrowArray(uvIndices, sizeof(int), &tiCap, uvIndexCount);
                    uvIndices[uvIndexCount++] = tidx[0];
                }
                if (nidx[0] >= 0) {
                    normalIndices = GrowArray(normalIndices, sizeof(int), &niCap, normalIndexCount);
                    normalIndices[normalIndexCount++] = nidx[0];
                }

                // second vertex (i = tri)
                vertexIndices = GrowArray(vertexIndices, sizeof(int), &viCap, vertexIndexCount);
                vertexIndices[vertexIndexCount++] = vidx[tri];
                if (tidx[tri] >= 0) {
                    uvIndices = GrowArray(uvIndices, sizeof(int), &tiCap, uvIndexCount);
                    uvIndices[uvIndexCount++] = tidx[tri];
                }
                if (nidx[tri] >= 0) {
                    normalIndices = GrowArray(normalIndices, sizeof(int), &niCap, normalIndexCount);
                    normalIndices[normalIndexCount++] = nidx[tri];
                }

                // third vertex (i = tri+1)
                vertexIndices = GrowArray(vertexIndices, sizeof(int), &viCap, vertexIndexCount);
                vertexIndices[vertexIndexCount++] = vidx[tri + 1];
                if (tidx[tri + 1] >= 0) {
                    uvIndices = GrowArray(uvIndices, sizeof(int), &tiCap, uvIndexCount);
                    uvIndices[uvIndexCount++] = tidx[tri + 1];
                }
                if (nidx[tri + 1] >= 0) {
                    normalIndices = GrowArray(normalIndices, sizeof(int), &niCap, normalIndexCount);
                    normalIndices[normalIndexCount++] = nidx[tri + 1];
                }
            }
        }
    }
    fclose(f);

    obj.vertexBuffer = malloc(sizeof(Vector3) * vertexIndexCount);
    obj.uvBuffer = malloc(sizeof(Vector2) * vertexIndexCount);
    obj.normalBuffer = malloc(sizeof(Vector3) * vertexIndexCount);
    obj.indexBuffer = malloc(sizeof(int) * vertexIndexCount);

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
#endif

/******************************************************************************
* RENDERING                                                                   *
*******************************************************************************/
#if 1
void ClearBackbufferWithWhite(WindowData* pDat) {
    if (!pDat->pPixels)
        return;

    // Каждый пиксель — 4 байта (BGRA), белый — RGB(255,255,255), альфа 255
    unsigned char* p = (unsigned char*)pDat->pPixels;
    int totalPixels = pDat->width * pDat->height;
    for (int i = 0; i < totalPixels; i++) {
        p[4 * i + 0] = 255; // Blue
        p[4 * i + 1] = 255; // Green
        p[4 * i + 2] = 255; // Red
        p[4 * i + 3] = 255; // Alpha
    }
}

// Очистка Z-буфера
void ClearZBuffer(WindowData* pDat) {
    if (pDat->zBuffer) {
        for (int i = 0; i < pDat->width * pDat->height; i++)
            pDat->zBuffer[i] = FLT_MAX;
    }
}

// Отрисовка пикселя с учетом Z-буфера
void DrawPixel(WindowData* pDat, int x, int y, float z, COLORREF color) {
    if (x < 0 || x >= pDat->width || y < 0 || y >= pDat->height)
        return;
    int index = y * pDat->width + x;
    if (z < pDat->zBuffer[index]) {
        pDat->zBuffer[index] = z;

        // Пиксели хранятся как BGRA (Windows)
        unsigned char* p = (unsigned char*)pDat->pPixels + index * 4;
        p[0] = GetBValue(color);
        p[1] = GetGValue(color);
        p[2] = GetRValue(color);
        p[3] = 255;  // Альфа всегда 255 (непрозрачный)
    }
}

void RasterizeTriangleTextured(
    WindowData* pDat,
    Vector3     pts[3],      // .x,.y in screen pixels; .z = NDC.z in [−1..+1]
    float       invWs[3],    // 1/clip.w at each vertex
    Vector2     uvs[3],      // UV coords [0..1] at each vertex
    BYTE* texture,     // raw 24-bit BMP data (BGR, row aligned to 4 bytes)
    int         texWidth,    // e.g. 16
    int         texHeight    // e.g. 16
)
{
    // 1) Compute the bounding box in integer pixels
    int minX = (int)fmaxf(0.0f, floorf(fminf(fminf(pts[0].x, pts[1].x), pts[2].x)));
    int maxX = (int)fminf((float)(pDat->width - 1), ceilf(fmaxf(fmaxf(pts[0].x, pts[1].x), pts[2].x)));
    int minY = (int)fmaxf(0.0f, floorf(fminf(fminf(pts[0].y, pts[1].y), pts[2].y)));
    int maxY = (int)fminf((float)(pDat->height - 1), ceilf(fmaxf(fmaxf(pts[0].y, pts[1].y), pts[2].y)));

    // 2) Precompute the barycentric denominator
    float x1 = pts[0].x, y1 = pts[0].y;
    float x2 = pts[1].x, y2 = pts[1].y;
    float x3 = pts[2].x, y3 = pts[2].y;
    float denom = (y2 - y3) * (x1 - x3) + (x3 - x2) * (y1 - y3);
    if (fabsf(denom) < 1e-6f) {
        // Degenerate or nearly zero‐area triangle; skip entirely
        return;
    }

    // 3) Loop over every pixel in that bounding‐box
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {

            // 3.a) Compute barycentric λ1, λ2, λ3
            float lambda1 = ((y2 - y3) * (x - x3) + (x3 - x2) * (y - y3)) / denom;
            float lambda2 = ((y3 - y1) * (x - x3) + (x1 - x3) * (y - y3)) / denom;
            float lambda3 = 1.0f - lambda1 - lambda2;

            // 3.b) If any weight is negative, (x,y) lies outside the triangle
            if (lambda1 < 0.0f || lambda2 < 0.0f || lambda3 < 0.0f) {
                continue;
            }

            // 4) Reconstruct NDC.z at (x,y) via barycentric interpolation
            //    pts[j].z is the NDC.z for vertex j in [−1..+1].
            float ndcZ = lambda1 * pts[0].z
                + lambda2 * pts[1].z
                + lambda3 * pts[2].z;

            // 5) Depth‐test: NDC.z is in [−1..+1], where −1 is near, +1 is far.
            int index = y * pDat->width + x;
            if (ndcZ >= pDat->zBuffer[index]) {
                continue;
            }

            // 6) Interpolate 1/w at (x,y):
            //    invWs[j] = 1.0f / clip.w at each vertex
            float invW = lambda1 * invWs[0]
                + lambda2 * invWs[1]
                + lambda3 * invWs[2];

            // 7) Reconstruct perspective‐correct UV at (x,y):
            //    We first interpolate (u * invW) and (v * invW), then divide by invW.
            float u = (lambda1 * (uvs[0].x * invWs[0])
                + lambda2 * (uvs[1].x * invWs[1])
                + lambda3 * (uvs[2].x * invWs[2])) / invW;

            float v = (lambda1 * (uvs[0].y * invWs[0])
                + lambda2 * (uvs[1].y * invWs[1])
                + lambda3 * (uvs[2].y * invWs[2])) / invW;

            // 8) Clamp to [0..1], to avoid sampling outside the texture
            u = fmaxf(0.0f, fminf(1.0f, u));
            v = fmaxf(0.0f, fminf(1.0f, v));

            // 9) Convert UV to integer texel indices in [0 .. texWidth-1], [0 .. texHeight-1]
            int texX = (int)(u * (texWidth - 1));
            int texY = (int)((1.0f - v) * (texHeight - 1));
            // (Note: we flip v so v=0 is bottom and v=1 is top of the BMP.)

            // 10) Fetch from the 24-bit BMP (each row is 4-byte aligned):
            int rowBytes = ((texWidth * 3 + 3) & ~3);
            BYTE* pixel = &texture[texY * rowBytes + texX * 3];

            // 11) Write final pixel: update depth & copy BGR → BGRA
            pDat->zBuffer[index] = ndcZ;

            unsigned char* dst = (unsigned char*)pDat->pPixels + index * 4;
            dst[0] = pixel[0];   // B
            dst[1] = pixel[1];   // G
            dst[2] = pixel[2];   // R
            dst[3] = 255;        // A (fully opaque)
        }
    }
}

void DrawTriangles(WindowData* pDat,
    Matrix4x4   model,        // model‐to‐world transform
    Matrix4x4   view,         // world‐to‐view transform
    Matrix4x4   projection)   // view‐to‐clip (perspective)
{
    // 1) Build modelView and modelViewProjection (MVP) once, so we don't multiply inside every vertex:
    Matrix4x4 modelView = MatrixMultiply(view, model);
    Matrix4x4 mvp = MatrixMultiply(projection, modelView);

    // 2) Compute the camera's position in VIEW SPACE so culling works correctly.
    //    (Transform pDat->cameraPos [world] by 'view'.)
    Vector4 camWorld4 = { pDat->cameraPos.x,
                          pDat->cameraPos.y,
                          pDat->cameraPos.z,
                          1.0f };
    Vector4 camView4 = MultiplyMatrixVector(view, camWorld4);
    Vector3 camView = {
        camView4.x / camView4.w,
        camView4.y / camView4.w,
        camView4.z / camView4.w
    };

    // 3) Transform the world‐space light direction into VIEW SPACE (w = 0 for direction)
    Vector4 lightWorld4 = { -1.0f,  1.0f,  -1.0f,  0.0f };
    Vector4 lightView4 = MultiplyMatrixVector(view, lightWorld4);
    Vector3 lightDir = Normalize((Vector3) {
        lightView4.x, lightView4.y, lightView4.z
    });

    // 4) Loop over every triangle in your indexBuffer (3 indices per triangle)
    for (int i = 0; i < (int)pDat->object.indexBufferCount; i += 3)
    {
        VertexOut vs[3];
        bool       skipTriangle = false;

        // 4.1) For each of the 3 vertices, compute:
        //    a) clip‐space = MVP * (v,1)
        //    b) view‐space  = modelView * (v,1)   (for culling + lighting)
        for (int j = 0; j < 3; ++j)
        {
            int     idx = pDat->object.indexBuffer[i + j];
            Vector3 v = pDat->object.vertexBuffer[idx];
            Vector2 uv = pDat->object.uvBuffer[idx];

            // 4.1.a) Clip‐space transform
            Vector4 clip = TransformVertex4(v, mvp);
            if (fabsf(clip.w) < 1e-6f) {
                // If clip.w ≈ 0, we cannot project this vertex ⇒ skip entire triangle
                skipTriangle = true;
                break;
            }
            vs[j].clipPos = clip;
            vs[j].invW = 1.0f / clip.w;
            vs[j].uv = uv;

            // 4.1.b) View‐space position for culling + lighting:
            Vector4 view4 = TransformVertex4(v, modelView);
            vs[j].worldPos = (Vector3){
                view4.x / view4.w,   // (modelView is affine, so w = 1)
                view4.y / view4.w,
                view4.z / view4.w
            };
        }
        if (skipTriangle) {
            continue;
        }

        // 4.2) BACKFACE CULLING in VIEW SPACE (now uses flipped IsTriangleVisible)
        Vector3 ptsVS[3] = {
            vs[0].worldPos,
            vs[1].worldPos,
            vs[2].worldPos
        };
        if (!IsTriangleVisible(ptsVS, camView)) {
            continue;
        }

        // 4.3) FLAT SHADING (optional): compute face normal in VIEW SPACE and dot with lightDir
        Vector3 normal = ComputeNormal(vs[0].worldPos, vs[1].worldPos, vs[2].worldPos);
        float   intensity = DotProduct(normal, lightDir);
        if (intensity < 0.1f) intensity = 0.1f;
        // (If you want to modulate texture by 'intensity', pass it to the rasterizer.)

        // 4.4) PERSPECTIVE DIVIDE → NDC → SCREEN
        Vector3  screenPts[3];
        float    invWs[3];
        Vector2  triUVs[3];

        for (int j = 0; j < 3; ++j)
        {
            Vector4 c = vs[j].clipPos;
            float   invW = vs[j].invW;
            Vector3 ndc = { c.x * invW, c.y * invW, c.z * invW };

            // Map NDC [-1..+1] to screen [0..width], [0..height]
            screenPts[j].x = (ndc.x * 0.5f + 0.5f) * pDat->width;
            screenPts[j].y = (1.0f - (ndc.y * 0.5f + 0.5f)) * pDat->height;
            screenPts[j].z = ndc.z;   // NDC.z in [−1..+1], for depth testing

            invWs[j] = invW;
            triUVs[j] = vs[j].uv;
        }

        // 4.5) RASTERIZE THE TRIANGLE (textured)
        RasterizeTriangleTextured(
            pDat,
            screenPts,         // screen x,y + NDC.z
            invWs,             // 1/clip.w for perspective‐correct UV
            triUVs,            // UV coords
            pDat->dirtTexture, // raw BMP data
            16,                // texWidth (hardcoded)
            16                 // texHeight (hardcoded)
            // If you want to modulate by intensity, you could add it here
        );
    }
}
#endif
