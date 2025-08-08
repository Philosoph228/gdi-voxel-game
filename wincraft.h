#ifndef WINCRAFT_H
#define WINCRAFT_H

#ifdef WINCRAFT_IMPL
#define WINCRAFT_API    __declspec(dllexport)
#else
#define WINCRAFT_API    __declspec(dllimport)
#endif

#define WINCRAFT_PUBLIC_API WINCRAFT_API

#ifdef UNIT_TESTING
#define WINCRAFT_PRIVATE_API WINCRAFT_API
#else
#define WINCRAFT_PRIVATE_API
#endif

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include "khash.h"

/******************************************************************************
 *                                                                            *
 *                                 MATH UTILS                                 *
 *                                                                            *
 ******************************************************************************/
#if 1

/*********************************** COMMON ***********************************/
#if 1
float fade(float t);
float lerp(float t, float a, float b);
float grad(int hash, float x, float y, float z);
int FloorDiv(int a, int b);
float Frac(float x);

#endif  /* COMMON */

/******************************** VECTOR MATH *********************************/
#if 1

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

typedef Vector4 Quaternion;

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

typedef struct {
    float lambda1, lambda2, lambda3;
} Barycentric;

typedef enum {
    PLANE_LEFT, PLANE_RIGHT,
    PLANE_BOTTOM, PLANE_TOP,
    PLANE_NEAR, PLANE_FAR
} ClipPlane;

Vector3 CrossProduct(Vector3 a, Vector3 b);
Vector3 Add(Vector3 a, Vector3 b);
Vector3 Subtract(Vector3 a, Vector3 b);
Vector3 Scale(Vector3 v, float s);
float DotProduct(Vector3 a, Vector3 b);
float VectorLength(Vector3 v);
Vector3 Normalize(Vector3 v);
Vector4 MultiplyMatrixVector(Matrix4x4 m, Vector4 v);
Matrix4x4 PerspectiveMatrix(float fovRadians, float aspect, float nearPlane, float farPlane);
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
Barycentric ComputeBarycentrics(Vector2 p, Vector2 a, Vector2 b, Vector2 c);
Vector2 InterpolateUV(Vector2 uvs[3], const float invWs[3], Barycentric* bary);
Quaternion Quaternion_Identity();
Quaternion Quaternion_FromAxisAngle(Vector3 axis, float angleRad);
Quaternion Quaternion_Normalize(Quaternion q);
Quaternion Quaternion_Mul(Quaternion a, Quaternion b);
Vector3 Quaternion_RotateVector(Quaternion q, Vector3 v);
Matrix4x4 RotationMatrixFromQuaternion(Quaternion q);
Quaternion Quaternion_FromEulerYX(float yaw, float pitch);
Matrix4x4 RotationMatrixFromQuaternionInverse(Quaternion q);
Quaternion Quaternion_FromMatrix(Matrix4x4 m);

bool IsInsideClipPlane(Vector4* v, ClipPlane plane);
float IntersectT(const Vector4* a, const Vector4* b, ClipPlane plane);
VertexOut InterpolateVertex(const VertexOut* a, const VertexOut* b, float t);
void ClipPolygonAgainstPlane(VertexOut* inVerts, int inCount, ClipPlane plane, VertexOut* outVerts, int* outCount);
int ClipTriangleAgainstFrustum(VertexOut inVerts[3], VertexOut outVerts[10]);
#endif

/************************** RANDOM NUMBER GENERATOR ***************************/
#if 1
typedef struct {
    uint32_t state;
} RNG;

void RNG_Init(RNG* rng, uint32_t seed);

uint32_t RNG_Next(RNG* rng);

int RNG_NextInt(RNG* rng, int max);

#endif  /* RANDOM NUMBER GENERATOR */

/******************************** PERLIN NOISE ********************************/
#if 1
#define PERLIN_TABLE_SIZE 256
extern int permutations[PERLIN_TABLE_SIZE * 2];
void init_perlin_noise(int seed);
float PerlinNoise(float x, float y, float z);
#endif  /* PERLIN NOISE */

/*********************************** COLOR ************************************/
#if 1
COLORREF ShadeColor(COLORREF color, float intensity);
void HSVtoRGB(float h, float s, float v, BYTE* outR, BYTE* outG, BYTE* outB);
#endif  /* COLOR */

#endif  /* MATH UTILS */

/******************************************************************************
 *                                                                            *
 *                                    GAME                                    *
 *                                                                            *
 ******************************************************************************/
#if 1
 // Константы окна и параметры куба
#define WIDTH 854
#define HEIGHT 480

typedef struct _Chunk Chunk;
typedef struct _Chunk* PChunk;

KHASH_MAP_INIT_INT64(chunks_u64, PChunk)

