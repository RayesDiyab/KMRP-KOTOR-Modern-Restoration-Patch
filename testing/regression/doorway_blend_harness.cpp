// KMRP Reverb's blend at doorways (macos/tools/kmrp-doorway-blend.h), on the Dantooine Enclave's
// own doorways as the map has them: the side room m13aa_02g opens to room 2 (m13aa_02f) and room
// 19 (m13aa_04a); room 19's side of the doorway into 02g is the same line. Test-DoorwayBlend.py
// builds and runs this; no game.
#include "../../macos/tools/kmrp-doorway-blend.h"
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
    // m13aa_02g (room 13): its doorway into 02f (2) runs along x = 87.8, its doorway into 04a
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

    // At the doorway: half and half, from either side.
    Check(std::fabs(WeightOf(side, 2, 13, 91.5f, 56.8f, 19) - 0.5f) < 0.01f, "half at the doorway, from the side room");
    Check(std::fabs(WeightOf(hall, 1, 19, 91.5f, 56.8f, 13) - 0.5f) < 0.01f, "half at the doorway, from the hall");

    // Walking straight through it, 4 m each side: the side room's share, measured from whichever
    // room the player is in, never jumps (the game moves the player into the hall at y = 56.8).
    float previous = -1;
    float most = 0;
    for (int i = 0; i <= 160; ++i) {
        const float y = 61.0f - 0.05f * i;   // from 4.2 m inside the side room to 3.8 m inside the hall
        float sideShare;
        if (y >= 56.8f) sideShare = 1.0f - WeightOf(side, 2, 13, 91.5f, y, 19);
        else sideShare = WeightOf(hall, 1, 19, 91.5f, y, 13);
        if (previous >= 0) {
            const float step = std::fabs(sideShare - previous);
            if (step > most) most = step;
        }
        previous = sideShare;
    }
    Check(most < 0.01f, "continuous through the doorway (no step over 1% for 5 cm)");

    // Nothing past 4 m in (the doorway runs at y = 56.79 to 56.81); something just inside 4 m.
    Check(WeightOf(side, 2, 13, 91.5f, 56.8f + 4.1f, 19) == 0.0f, "nothing past 4 m in");
    Check(WeightOf(side, 2, 13, 91.5f, 56.8f + 3.9f, 19) > 0.0f, "a little 3.9 m in");
    Check(std::fabs(WeightOf(side, 2, 13, 91.5f, 56.8f + 2.0f, 19) - 0.25f) < 0.01f, "a quarter 2 m in");

    // Beside the end of a doorway, the distance is to its end, not to its line.
    Check(WeightOf(side, 2, 13, 100.0f, 56.8f, 19) == 0.0f, "nothing 5 m past the doorway's end along its line");

    // The corner between both doorways: both rooms pulled, the side room itself keeps what is left.
    KmrpDoorwayPull pulls[4];
    const int n = kmrp_doorway_pulls(side, 2, 13, 88.0f, 57.0f, KMRP_DOORWAY_REACH, pulls, 4);
    float total = 0;
    for (int k = 0; k < n; ++k) total += pulls[k].weight;
    Check(n == 2, "two rooms pulled in the corner");
    Check(total <= 1.0f + 1e-6f, "never more than the whole");

    // Many doorways into many rooms at one spot: the rooms across share the whole, the room none.
    KmrpDoorway crowd[6];
    for (int k = 0; k < 6; ++k) crowd[k] = KmrpDoorway{ { -1.0f, 0.1f * k }, { 1.0f, 0.1f * k }, k + 1 };
    const int m = kmrp_doorway_pulls(crowd, 6, 0, 0.0f, 0.0f, KMRP_DOORWAY_REACH, pulls, 4);
    total = 0;
    for (int k = 0; k < m; ++k) total += pulls[k].weight;
    Check(m == 4, "at most as many rooms as there is room for");
    Check(std::fabs(total - 1.0f) < 1e-5f, "a crowd of doorways shares the whole");

    // Two runs of one doorway into the same room count once, the nearer.
    const KmrpDoorway split[] = { { { 0, 0 }, { 3, 0 }, 5 }, { { 3, 0 }, { 6, 0 }, 5 } };
    Check(kmrp_doorway_pulls(split, 2, 1, 3.0f, 1.0f, KMRP_DOORWAY_REACH, pulls, 4) == 1, "one room for a doorway in two runs");
    Check(std::fabs(pulls[0].weight - 0.375f) < 0.001f, "its weight from the nearer run");

    // A doorway into the room itself, or to no room, is not a pull.
    const KmrpDoorway own[] = { { { 0, 0 }, { 3, 0 }, 7 }, { { 0, 0 }, { 3, 0 }, -1 } };
    Check(kmrp_doorway_pulls(own, 2, 7, 1.0f, 0.0f, KMRP_DOORWAY_REACH, pulls, 4) == 0, "no pull from the room itself");

    if (failures) return 1;
    std::printf("PASS doorway blend: half at a doorway from either side, continuous, nothing past 4 m, at most the whole\n");
    return 0;
}
