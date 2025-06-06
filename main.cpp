#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <float.h>
#include <stdlib.h>
#include <assert.h>

#include "mathlib/mathlib.h"

// Константы окна и параметры куба
#define WIDTH 1280
#define HEIGHT 720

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


typedef struct {
    BYTE* pTexture;
} Block;

typedef struct {
    Block* chunk;
} World;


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
    BYTE* planksTexture;
    BYTE* obsidianTexture;
    BYTE* bricksTexture;
    BYTE* deepslateTexture;
    Object object;
    Vector3 cameraPos;
    Vector3 forward;
    Vector3 right;
    BOOL bMouseCaptured;
    POINT lastMousePos;
    float yaw;
    float pitch;
    Matrix4x4 projection;
    World world;
    Vector4 light;

    float cameraFootY;       // Camera's foot position
    float verticalVelocity;  // Y-axis velocity (for jump/gravity)
    BOOL  isOnGround;        // Is camera touching ground
} WindowData;


#define WORLD_WIDTH 32
#define WORLD_HEIGHT 32
#define WORLD_DEPTH 32

static float angleX = 0.0f;
static float angleY = 0.0f;

#define RECTWIDTH(rc) ((rc).right - (rc).left)
#define RECTHEIGHT(rc) ((rc).bottom - (rc).top)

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
#endif

// Rendering forward declarations
#if 1
void ClearBackbufferWithWhite(WindowData* pDat);
void ClearZBuffer(WindowData* pDat);
void DrawPixel(WindowData* pDat, int x, int y, float z, COLORREF color);
void DrawTriangles(WindowData* pDat, Matrix4x4 model, Matrix4x4 view, Matrix4x4 projection, BYTE* texture);
#endif

// World forward declarations
#if 1
void UpdatePhysics(WindowData* pDat, float deltaTime);
void InitWorld(World* world);
void World_PlaceBlockAt(World* world, int x, int y, int z, Block block);
void World_InitFlatGround(World* world, Block groundBlock);
void BuildHollowRectangularWall(World* world, Block wallBlock,
    int startX, int startZ,
    int width, int depth,
    int wallHeight);
void BuildRoof(World* world, Block roofBlock);
void BuildTriangularRoof(World* world, Block roofBlock,
    int startX, int startZ, int width, int depth, int wallHeight);
