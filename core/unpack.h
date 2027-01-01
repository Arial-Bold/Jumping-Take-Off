// Opens a packed copy (.zip, .7z, .rar, .tar.*, .chd, ...) and writes what could be the game into a folder.
#ifndef UNPACK_H
#define UNPACK_H
#include <stdint.h>
enum { UN_OK, UN_NOTHING, UN_BAD, UN_SPACE };                     // something was written; nothing in it could be the game; can't be unpacked; not enough room (need: bytes)
int unpack(const char *path, const char *folder, uint64_t *need, volatile int *stop, void (*tell)(void *p, const char *name, int percent), void *p);
#endif
