/* An ERF's key list and resource list, read once each, then only the resources wanted: for
 * the tools that take the game's texture pack apart (kmrp-abilityicons.c, kmrp-gameart.c and
 * its KmrpReadPreloadTexture). Until 2026-12-08 the first two read the whole pack
 * (swpc_tex_gui.erf, 111 MB) into one block at every call, inside the game's 32-bit process on
 * Windows, and the third sought and read each key on its own (handoff item 197).
 *
 * The entries kept are those a reader of the whole file reached: the keys before the first one
 * that runs past the end of the file, and the resources likewise. Included after kmrp-file.h
 * (u32) and kmrp-path.h (kmrp_fopen). */
#ifndef KMRP_ERF_H
#define KMRP_ERF_H

#include <limits.h>

enum { KMRP_ERF_KEY = 24, KMRP_ERF_RESOURCE = 8 };

/* kmrp_erf_open's answers: read; the file could not be opened (errno says why); it is not
 * an ERF; it could not be read. */
enum { KMRP_ERF_READ = 1, KMRP_ERF_UNOPENED = 0, KMRP_ERF_NOT_ERF = -1, KMRP_ERF_UNREAD = -2 };

typedef struct {
    FILE *file;
    uint64_t size;           /* the file's length */
    uint32_t key_count;      /* keys that lie inside the file */
    uint32_t resource_count; /* resources that lie inside the file */
    uint32_t count;          /* entries whose key and resource both do: the smaller */
    uint8_t *keys;           /* key_count keys of KMRP_ERF_KEY bytes */
    uint8_t *resources;      /* resource_count resources of KMRP_ERF_RESOURCE bytes */
} KmrpErf;

static inline void kmrp_erf_close(KmrpErf *erf) {
    if (erf->file) fclose(erf->file);
    free(erf->keys);
    free(erf->resources);
    memset(erf, 0, sizeof *erf);
}

/* LENGTH bytes at OFFSET into OUT; 0 when they are not all inside the file or not read. */
static inline int kmrp_erf_read_into(KmrpErf *erf, uint64_t offset, size_t length, uint8_t *out) {
    if (offset > erf->size || length > erf->size - offset || offset > (uint64_t)LONG_MAX) return 0;
    return !fseek(erf->file, (long)offset, SEEK_SET) && fread(out, 1, length, erf->file) == length;
}

/* LENGTH bytes at OFFSET in a block of their own, which the caller frees; NULL as above or
 * when there is no memory. */
static inline uint8_t *kmrp_erf_read(KmrpErf *erf, uint64_t offset, size_t length) {
    uint8_t *data = malloc(length ? length : 1);
    if (data && !kmrp_erf_read_into(erf, offset, length, data)) { free(data); data = NULL; }
    return data;
}

/* How many records of SIZE bytes from AT lie inside a file of LENGTH bytes, at most WANTED. */
static inline uint32_t kmrp_erf_fit(uint64_t length, uint32_t at, uint32_t size, uint32_t wanted) {
    if (at > length) return 0;
    const uint64_t room = (length - at) / size;
    return room < wanted ? (uint32_t)room : wanted;
}

static inline int kmrp_erf_open(KmrpErf *erf, const char *path) {
    memset(erf, 0, sizeof *erf);
    if (!(erf->file = kmrp_fopen(path, "rb"))) return KMRP_ERF_UNOPENED;
    uint8_t head[32];
    long length = -1;
    if (!fseek(erf->file, 0, SEEK_END)) length = ftell(erf->file);
    if (length < 0 || fseek(erf->file, 0, SEEK_SET)) { kmrp_erf_close(erf); return KMRP_ERF_UNREAD; }
    if (length < (long)sizeof head) { kmrp_erf_close(erf); return KMRP_ERF_NOT_ERF; }
    if (fread(head, 1, sizeof head, erf->file) != sizeof head) { kmrp_erf_close(erf); return KMRP_ERF_UNREAD; }
    if (memcmp(head, "ERF ", 4) != 0) { kmrp_erf_close(erf); return KMRP_ERF_NOT_ERF; }
    erf->size = (uint64_t)length;
    const uint32_t entries = u32(head + 16), keys = u32(head + 24), resources = u32(head + 28);
    erf->key_count = kmrp_erf_fit(erf->size, keys, KMRP_ERF_KEY, entries);
    erf->resource_count = kmrp_erf_fit(erf->size, resources, KMRP_ERF_RESOURCE, entries);
    erf->count = erf->key_count < erf->resource_count ? erf->key_count : erf->resource_count;
    if (erf->key_count && !(erf->keys = kmrp_erf_read(erf, keys, (size_t)erf->key_count * KMRP_ERF_KEY))) {
        kmrp_erf_close(erf); return KMRP_ERF_UNREAD;
    }
    if (erf->resource_count &&
        !(erf->resources = kmrp_erf_read(erf, resources, (size_t)erf->resource_count * KMRP_ERF_RESOURCE))) {
        kmrp_erf_close(erf); return KMRP_ERF_UNREAD;
    }
    return KMRP_ERF_READ;
}

#endif