void BuildHouse(World* world, Block wallBlock, Block roofBlock);
void UpdateSunDirection(WindowData* pDat, float currentTimeSeconds, float cycleSpeed);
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
            pDat = (WindowData*)malloc(sizeof(WindowData));
            if (!pDat)
                return FALSE;

            ZeroMemory(pDat, sizeof(WindowData));
            SetWindowLongPtr(hwnd, 0, (LONG_PTR)pDat);
        }

        {
            int w, h;
            pDat->obsidianTexture = LoadBMP("obsidian.bmp", &w, &h);
            pDat->planksTexture = LoadBMP("oak_planks.bmp", &w, &h);
            pDat->dirtTexture = LoadBMP("dirt.bmp", &w, &h);
            pDat->bricksTexture = LoadBMP("bricks.bmp", &w, &h);
            pDat->deepslateTexture = LoadBMP("cobbled_deepslate.bmp", &w, &h);
        }


        float fovDegrees = 75.0f;
        float fovRadians = fovDegrees * (3.1415f / 180.0f);
        float aspect = (float)WIDTH / (float)HEIGHT;
        float nearPlane = 0.1f;
        float farPlane = 1000.0f;

        pDat->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);

        pDat->cameraPos = (Vector3){ -12.0f, 24.0f, 72.0f };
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

        pDat->light = (Vector4){0.0f, -1.0f, 0.0f, 0.0f};

        pDat->object = LoadOBJ("cube.obj");

        InitWorld(&pDat->world);
        World_InitFlatGround(&pDat->world, (Block) { .pTexture = pDat->dirtTexture });
        BuildHouse(&pDat->world, (Block) { .pTexture = pDat->planksTexture }, (Block) { .pTexture = pDat->bricksTexture });

        return TRUE;
    }
    else {
        pDat = (WindowData*)GetWindowLongPtr(hwnd, 0);
    }

    switch (msg) {
    case WM_SIZE:
    {
        pDat->width = (unsigned int)(short)LOWORD(lParam);
        pDat->height = (unsigned int)(short)HIWORD(lParam);

        if (pDat->height == 0) pDat->height = 1; // prevent divide by zero

        float fovDegrees = 75.0f;
        float fovRadians = fovDegrees * (3.1415f / 180.0f);
        float aspect = (float)pDat->width / (float)pDat->height;
        float nearPlane = 0.1f;
        float farPlane = 100.0f;

        pDat->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);
    }
        ReinitBackbuffer(pDat, hwnd);
        return 0;

    case WM_LBUTTONDOWN:
    {
        SetCapture(hwnd);
        pDat->bMouseCaptured = TRUE;

        RECT rcClient = { 0 };
        GetClientRect(hwnd, &rcClient);
        POINT center = { RECTWIDTH(rcClient) / 2, RECTHEIGHT(rcClient) / 2 };
        ClientToScreen(hwnd, &center);

        pDat->lastMousePos = center;
        ShowCursor(FALSE);
    }
        return 0;

    case WM_MOUSEMOVE:
        if (pDat->bMouseCaptured) {
            RECT rcClient = { 0 };
            GetClientRect(hwnd, &rcClient);
            POINT center = { RECTWIDTH(rcClient) / 2, RECTHEIGHT(rcClient) / 2 };
            ClientToScreen(hwnd, &center);

            // Get current mouse position in screen coords
            POINT currentPos;
            GetCursorPos(&currentPos);

            int dx = currentPos.x - center.x;
            int dy = currentPos.y - center.y;

            float sensitivity = 0.005f;

            pDat->yaw -= dx * sensitivity;
            pDat->pitch += -dy * sensitivity;

            if (pDat->pitch > 1.55f) pDat->pitch = 1.55f;
            if (pDat->pitch < -1.55f) pDat->pitch = -1.55f;

            // Reset mouse cursor to center for next delta measurement
            SetCursorPos(center.x, center.y);

            // We keep lastMousePos at center or skip it because we always recenter
            pDat->lastMousePos = center;

            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_KEYDOWN: {
        float moveStep = 0.5f;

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

        case 'W':  // Move forward on XZ plane
            pDat->cameraPos.x += pDat->forward.x * moveStep;
            pDat->cameraPos.z += pDat->forward.z * moveStep;
            break;
        case 'S':  // Move backward on XZ plane
            pDat->cameraPos.x -= pDat->forward.x * moveStep;
            pDat->cameraPos.z -= pDat->forward.z * moveStep;
            break;
        case 'A':  // Strafe left
            pDat->cameraPos.x -= pDat->right.x * moveStep;
            pDat->cameraPos.z -= pDat->right.z * moveStep;
            break;
        case 'D':  // Strafe right
            pDat->cameraPos.x += pDat->right.x * moveStep;
            pDat->cameraPos.z += pDat->right.z * moveStep;
            break;

            /*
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

            */
        case VK_SHIFT:  // move down (world‐space Y)
            pDat->cameraPos.y -= moveStep;
            break;
        case VK_SPACE:  // move up (world‐space Y)
            if (pDat->isOnGround) {
                pDat->verticalVelocity = 5.0f;
                pDat->isOnGround = FALSE;
            }

            /* Fly */
            // pDat->cameraPos.y += moveStep;
            break;
        }

        InvalidateRect(hwnd, NULL, FALSE); // redraw with updated camera
        break;
    }

    case WM_PAINT: {
        RECT rcClient;
        GetClientRect(hwnd, &rcClient);

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);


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

        // --- Call physics update here ---
        UpdatePhysics(pDat, deltaTime);


        // --- Update sun direction ---
        static float totalTime = 0.0f;
        totalTime += deltaTime;
        UpdateSunDirection(pDat, totalTime, 0.1f); // Adjust cycle speed (radians/sec)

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

        float spacing = 2.0f;
        int baseCount = 11;
        float cubeHeight = 2.0f;

        BYTE* textures[] = {
            pDat->dirtTexture,
            pDat->planksTexture,
            pDat->obsidianTexture,
            pDat->bricksTexture,
            pDat->deepslateTexture
        };
 
        for (int y = 0; y < WORLD_HEIGHT; ++y) {
            for (int z = 0; z < WORLD_DEPTH; ++z) {
                for (int x = 0; x < WORLD_WIDTH; ++x) {
                    Block* block = &pDat->world.chunk[
                        x + z * WORLD_WIDTH + y * WORLD_WIDTH * WORLD_DEPTH
                    ];

                    if (block->pTexture == NULL)
                        continue; // Skip empty blocks

                    // Create scale and translation matrices
                    Matrix4x4 S = ScalingMatrix(0.5f, 0.5f, 0.5f);
                    Matrix4x4 T = TranslationMatrix((float)x, (float)z, (float)y);

                    // Final model matrix = T * S (scale first, then move)
                    Matrix4x4 model = MatrixMultiply(T, S);

                    DrawTriangles(
                        pDat,
                        model,
                        view,
                        pDat->projection,
                        block->pTexture
                    );
                }
            }
        }

        {
            float x = pDat->cameraPos.x;
            float y = pDat->cameraPos.y;
            float z = pDat->cameraPos.z;
            float yaw = pDat->yaw;
            float pitch = pDat->pitch;

            const wchar_t* format = L"x: %.2f, y: %.2f, z: %.2f\r\nyaw: %.2f, pitch: %.2f";
            int len = _scwprintf(format, x, y, z, yaw, pitch);
            if (len <= 0) return; // Handle formatting error

            wchar_t* buffer = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));

            swprintf_s(buffer, len + 1, format, x, y, z, yaw, pitch);

            DrawText(pDat->hdcMem, buffer, len, &rcClient, 0); // len is char count, not bytes

            // 6. Free the buffer
            free(buffer);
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
#endif

