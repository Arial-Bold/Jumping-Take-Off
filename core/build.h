// What the builder does, without a window. content.bin is made by make/pack.py; its key comes from the two large files of the player's disc.
#ifndef BUILD_H
#define BUILD_H
#include <stdint.h>
enum { V_MAC_ARM, V_MAC_INTEL, V_LINUX, V_WINDOWS, VERSIONS };
typedef struct Builder Builder;
typedef struct {                                                  // told from the thread that builds
    int version;                                                  // the one being made, -1 before the first
    int line;                                                     // the line of the details this belongs to, counted from 0
    const char *what, *state;                                     // its two texts ("" while there is nothing to say yet)
    double part, all;                                             // 0 to 1: of this version, and of everything
} Progress;
typedef void (*Tell)(void *p, const Progress *now);
enum { JTO_OK, JTO_NOT_FOUND, JTO_OTHER, JTO_DAMAGED, JTO_SPACE, JTO_WRITE, JTO_READ, JTO_CONTENT, JTO_STOPPED, JTO_PACKED, JTO_CLOSED, JTO_ROOM };
Builder *jto_new(const char *content);                            // NULL: content.bin is missing or broken
void jto_free(Builder *b);
int jto_source(Builder *b, const char *path);                     // looks for the game there and checks that it is the right one
uint64_t jto_space(Builder *b, unsigned versions);                // bytes the checked versions (bits) need; only after jto_source
// bundles: the Mac versions become apps (on a Mac), otherwise zips. names gets what each version is called, in folder
int jto_build(Builder *b, unsigned versions, const char *folder, int bundles, Tell tell, void *p, volatile int *stop, char names[VERSIONS][128]);
const char *jto_why(Builder *b, int result);                      // why jto_source failed, with what it found
const char *jto_says(int result);                                 // an error in words
#endif
