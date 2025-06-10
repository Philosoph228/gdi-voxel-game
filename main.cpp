#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <float.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>
#include <stdint.h>
#include "khash.h"

#include "mathlib/mathlib.h"

#define PERLIN_TABLE_SIZE 256

static int permutations[PERLIN_TABLE_SIZE * 2];

static void init_perlin_noise(int seed) {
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

static double fade(double t) {
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

static double lerp(double t, double a, double b) {
    return a + t * (b - a);
}

static double grad(int hash, double x, double y, double z) {
    int h = hash & 15;
    double u = h < 8 ? x : y;
    double v = h < 4 ? y : (h == 12 || h == 14 ? x : z);
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
}

uint64_t HashChunkCoord(int x, int z) {
    uint64_t hx = (uint32_t)x;
    uint64_t hz = (uint32_t)z;
    return (hx * 73856093) ^ (hz * 19349663);
}

// Main noise function
double perlin_noise(double x, double y, double z) {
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


// Константы окна и параметры куба
#define WIDTH 854
#define HEIGHT 480

BOOL g_debugBreak = FALSE;

#define DEBUG_BREAK() do { if(g_debugBreak) DebugBreak(); } while (0)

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
    BYTE blockId;
} Block;

#define CHUNK_SIZE    16
#define CHUNK_HEIGHT     128

#define BLOCK_AT(chunk, x, y, z) ((chunk)->blocks[(x) + (z) * CHUNK_SIZE + (y) * CHUNK_SIZE * CHUNK_SIZE])

#define CHUNK_INDEX(x, y, z) ((x) + (z) * CHUNK_SIZE + (y) * CHUNK_SIZE * CHUNK_SIZE)

typedef struct {
    int x, y, z;
    int dx, dy, dz;
    int face;
    uint8_t blockId;
} Quad;

typedef struct {
    Quad* quads;       // pointer to heap‐allocated quads
    size_t count;       // how many quads we actually have
    size_t capacity;    // how many quads the buffer can hold
} ChunkMesh;

typedef struct Chunk {
    Block blocks[CHUNK_SIZE * CHUNK_HEIGHT * CHUNK_SIZE];
    BOOL dirty;
    int worldX;
    int worldY;
    int worldZ;
    ChunkMesh* mesh;
} Chunk, * PChunk;

KHASH_MAP_INIT_INT64(chunks_u64, PChunk)

typedef struct {
    khash_t(chunks_u64)* chunks;
    Block* oldBlocks;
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

    BYTE** textures;
    Object object;
    Vector3 cameraPos;
    Vector3 forward;
    Vector3 flatForward;
    Vector3 right;
    BOOL bMouseCaptured;
    POINT lastMousePos;
    float yaw;
    float pitch;
    Matrix4x4 projection;
    World world;
    Vector4 light;
    bool enableClipping;
    bool enableWireframe;
    bool advancedFaceCulling;
    bool flying;
    bool skipNextMouseDelta;
    bool showDebugScreen;
    bool greedyMeshRender;
    BYTE placeBlockId;
    float fov;
    Vector3 velocity;
    BOOL keyDown[256];

    unsigned int polyCount;

    Chunk* renderChunks[3][3];
    int cachedChunkX;
    int cachedChunkZ;

    float cameraFootY;       // Camera's foot position
    float verticalVelocity;  // Y-axis velocity (for jump/gravity)
    BOOL  isOnGround;        // Is camera touching ground

    BOOL localCacheReady;
} WindowData;


#define WORLD_WIDTH 64
#define WORLD_HEIGHT 128
#define WORLD_DEPTH 64

enum BlockId {
    BLOCK_AIR,
    BLOCK_STONE,
    BLOCK_GRASS,
    BLOCK_DIRT,
    BLOCK_COBBLESTONE,
    BLOCK_PLANKS,
    BLOCK_GOLD,
    BLOCK_IRON,
    BLOCK_DOUBLE_SLAB,
    BLOCK_BRICKS,
    BLOCK_MOSSY_COBBLESTONE,
    BLOCK_OBSIDIAN,
    BLOCK_GRASS_SIDE,
    BLOCK_GLASS,
    BLOCK_LEAVES,
    BLOCK_LOG,
    BLOCK_LOG_TOP,
    BLOCK_GRASS_SIDE_OVERLAY,
    BLOCK_COUNT
};

__forceinline BOOL Block_IsTransparentBlockId(enum BlockId blockId)
{
    return blockId == BLOCK_AIR || blockId == BLOCK_GLASS || blockId == BLOCK_LEAVES;
}

__forceinline BOOL Block_IsTransparentBlock(Block block)
{
    return Block_IsTransparentBlockId(block.blockId);
}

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
void DrawLine3D_ZBuffer(WindowData* pDat, Matrix4x4 view, Matrix4x4 proj, Vector3 a, Vector3 b, COLORREF color);
void DrawLine(WindowData* pDat, int x0, int y0, int x1, int y1, BYTE r, BYTE g, BYTE b);
void DrawPixel(WindowData* pDat, int x, int y, float z, COLORREF color);
void DrawCube(WindowData* pDat,
    Matrix4x4   model,          // model-to-world transform
    Matrix4x4   view,           // world-to-view tranform
    Matrix4x4   projection,     // view-to-clip (perspective)
    BYTE* texture,
    int visibleFaces,
    Vector3 worldPos);
void DrawTriangles(WindowData* pDat, Matrix4x4 model, Matrix4x4 view, Matrix4x4 projection, BYTE* texture);
void DrawQuad(WindowData* pDat,
    Matrix4x4 model,
    Matrix4x4 view,
    Matrix4x4 projection,
    BYTE* baseTexture,
    int face,
    enum BlockId blockId,
    Vector3 worldPos,
    int dx, int dy, int dz);
#endif

// World forward declarations
#if 1
void MarkChunkDirtyAtWorldPos(World* world, int wx, int wy, int wz);
void ResolveCollision(WindowData* pDat, Vector3* currentPos, Vector3* nextPos, BOOL* outIsOnGround);
void UpdatePhysics(WindowData* pDat, float deltaTime);
bool RaycastBlock(
    World* world,
    Vector3 origin,
    Vector3 direction,
    float maxDistance,
    Vector3* hitPos,
    Vector3* hitNormal,
    Block** outBlock);
void InitWorld(World* world);
Chunk* World_GetChunkAt(World* world, int cx, int cz);
bool LocalCache_IsAABBBlocked(Chunk* renderChunks[3][3], Vector3 min, Vector3 max);
bool World_IsAABBBlocked(World* world, Vector3 min, Vector3 max);
Block* LocalCache_GetBlock(WindowData* pDat, int wx, int wy, int wz);
bool World_BlockSolidAt(World* world, int x, int y, int z);
void RenderVisibleChunks(WindowData* pDat, Matrix4x4 view);
void RenderWorld(WindowData* pDat, Matrix4x4 view);
Block* Chunk_GetBlock(Chunk* chunk, int x, int y, int z);
Block* World_GetBlockAt(World* world, int x, int y, int z);
void RegenerateCurrentChunk(WindowData* pDat);
void World_InitFlatGround(World* world, Block groundBlock);
void World_AddChunk(World* world, int chunkX, int chunkZ);
void EnsureChunksAroundCamera(World* world, Vector3 cameraPos);
void BuildHollowRectangularWall(World* world, Block wallBlock,
    int startX, int startY, int startZ,
    int width, int height, int depth);
void BuildTriangularRoof(World* world, Block roofBlock,
    int startX, int startY, int startZ,
    int width, int depth, int wallHeight);
void BuildHouse(World* world, Block wallBlock, Block roofBlock);
void UpdateSunDirection(WindowData* pDat, float currentTimeSeconds, float cycleSpeed);
ChunkMesh GreedyMeshChunk(Chunk* chunk, Chunk* neighbors[6]);
void UpdateRenderChunks(WindowData* pDat);
#endif

#endif

/******************************************************************************
 * GUI                                                                        *
 ******************************************************************************/

static const WCHAR g_cszClassName[] = L"{49e3530c-3647-4a9d-a970-a002fb0bac74}";

#if 1
int main()
{
    return wWinMain(GetModuleHandle(NULL), NULL, NULL, SW_SHOWNORMAL);
}

// WinMain
int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ PWSTR pCmdLine, _In_ int nCmdShow) {

    srand(65535);

    init_perlin_noise(65535);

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

#pragma push(pack, 1)
typedef struct Settings {
    Vector3 cameraPos;
    float yaw;
    float pitch;
    float fov;
} Settings;
#pragma pop(pack)

void SaveSettings(WindowData* pDat)
{
    Settings settings = { 0 };

    settings.cameraPos = pDat->cameraPos;
    settings.yaw = pDat->yaw;
    settings.pitch = pDat->pitch;
    settings.fov = pDat->fov;

    FILE* fp = fopen("settings.dat", "wb");
    if (fp == NULL)
    {
        return;
    }

    fwrite(&settings, sizeof(Settings), 1, fp);

    fclose(fp);
}

void LoadSettings(WindowData* pDat)
{
    Settings settings = { 0 };

    FILE* fp = fopen("settings.dat", "rb");
    if (fp == NULL)
    {
        return;
    }

    fread(&settings, sizeof(Settings), 1, fp);

    pDat->cameraPos = settings.cameraPos;
    pDat->yaw = settings.yaw;
    pDat->pitch = settings.pitch;
    pDat->fov = settings.fov;

    fclose(fp);
}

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

void DrawCubeWireframe(WindowData* pDat,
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
            DrawLine3D_ZBuffer(pDat, view, projection, worldCorners[a], worldCorners[b], color);
        }
    }
}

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
            pDat->textures = calloc(BLOCK_COUNT, sizeof(BYTE*));
            if (!pDat->textures)
            {
                DestroyWindow(hwnd);
                return FALSE;
            }

            int w, h;
            pDat->textures[BLOCK_STONE] = LoadBMP("textures/stone.bmp", &w, &h);
            pDat->textures[BLOCK_GRASS] = LoadBMP("textures/grass.bmp", &w, &h);
            pDat->textures[BLOCK_DIRT] = LoadBMP("textures/dirt.bmp", &w, &h);
            pDat->textures[BLOCK_COBBLESTONE] = LoadBMP("textures/cobblestone.bmp", &w, &h);
            pDat->textures[BLOCK_PLANKS] = LoadBMP("textures/planks.bmp", &w, &h);
            pDat->textures[BLOCK_GOLD] = LoadBMP("textures/gold.bmp", &w, &h);
            pDat->textures[BLOCK_IRON] = LoadBMP("textures/iron.bmp", &w, &h);
            pDat->textures[BLOCK_DOUBLE_SLAB] = LoadBMP("textures/double_slab.bmp", &w, &h);
            pDat->textures[BLOCK_BRICKS] = LoadBMP("textures/bricks.bmp", &w, &h);
            pDat->textures[BLOCK_MOSSY_COBBLESTONE] = LoadBMP("textures/mossy_cobblestone.bmp", &w, &h);
            pDat->textures[BLOCK_OBSIDIAN] = LoadBMP("textures/obsidian.bmp", &w, &h);
            pDat->textures[BLOCK_GRASS_SIDE] = LoadBMP("textures/grass_block_side.bmp", &w, &h);
            pDat->textures[BLOCK_GLASS] = LoadBMP("textures/glass.bmp", &w, &h);
            pDat->textures[BLOCK_LEAVES] = LoadBMP("textures/leaves.bmp", &w, &h);
            pDat->textures[BLOCK_LOG] = LoadBMP("textures/oak_log.bmp", &w, &h);
            pDat->textures[BLOCK_LOG_TOP] = LoadBMP("textures/oak_log_top.bmp", &w, &h);
            pDat->textures[BLOCK_GRASS_SIDE_OVERLAY] = LoadBMP("textures/grass_block_side_overlay.bmp", &w, &h);
        }


        LoadSettings(pDat);

        float fovRadians = pDat->fov * (3.1415f / 180.0f);
        float aspect = (float)WIDTH / (float)HEIGHT;
        float nearPlane = 0.1f;
        float farPlane = 1000.0f;

        pDat->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);

        /*
        {
            Vector3 toTarget = Normalize((Vector3) {
                0.0f - pDat->cameraPos.x,
                    0.0f - pDat->cameraPos.y,
                    0.0f - pDat->cameraPos.z
            });
            pDat->pitch = asinf(toTarget.y);
            pDat->yaw = atan2f(toTarget.x, toTarget.z);
        }
        */

        if (!CreateBackbuffer(pDat, hwnd)) {
            MessageBox(hwnd, L"Failed to create backbuffer!", L"Error", MB_ICONERROR);
            return FALSE;
        }

        pDat->placeBlockId = BLOCK_DIRT;
        pDat->light = (Vector4){ 0.0f, -1.0f, 0.0f, 0.0f };
        pDat->skipNextMouseDelta = false;
        pDat->object = LoadOBJ("teapot2.obj");
        pDat->enableWireframe = false;
        pDat->enableClipping = true;

        if (!LoadWorld(&pDat->world))
        {
            InitWorld(&pDat->world);
        }
        // //World_PlaceBlockAt(&pDat->world, 0, 0, 0, (Block) {.pTexture = pDat->bricksTexture});
        // World_InitFlatGround(&pDat->world, (Block) { .blockId = BLOCK_DIRT });
        // BuildHouse(&pDat->world, (Block) { .blockId = BLOCK_PLANKS }, (Block) { .blockId = BLOCK_BRICKS });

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

        float fovDegrees = pDat->fov;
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
        if (pDat->bMouseCaptured)
        {
            Vector3 hitBlock, normal;
            Block* block = NULL;

            Vector3 headPos = pDat->cameraPos;
            headPos.y += 1.0f;
            if (RaycastBlock(&pDat->world, headPos, pDat->forward, 10.0f, &hitBlock, &normal, &block)) {
                printf("Hit block at (%.1f, %.1f, %.1f)\n", hitBlock.x, hitBlock.y, hitBlock.z);

                // Example: highlight it or remove it
                block->blockId = BLOCK_AIR;
                MarkChunkDirtyAtWorldPos(&pDat->world, hitBlock.x, hitBlock.y, hitBlock.z);
            }
        }
        else {
            SetCapture(hwnd);
            pDat->bMouseCaptured = TRUE;

            RECT rcClient = { 0 };
            GetClientRect(hwnd, &rcClient);

            POINT center = { RECTWIDTH(rcClient) / 2, RECTHEIGHT(rcClient) / 2 };
            ClientToScreen(hwnd, &center);
            SetCursorPos(center.x, center.y);

            pDat->lastMousePos = center;
            pDat->skipNextMouseDelta = TRUE;  // 🚨 prevent spike after regrab
            ShowCursor(FALSE);
        }

    }
    return 0;

    case WM_MOUSEWHEEL:
    {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);

        if (delta > 0)
        {
            // Scroll up = next block
            pDat->placeBlockId = (pDat->placeBlockId + 1) % BLOCK_COUNT;
        }
        else if (delta < 0)
        {
            // Scroll down = previous block
            pDat->placeBlockId = (pDat->placeBlockId - 1 + BLOCK_COUNT) % BLOCK_COUNT;
        }
        return 0;
    }

    case WM_MBUTTONDOWN:
    {

        Vector3 hitBlock, normal;
        Block* block = NULL;
        Vector3 headPos = pDat->cameraPos;
        headPos.y += 1.0f;
        if (RaycastBlock(&pDat->world, headPos, pDat->forward, 10.0f, &hitBlock, &normal, &block))
        {
            if (block && block->blockId != BLOCK_AIR)
            {
                pDat->placeBlockId = block->blockId;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
    }
    break;

    case WM_RBUTTONDOWN:
    {
        if (!pDat->bMouseCaptured)
            break;

        Vector3 hitBlock, normal;
        Block* hit = NULL;

        Vector3 headPos = pDat->cameraPos;
        headPos.y += 1.0f;
        if (RaycastBlock(&pDat->world, headPos, pDat->forward, 10.0f, &hitBlock, &normal, &hit)) {

            // Calculate new block position on the face hit
            int nx = (int)(hitBlock.x + normal.x);
            int ny = (int)(hitBlock.y + normal.y);
            int nz = (int)(hitBlock.z + normal.z);

            // Y bounds check (chunks are flat and fixed-height)
            if (ny >= 0 && ny < CHUNK_HEIGHT) {
                // Get block (or NULL if chunk doesn't exist)
                Block* target = World_GetBlockAt(&pDat->world, nx, ny, nz);

                // Optionally: auto-create chunk if missing
                if (!target) {
                    // You could add something like:
                    // Chunk* newChunk = World_FindOrCreateChunk(&pDat->world, chunkX, chunkZ);
                    // Then get the block again
                    // target = Chunk_GetBlock(newChunk, localX, ny, localZ);
                }

                if (target && target->blockId == BLOCK_AIR) {


                    target->blockId = pDat->placeBlockId;
                    MarkChunkDirtyAtWorldPos(&pDat->world, nx, ny, nz);

                    // Mark chunk dirty if you use meshing/caching
                    // targetChunk->dirty = TRUE;

                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
        }
        break;
    }
    return 0;

    case WM_MOUSEMOVE:
        if (pDat->bMouseCaptured) {
            if (pDat->skipNextMouseDelta) {
                pDat->skipNextMouseDelta = FALSE;
                return 0;  // 🚫 Ignore first frame after capture
            }

            RECT rcClient = { 0 };
            GetClientRect(hwnd, &rcClient);
            POINT center = { RECTWIDTH(rcClient) / 2, RECTHEIGHT(rcClient) / 2 };
            ClientToScreen(hwnd, &center);

            POINT currentPos;
            GetCursorPos(&currentPos);

            int dx = currentPos.x - center.x;
            int dy = currentPos.y - center.y;

            float sensitivity = 0.005f;
            pDat->yaw -= dx * sensitivity;
            pDat->pitch += -dy * sensitivity;

            if (pDat->pitch > 1.55f) pDat->pitch = 1.55f;
            if (pDat->pitch < -1.55f) pDat->pitch = -1.55f;

            SetCursorPos(center.x, center.y);
            pDat->lastMousePos = center;

            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_KEYDOWN: {
        pDat->keyDown[wParam] = TRUE;

        float moveSpeed = 2.0f;

        if (wParam == VK_ESCAPE && pDat->bMouseCaptured) {
            ReleaseCapture();
            pDat->bMouseCaptured = FALSE;
            ShowCursor(TRUE);
        }

        switch (wParam) {
        case 'Z':
        {
            pDat->fov -= 1.f;
            float fovRadians = pDat->fov * (3.1415f / 180.0f);
            float aspect = (float)pDat->width / (float)pDat->height;
            float nearPlane = 0.1f;
            float farPlane = 100.0f;

            pDat->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);
        }
        break;
        case 'X':
        {
            pDat->fov += 1.f;
            float fovRadians = pDat->fov * (3.1415f / 180.0f);
            float aspect = (float)pDat->width / (float)pDat->height;
            float nearPlane = 0.1f;
            float farPlane = 100.0f;

            pDat->projection = PerspectiveMatrix(fovRadians, aspect, nearPlane, farPlane);
        }
        break;
        case 'Q':
            pDat->cameraPos = (Vector3){ 16.0f, 100.0f, 16.0f };
            break;
        case 'V':
            pDat->enableWireframe = !pDat->enableWireframe;
            break;
        case 'F':
            pDat->flying = !pDat->flying;
            break;
        case 'B':
            g_debugBreak = true;
            break;
        case 'C':
            pDat->greedyMeshRender = !pDat->greedyMeshRender;
            break;
        case 'R':
            RegenerateCurrentChunk(pDat);
            break;
        case 'G':
            pDat->advancedFaceCulling = !pDat->advancedFaceCulling;
            break;
        case VK_F3:
            pDat->showDebugScreen = !pDat->showDebugScreen;
            break;
        }

        InvalidateRect(hwnd, NULL, FALSE); // redraw with updated camera
        break;
    }

    case WM_KEYUP:
        pDat->keyDown[wParam] = FALSE;
        break;

    case WM_KILLFOCUS: {
        if (pDat->bMouseCaptured) {
            ReleaseCapture();
            pDat->bMouseCaptured = FALSE;
            ShowCursor(TRUE);
        }
        return 0;
    }

    case WM_PAINT: {
        RECT rcClient;
        GetClientRect(hwnd, &rcClient);

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        pDat->polyCount = 0;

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

        UpdateRenderChunks(pDat);


        // --- Update sun direction ---
        static float totalTime = 0.0f;
        totalTime += deltaTime;
        UpdateSunDirection(pDat, totalTime, 0.1f); // Adjust cycle speed (radians/sec)



        // RENDER
        ClearBackbufferWithWhite(pDat);
        ClearZBuffer(pDat);

        // Compute forward vector with pitch and yaw
        pDat->forward = (Vector3){
            cosf(pDat->pitch) * sinf(pDat->yaw),
            sinf(pDat->pitch),
            cosf(pDat->pitch) * cosf(pDat->yaw)
        };

        // Compute right vector perpendicular to forward on horizontal plane
        pDat->flatForward = (Vector3){
            sinf(pDat->yaw),
            0.0f,
            cosf(pDat->yaw)
        };

        // Right vector: perpendicular to flatForward in XZ
        pDat->right = (Vector3){
            cosf(pDat->yaw),
            0.0f,
           -sinf(pDat->yaw)
        };

        Vector3 headPos = pDat->cameraPos;
        headPos.y += 1.0f;

        Vector3 target = {
            headPos.x + pDat->forward.x,
            headPos.y + pDat->forward.y,
            headPos.z + pDat->forward.z
        };
        Vector3 up = { 0.0f, 1.0f, 0.0f };
        Matrix4x4 view = LookAt(headPos, target, up);

        RenderVisibleChunks(pDat, view);

        {
            Vector3 hitBlock, normal;
            Block* block = NULL;
            if (RaycastBlock(&pDat->world, headPos, pDat->forward, 10.0f, &hitBlock, &normal, &block)) {

                float x = hitBlock.x;
                float y = hitBlock.y;
                float z = hitBlock.z;

                int visibleFaces = 0;
                if (!World_GetBlockAt(&pDat->world, x + 1, y, z) || World_GetBlockAt(&pDat->world, x + 1, y, z)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 0); // +X
                if (!World_GetBlockAt(&pDat->world, x - 1, y, z) || World_GetBlockAt(&pDat->world, x - 1, y, z)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 1); // -X
                if (!World_GetBlockAt(&pDat->world, x, y + 1, z) || World_GetBlockAt(&pDat->world, x, y + 1, z)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 2); // +Y
                if (!World_GetBlockAt(&pDat->world, x, y - 1, z) || World_GetBlockAt(&pDat->world, x, y - 1, z)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 3); // -Y
                if (!World_GetBlockAt(&pDat->world, x, y, z + 1) || World_GetBlockAt(&pDat->world, x, y, z + 1)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 4); // +Z
                if (!World_GetBlockAt(&pDat->world, x, y, z - 1) || World_GetBlockAt(&pDat->world, x, y, z - 1)->blockId == BLOCK_AIR)
                    visibleFaces |= (1 << 5); // -Z

                if (visibleFaces != 0)
                {
                    // Build model matrix (scale slightly larger to avoid Z-fighting)
                    Matrix4x4 S = ScalingMatrix(0.51f, 0.51f, 0.51f);
                    Matrix4x4 T = TranslationMatrix((float)x + 0.5f, (float)y + 0.5f, (float)z + 0.5f);
                    Matrix4x4 model = MatrixMultiply(T, S);

                    // Draw wireframe outline (you must implement this)
                    DrawCubeWireframe(pDat, model, view, pDat->projection, 0x000000, visibleFaces); // white outline
                }

            }
        }

        if (pDat->placeBlockId != BLOCK_AIR) {
            float isoYaw = 3.14159f / 4.0f;                  // 45°
            float isoPitch = atanf(1.0f / sqrtf(2.0f));        // ≈35.264°
            float radius = 3.0f;                             // Distance from center

            Vector3 isoCamPos = {
                cosf(isoYaw) * cosf(isoPitch) * radius,
                sinf(isoPitch) * radius,
                sinf(isoYaw) * cosf(isoPitch) * radius
            };

            Vector3 center = { 0.0f, 0.0f, 0.0f };
            Matrix4x4 view = LookAt(isoCamPos, center, (Vector3) { 0, 1, 0 });

            // === 2. Use narrow FOV for isometric-like appearance ===
            float fov = 20.0f * (3.14159f / 180.0f); // 20 degree vertical FOV
            float aspect = pDat->width / (float)pDat->height;                     // Square viewport
            float nearZ = 0.1f;
            float farZ = 100.0f;
            Matrix4x4 projection = PerspectiveMatrix(fov, aspect, nearZ, farZ);

            // === 3. Translate to fixed screen-space corner (bottom right) ===
            float screenSize = 80.0f; // HUD block size in pixels

            // Center in screen corner
            float screenX = pDat->width - screenSize - 10.0f;
            float screenY = pDat->height - screenSize - 10.0f;

            Matrix4x4 translate = TranslationMatrix(0.2f, 0.0f, 0);
            Matrix4x4 scale = ScalingMatrix(0.01f, 0.01f, 0.01f);
            Matrix4x4 hudModel = MatrixMultiply(translate, scale);


            ClearZBuffer(pDat);
            Block placeBlock = { 0 };
            placeBlock.blockId = pDat->placeBlockId;

            // === 4. Draw the selected block in HUD ===
            DrawCube(
                pDat,
                hudModel,
                view,
                projection,
                &placeBlock,
                0xFFFFFFFF, // show 3–5 faces: tweak if needed
                (Vector3) {
                0
            }
            );
        }

        if (pDat->showDebugScreen)
        {
            float x = pDat->cameraPos.x;
            float y = pDat->cameraPos.y;
            float z = pDat->cameraPos.z;
            float yaw = pDat->yaw;
            float pitch = pDat->pitch;

            const wchar_t* format = L"x: %.2f, y: %.2f, z: %.2f\r\nyaw: %.2f, pitch: %.2f\r\nfov: %.2f\r\ntriangles: %u";
            int len = _scwprintf(format, x, y, z, yaw, pitch, pDat->fov, pDat->polyCount);
            if (len <= 0) return; // Handle formatting error

            wchar_t* buffer = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));

            swprintf_s(buffer, len + 1, format, x, y, z, yaw, pitch, pDat->fov, pDat->polyCount);

            DrawText(pDat->hdcMem, buffer, len, &rcClient, 0); // len is char count, not bytes



            // 6. Free the buffer
            free(buffer);
        }

        DrawCrosshair(pDat->hdcMem, &rcClient);

        BitBlt(hdc, 0, 0, pDat->width, pDat->height, pDat->hdcMem, 0, 0, SRCCOPY);

        EndPaint(hwnd, &ps);

        g_debugBreak = FALSE;
        return 0;
    }

    case WM_DESTROY:

        SaveSettings(pDat);
        SaveWorld(&pDat->world);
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

void DrawLine3D_ZBuffer(WindowData* pDat, Matrix4x4 view, Matrix4x4 proj, Vector3 a, Vector3 b, COLORREF color)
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
    int x0 = (int)((a_ndc.x * 0.5f + 0.5f) * pDat->width);
    int y0 = (int)((1.0f - (a_ndc.y * 0.5f + 0.5f)) * pDat->height);
    float z0 = a_ndc.z;

    int x1 = (int)((b_ndc.x * 0.5f + 0.5f) * pDat->width);
    int y1 = (int)((1.0f - (b_ndc.y * 0.5f + 0.5f)) * pDat->height);
    float z1 = b_ndc.z;

    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    int steps = max(abs(x1 - x0), abs(y1 - y0));
    float dz = (steps > 0) ? (z1 - z0) / steps : 0;

    int x = x0, y = y0;
    float z = z0;

    while (true) {
        DrawPixel(pDat, x, y, z, color);

        if (x == x1 && y == y1) break;

        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; z += dz * sx; }
        if (e2 <= dx) { err += dx; y += sy; z += dz * sy; }
    }
}

