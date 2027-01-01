#include "build.h"
#include "disc.h"
#include "music.h"
#include "sys.h"
#include "../third/monocypher.h"
#include "../third/zstd.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#ifndef VER
#error "VER comes from version.txt"
#endif
typedef struct { uint64_t size; uint8_t hash[32]; char *path; int disc; } Need;
typedef struct { char kind; int i; uint64_t at, n; } Op;
typedef struct { char kind; char *path, *to; int mode; uint64_t size; uint8_t hash[32]; uint32_t crc; Op *op; int ops; } Out;      // D folder, L link, O file
typedef struct { Out *o; int n; uint64_t size; } Version;
enum { KEPT = 4 };
struct Builder {
    FILE *f; uint64_t from; uint32_t block, blocks; uint64_t raw, base, *at; uint8_t salt[16], key[32]; int open;
    uint8_t *z, *got[KEPT]; int64_t is[KEPT]; unsigned turn;      // the last few blocks, unpacked
    char *man; Need *need; int needs; Version v[VERSIONS]; uint64_t fir; uint64_t song_size[MUSIC_SONGS]; uint8_t song_hash[MUSIC_SONGS][32]; uint8_t *song[MUSIC_SONGS];
    Disc *disc; int best; char why[400], worst[120]; int differ;
};
static uint32_t le32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint64_t le64(const uint8_t *p) { return le32(p) | (uint64_t)le32(p + 4) << 32; }
Builder *jto_new(const char *content) {
    Builder *b = calloc(1, sizeof *b); uint8_t h[48]; if (!b) return NULL; for (int i = 0; i < KEPT; i++) b->is[i] = -1;
    if (!(b->f = sys_open(content, "rb"))) goto bad;
    uint64_t end = sys_size(b->f); if (end > 64 && !sys_seek(b->f, end - 16) && fread(h, 1, 16, b->f) == 16 && !memcmp(h, "JTOTAIL1", 8)) { end -= 16; b->from = le64(h + 8); }      // (behind the program, in one file)
    if (sys_seek(b->f, b->from) || fread(h, 1, 48, b->f) != 48 || memcmp(h, "JTOLOCK1", 8)) goto bad;
    b->block = le32(h + 8); b->blocks = le32(h + 12); b->raw = le64(h + 16); b->base = le64(h + 24); memcpy(b->salt, h + 32, 16);
    if (b->block != 4u << 20 || !b->blocks || b->blocks > 100000 || b->raw > (uint64_t)b->block * b->blocks || !(b->at = calloc(b->blocks + 1u, 8))) goto bad;
    b->at[0] = b->from + 48 + 4ull * b->blocks;
    for (uint32_t i = 0; i < b->blocks; i++) { uint8_t n[4]; if (fread(n, 1, 4, b->f) != 4 || le32(n) < 16 || le32(n) > b->block + (1u << 20)) goto bad; b->at[i + 1] = b->at[i] + le32(n); }
    if (end != b->at[b->blocks] || !(b->z = malloc(b->block + (1u << 20)))) goto bad;
    return b;
bad: jto_free(b); return NULL;
}
static void lock(Builder *b) {
    for (int k = 0; k < VERSIONS; k++) { for (int i = 0; i < b->v[k].n; i++) free(b->v[k].o[i].op); free(b->v[k].o); } memset(b->v, 0, sizeof b->v);
    for (int i = 0; i < MUSIC_SONGS; i++) { free(b->song[i]); b->song[i] = NULL; } for (int i = 0; i < KEPT; i++) { free(b->got[i]); b->got[i] = NULL; b->is[i] = -1; }
    free(b->need); b->need = NULL; b->needs = 0; free(b->man); b->man = NULL; disc_close(b->disc); b->disc = NULL; b->open = 0; crypto_wipe(b->key, 32);
}
void jto_free(Builder *b) { if (!b) return; lock(b); if (b->f) fclose(b->f); free(b->at); free(b->z); free(b); }
static const uint8_t *blk(Builder *b, uint64_t i, size_t *n) {      // one block of the store, checked and unpacked
    *n = (size_t)(i + 1 == b->blocks ? b->raw - i * b->block : b->block); for (int k = 0; k < KEPT; k++) if (b->is[k] == (int64_t)i) return b->got[k];
    const int k = (int)(b->turn++ % KEPT); if (!b->got[k] && !(b->got[k] = malloc(b->block))) return NULL; b->is[k] = -1;
    const size_t m = (size_t)(b->at[i + 1] - b->at[i]); uint8_t no[24]; memcpy(no, b->salt, 16); for (int j = 0; j < 8; j++) no[16 + j] = (uint8_t)(i >> 8 * j);
    if (sys_seek(b->f, b->at[i]) || fread(b->z, 1, m, b->f) != m || crypto_aead_unlock(b->z + 16, b->z, b->key, no, NULL, 0, b->z + 16, m - 16)) return NULL;
    if (ZSTD_decompress(b->got[k], b->block, b->z + 16, m - 16) != *n) return NULL; b->is[k] = (int64_t)i; return b->got[k];
}
static int raw(Builder *b, uint64_t at, uint8_t *to, uint64_t n) {
    while (n) { size_t have; if (at >= b->raw) return -1; const uint8_t *p = blk(b, at / b->block, &have); const size_t o = (size_t)(at % b->block); if (!p || o >= have) return -1; uint64_t m = have - o; if (m > n) m = n; memcpy(to, p + o, (size_t)m); to += m; at += m; n -= m; }
    return 0;
}
static int hex(const char *s, uint8_t *to) { for (int i = 0; i < 32; i++) { unsigned v; if (sscanf(s + 2 * i, "%2x", &v) != 1) return -1; to[i] = (uint8_t)v; } return 0; }
static int manifest(Builder *b) {                                 // the lines that make/pack.py wrote
    uint8_t h[16]; if (raw(b, 0, h, 16) || memcmp(h, "JTOSTORE", 8)) return -1; const uint64_t n = le64(h + 8); if (n > 64u << 20 || !(b->man = malloc((size_t)n + 1)) || raw(b, 16, (uint8_t *)b->man, n)) return -1;
    b->man[n] = 0; int songs = 0, left = 0; Version *v = NULL; Out *o = NULL; int room = 0; int skip = 0;
    for (char *l = b->man, *e; *l; l = e + 1) {
        if (!(e = strchr(l, '\n'))) return -1; *e = 0; unsigned long long x, y, z; char s[65]; int at = 0, i, m, c; unsigned crc;
        if (left) { if (sscanf(l + 1, "%d %llu %llu", &i, &x, &y) != 3) return -1; o->op[o->ops - left] = (Op){*l, i, x, y}; left--; continue; }
        if (*l == 'P') skip = !strncmp(l, "P wf", 4);                   // the installed Windows files: only for games that update themselves
        if (skip) continue;
        switch (*l) {
        case 'F': if (sscanf(l, "F %llu %64s %n", &x, s, &at) != 2 || !at) return -1; { Need *q = realloc(b->need, (size_t)(b->needs + 1) * sizeof *q); if (!q) return -1; b->need = q; q += b->needs++; q->size = x; q->path = l + at; q->disc = -1; if (hex(s, q->hash)) return -1; } break;
        case 'R': if (sscanf(l, "R %llu", &x) != 1) return -1; b->fir = x; break;
        case 'M': if (songs == MUSIC_SONGS || sscanf(l, "M %llu %64s", &x, s) != 2 || hex(s, b->song_hash[songs])) return -1; b->song_size[songs++] = x; break;
        case 'P': v = b->v + (l[2] == 'a' ? V_MAC_ARM : l[2] == 'i' ? V_MAC_INTEL : l[2] == 'l' ? V_LINUX : V_WINDOWS); room = 0; break;
        case 'D': case 'L': case 'O':
            if (!v) return -1; if (v->n == room) { Out *q = realloc(v->o, (size_t)(room + 64) * sizeof *q); if (!q) return -1; v->o = q; room += 64; } o = v->o + v->n++; memset(o, 0, sizeof *o); o->kind = *l;
            if (*l == 'D') o->path = l + 2; else if (*l == 'L') { o->to = l + 2; if (!(o->path = strchr(l, '\t'))) return -1; *o->path++ = 0; }
            else { if (sscanf(l, "O %o %llu %64s %x %d %n", (unsigned *)&m, &z, s, &crc, &c, &at) != 5 || !at || hex(s, o->hash) || c < 0 || c > 1000000) return -1; o->mode = m; o->size = z; o->crc = crc; o->path = l + at; o->ops = left = c; if (c && !(o->op = calloc((size_t)c, sizeof *o->op))) return -1; v->size += z; }
            break;
        default: return -1;
        }
    }
    return songs == MUSIC_SONGS && !left ? 0 : -1;
}
static int hash_file(Builder *b, int i, uint64_t n, uint8_t out[32], volatile int *stop) {
    const size_t B = 1 << 20; uint8_t *t = malloc(B); if (!t) return -1; crypto_blake2b_ctx c; crypto_blake2b_init(&c, 32); int bad = 0;
    for (uint64_t at = 0; at < n && !bad; at += B) { const size_t m = (size_t)(n - at < B ? n - at : B); bad = (stop && *stop) || disc_read(b->disc, i, at, t, m); if (!bad) crypto_blake2b_update(&c, t, m); }
    crypto_blake2b_final(&c, out); free(t); return bad;
}
static int note(Builder *b, int r) { static const int rank[] = {[JTO_READ] = 1, [JTO_OTHER] = 2, [JTO_DAMAGED] = 3, [JTO_CONTENT] = 4}; if (rank[r] > (b->best ? rank[b->best] : 0)) b->best = r; lock(b); return 0; }
static int fits(void *p, Disc *d) {                               // the copy opens the store and has every file
    Builder *b = p; lock(b); b->disc = d; uint8_t h[64]; uint64_t n; static const char *const two[] = {"/GAMEDATA.AFS", "/ADXSOUND.AFS"}; size_t have; int r = JTO_OK;
    for (int i = 0; i < 2 && !r; i++) { const int k = disc_find(d, two[i], &n); if (hash_file(b, k, n, h + 32 * i, &disc_stop)) r = JTO_READ; }
    if (!r) { crypto_blake2b_ctx c; crypto_blake2b_init(&c, 32); crypto_blake2b_update(&c, (const uint8_t *)"Jumping Take Off " "1", 18); crypto_blake2b_update(&c, h, 64); crypto_blake2b_final(&c, b->key); if (!blk(b, 0, &have)) r = JTO_OTHER; else if (manifest(b)) r = JTO_CONTENT; }
    int bad = 0; const char *first = ""; for (int i = 0; i < b->needs && !r; i++) { b->need[i].disc = disc_find(d, b->need[i].path, &n); if ((b->need[i].disc < 0 || n != b->need[i].size) && !bad++) first = b->need[i].path + 1; }
    if (bad) { r = JTO_DAMAGED; if (!b->differ || bad < b->differ) { b->differ = bad; snprintf(b->worst, sizeof b->worst, "%s", first); } } b->disc = r ? NULL : d; return r ? note(b, r) : 1;      // (the search closes what doesn't fit)
}
int jto_source(Builder *b, const char *path) {
    lock(b); b->best = b->differ = 0; b->why[0] = 0; Seen s; Disc *d = disc_open(path, fits, b, &s); if (d) { b->open = 1; return JTO_OK; }
    int r = b->best ? b->best : s.packed[0] ? s.pack == 3 ? JTO_ROOM : JTO_PACKED : s.top_closed ? JTO_CLOSED : JTO_NOT_FOUND;
    if (r == JTO_DAMAGED) snprintf(b->why, sizeof b->why, b->differ == 1 ? "One file in this copy is missing or differs from the original disc: %.60s" : "%.60s and %d other files in this copy are missing or differ from the original disc.", b->worst, b->differ - 1);
    else if (r == JTO_PACKED) snprintf(b->why, sizeof b->why, "%.70s could not be unpacked. Unpack it yourself, then add the folder.", s.packed);
    else if (r == JTO_ROOM) snprintf(b->why, sizeof b->why, "Unpacking %.60s needs about %.1f GB of free space on this computer.", s.packed, (double)s.need / 1e9 + .1);
    else if (r == JTO_NOT_FOUND && s.folders) snprintf(b->why, sizeof b->why, "Propeller Arena was not found in there (%d file%s in %d folder%s).", s.files, s.files == 1 ? "" : "s", s.folders, s.folders == 1 ? "" : "s");
    return r;
}
const char *jto_why(Builder *b, int r) { return b && b->why[0] ? b->why : jto_says(r); }
uint64_t jto_space(Builder *b, unsigned w) { uint64_t s = 0; for (int i = 0; i < VERSIONS; i++) if (w >> i & 1) s += b->v[i].size + (4u << 20); return s; }

