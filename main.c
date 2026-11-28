/*
 * MinerCraft DS / DSi  -  PSP surumunun kucultulmus DS portu (libnds)
 *
 * Dunya 64x32x64 (128 KB), duz renkli bloklar, DS 3D motoru (1400 dortgen siniri).
 * Ust ekran: 3D oyun. Alt ekran (dokunmatik): hotbar + envanter + menu.
 * Kontroller icin ds_input.h dosyasina bak.
 */
#include <nds.h>
#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "ds_input.h"

#define WX 64
#define WY 32
#define WZ 64
#define SEA 9
#define R_VIEW 10
#define QCAP 1400
#define ONE 4096
#define HW 1229              /* oyuncu yaricapi 0.3 blok */
#define H_STAND 7373         /* 1.8 blok */
#define H_CROUCH 6144        /* 1.5 blok */
#define EYE_STAND 6636
#define EYE_CROUCH 5400
#define MAXITEM 24
#define REACH_STEPS 55

enum { AIR, GRASS, DIRT, STONE, COBBLE, SAND, GRAVEL, LOG, LEAVES, PLANKS, WATER, BEDROCK,
       COAL, IRON, GLASS, BRICK, NBLK };

static const char *BN[NBLK] = {"-", "CIM", "TOPRAK", "TAS", "KIRMA TAS", "KUM", "CAKIL", "KUTUK",
    "YAPRAK", "TAHTA", "SU", "ANA KAYA", "KOMUR", "DEMIR", "CAM", "TUGLA"};
static const char *BC[NBLK] = {"--", "CI", "TO", "TA", "KT", "KM", "CK", "KU",
    "YA", "TH", "SU", "AK", "KO", "DE", "CM", "TG"};
static const u8 HARD[NBLK] = {0, 30, 25, 90, 90, 20, 25, 60, 10, 50, 0, 0, 100, 120, 15, 100};

#define C3(r,g,b) {r,g,b}
/* her blok: ust, yan, alt */
static const u8 COL[NBLK][3][3] = {
    {C3(0,0,0), C3(0,0,0), C3(0,0,0)},
    {C3(98,160,60), C3(105,115,55), C3(121,85,55)},
    {C3(121,85,55), C3(121,85,55), C3(121,85,55)},
    {C3(125,125,125), C3(125,125,125), C3(125,125,125)},
    {C3(100,100,100), C3(100,100,100), C3(100,100,100)},
    {C3(219,207,142), C3(219,207,142), C3(219,207,142)},
    {C3(138,128,126), C3(138,128,126), C3(138,128,126)},
    {C3(150,120,70), C3(100,75,40), C3(150,120,70)},
    {C3(50,120,40), C3(50,120,40), C3(50,120,40)},
    {C3(170,135,80), C3(170,135,80), C3(170,135,80)},
    {C3(40,80,200), C3(40,80,200), C3(40,80,200)},
    {C3(50,50,50), C3(50,50,50), C3(50,50,50)},
    {C3(75,75,75), C3(75,75,75), C3(75,75,75)},
    {C3(175,140,120), C3(175,140,120), C3(175,140,120)},
    {C3(200,230,240), C3(200,230,240), C3(200,230,240)},
    {C3(150,70,60), C3(150,70,60), C3(150,70,60)},
};
static u16 shade[2][NBLK][6]; /* yuz: 0 ust,1 alt,2 +X,3 -X,4 +Z,5 -Z */

static void build_shade(void)
{
    static const u8 fs[6] = {255, 140, 200, 200, 175, 175};
    for (int v = 0; v < 2; v++)
        for (int b = 0; b < NBLK; b++)
            for (int f = 0; f < 6; f++) {
                const u8 *c = COL[b][f == 0 ? 0 : (f == 1 ? 2 : 1)];
                int m = (v ? 236 : 256) * fs[f] / 255;
                shade[v][b][f] = RGB15((c[0] * m >> 8) >> 3, (c[1] * m >> 8) >> 3, (c[2] * m >> 8) >> 3);
            }
}

/* ---------------- dunya ---------------- */
static u8 world[WX * WY * WZ];
static u32 seedg;

#define SOLID(b) ((b) != AIR && (b) != WATER)

