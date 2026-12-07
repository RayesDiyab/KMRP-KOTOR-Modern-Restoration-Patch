/* KMRP Reverb: the shape of a room, what it is made of, and what a thing in it absorbs,
 * measured from the game's own files, so that a room's reverb can be worked out from the room
 * (src/controller-native/K1RoomReverb.cpp; docs/eax-openal-soft.md, section 9).
 *
 * Read from the game folder's Override first, else through chitin.key (kmrp-keyed.h: only the
 * resource's own bytes are read from the BIF). The engine's copies are never touched: its own
 * raw reader frees the copy it reads (CExoResMan::ServiceFromEncapsulatedRaw calls Free).
 *
 * The map. Every room of every layout in chitin.key and every model placeables.2da names is
 * measured once by tools/build_reverb_map.py, with this file's own code, into
 * kmrp-reverb-map.h, which the module reads directly (the maintainer, 2026-12-07: "it would be
 * easier if we already have a map of things that it reads from directly"). Only a room or a
 * model the player's Override replaces, or one the map does not have, is measured in the game.
 *
 * A room (its layout name and its place in the area, as the layout gives it):
 *   floor    the walkmesh's (.wok) walkable faces, in world coordinates already: their area,
 *            the area-weighted median height of their centres, and the box across them,
 *            widened by 1.5 m (a room whose walls stand outside its walkable floor)
 *   ceiling  over each point of the walkable floor (each walkable face cut into pieces of
 *            about 1 m2, a point at each piece's centre), the first of the model's (.mdl) drawn
 *            faces that face down (normal z below -0.5) and lie more than 1.5 m above it: the
 *            height, the area-weighted median of those heights over the floor, and the cover,
 *            the share of the floor that has one. A cover under a quarter: the room is
 *            open, and keeps the game's reverb. Until 2026-12-07 the ceiling was the median of
 *            every face down in the box, so an outer shell or a storey above could win (the
 *            Star Forge's m45aa_04a measured 77.8 m high; docs/audio-audit-1.6.1.md, RM-2)
 *   surface  the drawn faces inside the box, from 1 m under the floor to 1 m over the ceiling
 *            (a ship's hull or a skybox outside the room is left out), and never less than a
 *            box of the same floor and height has: 2F + 4 sqrt(F) h
 *   volume   each point of the floor's area times its own height, the median height for floor
 *            with no ceiling over it
 *   openings the walkmesh's perimeter edges that lead into another room of the layout (their
 *            transition is not -1), times the room's height up to 3 m, a doorway's: sound that
 *            leaves through them does not come back, so they absorb all of it (alpha 1)
 *   doorways the same edges, each straight run into one room kept with that room's index, for
 *            the blend at doorways (kmrp-doorway-blend.h; docs/eax-openal-soft.md, section 9.4)
 * The model's faces are placed through its nodes: each node's position turned by its parent's
 * rotation and added to the parent's place, and each node's orientation (a quaternion, w x y z)
 * applied after its parent's. 28,477 of the 72,204 nodes of the game's room models are turned
 * (in 631 of 1,219 models); until 2026-12-07 rotations were ignored, and 68 placements measured
 * open that are closed (docs/audio-audit-1.6.1.md, RM-1).
 *
 * Materials (the maintainer, 2026-12-07: "we should also account for different materials").
 * The models' own per-face material field is not one (a skybox's faces count 1 to 6 in
 * order); the walkmesh's is (surfacemat.2da), and a texture's name often says it (rock, bark,
 * hrdwd, grate, window; measured over the 1,220 room models of the game, 2026-12-07). So:
 *   a floor face        the walkmesh's material
 *   any other face      its texture's name, when the name says what it is; else, facing up,
 *                       the room's commonest floor; else the room's walls, which follow its
 *                       floor: a metal floor, a metal ship; stone, a stone hall; dirt, grass,
 *                       mud, sand, snow or leaves, rock; wood or carpet, wood
 *   a placeable         placeables.2da's label first (Crate_wooden, Bed2_comfy_doublebed,
 *                       Plant1_alien_potted: its textures are shared, so a chair is drawn
 *                       with the bed's), then each face's texture name, else metal
 * Each material's absorption coefficient is a standard one at middle frequencies (the mean of
 * 500 Hz and 1 kHz, rounded, from the usual published tables): see kAlpha. A face's
 * absorption is its area times its material's; the room's is the sum, the openings' added.
 *
 * MDL, as far as this reads it (after the 12-byte file header): the geometry header's root
 * node at +0x28; a node's flags (u16) at +0, position at +0x10, orientation (w x y z) at +0x1C,
 * children (offset, count) at +0x2C; a mesh node (flag 0x20, not the walkmesh's copy 0x200) has its mesh header at +0x50:
 * faces (offset, count) at +0x08, its first texture's name (32 bytes) at +0x58, the vertex
 * count (u16) at +0x130, the render flag (byte) at +0x139, the vertices' offset at +0x148. A
 * face is 32 bytes: its normal at +0, its three vertex indices (u16) at +26. BWM: "BWM V1.0",
 * vertices (count, offset) at 72, faces (count, offset) at 80, materials' offset at 88, edges
 * (count, offset) at 120: each edge 8 bytes, face * 3 + side, then the transition (int). */
#include "kmrp-embedded.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kmrp-path.h"
#ifdef _WIN32
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif
#ifdef _MSC_VER
#define fseeko _fseeki64
#endif

#define KMRP_FILE_LIMIT (64L << 20)
#include "kmrp-file.h"
#define KMRP_KEYED_LIMIT (64u << 20)
#include "kmrp-keyed.h"
#include "kmrp-2da.h"

#define TYPE_2DA 2017
#define TYPE_MDL 2002
#define TYPE_WOK 2016

/* ---- materials ---------------------------------------------------------------------------- */