typedef struct { Builder *b; Tell tell; void *p; volatile int *stop; Progress now; char what[160], state[64]; double before, share; } Job;
static void say(Job *j, const char *what, const char *state, ...) {          // what: a new line of the details; otherwise the newest one's state
    if (what) { j->now.line++; snprintf(j->what, sizeof j->what, "%s", what); } va_list a; va_start(a, state); vsnprintf(j->state, sizeof j->state, state, a); va_end(a);
    j->now.what = j->what; j->now.state = j->state; if (j->tell) j->tell(j->p, &j->now);
}
static void part(Job *j, double x) { j->now.part = x; j->now.all = j->before + j->share * x; }

typedef struct { Builder *b; uint8_t *in[MUSIC_SONGS]; size_t n[MUSIC_SONGS]; int32_t *fir; volatile int next, ready, bad; volatile int *stop; } Band;
static void player(void *p) {
    Band *g = p; int i;
    while ((i = sys_next(&g->next)) < MUSIC_SONGS) {
        if (*g->stop || g->bad) break; size_t n = 0; uint8_t h[32], *o = music_make(i, g->in[i], g->n[i], g->fir, &n);
        if (o) crypto_blake2b(h, 32, o, n); if (!o || n != g->b->song_size[i] || memcmp(h, g->b->song_hash[i], 32)) { free(o); g->bad = 1; break; }
        g->b->song[i] = o; sys_next(&g->ready);
    }
}
static void nap(void);
#ifdef _WIN32
#include <windows.h>
static void nap(void) { Sleep(50); }
#else
#include <time.h>
static void nap(void) { nanosleep(&(struct timespec){0, 50000000}, NULL); }
#endif
static int music(Job *j) {
    Builder *b = j->b; if (b->song[0]) { say(j, "Remixing the songs to one loudness", "%d songs", MUSIC_SONGS); return JTO_OK; }
    Band g = {.b = b, .stop = j->stop}; uint64_t size; int r = JTO_READ; const int f = disc_find(b->disc, "/ADXSOUND.AFS", &size); uint8_t e[8]; sys_thread *t[8] = {0}; say(j, "Remixing the songs to one loudness", "");
    for (int i = 0; i < MUSIC_SONGS; i++) { if (disc_read(b->disc, f, 8 + 8ull * (unsigned)music_entry(i), e, 8) || (g.n[i] = le32(e + 4)) > 64u << 20 || !(g.in[i] = malloc(g.n[i] + 1)) || disc_read(b->disc, f, le32(e), g.in[i], g.n[i])) goto out; }
    uint8_t *q = malloc(FIR_STEPS * FIR_TAPS * 4); g.fir = malloc(FIR_STEPS * FIR_TAPS * sizeof *g.fir); if (!q || !g.fir || raw(b, b->base + b->fir, q, FIR_STEPS * FIR_TAPS * 4)) { free(q); r = JTO_CONTENT; goto out; }
    for (int i = 0; i < FIR_STEPS * FIR_TAPS; i++) g.fir[i] = (int32_t)le32(q + 4 * i); free(q);
    int n = sys_cores(); if (n > 8) n = 8; for (int i = 0; i < n; i++) t[i] = sys_start(player, &g); if (!t[0]) player(&g);
    for (int last = -1; g.ready < MUSIC_SONGS && !g.bad && !*j->stop; nap()) if (g.ready != last) { last = g.ready; part(j, .15 + .85 * last / MUSIC_SONGS); say(j, NULL, "%d of %d", last, MUSIC_SONGS); }
    for (int i = 0; i < n; i++) sys_join(t[i]);
    r = *j->stop ? JTO_STOPPED : g.bad ? JTO_DAMAGED : JTO_OK; if (!r) say(j, NULL, "%d songs", MUSIC_SONGS);
out: for (int i = 0; i < MUSIC_SONGS; i++) { free(g.in[i]); if (r) { free(b->song[i]); b->song[i] = NULL; } } free(g.fir); return r;
}
static int fetch(Builder *b, const Op *o, uint64_t at, uint8_t *to, size_t n) {
    switch (o->kind) {
    case 'Z': memset(to, 0, n); return 0;
    case 'S': return raw(b, b->base + o->at + at, to, n) ? JTO_CONTENT : 0;
    case 'M': if (o->i < 0 || o->i >= MUSIC_SONGS || o->at + at + n > b->song_size[o->i]) return JTO_CONTENT; memcpy(to, b->song[o->i] + o->at + at, n); return 0;
    case 'F': return o->i < 0 || o->i >= b->needs ? JTO_CONTENT : disc_read(b->disc, b->need[o->i].disc, o->at + at, to, n) ? JTO_READ : 0;
    }
    return JTO_CONTENT;
}
static int put(Job *j, const Out *o, FILE *f, uint64_t *done, uint64_t total) {          // one finished file, checked as it is made
    const size_t B = 1 << 20; uint8_t *t = malloc(B), h[32]; int r = t ? 0 : JTO_WRITE, last = -1; crypto_blake2b_ctx c; crypto_blake2b_init(&c, 32);
    for (int k = 0; k < o->ops && !r; k++) for (uint64_t at = 0; at < o->op[k].n && !r;) {
        const size_t m = (size_t)(o->op[k].n - at < B ? o->op[k].n - at : B); if (*j->stop) { r = JTO_STOPPED; break; }
        if ((r = fetch(j->b, o->op + k, at, t, m))) break; crypto_blake2b_update(&c, t, m); if (fwrite(t, 1, m, f) != m) { r = JTO_WRITE; break; }
        at += m; *done += m; const int pc = (int)(*done * 100 / total); if (pc != last) { last = pc; part(j, .8 * (double)*done / (double)total); say(j, NULL, "%d%%", pc); }
    }
    crypto_blake2b_final(&c, h); free(t); return r ? r : memcmp(h, o->hash, 32) ? JTO_DAMAGED : 0;
}
static int again(Job *j, FILE *f, uint64_t at, uint64_t n, const uint8_t want[32], uint64_t *done, uint64_t total) {      // what is on the disk now is read back
    const size_t B = 1 << 20; uint8_t *t = malloc(B), h[32]; int r = !t || sys_seek(f, at) ? JTO_WRITE : 0; crypto_blake2b_ctx c; crypto_blake2b_init(&c, 32);
    while (n && !r) { const size_t m = (size_t)(n < B ? n : B); if (*j->stop) r = JTO_STOPPED; else if (fread(t, 1, m, f) != m) r = JTO_WRITE; else { crypto_blake2b_update(&c, t, m); n -= m; *done += m; part(j, .8 + .2 * (double)*done / (double)total); } }
    crypto_blake2b_final(&c, h); free(t); return r ? r : memcmp(h, want, 32) ? JTO_WRITE : 0;
}
// a zip that keeps what a Mac app needs (which files are programs, and links); nothing in it is packed smaller
static void le(uint8_t **p, uint64_t v, int n) { while (n--) { *(*p)++ = (uint8_t)v; v >>= 8; } }
static uint32_t crc32_(const char *s) { uint32_t c = ~0u; for (; *s; s++) { c ^= (uint8_t)*s; for (int i = 0; i < 8; i++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); } return ~c; }
static int zip_head(FILE *f, int end, const Out *o, const char *top, uint32_t at) {
    uint8_t h[64], *p = h; char name[1200]; snprintf(name, sizeof name, "%s/%s%s", top, o->path, o->kind == 'D' ? "/" : ""); const size_t n = strlen(name); const uint64_t size = o->kind == 'O' ? o->size : o->kind == 'L' ? strlen(o->to) : 0; const uint32_t crc = o->kind == 'O' ? o->crc : o->kind == 'L' ? crc32_(o->to) : 0;
    le(&p, end ? 0x02014B50 : 0x04034B50, 4); if (end) le(&p, 3 << 8 | 20, 2); le(&p, 20, 2); le(&p, 0x800, 2); le(&p, 0, 2); le(&p, 0, 2); le(&p, (2027 - 1980) << 9 | 1 << 5 | 1, 2); le(&p, crc, 4); le(&p, size, 4); le(&p, size, 4); le(&p, n, 2); le(&p, 0, 2);
    if (end) { le(&p, 0, 2); le(&p, 0, 2); le(&p, 0, 2); le(&p, (uint64_t)(o->kind == 'D' ? 040755 : o->kind == 'L' ? 0120755 : 0100000 | o->mode) << 16 | (o->kind == 'D' ? 16 : 0), 4); le(&p, at, 4); }
    return fwrite(h, 1, (size_t)(p - h), f) != (size_t)(p - h) || fwrite(name, 1, n, f) != n ? JTO_WRITE : 0;
}
static int zip(Job *j, const Version *v, const char *path) {
    FILE *f = sys_open(path, "wb+"); if (!f) return JTO_WRITE; static const char top[] = "Propeller Arena"; int r = 0; uint64_t done = 0; uint32_t *at = calloc((size_t)v->n + 1, 4), *data = calloc((size_t)v->n + 1, 4); uint64_t pos = 0; if (!at || !data) r = JTO_WRITE;
    for (int i = 0; i < v->n && !r; i++) { const Out *o = v->o + i; at[i] = (uint32_t)pos; r = zip_head(f, 0, o, top, 0); pos += 30 + strlen(top) + 1 + strlen(o->path) + (o->kind == 'D'); data[i] = (uint32_t)pos; if (r) break; if (o->kind == 'O') { r = put(j, o, f, &done, v->size); pos += o->size; } else if (o->kind == 'L') { const size_t n = strlen(o->to); if (fwrite(o->to, 1, n, f) != n) r = JTO_WRITE; pos += n; } }
    const uint32_t dir = (uint32_t)pos; for (int i = 0; i < v->n && !r; i++) { r = zip_head(f, 1, v->o + i, top, at[i]); pos += 46 + strlen(top) + 1 + strlen(v->o[i].path) + (v->o[i].kind == 'D'); }
    uint8_t h[22], *p = h; le(&p, 0x06054B50, 4); le(&p, 0, 4); le(&p, (uint64_t)v->n, 2); le(&p, (uint64_t)v->n, 2); le(&p, pos - dir, 4); le(&p, dir, 4); le(&p, 0, 2); if (!r && (fwrite(h, 1, 22, f) != 22 || fflush(f))) r = JTO_WRITE;
    if (!r) { say(j, NULL, "done"); say(j, "Checking the finished app", ""); } done = 0; for (int i = 0; i < v->n && !r; i++) if (v->o[i].kind == 'O') r = again(j, f, data[i], v->o[i].size, v->o[i].hash, &done, v->size);
    free(at); free(data); if (fclose(f) && !r) r = JTO_WRITE; return r;
}
static int loose(Job *j, const Out *o, const char *path, uint64_t *done, uint64_t total) { FILE *f = sys_open(path, "wb"); if (!f) return JTO_WRITE; int r = put(j, o, f, done, total); if (fclose(f) && !r) r = JTO_WRITE; if (!r) sys_mode(path, o->mode); return r; }
static int back(Job *j, const Out *o, const char *path, uint64_t *done, uint64_t total) { FILE *f = sys_open(path, "rb"); if (!f) return JTO_WRITE; const int r = again(j, f, 0, o->size, o->hash, done, total); fclose(f); return r; }
static void drop(const Version *v, const char *top) { char p[8192]; for (int i = v->n - 1; i >= 0; i--) { snprintf(p, sizeof p, "%s/%s", top, v->o[i].path); sys_delete(p); } sys_delete(top); }
static int spare(const char *folder, const char *stem, const char *end, char name[128]) {          // a name that nothing has yet, as the Finder does it
    char p[8192]; for (int i = 1; i < 1000; i++) { if (i == 1) snprintf(name, 128, "%s%s", stem, end); else snprintf(name, 128, "%s %d%s", stem, i, end); snprintf(p, sizeof p, "%s/%s", folder, name); if (!sys_exists(p)) return 0; } return JTO_WRITE;
}
static int move(const char *from, const char *folder, const char *stem, const char *end, char name[128]) { char p[8192]; int r = spare(folder, stem, end, name); if (r) return r; snprintf(p, sizeof p, "%s/%s", folder, name); return sys_rename(from, p) ? JTO_WRITE : 0; }
static int version(Job *j, int k, const char *folder, int bundles, char name[128]) {
    static const char *const label[] = {"Mac (Apple Silicon)", "Mac (Intel)", "Linux", "Windows"}; const Version *v = j->b->v + k; char line[160], tmp[4096], p[8192], t[128]; const int mac = k < V_LINUX; int r = 0; uint64_t done = 0;
    snprintf(line, sizeof line, "Putting together %s", label[k]); say(j, line, ""); if (spare(folder, "Jumping Take Off is building", "", t)) return JTO_WRITE; snprintf(tmp, sizeof tmp, "%s/%s", folder, t);
    if (mac && bundles) {                                         // the app itself, in a folder that disappears at the end
        if (sys_mkdir(tmp)) return JTO_WRITE;
        for (int i = 0; i < v->n && !r; i++) { const Out *o = v->o + i; snprintf(p, sizeof p, "%s/%s", tmp, o->path); r = o->kind == 'D' ? (sys_mkdir(p) ? JTO_WRITE : 0) : o->kind == 'L' ? (sys_link(o->to, p) ? JTO_WRITE : 0) : loose(j, o, p, &done, v->size); }
        if (!r) { say(j, NULL, "done"); say(j, "Checking the finished app", ""); } done = 0; for (int i = 0; i < v->n && !r; i++) if (v->o[i].kind == 'O') { snprintf(p, sizeof p, "%s/%s", tmp, v->o[i].path); r = back(j, v->o + i, p, &done, v->size); }
        if (!r) { snprintf(p, sizeof p, "%s/Propeller Arena.app", tmp); r = move(p, folder, k ? "Propeller Arena (Intel)" : "Propeller Arena", ".app", name); }
        if (!r) { snprintf(p, sizeof p, "%s/READ ME FIRST.txt", tmp); r = move(p, folder, k ? "READ ME FIRST, Mac (Intel)" : "READ ME FIRST, Mac (Apple Silicon)", ".txt", t); }
        drop(v, tmp);
    } else {
        if (mac) r = zip(j, v, tmp);
        else { r = loose(j, v->o, tmp, &done, v->size); if (!r) { say(j, NULL, "done"); say(j, k == V_WINDOWS ? "Checking the finished installer" : "Checking the finished app", ""); done = 0; r = back(j, v->o, tmp, &done, v->size); } }
        // the version is in the names of what is only opened once; the game itself (app, AppImage) has none, because it updates itself
        if (!r) r = move(tmp, folder, k == V_MAC_ARM ? "Propeller Arena " VER " Mac (Apple Silicon)" : k == V_MAC_INTEL ? "Propeller Arena " VER " Mac (Intel)" : k == V_LINUX ? "Propeller Arena" : "Propeller Arena " VER " Setup", mac ? ".zip" : k == V_LINUX ? ".AppImage" : ".exe", name);
        if (r) sys_delete(tmp);
    }
    if (!r) { part(j, 1); say(j, NULL, "OK"); } return r;
}
static int added(Job *j) {                                          // everything the builder brings along is unpacked once and checked, before anything is written
    Builder *b = j->b; size_t n; say(j, "Preparing the restored art, new planes and pilots", "");
    for (uint32_t i = 0; i < b->blocks; i++) { if (*j->stop) return JTO_STOPPED; if (!blk(b, i, &n)) return JTO_CONTENT; say(j, NULL, "%d%%", (int)((i + 1) * 100ull / b->blocks)); }
    say(j, NULL, "done"); return JTO_OK;
}
static int path_make(const char *folder) {                       // with the folders above it
    char p[4096]; if (sys_exists(folder) == 2) return 0; snprintf(p, sizeof p, "%s", folder); for (char *c = p + 1; *c; c++) if ((*c == '/' || *c == '\\') && c[-1] != ':') { const char k = *c; *c = 0; if (!sys_exists(p)) sys_mkdir(p); *c = k; }
    return sys_mkdir(p) || sys_exists(p) != 2 ? -1 : 0;
}
int jto_build(Builder *b, unsigned w, const char *folder, int bundles, Tell tell, void *p, volatile int *stop, char names[VERSIONS][128]) {
    w &= (1u << VERSIONS) - 1; if (!b->open || !w) return JTO_NOT_FOUND; Job j = {.b = b, .tell = tell, .p = p, .stop = stop, .share = .25}; j.now.version = -1; j.now.line = -1; int r, count = 0, k = 0; uint64_t bytes = 0, all = 0;
    for (int i = 0; i < VERSIONS; i++) { names[i][0] = 0; count += w >> i & 1; }
    if (path_make(folder)) return JTO_WRITE; if (sys_free(folder) < jto_space(b, w)) return JTO_SPACE;
    say(&j, "Reading the disc's files", "%d files", b->needs); say(&j, "Checking every file against the original", ""); for (int i = 0; i < b->needs; i++) all += b->need[i].size;
    for (int i = 0; i < b->needs; i++) { uint8_t h[32]; if (hash_file(b, b->need[i].disc, b->need[i].size, h, stop)) return *stop ? JTO_STOPPED : JTO_READ; if (memcmp(h, b->need[i].hash, 32)) return JTO_DAMAGED; bytes += b->need[i].size; part(&j, .15 * (double)bytes / (double)all); say(&j, NULL, "%d of %d", i + 1, b->needs); }
    say(&j, NULL, "all match"); if ((r = music(&j)) || (r = added(&j))) return r; j.share = .75 / count;
    for (int i = 0; i < VERSIONS; i++) if (w >> i & 1) { j.before = .25 + j.share * k++; j.now.version = i; part(&j, 0); if ((r = version(&j, i, folder, bundles, names[i]))) return r; }
    return JTO_OK;
}
const char *jto_says(int r) {
    switch (r) {
    case JTO_OK: return ""; case JTO_NOT_FOUND: return "Propeller Arena was not found in there."; case JTO_OTHER: return "This is another version of Propeller Arena than the one the builder needs.";
    case JTO_DAMAGED: return "Some files in this copy are missing or differ from the original disc."; case JTO_SPACE: return "There is not enough free space in that folder."; case JTO_WRITE: return "The files could not be written to that folder.";
    case JTO_READ: return "Your copy of the game could not be read."; case JTO_PACKED: return "This copy could not be unpacked. Unpack it yourself, then add the folder."; case JTO_ROOM: return "There is not enough free space to unpack this copy."; case JTO_CLOSED: return "The builder isn't allowed to open that. Check its access to files and folders in your system's settings."; case JTO_CONTENT: return "The builder's own files are damaged. Please download it again."; case JTO_STOPPED: return "Stopped. Nothing unfinished was left behind.";
    }
    return "";
}