static inline u8 gb(int x, int y, int z)
{
    if (y < 0 || x < 0 || x >= WX || z < 0 || z >= WZ) return BEDROCK;
    if (y >= WY) return AIR;
    return world[(y * WZ + z) * WX + x];
}
static inline void sb(int x, int y, int z, u8 b)
{
    if (y < 0 || y >= WY || x < 0 || x >= WX || z < 0 || z >= WZ) return;
    world[(y * WZ + z) * WX + x] = b;
}

static u32 hsh(int x, int z)
{
    u32 h = (u32)x * 374761393u + (u32)z * 668265263u + seedg;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static int vnoise(int x, int z, int s)
{
    int m = (1 << s) - 1, x0 = x >> s, z0 = z >> s;
    int u = ((x & m) << 8) >> s, w = ((z & m) << 8) >> s;
    u = (u * u * (768 - 2 * u)) >> 16;
    w = (w * w * (768 - 2 * w)) >> 16;
    int a = hsh(x0, z0) & 255, b = hsh(x0 + 1, z0) & 255;
    int c = hsh(x0, z0 + 1) & 255, d = hsh(x0 + 1, z0 + 1) & 255;
    int t = a + (((b - a) * u) >> 8), bt = c + (((d - c) * u) >> 8);
    return t + (((bt - t) * w) >> 8);
}

static void gen_world(u32 seed)
{
    seedg = seed;
    memset(world, 0, sizeof(world));
    for (int z = 0; z < WZ; z++)
        for (int x = 0; x < WX; x++) {
            int h = 4 + ((vnoise(x, z, 5) * 9) >> 8) + ((vnoise(x, z, 4) * 6) >> 8) + ((vnoise(x, z, 3) * 3) >> 8);
            int beach = h <= SEA + 1;
            for (int y = 0; y <= h; y++) {
                u8 b;
                if (y == 0) b = BEDROCK;
                else if (y < h - 3) {
                    b = STONE;
                    u32 r = hsh(x + y * 1031, z + 77);
                    if (y >= 2 && (r % 64) == 0) b = COAL;
                    else if (y < 9 && (r % 90) == 1) b = IRON;
                } else if (y < h) b = (beach && y >= h - 2) ? SAND : DIRT;
                else b = beach ? SAND : GRASS;
                sb(x, y, z, b);
            }
            for (int y = h + 1; y <= SEA; y++) sb(x, y, z, WATER);
        }
    /* agaclar */
    for (int z = 3; z < WZ - 3; z++)
        for (int x = 3; x < WX - 3; x++) {
            if ((hsh(x * 13 + 5, z * 7 + 9) % 45) != 0) continue;
            int h = WY - 1;
            while (h > 0 && gb(x, h, z) == AIR) h--;
            if (gb(x, h, z) != GRASS) continue;
            int top = h + 4 + (hsh(x, z) & 1);
            if (top + 2 >= WY) continue;
            for (int ly = top - 2; ly <= top + 1; ly++) {
                int r = (ly >= top) ? 1 : 2;
                for (int dz = -r; dz <= r; dz++)
                    for (int dx = -r; dx <= r; dx++) {
                        if (r == 2 && abs(dx) == 2 && abs(dz) == 2) continue;
                        if (gb(x + dx, ly, z + dz) == AIR) sb(x + dx, ly, z + dz, LEAVES);
                    }
            }
            for (int y = h + 1; y <= top; y++) sb(x, y, z, LOG);
        }
}

/* ---------------- oyuncu ---------------- */
static s32 px, py, pz;
static int yaw, pitch;               /* 15-bit aci */
static int onGround, crouching, inWater, eyeWater;
static s32 pvy;
static u8 hot[HOTBAR_SLOTS];
static int slot;
static u16 inv[NBLK];
static int sens = 4;

static int collides(s32 x, s32 y, s32 z, s32 h)
{
    int x0 = (x - HW) >> 12, x1 = (x + HW) >> 12;
    int z0 = (z - HW) >> 12, z1 = (z + HW) >> 12;
    int y0 = y >> 12, y1 = (y + h - 1) >> 12;
    for (int yy = y0; yy <= y1; yy++)
        for (int zz = z0; zz <= z1; zz++)
            for (int xx = x0; xx <= x1; xx++)
                if (SOLID(gb(xx, yy, zz))) return 1;
    return 0;
}

static void spawn_player(void)
{
    for (int r = 0; r < 28; r++)
        for (int a = 0; a < 16; a++) {
            int x = WX / 2 + ((a % 4) - 1) * r / 2, z = WZ / 2 + ((a / 4) - 1) * r / 2;
            int y = WY - 1;
            while (y > 0 && gb(x, y, z) == AIR) y--;
            u8 b = gb(x, y, z);
            if (y > SEA + 1 && (b == GRASS || b == SAND) && gb(x, y + 1, z) == AIR && gb(x, y + 2, z) == AIR) {
                px = (x << 12) + 2048; pz = (z << 12) + 2048; py = (y + 1) << 12;
                pvy = 0; return;
            }
        }
    px = (WX / 2) << 12; pz = (WZ / 2) << 12; py = (WY - 2) << 12; pvy = 0;
}

static void new_game(u32 seed)
{
    gen_world(seed);
    spawn_player();
    yaw = pitch = 0;
    memset(hot, 0, sizeof(hot));
    memset(inv, 0, sizeof(inv));
    slot = 0;
}

/* ---------------- dusen esyalar ---------------- */
typedef struct { s32 x, y, z, vx, vy, vz; int age; u8 id, on; } Item;
static Item items[MAXITEM];

static void spawn_item(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, u8 id, int age)
{
    int k = 0, old = -1000000;
    for (int i = 0; i < MAXITEM; i++) {
        if (!items[i].on) { k = i; break; }
        if (items[i].age > old) { old = items[i].age; k = i; }
    }
    Item *it = &items[k];
    it->x = x; it->y = y; it->z = z; it->vx = vx; it->vy = vy; it->vz = vz;
    it->id = id; it->age = age; it->on = 1;
}

static void give(u8 id)
{
    int inhot = 0;
    for (int i = 0; i < HOTBAR_SLOTS; i++) if (hot[i] == id) inhot = 1;
    if (!inhot) for (int i = 0; i < HOTBAR_SLOTS; i++) if (hot[i] == 0) { hot[i] = id; break; }
    inv[id]++;
}

static int ui_dirty = 1;

static void update_items(void)
{
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &items[i];
        if (!it->on) continue;
        it->age++;
        if (it->age > 18000) { it->on = 0; continue; }
        it->vy -= 24; if (it->vy < -1200) it->vy = -1200;
        s32 nx = it->x + it->vx;
        if (SOLID(gb(nx >> 12, it->y >> 12, it->z >> 12))) it->vx = 0; else it->x = nx;
        s32 nz = it->z + it->vz;
        if (SOLID(gb(it->x >> 12, it->y >> 12, nz >> 12))) it->vz = 0; else it->z = nz;
        s32 ny = it->y + it->vy;
        if (SOLID(gb(it->x >> 12, ny >> 12, it->z >> 12))) {
            if (it->vy < 0) it->y = ((ny >> 12) + 1) << 12;
            it->vy = 0;
            it->vx = it->vx * 200 >> 8; it->vz = it->vz * 200 >> 8;
        } else it->y = ny;
        if (it->age > 0) {
            int dx = (px - it->x) >> 8, dz = (pz - it->z) >> 8, dy = (py + 3600 - it->y) >> 8;
            if (abs(dx) < 20 && abs(dz) < 20 && abs(dy) < 28 && inv[it->id] < 99) {
                give(it->id); it->on = 0; ui_dirty = 1;
            }
        }
    }
}