enum {
    M_NONE, M_METAL, M_STONE, M_ROCK, M_WOOD, M_CARPET, M_FABRIC, M_GLASS, M_WATER, M_GRASS,
    M_DIRT, M_MUD, M_SAND, M_SNOW, M_LEAVES, M_FOLIAGE, M_BODY, M_COUNT
};
/* Absorption coefficients, the mean of 500 Hz and 1 kHz: painted steel and metal panels 0.07,
 * smooth stone, concrete and marble 0.03, rough natural rock 0.05, wood boards and panels 0.10,
 * heavy carpet 0.30, cloth and drapes 0.50, window glass 0.10, a water surface 0.01, grass and
 * leaves 0.30, earth 0.20, dry sand 0.30, fresh snow 0.60, plants 0.40, a body 0.40. M_NONE is
 * not a surface (a skybox, a light beam). */
static const double kAlpha[M_COUNT] = { 0, 0.07, 0.03, 0.05, 0.10, 0.30, 0.50, 0.10, 0.01, 0.30,
                                        0.20, 0.20, 0.30, 0.60, 0.30, 0.40, 0.40 };
static const char *const kMaterialNames[M_COUNT] = { "none", "metal", "stone", "rock", "wood", "carpet",
    "cloth", "glass", "water", "grass", "earth", "mud", "sand", "snow", "leaves", "plants", "body" };

const char *KmrpReverbMaterialName(int material) {
    return material >= 0 && material < M_COUNT ? kMaterialNames[material] : "?";
}

static int has(const char *text, const char *word) { return strstr(text, word) != NULL; }

/* A texture's name, lowercased: its material when the name says it, -1 when it does not. */
static int texture_material(const char *texture) {
    char t[33];
    size_t n = 0;
    for (; texture[n] && n < 32; n++) t[n] = (char)((texture[n] >= 'A' && texture[n] <= 'Z') ? texture[n] + 32 : texture[n]);
    t[n] = 0;
    if (!t[0]) return -1;
    if (has(t, "sky") || has(t, "cloud") || has(t, "planet") || has(t, "nebula") || has(t, "stars") ||
        has(t, "flare") || has(t, "beam") || has(t, "glow"))
        return M_NONE;
    if (has(t, "glass") || has(t, "window")) return M_GLASS;
    { const char *w = strstr(t, "win"); if (w && w[3] != 'd' && w[3] != 'g') return M_GLASS; }
    if (has(t, "water") || has(t, "_sea") || has(t, "acid") || has(t, "wtr")) return M_WATER;
    if (has(t, "carpet") || has(t, "rug")) return M_CARPET;
    if (has(t, "cloth") || has(t, "fabric") || has(t, "tent") || has(t, "tarp") || has(t, "sail") ||
        has(t, "banner") || has(t, "flag") || has(t, "curtain") || has(t, "drape") || has(t, "hide") ||
        (has(t, "bed") && !has(t, "riverbed")) || has(t, "cushion") || has(t, "pillow"))
        return M_FABRIC;   /* "riverbed" is rock (LDA_riverbed01; docs/audio-audit-1.6.1.md, RM-4) */
    if (has(t, "grass") || has(t, "grss")) return M_GRASS;
    if (has(t, "leaf") || has(t, "leaves")) return M_LEAVES;
    if (has(t, "plant") || has(t, "palm") || has(t, "ivy") || has(t, "shrub") || has(t, "tree") ||
        has(t, "vine") || has(t, "fern") || has(t, "bush"))
        return M_FOLIAGE;
    if (has(t, "mud")) return M_MUD;
    if (has(t, "sand")) return M_SAND;
    if (has(t, "snow")) return M_SNOW;
    if (has(t, "dirt") || has(t, "soil") || has(t, "dung")) return M_DIRT;
    if (has(t, "wood") || has(t, "bark") || has(t, "hrdwd") || has(t, "plank") || has(t, "logwal") || has(t, "wicker"))
        return M_WOOD;
    if (has(t, "rock") || has(t, "rok") || has(t, "cliff") || has(t, "cave") || has(t, "riverbed") || has(t, "rubble"))
        return M_ROCK;
    if (has(t, "stone") || has(t, "marble") || has(t, "mrbl") || has(t, "brick") || has(t, "conc") ||
        has(t, "tile") || has(t, "statue") || has(t, "pillr") || has(t, "pillar") || has(t, "jar"))
        return M_STONE;
    if (has(t, "metal") || has(t, "mtl") || has(t, "grate") || has(t, "grating") || has(t, "rust") ||
        has(t, "pipe") || has(t, "steel") || has(t, "engin") || has(t, "hull"))
        return M_METAL;
    return -1;
}

/* placeables.2da's label, lowercased: the thing's material when the label says it, -1 when not. */
static int label_material(const char *label) {
    char t[64];
    size_t n = 0;
    for (; label[n] && n < 63; n++) t[n] = (char)((label[n] >= 'A' && label[n] <= 'Z') ? label[n] + 32 : label[n]);
    t[n] = 0;
    if (!t[0]) return -1;
    if (has(t, "corpse") || has(t, "body") || has(t, "sitting")) return M_BODY;
    if (has(t, "wooden") || has(t, "wicker") || has(t, "wood")) return M_WOOD;
    if (has(t, "bed") || has(t, "_cot") || has(t, "luxurious") || has(t, "cloth") || has(t, "rag") ||
        has(t, "flag") || has(t, "banner") || has(t, "bag_") || has(t, "groundbag") || has(t, "suit"))
        return M_FABRIC;
    if (has(t, "plant") || has(t, "vine")) return M_FOLIAGE;
    if (has(t, "marble") || has(t, "statue") || has(t, "pillar") || has(t, "obelisk") || has(t, "rubble") ||
        has(t, "jar") || has(t, "urn") || has(t, "bowl") || has(t, "clay") || has(t, "sarcophagus"))
        return M_STONE;
    return -1;
}