/******************************************************************************
 * CLIPPING                                                                   *
 ******************************************************************************/
#if 1

// Frustum Planes (Sutherland-Hodgman style)
typedef enum {
    PLANE_LEFT, PLANE_RIGHT,
    PLANE_BOTTOM, PLANE_TOP,
    PLANE_NEAR, PLANE_FAR
} ClipPlane;

bool IsInsideClipPlane(const Vector4* v, ClipPlane plane) {
    switch (plane) {
    case PLANE_LEFT:   return v->x >= -v->w;
    case PLANE_RIGHT:  return v->x <= v->w;
    case PLANE_BOTTOM: return v->y >= -v->w;
    case PLANE_TOP:    return v->y <= v->w;
    case PLANE_NEAR:   return v->z >= -v->w;
    case PLANE_FAR:    return v->z <= v->w;
    }
    return false;
}

float IntersectT(const Vector4* a, const Vector4* b, ClipPlane plane) {
    float t = 0.0f;
    float aVal = 0.0f, bVal = 0.0f;

    switch (plane) {
    case PLANE_LEFT:   aVal = a->x + a->w; bVal = b->x + b->w; break;
    case PLANE_RIGHT:  aVal = a->x - a->w; bVal = b->x - b->w; break;
    case PLANE_BOTTOM: aVal = a->y + a->w; bVal = b->y + b->w; break;
    case PLANE_TOP:    aVal = a->y - a->w; bVal = b->y - b->w; break;
    case PLANE_NEAR:   aVal = a->z + a->w; bVal = b->z + b->w; break;
    case PLANE_FAR:    aVal = a->z - a->w; bVal = b->z - b->w; break;
    }

    return aVal / (aVal - bVal);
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

    for (int i = 0; i < 6; ++i) {
        int outCount = 0;
        ClipPolygonAgainstPlane(currIn, inCount, (ClipPlane)i, currOut, &outCount);
        if (outCount == 0) return 0;

        // Swap input/output buffers
        VertexOut* tmp = currIn;
        currIn = currOut;
        currOut = tmp;
        inCount = outCount;
    }

    memcpy(outVerts, currIn, sizeof(VertexOut) * inCount);
    return inCount;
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
        p[4 * i + 1] = 183; // Green
        p[4 * i + 2] = 119; // Red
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

#include <xmmintrin.h>

__forceinline Barycentric ComputeBarycentricsSIMD(Vector2 p, Vector2 a, Vector2 b, Vector2 c) {
    const float epsilon = 1e-6f;

    __m128 px = _mm_set1_ps(p.x - c.x);
    __m128 py = _mm_set1_ps(p.y - c.y);

    float bx_cy = b.y - c.y;
    float cx_bx = c.x - b.x;
    float cx_ay = c.y - a.y;
    float ax_cx = a.x - c.x;

    float denom = bx_cy * ax_cx + cx_bx * (a.y - c.y);

    if (denom * denom < epsilon * epsilon)
        return (Barycentric) { -1.0f, -1.0f, -1.0f };

    __m128 denom_vec = _mm_set1_ps(1.0f / denom);

    __m128 l1 = _mm_mul_ps(
        _mm_add_ps(_mm_mul_ps(_mm_set1_ps(bx_cy), px), _mm_mul_ps(_mm_set1_ps(cx_bx), py)),
        denom_vec);

    __m128 l2 = _mm_mul_ps(
        _mm_add_ps(_mm_mul_ps(_mm_set1_ps(cx_ay), px), _mm_mul_ps(_mm_set1_ps(ax_cx), py)),
        denom_vec);

    __m128 ones = _mm_set1_ps(1.0f);
    __m128 l3 = _mm_sub_ps(_mm_sub_ps(ones, l1), l2);

    float lambda1 = _mm_cvtss_f32(l1);
    float lambda2 = _mm_cvtss_f32(l2);
    float lambda3 = _mm_cvtss_f32(l3);

    return (Barycentric) { lambda1, lambda2, lambda3 };
}

/*
void RasterizeTriangleTextured(
    WindowData* pDat,
    Vector3 pts[3],      // screen.x,y in pixels; .z = NDC.z [-1..+1]
    float invWs[3],      // 1/clip.w at each vertex
    Vector2 uvs[3],      // UV coords [0..1]
    BYTE* texture,       // raw 24-bit BMP data (BGR, row aligned)
    int texWidth,
    int texHeight)
{
    // 1) Compute bounding box in integer pixels
    int minX = (int)fmaxf(0.0f, floorf(fminf(fminf(pts[0].x, pts[1].x), pts[2].x)));
    int maxX = (int)fminf((float)(pDat->width - 1), ceilf(fmaxf(fmaxf(pts[0].x, pts[1].x), pts[2].x)));
    int minY = (int)fmaxf(0.0f, floorf(fminf(fminf(pts[0].y, pts[1].y), pts[2].y)));
    int maxY = (int)fminf((float)(pDat->height - 1), ceilf(fmaxf(fmaxf(pts[0].y, pts[1].y), pts[2].y)));

    Vector2 a = { pts[0].x, pts[0].y };
    Vector2 b = { pts[1].x, pts[1].y };
    Vector2 c = { pts[2].x, pts[2].y };

    // Early exit if degenerate triangle (optional)
    Barycentric dummy = ComputeBarycentricsSIMD(a, b, c, a); // just to compute denom
    if (fabsf(dummy.lambda1 + dummy.lambda2 + dummy.lambda3 - 1.0f) > 1.01f) {
        // Could alternatively check denom inside ComputeBarycentrics
        return;
    }

    // 3) Loop over every pixel in bounding box
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            Vector2 p = { (float)x + 0.5f, (float)y + 0.5f }; // sample center of pixel

            // 3.a) Compute barycentric coordinates using your helper
            Barycentric bary = ComputeBarycentricsSIMD(p, a, b, c);

            // 3.b) Cull pixels outside triangle
            if (bary.lambda1 < 0.0f || bary.lambda2 < 0.0f || bary.lambda3 < 0.0f) {
                continue;
            }

            // 4) Reconstruct NDC.z at pixel
            float ndcZ = bary.lambda1 * pts[0].z +
                bary.lambda2 * pts[1].z +
                bary.lambda3 * pts[2].z;

            int index = y * pDat->width + x;

            // 5) Depth test
            if (ndcZ >= pDat->zBuffer[index]) {
                continue;
            }

            // 6 & 7) Interpolate perspective-correct UV using your helper
            Vector2 uv = InterpolateUV(uvs, invWs, &bary);

            // 8) Clamp UV [0..1]
            uv.x = fmaxf(0.0f, fminf(1.0f, uv.x));
            uv.y = fmaxf(0.0f, fminf(1.0f, uv.y));

            // 9) Convert UV to texel indices
            int texX = (int)(uv.x * (texWidth - 1));
            int texY = (int)((1.0f - uv.y) * (texHeight - 1)); // flip v

            // 10) Fetch texel from BMP texture (4-byte aligned rows)
            int rowBytes = ((texWidth * 3 + 3) & ~3);
            BYTE* pixel = &texture[texY * rowBytes + texX * 3];

            // 11) Write pixel & update zBuffer
            pDat->zBuffer[index] = ndcZ;

            unsigned char* dst = (unsigned char*)pDat->pPixels + index * 4;
            dst[0] = pixel[0];   // B
            dst[1] = pixel[1];   // G
            dst[2] = pixel[2];   // R
            dst[3] = 255;        // A
        }
    }
}
*/

void RasterizeTriangleTextured(
    WindowData* pDat,
    Vector3 pts[3],      // screen coords (x,y in pixels), z = NDC.z [-1..1]
    float invWs[3],      // 1/clip.w at each vertex for perspective correction
    Vector2 uvs[3],      // UV coords [0..1]
    BYTE* texture,       // 24-bit BGR texture data, row aligned
    int texWidth,
    int texHeight,
    float intesity)
{
    // Compute bounding box
    int minX = (int)fmaxf(0.0f, floorf(fminf(fminf(pts[0].x, pts[1].x), pts[2].x)));
    int maxX = (int)fminf(pDat->width - 1.0f, ceilf(fmaxf(fmaxf(pts[0].x, pts[1].x), pts[2].x)));
    int minY = (int)fmaxf(0.0f, floorf(fminf(fminf(pts[0].y, pts[1].y), pts[2].y)));
    int maxY = (int)fminf(pDat->height - 1.0f, ceilf(fmaxf(fmaxf(pts[0].y, pts[1].y), pts[2].y)));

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
    if (fabsf(denom) < 1e-6f)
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

                int idx = y * pDat->width + x;

                if (ndcZ >= pDat->zBuffer[idx]) {
                    // Pixel is occluded
                    // Skip
                }
                else {
                    pDat->zBuffer[idx] = ndcZ;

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

                    // Clamp UV to [0..1]
                    if (u < 0) u = 0;
                    if (u > 1) u = 1;
                    if (v < 0) v = 0;
                    if (v > 1) v = 1;

                    // Sample texture (assuming 24bpp BGR, row aligned to 4 bytes)
                    int texX = (int)(u * (texWidth - 1));
                    int texY = (int)((1.0f - v) * (texHeight - 1)); // flip V

                    int rowBytes = ((texWidth * 3 + 3) & ~3);
                    BYTE* texel = &texture[texY * rowBytes + texX * 3];

                    unsigned char* dst = (unsigned char*)pDat->pPixels + idx * 4;
                    dst[0] = (BYTE)fminf(255.0f, texel[0] * intesity); // B
                    dst[1] = (BYTE)fminf(255.0f, texel[1] * intesity); // G
                    dst[2] = (BYTE)fminf(255.0f, texel[2] * intesity); // R
                    dst[3] = 255;      // A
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

void DrawTriangles(WindowData* pDat,
    Matrix4x4   model,        // model‐to‐world transform
    Matrix4x4   view,         // world‐to‐view transform
    Matrix4x4   projection,   // view‐to‐clip (perspective)
    BYTE* texture)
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
    Vector4 lightWorld4 = pDat->light;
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
            screenPts,          // screen x,y + NDC.z
            invWs,              // 1/clip.w for perspective‐correct UV
            triUVs,             // UV coords
            texture,            // raw BMP data
            16,                 // texWidth (hardcoded)
            16,                 // texHeight (hardcoded)
            intensity           // If you want to modulate by intensity, you could add it here
        );
    }
}
#endif