/* ---------------- hedef (isin) ---------------- */
static int hit, hx, hy, hz, ox, oy, oz, fx, fy, fz;

static void aim(void)
{
    int sy = sinLerp(yaw), cy = cosLerp(yaw), sp = sinLerp(pitch), cp = cosLerp(pitch);
    fx = -((sy * cp) >> 12); fy = sp; fz = -((cy * cp) >> 12);
    s32 ex = px, ey = py + (crouching ? EYE_CROUCH : EYE_STAND), ez = pz;
    int lx = ex >> 12, ly = ey >> 12, lz = ez >> 12;
    hit = 0;
    for (int i = 0; i < REACH_STEPS; i++) {
        ex += (fx * 410) >> 12; ey += (fy * 410) >> 12; ez += (fz * 410) >> 12;
        int cx = ex >> 12, cy2 = ey >> 12, cz = ez >> 12;
        if (cx == lx && cy2 == ly && cz == lz) continue;
        if (SOLID(gb(cx, cy2, cz))) {
            hit = 1; hx = cx; hy = cy2; hz = cz; ox = lx; oy = ly; oz = lz;
            return;
        }
        lx = cx; ly = cy2; lz = cz;
    }
}

/* ---------------- oyun mantigi ---------------- */
static int brkX = -1, brkY, brkZ, brkProg;
static int placeHold;
static char msg[32];
static int msgT;
static void setmsg(const char *m) { strncpy(msg, m, 31); msg[31] = 0; msgT = 150; ui_dirty = 1; }

