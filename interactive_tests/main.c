#include <Windows.h>
#include "../wincraft.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include "resource.h"

#include "../wincraft.h"

#define RECTWIDTH(rc) ((rc).right - (rc).left)
#define RECTHEIGHT(rc) ((rc).bottom - (rc).top)

static const WCHAR g_cszClassName[] = L"{49e3530c-3647-4a9d-a970-a002fb0bac74}";

typedef struct _WindowData {
    HWND hWnd;
    GameState* pState;
    const PlatformCbk* winPlatformCbk;

    POINT ptTestCursor;
    float rot;
} WindowData;

void Win32_SetCursorCapture(void* userdata, bool enabled)
{
//    if (userdata == NULL)
//        return;
//
//    WindowData* pDat = (WindowData*)userdata;
//
//    if (enabled)
//    {
//        SetCapture(pDat->hWnd);
//
//        RECT clientRect;
//        GetClientRect(pDat->hWnd, &clientRect);
//        POINT ul = { clientRect.left, clientRect.top };
//        POINT lr = { clientRect.right, clientRect.bottom };
//
//        ClientToScreen(pDat->hWnd, &ul);
//        ClientToScreen(pDat->hWnd, &lr);
//
//        RECT screenRect = { ul.x, ul.y, lr.x, lr.y };
//        ClipCursor(&screenRect);
//    }
//    else
//    {
//        ReleaseCapture();
//        ClipCursor(NULL);
//    }
}

void Win32_SetCursorVisible(void* userdata, bool visible)
{
//     static int visibilityCounter = 0;
// 
//     if (visible) {
//         while (ShowCursor(TRUE) < 0);  // increment until cursor is visible
//     }
//     else {
//         while (ShowCursor(FALSE) >= 0); // decrement until cursor is hidden
//     }
}

void Win32_RecenterMouse(void* userdata, int clientX, int clientY)
{
    if (userdata == NULL)
        return;

    WindowData* pDat = (WindowData*)userdata;

    pDat->ptTestCursor.x = clientX;
    pDat->ptTestCursor.y = clientY;
}

void InitFlatWorld(World* world)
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

            GenerateChunk(chunk);  // Fill with content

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

    world->worldType = WORLD_TYPE_FLAT;

    world->oldBlocks = NULL;
}


bool GameState_ReinitProjection(GameState* pState)
{
    // Init projection
    float fovRadians = pState->fov * ((float)M_PI / 180.0f);
    float aspect = (float)pState->renderWidth / (float)pState->renderHeight;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;
    pState->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);
}

bool GameState_SetFOV(GameState* pState, float fov)
{
    pState->fov = fov;
    GameState_ReinitProjection(pState);
}

float GameState_GetFOV(GameState* pState)
{
    return pState->fov;
}

void GameState_SetYaw(GameState* pState, float newYaw)
{
    pState->yaw = newYaw;
}

void GameState_SetPitch(GameState* pState, float newPitch)
{
    pState->pitch = newPitch;
}

bool GameState_InitTestInstance(GameState* pState)
{
    GameState_MinimalInit(pState);

    GameState_SetFOV(pState, 170.0f);
    GameState_ReinitProjection(pState);
    

    // Set buffer size
    pState->screenWidth = WIDTH;
    pState->screenHeight = HEIGHT;
    pState->renderWidth = WIDTH / 2;
    pState->renderHeight = HEIGHT / 2;

    // Create backbuffer
    if (!RecreateBackbuffer(pState, pState->screenWidth, pState->screenHeight, pState->renderWidth, pState->renderHeight))
        return FALSE;

    InitFlatWorld(&pState->world);

    

    return TRUE;
}

BOOL OnCreate(WindowData* pDat, HWND hwnd, LPCREATESTRUCT lpcs)
{
    if (!pDat)
        return FALSE;

    static const PlatformCbk s_winPlatformCbk = {
        .SetCursorCapture = Win32_SetCursorCapture,
        .SetCursorVisible = Win32_SetCursorVisible,
        .RecenterMouse = Win32_RecenterMouse
    };

    pDat->hWnd = hwnd;

    pDat->pState->platformCbk = &s_winPlatformCbk;
    pDat->pState->platformUserData = pDat;

    if (!GameState_InitTestInstance(pDat->pState))
        return FALSE;



    return TRUE;
}

void OnSize(WindowData* pDat, UINT message, WPARAM wParam, LPARAM lParam)
{
    unsigned int cx = (unsigned int)(short)LOWORD(lParam);
    unsigned int cy = (unsigned int)(short)HIWORD(lParam);

    GameState_BufferSizeChange(pDat->pState, cx - 256, cy);
    InvalidateRect(pDat->hWnd, NULL, TRUE);
}

void OnPaint(WindowData* pDat)
{
    if (pDat == NULL)
        return;

    if (pDat->hWnd == NULL || !IsWindow(pDat->hWnd))
        return;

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



    HWND hwnd = pDat->hWnd;
    GameState* pState = pDat->pState;

    RECT rcClient;
    GetClientRect(pDat->hWnd, &rcClient);

    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);

    GameState_Draw(pState);

    BitBlt(hdc, 0, 0, RECTWIDTH(rcClient) - 256, RECTHEIGHT(rcClient), GameState_GetBackbuffer(pState), 0, 0, SRCCOPY);

    HICON hIcon = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_ICON1));

    pDat->ptTestCursor.x = pDat->pState->screenWidth / 2;
    pDat->ptTestCursor.y = pDat->pState->screenHeight / 2;

    int x = pDat->ptTestCursor.x + sin(pDat->rot) * 32;
    int y = pDat->ptTestCursor.y + cos(pDat->rot) * 32;

    pDat->rot += deltaTime;
    DrawIcon(hdc, x, y, hIcon);

    {
        InputEvent evt = {
            .type = INPUT_MOUSE_MOVE,
            .mousePos = {.x = x, .y = y }
        };
    
        Game_PushInputEvent(pDat->pState, &evt);
    }

    // GameState_SetPitch(pState, -90.0f * (float)M_PI / 180.f);

    EndPaint(hwnd, &ps);
}

