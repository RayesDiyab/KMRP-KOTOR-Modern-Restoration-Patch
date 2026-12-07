/* The KMRP Reverb map's maker (tools/build_reverb_map.py builds and runs it): every room of
 * every layout and every placeable model, measured from chitin.key's files by
 * macos/tools/kmrp-roomreverb.c, one line each to standard output.
 *   reverb_map CHITIN_KEY */
#include <stdio.h>

int KmrpReverbMapWrite(const char *key_path, FILE *out);

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: reverb_map CHITIN_KEY\n");
        return 2;
    }
    return KmrpReverbMapWrite(argv[1], stdout);
}