/******************************************************************************
* WORLD                                                                       *
*******************************************************************************/
#if 1
void UpdatePhysics(WindowData* pDat, float deltaTime)
{
    const float gravity = -9.8f;
    const float groundY = 2.5f;

    if (!pDat->isOnGround) {
        pDat->verticalVelocity += gravity * deltaTime;
        pDat->cameraPos.y += pDat->verticalVelocity * deltaTime;

        if (pDat->cameraPos.y <= groundY) {
            pDat->cameraPos.y = groundY;
            pDat->verticalVelocity = 0.0f;
            pDat->isOnGround = TRUE;
        }
    }
}

void InitWorld(World* world)
{
    world->chunk = (Block*)calloc(1, sizeof(Block) * (WORLD_WIDTH * WORLD_HEIGHT * WORLD_DEPTH));
}

void World_PlaceBlockAt(World* world, int x, int y, int z, Block block)
{
    if (!(world && world->chunk))
        return;

    if (x < 0 || x >= WORLD_WIDTH ||
        y < 0 || y >= WORLD_HEIGHT ||
        z < 0 || z >= WORLD_DEPTH)
        return;

    int index = x + y * WORLD_WIDTH + z * WORLD_WIDTH * WORLD_HEIGHT;
    world->chunk[index] = block;
}

