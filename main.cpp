#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdbool.h>

// Константы окна и параметры куба
#define WIDTH 640
#define HEIGHT 480
#define FOV 256.0f
#define VIEWER_DISTANCE 4.0f

// Структуры
typedef struct {
    float x, y, z;
} Vector3;

typedef struct {
    int v1, v2, v3;
    COLORREF color;
} Triangle;

// Глобальные переменные

static Vector3 g_vertices[8];
static Triangle g_triangles[12];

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
} WindowData;

/******************************************************************************
 * FORWARD DECLARATIONS                                                       *
 ******************************************************************************/
#if 1
// GUI forward declarations
#if 1
int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ PWSTR pCmdLine, _In_ int nCmdShow);
BOOL RegisterSpinCubeClass(HINSTANCE hInstance);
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
Vector3 Project(WindowData* pDat, Vector3 v);
bool IsTriangleVisible(Vector3* pts, Vector3 cameraPos);
Vector3 RotateVertex(Vector3 v, float ax, float ay);
Vector3 ComputeNormal(Vector3 a, Vector3 b, Vector3 c);
#endif

// Backbuffer forward declarations
#if 1
bool CreateBackbuffer(WindowData* pDat, HWND hwnd);
bool ReinitBackbuffer(WindowData* pDat, HWND hwnd);
void CleanupBackbuffer(WindowData* pDat);
#endif

// Model loading forward declarations
#if 1
void InitCube();
#endif

