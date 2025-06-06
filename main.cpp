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
#define FOV 250.0f
#define VIEWER_DISTANCE 8.0f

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
    Vector3 eye;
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
Vector4 MultiplyMatrixVector(Matrix4x4 m, Vector4 v);
Matrix4x4 PerspectiveMatrix(float fovRadians, float aspect, float nearPlane, float farPlane);
Vector3 Normalize(Vector3 v);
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
Matrix4x4 LookAt(Vector3 eye, Vector3 target, Vector3 up);
#endif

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
void RasterizeTriangleTextured(WindowData* pDat, Vector3* pts, float* zvals, Vector2* uvs, BYTE* texture, int texWidth, int texHeight);
// void DrawCube(WindowData* pDat);
void DrawTriangleStrip(WindowData* pDat);
void DrawTriangleStripWireframe(WindowData* pDat);
void DrawTriangles(WindowData* pDat, Matrix4x4 transform);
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
        float fovRadians = fovDegrees * (3.1415926535f / 180.0f);
        float aspect = (float)WIDTH / (float)HEIGHT;
        float nearPlane = 0.1f;
        float farPlane = 1000.0f;

        pDat->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);


        pDat->eye = (Vector3){ -1.0f, 1.0f, 1.0f };
        pDat->cameraPos = (Vector3){ 0.0f, 1.5f, 100.0f };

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
        float fovRadians = fovDegrees * (3.1415926535f / 180.0f);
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

            pDat->yaw += dx * sensitivity;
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
            pDat->bMouseCaptured = false;
            ShowCursor(TRUE);
            return 0;
        }

        switch (wParam) {
        case VK_UP:
            pDat->cameraPos.z -= moveStep;  // Move camera forward (negative Z)
            break;
        case VK_DOWN:
            pDat->cameraPos.z += moveStep;  // Move camera backward (positive Z)
            break;
        case VK_LEFT:
            pDat->cameraPos.x -= moveStep;  // Move camera left
            break;
        case VK_RIGHT:
            pDat->cameraPos.x += moveStep;  // Move camera right
            break;
        case 'W': // move forward
            pDat->cameraPos.x += pDat->forward.x * moveStep;
            pDat->cameraPos.z += pDat->forward.z * moveStep;
            break;

        case 'S': // move backward
            pDat->cameraPos.x -= pDat->forward.x * moveStep;
            pDat->cameraPos.z -= pDat->forward.z * moveStep;
            break;

        case 'A': // strafe left
            pDat->cameraPos.x -= pDat->right.x * moveStep;
            pDat->cameraPos.z -= pDat->right.z * moveStep;
            break;

        case 'D': // strafe right
            pDat->cameraPos.x += pDat->right.x * moveStep;
            pDat->cameraPos.z += pDat->right.z * moveStep;
            break;
        }

        InvalidateRect(hwnd, NULL, FALSE);  // Request repaint with new camera position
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

        Vector3 target = (Vector3){
            pDat->cameraPos.x + pDat->forward.x,
            pDat->cameraPos.y + pDat->forward.y,
            pDat->cameraPos.z + pDat->forward.z
        };

        Vector3 up = { 0.0f, 1.0f, 0.0f };
        Matrix4x4 view = LookAt(pDat->cameraPos, target, up);

        float spacing = 2.0f;
        int baseCount = 9;
        float cubeHeight = 2.0f;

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

                    Matrix4x4 modelView = MatrixMultiply(model, view);

                    DrawTriangles(pDat, modelView);
                }
            }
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
bool IsTriangleVisible(Vector3* pts, Vector3 cameraPos) {
    Vector3 v0v1 = Subtract(pts[1], pts[0]);
    Vector3 v0v2 = Subtract(pts[2], pts[0]);
    Vector3 normal = Normalize(CrossProduct(v0v1, v0v2));

    Vector3 viewVec = Normalize(Subtract(cameraPos, pts[0]));

    float dot = DotProduct(normal, viewVec);

    return dot < 0.0f; // фронт-фейс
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

Matrix4x4 LookAt(Vector3 eye, Vector3 target, Vector3 up) {
    Vector3 zaxis = Normalize(Subtract(target, eye));    // forward
    Vector3 xaxis = Normalize(CrossProduct(zaxis, up));  // right
    Vector3 yaxis = CrossProduct(xaxis, zaxis);           // up corrected

    Matrix4x4 view = {
        xaxis.x, yaxis.x, -zaxis.x, 0,
        xaxis.y, yaxis.y, -zaxis.y, 0,
        xaxis.z, yaxis.z, -zaxis.z, 0,
        -DotProduct(xaxis, eye), -DotProduct(yaxis, eye), DotProduct(zaxis, eye), 1
    };

    return view;
}

/*
Matrix4x4 LookAt(Vector3 eye, Vector3 target, Vector3 up) {
    Vector3 zaxis = Normalize(Subtract(eye, target));       // forward
    Vector3 xaxis = Normalize(CrossProduct(up, zaxis));     // right
    Vector3 yaxis = CrossProduct(zaxis, xaxis);             // up corrected

    Matrix4x4 view = {
        xaxis.x, xaxis.y, xaxis.z, 0,
        yaxis.x, yaxis.y, yaxis.z, 0,
        zaxis.x, zaxis.y, zaxis.z, 0,
        -DotProduct(xaxis, eye), -DotProduct(yaxis, eye), -DotProduct(zaxis, eye), 1
    };

    return view;
}
*/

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

static void* GrowArray(void* array, size_t elemSize, size_t* capacity, size_t count) {
    if (count >= *capacity) {
        *capacity = (*capacity == 0) ? 1024 : *capacity * 2;
        array = realloc(array, elemSize * (*capacity));
        assert(array); // Crash early on out-of-memory
    }
    return array;
}

Object InitCube() {
    float s = 1.0f;

    Object obj = { 0 };

    Vector3 vertices[] = {
        // Front face
        { -s, -s, -s }, {  s, -s, -s }, { -s,  s, -s }, {  s,  s, -s },
        // Right face
        {  s, -s, -s }, {  s, -s,  s }, {  s,  s, -s }, {  s,  s,  s },
        // Back face
        {  s, -s,  s }, { -s, -s,  s }, {  s,  s,  s }, { -s,  s,  s },
        // Left face
        { -s, -s,  s }, { -s, -s, -s }, { -s,  s,  s }, { -s,  s, -s },
        // Top face
        { -s,  s, -s }, {  s,  s, -s }, { -s,  s,  s }, {  s,  s,  s },
        // Bottom face
        { -s, -s,  s }, {  s, -s,  s }, { -s, -s, -s }, {  s, -s, -s }
    };

    obj.vertexBuffer = malloc(sizeof(Vector3) * ARRAYSIZE(vertices));
    for (size_t i = 0; i < ARRAYSIZE(vertices); ++i)
    {
        obj.vertexBuffer[i] = vertices[i];
        obj.vertexBufferCount++;
    }

    // Basic UV mapping (simplified: 1 UV per vertex)
    Vector2 uvs[] = {
        // Each face fully mapped (0,0)-(1,1)
        // Front
        { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 },
        // Right
        { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 },
        // Back
        { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 },
        // Left
        { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 },
        // Top
        { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 },
        // Bottom
        { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 0 }
    };

    obj.uvBuffer = malloc(sizeof(Vector2) * ARRAYSIZE(uvs));
    for (size_t i = 0; i < ARRAYSIZE(uvs); ++i) {
        obj.uvBuffer[i] = uvs[i];
        obj.uvBufferCount++;
    }

    int indexes[] = {
        // Face 0: front
        0, 1, 2, 3,
        // Degenerate
        3, 4,
        // Face 1: right
        4, 5, 6, 7,
        // Degenerate
        7, 8,
        // Face 2: back
        8, 9, 10, 11,
        // Degenerate
        11, 12,
        // Face 3: left
        12, 13, 14, 15,
        // Degenerate
        15, 16,
        // Face 4: top
        16, 17, 18, 19,
        // Degenerate
        19, 20,
        // Face 5: bottom
        20, 21, 22, 23
    };
    obj.indexBuffer = malloc(sizeof(int) * ARRAYSIZE(indexes));
    for (size_t i = 0; i < ARRAYSIZE(indexes); ++i)
    {
        obj.indexBuffer[i] = indexes[i];
        obj.indexBufferCount++;
    }

    return obj;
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
            int v[3], t[3] = { -1, -1, -1 }, n[3] = { -1, -1, -1 };
            int matches = sscanf(line + 2, "%d/%d/%d %d/%d/%d %d/%d/%d",
                &v[0], &t[0], &n[0], &v[1], &t[1], &n[1], &v[2], &t[2], &n[2]);

            if (matches != 9) {
                matches = sscanf(line + 2, "%d//%d %d//%d %d//%d",
                    &v[0], &n[0], &v[1], &n[1], &v[2], &n[2]);
                if (matches == 6) t[0] = t[1] = t[2] = -1;
                else {
                    matches = sscanf(line + 2, "%d/%d %d/%d %d/%d",
                        &v[0], &t[0], &v[1], &t[1], &v[2], &t[2]);
                    if (matches == 6) n[0] = n[1] = n[2] = -1;
                    else {
                        sscanf(line + 2, "%d %d %d", &v[0], &v[1], &v[2]);
                        t[0] = t[1] = t[2] = -1;
                        n[0] = n[1] = n[2] = -1;
                    }
                }
            }

            for (int i = 0; i < 3; i++) {
                vertexIndices = GrowArray(vertexIndices, sizeof(int), &viCap, vertexIndexCount);
                vertexIndices[vertexIndexCount++] = v[i] - 1;

                if (t[i] > 0) {
                    uvIndices = GrowArray(uvIndices, sizeof(int), &tiCap, uvIndexCount);
                    uvIndices[uvIndexCount++] = t[i] - 1;
                }

                if (n[i] > 0) {
                    normalIndices = GrowArray(normalIndices, sizeof(int), &niCap, normalIndexCount);
                    normalIndices[normalIndexCount++] = n[i] - 1;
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

void DrawLine(WindowData* pDat, int x0, int y0, int x1, int y1, COLORREF color) {
    int dx = abs(x1 - x0), dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true) {

        DrawPixel(pDat, x0, y0, -INFINITY, color);  // Use -INFINITY to skip Z-test or draw on top

        if (x0 == x1 && y0 == y1)
            break;

        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

// Отрисовка пикселя с учетом Z-буфера
void DrawPixel(WindowData* pDat, int x, int y, float z, COLORREF color) {
    if (x < 0 || x >= pDat->width || y < 0 || y >= pDat->height)
        return;
    int index = y * pDat->width + x;
    if (z < pDat->zBuffer[index]) {
        // pDat->zBuffer[index] = z;

        // Пиксели хранятся как BGRA (Windows)
        unsigned char* p = (unsigned char*)pDat->pPixels + index * 4;
        p[0] = GetBValue(color);
        p[1] = GetGValue(color);
        p[2] = GetRValue(color);
        p[3] = 255;  // Альфа всегда 255 (непрозрачный)
    }
}

// Растеризация треугольника с использованием barycentric координат
void RasterizeTriangle(WindowData* pDat, Vector3* pts, float* zvals, COLORREF color) {
    // Ограничиваем bounding box
    int minX = (int)fmaxf(0, floorf(fminf(fminf(pts[0].x, pts[1].x), pts[2].x)));
    int maxX = (int)fminf(pDat->width - 1, ceilf(fmaxf(fmaxf(pts[0].x, pts[1].x), pts[2].x)));
    int minY = (int)fmaxf(0, floorf(fminf(fminf(pts[0].y, pts[1].y), pts[2].y)));
    int maxY = (int)fminf(pDat->height - 1, ceilf(fmaxf(fmaxf(pts[0].y, pts[1].y), pts[2].y)));

    float x1 = pts[0].x, y1 = pts[0].y;
    float x2 = pts[1].x, y2 = pts[1].y;
    float x3 = pts[2].x, y3 = pts[2].y;

    float denom = (y2 - y3) * (x1 - x3) + (x3 - x2) * (y1 - y3);
    if (fabsf(denom) < 1e-6f)
        return;  // Треугольник слишком маленький или вырожден

    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            float lambda1 = ((y2 - y3) * (x - x3) + (x3 - x2) * (y - y3)) / denom;
            float lambda2 = ((y3 - y1) * (x - x3) + (x1 - x3) * (y - y3)) / denom;
            float lambda3 = 1.0f - lambda1 - lambda2;

            if (lambda1 >= 0 && lambda2 >= 0 && lambda3 >= 0) {
                // Интерполируем глубину
                float z = lambda1 * zvals[0] + lambda2 * zvals[1] + lambda3 * zvals[2];
                DrawPixel(pDat, x, y, -z, color);
            }
        }
    }
}

void RasterizeTriangleTextured(WindowData* pDat, Vector3* pts, float* zvals, Vector2* uvs, BYTE* texture, int texWidth, int texHeight)
{
    // Clamp bounding box to screen
    int minX = (int)fmaxf(0, floorf(fminf(fminf(pts[0].x, pts[1].x), pts[2].x)));
    int maxX = (int)fminf(pDat->width - 1, ceilf(fmaxf(fmaxf(pts[0].x, pts[1].x), pts[2].x)));
    int minY = (int)fmaxf(0, floorf(fminf(fminf(pts[0].y, pts[1].y), pts[2].y)));
    int maxY = (int)fminf(pDat->height - 1, ceilf(fmaxf(fmaxf(pts[0].y, pts[1].y), pts[2].y)));

    float x1 = pts[0].x, y1 = pts[0].y;
    float x2 = pts[1].x, y2 = pts[1].y;
    float x3 = pts[2].x, y3 = pts[2].y;

    float denom = (y2 - y3) * (x1 - x3) + (x3 - x2) * (y1 - y3);
    if (fabsf(denom) < 1e-6f)
        return; // Degenerate triangle

    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            float lambda1 = ((y2 - y3) * (x - x3) + (x3 - x2) * (y - y3)) / denom;
            float lambda2 = ((y3 - y1) * (x - x3) + (x1 - x3) * (y - y3)) / denom;
            float lambda3 = 1.0f - lambda1 - lambda2;

            if (lambda1 >= 0 && lambda2 >= 0 && lambda3 >= 0) {
                float z = lambda1 * zvals[0] + lambda2 * zvals[1] + lambda3 * zvals[2];

                // Depth test
                if (z < pDat->zBuffer[y * pDat->width + x]) {
                    float invZ0 = 1.0f / zvals[0], invZ1 = 1.0f / zvals[1], invZ2 = 1.0f / zvals[2];
                    float u0 = uvs[0].x * invZ0, u1 = uvs[1].x * invZ1, u2 = uvs[2].x * invZ2;
                    float v0 = uvs[0].y * invZ0, v1 = uvs[1].y * invZ1, v2 = uvs[2].y * invZ2;

                    // Inside the loop:
                    float invZ = lambda1 * invZ0 + lambda2 * invZ1 + lambda3 * invZ2;
                    float u = (lambda1 * u0 + lambda2 * u1 + lambda3 * u2) / invZ;
                    float v = (lambda1 * v0 + lambda2 * v1 + lambda3 * v2) / invZ;

                    // Clamp UVs (optional)
                    u = fmaxf(0.0f, fminf(u, 1.0f));
                    v = fmaxf(0.0f, fminf(v, 1.0f));

                    // Sample texture (flip V for BMP)
                    int texX = (int)(u * (texWidth - 1));
                    int texY = (int)((1.0f - v) * (texHeight - 1));

                    if (texX < 0) texX = 0;
                    if (texX >= texWidth) texX = texWidth - 1;
                    if (texY < 0) texY = 0;
                    if (texY >= texHeight) texY = texHeight - 1;

                    int rowSize = ((texWidth * 3 + 3) & ~3);  // or texWidth * 3 if not BMP
                    BYTE* pixel = &texture[texY * rowSize + texX * 3];

                    // Extract BGR components
                    BYTE blue = pixel[0];
                    BYTE green = pixel[1];
                    BYTE red = pixel[2];

                    // Compose COLORREF (assuming 0x00BBGGRR or similar)
                    COLORREF color = RGB(red, green, blue);

                    // Draw pixel with depth test

                    // pDat->zBuffer[y * pDat->width + x] = z;
                    
                    DrawPixel(pDat, x, y, z, color);
                    pDat->zBuffer[y * pDat->width + x] = z;
                }
            }
        }
    }
}

void DrawTriangleStrip(WindowData* pDat)
{
    ClearBackbufferWithWhite(pDat);
    ClearZBuffer(pDat);

    Vector3 lightDir = Normalize((Vector3) { -1.0f, 1.0f, -1.0f }); // Свет направлен на камеру

    for (int i = 0; i < pDat->object.indexBufferCount - 2; i++) {
        int i0 = pDat->object.indexBuffer[i];
        int i1 = pDat->object.indexBuffer[i + 1];
        int i2 = pDat->object.indexBuffer[i + 2];

        int idxA = (i % 2 == 0) ? i0 : i1;
        int idxB = i2;
        int idxC = (i % 2 == 0) ? i1 : i0;

        Vector3 v1 = RotateVertex(pDat->object.vertexBuffer[idxA], angleX, angleY);
        Vector3 v2 = RotateVertex(pDat->object.vertexBuffer[idxB], angleX, angleY);
        Vector3 v3 = RotateVertex(pDat->object.vertexBuffer[idxC], angleX, angleY);
        

        Vector3 normal = ComputeNormal(v1, v2, v3);

        float intensity = DotProduct(normal, lightDir);
        if (intensity < 0.1f) intensity = 0.1f;

        COLORREF shadedColor = ShadeColor(RGB(100, 100, 255), intensity);

        Vector3 p1 = Project(pDat, v1);
        Vector3 p2 = Project(pDat, v2);
        Vector3 p3 = Project(pDat, v3);

        // UV coordinates for each vertex (assuming uvBufferCount matches vertexBufferCount)
        Vector2 uv1 = pDat->object.uvBuffer[idxA];
        Vector2 uv2 = pDat->object.uvBuffer[idxB];
        Vector2 uv3 = pDat->object.uvBuffer[idxC];

        Vector3 pts[3] = { v1, v2, v3 };
        Vector3 screenPts[3] = { p1, p2, p3 };
        float zvals[3] = { VIEWER_DISTANCE + v1.z, VIEWER_DISTANCE + v2.z, VIEWER_DISTANCE + v3.z };
        Vector2 uvs[3] = { uv1, uv2, uv3 };
        Vector3 cameraPos = { 0.0f, 0.0f, VIEWER_DISTANCE };

        if (IsTriangleVisible(pts, cameraPos)) {
            RasterizeTriangleTextured(pDat, screenPts, zvals, uvs, pDat->dirtTexture, 16, 16);
            
        }
    }
}

void DrawTriangleStripWireframe(WindowData* pDat) {
    for (int i = 0; i < pDat->object.indexBufferCount - 2; i++) {
        int i0 = pDat->object.indexBuffer[i];
        int i1 = pDat->object.indexBuffer[i + 1];
        int i2 = pDat->object.indexBuffer[i + 2];

        // Triangle strip flip ordering
        int idxA = (i % 2 == 0) ? i0 : i1;
        int idxB = i2;
        int idxC = (i % 2 == 0) ? i1 : i0;

        // Rotate & project
        Vector3 v1 = RotateVertex(pDat->object.vertexBuffer[idxA], angleX, angleY);
        Vector3 v2 = RotateVertex(pDat->object.vertexBuffer[idxB], angleX, angleY);
        Vector3 v3 = RotateVertex(pDat->object.vertexBuffer[idxC], angleX, angleY);

        Vector3 p1 = Project(pDat, v1);
        Vector3 p2 = Project(pDat, v2);
        Vector3 p3 = Project(pDat, v3);

        // Visibility check
        Vector3 pts[3] = { v1, v2, v3 };
        Vector3 cameraPos = { 0.0f, 0.0f, VIEWER_DISTANCE };
        // if (!IsTriangleVisible(pts, cameraPos)) continue;

        // Convert to int for rasterization
        int x1 = (int)(p1.x + 0.5f), y1 = (int)(p1.y + 0.5f);
        int x2 = (int)(p2.x + 0.5f), y2 = (int)(p2.y + 0.5f);
        int x3 = (int)(p3.x + 0.5f), y3 = (int)(p3.y + 0.5f);

        // Draw triangle edges
        COLORREF lineColor = RGB(255, 0, 0);
        DrawLine(pDat, x1, y1, x2, y2, lineColor);
        DrawLine(pDat, x2, y2, x3, y3, lineColor);
        DrawLine(pDat, x3, y3, x1, y1, lineColor);
    }
}

void DrawTriangles(WindowData* pDat, Matrix4x4 transform)
{
    Vector3 lightDir = Normalize((Vector3) { -1.0f, 1.0f, -1.0f });

    // Every 3 indices represent a triangle (GL_TRIANGLES)
    for (int i = 0; i < pDat->object.indexBufferCount; i += 3) {
        int idxA = pDat->object.indexBuffer[i];
        int idxB = pDat->object.indexBuffer[i + 1];
        int idxC = pDat->object.indexBuffer[i + 2];

        Vector3 v1 = TransformVertex(pDat->object.vertexBuffer[idxA], transform);
        Vector3 v2 = TransformVertex(pDat->object.vertexBuffer[idxB], transform);
        Vector3 v3 = TransformVertex(pDat->object.vertexBuffer[idxC], transform);

        Vector3 normal = ComputeNormal(v1, v2, v3);

        float intensity = DotProduct(normal, lightDir);
        if (intensity < 0.1f) intensity = 0.1f;

        COLORREF shadedColor = ShadeColor(RGB(100, 100, 255), intensity);

        Vector3 p1 = Project(pDat, v1);
        Vector3 p2 = Project(pDat, v2);
        Vector3 p3 = Project(pDat, v3);

        Vector2 uv1 = pDat->object.uvBuffer[idxA];
        Vector2 uv2 = pDat->object.uvBuffer[idxB];
        Vector2 uv3 = pDat->object.uvBuffer[idxC];

        Vector3 pts[3] = { v1, v2, v3 };
        Vector3 screenPts[3] = { p1, p2, p3 };
        float zvals[3] = { VIEWER_DISTANCE + v1.z, VIEWER_DISTANCE + v2.z, VIEWER_DISTANCE + v3.z };
        Vector2 uvs[3] = { uv1, uv2, uv3 };
        Vector3 cameraPos = { 0.0f, 0.0f, VIEWER_DISTANCE };

        if (IsTriangleVisible(pts, cameraPos)) {
            RasterizeTriangleTextured(pDat, screenPts, zvals, uvs, pDat->dirtTexture, 16, 16);
        }
    }
}
#endif