/* A walkmesh material (surfacemat.2da): its material, -1 for none (door, trigger, not walkable). */
static int floor_material(uint32_t m) {
    switch (m) {
    case 1: return M_DIRT;
    case 3: return M_GRASS;
    case 4: return M_STONE;
    case 5: return M_WOOD;
    case 6: case 11: return M_WATER;
    case 9: return M_CARPET;
    case 10: return M_METAL;
    case 12: case 13: return M_MUD;
    case 14: return M_LEAVES;
    default: return -1;
    }
}
static int walkable(uint32_t m) {
    return m == 1 || m == 3 || m == 4 || m == 5 || m == 6 || m == 9 || m == 10 || m == 11 || m == 12 || m == 13 ||
           m == 14 || m == 18 || m == 30;
}
/* The walls a floor of this material stands in. */
static int wall_for(int floor) {
    switch (floor) {
    case M_DIRT: case M_GRASS: case M_MUD: case M_SAND: case M_SNOW: case M_LEAVES: return M_ROCK;
    case M_STONE: case M_WATER: return M_STONE;
    case M_WOOD: case M_CARPET: return M_WOOD;
    default: return M_METAL;
    }
}

/* ---- reading -------------------------------------------------------------------------------- */

/* RESREF.EXT from Override, else from chitin.key; from chitin.key alone when GAME is NULL (the
 * map, which is the game's own files, whatever the maker's Override holds). */
static Buffer game_resource(const char *game, const Buffer *key, const char *key_path, const char *resref, int type,
                            const char *extension) {
    if (game) {
        char path[4096];
        snprintf(path, sizeof path, "%s/Override/%s.%s", game, resref, extension);
        Buffer b = read_file(path);
        if (b.data) return b;
    }
    return keyed_resource(key, key_path, resref, type);
}

typedef struct { float z, weight; } Weighted;
/* A walkable face of the floor: its centre and its area. */
typedef struct { float x, y, z, area; } FloorPoint;
typedef struct { FloorPoint *p; size_t n, cap; } FloorPoints;
static int add_point(FloorPoints *ps, FloorPoint p) {
    if (ps->n == ps->cap) {
        size_t cap = ps->cap ? ps->cap * 2 : 1024;
        FloorPoint *grown = (FloorPoint *)realloc(ps->p, cap * sizeof *grown);
        if (!grown) return 0;
        ps->p = grown;
        ps->cap = cap;
    }
    ps->p[ps->n++] = p;
    return 1;
}
/* The triangle P cut into N x N equal pieces (N from its area, about 1 m2 each, at most 64), a
 * point at each piece's centre carrying the piece's area. A walkmesh's faces run from a few
 * square centimetres to over 50 m2 (m03aa_02a: two faces of 50 m2, whose two centres missed its
 * ceiling). */
static int floor_points(const float P[3][3], double area, FloorPoints *out) {
    int n = (int)ceil(sqrt(area));
    if (n < 1) n = 1;
    if (n > 64) n = 64;
    const float piece = (float)(area / ((double)n * n));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n - i; j++) {
            /* the piece pointing up at (i, j), and the one pointing down beside it */
            for (int k = 0; k < 2; k++) {
                if (k == 1 && j == n - i - 1) break;
                const float u = k == 0 ? (i + 1.0f / 3) / n : (i + 2.0f / 3) / n;
                const float v = k == 0 ? (j + 1.0f / 3) / n : (j + 2.0f / 3) / n;
                const float w = 1 - u - v;
                FloorPoint fp;
                fp.x = w * P[0][0] + u * P[1][0] + v * P[2][0];
                fp.y = w * P[0][1] + u * P[1][1] + v * P[2][1];
                fp.z = w * P[0][2] + u * P[1][2] + v * P[2][2];
                fp.area = piece;
                if (!add_point(out, fp)) return 0;
            }
        }
    return 1;
}

/* The grid cell of the position AT cells from the grid's start, held to 0 .. N - 1 before it is
 * made whole (a mod's huge or NaN coordinate would make the cast undefined). */
static int cell_index(double at, int n) {
    const double cell = floor(at);
    if (!(cell > 0)) return 0;
    if (cell >= n - 1) return n - 1;
    return (int)cell;
}

/* Whether (X, Y) lies inside the triangle F seen from above (its edges included). */
static int over(const float corner[3][2], float x, float y) {
    double s[3];
    for (int j = 0; j < 3; j++) {
        const float *a = corner[j], *b = corner[(j + 1) % 3];
        s[j] = ((double)b[0] - a[0]) * ((double)y - a[1]) - ((double)b[1] - a[1]) * ((double)x - a[0]);
    }
    const double e = 1e-9;
    return (s[0] >= -e && s[1] >= -e && s[2] >= -e) || (s[0] <= e && s[1] <= e && s[2] <= e);
}
static int by_z(const void *a, const void *b) {
    const float x = ((const Weighted *)a)->z, y = ((const Weighted *)b)->z;
    return (x > y) - (x < y);
}
static float weighted_median(Weighted *w, size_t n) {
    double total = 0, run = 0;
    qsort(w, n, sizeof *w, by_z);
    for (size_t i = 0; i < n; i++) total += w[i].weight;
    for (size_t i = 0; i < n; i++) {
        run += w[i].weight;
        if (run >= total / 2) return w[i].z;
    }
    return n ? w[n - 1].z : 0;
}