// Rendering forward declarations
#if 1
void ClearBackbufferWithWhite(WindowData* pDat);
void ClearZBuffer(WindowData* pDat);
void DrawPixel(WindowData* pDat, int x, int y, float z, COLORREF color);
void RasterizeTriangle(WindowData* pDat, Vector3* pts, float* zvals, COLORREF color);
void DrawCube(WindowData* pDat);
void DrawTriangleStrip(WindowData* pDat);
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

        if (!CreateBackbuffer(pDat, hwnd)) {
            MessageBox(hwnd, L"Failed to create backbuffer!", L"Error", MB_ICONERROR);
            return FALSE;
        }
        InitCube();

        return TRUE;
    }
    else {
        pDat = (WindowData*)GetWindowLongPtr(hwnd, 0);
    }

    switch (msg) {
    case WM_SIZE:
        ReinitBackbuffer(pDat, hwnd);
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // Рисуем вращающийся куб
        DrawTriangleStrip(pDat);

        // Копируем из backbuffer в окно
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

// Проекция с проверкой деления на ноль и отрицательных значений
Vector3 Project(WindowData* pDat, Vector3 v) {
    float denom = VIEWER_DISTANCE + v.z;
    if (denom < 0.1f) denom = 0.1f; // безопасное значение

    float factor = FOV / denom;

    return (Vector3) {
        v.x* factor + pDat->width / 2.0f,
            -v.y * factor + pDat->height / 2.0f,
            v.z
    };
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
void InitCube() {
    float s = 1.0f;

    // Вершины куба (центрирован в начале координат)
    g_vertices[0] = (Vector3){ -s, -s, -s };
    g_vertices[1] = (Vector3){ s, -s, -s };
    g_vertices[2] = (Vector3){ s,  s, -s };
    g_vertices[3] = (Vector3){ -s,  s, -s };
    g_vertices[4] = (Vector3){ -s, -s,  s };
    g_vertices[5] = (Vector3){ s, -s,  s };
    g_vertices[6] = (Vector3){ s,  s,  s };
    g_vertices[7] = (Vector3){ -s,  s,  s };

    // Цвета граней (по одной на каждую)
    COLORREF colors[6] = {
        RGB(255, 0, 0),     // Задняя грань (красная)
        RGB(0, 255, 0),     // Передняя грань (зелёная)
        RGB(0, 0, 255),     // Нижняя грань (синяя)
        RGB(255, 255, 0),   // Верхняя грань (жёлтая)
        RGB(0, 255, 255),   // Правая грань (голубая)
        RGB(255, 0, 255)    // Левая грань (пурпурная)
    };

    // Индексы треугольников — CCW при взгляде снаружи куба
    int t[12][3] = {
        // Задняя грань (z = -s)
        {0, 2, 1}, {0, 3, 2},
        // Передняя грань (z = +s)
        {4, 5, 6}, {4, 6, 7},
        // Нижняя грань (y = -s)
        {0, 1, 5}, {0, 5, 4},
        // Верхняя грань (y = +s)
        {3, 7, 6}, {3, 6, 2},
        // Правая грань (x = +s)
        {1, 2, 6}, {1, 6, 5},
        // Левая грань (x = -s)
        {0, 4, 7}, {0, 7, 3}
    };

    for (int i = 0; i < 12; i++) {
        g_triangles[i].v1 = t[i][0];
        g_triangles[i].v2 = t[i][1];
        g_triangles[i].v3 = t[i][2];
        g_triangles[i].color = colors[i / 2]; // Каждая пара треугольников — одна грань
    }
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
            pDat->zBuffer[i] = -1e30f;  // Очень маленькое значение для глубины
    }
}

// Отрисовка пикселя с учетом Z-буфера
void DrawPixel(WindowData* pDat, int x, int y, float z, COLORREF color) {
    if (x < 0 || x >= pDat->width || y < 0 || y >= pDat->height)
        return;
    int index = y * pDat->width + x;
    if (z > pDat->zBuffer[index]) {
        pDat->zBuffer[index] = z;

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

// Отрисовка всего куба
void DrawCube(WindowData* pDat) {
    ClearBackbufferWithWhite(pDat);
    ClearZBuffer(pDat);

    Vector3 lightDir = Normalize((Vector3) { -1.0f, 1.0f, -1.0f }); // Свет направлен на камеру

    for (int i = 0; i < 12; i++) {
        Vector3 v1 = RotateVertex(g_vertices[g_triangles[i].v1], angleX, angleY);
        Vector3 v2 = RotateVertex(g_vertices[g_triangles[i].v2], angleX, angleY);
        Vector3 v3 = RotateVertex(g_vertices[g_triangles[i].v3], angleX, angleY);

        Vector3 normal = ComputeNormal(v1, v2, v3);


        // Интенсивность освещения - скалярное произведение нормали и направления света
        float intensity = normal.x * lightDir.x + normal.y * lightDir.y + normal.z * lightDir.z;
        if (intensity < 0.1f) intensity = 0.1f;

        COLORREF shadedColor = ShadeColor(g_triangles[i].color, intensity);

        Vector3 p1 = Project(pDat, v1);
        Vector3 p2 = Project(pDat, v2);
        Vector3 p3 = Project(pDat, v3);

        Vector3 pts[3] = { v1, v2, v3 }; // до проекции
        Vector3 screenPts[3] = { p1, p2, p3 }; // после проекции

        Vector3 cameraPos = { 0.0f, 0.0f, VIEWER_DISTANCE };
        float zvals[3] = { v1.z, v2.z, v3.z };

        if (IsTriangleVisible(pts, cameraPos)) {
            RasterizeTriangle(pDat, screenPts, zvals, shadedColor);
        }
    }
}

void DrawTriangleStrip(WindowData* pDat)
{
    ClearBackbufferWithWhite(pDat);
    ClearZBuffer(pDat);

    Vector3 lightDir = Normalize((Vector3) { -1.0f, 1.0f, -1.0f }); // Свет направлен на камеру

    int g_vertex_strip[] = {
        0, 1, 3, 2, 6, 1, 5, 0, 4, 3, 7, 6, 4, 5
    };
    int g_strip_count = 14;

    for (int i = 0; i < g_strip_count - 2; i++) {
        int i0 = g_vertex_strip[i];
        int i1 = g_vertex_strip[i + 1];
        int i2 = g_vertex_strip[i + 2];

        // Winding order alternates on each triangle in a strip
        Vector3 v1 = RotateVertex(g_vertices[(i % 2 == 0) ? i0 : i1], angleX, angleY);
        Vector3 v2 = RotateVertex(g_vertices[i2], angleX, angleY);
        Vector3 v3 = RotateVertex(g_vertices[(i % 2 == 0) ? i1 : i0], angleX, angleY);
        

        Vector3 normal = ComputeNormal(v1, v2, v3);
        float intensity = DotProduct(normal, lightDir);
        if (intensity < 0.1f) intensity = 0.1f;

        COLORREF shadedColor = ShadeColor(RGB(100, 100, 255), intensity);

        Vector3 p1 = Project(pDat, v1);
        Vector3 p2 = Project(pDat, v2);
        Vector3 p3 = Project(pDat, v3);

        Vector3 pts[3] = { v1, v2, v3 };
        Vector3 screenPts[3] = { p1, p2, p3 };
        float zvals[3] = { v1.z, v2.z, v3.z };
        Vector3 cameraPos = { 0.0f, 0.0f, VIEWER_DISTANCE };

        if (IsTriangleVisible(pts, cameraPos)) {
            RasterizeTriangle(pDat, screenPts, zvals, shadedColor);
        }
    }
}
#endif
