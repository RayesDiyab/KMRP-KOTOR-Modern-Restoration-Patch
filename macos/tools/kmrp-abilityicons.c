/*
 * kmrp-abilityicons: enlarge the feat, Force-power and skill icons for KMRP's rows.
 *
 *   kmrp-abilityicons ERF HEIGHT OUTDIR [RESERVED]
 *
 * The Mac port of src/patcher/AbilityIconGenerator.cs, which the Windows installer runs for
 * the resolution it installs. The Abilities screen draws each feat or power icon inside a
 * chain-row slot whose frame grows with the row (50s, macos/patches/kmrp-layout), but the
 * engine draws GUI artwork one texel per pixel, never scaled, so the 32x32 and 64x64 icons
 * stay small in a large frame unless a bigger file is supplied. This writes one: every
 * uncompressed square i_* or ip_* texture in ERF (the game's TexturePacks/swpc_tex_gui.erf),
 * resized to the slot's icon box, round(50s) - 4 with s = max(1, HEIGHT / 720), capped at
 * twice its size, as a 32-bit TGA in OUTDIR. The skill icons (isk_*) grow with their row, the
 * Skills tab's 50s (vanilla's 42): a canvas of round(size * s * 50 / 42), capped the same way,
 * with the picture inside it round(50s * 0.62) on transparent pixels, moved (round(-0.5s *
 * 50 / 42), round(-2s * 50 / 42)) from the centre, so it sits inside the row's frame
 * (lbl_hex_3) rather than on its border (the C#'s SkillPictureOfBox says why). Icons already
 * right for the height are skipped, as are names listed in RESERVED (one file name per line:
 * files KMRP installs itself).
 *
 * Every step mirrors the C#, so the files are byte-identical to what the Windows installer
 * writes for the same height (testing/regression/Test-AbilityIcons.py checks that). They are
 * made from the player's own game files, which is why they are generated, not shipped.
 *
 * Exit status: 0 done (possibly writing nothing), 1 usage or I/O error.
 */
#include "kmrp-embedded.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kmrp-path.h"
#include "kmrp-file.h"
#include "kmrp-erf.h"
#include "kmrp-image.h"
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir(path, mode) _mkdir(path)
#define strdup _strdup
#endif

/* The same rounding as the C# at every step: no fused multiply-add. */
#ifndef _MSC_VER
#pragma STDC FP_CONTRACT OFF
#endif

enum {
    TPC_HEADER_SIZE = 128,
    ERF_KEY_SIZE = 24,
    ERF_RESOURCE_SIZE = 8,
    RESOURCE_TYPE_TPC = 3007,
    FEAT_ROW_BASE = 50, /* the feat/power chain row group in RowSizeGroups */
    SKILL_ROW_BASE = 50, /* the skills group in RowSizeGroups */
    VANILLA_SKILL_ROW = 42, /* the row the 32 px skill icons were drawn for */
    ICON_INSET = 4,     /* the icon control is the row height minus this */
};

/* AbilityIconGenerator.SkillPictureOfBox, SkillShiftX, SkillShiftY: the skill picture's share
 * of the row's icon box, and its move from the canvas's centre to the frame opening's, in
 * pixels per unit of scale of the vanilla box, so times SKILL_ROW_BASE / VANILLA_SKILL_ROW
 * (the C# says how they were measured). */
static const double SKILL_PICTURE_OF_BOX = 0.62;
static const double SKILL_SHIFT_X = -0.5;
static const double SKILL_SHIFT_Y = -2.0;

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* ResolutionPatch.ScaleForHeight: height / 720f, never below 1. */
static float scale_for_height(int height) {
    float scale = (float)height / 720.0f;
    return scale < 1.0f ? 1.0f : scale;
}

/* AbilityIconGenerator.TargetSize: the slot's icon box, capped at 2x the source. */
static int target_size(double scale, int native) {
    int box = (int)nearbyint(FEAT_ROW_BASE * scale) - ICON_INSET;
    if (box <= native) return native;
    return box < native * 2 ? box : native * 2;
}

/* AbilityIconGenerator.SkillTargetSize: grown with the Skills row, capped at 2x the source. */
static int skill_target_size(double scale, int native) {
    int grown = (int)nearbyint(native * scale * SKILL_ROW_BASE / VANILLA_SKILL_ROW);
    if (grown <= native) return native;
    return grown < native * 2 ? grown : native * 2;
}

/* AbilityIconGenerator.SkillPictureSize: the picture inside that canvas, never larger. */
static int skill_picture_size(double scale, int canvas) {
    int picture = (int)nearbyint(SKILL_ROW_BASE * scale * SKILL_PICTURE_OF_BOX);
    return picture < canvas ? picture : canvas;
}

