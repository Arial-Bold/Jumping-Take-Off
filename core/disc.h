// A copy of the game's disc: a folder with its files (Preflight's, or any), a disc image of any kind that holds them whole, or propellerarena.dat.
#ifndef DISC_H
#define DISC_H
#include <stdint.h>
typedef struct Disc Disc;
typedef struct { int files, folders, closed, top_closed; char packed[200]; int pack; uint64_t need; } Seen;      // what was looked at; closed: folders that could not be opened; packed: an archive that could not be unpacked (pack: why, unpack.h; need: bytes)
typedef int (*Fits)(void *p, Disc *d);                            // is this copy the right one? otherwise the search goes on
Disc *disc_open(const char *path, Fits fits, void *p, Seen *says);        // a file, or a folder with the game anywhere in it. NULL: nothing that fits
extern void (*disc_tell)(void *p, const char *name, int percent); extern void *disc_tell_p;      // while a packed copy is being unpacked
extern volatile int disc_stop;                                    // 1: the program ends, stop searching
void disc_close(Disc *d);
int disc_find(Disc *d, const char *path, uint64_t *size);         // "/GAMEDATA.AFS": a number for disc_read, -1 if it is missing
int disc_read(Disc *d, int file, uint64_t at, void *to, uint64_t n);      // 0 is good
int disc_files(Disc *d);
#endif