void OnMouseDown(WindowData* pDat, UINT msg, WPARAM wParam)
{
    InputEvent evt = { .type = INPUT_MOUSE_BUTTON_DOWN };
    switch (msg)
    {
    case WM_LBUTTONDOWN:
        evt.mouseButton.button = MOUSE_BUTTON_LEFT;
        break;
    case WM_RBUTTONDOWN:
        evt.mouseButton.button = MOUSE_BUTTON_RIGHT;
        break;
    case WM_MBUTTONDOWN:
        evt.mouseButton.button = MOUSE_BUTTON_MIDDLE;
        break;
    case WM_XBUTTONDOWN:
        evt.mouseButton.button = (GET_XBUTTON_WPARAM(wParam) == XBUTTON1) ? MOUSE_BUTTON_X1 : MOUSE_BUTTON_X2;
        break;
    }
    Game_PushInputEvent(pDat->pState, &evt);
}

void OnMouseUp(WindowData* pDat, UINT msg, WPARAM wParam)
{
    InputEvent evt = { .type = INPUT_MOUSE_BUTTON_UP };
    switch (msg)
    {
    case WM_LBUTTONUP:
        evt.mouseButton.button = MOUSE_BUTTON_LEFT;
        break;
    case WM_RBUTTONUP:
        evt.mouseButton.button = MOUSE_BUTTON_RIGHT;
        break;
    case WM_MBUTTONUP:
        evt.mouseButton.button = MOUSE_BUTTON_MIDDLE;
        break;
    case WM_XBUTTONUP:
        evt.mouseButton.button = (GET_XBUTTON_WPARAM(wParam) == XBUTTON1) ? MOUSE_BUTTON_X1 : MOUSE_BUTTON_X2;
        break;
    }
    Game_PushInputEvent(pDat->pState, &evt);
}

void OnMouseMove(WindowData* pDat, int x, int y)
{
    // pDat->ptTestCursor.x = x;
    // pDat->ptTestCursor.y = y;

    // InputEvent evt = {
    //     .type = INPUT_MOUSE_MOVE,
    //     .mousePos = {.x = x, .y = y }
    // };
    // 
    // Game_PushInputEvent(pDat->pState, &evt);
    return 0;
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
            pDat->hWnd = hwnd;
        }

        pDat->pState = GameState_Alloc();
        if (pDat->pState == NULL)
            return FALSE;

        return OnCreate(pDat, hwnd, (LPCREATESTRUCT)lParam);
    }
    else {
        pDat = (WindowData*)GetWindowLongPtr(hwnd, 0);
    }

    switch (msg) {
    case WM_SIZE:
        OnSize(pDat, msg, wParam, lParam);
        return 0;

    case WM_KEYUP:
    {
        InputEvent evt = { .type = INPUT_KEY_UP, .keyEvent = {.key = wParam } };
        Game_PushInputEvent(pDat->pState, &evt);
        break;
    }

    case WM_KEYDOWN:
    {
        InputEvent evt = { .type = INPUT_KEY_DOWN, .keyEvent = {.key = wParam } };
        Game_PushInputEvent(pDat->pState, &evt);
        break;
    }

    case WM_MOUSEWHEEL:
    {
        int x = (int)(short)LOWORD(lParam);
        int y = (int)(short)HIWORD(lParam);
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);

        InputEvent evt = { .type = INPUT_MOUSE_WHEEL, .mouseWheel = {
            .delta = delta, .x = x, .y = y } };
        Game_PushInputEvent(pDat->pState, &evt);
        return 0;
    }

    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_XBUTTONDOWN:
    {
        OnMouseDown(pDat, msg, wParam);
        return 0;
    }

    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
    case WM_XBUTTONUP:
    {
        OnMouseUp(pDat, msg, wParam);
        break;
    }

    case WM_MOUSEMOVE:
        OnMouseMove(pDat, (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
        break;

    // case WM_ERASEBKGND:
    //     return NULL;

    case WM_PAINT:
        OnPaint(pDat);
        return 0;

    case WM_DESTROY:
        if (pDat)
            free(pDat);
        pDat = NULL;
        SetWindowLongPtr(hwnd, 0, (LONG_PTR)NULL);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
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

void CALLBACK TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) {
    InvalidateRect(hwnd, NULL, FALSE);
}

int main()
{
    return wWinMain(GetModuleHandle(NULL), NULL, NULL, SW_SHOWNORMAL);
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ PWSTR pCmdLine, _In_ int nCmdShow)
{

    RegisterSpinCubeClass(hInstance);

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    RECT rcWindow = { 0 };
    rcWindow.right = WIDTH;
    rcWindow.bottom = HEIGHT;
    AdjustWindowRect(&rcWindow, WS_OVERLAPPEDWINDOW, FALSE);

    int x = (screenWidth - RECTWIDTH(rcWindow)) / 2;
    int y = (screenHeight - RECTHEIGHT(rcWindow)) / 2;

    HWND hWnd = CreateWindowEx(0, g_cszClassName, g_cszClassName, WS_OVERLAPPEDWINDOW,
        x, y, RECTWIDTH(rcWindow), RECTHEIGHT(rcWindow),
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
