/* KMRP Reverb's blend at doorways (docs/eax-openal-soft.md, section 9.4): how much of each room
 * across a nearby doorway is heard in the ambience and the reverb, from where the player stands.
 *
 * The maintainer, 2026-12-07, after the ambience fell away on entering a room ("the ambiance
 * almost wind or hum like disappears suddenly when changing a room"): a blend over 4 m, the
 * reverb blended the same way, both part of KMRP Reverb. Gears of War 4 did the same with its
 * "outdoorness", which "changes smoothly as player approaches transition" (Raghuvanshi et al.,
 * "Project Triton", The Coalition, 2017).
 *
 * A doorway d metres away weighs 0.5 (1 - d / reach) for the room across it: half at the
 * doorway, where the two rooms meet, nothing from REACH in. From the other room the same
 * doorway weighs the same, so the blend does not jump when the game moves the player into the
 * next room. A room with several doorways near counts the nearest; the rooms across together
 * weigh at most 1, and the room the player is in weighs what is left.
 *
 * Plain C, for the module (src/controller-native/K1RoomReverb.cpp), the Mac's and
 * testing/regression/doorway_blend_harness.cpp. */
#ifndef KMRP_DOORWAY_BLEND_H
#define KMRP_DOORWAY_BLEND_H

#include <math.h>

#ifndef KMRP_DOORWAY_DEFINED
/* As kmrp-embedded.h declares it: a straight run of walkmesh edges into the room TO. */
typedef struct { float a[2], b[2]; int to; } KmrpDoorway;
#define KMRP_DOORWAY_DEFINED
#endif

#define KMRP_DOORWAY_REACH 4.0f /* m: the maintainer's choice */

typedef struct { int room; float weight; } KmrpDoorwayPull;

/* The distance from (X, Y) to the doorway D, in metres. */
static inline float kmrp_doorway_distance(const KmrpDoorway *d, float x, float y) {
    const float ux = d->b[0] - d->a[0], uy = d->b[1] - d->a[1];
    const float length2 = ux * ux + uy * uy;
    float t = length2 > 0 ? ((x - d->a[0]) * ux + (y - d->a[1]) * uy) / length2 : 0.0f;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    const float dx = d->a[0] + t * ux - x, dy = d->a[1] + t * uy - y;
    return sqrtf(dx * dx + dy * dy);
}

/* The rooms across the N doorways D within REACH of (X, Y), each with its weight, into OUT (up to
 * ROOM of them); SELF, the room the player is in, and a doorway into it are left out. How many. */
static inline int kmrp_doorway_pulls(const KmrpDoorway *d, int n, int self, float x, float y, float reach,
                                     KmrpDoorwayPull *out, int room) {
    int count = 0;
    float total = 0;
    if (!(reach > 0)) return 0;
    for (int i = 0; i < n; i++) {
        if (d[i].to < 0 || d[i].to == self) continue;
        const float distance = kmrp_doorway_distance(&d[i], x, y);
        if (!(distance < reach)) continue;
        const float weight = 0.5f * (1.0f - distance / reach);
        int k = 0;
        while (k < count && out[k].room != d[i].to) k++;
        if (k < count) {
            if (weight > out[k].weight) out[k].weight = weight;
        } else if (count < room) {
            out[count].room = d[i].to;
            out[count].weight = weight;
            count++;
        }
    }
    for (int k = 0; k < count; k++) total += out[k].weight;
    if (total > 1)
        for (int k = 0; k < count; k++) out[k].weight /= total;
    return count;
}

#endif