void DrawLine(WindowData* pDat, int x0, int y0, int x1, int y1, BYTE r, BYTE g, BYTE b) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        if (x0 >= 0 && x0 < (int)pDat->width && y0 >= 0 && y0 < (int)pDat->height) {
            int idx = y0 * pDat->width + x0;
            BYTE* pixel = (BYTE*)pDat->pPixels + idx * 4;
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

                int idx = y * pDat->width + x;

                if (ndcZ >= pDat->zBuffer[idx]) {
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



                    unsigned char* dst = (unsigned char*)pDat->pPixels + idx * 4;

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
                        pDat->zBuffer[idx] = ndcZ;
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

static void EmitTriangle(WindowData* pDat, VertexOut tri[3], BYTE* texture, Vector3 lightDir) {
    // flat shading in view space
    Vector3 N = ComputeNormal(tri[0].worldPos, tri[1].worldPos, tri[2].worldPos);
    float intensity = DotProduct(N, (Vector3) { pDat->light.x, pDat->light.y, pDat->light.z });

    if (intensity < 0.1f) intensity = 0.1f;

    Vector3 screen[3];
    float invW[3];
    Vector2 uv[3];

    for (int i = 0; i < 3; ++i) {
        float iw = 1.0f / tri[i].clipPos.w;
        invW[i] = iw;
        Vector4 c = tri[i].clipPos;
        Vector3 ndc = { c.x * iw, c.y * iw, c.z * iw };
        screen[i].x = (ndc.x * 0.5f + 0.5f) * pDat->width;
        screen[i].y = (1.0f - (ndc.y * 0.5f + 0.5f)) * pDat->height;
        screen[i].z = ndc.z;
        uv[i] = tri[i].uv;
    }

    if (pDat->enableWireframe) {
        for (int i = 0; i < 3; ++i) {
            int j = (i + 1) % 3;
            DrawLine(pDat,
                (int)screen[i].x, (int)screen[i].y,
                (int)screen[j].x, (int)screen[j].y,
                255, 255, 255);
        }
    }
    else {
        RasterizeTriangleTextured(pDat, screen, invW, uv, texture, 16, 16, intensity);
    }

    ++pDat->polyCount;
}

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

COLORREF GetFoliageColor(Vector3 worldPos)
{
    float noise = (float)perlin_noise(worldPos.x * 0.01, worldPos.y * 0.01f, worldPos.z * 0.01f) * 5.0f;
    float hue = fmodf((noise + 1.0f) * 0.5f, 1.0f);
    if (hue < 0.0f) hue += 1.0f;

    BYTE rHue, gHue, bHue;
    HSVtoRGB(hue, 1.0f, 1.0f, &rHue, &gHue, &bHue);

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

void DrawCube(WindowData* pDat,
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
    Vector4 camWorld4 = { pDat->cameraPos.x, pDat->cameraPos.y + 1.0f, pDat->cameraPos.z, 1.0f };
    Vector4 camView4 = MultiplyMatrixVector(view, camWorld4);
    Vector3 camView = { camView4.x / camView4.w,
                            camView4.y / camView4.w,
                            camView4.z / camView4.w };

    // 3) light in view space
    Vector4 lightView4 = MultiplyMatrixVector(view, (Vector4) { pDat->light.x, pDat->light.y, pDat->light.z, 0.0f });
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

    pTexture = pDat->textures[block->blockId];

    static BYTE tempTex[4][16 * 16 * 4];

    if (block->blockId == BLOCK_LEAVES || block->blockId == BLOCK_GRASS)
    {
        COLORREF foliageColor = GetFoliageColor(worldPos);

        if (block->blockId == BLOCK_LEAVES)
        {
            memcpy(tempTex[0], pDat->textures[BLOCK_DIRT], 16 * 16 * 4);
            ColorBlendTexture(pDat->textures[BLOCK_LEAVES], tempTex[0], foliageColor);
            pTexture = tempTex[0];
        }
        else if (block->blockId == BLOCK_GRASS)
        {
            BYTE* pOriginal = pDat->textures[BLOCK_DIRT];

            // Copy dirt into temp
            memcpy(tempTex[0], pDat->textures[BLOCK_DIRT], 16 * 16 * 4);
            ColorBlendTexture(pDat->textures[BLOCK_GRASS_SIDE_OVERLAY], tempTex[1], foliageColor);
            AlphaBlendTexture(tempTex[1], tempTex[0]);

            ColorBlendTexture(pDat->textures[BLOCK_GRASS], tempTex[2], foliageColor);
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
                pTexture = pDat->textures[BLOCK_DIRT];
            else                 // Sides
                pTexture = tempTex[0];
        }
        else if (block->blockId == BLOCK_LOG)
        {
            if (face == 2 || face == 3)
                pTexture = pDat->textures[BLOCK_LOG_TOP];
            else
                pTexture = pDat->textures[BLOCK_LOG];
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

            if (!pDat->enableClipping || !needClip) {
                // just draw it
                EmitTriangle(pDat, vs, pTexture, lightDir);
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
                    EmitTriangle(pDat, fan, pTexture, lightDir);
                }
            }
        }
    }
}

void DrawTriangles(WindowData* pDat,
    Matrix4x4   model,        // model-to-world transform
    Matrix4x4   view,         // world-to-view transform
    Matrix4x4   projection,   // view-to-clip (perspective)
    BYTE* texture)
{
    // 1) Build modelView and modelViewProjection (MVP)
    Matrix4x4 modelView = MatrixMultiply(view, model);
    Matrix4x4 mvp = MatrixMultiply(projection, modelView);

    // 2) Compute camera position in VIEW SPACE for culling
    Vector4 camWorld4 = { pDat->cameraPos.x, pDat->cameraPos.y, pDat->cameraPos.z, 1.0f };
    Vector4 camView4 = MultiplyMatrixVector(view, camWorld4);
    Vector3 camView = { camView4.x / camView4.w,
                        camView4.y / camView4.w,
                        camView4.z / camView4.w };

    // 3) Transform world-space light into VIEW SPACE (w=0 for direction)
    Vector4 lightView4 = MultiplyMatrixVector(view, (Vector4) { pDat->light.x, pDat->light.y, pDat->light.z, 0.0f });
    Vector3 lightDir = Normalize((Vector3) { lightView4.x, lightView4.y, lightView4.z });

    // 4) Iterate triangles
    for (int i = 0; i < (int)pDat->object.indexBufferCount; i += 3)
    {
        // a) Vertex shader stage: transform to clip space & view space
        VertexOut vs[3];
        bool skipTriangle = false;
        for (int j = 0; j < 3; ++j)
        {
            int     idx = pDat->object.indexBuffer[i + j];
            Vector3 v = pDat->object.vertexBuffer[idx];
            Vector2 uv = pDat->object.uvBuffer[idx];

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
        if (pDat->enableClipping) {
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
                screenPts[j].x = (ndc.x * 0.5f + 0.5f) * pDat->width;
                screenPts[j].y = (1.0f - (ndc.y * 0.5f + 0.5f)) * pDat->height;
                screenPts[j].z = ndc.z;
                invWs[j] = invW;
                triUVs[j] = tri[j].uv;
            }


            if (fabsf(invWs[0]) > 1000.0f) {
                printf("Suspicious vertex: screen=(%.1f, %.1f), invW=%.1f\n",
                    screenPts[0].x, screenPts[0].y, invWs[0]);
            }

            // e) Rasterize the triangle with texture and lighting
            if (pDat->enableWireframe) {
                for (int j = 0; j < 3; ++j) {
                    int k = (j + 1) % 3;
                    int x0 = (int)screenPts[j].x;
                    int y0 = (int)screenPts[j].y;
                    int x1 = (int)screenPts[k].x;
                    int y1 = (int)screenPts[k].y;
                    DrawLine(pDat, x0, y0, x1, y1, 255, 255, 255); // White wireframe
                }
            }
            else {
                RasterizeTriangleTextured(
                    pDat,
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
    WindowData* pDat,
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
    Vector4 camWorld = { pDat->cameraPos.x, pDat->cameraPos.y + 1.0f, pDat->cameraPos.z, 1.0f };
    Vector4 camView4 = MultiplyMatrixVector(view, camWorld);
    Vector3 camViewPos = {
        camView4.x / camView4.w,
        camView4.y / camView4.w,
        camView4.z / camView4.w
    };

    // Light: w=0 so only rotation applies
    Vector4 lightWorld = { pDat->light.x, pDat->light.y, pDat->light.z, 0.0f };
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
            pTexture = pDat->textures[BLOCK_DIRT];
        }
        else if (face == 2) {
            // top → grass + tint
            ColorBlendTexture(pDat->textures[BLOCK_GRASS], tmp, tint);
            pTexture = tmp;
        }
        else {
            // sides → dirt base + grass overlay tinted
            memcpy(tmp, pDat->textures[BLOCK_DIRT], 16 * 16 * 4);
            ColorBlendTexture(pDat->textures[BLOCK_GRASS_SIDE_OVERLAY], tmp + 16 * 16 * 4, tint);
            AlphaBlendTexture(tmp + 16 * 16 * 4, tmp);
            pTexture = tmp;
        }
    }
    else if (blockId == BLOCK_LEAVES) {
        COLORREF tint = GetFoliageColor(worldPos);
        ColorBlendTexture(pDat->textures[BLOCK_LEAVES], tmp, tint);
        pTexture = tmp;
    }
    else if (blockId == BLOCK_LOG) {
        // log top/bottom vs. sides
        pTexture = (face == 2 || face == 3)
            ? pDat->textures[BLOCK_LOG_TOP]
            : pDat->textures[BLOCK_LOG];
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
        if (!pDat->enableClipping || !needClip) {
            EmitTriangle(pDat, vs, pTexture, faceNormalView);
        }
        else {
            VertexOut clipPoly[16];
            int np = ClipTriangleAgainstFrustum(vs, clipPoly);
            if (np < 3) continue;
            for (int k = 0; k < np; ++k)
                clipPoly[k].invW = 1.0f / clipPoly[k].clipPos.w;
            for (int k = 1; k + 1 < np; ++k) {
                VertexOut fan[3] = { clipPoly[0], clipPoly[k], clipPoly[k + 1] };
                EmitTriangle(pDat, fan, pTexture, faceNormalView);
            }
        }
    }
}

#endif

/******************************************************************************
* WORLD                                                                       *
*******************************************************************************/
#if 1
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

void ResolveCollision(WindowData* pDat, Vector3* currentPos, Vector3* nextPos, BOOL* outIsOnGround)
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

        if (LocalCache_IsAABBBlocked(pDat->renderChunks, min, max)) {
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

void UpdatePhysics(WindowData* pDat, float deltaTime)
{
    const float gravity = -9.8f;
    const float moveSpeed = 4.0f; // units per second

    // -- Compute movement from key state --
    Vector3 inputMove = { 0 };

    if (pDat->keyDown['W']) {
        Vector3 fwd = { pDat->forward.x, 0, pDat->forward.z };
        inputMove = Add(inputMove, Normalize(fwd));
    }
    if (pDat->keyDown['S']) {
        Vector3 back = { -pDat->forward.x, 0, -pDat->forward.z };
        inputMove = Add(inputMove, Normalize(back));
    }
    if (pDat->keyDown['A']) {
        inputMove = Add(inputMove, pDat->right);
    }
    if (pDat->keyDown['D']) {

        inputMove = Add(inputMove, Scale(pDat->right, -1.0f));
    }
    if (pDat->flying) {
        if (pDat->keyDown[VK_SPACE])
            inputMove.y += 1.0f;
        if (pDat->keyDown[VK_SHIFT])
            inputMove.y -= 1.0f;
    }
    else {
        if (pDat->keyDown[VK_SPACE] && pDat->isOnGround) {
            pDat->verticalVelocity = 5.0f;
            pDat->isOnGround = FALSE;
        }
    }

    // Normalize and apply move speed
    if (VectorLength(inputMove) > 0.001f) {
        inputMove = Normalize(inputMove);
        inputMove = Scale(inputMove, moveSpeed);
    }

    // Apply gravity
    if (!pDat->flying)
        pDat->verticalVelocity += gravity * deltaTime;

    // Combine vertical and movement velocity
    Vector3 totalVelocity = {
        inputMove.x,
        pDat->flying ? inputMove.y : pDat->verticalVelocity,
        inputMove.z
    };

    // Predict next position
    Vector3 nextPos = Add(pDat->cameraPos, Scale(totalVelocity, deltaTime));

    // Resolve collision
    ResolveCollision(pDat, &pDat->cameraPos, &nextPos, &pDat->isOnGround);

    // Final position after collision
    pDat->cameraPos = nextPos;

    // Stop falling on ground
    if (pDat->isOnGround && !pDat->flying)
        pDat->verticalVelocity = 0.0f;

    EnsureChunksAroundCamera(&pDat->world, pDat->cameraPos);

    // --- Chunk tracking for rendering cache ---
    int camChunkX = (int)floorf(pDat->cameraPos.x / CHUNK_SIZE);
    int camChunkZ = (int)floorf(pDat->cameraPos.z / CHUNK_SIZE);

    if (camChunkX != pDat->cachedChunkX || camChunkZ != pDat->cachedChunkZ) {
        pDat->localCacheReady = true;
        pDat->cachedChunkX = camChunkX;
        pDat->cachedChunkZ = camChunkZ;

        for (int dz = -1; dz <= 1; ++dz) {
            for (int dx = -1; dx <= 1; ++dx) {
                int cx = camChunkX + dx;
                int cz = camChunkZ + dz;
                pDat->renderChunks[dz + 1][dx + 1] = World_GetChunkAt(&pDat->world, cx, cz);
            }
        }
    }
}

inline float Frac(float x) {
    return x - floorf(x);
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

Chunk* World_GetChunkAt(World* world, int cx, int cz) {
    if (!world || !world->chunks) return NULL;

    uint64_t key = HashChunkCoord(cx, cz);
    khiter_t k = kh_get(chunks_u64, world->chunks, key);
    if (k != kh_end(world->chunks)) {
        return kh_value(world->chunks, k);
    }

    return NULL; // not found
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

                float n = perlin_noise(worldX * scale, worldY * scale, worldZ * scale);

                if (n > threshold) {
                    if (block->blockId == BLOCK_STONE || block->blockId == BLOCK_DIRT)
                        block->blockId = BLOCK_AIR;
                }
            }
        }
    }

    chunk->dirty = TRUE;
}

typedef struct {
    uint32_t state;
} RNG;

void RNG_Init(RNG* rng, uint32_t seed) {
    rng->state = seed ? seed : 0xdeadbeef;
}

uint32_t RNG_Next(RNG* rng) {
    rng->state ^= rng->state << 13;
    rng->state ^= rng->state >> 17;
    rng->state ^= rng->state << 5;
    return rng->state;
}

int RNG_NextInt(RNG* rng, int max) {
    return RNG_Next(rng) % max;
}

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
            float noise = perlin_noise(worldX * frequency, 0.0f, worldZ * frequency);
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

            float noise = perlin_noise((float)worldX * frequency, 0.0f, (float)worldZ * frequency);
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
            uint64_t key = HashChunkCoord(cz, cz);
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

bool World_BlockSolidAt(World* world, int x, int y, int z)
{
    Block* block = World_GetBlockAt(world, x, y, z);
    return block && block->blockId != BLOCK_AIR;
}

Block* LocalCache_GetBlock(WindowData* pDat, int wx, int wy, int wz)
{
    if (!pDat || wy < 0 || wy >= CHUNK_HEIGHT)
        return NULL;

    // Central chunk world pos
    int centerChunkX = pDat->renderChunks[1][1] ? pDat->renderChunks[1][1]->worldX : 0;
    int centerChunkZ = pDat->renderChunks[1][1] ? pDat->renderChunks[1][1]->worldZ : 0;

    // Proper floor division
    int chunkX = FloorDiv(wx, CHUNK_SIZE);
    int chunkZ = FloorDiv(wz, CHUNK_SIZE);

    int relChunkX = chunkX - centerChunkX + 1;
    int relChunkZ = chunkZ - centerChunkZ + 1;

    if (relChunkX < 0 || relChunkX >= 3 || relChunkZ < 0 || relChunkZ >= 3)
        return NULL;

    Chunk* chunk = pDat->renderChunks[relChunkZ][relChunkX];
    if (!chunk) return NULL;

    int localX = wx - chunk->worldX * CHUNK_SIZE;
    int localZ = wz - chunk->worldZ * CHUNK_SIZE;

    if (localX < 0 || localX >= CHUNK_SIZE ||
        localZ < 0 || localZ >= CHUNK_SIZE)
        return NULL;

    return Chunk_GetBlock(chunk, localX, wy, localZ);
}

bool LocalCache_BlockSolid(WindowData* pDat, int wx, int wy, int wz)
{
    Block* block = LocalCache_GetBlock(pDat, wx, wy, wz);
    return block && block->blockId != BLOCK_AIR;
}

void RenderVisibleChunksNew(WindowData* pDat, Matrix4x4 view)
{
    for (int cz = 0; cz < 3; ++cz) {
        for (int cx = 0; cx < 3; ++cx) {
            Chunk* chunk = pDat->renderChunks[cz][cx];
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

                DrawQuad(pDat, model, view, pDat->projection,
                    pDat->textures[q->blockId],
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

void RenderVisibleChunksOld(WindowData* pDat, Matrix4x4 view)
{
    for (int cz = 0; cz < 3; ++cz) {
        for (int cx = 0; cx < 3; ++cx) {
            Chunk* chunk = pDat->renderChunks[cz][cx];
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

                        if (pDat->advancedFaceCulling)
                        {
                            Block* currentBlock = block;
                            BOOL currentTransparent = Block_IsTransparentBlockId(currentBlock->blockId);

                            // Neighbor test helper
#define CHECK_FACE(dx, dy, dz, faceBit)                                                     \
                            {                                                                                           \
                                Block* neighbor = LocalCache_GetBlock(pDat, wx + dx, wy + dy, wz + dz);   \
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
                            if (!LocalCache_BlockSolid(pDat, wx + 1, wy, wz)) visibleFaces |= (1 << 0); // +X
                            if (!LocalCache_BlockSolid(pDat, wx - 1, wy, wz)) visibleFaces |= (1 << 1); // -X
                            if (!LocalCache_BlockSolid(pDat, wx, wy + 1, wz)) visibleFaces |= (1 << 2); // +Y
                            if (!LocalCache_BlockSolid(pDat, wx, wy - 1, wz)) visibleFaces |= (1 << 3); // -Y
                            if (!LocalCache_BlockSolid(pDat, wx, wy, wz + 1)) visibleFaces |= (1 << 4); // +Z
                            if (!LocalCache_BlockSolid(pDat, wx, wy, wz - 1)) visibleFaces |= (1 << 5); // -Z
                        }

                        if (visibleFaces == 0) continue;

                        // --- Frustum culling ---
                        Vector4 center = { wx + 0.5f, wy + 0.5f, wz + 0.5f, 1.0f };
                        Vector4 clip = MultiplyMatrixVector(pDat->projection, MultiplyMatrixVector(view, center));
                        if (fabsf(clip.w) < 1e-6f) continue;
                        float invW = 1.0f / clip.w;
                        float cx = clip.x * invW, cy = clip.y * invW, cz = clip.z * invW;

                        // --- Transform and draw ---
                        Matrix4x4 S = ScalingMatrix(1.0f, 1.0f, 1.0f);
                        Matrix4x4 T = TranslationMatrix(wx + 0.5f, wy + 0.5f, wz + 0.5f);
                        Matrix4x4 model = MatrixMultiply(T, S);

                        DrawCube(
                            pDat,
                            model,
                            view,
                            pDat->projection,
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

void RenderVisibleChunks(WindowData* pDat, Matrix4x4 view)
{
    if (pDat->greedyMeshRender)
    {
        RenderVisibleChunksNew(pDat, view);
    }
    else
    {
        RenderVisibleChunksOld(pDat, view);
    }
}


Block* Chunk_GetBlock(Chunk* chunk, int x, int y, int z) {
    if (x < 0 || x >= CHUNK_SIZE || y < 0 || y >= CHUNK_HEIGHT || z < 0 || z >= CHUNK_SIZE)
        return NULL;
    return &chunk->blocks[x + z * CHUNK_SIZE + y * CHUNK_SIZE * CHUNK_SIZE];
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

void RegenerateCurrentChunk(WindowData* pDat)
{
    int chunkX = pDat->cachedChunkX;
    int chunkZ = pDat->cachedChunkZ;

    Chunk* chunk = World_GetChunkAt(&pDat->world, chunkX, chunkZ);
    if (chunk == NULL)
        return;

    ClearChunk(chunk);

    GenerateChunkTerrain(chunk);
}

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

    GenerateChunkTerrain(chunk);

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
void UpdateSunDirection(WindowData* pDat, float currentTimeSeconds, float cycleSpeed) {
    // Base light direction (e.g., overhead at noon)
    Vector4 baseSunDirection = { 0.0f, -1.0f, 0.0f, 0.0f }; // w = 0 means it's a direction

    // Compute rotation angle around X (simulate sun arc over time)
    float angle = fmodf(currentTimeSeconds * cycleSpeed, 2.0f * 3.14f);

    // Build rotation matrix around X axis
    Matrix4x4 rotY = RotationY(angle);
    Matrix4x4 rotZ = RotationZ(angle);

    Matrix4x4 rot = MatrixMultiply(rotY, rotZ);

    // Rotate base direction
    Vector4 rotatedLight = MultiplyMatrixVector(rot, baseSunDirection);

    // Update light direction in pDat
    pDat->light = rotatedLight;
}

int FloorDiv(int a, int b) {
    return (a < 0) ? ((a - b + 1) / b) : (a / b);
}

static bool IsSolid(Block b) {
    return b.blockId != 0;
}

static void EmitQuad(ChunkMesh* mesh,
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

#define INITIAL_QUADS_CAPACITY 2048

typedef enum Axis {
    AXIS_X = 0,
    AXIS_Y = 1,
    AXIS_Z = 2
} Axis;

typedef enum FaceDirection {
    FACE_POS_X = 0,
    FACE_NEG_X = 1,
    FACE_POS_Y = 2,
    FACE_NEG_Y = 3,
    FACE_POS_Z = 4,
    FACE_NEG_Z = 5
} FaceDirection;


enum NeighborIndex {
    NEIGHBOR_POS_X = 0,
    NEIGHBOR_NEG_X = 1,
    NEIGHBOR_POS_Y = 2,
    NEIGHBOR_NEG_Y = 3,
    NEIGHBOR_POS_Z = 4,
    NEIGHBOR_NEG_Z = 5
};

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

void UpdateRenderChunks(WindowData* pDat)
{
    int camChunkX = FloorDiv((int)pDat->cameraPos.x, CHUNK_SIZE);
    int camChunkZ = FloorDiv((int)pDat->cameraPos.z, CHUNK_SIZE);

    // if (camChunkX == pDat->cachedChunkX && camChunkZ == pDat->cachedChunkZ)
    //     return;

    pDat->cachedChunkX = camChunkX;
    pDat->cachedChunkZ = camChunkZ;

    for (int dz = -1; dz <= 1; ++dz) {
        for (int dx = -1; dx <= 1; ++dx) {
            int chunkX = camChunkX + dx;
            int chunkZ = camChunkZ + dz;

            Chunk* chunk = World_GetChunkAt(&pDat->world, chunkX, chunkZ);
            pDat->renderChunks[dz + 1][dx + 1] = chunk;

            if (!chunk) continue;

            // Allocate and generate mesh if needed
            if (!chunk->mesh || chunk->dirty) {
                if (!chunk->mesh)
                    chunk->mesh = malloc(sizeof(ChunkMesh));


                Chunk* neighbors[6] = {
                    /* POS_X */ (dx < 1) ? pDat->renderChunks[dz + 1][dx + 2] : NULL,
                    /* NEG_X */ (dx > -1) ? pDat->renderChunks[dz + 1][dx] : NULL,
                    /* POS_Y */ NULL, // vertical neighbors not available right now
                    /* NEG_Y */ NULL,
                    /* POS_Z */ (dz < 1) ? pDat->renderChunks[dz + 2][dx + 1] : NULL,
                    /* NEG_Z */ (dz > -1) ? pDat->renderChunks[dz][dx + 1] : NULL,
                };

                *chunk->mesh = GreedyMeshChunk(chunk, neighbors);
                chunk->dirty = FALSE;
            }
        }
    }
}

#endif