static void do_break(void)
{
    u8 b = gb(hx, hy, hz);
    sb(hx, hy, hz, AIR);
    u8 d = b;
    if (b == GRASS) d = DIRT; else if (b == STONE) d = COBBLE; else if (b == LEAVES) d = AIR;
    if (d != AIR) spawn_item((hx << 12) + 2048, (hy << 12) + 1000, (hz << 12) + 2048, 0, 200, 0, d, 0);
}

static void update_player(const DSInput *in)
{
    yaw = (yaw - in->lookDX * sens * 12) & 0x7FFF;
    pitch -= in->lookDY * sens * 12;
    if (pitch > 7600) pitch = 7600;
    if (pitch < -7600) pitch = -7600;

    /* comelme: ayaga kalkarken tavan kontrolu */
    if (in->crouch) crouching = 1;
    else if (crouching && !collides(px, py, pz, H_STAND)) crouching = 0;
    s32 h = crouching ? H_CROUCH : H_STAND;

    inWater = gb(px >> 12, (py + 2000) >> 12, pz >> 12) == WATER;
    {
        s32 ey = py + (crouching ? EYE_CROUCH : EYE_STAND);
        eyeWater = gb(px >> 12, ey >> 12, pz >> 12) == WATER;
    }

    int s = sinLerp(yaw), c = cosLerp(yaw);
    int wx = -s * in->fwd + c * in->side;
    int wz = -c * in->fwd - s * in->side;
    if (in->fwd && in->side) { wx = wx * 181 >> 8; wz = wz * 181 >> 8; }
    int sp = crouching ? 110 : (in->sprint ? 382 : 293);
    if (inWater) sp = sp * 3 / 5;
    s32 vx = (wx * sp) >> 12, vz = (wz * sp) >> 12;

    s32 nx = px + vx;
    if (!collides(nx, py, pz, h) && !(crouching && onGround && !collides(nx, py - 300, pz, h))) px = nx;
    s32 nz = pz + vz;
    if (!collides(px, py, nz, h) && !(crouching && onGround && !collides(px, py - 300, nz, h))) pz = nz;

    if (in->jump) {
        if (inWater) { if (pvy < 160) pvy += 40; }
        else if (onGround) pvy = 573;
    }
    pvy -= inWater ? 6 : 32;
    if (pvy < (inWater ? -120 : -1500)) pvy = inWater ? -120 : -1500;
    onGround = 0;
    s32 ny = py + pvy;
    if (collides(px, ny, pz, h)) {
        if (pvy < 0) { py = ((ny >> 12) + 1) << 12; onGround = 1; }
        pvy = 0;
    } else py = ny;

    aim();

    /* kir */
    if (in->breakHeld && hit && gb(hx, hy, hz) != BEDROCK) {
        if (hx == brkX && hy == brkY && hz == brkZ) brkProg++;
        else { brkX = hx; brkY = hy; brkZ = hz; brkProg = 0; }
        if (brkProg >= HARD[gb(hx, hy, hz)]) { do_break(); brkProg = 0; brkX = -1; ui_dirty = 1; }
    } else { brkProg = 0; brkX = -1; }

    /* blok koy */
    if (in->placeHeld) placeHold++; else placeHold = 0;
    if (in->place || (placeHold > 15 && (placeHold % 6) == 0)) {
        u8 id = hot[slot];
        if (hit && id && inv[id] > 0) {
            u8 cur = gb(ox, oy, oz);
            int inb = ox >= 0 && ox < WX && oz >= 0 && oz < WZ && oy >= 0 && oy < WY;
            int overlap = (px + HW > (ox << 12)) && (px - HW < ((ox + 1) << 12)) &&
                          (pz + HW > (oz << 12)) && (pz - HW < ((oz + 1) << 12)) &&
                          (py + h > (oy << 12)) && (py < ((oy + 1) << 12));
            if (inb && (cur == AIR || cur == WATER) && !overlap) {
                sb(ox, oy, oz, id); inv[id]--; ui_dirty = 1;
            }
        }
    }

    /* esya at */
    if (in->drop) {
        u8 id = hot[slot];
        if (id && inv[id] > 0) {
            inv[id]--;
            spawn_item(px + (fx >> 2), py + (crouching ? EYE_CROUCH : EYE_STAND) - 800, pz + (fz >> 2),
                       (fx * 140) >> 12, (fy * 140 >> 12) + 100, (fz * 140) >> 12, id, -60);
            ui_dirty = 1;
        }
    }

    if (in->hotbarSelect >= 0 && in->hotbarSelect != slot) { slot = in->hotbarSelect; ui_dirty = 1; }
    if (in->select) { sens = sens % 8 + 1; ui_dirty = 1; }
}

