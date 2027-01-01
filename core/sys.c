#define _FILE_OFFSET_BITS 64
#ifndef _WIN32
#define _GNU_SOURCE
#endif
#include "sys.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
int sys_next(volatile int *v) { return __atomic_fetch_add(v, 1, __ATOMIC_SEQ_CST); }
struct sys_thread { void (*f)(void *); void *p; void *h; };
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
static wchar_t *wide(const char *s) {                             // \\?\ so that long names work too
    const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0); wchar_t *w = malloc(((size_t)n + 8) * 2), *o = w; if (!w) return NULL;
    if (s[0] && s[1] == ':' && strlen(s) > 200) { wcscpy(w, L"\\\\?\\"); o = w + 4; }
    MultiByteToWideChar(CP_UTF8, 0, s, -1, o, n); for (wchar_t *c = o; *c; c++) if (*c == '/') *c = '\\'; return w;
}
FILE *sys_open(const char *p, const char *m) { wchar_t *w = wide(p), k[8]; int i = 0; for (; m[i] && i < 7; i++) k[i] = (wchar_t)m[i]; k[i] = 0; FILE *f = w ? _wfopen(w, k) : NULL; free(w); return f; }
int sys_seek(FILE *f, uint64_t at) { return _fseeki64(f, (long long)at, SEEK_SET); }
uint64_t sys_size(FILE *f) { const long long a = _ftelli64(f); _fseeki64(f, 0, SEEK_END); const long long n = _ftelli64(f); _fseeki64(f, a, SEEK_SET); return n < 0 ? 0 : (uint64_t)n; }
int sys_mkdir(const char *p) { wchar_t *w = wide(p); const int ok = CreateDirectoryW(w, NULL) || GetLastError() == ERROR_ALREADY_EXISTS; free(w); return ok ? 0 : -1; }
int sys_rename(const char *a, const char *b) { wchar_t *x = wide(a), *y = wide(b); const int ok = MoveFileExW(x, y, 0); free(x); free(y); return ok ? 0 : -1; }
int sys_exists(const char *p) { wchar_t *w = wide(p); const DWORD a = GetFileAttributesW(w); free(w); return a == INVALID_FILE_ATTRIBUTES ? 0 : a & FILE_ATTRIBUTE_DIRECTORY ? 2 : 1; }
void sys_delete(const char *p) { wchar_t *w = wide(p); if (!DeleteFileW(w)) RemoveDirectoryW(w); free(w); }
int sys_link(const char *t, const char *p) { (void)t; (void)p; return -1; }
void sys_mode(const char *p, int m) { (void)p; (void)m; }
uint64_t sys_free(const char *p) { wchar_t *w = wide(p); ULARGE_INTEGER a; const int ok = GetDiskFreeSpaceExW(w, &a, NULL, NULL); free(w); return ok ? a.QuadPart : 0; }
int sys_list(const char *p, void (*each)(void *, const char *, int), void *q) {
    char b[4096]; snprintf(b, sizeof b, "%s/*", p); wchar_t *w = wide(b); WIN32_FIND_DATAW d; HANDLE h = FindFirstFileW(w, &d); free(w); if (h == INVALID_HANDLE_VALUE) return -1;
    do { char n[1024]; if (!WideCharToMultiByte(CP_UTF8, 0, d.cFileName, -1, n, sizeof n, NULL, NULL) || !strcmp(n, ".") || !strcmp(n, "..") || (d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT && d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY && (d.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT || d.dwReserved0 == IO_REPARSE_TAG_SYMLINK))) continue; each(q, n, d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? 2 : 1); } while (FindNextFileW(h, &d));
    FindClose(h); return 0;
}
int sys_temp(char *to, size_t room) { wchar_t w[1024], l[1024]; if (!GetTempPathW(1024, w)) return -1; if (!GetLongPathNameW(w, l, 1024)) wcscpy(l, w); char u[3072]; if (!WideCharToMultiByte(CP_UTF8, 0, l, -1, u, sizeof u, NULL, NULL)) return -1; for (char *c = u; *c; c++) if (*c == '\\') *c = '/';
    for (unsigned k = 0; k < 100; k++) { snprintf(to, room, "%sJumping Take Off %lu-%lu", u, GetCurrentProcessId(), GetTickCount() + k); wchar_t *x = wide(to); const int ok = CreateDirectoryW(x, NULL); free(x); if (ok) return 0; } return -1; }