static double triangle(const float *a, const float *b, const float *c) {
    const double u[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, v[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
    const double x = u[1] * v[2] - u[2] * v[1], y = u[2] * v[0] - u[0] * v[2], z = u[0] * v[1] - u[1] * v[0];
    return 0.5 * sqrt(x * x + y * y + z * z);
}
static void get3(const uint8_t *p, float *out) { memcpy(out, p, 12); }

/* One drawn face of a model: its centre (placed), the z of its normal, its area, the material
 * its texture's name says (-1 none), and its corners seen from above (placed x, y), for what
 * lies over a point of the floor. */
typedef struct { float x, y, z, nz, area; signed char material; float corner[3][2]; } Face;
typedef struct { Face *f; size_t n, cap; } Faces;
static int add_face(Faces *fs, Face f) {
    if (fs->n == fs->cap) {
        size_t cap = fs->cap ? fs->cap * 2 : 1024;
        Face *grown = (Face *)realloc(fs->f, cap * sizeof *grown);
        if (!grown) return 0;
        fs->f = grown;
        fs->cap = cap;
    }
    fs->f[fs->n++] = f;
    return 1;
}

/* Quaternions, w x y z: A then B (O = A B), and V turned by Q. */
static void quat_mul(const float *a, const float *b, float *o) {
    o[0] = a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3];
    o[1] = a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2];
    o[2] = a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1];
    o[3] = a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0];
}
static void quat_turn(const float *q, const float *v, float *o) {
    const float p[4] = { 0, v[0], v[1], v[2] }, c[4] = { q[0], -q[1], -q[2], -q[3] };
    float t[4], r[4];
    quat_mul(q, p, t);
    quat_mul(t, c, r);
    o[0] = r[1]; o[1] = r[2]; o[2] = r[3];
}

/* Every drawn face of the model, placed at ORIGIN. 0 when the file is not a model this can read. */
static int model_faces(const Buffer *file, const float origin[3], Faces *out) {
    if (!file->data || file->size < 12 + 0x30 || u32(file->data) != 0) return 0;
    const uint8_t *d = file->data + 12;
    const size_t size = file->size - 12;
    typedef struct { uint32_t node; float at[3]; float turn[4]; } Pending;
    Pending stack[512];
    int top = 0, seen = 0;
    stack[top].node = u32(d + 0x28);
    memcpy(stack[top].at, origin, sizeof stack[top].at);
    stack[top].turn[0] = 1; stack[top].turn[1] = stack[top].turn[2] = stack[top].turn[3] = 0;
    top++;
    while (top > 0 && seen++ < 8192) {
        const Pending p = stack[--top];
        if ((uint64_t)p.node + 0x50 > size) continue;
        const unsigned flags = u16(d + p.node);
        float position[3], here[3], own[4], turn[4], moved[3];
        get3(d + p.node + 0x10, position);
        memcpy(own, d + p.node + 0x1C, sizeof own);
        {   /* a quaternion that is not about unit length (or not a number) counts as none */
            const float n = sqrtf(own[0] * own[0] + own[1] * own[1] + own[2] * own[2] + own[3] * own[3]);
            if (!(n > 0.5f && n < 1.5f)) { own[0] = 1; own[1] = own[2] = own[3] = 0; }
            else for (int k = 0; k < 4; k++) own[k] /= n;
        }
        quat_turn(p.turn, position, moved);
        for (int k = 0; k < 3; k++) here[k] = p.at[k] + moved[k];
        quat_mul(p.turn, own, turn);
        if (!isfinite(here[0]) || !isfinite(here[1]) || !isfinite(here[2])) continue;
        const uint32_t kids = u32(d + p.node + 0x2C), count = u32(d + p.node + 0x30);
        for (uint32_t i = 0; i < count && i < 1024 && (uint64_t)kids + 4 * i + 4 <= size && top < 512; i++) {
            stack[top].node = u32(d + kids + 4 * i);
            memcpy(stack[top].at, here, sizeof here);
            memcpy(stack[top].turn, turn, sizeof turn);
            top++;
        }
        if (!(flags & 0x20) || (flags & 0x200)) continue;
        const uint32_t mesh = p.node + 0x50;
        if ((uint64_t)mesh + 0x14C > size || d[mesh + 0x139] == 0) continue;
        const uint32_t faces = u32(d + mesh + 0x08), nfaces = u32(d + mesh + 0x0C), verts = u32(d + mesh + 0x148);
        const unsigned nverts = u16(d + mesh + 0x130);
        if (verts == 0 || verts == 0xFFFFFFFFu || (uint64_t)verts + 12ull * nverts > size ||
            (uint64_t)faces + 32ull * nfaces > size)
            continue;
        char texture[33];
        memcpy(texture, d + mesh + 0x58, 32);
        texture[32] = 0;
        const int material = texture_material(texture);
        for (uint32_t i = 0; i < nfaces; i++) {
            const uint8_t *rec = d + faces + 32 * i;
            const unsigned a = u16(rec + 26), b = u16(rec + 28), c = u16(rec + 30);
            if (a >= nverts || b >= nverts || c >= nverts) continue;
            float raw[3][3], P[3][3], normal[3], turned[3];
            get3(d + verts + 12 * a, raw[0]);
            get3(d + verts + 12 * b, raw[1]);
            get3(d + verts + 12 * c, raw[2]);
            get3(rec, normal);
            for (int j = 0; j < 3; j++) {
                quat_turn(turn, raw[j], P[j]);
                for (int k = 0; k < 3; k++) P[j][k] += here[k];
            }
            quat_turn(turn, normal, turned);
            const double area = triangle(P[0], P[1], P[2]);
            if (!isfinite(area) || area <= 0) continue;
            Face f;
            f.x = (P[0][0] + P[1][0] + P[2][0]) / 3;
            f.y = (P[0][1] + P[1][1] + P[2][1]) / 3;
            f.z = (P[0][2] + P[1][2] + P[2][2]) / 3;
            if (!isfinite(f.x) || !isfinite(f.y) || !isfinite(f.z)) continue;
            f.nz = turned[2];
            f.area = (float)area;
            f.material = (signed char)material;
            for (int j = 0; j < 3; j++) { f.corner[j][0] = P[j][0]; f.corner[j][1] = P[j][1]; }
            if (!add_face(out, f)) return 0;
        }
    }
    return 1;
}

/* ---- a room --------------------------------------------------------------------------------- */

