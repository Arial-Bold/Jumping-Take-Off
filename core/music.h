// The stereo songs of the disc as the game plays them: every one at the same loudness, with one fixed gain and nothing compressed, at 32 kHz.
// Whole numbers only, so that every computer makes the same bytes.
#ifndef MUSIC_H
#define MUSIC_H
#include <stddef.h>
#include <stdint.h>
#define MUSIC_SONGS 22
#define FIR_TAPS 192
#define FIR_STEPS 320
int music_entry(int song);                                        // 0 to 21: which piece of ADXSOUND.AFS it is made from
// in: the piece as on the disc. fir: FIR_STEPS * FIR_TAPS numbers from make/fir.py. Gives the finished .adx (free it), NULL if the piece isn't what it should be
uint8_t *music_make(int song, const uint8_t *in, size_t n, const int32_t *fir, size_t *out_n);
#endif
