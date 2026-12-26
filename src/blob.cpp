// GTA V PS5 Menu - PPSA03420 v01.011.001
// Freestanding, relocation-free, position-independent.
#include <stdint.h>
#include "rvas.h"

#define GBASE 0x400000ULL

struct NativeCtx {
    void*    pReturn;
    uint32_t nArgCount;
    uint32_t _p0;
    void*    pArgs;
    uint32_t nDataCount;
    uint32_t _p1;
    uint64_t ret[8];
    uint64_t arg[32];
};
typedef void (*NativeFn)(NativeCtx*);

extern "C" {
volatile uint64_t g_origRun   = 0;
volatile uint64_t g_hits      = 0;
volatile uint64_t g_menuOpen  = 0;
volatile uint64_t g_dbgPed    = 0;
volatile uint64_t g_dbgAction = 0;
volatile uint64_t g_dbgCalls  = 0;
volatile uint64_t g_dbgTpX    = 0;
volatile uint64_t g_dbgPage   = 0;
}

static uint32_t g_lastFrame = 0xFFFFFFFFu;

static void Zero(void* p, uint64_t n) { uint8_t* d = (uint8_t*)p; for (uint64_t i = 0; i < n; ++i) d[i] = 0; }
static char* SCat(char* d, char* e, const char* s) { while (*s && d < e - 1) *d++ = *s++; *d = 0; return d; }
static char* ICat(char* d, char* e, int64_t v) {
    if (v < 0) { if (d < e - 1) *d++ = '-'; v = -v; }
    char t[24]; int n = 0;
    if (!v) t[n++] = '0';
    while (v) { t[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n && d < e - 1) *d++ = t[--n];
    *d = 0; return d;
}
static char g_buf[96];
static const char* Lbl(const char* name, int64_t v) {
    char* e = g_buf + sizeof(g_buf);
    char* p = SCat(g_buf, e, name); p = SCat(p, e, ": "); ICat(p, e, v); return g_buf;
}
static const char* LblS(const char* name, const char* v) {
    char* e = g_buf + sizeof(g_buf);
    char* p = SCat(g_buf, e, name); p = SCat(p, e, ": "); SCat(p, e, v); return g_buf;
}
static const char* OnOff(const char* name, bool b) { return LblS(name, b ? "ON" : "OFF"); }

static NativeCtx g_ctx;
static inline void Prep() { Zero(&g_ctx, sizeof(g_ctx)); g_ctx.pReturn = g_ctx.ret; g_ctx.pArgs = g_ctx.arg; }
static inline void PI(int64_t v)     { g_ctx.arg[g_ctx.nArgCount++] = (uint64_t)v; }
static inline void PP(const void* p) { g_ctx.arg[g_ctx.nArgCount++] = (uint64_t)p; }
static inline void PF(float f)       { uint32_t b; __builtin_memcpy(&b, &f, 4); g_ctx.arg[g_ctx.nArgCount++] = b; }
static inline void Fire(uint64_t rva){ ++g_dbgCalls; ((NativeFn)(GBASE + rva))(&g_ctx); }
static inline uint32_t R32()         { return (uint32_t)g_ctx.ret[0]; }
static inline float RF()             { float f; uint32_t b = (uint32_t)g_ctx.ret[0]; __builtin_memcpy(&f, &b, 4); return f; }

static int Ped()  { Prep(); Fire(RVA_PLAYER_PED_ID); return (int)R32(); }
static int Plr()  { Prep(); Fire(RVA_PLAYER_ID);     return (int)R32(); }
static uint32_t Hash(const char* s) { Prep(); PP(s); Fire(RVA_GET_HASH_KEY); return R32(); }
static int Veh() {
    int p = Ped();
    Prep(); PI(p); PI(0); Fire(RVA_IS_PED_IN_ANY_VEHICLE);
    if (!R32()) return 0;
    Prep(); PI(p); PI(0); Fire(RVA_GET_VEHICLE_PED_IS_IN);
    return (int)R32();
}
struct V3 { float x, y, z; };
static V3 Coords(int ent) {
    Prep(); PI(ent); PI(1); Fire(RVA_GET_ENTITY_COORDS);
    float* f = (float*)g_ctx.ret;
    V3 v; v.x = f[0]; v.y = f[2]; v.z = f[4]; return v;
}
static bool Held(int c)  { Prep(); PI(0); PI(c); Fire(RVA_IS_DISABLED_CONTROL_PRESSED);      return R32() != 0; }
static bool Tap(int c)   { Prep(); PI(0); PI(c); Fire(RVA_IS_DISABLED_CONTROL_JUST_PRESSED); return R32() != 0; }
static void Block(int c) { Prep(); PI(0); PI(c); PI(1); Fire(RVA_DISABLE_CONTROL_ACTION); }

static void Rect(float x, float y, float w, float h, int r, int g, int b, int a) {
    Prep(); PF(x); PF(y); PF(w); PF(h); PI(r); PI(g); PI(b); PI(a); PI(0); Fire(RVA_DRAW_RECT);
}
static void Txt(const char* s, float x, float y, float sc, int r, int g, int b, bool mid) {
    Prep(); PI(0);                                Fire(RVA_SET_TEXT_FONT);
    Prep(); PF(0.0f); PF(sc);                     Fire(RVA_SET_TEXT_SCALE);
    Prep(); PI(r); PI(g); PI(b); PI