static int measure_room(const char *game, const Buffer *key, const char *key_path, const char *resref,
                        const float position[3], KmrpRoomShape *out) {
    memset(out, 0, sizeof *out);
    Buffer wok = game_resource(game, key, key_path, resref, TYPE_WOK, "wok");
    Buffer mdl = game_resource(game, key, key_path, resref, TYPE_MDL, "mdl");
    int result = 1;
    Weighted *floor_z = NULL, *ceiling_z = NULL;
    FloorPoints points = { NULL, 0, 0 };
    size_t *downs = NULL, *cells = NULL, *starts = NULL, *fill = NULL;
    Faces faces = { NULL, 0, 0 };
    double by_material[M_COUNT] = { 0 }, doorways = 0;
    size_t nfloor = 0;
    if (!wok.data || !mdl.data || wok.size < 136 || memcmp(wok.data, "BWM V1.0", 8) != 0) goto done;
    {
        const uint32_t nv = u32(wok.data + 72), vo = u32(wok.data + 76), nf = u32(wok.data + 80);
        const uint32_t fo = u32(wok.data + 84), mo = u32(wok.data + 88);
        const uint32_t ne = u32(wok.data + 120), eo = u32(wok.data + 124);
        if ((uint64_t)vo + 12ull * nv > wok.size || (uint64_t)fo + 12ull * nf > wok.size || (uint64_t)mo + 4ull * nf > wok.size)
            goto done;
        floor_z = (Weighted *)malloc((nf ? nf : 1) * sizeof *floor_z);
        if (!floor_z) goto done;
        nfloor = 0;
        double area = 0;
        float lo[2] = { 1e30f, 1e30f }, hi[2] = { -1e30f, -1e30f };
        for (uint32_t i = 0; i < nf; i++) {
            const uint32_t material = u32(wok.data + mo + 4 * i);
            if (!walkable(material)) continue;
            float P[3][3];
            int bad = 0;
            for (int j = 0; j < 3; j++) {
                const uint32_t index = u32(wok.data + fo + 12 * i + 4 * j);
                if (index >= nv) { bad = 1; break; }
                get3(wok.data + vo + 12 * index, P[j]);
            }
            if (bad) continue;
            const double a = triangle(P[0], P[1], P[2]);
            if (!isfinite(a) || a <= 0) continue;
            area += a;
            const int m = floor_material(material);
            if (m > 0) by_material[m] += a;
            floor_z[nfloor].z = (P[0][2] + P[1][2] + P[2][2]) / 3;
            floor_z[nfloor].weight = (float)a;
            if (!floor_points(P, a, &points)) goto done;
            nfloor++;
            for (int j = 0; j < 3; j++)
                for (int k = 0; k < 2; k++) {
                    if (P[j][k] < lo[k]) lo[k] = P[j][k];
                    if (P[j][k] > hi[k]) hi[k] = P[j][k];
                }
        }
        if (area < 1) goto done;
        out->floor_area = (float)area;
        out->floor_z = weighted_median(floor_z, nfloor);
        out->box[0] = lo[0] - 1.5f; out->box[1] = hi[0] + 1.5f;
        out->box[2] = lo[1] - 1.5f; out->box[3] = hi[1] + 1.5f;
        int floor = M_METAL;
        double most = 0;
        for (int m = 1; m < M_COUNT; m++)
            if (by_material[m] > most) { most = by_material[m]; floor = m; }
        out->floor = (unsigned char)floor;
        out->wall = (unsigned char)wall_for(floor);
        /* The openings into the layout's other rooms: their length here, their height below. */
        if ((uint64_t)eo + 8ull * ne <= wok.size)
            for (uint32_t k = 0; k < ne; k++) {
                const uint32_t edge = u32(wok.data + eo + 8 * k);
                if ((int32_t)u32(wok.data + eo + 8 * k + 4) == -1) continue;
                const uint32_t face = edge / 3, side = edge % 3;
                if (face >= nf) continue;
                const uint32_t ia = u32(wok.data + fo + 12 * face + 4 * side);
                const uint32_t ib = u32(wok.data + fo + 12 * face + 4 * ((side + 1) % 3));
                if (ia >= nv || ib >= nv) continue;
                float A[3], B[3];
                get3(wok.data + vo + 12 * ia, A);
                get3(wok.data + vo + 12 * ib, B);
                const double length = hypot(B[0] - A[0], B[1] - A[1]);
                if (isfinite(length)) doorways += length;
            }
    }
    {
        if (!model_faces(&mdl, position, &faces)) goto done;
        /* The faces that face down, over the room's box, once. */
        size_t ndown = 0;
        downs = (size_t *)malloc((faces.n ? faces.n : 1) * sizeof *downs);
        if (!downs) goto done;
        for (size_t i = 0; i < faces.n; i++) {
            const Face *f = &faces.f[i];
            if (f->material == M_NONE || !(f->nz < -0.5f)) continue;
            /* Any part over the box: a large ceiling face can have its centre outside it. */
            float lo[2] = { f->corner[0][0], f->corner[0][1] }, hi[2] = { lo[0], lo[1] };
            for (int j = 1; j < 3; j++)
                for (int k = 0; k < 2; k++) {
                    if (f->corner[j][k] < lo[k]) lo[k] = f->corner[j][k];
                    if (f->corner[j][k] > hi[k]) hi[k] = f->corner[j][k];
                }
            if (hi[0] < out->box[0] || lo[0] > out->box[1] || hi[1] < out->box[2] || lo[1] > out->box[3]) continue;
            downs[ndown++] = i;
        }
        /* The faces down put in a grid of 2 m cells over the box, each in every cell its corners'
         * span touches, so a point looks in its own cell only. */
        const float cell = 2.0f;
        /* Sized in double and checked before any cast to int: a mod's walkmesh may be huge. */
        const double spanx = ((double)out->box[1] - out->box[0]) / cell, spany = ((double)out->box[3] - out->box[2]) / cell;
        if (!(spanx >= 0 && spany >= 0) || (spanx + 1) * (spany + 1) > 4e6) goto done;
        const int cols = (int)spanx + 1, rows = (int)spany + 1;
        starts = (size_t *)calloc((size_t)cols * rows + 1, sizeof *starts);
        if (!starts) goto done;
        size_t nlinks = 0;
        for (int pass = 0; pass < 2; pass++) {
            if (pass == 1) {
                for (size_t c = 1; c <= (size_t)cols * rows; c++) starts[c] += starts[c - 1];
                nlinks = starts[(size_t)cols * rows];
                /* Faces times the cells each spans: at most 16 million links (128 MB on 64
                 * bits), so the size below cannot overflow on 32 bits either. */
                if (nlinks > 16000000u) goto done;
                cells = (size_t *)malloc((nlinks ? nlinks : 1) * sizeof *cells);
                fill = (size_t *)malloc(((size_t)cols * rows + 1) * sizeof *fill);
                if (!cells || !fill) goto done;
                memcpy(fill, starts, ((size_t)cols * rows + 1) * sizeof *fill);
            }
            for (size_t k = 0; k < ndown; k++) {
                const Face *f = &faces.f[downs[k]];
                float lo[2] = { f->corner[0][0], f->corner[0][1] }, hi[2] = { lo[0], lo[1] };
                for (int j = 1; j < 3; j++)
                    for (int q = 0; q < 2; q++) {
                        if (f->corner[j][q] < lo[q]) lo[q] = f->corner[j][q];
                        if (f->corner[j][q] > hi[q]) hi[q] = f->corner[j][q];
                    }
                /* Cells clamped to the grid while still floating point, then made whole. */
                const int c0 = cell_index(((double)lo[0] - out->box[0]) / cell, cols);
                const int c1 = cell_index(((double)hi[0] - out->box[0]) / cell, cols);
                const int r0 = cell_index(((double)lo[1] - out->box[2]) / cell, rows);
                const int r1 = cell_index(((double)hi[1] - out->box[2]) / cell, rows);
                for (int r = r0; r <= r1; r++)
                    for (int c = c0; c <= c1; c++) {
                        const size_t at = (size_t)r * cols + c;
                        if (pass == 0) starts[at + 1]++;
                        else cells[fill[at]++] = downs[k];
                    }
            }
        }
        /* Each point of the floor's ceiling: the lowest face down over it, 1.5 m up or more. */
        size_t nceiling = 0;
        double covered = 0, under = 0;   /* m2 of floor with a ceiling, m3 under it */
        ceiling_z = (Weighted *)malloc((points.n ? points.n : 1) * sizeof *ceiling_z);
        if (!ceiling_z) goto done;
        for (size_t p = 0; p < points.n; p++) {
            const FloorPoint *fp = &points.p[p];
            float lowest = 1e30f;
            const double fx = floor(((double)fp->x - out->box[0]) / cell), fy = floor(((double)fp->y - out->box[2]) / cell);
            if (!(fx >= 0 && fx < cols && fy >= 0 && fy < rows)) continue;
            const int c = (int)fx, r = (int)fy;
            const size_t at = (size_t)r * cols + c;
            for (size_t l = starts[at]; l < starts[at + 1]; l++) {
                const Face *f = &faces.f[cells[l]];
                if (!(f->z > fp->z + 1.5f) || f->z >= lowest) continue;
                if (over(f->corner, fp->x, fp->y)) lowest = f->z;
            }
            if (lowest < 1e30f) {
                ceiling_z[nceiling].z = lowest - fp->z;
                ceiling_z[nceiling].weight = fp->area;
                nceiling++;
                covered += fp->area;
                under += (double)fp->area * (lowest - fp->z);
            }
        }
        result = 0;
        out->cover = (float)(covered / out->floor_area);
        if (!nceiling || out->cover < 0.25f) goto done;   /* open: measured, and left to the game */
        const float height = weighted_median(ceiling_z, nceiling);
        out->ceiling = out->floor_z + height;
        double surface = 0, absorption = 0;
        for (size_t i = 0; i < faces.n; i++) {
            const Face *f = &faces.f[i];
            if (f->material == M_NONE) continue;
            if (f->x < out->box[0] || f->x > out->box[1] || f->y < out->box[2] || f->y > out->box[3]) continue;
            if (f->z < out->floor_z - 1.0f || f->z > out->ceiling + 1.0f) continue;
            const int m = f->material > 0 ? f->material : (f->nz > 0.7f ? out->floor : out->wall);
            surface += f->area;
            absorption += f->area * kAlpha[m];
        }
        const double box = 2 * out->floor_area + 4 * sqrt(out->floor_area) * height;
        if (surface < box) {   /* what the model does not draw is taken to be wall */
            absorption += (box - surface) * kAlpha[out->wall];
            surface = box;
        }
        out->height = height;
        /* Each point's own height: a hall with a shaft over part of it is not as tall all over as
         * its median (the Star Forge's m45aa_01a: under 10 m over 44% of its floor, 40 m and more
         * over the rest). Floor with no ceiling over it counts the median. */
        out->volume = (float)(under + (out->floor_area - covered) * height);
        out->surface = (float)surface;
        out->absorption = (float)absorption;
        out->openings = (float)(doorways * (height < 3.0f ? height : 3.0f));
        out->closed = 1;
    }
done:
    free(floor_z);
    free(ceiling_z);
    free(points.p);
    free(downs);
    free(cells);
    free(starts);
    free(fill);
    free(faces.f);
    free(wok.data);
    free(mdl.data);
    return result;
}