int sys_cores(void) { SYSTEM_INFO i; GetSystemInfo(&i); return (int)i.dwNumberOfProcessors; }
struct sys_mutex { CRITICAL_SECTION c; };
sys_mutex *sys_mutex_new(void) { sys_mutex *m = malloc(sizeof *m); if (m) InitializeCriticalSection(&m->c); return m; }
void sys_lock(sys_mutex *m) { EnterCriticalSection(&m->c); }
void sys_unlock(sys_mutex *m) { LeaveCriticalSection(&m->c); }
static DWORD WINAPI go(void *p) { sys_thread *t = p; t->f(t->p); return 0; }
sys_thread *sys_start(void (*f)(void *), void *p) { sys_thread *t = calloc(1, sizeof *t); if (!t) return NULL; t->f = f; t->p = p; t->h = CreateThread(NULL, 1 << 20, go, t, 0, NULL); if (!t->h) { free(t); return NULL; } return t; }
void sys_join(sys_thread *t) { if (!t) return; WaitForSingleObject(t->h, INFINITE); CloseHandle(t->h); free(t); }
#else
#include <dirent.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
FILE *sys_open(const char *p, const char *m) { struct stat s; if (*m == 'r' && (stat(p, &s) || S_ISDIR(s.st_mode))) return NULL; return fopen(p, m); }
int sys_seek(FILE *f, uint64_t at) { return fseeko(f, (off_t)at, SEEK_SET); }
uint64_t sys_size(FILE *f) { struct stat s; return fstat(fileno(f), &s) ? 0 : (uint64_t)s.st_size; }
int sys_mkdir(const char *p) { return mkdir(p, 0755) && errno != EEXIST ? -1 : 0; }
int sys_rename(const char *a, const char *b) { struct stat s; if (!lstat(b, &s)) { errno = EEXIST; return -1; } return rename(a, b); }
int sys_exists(const char *p) { struct stat s; return lstat(p, &s) ? 0 : !stat(p, &s) && S_ISDIR(s.st_mode) ? 2 : 1; }
void sys_delete(const char *p) { if (unlink(p)) rmdir(p); }
int sys_link(const char *t, const char *p) { return symlink(t, p); }
void sys_mode(const char *p, int m) { chmod(p, (mode_t)m); }
uint64_t sys_free(const char *p) { struct statvfs v; return statvfs(p, &v) ? 0 : (uint64_t)v.f_bavail * v.f_frsize; }
int sys_list(const char *p, void (*each)(void *, const char *, int), void *q) {
    DIR *d = opendir(p); if (!d) return -1; struct dirent *e; char b[4096]; struct stat s;
    while ((e = readdir(d))) { if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue; snprintf(b, sizeof b, "%s/%s", p, e->d_name); if (lstat(b, &s) || (S_ISLNK(s.st_mode) && (stat(b, &s) || S_ISDIR(s.st_mode)))) continue; if (S_ISREG(s.st_mode)) each(q, e->d_name, 1); else if (S_ISDIR(s.st_mode)) each(q, e->d_name, 2); }
    closedir(d); return 0;
}
int sys_temp(char *to, size_t room) { const char *t = getenv("TMPDIR"); if (!t || *t != '/') t = "/var/tmp"; size_t n = strlen(t); while (n > 1 && t[n - 1] == '/') n--; snprintf(to, room, "%.*s/jumping-take-off-XXXXXX", (int)n, t); return mkdtemp(to) ? 0 : -1; }
int sys_cores(void) { const long n = sysconf(_SC_NPROCESSORS_ONLN); return n < 1 ? 1 : (int)n; }
struct sys_mutex { pthread_mutex_t c; };
sys_mutex *sys_mutex_new(void) { sys_mutex *m = malloc(sizeof *m); if (m) pthread_mutex_init(&m->c, NULL); return m; }
void sys_lock(sys_mutex *m) { pthread_mutex_lock(&m->c); }
void sys_unlock(sys_mutex *m) { pthread_mutex_unlock(&m->c); }
static void *go(void *p) { sys_thread *t = p; t->f(t->p); return NULL; }
sys_thread *sys_start(void (*f)(void *), void *p) { sys_thread *t = calloc(1, sizeof *t); pthread_t h; if (!t) return NULL; t->f = f; t->p = p; pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 4 << 20); const int bad = pthread_create(&h, &a, go, t); pthread_attr_destroy(&a); if (bad) { free(t); return NULL; } t->h = (void *)h; return t; }
void sys_join(sys_thread *t) { if (!t) return; pthread_join((pthread_t)t->h, NULL); free(t); }
#endif
typedef struct { char **n; int k, room; } Names;
static void gather(void *p, const char *name, int kind) { Names *l = p; if (l->k == l->room) { char **q = realloc(l->n, (size_t)(l->room + 64) * sizeof *q); if (!q) return; l->n = q; l->room += 64; } char *s = malloc(strlen(name) + 2); if (s) { *s = (char)('0' + kind); strcpy(s + 1, name); l->n[l->k++] = s; } }
void sys_wipe(const char *f) { Names l = {0}; sys_list(f, gather, &l); for (int i = 0; i < l.k; i++) { const size_t n = strlen(f) + strlen(l.n[i]) + 2; char *s = malloc(n); if (s) { snprintf(s, n, "%s/%s", f, l.n[i] + 1); if (l.n[i][0] == '2') sys_wipe(s); else sys_delete(s); free(s); } free(l.n[i]); } free(l.n); sys_delete(f); }