/* ---------------- cizim ---------------- */
typedef struct { s8 x, y, z; u16 d2; } Off;
static Off offs[4400];
static int noff;

static int cmp_off(const void *a, const void *b) { return (int)((const Off *)a)->d2 - (int)((const Off *)b)->d2; }

static void build_offsets(void)
{
    noff = 0;
    for (int y = -R_VIEW; y <= R_VIEW; y++)
        for (int z = -R_VIEW; z <= R_VIEW; z++)
            for (int x = -R_VIEW; x <= R_VIEW; x++) {
                int d2 = x * x + y * y + z * z;
                if (d2 > R_VIEW * R_VIEW) continue;
                offs[noff].x = x; offs[noff].y = y; offs[noff].z = z; offs[noff].d2 = d2; noff++;
            }
    qsort(offs, noff, sizeof(Off), cmp_off);
}

static inline int vis(u8 b, u8 n)
{
    if (b == WATER) return n == AIR;
    if (n == AIR || n == WATER) return 1;
    if (n == LEAVES || n == GLASS) return b != n;
    return 0;
}

#define V(x, y, z) glVertex3v16((x), (y), (z))

static void box(int x0, int y0, int z0, int x1, int y1, int z1, const u16 *c)
{
    glColor(c[0]); V(x0, y1, z0); V(x0, y1, z1); V(x1, y1, z1); V(x1, y1, z0);
    glColor(c[1]); V(x0, y0, z0); V(x1, y0, z0); V(x1, y0, z1); V(x0, y0, z1);
    glColor(c[2]); V(x1, y0, z0); V(x1, y1, z0); V(x1, y1, z1); V(x1, y0, z1);
    glColor(c[3]); V(x0, y0, z0); V(x0, y0, z1); V(x0, y1, z1); V(x0, y1, z0);
    glColor(c[4]); V(x0, y0, z1); V(x1, y0, z1); V(x1, y1, z1); V(x0, y1, z1);
    glColor(c[5]); V(x0, y0, z0); V(x0, y1, z0); V(x1, y1, z0); V(x1, y0, z0);
}