#define BLOCK_AT(chunk, x, y, z) ((chunk)->blocks[(x) + (z) * CHUNK_SIZE + (y) * CHUNK_SIZE * CHUNK_SIZE])
#define CHUNK_INDEX(x, y, z) ((x) + (z) * CHUNK_SIZE + (y) * CHUNK_SIZE * CHUNK_SIZE)

typedef struct _PlatformCbk PlatformCbk;

typedef enum {
    GAME_MODE_MAIN_MENU,
    GAME_MODE_PLAYING,
    GAME_MODE_PAUSED
} GameMode;
typedef struct _GameState GameState;

typedef struct _Block Block;
typedef enum _WorldType WorldType;

enum _WorldType {
    WORLD_TYPE_FLAT,
    WORLD_TYPE_TERRAIN
};

typedef struct _World {
    khash_t(chunks_u64)* chunks;
    Block* oldBlocks;
    WorldType worldType;
} World;

typedef enum _InputEventType InputEventType;
typedef struct _InputEvent InputEvent;

WINCRAFT_API GameState* GameState_Alloc();
WINCRAFT_API bool GameState_MinimalInit(GameState* pState);
WINCRAFT_API bool GameState_Init(GameState* pState);
WINCRAFT_API void GameState_BufferSizeChange(GameState* pState, unsigned int width, unsigned int height);
WINCRAFT_API void GameState_Draw(GameState* pState);
WINCRAFT_API void GameState_KeyDown(GameState* pState, unsigned char vkCode);
WINCRAFT_API void GameState_KeyUp(GameState* pState, unsigned char vkCode);
WINCRAFT_API void GameState_SingleKeyPress(GameState* pState, unsigned char vkCode);
WINCRAFT_API void GameState_End(GameState* pState);
WINCRAFT_API HDC GameState_GetBackbuffer(GameState* pState);
WINCRAFT_API void Game_PushInputEvent(GameState* state, const InputEvent* event);

/********************************** SETTINGS **********************************/
#pragma push(pack, 1)
typedef struct _Settings {
    Vector3 cameraPos;
    float yaw;
    float pitch;
    float fov;
} Settings;
#pragma pop(pack)


typedef struct _Pixbuf {
    void* pPixels;
    HDC hdc;
    HBITMAP hbm;
    HBITMAP hbmPrev;
} Pixbuf;

typedef struct MouseController {
    void (*OnMove)(void* userdata, short x, short y);
    void (*OnButtonDown)(void* userdata, short x, short y, unsigned int buttonId);
    void (*OnButtonUp)(void* userdata, short x, short y, unsigned int buttonId);
    void (*OnWheelScroll)(void* userdata, int delta);
} MouseController;

typedef BOOL(*MouseProc)(GameState* pState, InputEvent* evt, void* userdata);

struct _Object {
    Vector3* vertexBuffer;
    Vector2* uvBuffer;
    Vector3* normalBuffer;
    int* indexBuffer;

    size_t vertexBufferCount;
    size_t uvBufferCount;
    size_t normalBufferCount;
    size_t indexBufferCount;
};

typedef struct _Object Object;

struct _PlatformCbk {
    void (*SetCursorCapture)(void* userdata, bool enabled);
    void (*SetCursorVisible)(void* userdata, bool visible);
    void (*RecenterMouse)(void* userdata, int clientX, int clientY);
};

#define MOUSE_BUTTON_LEFT    0
#define MOUSE_BUTTON_RIGHT   1
#define MOUSE_BUTTON_MIDDLE  2
#define MOUSE_BUTTON_X1      3
#define MOUSE_BUTTON_X2      4

typedef enum _InputEventType InputEventType;

enum _InputEventType {
    INPUT_KEY_DOWN,
    INPUT_KEY_UP,
    INPUT_MOUSE_MOVE,
    INPUT_MOUSE_WHEEL,
    INPUT_MOUSE_BUTTON_DOWN,
    INPUT_MOUSE_BUTTON_UP
};

struct _InputEvent {
    InputEventType type;
    union {
        struct { int key; } keyEvent;
        struct { int x, y; } mousePos;
        struct { int button; } mouseButton;
        struct { int x, y; short delta; } mouseWheel;
    };
};

struct _GameState {
    Pixbuf pixbufWorld;
    Pixbuf backbuffer;

    GameMode gameMode;

    float* zBuffer;

    unsigned int screenWidth;
    unsigned int screenHeight;
    unsigned int renderWidth;
    unsigned int renderHeight;

    PlatformCbk* platformCbk;
    void* platformUserData;

    Quaternion orientation;

    BYTE** textures;
    Vector3 cameraPos;
    Vector3 forward;
    Vector3 flatForward;
    Vector3 flatRight;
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
    Object object;

    bool fDrawGui;
    float fov;
    Vector3 velocity;
    BOOL keyDown[256];

    MouseProc mouseProc;
    void* mouseUserdata;