/* ---- doorways ------------------------------------------------------------------------------- */

static int same_point(const float *p, const float *q) { return fabsf(p[0] - q[0]) < 0.01f && fabsf(p[1] - q[1]) < 0.01f; }

/* D's direction against E's: 1 when they run the same way (within about a degree). */
static int same_way(const KmrpDoorway *d, const KmrpDoorway *e) {
    const double ux = d->b[0] - d->a[0], uy = d->b[1] - d->a[1], vx = e->b[0] - e->a[0], vy = e->b[1] - e->a[1];
    const double lu = hypot(ux, uy), lv = hypot(vx, vy);
    if (lu <= 0 || lv <= 0) return 0;
    return (ux * vx + uy * vy) / (lu * lv) > 0.9998;
}

/* The walkmesh's perimeter edges into the layout's other rooms (their transition is not -1), as
 * doorways: an edge that starts where another into the same room ends, running the same way,
 * is joined to it (a walkmesh cuts a doorway into a few edges; the Enclave's 6.5 m ones into
 * two to four). How many, up to ROOM; -1 when the walkmesh cannot be read. */
static int wok_doorways(const Buffer *wok, KmrpDoorway *out, int room) {
    if (!wok->data || wok->size < 136 || memcmp(wok->data, "BWM V1.0", 8) != 0) return -1;
    const uint32_t nv = u32(wok->data + 72), vo = u32(wok->data + 76), nf = u32(wok->data + 80);
    const uint32_t fo = u32(wok->data + 84), ne = u32(wok->data + 120), eo = u32(wok->data + 124);
    if ((uint64_t)vo + 12ull * nv > wok->size || (uint64_t)fo + 12ull * nf > wok->size ||
        (uint64_t)eo + 8ull * ne > wok->size)
        return -1;
    int n = 0;
    for (uint32_t k = 0; k < ne && n < room; k++) {
        const int32_t to = (int32_t)u32(wok->data + eo + 8 * k + 4);
        if (to < 0) continue;
        const uint32_t edge = u32(wok->data + eo + 8 * k), face = edge / 3, side = edge % 3;
        if (face >= nf) continue;
        const uint32_t ia = u32(wok->data + fo + 12 * face + 4 * side);
        const uint32_t ib = u32(wok->data + fo + 12 * face + 4 * ((side + 1) % 3));
        if (ia >= nv || ib >= nv) continue;
        float A[3], B[3];
        get3(wok->data + vo + 12 * ia, A);
        get3(wok->data + vo + 12 * ib, B);
        if (!isfinite(A[0]) || !isfinite(A[1]) || !isfinite(B[0]) || !isfinite(B[1])) continue;
        KmrpDoorway d = { { A[0], A[1] }, { B[0], B[1] }, to };
        out[n++] = d;
    }
    for (int joined = 1; joined;) {
        joined = 0;
        for (int i = 0; i < n && !joined; i++)
            for (int j = 0; j < n && !joined; j++) {
                if (i == j || out[i].to != out[j].to || !same_point(out[i].b, out[j].a) || !same_way(&out[i], &out[j]))
                    continue;
                out[i].b[0] = out[j].b[0];
                out[i].b[1] = out[j].b[1];
                out[j] = out[--n];
                joined = 1;
            }
    }
    return n;
}