static void render(void)
{
    s32 ex = px, ey = py + (crouching ? EYE_CROUCH : EYE_STAND), ez = pz;
    int bx0 = ex >> 12, by0 = ey >> 12, bz0 = ez >> 12;

    if (eyeWater) glClearColor(3, 8, 20, 31); else glClearColor(14, 22, 31, 31);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotateXi(-pitch);
    glRotateYi(-yaw);
    glTranslatef32(-(ex & 4095), -(ey & 4095), -(ez & 4095));
    glScalef32(inttof32(8), inttof32(8), inttof32(8));

    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glBegin(GL_QUADS);
    int nq = 0;
    for (int i = 0; i < noff && nq < QCAP; i++) {
        int dx = offs[i].x, dy = offs[i].y, dz = offs[i].z, d2 = offs[i].d2;
        if (d2 > 10) {
            int dt = ((fx * dx + fy * dy + fz * dz) >> 12) + 3;
            if (dt <= 0 || 3 * dt * dt < d2) continue;
        }
        int wx = bx0 + dx, wy = by0 + dy, wz = bz0 + dz;
        if (wx < 0 || wx >= WX || wz < 0 || wz >= WZ || wy < 0 || wy >= WY) continue;
        u8 b = world[(wy * WZ + wz) * WX + wx];
        if (b == AIR) continue;
        const u16 *sh = shade[(wx ^ wy ^ wz) & 1][b];
        int X0 = dx * 512, Y0 = dy * 512, Z0 = dz * 512, X1 = X0 + 512, Y1 = Y0 + 512, Z1 = Z0 + 512;
        if (ey > ((wy + 1) << 12) && vis(b, gb(wx, wy + 1, wz))) { glColor(sh[0]); V(X0, Y1, Z0); V(X0, Y1, Z1); V(X1, Y1, Z1); V(X1, Y1, Z0); nq++; }
        if (ey < (wy << 12) && vis(b, gb(wx, wy - 1, wz)))       { glColor(sh[1]); V(X0, Y0, Z0); V(X1, Y0, Z0); V(X1, Y0, Z1); V(X0, Y0, Z1); nq++; }
        if (ex > ((wx + 1) << 12) && vis(b, gb(wx + 1, wy, wz))) { glColor(sh[2]); V(X1, Y0, Z0); V(X1, Y1, Z0); V(X1, Y1, Z1); V(X1, Y0, Z1); nq++; }
        if (ex < (wx << 12) && vis(b, gb(wx - 1, wy, wz)))       { glColor(sh[3]); V(X0, Y0, Z0); V(X0, Y0, Z1); V(X0, Y1, Z1); V(X0, Y1, Z0); nq++; }
        if (ez > ((wz + 1) << 12) && vis(b, gb(wx, wy, wz + 1))) { glColor(sh[4]); V(X0, Y0, Z1); V(X1, Y0, Z1); V(X1, Y1, Z1); V(X0, Y1, Z1); nq++; }
        if (ez < (wz << 12) && vis(b, gb(wx, wy, wz - 1)))       { glColor(sh[5]); V(X0, Y0, Z0); V(X0, Y1, Z0); V(X1, Y1, Z0); V(X1, Y0, Z0); nq++; }
    }
    /* esyalar */
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &items[i];
        if (!it->on) continue;
        int cx = (it->x - (bx0 << 12)) >> 3, cz = (it->z - (bz0 << 12)) >> 3;
        int cy = ((it->y - (by0 << 12)) >> 3) + (sinLerp(it->age << 9) >> 6);
        box(cx - 64, cy, cz - 64, cx + 64, cy + 128, cz + 64, shade[0][it->id]);
    }
    glEnd();

    /* hedef cercevesi */
    if (hit) {
        int a = (hx - bx0) * 512 - 6, b = (hy - by0) * 512 - 6, c = (hz - bz0) * 512 - 6, s = 524;
        u16 k[6] = {0, 0, 0, 0, 0, 0};
        glPolyFmt(POLY_ALPHA(0) | POLY_CULL_NONE | POLY_ID(2));
        glBegin(GL_QUADS);
        box(a, b, c, a + s, b + s, c + s, k);
        glEnd();
    }

    /* nisangah */
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrthof32(inttof32(-4), inttof32(4), inttof32(-3), inttof32(3), inttof32(-1), inttof32(1));
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(3));
    glBegin(GL_QUADS);
    glColor(RGB15(31, 31, 31));
    V(-160, -24, 0); V(160, -24, 0); V(160, 24, 0); V(-160, 24, 0);
    V(-24, -160, 0); V(24, -160, 0); V(24, -24, 0); V(-24, -24, 0);
    V(-24, 24, 0); V(24, 24, 0); V(24, 160, 0); V(-24, 160, 0);
    glEnd();
    glPopMatrix(1);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix(1);
    glMatrixMode(GL_MODELVIEW);

    glFlush(0);
}

/* ---------------- kayit ---------------- */
typedef struct { char magic[4]; s32 px, py, pz, yaw, pitch; u8 hot[HOTBAR_SLOTS]; u8 slot, pad; u16 inv[NBLK]; } SaveHdr;
static int fatok;
#define SAVEFILE "minercraft_ds.sav"

