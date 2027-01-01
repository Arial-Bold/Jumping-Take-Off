#include "music.h"
#include <stdlib.h>
#include <string.h>
static const short entry_[MUSIC_SONGS] = {1220,1221,1222,1223,1224,1225,1226,1227,1229,1231,1232,1234,1235,1236,1237,1238,1239,1240,1242,1243,1244, 60};
static const int32_t gain_[MUSIC_SONGS] = {                       // times 2^24
#include "gains.inc"
};
int music_entry(int song) { return entry_[song]; }
static unsigned be16(const uint8_t *p) { return (unsigned)p[0] << 8 | p[1]; }
static uint32_t be32(const uint8_t *p) { return (uint32_t)be16(p) << 16 | be16(p + 2); }
static void w16(uint8_t *p, unsigned v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void w32(uint8_t *p, uint32_t v) { w16(p, v >> 16); w16(p + 2, v & 65535); }
static int clip(int64_t x) { return x > 32767 ? 32767 : x < -32768 ? -32768 : (int)x; }
static int32_t down12(int32_t v) { return v >= 0 ? v >> 12 : -(int32_t)(((uint32_t)-v + 4095u) >> 12); }      // (v >> 12, rounding down, in so many words)
static int16_t *decode(const uint8_t *in, size_t n, uint32_t *count, uint32_t *rate) {
    if (n < 64 || in[0] != 0x80 || in[4] != 3 || in[5] != 18 || in[6] != 4 || in[7] != 2) return NULL;
    const uint32_t ns = be32(in + 12), blocks = (ns + 31) / 32; const size_t at = be16(in + 2) + 4u; *rate = be32(in + 8); *count = ns;
    if (*rate != 44100 && *rate != 32000) return NULL;
    if (ns > 60000000u || at + (size_t)blocks * 36 > n) return NULL;
    const int c1 = *rate == 44100 ? 7334 : 7034, c2 = *rate == 44100 ? -3283 : -3020;       // the filter of 500 Hz, times 4096
    int16_t *pcm = calloc((size_t)blocks * 64 + 1, 2); if (!pcm) return NULL; int p1[2] = {0}, p2[2] = {0};
    for (uint32_t b = 0; b < blocks; b++) for (int k = 0; k < 2; k++) {
        const uint8_t *f = in + at + (size_t)b * 36 + k * 18; const int sc = (int)be16(f); if (sc & 0x8000) { *count = b * 32; return pcm; }
        for (int j = 0; j < 32; j++) {
            int d = j & 1 ? f[2 + j / 2] & 15 : f[2 + j / 2] >> 4; if (d > 7) d -= 16;
            const int y = clip(d * sc + down12(c1 * p1[k] + c2 * p2[k])); p2[k] = p1[k]; p1[k] = y; pcm[((size_t)b * 32 + j) * 2 + k] = (int16_t)y;
        }
    }
    return pcm;
}
// the select screens' music in stereo, out of the Network menu's medley: see tools/music/select_loop.c of the game
enum { LOOP = 338176, LEN = 1350432, INTRO = 2609, PART = 1018292, FADE = 256 };
static int16_t *select_part(const int16_t *s, uint32_t n) {
    if (n < (uint32_t)PART + LEN) return NULL; int16_t *to = calloc(((size_t)LEN + 32) * 2, 2); if (!to) return NULL;
    for (int i = 0; i < LEN; i++) for (int k = 0; k < 2; k++) {
        const int a = i < LOOP ? INTRO + i : PART + i, left = i < LOOP ? LOOP - i : LEN - i; int v = s[a * 2 + k];
        if (left <= FADE) v = (v * left + s[(PART + LOOP - left) * 2 + k] * (FADE - left)) / FADE;
        to[i * 2 + k] = (int16_t)v;
    }
    return to;
}
static uint32_t seed;
static int32_t noise(void) { seed = seed * 1664525u + 1013904223u; return (int32_t)(seed >> 16); }                // 0 to 65535
// gain, 44.1 to 32 kHz (320 for 441) or as it is, and the last bit's rounding hidden in noise
static int16_t *convert(const int16_t *s, uint32_t n, uint32_t rate, int32_t gain, const int32_t *fir, uint32_t *count) {
    const uint32_t m = rate == 32000 ? n : (uint32_t)(((uint64_t)n * 320 + 440) / 441); int16_t *to = calloc(((size_t)m + 32) * 2, 2); if (!to) return NULL; *count = m;
    for (uint32_t i = 0; i < m; i++) {
        int64_t v[2] = {0, 0};
        if (rate == 32000) { v[0] = (int64_t)s[i * 2] << 24; v[1] = (int64_t)s[i * 2 + 1] << 24; }
        else {
            const uint64_t t = (uint64_t)i * 441; const int64_t c = (int64_t)(t / 320); const int32_t *h = fir + (t % 320) * FIR_TAPS;
            for (int j = 0; j < FIR_TAPS; j++) { const int64_t q = c - FIR_TAPS / 2 + 1 + j; if (q < 0 || q >= (int64_t)n) continue; v[0] += (int64_t)h[j] * s[q * 2]; v[1] += (int64_t)h[j] * s[q * 2 + 1]; }
        }
        for (int k = 0; k < 2; k++) {                             // sample * 2^24 * gain 2^24 -> sample * 2^16, in two steps that fit
            const int64_t x = (v[k] / 256 * gain) / (1 << 24), y = x + noise() - noise() + 32768;
            to[(size_t)i * 2 + k] = (int16_t)clip(y >= 0 ? y / 65536 : -((65535 - y) / 65536));
        }
    }
    return to;
}
static uint8_t *encode(const int16_t *pcm, uint32_t ns, uint32_t loop, size_t *out_n) {          // tools/music/adxenc.c of the game, without its floating point
    const int c1 = 7034, c2 = -3020; const uint32_t blocks = (ns + 31) / 32; const int hl = loop ? 0x40 : 0x24; const size_t size = (size_t)hl + (size_t)blocks * 36 + 18;
    uint8_t *o = calloc(size, 1); if (!o) return NULL;
    w16(o, 0x8000); w16(o + 2, (unsigned)hl - 4); o[4] = 3; o[5] = 18; o[6] = 4; o[7] = 2; w32(o + 8, 32000); w32(o + 12, ns); w16(o + 16, 500); o[18] = 3;
    if (loop) { w32(o + 0x14, 1); w32(o + 0x18, 1); w32(o + 0x1C, loop); w32(o + 0x20, (uint32_t)hl + loop / 32 * 36); w32(o + 0x24, ns); w32(o + 0x28, (uint32_t)hl + blocks * 36); }
    memcpy(o + hl - 6, "(c)CRI", 6); uint8_t *w = o + hl; int p1[2] = {0}, p2[2] = {0};
    for (uint32_t f = 0; f < blocks; f++) for (int k = 0; k < 2; k++, w += 18) {
        int x[32]; for (int j = 0; j < 32; j++) x[j] = pcm[((size_t)f * 32 + j) * 2 + k];
        int q1 = p1[k], q2 = p2[k], peak = 0; for (int j = 0; j < 32; j++) { const int e = abs(x[j] - down12(c1 * q1 + c2 * q2)); if (e > peak) peak = e; q2 = q1; q1 = x[j]; }
        int base = peak / 7; if (base < 1) base = 1; int64_t best = -1; int best_sc = base, b1 = 0, b2 = 0; int8_t bn[32] = {0};
        for (int sc = base > 4 ? base - base / 4 : 1; sc <= base + base / 2 + 2 && sc < 0x8000; sc += sc > 64 ? sc / 64 : 1) {
            int r1 = p1[k], r2 = p2[k], j; int64_t err = 0; int8_t nb[32];
            for (j = 0; j < 32; j++) {
                const int pr = down12(c1 * r1 + c2 * r2), d = x[j] - pr; int v = d >= 0 ? (2 * d + sc) / (2 * sc) : -((-2 * d + sc) / (2 * sc)); if (v > 7) v = 7; if (v < -8) v = -8;
                const int y = clip(v * sc + pr); err += (int64_t)(x[j] - y) * (x[j] - y); nb[j] = (int8_t)v; r2 = r1; r1 = y;
                if (best >= 0 && err >= best) break;
            }
            if (j == 32) { best = err; best_sc = sc; memcpy(bn, nb, 32); b1 = r1; b2 = r2; }
        }
        w16(w, (unsigned)best_sc); for (int j = 0; j < 16; j++) w[2 + j] = (uint8_t)((bn[2 * j] & 15) << 4 | (bn[2 * j + 1] & 15)); p1[k] = b1; p2[k] = b2;
    }
    w[0] = 0x80; w[1] = 1; w[3] = 14; *out_n = size; return o;
}
uint8_t *music_make(int song, const uint8_t *in, size_t n, const int32_t *fir, size_t *out_n) {
    uint32_t ns = 0, rate = 0, m = 0; int16_t *pcm = decode(in, n, &ns, &rate), *t; if (!pcm) return NULL; seed = (uint32_t)song + 1;
    if (song == 21) { t = select_part(pcm, ns); free(pcm); if (!(pcm = t)) return NULL; ns = LEN; }
    t = convert(pcm, ns, rate, gain_[song], fir, &m); free(pcm); if (!t) return NULL;
    uint8_t *o = encode(t, m, song == 21 ? LOOP : 0, out_n); free(t); return o;
}