/* Uncompressed 32-bit BGRA TGA, bottom-up, as the game's own. Returns 0 on failure. */
static int write_tga(const char *path, const uint8_t *rgba, int width, int height) {
    uint8_t header[18] = {0};
    header[2] = 2;
    header[12] = width & 0xff; header[13] = (width >> 8) & 0xff;
    header[14] = height & 0xff; header[15] = (height >> 8) & 0xff;
    header[16] = 32;
    header[17] = 0x08;
    FILE *f = kmrp_fopen(path, "wb");
    if (!f) return 0;
    int ok = fwrite(header, 1, 18, f) == 18;
    for (int i = 0; ok && i < width * height; i++) {
        uint8_t bgra[4] = { rgba[i * 4 + 2], rgba[i * 4 + 1], rgba[i * 4], rgba[i * 4 + 3] };
        ok = fwrite(bgra, 1, 4, f) == 4;
    }
    return fclose(f) == 0 && ok;
}

static char **reserved;
static size_t reserved_count;

static void load_reserved(const char *path) {
    FILE *f = kmrp_fopen(path, "r");
    if (!f) {
        fprintf(stderr, "kmrp-abilityicons: %s: %s\n", path, strerror(errno));
#ifdef KMRP_EMBEDDED
        return; /* inside the game: no list means nothing is reserved, never exit */
#else
        exit(1);
#endif
    }
    char line[512];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        for (char *p = line; *p; p++) *p = (char)tolower((unsigned char)*p);
        if (!*line) continue;
        reserved = realloc(reserved, (reserved_count + 1) * sizeof *reserved);
        reserved[reserved_count++] = strdup(line);
    }
    fclose(f);
}

static int is_reserved(const char *file) {
    for (size_t i = 0; i < reserved_count; i++)
        if (strcmp(reserved[i], file) == 0) return 1;
    return 0;
}

