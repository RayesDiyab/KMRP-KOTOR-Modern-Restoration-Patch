// KMRP Reverb's blend at doorways (macos/tools/kmrp-doorway-blend.h), on the Dantooine Enclave's
// own doorways as the map has them: the side room m13aa_02g opens to room 2 (m13aa_02f) and room
// 19 (m13aa_04a); room 19's side of the doorway into 02g is the same line. Test-DoorwayBlend.py
// builds and runs this; no game.
#include "../../macos/tools/kmrp-doorway-blend.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

static int failures = 0;
static void Check(bool ok, const char* what)
{
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

// The weight of room ROOM at (X, Y) in a room with these doorways (0 when it is not pulled).
static float WeightOf(const KmrpDoorway* d, int n, int self, float x, float y, int room)
{
    KmrpDoorwayPull pulls[4];
    const int count = kmrp_doorway_pulls(d, n, self, x, y, KMRP_DOORWAY_REACH, pulls, 4);
    for (int k = 0; k < count; ++k)
        if (pulls[k].room == room) return pulls[k].weight;
    return 0;
}

int main()
{
    // m13aa_02g (index 13 here; 3 in the layout, as the corner case below has it): its doorway into 02f (2) runs along x = 87.8, its doorway into 04a
    // (19) along y = 56.8, both about 6.5 m wide.
    const KmrpDoorway side[] = {
        { { 87.8202972f, 63.7696037f }, { 87.7858963f, 57.2300034f }, 2 },
        { { 88.2537003f, 56.7946014f }, { 94.8177032f, 56.8127022f }, 19 },
    };
    // m13aa_04a's (19) side of the same doorway into 02g (13), drawn the other way round, as
    // its walkmesh's edges run.
    const KmrpDoorway hall[] = {
        { { 94.8177032f, 56.8127022f }, { 88.2537003f, 56.7946014f }, 13 },
    };

    // At the doorway: half and half, from either side. x = 93.0, 5.2 m from the side room's other
    // doorway (into 02f), so only this doorway is near; the corner case below has both.
    Check(std::fabs(WeightOf(side, 2, 13, 93.0f, 56.8f, 19) - 0.5f) < 0.01f, "half at the doorway, from the side room");
    Check(std::fabs(WeightOf(hall, 1, 19, 93.0f, 56.8f, 13) - 0.5f) < 0.01f, "half at the doorway, from the hall");

    // Walking straight through it, 4 m each side: the side room's share, measured from whichever
    // room the player is in, never jumps (the game moves the player into the hall at y = 56.8).
    float previous = -1;
    float most = 0;
    for (int i = 0; i <= 160; ++i) {
        const float y = 61.0f - 0.05f * i;   // from 4.2 m inside the side room to 3.8 m inside the hall
        float sideShare;
        if (y >= 56.8f) sideShare = 1.0f - WeightOf(side, 2, 13, 93.0f, y, 19);
        else sideShare = WeightOf(hall, 1, 19, 93.0f, y, 13);
        if (previous >= 0) {
            const float step = std::fabs(sideShare - previous);
            if (step > most) most = step;
        }
        previous = sideShare;
    }
    Check(most < 0.01f, "continuous through the doorway (no step over 1% for 5 cm)");

    // Nothing past 4 m in (the doorway runs at y = 56.79 to 56.81); something just inside 4 m.
    Check(WeightOf(side, 2, 13, 93.0f, 56.8f + 4.1f, 19) == 0.0f, "nothing past 4 m in");
    Check(WeightOf(side, 2, 13, 93.0f, 56.8f + 3.9f, 19) > 0.0f, "a little 3.9 m in");
    Check(std::fabs(WeightOf(side, 2, 13, 93.0f, 56.8f + 2.0f, 19) - 0.25f) < 0.01f, "a quarter 2 m in");

    // Beside the end of a doorway, the distance is to its end, not to its line.
    Check(WeightOf(side, 2, 13, 100.0f, 56.8f, 19) == 0.0f, "nothing 5 m past the doorway's end along its line");

    // The corner between both doorways: both rooms pulled, the side room itself keeps what is left.
    KmrpDoorwayPull pulls[4];
    const int n = kmrp_doorway_pulls(side, 2, 13, 88.0f, 57.0f, KMRP_DOORWAY_REACH, pulls, 4);
    float total = 0;
    for (int k = 0; k < n; ++k) total += pulls[k].weight;
    Check(n == 2, "two rooms pulled in the corner");
    Check(total <= 1.0f + 1e-6f, "never more than the whole");

    // Many doorways into many rooms at one spot: at most four rooms, the room itself keeps a share
    // as large as the heaviest pull's (1 less the heaviest, before the division), and all of them
    // come to the whole.
    KmrpDoorway crowd[6];
    for (int k = 0; k < 6; ++k) crowd[k] = KmrpDoorway{ { -1.0f, 0.1f * k }, { 1.0f, 0.1f * k }, k + 1 };
    const int m = kmrp_doorway_pulls(crowd, 6, 0, 0.0f, 0.0f, KMRP_DOORWAY_REACH, pulls, 4);
    total = 0;
    float heaviest = 0;
    for (int k = 0; k < m; ++k) {
        total += pulls[k].weight;
        heaviest = std::max(heaviest, pulls[k].weight);
    }
    Check(m == 4, "at most as many rooms as there is room for");
    Check(total < 1.0f && std::fabs((1.0f - total) - heaviest) < 1e-3f, "a crowd of doorways: the room keeps the heaviest pull's share");

    // Two runs of one doorway into the same room count once, the nearer.
    const KmrpDoorway split[] = { { { 0, 0 }, { 3, 0 }, 5 }, { { 3, 0 }, { 6, 0 }, 5 } };
    Check(kmrp_doorway_pulls(split, 2, 1, 3.0f, 1.0f, KMRP_DOORWAY_REACH, pulls, 4) == 1, "one room for a doorway in two runs");
    Check(std::fabs(pulls[0].weight - 0.375f) < 0.001f, "its weight from the nearer run");

    // A doorway into the room itself, or to no room, is not a pull.
    const KmrpDoorway own[] = { { { 0, 0 }, { 3, 0 }, 7 }, { { 0, 0 }, { 3, 0 }, -1 } };
    Check(kmrp_doorway_pulls(own, 2, 7, 1.0f, 0.0f, KMRP_DOORWAY_REACH, pulls, 4) == 0, "no pull from the room itself");

    // Corners (docs/audio-audit-1.6.1.md, RV-1): the Enclave's 02g (layout index 3) opens to 02f
    // (2) along x = 87.8 and to 04a (19) along y = 56.8; 04a has no doorway into 02f. Walking
    // from 02g into 04a near the corner, the game moves the player into 04a at y = 56.8: every
    // room's share, as the module works it out (the room's doorways, then one step on through
    // each room pulled), must not jump.
    {
        struct AreaRoom { const KmrpDoorway* d; int n; };
        const KmrpDoorway g02[] = {
            { { 87.82f, 63.77f }, { 87.79f, 57.23f }, 2 },
            { { 88.25f, 56.79f }, { 94.82f, 56.81f }, 19 },
        };
        const KmrpDoorway f02[] = { { { 87.79f, 57.23f }, { 87.82f, 63.77f }, 3 } };
        const KmrpDoorway a04[] = {
            { { 94.82f, 56.81f }, { 88.25f, 56.79f }, 3 },
            { { 81.38f, 49.63f }, { 81.38f, 43.1f }, 14 },
        };
        AreaRoom area[20] = {};
        area[2] = { f02, 1 };
        area[3] = { g02, 2 };
        area[19] = { a04, 2 };
        // Each room's share at (X, Y) in SELF: SHARE[room], own included.
        const auto shares = [&](int self, float x, float y, float* share) {
            for (int r = 0; r < 20; ++r) share[r] = 0;
            KmrpDoorwayPull p[4];
            int c = kmrp_doorway_add(area[self].d, area[self].n, self, x, y, KMRP_DOORWAY_REACH, p, 0, 4);
            int across[4];
            const int direct = c;
            for (int k = 0; k < direct; ++k) across[k] = p[k].room;
            for (int k = 0; k < direct; ++k)
                if (across[k] >= 0 && across[k] < 20)
                    c = kmrp_doorway_add(area[across[k]].d, area[across[k]].n, self, x, y, KMRP_DOORWAY_REACH, p, c, 4);
            kmrp_doorway_normalise(p, c);
            float left = 1;
            for (int k = 0; k < c; ++k) {
                if (p[k].room >= 0 && p[k].room < 20) share[p[k].room] += p[k].weight;
                left -= p[k].weight;
            }
            share[self] += left;
        };
        float worst = 0;
        for (int column = 0; column <= 300; ++column) {
            // Along the doorway into 04a (x from 88.25), where the game can move the player:
            // from 0.05 m to 3.05 m inside its end, which is 0.45 m from 02f's doorway.
            const float x = 88.3f + 0.01f * column;
            float before[20], after[20];
            shares(3, x, 56.81f, before);   // the last step in 02g
            shares(19, x, 56.79f, after);   // the first in 04a
            for (int r = 0; r < 20; ++r) worst = std::max(worst, std::fabs(before[r] - after[r]));
        }
        Check(worst < 0.02f, "a third room at a corner: no room's share jumps as the room changes");
        float at[20];
        shares(19, 88.5f, 56.79f, at);
        float from02g[20];
        shares(3, 88.5f, 56.81f, from02g);
        Check(at[2] > 0.25f && std::fabs(at[2] - from02g[2]) < 0.01f,
              "02f heard from 04a beside the corner, through 02g's doorway, as from 02g");
        Check(std::fabs(at[3] - at[19]) < 0.01f, "02g and 04a weigh the same where the player crosses");
    }

    // More rooms near than there is room for: the heaviest are kept, not the first found.
    {
        KmrpDoorway many[5];
        for (int k = 0; k < 5; ++k) many[k] = KmrpDoorway{ { -1.0f, 3.5f - 0.8f * k }, { 1.0f, 3.5f - 0.8f * k }, k + 1 };
        KmrpDoorwayPull p[4];
        const int c = kmrp_doorway_pulls(many, 5, 0, 0.0f, 0.0f, KMRP_DOORWAY_REACH, p, 4);
        bool nearest = false, farthest = false;
        for (int k = 0; k < c; ++k) {
            nearest = nearest || p[k].room == 5;    // 0.3 m away
            farthest = farthest || p[k].room == 1;  // 3.5 m away
        }
        Check(c == 4 && nearest && !farthest, "with five rooms near, the nearest four are kept");
    }

    // Broken input: a NaN place, a doorway of no length.
    {
        KmrpDoorwayPull p[4];
        const KmrpDoorway dot[] = { { { 1, 1 }, { 1, 1 }, 3 } };
        Check(kmrp_doorway_pulls(dot, 1, 0, 1.0f, 3.0f, KMRP_DOORWAY_REACH, p, 4) == 1 && std::fabs(p[0].weight - 0.25f) < 1e-4f,
              "a doorway of no length: its point");
        Check(kmrp_doorway_pulls(dot, 1, 0, NAN, 1.0f, KMRP_DOORWAY_REACH, p, 4) == 0, "no pull at a NaN place");
    }

    if (failures) return 1;
    std::printf("PASS doorway blend: half at a doorway from either side, continuous at doorways and corners, nothing past 4 m, at most the whole, the heaviest kept\n");
    return 0;
}