static void save_game(void)
{
    if (!fatok) { setmsg("SD KART YOK"); return; }
    FILE *f = fopen(SAVEFILE, "wb");
    if (!f) { setmsg("KAYIT HATASI"); return; }
    SaveHdr h; memset(&h, 0, sizeof(h));
    memcpy(h.magic, "MCDS", 4);
    h.px = px; h.py = py; h.pz = pz; h.yaw = yaw; h.pitch = pitch; h.slot = slot;
    memcpy(h.hot, hot, sizeof(hot)); memcpy(h.inv, inv, sizeof(inv));
    fwrite(&h, sizeof(h), 1, f); fwrite(world, 1, sizeof(world), f);
    fclose(f);
    setmsg("KAYDEDILDI");
}

static void load_game(void)
{
    if (!fatok) { setmsg("SD KART YOK"); return; }
    FILE *f = fopen(SAVEFILE, "rb");
    if (!f) { setmsg("KAYIT YOK"); return; }
    SaveHdr h;
    if (fread(&h, sizeof(h), 1, f) != 1 || memcmp(h.magic, "MCDS", 4) || fread(world, 1, sizeof(world), f) != sizeof(world)) {
        fclose(f); setmsg("KAYIT BOZUK"); return;
    }
    fclose(f);
    px = h.px; py = h.py; pz = h.pz; yaw = h.yaw; pitch = h.pitch; slot = h.slot % HOTBAR_SLOTS;
    memcpy(hot, h.hot, sizeof(hot)); memcpy(inv, h.inv, sizeof(inv));
    memset(items, 0, sizeof(items));
    setmsg("YUKLENDI");
}

/* ---------------- alt ekran arayuzu ---------------- */
enum { ST_PLAY, ST_MENU, ST_INV };
static int state = ST_PLAY, menuSel;
static const char *MENU_N[4] = {"DEVAM ET", "KAYDET", "YUKLE", "YENI DUNYA"};
static const u8 INVLIST[] = {GRASS, DIRT, STONE, COBBLE, SAND, GRAVEL, LOG, LEAVES, PLANKS, COAL, IRON, GLASS, BRICK};
#define NINV ((int)sizeof(INVLIST))
static const struct { u8 in, nin, out, nout; } REC[3] = {{LOG, 1, PLANKS, 4}, {SAND, 2, GLASS, 1}, {COBBLE, 4, BRICK, 2}};

static void ui_draw(void)
{
    consoleClear();
    if (state == ST_MENU) {
        iprintf("\x1b[2;8HMINERCRAFT DS");
        for (int i = 0; i < 4; i++) iprintf("\x1b[%d;8H%c %s", 6 + i * 2, i == menuSel ? '>' : ' ', MENU_N[i]);
        iprintf("\x1b[15;1HD-Pad:yuru Dokunmatik:bakis");
        iprintf("\x1b[16;1HL:koy R:kir Y:envanter X:comel");
        iprintf("\x1b[17;1HB:zipla A:esya at SELECT:hassas.");
    } else if (state == ST_INV) {
        iprintf("\x1b[0;0HENVANTER (Y/B: kapat)  SLOT %d", slot + 1);
        for (int i = 0; i < NINV; i++)
            iprintf("\x1b[%d;1H%-10s %2d", 1 + i, BN[INVLIST[i]], inv[INVLIST[i]]);
        for (int i = 0; i < 3; i++)
            iprintf("\x1b[%d;1H%d %s > %d %s", 15 + i, REC[i].nin, BN[REC[i].in], REC[i].nout, BN[REC[i].out]);
    } else {
        iprintf("\x1b[0;0HMINERCRAFT DS      HASS:%d", sens);
        if (hit) iprintf("\x1b[1;0H%s", BN[gb(hx, hy, hz)]);
        if (brkProg > 0 && brkX >= 0) {
            int n = brkProg * 10 / (HARD[gb(brkX, brkY, brkZ)] ? HARD[gb(brkX, brkY, brkZ)] : 1);
            iprintf("\x1b[2;0H[");
            for (int i = 0; i < 10; i++) iprintf("%c", i < n ? '=' : ' ');
            iprintf("]");
        }
        iprintf("\x1b[4;0HSTART:menu  Y:envanter");
    }
    if (msgT > 0) iprintf("\x1b[19;1H%s", msg);
    /* hotbar */
    iprintf("\x1b[21;%dH^", 2 + slot * 3 + 1);
    for (int i = 0; i < HOTBAR_SLOTS; i++) {
        iprintf("\x1b[22;%dH%s", 2 + i * 3, BC[hot[i]]);
        if (hot[i]) iprintf("\x1b[23;%dH%2d", 2 + i * 3, inv[hot[i]]);
    }
    iprintf("\x1b[20;0H%s", hot[slot] ? BN[hot[slot]] : "");
    ui_dirty = 0;
}

