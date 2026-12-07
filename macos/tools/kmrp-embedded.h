/* What the C tools here give the modules that compile them in with KMRP_EMBEDDED. Each tool
 * includes this, so a changed signature stops the build (audit S-8). */
#ifndef KMRP_EMBEDDED_H
#define KMRP_EMBEDDED_H
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* kmrp-guiblend.c */
int KmrpGuiBlend(const char *table_path, unsigned width, unsigned height, const char *outdir, const char *setdir);
int KmrpGuiBlendCovers(const char *table_path, unsigned width, unsigned height);

/* kmrp-abilityicons.c and kmrp-gameart.c */
int KmrpAbilityIcons(const char *erf, unsigned height, const char *outdir, const char *reserved_path);
int KmrpGameArt(const char *erf, const char *key, unsigned height, const char *outdir);
/* A generated picture made again from a mod's copy of its source, as its kmrp_derive.txt line
 * says. 0 written; 1 the mod's picture cannot be read. */
int KmrpDeriveImage(const char *source, int canvas, int picture, int left, int bottom, const char *filter,
                    const char *out);

/* kmrp-swoophud.c: the swoop race's HUD model, its parked speed segment moved out of a wide
 * screen's view (issue #47). 0 written, 1 not the game's model (left alone), 3 the screen is
 * not wide enough to need it. */
int KmrpSwoopHud(const char *key_path, const char *outdir, unsigned width, unsigned height);
/* The same change made on a mod's copy of the model. 0 written; 1 not the game's model where
 * it changes it (the fix is off); 3 not needed at this size. */
int KmrpSwoopHudModel(const char *mdl_path, const char *mdx_path, const char *outdir, unsigned width, unsigned height);

/* kmrp-guiadapt.c: the galaxy map's planets and Live slots where the game's 640x480 layout (or
 * a mod's, in Override) has them, on this size's map (issue 67). 0 written, 1 a layout could
 * not be read, 2 could not write, 3 the mod's file is not 640x480 (left to the game). */
int KmrpGalaxyMap(const char *key_path, const char *set_gui, const char *out_gui, const char *source_gui);
/* The main menu's buttons on the bars of their art. 0 written. */
int KmrpMainMenuBars(const char *set_gui, const char *out_gui);
/* Live Adaptive Layout, a screen the game's own file or a mod's (in Override) lays out, laid
 * out for the size (tools/build_live_layout.py). 0 written, 1 a layout could not be read, 2
 * could not write, 3 the mod's file is not laid out for the game's size (left to the game), 4
 * not a screen it lays out. `set`: the size's set folder, whose kmrp_prompts.txt gives the
 * Container's caption width and whose kmrplayout.gui is the donor of the controller badge
 * labels (confirm.gui's LBL_KMRPA). */
int KmrpLiveLayoutSet(const char *key_path, const char *name, const char *source_gui, int width, int height,
                      const char *out_gui, const char *set);
int KmrpLiveLayoutCount(void);
const char *KmrpLiveLayoutName(int i);
/* What Live Adaptive Layout noted about the last file it laid out. */
const char *KmrpLiveLayoutNotes(void);
/* A mod's mouse and keyboard HUD file with KMRP's combat cues added. 0 written, 3 nothing to
 * add, else not written; and the HUD files' names. */
int KmrpHudCues(const char *source_gui, const char *out_gui);
const char *KmrpHudFileName(int i);
/* The controller patch's cues on a screen (Controller Live Adaptive Layout). */
int KmrpControllerCues(const char *key_path, const char *name, const char *source_gui, const char *out_gui,
                       const char *donor_gui);
const char *KmrpControllerCueScreen(int i);
/* The game's chitin.key resource of a name and type (the vanilla side of a three-way merge). */
int KmrpReadKeyedResource(const char *key_path, const char *resref, int type, unsigned char **data, size_t *size);

/* kmrp-merge.c: any 2DA the player's Override has merged with KMRP's change of it, three ways
 * against vanilla (kmrp-2da.h). 0 merged; 3 not merged safely (the mod's is used). */
int KmrpMerge2da(const char *name, const unsigned char *base, size_t base_size, const unsigned char *ours,
                 size_t ours_size, const unsigned char *theirs, size_t theirs_size, unsigned char **out,
                 size_t *out_size, char **notes, int counts[4]);
void KmrpMergeFree(void *p);

/* kmrp-roomreverb.c: KMRP Reverb's measurements, from Override or chitin.key. */
typedef struct {
    float floor_area, floor_z;   /* walkable floor, m2, and its median height */
    float box[4];                /* x from, x to, y from, y to: the floor's box, 1.5 m wider */
    float cover, ceiling;        /* the ceiling's share of the floor, and its height */
    float height, volume, surface;
    float absorption;            /* the empty room's surfaces, each by its material, m2 */
    float openings;              /* the doorways into the layout's other rooms, m2 (absorbing all) */
    int closed;                  /* 1: a room with a ceiling, measured; 0: open */
    int floor, wall;             /* the commonest floor material, and the walls' (KmrpReverbMaterialName) */
} KmrpRoomShape;
/* placeables.2da's modelname and label. */
typedef struct { char model[17]; char label[64]; } KmrpPlaceableRow;
/* The room model RESREF placed at POSITION: 0 measured (closed or open), 1 its files cannot be read. */
int KmrpMeasureRoom(const char *game, const char *key_path, const char *resref, const float position[3],
                    KmrpRoomShape *out);
/* A placeable model's absorption in m2 (its faces by material; LABEL, placeables.2da's, names
 * the material first), or below 0 when it cannot be read; its commonest material in *MATERIAL. */
double KmrpPlaceableAbsorption(const char *game, const char *key_path, const char *model, const char *label,
                               int *material);
/* placeables.2da's rows into ROWS (up to ROOM): the rows read, -1 for none. */
int KmrpPlaceableRows(const char *game, const char *key_path, KmrpPlaceableRow *rows, int room);
/* The map (kmrp-reverb-map.h, the game's own files measured by tools/build_reverb_map.py): the
 * room model RESREF at POSITION, 0 found; a placeable model's absorption, below 0 when not there.
 * It has every room of every layout in chitin.key: one whose files give nothing to measure with a
 * zeroed shape (floor area 0, not closed), which keeps the game's reverb. */
int KmrpReverbMapRoom(const char *resref, const float position[3], KmrpRoomShape *out);
double KmrpReverbMapModel(const char *model, int *material);
const char *KmrpReverbMaterialName(int material);
/* A room's doorway: a straight run of its walkmesh's edges into one other room of the layout,
 * its two ends (x, y; the walkmesh is in the area's coordinates) and TO, the layout's index of
 * the room across, which is also the area's room record's (kmrp-doorway-blend.h). */
#ifndef KMRP_DOORWAY_DEFINED
typedef struct { float a[2], b[2]; int to; } KmrpDoorway;
#define KMRP_DOORWAY_DEFINED
#endif
/* The room model RESREF's doorways, up to ROOM into OUT: how many, -1 when its walkmesh cannot be read. */
int KmrpMeasureDoorways(const char *game, const char *key_path, const char *resref, KmrpDoorway *out, int room);
/* The map's doorways of the room model RESREF at POSITION: how many (*OUT the first), -1 when the map lacks it. */
int KmrpReverbMapDoorways(const char *resref, const float position[3], const KmrpDoorway **out);

#ifdef __cplusplus
}
#endif
#endif