int KmrpMeasureDoorways(const char *game, const char *key_path, const char *resref, KmrpDoorway *out, int room) {
    Buffer key = read_file(key_path);
    Buffer wok = game_resource(game, &key, key_path, resref, TYPE_WOK, "wok");
    const int n = wok_doorways(&wok, out, room);
    free(wok.data);
    free(key.data);
    return n;
}

int KmrpMeasureRoom(const char *game, const char *key_path, const char *resref, const float position[3],
                    KmrpRoomShape *out) {
    Buffer key = read_file(key_path);
    const int result = measure_room(game, &key, key_path, resref, position, out);
    free(key.data);
    return result;
}

/* ---- a placeable ---------------------------------------------------------------------------- */

static double placeable_absorption(const char *game, const Buffer *key, const char *key_path, const char *model,
                                   const char *label, int *material) {
    Buffer mdl = game_resource(game, key, key_path, model, TYPE_MDL, "mdl");
    const float origin[3] = { 0, 0, 0 };
    Faces faces = { NULL, 0, 0 };
    double total = -1;
    const int named = label ? label_material(label) : -1;
    *material = named > 0 ? named : M_METAL;
    if (model_faces(&mdl, origin, &faces)) {
        double by[M_COUNT] = { 0 };
        total = 0;
        for (size_t i = 0; i < faces.n; i++) {
            const Face *f = &faces.f[i];
            if (f->material == M_NONE) continue;
            const int m = named > 0 ? named : (f->material > 0 ? f->material : M_METAL);
            total += f->area * kAlpha[m];
            by[m] += f->area;
        }
        double most = 0;
        for (int m = 1; m < M_COUNT; m++)
            if (by[m] > most) { most = by[m]; *material = m; }
    }
    free(faces.f);
    free(mdl.data);
    return total;
}

double KmrpPlaceableAbsorption(const char *game, const char *key_path, const char *model, const char *label,
                               int *material) {
    Buffer key = read_file(key_path);
    int m = 0;
    const double total = placeable_absorption(game, &key, key_path, model, label, &m);
    free(key.data);
    if (material) *material = m;
    return total;
}

int KmrpPlaceableRows(const char *game, const char *key_path, KmrpPlaceableRow *rows, int room) {
    Buffer key = read_file(key_path);
    Buffer table = game_resource(game, &key, key_path, "placeables", TYPE_2DA, "2da");
    free(key.data);
    Kmrp2da t;
    memset(&t, 0, sizeof t);
    int count = -1;
    if (table.data && kmrp_2da_parse(table.data, table.size, &t)) {
        const int model = kmrp_2da_column(&t, "modelname"), label = kmrp_2da_column(&t, "label");
        if (model >= 0) {
            count = t.rows < room ? t.rows : room;
            for (int r = 0; r < count; r++) {
                const char *m = kmrp_2da_cell(&t, r, model);
                const char *l = label >= 0 ? kmrp_2da_cell(&t, r, label) : NULL;
                snprintf(rows[r].model, sizeof rows[r].model, "%s", m && strcmp(m, "****") ? m : "");
                snprintf(rows[r].label, sizeof rows[r].label, "%s", l && strcmp(l, "****") ? l : "");
            }
        }
        kmrp_2da_free(&t);
    }
    free(table.data);
    return count;
}

/* ---- the map -------------------------------------------------------------------------------- */

