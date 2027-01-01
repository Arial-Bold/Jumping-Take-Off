// The start of the single Linux file ("Jumping Take Off VERSION.AppImage"): this program, and behind it all of the game's files, packed (squashfs). The AppImage
// project's own runtime, put in here unchanged, shows them as a folder while the game runs. For that it needs FUSE from the system (/dev/fuse and a fusermount
// that belongs to root), and without it an ordinary AppImage opened by a double click ends without a word. So this tries it first. If no folder appears, the
// runtime unpacks the game into ~/.cache/Jumping Take Off (250 MB) for this run and takes that away afterwards.
// Built static, so that it starts on any 64-bit Intel or AMD Linux. Tests: NO_FUSE=1 acts as if there were none.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <unistd.h>
__asm__(".section .rodata\n.balign 16\nrt_from: .incbin \"" RUNTIME "\"\nrt_to:\n.previous\n");
extern const char rt_from[], rt_to[];
extern char **environ;
#define ROOM (400ull << 20)
static char cache[PATH_MAX];
static void say(const char *t) {                                  // a double click shows no terminal
    fprintf(stderr, "%s\n", t); const pid_t p = fork();
    if (!p) { execl("/bin/sh", "sh", "-c", "kdialog --title 'Jumping Take Off' --error \"$1\" || zenity --error --title='Jumping Take Off' --text=\"$1\" || xmessage \"$1\" || notify-send 'Jumping Take Off' \"$1\"", "sh", t, (char *)NULL); _exit(127); }
    if (p > 0) waitpid(p, NULL, 0);
}
static int cache_dir(void) {
    const char *x = getenv("XDG_CACHE_HOME"), *h = getenv("HOME"); if (x && *x == '/') snprintf(cache, sizeof cache - 64, "%s", x); else if (h && *h == '/') snprintf(cache, sizeof cache - 64, "%s/.cache", h); else return -1;
    mkdir(cache, 0700); strcat(cache, "/Jumping Take Off"); return mkdir(cache, 0700) && errno != EEXIST ? -1 : 0;
}
static int put(int fd) { for (const char *p = rt_from; p < rt_to;) { const ssize_t n = write(fd, p, (size_t)(rt_to - p)); if (n <= 0) return -1; p += n; } return 0; }
static void run(char **argv) {                                    // the runtime takes this process's place; comes back only if that fails
    int fd = memfd_create("jumping-take-off", MFD_CLOEXEC); char at[PATH_MAX + 32];
    if (fd >= 0 && !put(fd)) { snprintf(at, sizeof at, "/proc/self/fd/%d", fd); execve(at, argv, environ); }
    if (fd >= 0) close(fd); if (cache_dir()) return;              // (some systems forbid starting a program from memory)
    snprintf(at, sizeof at, "%s/starter", cache); unlink(at); fd = open(at, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0700); if (fd < 0) return;
    const int bad = put(fd); close(fd); if (!bad) execve(at, argv, environ);
}
static int fuse_works(char *name) {                               // put the folder up once and look into it
    if (getenv("NO_FUSE")) return 0; int p[2]; if (pipe2(p, O_CLOEXEC)) return 0; const pid_t c = fork(); if (c < 0) return 0;
    if (!c) { dup2(p[1], 1); const int n = open("/dev/null", O_WRONLY); if (n >= 0) dup2(n, 2); char *a[] = {name, "--appimage-mount", NULL}; run(a); _exit(127); }
    close(p[1]); char b[8192]; size_t n = 0; int ok = 0; char *dir = NULL;
    while (n < sizeof b - 1 && !dir) {
        struct pollfd w = {p[0], POLLIN, 0}; if (poll(&w, 1, 20000) <= 0) break; const ssize_t k = read(p[0], b + n, sizeof b - 1 - n); if (k <= 0) break; n += (size_t)k; b[n] = 0;
        for (char *l = b, *e; (e = strchr(l, '\n')); l = e + 1) if (*l == '/') { *e = 0; dir = l; break; }
    }
    if (dir) { char f[9000]; snprintf(f, sizeof f, "%s/AppRun", dir); ok = !access(f, X_OK); }
    kill(c, SIGKILL); waitpid(c, NULL, 0); close(p[0]); if (dir && !ok) rmdir(dir); return ok;
}
int main(int argc, char **argv) {
    char self[PATH_MAX]; const ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1); if (n <= 0) { say("Jumping Take Off can't find its own file (/proc is missing)."); return 127; }
    self[n] = 0; setenv("TARGET_APPIMAGE", self, 1); if (argc < 1) return 127;
    if (!(argc > 1 && !strncmp(argv[1], "--appimage-", 11)) && !getenv("APPIMAGE_EXTRACT_AND_RUN") && !fuse_works(argv[0])) {
        struct statvfs v; if (cache_dir()) { say("Jumping Take Off could not make a folder in your home folder's .cache."); return 127; }
        // (left over from a start that was cut off: the same files, used again)
        if (!statvfs(cache, &v) && (unsigned long long)v.f_bavail * v.f_frsize < ROOM) { say("Jumping Take Off needs 400 MB of free space in your home folder to start on this system. With the package \"fuse3\" installed it needs none."); return 127; }
        fprintf(stderr, "no FUSE here: the game is unpacked for this run into %s\n", cache);
        const char *t = getenv("TMPDIR"); if (t) setenv("PA_TMPDIR", t, 1); setenv("TMPDIR", cache, 1); setenv("APPIMAGE_EXTRACT_AND_RUN", "1", 1);
    }
    run(argv); say("Jumping Take Off could not be started from its single file."); return 127;
}