#ifdef KMRP_EMBEDDED
/* Windows standalone module: called once per resolution, in the game process. */
#define main abilityicons_main
#endif
int main(int argc, char **argv) {
    if (argc != 4 && argc != 5) {
        fprintf(stderr, "usage: kmrp-abilityicons ERF HEIGHT OUTDIR [RESERVED]\n");
        return 1;
    }
    int height = atoi(argv[2]);
    if (height < 480) { fprintf(stderr, "kmrp-abilityicons: bad height\n"); return 1; }
    const char *outdir = argv[3];
    if (argc == 5) load_reserved(argv[4]);

    /* The key and resource lists, then each icon alone: never the whole 111 MB pack (handoff
     * item 197, 2026-12-08; kmrp-erf.h). */
    KmrpErf erf;
    const int opened = kmrp_erf_open(&erf, argv[1]);
    if (opened == KMRP_ERF_UNOPENED) { fprintf(stderr, "kmrp-abilityicons: %s: %s\n", argv[1], strerror(errno)); return 1; }
    if (opened == KMRP_ERF_NOT_ERF) { fprintf(stderr, "kmrp-abilityicons: not an ERF\n"); return 1; }
    if (opened != KMRP_ERF_READ) { fprintf(stderr, "kmrp-abilityicons: read failed\n"); return 1; }

    const double scale = (double)scale_for_height(height);
    int written = 0, failed = 0;
    FILE *record = NULL; /* kmrp_derive.txt, opened at the first icon and kept open */
    char path[4096];
    kmrp_mkdir(outdir);
    for (uint32_t i = 0; i < erf.count && !failed; i++) {
        const uint8_t *key = erf.keys + (size_t)i * ERF_KEY_SIZE;
        const uint8_t *resource = erf.resources + (size_t)i * ERF_RESOURCE_SIZE;
        if (u16(key + 20) != RESOURCE_TYPE_TPC) continue;

        char name[17] = {0};
        for (int n = 0; n < 16 && key[n]; n++) name[n] = (char)tolower(key[n]);
        int skill = strncmp(name, "isk_", 4) == 0;
        if (!skill && strncmp(name, "i_", 2) != 0 && strncmp(name, "ip_", 3) != 0) continue;
        char file[32];
        snprintf(file, sizeof file, "%s.tga", name);
        if (is_reserved(file)) continue;

        int32_t offset = (int32_t)u32(resource), size = (int32_t)u32(resource + 4);
        if (offset < 0 || size < 0 || (uint64_t)offset + (uint64_t)size > erf.size) continue;
        if (size < TPC_HEADER_SIZE + 4) continue;

        /* dataSize != 0 is DXT-compressed; icons never are, and anything else is left alone. */
        uint8_t header[TPC_HEADER_SIZE];
        if (!kmrp_erf_read_into(&erf, (uint64_t)offset, TPC_HEADER_SIZE, header)) { failed = 1; break; }
        uint32_t data_size = u32(header);
        int width = u16(header + 8), tex_height = u16(header + 10);
        int encoding = header[12];
        if (data_size != 0 || width <= 0 || tex_height <= 0 || width != tex_height) continue;
        int channels = encoding == 2 ? 3 : encoding == 4 ? 4 : 0;
        if (!channels) continue;
        if ((int64_t)TPC_HEADER_SIZE + (int64_t)width * tex_height * channels > size) continue;

        int target = skill ? skill_target_size(scale, width) : target_size(scale, width);
        int picture = skill ? skill_picture_size(scale, target) : target;
        if (target == width && picture == width) continue;

        /* TPC rows run bottom-up, and so do the TGA's: no flip. */
        uint8_t *pixels = kmrp_erf_read(&erf, (uint64_t)offset + TPC_HEADER_SIZE, (size_t)width * tex_height * channels);
        uint8_t *source = pixels ? malloc((size_t)width * tex_height * 4) : NULL;
        if (!source) { free(pixels); failed = 1; break; }
        for (int p = 0; p < width * tex_height; p++) {
            const uint8_t *from = pixels + (size_t)p * channels;
            source[p * 4] = from[0];
            source[p * 4 + 1] = from[1];
            source[p * 4 + 2] = from[2];
            source[p * 4 + 3] = channels == 4 ? from[3] : 255;
        }
        free(pixels);
        uint8_t *scaled = resize(source, width, tex_height, picture, picture);
        if (!scaled) { free(source); failed = 1; break; }
        int left = 0, bottom = 0;
        if (picture != target) {
            /* On a transparent canvas of the full size, centred and then moved to the frame
             * opening's centre, as the C# does. Rows are bottom-up. */
            uint8_t *canvas = calloc((size_t)target * target, 4);
            if (!canvas) { free(source); free(scaled); failed = 1; break; }
            int inset = (target - picture) / 2;
            left = clamp(inset + (int)nearbyint(SKILL_SHIFT_X * scale * SKILL_ROW_BASE / VANILLA_SKILL_ROW),
                         0, target - picture);
            int top = clamp(inset + (int)nearbyint(SKILL_SHIFT_Y * scale * SKILL_ROW_BASE / VANILLA_SKILL_ROW),
                            0, target - picture);
            bottom = target - top - picture;
            for (int y = 0; y < picture; y++)
                memcpy(canvas + ((size_t)(y + bottom) * target + left) * 4,
                       scaled + (size_t)y * picture * 4, (size_t)picture * 4);
            free(scaled);
            scaled = canvas;
        }
        snprintf(path, sizeof path, "%s/%s", outdir, file);
        const int drawn = write_tga(path, scaled, target, target);
        free(source);
        free(scaled);
        if (!drawn) {
            fprintf(stderr, "kmrp-abilityicons: %s: write failed\n", path);
            failed = 2;
            break;
        }
        written++;
        /* How it was made, for the run time to make it again from a mod's copy of the icon
         * (kmrp_derive.txt; its format is in kmrp-gameart.c, derived). Opened once, at the
         * first icon, so that no icon means no file, as before. */
        char stem[64];
        snprintf(stem, sizeof stem, "%.*s", (int)(strlen(file) > 4 ? strlen(file) - 4 : strlen(file)), file);
        snprintf(path, sizeof path, "%s/kmrp_derive.txt", outdir);
        if (!record) record = kmrp_fopen(path, "ab");
        if (!record || fprintf(record, "%s\t%s\t%d\t%d\t%d\t%d\tlinear\n", file, stem, target, picture, left, bottom) < 0) {
            fprintf(stderr, "kmrp-abilityicons: %s: write failed\n", path);
            failed = 2;
            break;
        }
    }
    kmrp_erf_close(&erf);
    if (record && fclose(record) != 0 && !failed) {
        snprintf(path, sizeof path, "%s/kmrp_derive.txt", outdir);
        fprintf(stderr, "kmrp-abilityicons: %s: write failed\n", path);
        failed = 2;
    }
    if (failed == 1) fprintf(stderr, "kmrp-abilityicons: read failed\n");
    if (failed) return 1;
    printf("%d icons\n", written);
    return 0;
}

#ifdef KMRP_EMBEDDED
int KmrpAbilityIcons(const char *erf, unsigned height, const char *outdir, const char *reserved_path) {
    char text[16];
    snprintf(text, sizeof text, "%u", height);
    char *args[] = { "kmrp-abilityicons", (char *)erf, text, (char *)outdir, (char *)reserved_path };
    int result = abilityicons_main(5, args);
    /* The command-line tool exits after one run; here the list is freed for the next. */
    for (size_t i = 0; i < reserved_count; i++) free(reserved[i]);
    free(reserved); reserved = NULL; reserved_count = 0;
    return result;
}
#endif