void World_InitFlatGround(World* world, Block groundBlock)
{
    if (world == NULL || world->chunk == NULL)
        return;

    for (int z = 0; z < WORLD_DEPTH; ++z) {
        for (int x = 0; x < WORLD_WIDTH; ++x) {
            World_PlaceBlockAt(world, x, 0, z, groundBlock);
        }
    }
}

void BuildHollowRectangularWall(World* world, Block wallBlock,
    int startX, int startZ,
    int width, int depth,
    int wallHeight)
{
    if (!world || !world->chunk)
        return;

    for (int y = 0; y < wallHeight; ++y) {
        for (int x = startX; x < startX + width; ++x) {
            for (int z = startZ; z < startZ + depth; ++z) {
                // Place blocks only on edges:
                // If we're on the boundary in X or Z axis
                if (x == startX || x == startX + width - 1 ||
                    z == startZ || z == startZ + depth - 1)
                {
                    int index = x + y * WORLD_WIDTH + z * WORLD_WIDTH * WORLD_HEIGHT;

                    // Make sure index is within bounds before placing block
                    if (index >= 0 && index < WORLD_WIDTH * WORLD_HEIGHT * WORLD_DEPTH) {
                        world->chunk[index] = wallBlock;
                    }
                }
            }
        }
    }
}