    unsigned int polyCount;

    Chunk* renderChunks[3][3];
    int cachedChunkX;
    int cachedChunkZ;

    float cameraFootY;       // Camera's foot position
    float verticalVelocity;  // Y-axis velocity (for jump/gravity)
    BOOL  isOnGround;        // Is camera touching ground

    BOOL localCacheReady;
};

BOOL Game_MouseProc(GameState* pState, InputEvent* evt, void* userdata);
BOOL GUI_MouseProc(GameState* pSate, InputEvent* evt, void* userdata);

void SaveSettings(GameState* pState);
void LoadSettings(GameState* pState);
BOOL LoadWorld(World* world);
void SaveWorld(World* world);
void UpdateSunDirection(GameState* pState, float currentTimeSeconds, float cycleSpeed);
BOOL RecreateBackbuffer(GameState* pState,
    unsigned int screenWidth,
    unsigned int screenHeight,
    unsigned int renderWidth,
    unsigned int renderHeight);
void CleanupBackbuffer(GameState* pState);

/********************************* MECHANICS **********************************/

/********************************** PHYSICS ***********************************/
#if 1
void ResolveCollision(GameState* pState, Vector3* currentPos, Vector3* nextPos, BOOL* outIsOnGround);
void UpdatePhysics(GameState* pState, float deltaTime);
#endif  /* PHYSICS */

/******************************* IMAGE LOADING ********************************/
BYTE* LoadBMP(const char* filename, int* width, int* height);

#endif  /* GAME */

/******************************************************************************
 *                                                                            *
 *                                   WORLD                                    *
 *                                                                            *
 ******************************************************************************/
#if 1

 /*********************************** BLOCKS ***********************************/
#if 1
typedef enum _BlockId BlockId;

struct _Block {
    BlockId blockId;
};

enum _BlockId {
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

__forceinline BOOL Block_IsTransparentBlockId(BlockId blockId)
{
    return blockId == BLOCK_AIR || blockId == BLOCK_GLASS || blockId == BLOCK_LEAVES;
}

__forceinline BOOL Block_IsTransparentBlock(Block block)
{
    return Block_IsTransparentBlockId(block.blockId);
}
#endif

/*********************************** CHUNKS ***********************************/
#if 1
#define CHUNK_SIZE          16
#define CHUNK_HEIGHT        128

typedef struct _ChunkMesh ChunkMesh;
typedef struct _Object Object;

struct _Chunk {
    Block blocks[CHUNK_SIZE * CHUNK_HEIGHT * CHUNK_SIZE];
    BOOL dirty;
    int worldX;
    int worldY;
    int worldZ;
    ChunkMesh* mesh;
};

void InitWorld(World* world);
void World_AddChunk(World* world, int chunkX, int chunkZ);
bool World_BlockSolidAt(World* world, int x, int y, int z);
Chunk* World_GetChunkAt(World* world, int cx, int cz);
bool World_IsAABBBlocked(World* world, Vector3 min, Vector3 max);
Block* World_GetBlockAt(World* world, int x, int y, int z);
Block* Chunk_GetBlock(Chunk* chunk, int x, int y, int z);
uint64_t HashChunkCoord(int x, int z);
Block GetBlockWithNeighbors(
    Chunk* chunk, Chunk** neighbors,
    int x, int y, int z);
void RegenerateCurrentChunk(GameState* pState);
void MarkChunkDirtyAtWorldPos(World* world, int wx, int wy, int wz);
void ResolveCollision(GameState* pState, Vector3* currentPos, Vector3* nextPos, BOOL* outIsOnGround);
void UpdatePhysics(GameState* pState, float deltaTime);
bool RaycastBlock(
    World* world,
    Vector3 origin,
    Vector3 direction,
    float maxDistance,
    Vector3* hitPos,
    Vector3* hitNormal,
    Block** outBlock);
bool LocalCache_IsAABBBlocked(Chunk* renderChunks[3][3], Vector3 min, Vector3 max);
void ClearChunk(Chunk* chunk);
void RegenerateCurrentChunk(GameState* pState);
void* GrowArray(void* array, size_t elemSize, size_t* capacity, size_t count);
// Object LoadOBJ(const char* filename);
#endif  /* CHUNKS */

/***************************** TERRAIN GENERATION *****************************/
#if 1
void GenerateChunkTerrain(Chunk* chunk);
void GenerateChunk(Chunk* chunk);
void CarveCaves(Chunk* chunk);
#endif  /* TERRAIN GENERATION */

/*********************************** BUILD ************************************/
#if 1
void BuildHollowRectangularWall(World* world, Block wallBlock,
    int startX, int startY, int startZ,
    int width, int height, int depth);
void BuildTriangularRoof(World* world, Block roofBlock,
    int startX, int startY, int startZ,
    int width, int depth, int wallHeight);
void BuildHouse(World* world, Block wallBlock, Block roofBlock);
#endif  /* BUILD */

#endif  /* WORLD */

/******************************************************************************
 *                                                                            *
 *                              GRAPHICS LIBRARY                              *
 *                                                                            *
 ******************************************************************************/
#if 1
#define INITIAL_QUADS_CAPACITY 2048

typedef struct {
    int x, y, z;
    int dx, dy, dz;
    int face;
    uint8_t blockId;
} Quad;

void ClearBackbufferWithWhite(GameState* pState);
void ClearZBuffer(GameState* pState);
void DrawLine3D_ZBuffer(GameState* pState, Matrix4x4 view, Matrix4x4 proj, Vector3 a, Vector3 b, COLORREF color);
void DrawLine(GameState* pState, int x0, int y0, int x1, int y1, BYTE r, BYTE g, BYTE b);
void DrawPixel(GameState* pState, int x, int y, float z, COLORREF color);
void RasterizeTriangleTextured(
    GameState* pState,
    Vector3 pts[3],      // screen coords (x,y in pixels), z = NDC.z [-1..1]
    float invWs[3],      // 1/clip.w at each vertex for perspective correction
    Vector2 uvs[3],      // UV coords [0..1]
    BYTE* texture,       // 24-bit BGR texture data, row aligned
    int texWidth,
    int texHeight,
    float intensity);
bool IsTriangleInsideFrustum(const VertexOut vs[3]);
void EmitTriangle(GameState* pState, VertexOut tri[3], BYTE* texture, Vector3 lightDir);
COLORREF GetFoliageColor(Vector3 worldPos);
void ColorBlendTexture(BYTE* pSource, BYTE* pDest, COLORREF color);
void AlphaBlendTexture(BYTE* pSource, BYTE* pDest);
void DrawCube(GameState* pState,
    Matrix4x4   model,          // model-to-world transform
    Matrix4x4   view,           // world-to-view tranform
    Matrix4x4   projection,     // view-to-clip (perspective)
    Block* block,
    int visibleFaces,
    Vector3 worldPos);
void DrawTriangles(GameState* pState,
    Matrix4x4   model,        // model-to-world transform
    Matrix4x4   view,         // world-to-view transform
    Matrix4x4   projection,   // view-to-clip (perspective)
    BYTE* texture);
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
);
void DrawCubeWireframe(GameState* pState,
    Matrix4x4 model,
    Matrix4x4 view,
    Matrix4x4 projection,
    DWORD color,
    int visibleFaces);
