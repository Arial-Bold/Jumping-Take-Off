#include "disc.h"
#include "sys.h"
#include "unpack.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#define PATHS 4096
volatile int disc_stop; void (*disc_tell)(void *p, const char *name, int percent); void *disc_tell_p;
typedef struct { char *name; uint64_t size; uint32_t lba; } Entry;
typedef struct { uint32_t lba, n, at; } Run;
struct Disc {
    Entry *e; int n, room; char root[PATHS];                      // root: a folder, otherwise img
    FILE *img; int ss; int64_t zero; uint32_t runs; Run *run;     // ss: bytes from sector to sector; zero: where sector 0 would be; runs: propellerarena.dat
    uint64_t img_size; FILE *f; int f_is; char *temp;             // temp: the folder this copy was unpacked into, deleted with it
};
static uint32_t le32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int same(const char *a, const char *b) {                   // no matter how it is written; "NEED_GZ." can't keep its dot on Windows
    for (; *a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b); a++, b++) ;
    if (*a == '.' && !a[1]) a++; if (*b == '.' && !b[1]) b++; return !*a && !*b;
}
static int add(Disc *d, const char *name, uint64_t size, uint32_t lba) {
    if (d->n == d->room) { Entry *e = realloc(d->e, (size_t)(d->room + 256) * sizeof *e); if (!e) return -1; d->e = e; d->room += 256; }
    char *s = malloc(strlen(name) + 1); if (!s) return -1; strcpy(s, name); d->e[d->n++] = (Entry){s, size, lba}; return 0;
}
static int get(FILE *f, uint64_t at, void *to, size_t n) { return sys_seek(f, at) || fread(to, 1, n, f) != n ? -1 : 0; }
static int sectors(Disc *d, uint64_t lba, uint32_t off, uint8_t *to, uint64_t n) {
    if (d->run) {
        while (n) {
            uint32_t k = 0; lba += off / 2048; off %= 2048; while (k < d->runs && !(d->run[k].lba <= lba && lba < (uint64_t)d->run[k].lba + d->run[k].n)) k++; if (k == d->runs) return -1;
            uint64_t m = ((uint64_t)d->run[k].lba + d->run[k].n - lba) * 2048 - off; if (m > n) m = n; if (m > 1 << 20) m = 1 << 20;
            if (get(d->img, d->run[k].at + (lba - d->run[k].lba) * 2048 + off, to, (size_t)m)) return -1; to += m; n -= m; off += (uint32_t)m;
        }
        return 0;
    }
    lba += off / 2048; off %= 2048; const int64_t at = d->zero + (int64_t)(lba * (uint64_t)d->ss); if (at < 0) return -1;
    if (d->ss == 2048) return get(d->img, (uint64_t)at + off, to, (size_t)n);
    uint8_t b[2448 * 32]; uint64_t p = (uint64_t)at;
    while (n) {
        uint64_t k = (off + n + 2047) / 2048; if (k > 32) k = 32; const size_t want = (size_t)((k - 1) * (uint64_t)d->ss + 2048);
        if (get(d->img, p, b, want)) return -1;
        for (uint64_t i = 0; i < k && n; i++) { uint64_t m = 2048 - off; if (m > n) m = n; memcpy(to, b + i * (uint64_t)d->ss + off, (size_t)m); to += m; n -= m; off = 0; }
        p += k * (uint64_t)d->ss;
    }
    return 0;
}
static int walk(Disc *d, uint32_t lba, uint32_t size, const char *path, int deep) {
    if (deep > 12 || size > 4u << 20 || !size) return -1; uint8_t *b = malloc(size); if (!b) return -1; if (sectors(d, lba, 0, b, size)) { free(b); return -1; }
    for (uint32_t o = 0; o + 33 < size;) {
        const unsigned n = b[o], nl = b[o + 32]; if (!n) { o = (o / 2048 + 1) * 2048; continue; } if (n < 34 || o + n > size || 33 + nl > n) break;
        if (!(nl == 1 && b[o + 33] < 2)) {
            char p[1024]; const size_t l = strlen(path); if (l + nl + 2 > sizeof p) break; memcpy(p, path, l); p[l] = '/'; memcpy(p + l + 1, b + o + 33, nl); p[l + 1 + nl] = 0;
            char *v = strchr(p + l, ';'); if (v) *v = 0;
            if (b[o + 25] & 2) walk(d, le32(b + o + 2), le32(b + o + 10), p, deep + 1); else if (d->n < 20000) add(d, p, le32(b + o + 10), le32(b + o + 2));
        }
        o += n;
    }
    free(b); return 0;
}
static void forget(Disc *d) { for (int i = 0; i < d->n; i++) free(d->e[i].name); d->n = 0; }
static int good(Disc *d) { uint64_t s; return disc_find(d, "/GAMEDATA.AFS", &s) >= 0 && disc_find(d, "/ADXSOUND.AFS", &s) >= 0; }
// No list of tracks is needed (every kind of image has its own): the disc's directory says by its own sector number where sector 0 would be
static int try_at(Disc *d, uint64_t pvd) {
    uint8_t v[2048], n[8]; static const int size[] = {2048, 2352, 2336, 2448}; if (get(d->img, pvd, v, sizeof v)) return 0; const uint32_t root = le32(v + 158), len = le32(v + 166);
    for (int s = 0; s < 4; s++) {
        d->ss = size[s]; if (get(d->img, pvd + (uint64_t)d->ss, n, 8) || memcmp(n + 1, "CD001", 5)) continue;
        uint8_t *b = malloc((size_t)d->ss * 512); if (!b) return 0;
        for (uint64_t i = 0; i < 20000; i += 512) {               // (the directory comes soon after the volume's own sectors)
            if (sys_seek(d->img, pvd + i * (uint64_t)d->ss)) break; const size_t got = fread(b, 1, (size_t)d->ss * 512, d->img); int done = 1;
            for (size_t k = 0; (k * (size_t)d->ss) + 40 <= got; k++) {
                const uint8_t *r = b + k * (size_t)d->ss; done = 0; if (r[0] < 34 || le32(r + 2) != root || le32(r + 10) != len || r[32] != 1 || r[33]) continue;
                d->zero = (int64_t)pvd + ((int64_t)(i + k) - (int64_t)root) * d->ss; forget(d); if (!walk(d, root, len, "", 0) && good(d)) { free(b); return 1; }
            }
            if (done) break;
        }
        free(b);
    }
    return 0;
}
static int image(Disc *d, const char *path, uint64_t far) {       // far: how much of the file to search for the start of the disc

    d->img = sys_open(path, "rb"); if (!d->img) return 0; d->img_size = sys_size(d->img); uint8_t h[64];
    if (!get(d->img, 0, h, 64) && !memcmp(h, "PADATA1", 8)) {
        d->runs = le32(h + 16); const uint32_t ix = le32(h + 20); uint8_t v[2048];
        if (d->runs && d->runs < 100000 && (d->run = calloc(d->runs, sizeof *d->run))) {
            int bad = 0; for (uint32_t i = 0; i < d->runs && !bad; i++) { uint8_t r[12]; bad = get(d->img, ix + 12ull * i, r, 12); d->run[i] = (Run){le32(r), le32(r + 4), le32(r + 8)}; }
            if (!bad && !sectors(d, 45016, 0, v, 2048) && !walk(d, le32(v + 158), le32(v + 166), "", 0) && good(d)) return 1;
        }
    } else if (d->img_size > 300u << 20) {                        // (nothing smaller can hold the game)
        const size_t B = 4 << 20; uint8_t *b = malloc(B + 8); uint64_t at = 0; size_t have = 0;
        while (b && at < far && !disc_stop) {
            if (sys_seek(d->img, at + have)) break; const size_t n = fread(b + have, 1, B - have, d->img); have += n; if (have < 8) break;
            for (uint8_t *p = b; (p = memchr(p, 1, (size_t)(b + have - p))) && p + 7 <= b + have; p++) if (!memcmp(p, "\1CD001\1", 7) && try_at(d, at + (uint64_t)(p - b))) { free(b); return 1; }
            if (!n) break; memmove(b, b + have - 7, 7); at += have - 7; have = 7;
        }
        free(b);
    }
    forget(d); free(d->run); d->run = NULL; d->runs = 0; fclose(d->img); d->img = NULL; return 0;
}
#define ALL (1ull << 62)
typedef struct { Disc *d; char at[PATHS]; size_t skip; int deep; } Take;
static void take(void *p, const char *name, int kind) {
    Take *t = p; const size_t n = strlen(t->at); if (n + strlen(name) + 2 > PATHS || t->d->n > 20000) return; t->at[n] = '/'; strcpy(t->at + n + 1, name);
    if (kind == 2) { if (t->deep < 12 && !disc_stop) { t->deep++; sys_list(t->at, take, t); t->deep--; } }
    else { FILE *f = sys_open(t->at, "rb"); if (f) { add(t->d, t->at + t->skip, sys_size(f), 0); fclose(f); } }
    t->at[n] = 0;
}
static const char *tail(const char *p, const char *x) { const size_t a = strlen(p), b = strlen(x); return a >= b && same(p + a - b, x) ? p + a - b : NULL; }
static int sheet(Disc *d, const char *path) {                     // .gdi and .cue: text that names the files of the tracks
    FILE *f = sys_open(path, "rb"); if (!f || sys_size(f) > 65536) { if (f) fclose(f); return 0; } char line[PATHS], full[PATHS * 2]; const char *s = path, *c; for (c = path; *c; c++) if (*c == '/' || *c == '\\') s = c + 1;
    const size_t dir = (size_t)(s - path); int ok = 0, cue = tail(path, ".cue") != NULL; if (dir >= PATHS) { fclose(f); return 0; }
    while (!ok && fgets(line, sizeof line, f)) {
        char *a = strchr(line, '"'), *b = a ? strchr(a + 1, '"') : NULL;
        if (a && b) { a++; *b = 0; }
        else if (cue) continue;
        else { a = strtok(line, " \t\r\n"); for (int i = 0; a && i < 4; i++) a = strtok(NULL, " \t\r\n"); if (!a) continue; }
        memcpy(full, path, dir); snprintf(full + dir, sizeof full - dir, "%s", a); ok = image(d, full, ALL);
    }
    fclose(f); return ok;
}
// Everything in a folder that could be the game, near the top first. One that turns out to be another version, damaged or something else doesn't end the search.
enum { C_FOLDER, C_KNOWN, C_OTHER, C_SHEET, C_PACK, C_KINDS };            // tried in this order: a folder with the files, an image by its name, any other large file, a list of tracks, a packed file
typedef struct { char *path; int deep; } Dir;
typedef struct { Dir *q; int qn, qroom, at, deep; int one; char **c[C_KINDS]; int n[C_KINDS]; int game, sound, seen; Seen *says; } Look;
static char *join(const char *a, const char *b) { const size_t n = strlen(a), m = strlen(b); char *s = n + m + 2 > PATHS ? NULL : malloc(n + m + 2); if (s) { memcpy(s, a, n); s[n] = '/'; memcpy(s + n + 1, b, m + 1); } return s; }
static void keep(Look *l, int kind, char *path) { char **q = path && l->n[kind] < 2000 ? realloc(l->c[kind], (size_t)(l->n[kind] + 1) * sizeof *q) : NULL; if (!q) { free(path); return; } l->c[kind] = q; q[l->n[kind]++] = path; }
static int one_of(const char *p, const char *const *x) { for (; *x; x++) if (tail(p, *x)) return 1; return 0; }
static const char *const sheets[] = {".gdi", ".cue", NULL}, *const images[] = {".cdi", ".iso", ".bin", ".img", ".mdf", ".nrg", ".dat", ".raw", NULL}, *const packs[] = {".zip", ".7z", ".rar", ".chd", ".gz", ".xz", ".zst", ".tar", ".dmg", ".001", NULL};
static uint64_t size_of(const char *p) { FILE *f = sys_open(p, "rb"); const uint64_t n = f ? sys_size(f) : 0; if (f) fclose(f); return n; }
static void found(void *p, const char *name, int kind) {
    Look *l = p; if (disc_stop || ++l->seen > 400000) return;
    if (kind == 2) {
        if (l->one || l->deep >= 40 || *name == '.') return;
        if (l->qn == l->qroom) { Dir *q = realloc(l->q, (size_t)(l->qroom + 256) * sizeof *q); if (!q) return; l->q = q; l->qroom += 256; } char *s = join(l->q[l->at].path, name); if (s) l->q[l->qn++] = (Dir){s, l->deep + 1}; return;
    }
    if (*name == '.') return; if (same(name, "GAMEDATA.AFS")) l->game = 1; if (same(name, "ADXSOUND.AFS")) l->sound = 1; l->says->files++; char *s = join(l->q[l->at].path, name); if (!s) return;
    if (one_of(name, sheets)) { keep(l, C_SHEET, s); return; } const uint64_t n = size_of(s);
    if (n > 300u << 20 && !one_of(name, packs)) keep(l, one_of(name, images) ? C_KNOWN : C_OTHER, s); else if (n > 50u << 20 && one_of(name, packs)) keep(l, C_PACK, s); else free(s);
}
static Disc *search(const char *path, int one, int inside, Fits fits, void *p, Seen *says);
static Disc *new_disc(void) { Disc *d = calloc(1, sizeof *d); if (d) d->f_is = -1; return d; }
static Disc *try_one(int kind, const char *path, Fits fits, void *p) {
    Disc *d = new_disc(); if (!d) return NULL; int ok = 0;
    if (kind == C_FOLDER) { Take *t = calloc(1, sizeof *t); if (t) { strcpy(d->root, path); strcpy(t->at, path); t->d = d; t->skip = strlen(path); sys_list(t->at, take, t); ok = good(d); free(t); } }
    else ok = kind == C_SHEET ? sheet(d, path) : image(d, path, kind == C_OTHER ? 256u << 20 : ALL);
    if (ok && !disc_stop && fits(p, d)) return d; disc_close(d); return NULL;
}
static Disc *try_pack(const char *path, int inside, Fits fits, void *p, Seen *says) {       // inside: packed copies in packed copies
    if (inside > 2) return NULL; char to[PATHS]; uint64_t need = 0; if (sys_temp(to, sizeof to)) return NULL; const int r = unpack(path, to, &need, &disc_stop, disc_tell, disc_tell_p); Disc *d = NULL; if (r == UN_OK && !disc_stop) d = search(to, 0, inside + 1, fits, p, says);
    if (r >= UN_BAD && !says->packed[0]) { const char *b = path; for (const char *c = path; *c; c++) if (*c == '/' || *c == '\\') b = c + 1; snprintf(says->packed, sizeof says->packed, "%s", b); says->pack = r; says->need = need; }
    if (d && !d->temp && (d->temp = malloc(strlen(to) + 1))) strcpy(d->temp, to); else sys_wipe(to); return d;
}
static Disc *search(const char *path, int one, int inside, Fits fits, void *p, Seen *says) {       // one: only this folder, not those in it
    Look *l = calloc(1, sizeof *l); Disc *d = NULL; if (!l) return NULL; l->one = one; l->says = says; l->q = calloc(256, sizeof *l->q); char *s = malloc(strlen(path) + 1);
    if (l->q && s && strlen(path) < PATHS - 1) {
        strcpy(s, path); for (size_t n = strlen(s); n > 1 && s[n - 1] == '/'; ) s[--n] = 0; l->qroom = 256; l->q[0] = (Dir){s, 0}; l->qn = 1;
        for (; l->at < l->qn && !disc_stop && l->seen <= 400000; l->at++) { l->game = l->sound = 0; l->deep = l->q[l->at].deep; if (sys_list(l->q[l->at].path, found, l)) { says->closed++; if (!l->at) says->top_closed = 1; } else says->folders++; if (l->game && l->sound) { char *c = malloc(strlen(l->q[l->at].path) + 1); if (c) strcpy(c, l->q[l->at].path); keep(l, C_FOLDER, c); } }
        for (int k = 0; k < C_KINDS && !d; k++) for (int i = 0; i < l->n[k] && !d && !disc_stop; i++) d = k == C_PACK ? try_pack(l->c[k][i], inside, fits, p, says) : try_one(k, l->c[k][i], fits, p);
    } else free(s);
    for (int i = 0; i < l->qn; i++) free(l->q[i].path); free(l->q); for (int k = 0; k < C_KINDS; k++) { for (int i = 0; i < l->n[k]; i++) free(l->c[k][i]); free(l->c[k]); } free(l); return d;
}
Disc *disc_open(const char *path, Fits fits, void *p, Seen *says) {
    memset(says, 0, sizeof *says); const int kind = sys_exists(path); if (strlen(path) >= PATHS) return NULL; if (kind == 2) return search(path, 0, 0, fits, p, says); if (!kind) return NULL;
    says->files = 1; FILE *f = sys_open(path, "rb"); if (!f) { says->top_closed = 1; return NULL; } fclose(f); Disc *d = try_one(one_of(path, sheets) ? C_SHEET : C_KNOWN, path, fits, p); if (d) return d;
    if (one_of(path, packs)) return try_pack(path, 0, fits, p, says);
    char up[PATHS]; strcpy(up, path); char *c = up + strlen(up); while (c > up && c[-1] != '/' && c[-1] != '\\') c--; if (c - up < 2) return NULL; c[-1] = 0; Seen not; memset(&not, 0, sizeof not);      // one track, or a list of tracks with other names: the rest of the image lies beside it
    return one_of(path, sheets) || one_of(path, images) ? search(up, !one_of(path, sheets), 1, fits, p, &not) : NULL;
}
void disc_close(Disc *d) { if (!d) return; forget(d); free(d->e); free(d->run); if (d->img) fclose(d->img); if (d->f) fclose(d->f); if (d->temp) { sys_wipe(d->temp); free(d->temp); } free(d); }
int disc_files(Disc *d) { return d->n; }
int disc_find(Disc *d, const char *path, uint64_t *size) { for (int i = 0; i < d->n; i++) if (same(d->e[i].name, path)) { *size = d->e[i].size; return i; } return -1; }
int disc_read(Disc *d, int i, uint64_t at, void *to, uint64_t n) {
    if (i < 0 || i >= d->n || at + n > d->e[i].size) return -1; if (!n) return 0;
    if (!d->root[0]) return sectors(d, d->e[i].lba + at / 2048, (uint32_t)(at % 2048), to, n);
    if (d->f_is != i) { char p[PATHS * 2]; if (d->f) fclose(d->f); snprintf(p, sizeof p, "%s%s", d->root, d->e[i].name); d->f = sys_open(p, "rb"); d->f_is = d->f ? i : -1; if (!d->f) return -1; }
    return get(d->f, at, to, (size_t)n);
}