static void menu_action(int i)
{
    if (i == 0) { state = ST_PLAY; }
    else if (i == 1) save_game();
    else if (i == 2) { load_game(); state = ST_PLAY; }
    else { new_game((u32)time(NULL) ^ (u32)REG_VCOUNT); memset(items, 0, sizeof(items)); state = ST_PLAY; }
    ui_dirty = 1;
}

static void handle_ui(const DSInput *in)
{
    if (state == ST_MENU) {
        if (in->up) { menuSel = (menuSel + 3) % 4; ui_dirty = 1; }
        if (in->down) { menuSel = (menuSel + 1) % 4; ui_dirty = 1; }
        if (in->drop) menu_action(menuSel);
        if (in->back || in->menu) { state = ST_PLAY; ui_dirty = 1; }
        if (in->tap) {
            int row = in->tapY / 8;
            if (row >= 6 && row <= 13) { menuSel = (row - 6) / 2; menu_action(menuSel); }
        }
    } else if (state == ST_INV) {
        if (in->inventory || in->back) { state = ST_PLAY; ui_dirty = 1; }
        if (in->hotbarSelect >= 0) { slot = in->hotbarSelect; ui_dirty = 1; }
        if (in->tap && in->tapY < HOTBAR_Y) {
            int row = in->tapY / 8;
            if (row >= 1 && row <= NINV) {
                hot[slot] = INVLIST[row - 1]; ui_dirty = 1;
            } else if (row >= 15 && row <= 17) {
                int r = row - 15;
                if (inv[REC[r].in] >= REC[r].nin && inv[REC[r].out] + REC[r].nout <= 99) {
                    inv[REC[r].in] -= REC[r].nin; inv[REC[r].out] += REC[r].nout;
                    int inhot = 0;
                    for (int i = 0; i < HOTBAR_SLOTS; i++) if (hot[i] == REC[r].out) inhot = 1;
                    if (!inhot) for (int i = 0; i < HOTBAR_SLOTS; i++) if (hot[i] == 0) { hot[i] = REC[r].out; break; }
                    ui_dirty = 1;
                }
            }
        }
    } else {
        if (in->menu) { state = ST_MENU; ui_dirty = 1; }
        if (in->inventory) { state = ST_INV; ui_dirty = 1; }
    }
}

int main(void)
{
    videoSetMode(MODE_0_3D);
    glInit();
    glEnable(GL_ANTIALIAS);
    glClearColor(14, 22, 31, 31);
    glClearPolyID(63);
    glClearDepth(GL_MAX_DEPTH);
    glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(70, 256.0 / 192.0, 0.1, 40);
    glMatrixMode(GL_MODELVIEW);

    consoleDemoInit();
    fatok = fatInitDefault();

    build_shade();
    build_offsets();
    new_game((u32)time(NULL) ^ (u32)REG_VCOUNT);

    int lastAim = -1, lastPct = -1;
    DSInput in;
    while (1) {
        ds_input_poll(&in);
        handle_ui(&in);
        if (state == ST_PLAY) {
            update_player(&in);
        } else {
            aim();
        }
        update_items();

        int aimId = hit ? gb(hx, hy, hz) : 0;
        int pct = (brkProg > 0 && brkX >= 0 && HARD[gb(brkX, brkY, brkZ)]) ? brkProg * 10 / HARD[gb(brkX, brkY, brkZ)] : 0;
        if (aimId != lastAim || pct != lastPct) { lastAim = aimId; lastPct = pct; ui_dirty = 1; }
        if (msgT > 0 && --msgT == 0) ui_dirty = 1;
        if (ui_dirty) ui_draw();

        render();
        swiWaitForVBlank();
    }
    return 0;
}