BOOL CreatePixelBuffer(Pixbuf* pPixBuf, unsigned int width, unsigned int height);
void ReleasePixelBuffer(Pixbuf* pPixBuf);
#endif  /* GRAPHICS LIBRARY */

/******************************************************************************
 *                                                                            *
 *                                   RENDER                                   *
 *                                                                            *
 ******************************************************************************/
#if 1

typedef struct _ChunkMesh {
    Quad* quads;       // pointer to heap‐allocated quads
    size_t count;       // how many quads we actually have
    size_t capacity;    // how many quads the buffer can hold
} ChunkMesh;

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

/* --- LOCAL CHUNK CACHE -----------------------------------------------------*/
void UpdateRenderChunks(GameState* pState);
void EnsureChunksAroundCamera(World* world, Vector3 cameraPos);
Block* LocalCache_GetBlock(GameState* pState, int wx, int wy, int wz);
bool LocalCache_BlockSolid(GameState* pState, int wx, int wy, int wz);
void RenderVisibleChunksNew(GameState* pState, Matrix4x4 view);
void RenderVisibleChunksOld(GameState* pState, Matrix4x4 view);
void RenderVisibleChunks(GameState* pState, Matrix4x4 view);

/* --- GREEDY MESHING --------------------------------------------------------*/
ChunkMesh GreedyMeshChunk(Chunk* chunk, Chunk* neighbors[6]);

void RenderVisibleChunks(GameState* pState, Matrix4x4 view);
bool LocalCache_IsAABBBlocked(Chunk* renderChunks[3][3], Vector3 min, Vector3 max);
Block* LocalCache_GetBlock(GameState* pState, int wx, int wy, int wz);
void UpdateRenderChunks(GameState* pState);
void DrawCubeWireframe(GameState* pState, Matrix4x4 model, Matrix4x4 view, Matrix4x4 projection, DWORD color, int visibleFaces);
void EmitQuad(ChunkMesh* mesh, int x, int y, int z, int dx, int dy, int dz, int face, uint8_t blockId);

/* --- GUI -------------------------------------------------------------------*/
void DrawCrosshair(HDC hdc, RECT* rcClient);
void DrawGUI(GameState* pState);

#endif  /* RENDER */

#endif  /* WINCRAFT_H */