#ifndef KMRP_REVERB_MAP_BUILDING
#include "kmrp-reverb-map.h"
#else
typedef struct { const char *room; float at[3]; KmrpRoomShape shape; int door, doors; } KmrpReverbMapRoomRow;
typedef struct { const char *model; float absorption; unsigned char material; } KmrpReverbMapModelRow;
static const KmrpReverbMapRoomRow kReverbMapRooms[1] = { { "", { 0, 0, 0 }, { 0 }, 0, 0 } };
static const KmrpReverbMapModelRow kReverbMapModels[1] = { { "", 0, 0 } };
static const KmrpDoorway kReverbMapDoorways[1] = { { { 0, 0 }, { 0, 0 }, -1 } };
#define KMRP_REVERB_MAP_ROOMS 0
#define KMRP_REVERB_MAP_MODELS 0
#endif

static const KmrpReverbMapRoomRow *map_room(const char *resref, const float position[3]) {
    for (int i = 0; i < KMRP_REVERB_MAP_ROOMS; i++) {
        const KmrpReverbMapRoomRow *r = &kReverbMapRooms[i];
        if (fabsf(r->at[0] - position[0]) > 0.01f || fabsf(r->at[1] - position[1]) > 0.01f ||
            fabsf(r->at[2] - position[2]) > 0.01f || strcasecmp(r->room, resref) != 0)
            continue;
        return r;
    }
    return NULL;
}

int KmrpReverbMapRoom(const char *resref, const float position[3], KmrpRoomShape *out) {
    const KmrpReverbMapRoomRow *r = map_room(resref, position);
    if (!r) return 1;
    *out = r->shape;
    return 0;
}

int KmrpReverbMapDoorways(const char *resref, const float position[3], const KmrpDoorway **out) {
    const KmrpReverbMapRoomRow *r = map_room(resref, position);
    if (!r) return -1;
    *out = &kReverbMapDoorways[r->door];
    return r->doors;
}

double KmrpReverbMapModel(const char *model, int *material) {
    for (int i = 0; i < KMRP_REVERB_MAP_MODELS; i++)
        if (strcasecmp(kReverbMapModels[i].model, model) == 0) {
            if (material) *material = kReverbMapModels[i].material;
            return kReverbMapModels[i].absorption;
        }
    return -1;
}

/* The map's maker (tools/build_reverb_map.py) calls this once: every room of every layout in
 * chitin.key, then every model of placeables.2da, chitin.key's files alone, each as one line
 * to OUT. Rooms: "R name x y z" and the shape's fields, then a line for each of its doorways,
 * "D ax ay bx by to"; models: "M model material absorption".
 * Every room is written, so the game never measures one of its own (the maintainer, 2026-12-07:
 * "account for every single room in the prebuilt table"): a room whose files give nothing to
 * measure (no walkmesh, an empty one, or none of it walkable; and a layout's "****" places:
 * 314 of the 1,283 rooms in 2026-12) with a zeroed shape, its floor area 0, which keeps the
 * game's reverb, and its doorways all the same.
 * So is every model: one that cannot be read absorbs nothing, as it would in the game. */
int KmrpReverbMapWrite(const char *key_path, FILE *out) {
    Buffer key = read_file(key_path);
    if (!key.data || key.size < 24 || memcmp(key.data, "KEY V1  ", 8) != 0) { free(key.data); return 1; }
    const uint32_t key_count = u32(key.data + 12), key_table = u32(key.data + 20);
    int rooms = 0;
    for (uint32_t i = 0; i < key_count; i++) {
        const uint64_t at = (uint64_t)key_table + (uint64_t)i * 22;
        if (at + 22 > key.size) break;
        if (u16(key.data + at + 16) != 3000) continue;   /* LYT */
        char name[17] = { 0 };
        memcpy(name, key.data + at, 16);
        Buffer lyt = keyed_resource(&key, key_path, name, 3000);
        if (!lyt.data) continue;
        char *text = (char *)malloc(lyt.size + 1);
        if (!text) { free(lyt.data); continue; }
        memcpy(text, lyt.data, lyt.size);
        text[lyt.size] = 0;
        free(lyt.data);
        char *line = text, *next;
        int left = 0;
        for (; line && *line; line = next) {
            next = strchr(line, '\n');
            if (next) *next++ = 0;
            char word[64];
            float x, y, z;
            int n = 0;
            if (sscanf(line, " roomcount %d", &n) == 1) { left = n; continue; }
            if (left <= 0) continue;
            if (sscanf(line, " %63s %f %f %f", word, &x, &y, &z) != 4) continue;
            left--;
            const float position[3] = { x, y, z };
            KmrpRoomShape s;
            if (measure_room(NULL, &key, key_path, word, position, &s) != 0) memset(&s, 0, sizeof s);
            fprintf(out, "R %s %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %d %d %d\n",
                    word, x, y, z, s.floor_area, s.floor_z, s.box[0], s.box[1], s.box[2], s.box[3], s.cover, s.ceiling,
                    s.height, s.volume, s.surface, s.absorption, s.openings, s.closed, s.floor, s.wall);
            rooms++;
            KmrpDoorway doors[256];
            Buffer wok = keyed_resource(&key, key_path, word, TYPE_WOK);
            const int nd = wok_doorways(&wok, doors, 256);
            free(wok.data);
            for (int d = 0; d < nd; d++)
                fprintf(out, "D %.9g %.9g %.9g %.9g %d\n", doors[d].a[0], doors[d].a[1], doors[d].b[0], doors[d].b[1],
                        doors[d].to);
        }
        free(text);
    }
    KmrpPlaceableRow *rows = (KmrpPlaceableRow *)calloc(4096, sizeof *rows);
    const int count = rows ? KmrpPlaceableRows(NULL, key_path, rows, 4096) : -1;
    for (int r = 0; r < count; r++) {
        if (!rows[r].model[0]) continue;
        int material = 0;
        const double a = placeable_absorption(NULL, &key, key_path, rows[r].model, rows[r].label, &material);
        fprintf(out, "M %s %d %.9g\n", rows[r].model, material, a >= 0 ? a : 0.0);
    }
    free(rows);
    free(key.data);
    return rooms > 0 ? 0 : 1;
}
