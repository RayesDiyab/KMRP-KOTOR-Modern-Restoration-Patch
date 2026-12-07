/* KMRP Reverb's measure of a room (kmrp-roomreverb.c, included whole, with the map) on the
 * synthetic rooms Test-RoomModel.py writes into GAME/Override, then every row of the map against
 * what a room can be. room-model GAME */
#include "kmrp-roomreverb.c"

static int g_failed = 0, g_checks = 0;

static void check(int ok, const char *what) {
    g_checks++;
    if (!ok) {
        g_failed++;
        printf("FAIL: %s\n", what);
    }
}

static int near(double a, double b, double tolerance) { return fabs(a - b) <= tolerance * fabs(b) + 1e-3; }

static double t60(const KmrpRoomShape *s) { return 0.161 * s->volume / (s->absorption + s->openings); }

static int measure(const char *game, const char *name, KmrpRoomShape *s) {
    const float at[3] = { 0, 0, 0 };
    return KmrpMeasureRoom(game, "no-chitin.key", name, at, s);
}

static int finite_shape(const KmrpRoomShape *s) {
    const float v[] = { s->floor_area, s->floor_z, s->box[0], s->box[1], s->box[2], s->box[3], s->cover, s->ceiling,
                        s->height, s->volume, s->surface, s->absorption, s->openings };
    for (size_t i = 0; i < sizeof v / sizeof v[0]; i++)
        if (!isfinite(v[i])) return 0;
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    const char *game = argv[1];
    KmrpRoomShape s;

    /* Boxes: height, volume, a full cover, a finite decay. */
    struct { const char *name; double w, d, h; } boxes[] = {
        { "closet", 1, 1, 2 }, { "office", 5, 5, 3 }, { "hall", 20, 20, 8 }, { "hangar", 100, 100, 30 } };
    for (size_t i = 0; i < sizeof boxes / sizeof boxes[0]; i++) {
        char what[120];
        snprintf(what, sizeof what, "%s: closed, %.0f m high, %.0f m3, full cover", boxes[i].name, boxes[i].h,
                 boxes[i].w * boxes[i].d * boxes[i].h);
        const int r = measure(game, boxes[i].name, &s);
        check(r == 0 && s.closed && near(s.height, boxes[i].h, 0.01) &&
                  near(s.volume, boxes[i].w * boxes[i].d * boxes[i].h, 0.01) && near(s.cover, 1.0, 0.01) &&
                  finite_shape(&s) && t60(&s) > 0 && t60(&s) < 100,
              what);
    }

    /* RM-1: a ceiling on a turned node. */
    check(measure(game, "turned", &s) == 0 && s.closed && near(s.height, 3, 0.01) && near(s.cover, 1, 0.01),
          "turned: the ceiling of a node turned 180 degrees is found 3 m up");

    /* RM-2: the first surface over the floor, not a storey or a shell above it. */
    check(measure(game, "shelled", &s) == 0 && s.closed && near(s.height, 3, 0.01) && near(s.volume, 75, 0.01),
          "shelled: an office under a storey and a shell stays 3 m high");
    check(measure(game, "shaft", &s) == 0 && s.closed && near(s.volume, 50 * 4 + 50 * 20, 0.02),
          "shaft: 4 m over half and 20 m over half is 1,200 m3");
    check(measure(game, "mezzanine", &s) == 0 && s.closed && near(s.volume, 50 * 3.9 + 50 * 8 + 50 * 4, 0.03),
          "mezzanine: each floor counts the air over it");
    check(measure(game, "bigface", &s) == 0 && s.closed && s.cover > 0.4 && s.cover < 0.6 && near(s.height, 3, 0.01),
          "bigface: a 50 m2 walkable face is sampled over its area, not at its centre");

    /* Thresholds: a ceiling 1.5 m up, a quarter of the floor covered. */
    check(measure(game, "height145", &s) == 0 && !s.closed, "a ceiling 1.45 m up is not one");
    check(measure(game, "height155", &s) == 0 && s.closed && near(s.height, 1.55, 0.01), "a ceiling 1.55 m up is one");
    check(measure(game, "cover20", &s) == 0 && !s.closed && fabs(s.cover - 0.2) < 0.05, "a fifth covered: open");
    check(measure(game, "cover30", &s) == 0 && s.closed && fabs(s.cover - 0.3) < 0.05, "three tenths covered: closed");

    /* Open, broken and empty rooms. */
    check(measure(game, "outdoor", &s) == 0 && !s.closed, "outdoor: open, the game's reverb");
    check(measure(game, "degenerate", &s) == 1, "a walkmesh of one flat face: not read");
    check(measure(game, "empty", &s) == 1, "an empty walkmesh: not read");
    check(measure(game, "small", &s) == 1, "under 1 m2 of floor: not read");
    check(measure(game, "missing", &s) == 1, "no files: not read");
    KmrpRoomShape office;
    measure(game, "office", &office);
    check(measure(game, "nanroom", &s) == 0 && s.closed && near(s.volume, office.volume, 0.001) && finite_shape(&s),
          "NaN vertices are left out");
    check(measure(game, "infroom", &s) == 0 && s.closed && near(s.volume, office.volume, 0.001) && finite_shape(&s),
          "infinite vertices are left out");

    /* Materials by texture name (RM-4 and its neighbours). */
    check(texture_material("LDA_riverbed01") == M_ROCK, "riverbed is rock");
    check(texture_material("LDA_bed01") == M_FABRIC, "bed is cloth");
    check(texture_material("LSF_sky01") == M_NONE, "sky is no surface");
    check(texture_material("LTS_metal02") == M_METAL, "metal is metal");
    check(texture_material("lda_flr01") == -1, "a name that says nothing");

    /* Every room of the map: a room it can be. */
    int closed = 0, bad = 0, unmeasured = 0;
    const KmrpRoomShape zero = { 0 };
    for (int i = 0; i < KMRP_REVERB_MAP_ROOMS; i++) {
        const KmrpRoomShape *m = &kReverbMapRooms[i].shape;
        /* A room whose files give nothing to measure: in the map all the same, all zero, so it
         * keeps the game's reverb and is never measured in the game. */
        if (m->floor_area == 0) {
            if (memcmp(m, &zero, sizeof zero) != 0 && bad++ < 10)
                printf("  map row %d (%s): no floor, yet not all zero\n", i, kReverbMapRooms[i].room);
            unmeasured++;
            continue;
        }
        if (!finite_shape(m) || m->floor_area < 1 || m->cover < 0 || m->cover > 1.0001f || m->box[0] > m->box[1] ||
            m->box[2] > m->box[3]) {
            if (bad++ < 10) printf("  map row %d (%s): not a room\n", i, kReverbMapRooms[i].room);
            continue;
        }
        if (!m->closed) continue;
        closed++;
        const double t = t60(m);
        if (m->cover < 0.25f || m->height <= 1.5f || m->height > 100 || m->volume <= 0 || m->surface <= 0 ||
            m->absorption <= 0 || m->openings < 0 || !(t > 0.01 && t < 60) || m->floor < 1 || m->floor >= M_COUNT ||
            m->wall < 1 || m->wall >= M_COUNT || m->volume > m->floor_area * m->height * 4 + 1) {
            if (bad++ < 10)
                printf("  map row %d (%s): cover %.2f height %.1f volume %.0f T60 %.2f\n", i, kReverbMapRooms[i].room, m->cover,
                       m->height, m->volume, t);
        }
    }
    check(bad == 0, "every row of the map is a room it can be");
    check(closed > 500, "the map has over 500 closed rooms");
    /* Every room of every layout (the maintainer, 2026-12-07: "account for every single room in
     * the prebuilt table"), counted by the maker apart from the rows it wrote. */
    check(KMRP_REVERB_MAP_ROOMS == KMRP_REVERB_MAP_LAYOUT_ROOMS, "the map has every room of every layout");
    check(unmeasured == KMRP_REVERB_MAP_UNMEASURED, "the rooms with nothing to measure are those the maker counted");
    {
        const float at[3] = { kReverbMapRooms[0].at[0], kReverbMapRooms[0].at[1], kReverbMapRooms[0].at[2] };
        KmrpRoomShape found;
        const KmrpDoorway *doors = NULL;
        check(KmrpReverbMapRoom(kReverbMapRooms[0].room, at, &found) == 0 &&
                  KmrpReverbMapDoorways(kReverbMapRooms[0].room, at, &doors) == kReverbMapRooms[0].doors,
              "a map row is found by its name and place");
        for (int i = 0; i < KMRP_REVERB_MAP_ROOMS; i++)
            if (kReverbMapRooms[i].shape.floor_area == 0) {
                const float z[3] = { kReverbMapRooms[i].at[0], kReverbMapRooms[i].at[1], kReverbMapRooms[i].at[2] };
                check(KmrpReverbMapRoom(kReverbMapRooms[i].room, z, &found) == 0 && !found.closed,
                      "a room with nothing to measure is found, and not closed");
                break;
            }
    }
    for (int i = 0; i < KMRP_REVERB_MAP_DOORWAYS; i++) {
        const KmrpDoorway *d = &kReverbMapDoorways[i];
        if (d->to < 0 || d->to > 4096 || !isfinite(d->a[0]) || !isfinite(d->a[1]) || !isfinite(d->b[0]) || !isfinite(d->b[1])) {
            check(0, "every doorway of the map leads somewhere, from finite ends");
            break;
        }
    }

    printf("%d checks, %d failed (%d closed rooms in the map)\n", g_checks, g_failed, closed);
    return g_failed ? 1 : 0;
}
