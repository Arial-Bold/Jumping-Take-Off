#include "unpack.h"
#include "sys.h"
#include <archive.h>
#include <archive_entry.h>
#include <ctype.h>
#include <libchdr/chd.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define BIG (300ull << 20)                                        // nothing smaller can be an image that holds the game
typedef struct { FILE *f; uint64_t at, size; uint8_t b[1 << 18]; } In;
static la_ssize_t in_read(struct archive *a, void *p, const void **b) { (void)a; In *i = p; const size_t n = fread(i->b, 1, sizeof i->b, i->f); i->at += n; *b = i->b; return ferror(i->f) ? -1 : (la_ssize_t)n; }
static la_int64_t in_seek(struct archive *a, void *p, la_int64_t o, int w) { (void)a; In *i = p; const int64_t t = o + (w == SEEK_SET ? 0 : w == SEEK_CUR ? (int64_t)i->at : (int64_t)i->size); if (t < 0 || sys_seek(i->f, (uint64_t)t)) return ARCHIVE_FATAL; i->at = (uint64_t)t; return t; }
static la_int64_t in_skip(struct archive *a, void *p, la_int64_t n) { In *i = p; const uint64_t was = i->at; if (n > 0 && was + (uint64_t)n <= i->size) return in_seek(a, p, n, SEEK_CUR) < 0 ? 0 : n; return 0; }
static const char *base(const char *p) { const char *s = p; for (; *p; p++) if ((*p == '/' || *p == '\\') && p[1]) s = p + 1; return s; }
static int ends(const char *p, const char *x) { const size_t a = strlen(p), b = strlen(x); return a >= b && !strcasecmp(p + a - b, x); }
static int raw_kind(const char *p) { return ends(p, ".gz") || ends(p, ".xz") || ends(p, ".bz2"); }
static struct archive *begin(In *i, const char *path) {
    struct archive *a = archive_read_new(); if (!a) return NULL; archive_read_support_filter_gzip(a); archive_read_support_filter_bzip2(a); archive_read_support_filter_xz(a); archive_read_support_filter_lzma(a);
    archive_read_support_format_zip_seekable(a); archive_read_support_format_7zip(a); archive_read_support_format_rar(a); archive_read_support_format_rar5(a); archive_read_support_format_tar(a); if (raw_kind(path)) archive_read_support_format_raw(a);
    i->at = 0; sys_seek(i->f, 0); archive_read_set_read_callback(a, in_read); archive_read_set_seek_callback(a, in_seek); archive_read_set_skip_callback(a, in_skip); archive_read_set_callback_data(a, i);
    if (archive_read_open1(a) != ARCHIVE_OK) { archive_read_free(a); return NULL; } return a;
}
static const char *name_of(struct archive_entry *e) { const char *s = archive_entry_pathname_utf8(e); if (!s) s = archive_entry_pathname(e); return s ? s : "file"; }
static int inner_pack(const char *s) { return ends(s, ".zip") || ends(s, ".7z") || ends(s, ".rar") || ends(s, ".chd") || ends(s, ".gz") || ends(s, ".xz") || ends(s, ".tar"); }
static int clean(const char *s, char *to, size_t room) {          // a path from an archive, made harmless: no way out of the folder, no odd letters
    size_t n = 0; while (*s) {
        while (*s == '/' || *s == '\\') s++; const char *e = s; while (*e && *e != '/' && *e != '\\') e++; if (e == s) break; if (n + (size_t)(e - s) + 3 > room) return -1; if (n) to[n++] = '/';
        int dots = 1; for (const char *c = s; c < e; c++) if (*c != '.') dots = 0; for (; s < e; s++) to[n++] = dots ? '_' : (isalnum((unsigned char)*s) || strchr("._-() ", *s)) ? *s : '_';
    }
    to[n] = 0; return n ? 0 : -1;
}
static int make_way(char *p, size_t from) { for (char *c = p + from; *c; c++) if (*c == '/') { *c = 0; const int bad = sys_mkdir(p); *c = '/'; if (bad) return -1; } return 0; }
static int room_for(const char *folder, uint64_t n) { const uint64_t have = sys_free(folder); return !have || have > n + (100u << 20); }
static int chd(FILE *f, const char *name, const char *folder, uint64_t *need, volatile int *stop, void (*tell)(void *, const char *, int), void *p) {
    chd_file *c = NULL; sys_seek(f, 0); if (chd_open_file(f, CHD_OPEN_READ, NULL, &c) != CHDERR_NONE) return UN_BAD; const chd_header *h = chd_get_header(c); const uint64_t all = (uint64_t)h->hunkbytes * h->totalhunks; int r = UN_OK;
    *need = all; if (all < BIG) { chd_close(c); return UN_NOTHING; } if (!room_for(folder, all)) { chd_close(c); return UN_SPACE; }
    char to[4400]; snprintf(to, sizeof to, "%s/disc.bin", folder); FILE *o = sys_open(to, "wb"); uint8_t *b = malloc(h->hunkbytes); int was = -1;
    for (uint32_t i = 0; r == UN_OK && i < h->totalhunks; i++) { if (!o || !b || *stop || chd_read(c, i, b) != CHDERR_NONE) r = UN_BAD; else if (fwrite(b, 1, h->hunkbytes, o) != h->hunkbytes) r = UN_SPACE; const int pc = (int)((uint64_t)i * 100 / h->totalhunks); if (pc != was && tell) tell(p, name, was = pc); }
    if (o && fclose(o) && r == UN_OK) r = UN_SPACE; free(b); chd_close(c); return r;
}
int unpack(const char *path, const char *folder, uint64_t *need, volatile int *stop, void (*tell)(void *p, const char *name, int percent), void *p) {
    FILE *f = sys_open(path, "rb"); *need = 0; if (!f) return UN_BAD; char m[8] = {0}; const char *name = base(path); if (fread(m, 1, 8, f) == 8 && !memcmp(m, "MComprHD", 8)) { const int r = chd(f, name, folder, need, stop, tell, p); fclose(f); return r; }      // (chd_close leaves the file to us)
    In *in = calloc(1, sizeof *in); if (!in) { fclose(f); return UN_BAD; } in->f = f; in->size = sys_size(f); struct archive_entry *e; struct archive *a = begin(in, path); int r = UN_BAD, s = ARCHIVE_EOF; if (!a) goto out;
    // first look only at the names and sizes: large files, packed copies inside, and the folder that has the game's two large files
    char tree[2][1024] = {"", ""}; int has[2] = {0, 0}, good = 0; uint64_t all = 0, big = 0; static const char *const two[] = {"GAMEDATA.AFS", "ADXSOUND.AFS"};
    while (!*stop && ((s = archive_read_next_header(a, &e)) == ARCHIVE_OK || s == ARCHIVE_WARN)) {
        if (archive_entry_filetype(e) != AE_IFREG) continue; const char *n = name_of(e), *b = base(n); const int known = archive_entry_size_is_set(e); const uint64_t size = known ? (uint64_t)archive_entry_size(e) : 0; all += size;
        if (archive_format(a) == ARCHIVE_FORMAT_RAW) big += in->size * 4; else if (size > BIG || (size > 50u << 20 && inner_pack(b))) big += size;
        for (int i = 0; i < 2; i++) if (!strcasecmp(b, two[i]) && !good && (size_t)(b - n) < sizeof tree[0]) { memcpy(tree[i], n, (size_t)(b - n)); tree[i][b - n] = 0; has[i] = 1; if (has[0] && has[1] && !strcmp(tree[0], tree[1])) good = 1; }
    }
    if (*stop || (s != ARCHIVE_EOF && !big && !good)) goto out; if (!big && !good) { r = UN_NOTHING; goto out; } *need = good ? big + 450000000u : big; if (!room_for(folder, *need)) { r = UN_SPACE; goto out; }
    archive_read_free(a); a = begin(in, path); if (!a) goto out; uint64_t done = 0; int was = -1, k = 0, wrote = 0; r = UN_OK; const size_t skip = strlen(tree[0]), fl = strlen(folder);
    while (r == UN_OK && !*stop && ((s = archive_read_next_header(a, &e)) == ARCHIVE_OK || s == ARCHIVE_WARN)) {
        if (archive_entry_filetype(e) != AE_IFREG) continue; const char *n = name_of(e), *b = base(n); const uint64_t size = archive_entry_size_is_set(e) ? (uint64_t)archive_entry_size(e) : 0; char c[1024], to[6000];
        const int in_tree = good && !strncmp(n, tree[0], skip), large = size > BIG || (size > 50u << 20 && inner_pack(b)) || archive_format(a) == ARCHIVE_FORMAT_RAW; if (!in_tree && !large) continue;
        if (clean(in_tree ? n + skip : b, c, sizeof c)) continue; if (in_tree) snprintf(to, sizeof to, "%s/files/%s", folder, c); else snprintf(to, sizeof to, "%s/%d/%s", folder, ++k, c);
        if (make_way(to, fl + 1)) { r = UN_SPACE; break; } FILE *o = sys_open(to, "wb"); if (!o) { r = UN_SPACE; break; } const void *q; size_t got; la_int64_t at; uint64_t pos = 0;
        while (!*stop && (s = archive_read_data_block(a, &q, &got, &at)) == ARCHIVE_OK) {
            if ((uint64_t)at != pos && sys_seek(o, (uint64_t)at)) { r = UN_SPACE; break; } if (fwrite(q, 1, got, o) != got) { r = UN_SPACE; break; } pos = (uint64_t)at + got; done += got; if (pos > 8ull << 30) { s = ARCHIVE_FATAL; break; }
            const int pc = (int)(done * 100 / (*need ? *need : 1)); if (pc != was && tell) tell(p, name, (was = pc) > 99 ? 99 : pc);
        }
        if (fclose(o) && r == UN_OK) r = UN_SPACE; if (r == UN_OK && s != ARCHIVE_EOF) { if (!*stop) sys_delete(to); s = ARCHIVE_FATAL; break; } wrote++;
    }
    if (r == UN_OK && !wrote) r = UN_BAD;                         // (a damaged end doesn't matter if the game came before it; every file is checked anyway)
out: if (a) archive_read_free(a); free(in); fclose(f); return r;
}