void BuildRoof(World* world, Block roofBlock)
{
    if (!world || !world->chunk)
        return;

    int startX = 3;
    int startZ = 5;
    int width = 10;
    int depth = 6;
    int roofY = 4; // y = wall height

    for (int x = startX; x < startX + width; ++x) {
        for (int z = startZ; z < startZ + depth; ++z) {
            int index = x + roofY * WORLD_WIDTH + z * WORLD_WIDTH * WORLD_HEIGHT;

            if (index >= 0 && index < WORLD_WIDTH * WORLD_HEIGHT * WORLD_DEPTH) {
                world->chunk[index] = roofBlock;
            }
        }
    }
}

void BuildTriangularRoof(World* world, Block roofBlock,
    int startX, int startZ, int width, int depth, int wallHeight)
{
    if (!world || !world->chunk)
        return;

    int maxSlope = depth / 2; // Determines the height of the triangular roof

    for (int y = 0; y <= maxSlope; ++y) {
        int layerStartZ = startZ + y;
        int layerEndZ = startZ + depth - 1 - y;

        if (layerStartZ > layerEndZ)
            break; // Reached the tip of the triangle

        int roofY = wallHeight + y;

        for (int z = layerStartZ; z <= layerEndZ; ++z) {
            for (int x = startX; x < startX + width; ++x) {
                World_PlaceBlockAt(world, x, roofY, z, roofBlock);
            }
        }
    }
}

void BuildHouse(World* world, Block wallBlock, Block roofBlock)
{
    int startX = 3;
    int startZ = 5;
    int width = 10;
    int depth = 10;
    int height = 5;

    BuildHollowRectangularWall(world, wallBlock, startX, startZ, width, depth, height);
    BuildTriangularRoof(world, roofBlock, startX - 1, startZ - 1, width + 2, depth + 2, height);
}

void UpdateSunDirection(WindowData* pDat, float currentTimeSeconds, float cycleSpeed) {
    // Base light direction (e.g., overhead at noon)
    Vector4 baseSunDirection = { 0.0f, -1.0f, 0.0f, 0.0f }; // w = 0 means it's a direction

    // Compute rotation angle around X (simulate sun arc over time)
    float angle = fmodf(currentTimeSeconds * cycleSpeed, 2.0f * 3.14f);

    // Build rotation matrix around X axis
    Matrix4x4 rotX = RotationX(angle);
    Matrix4x4 rotY = RotationZ(angle);

    Matrix4x4 rot = MatrixMultiply(rotX, rotY);

    // Rotate base direction
    Vector4 rotatedLight = MultiplyMatrixVector(rot, baseSunDirection);

    // Update light direction in pDat
    pDat->light = rotatedLight;
}

#endif
