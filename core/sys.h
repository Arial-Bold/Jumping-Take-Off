// The few things that differ between the systems. All names are UTF-8.
#ifndef SYS_H
#define SYS_H
#include <stdint.h>
#include <stdio.h>
FILE *sys_open(const char *path, const char *mode);
int sys_seek(FILE *f, uint64_t at);
uint64_t sys_size(FILE *f);
int sys_mkdir(const char *path);                                  // 0 also when it is there
int sys_rename(const char *from, const char *to);                 // never over something that is there
int sys_exists(const char *path);                                 // 1 file, 2 folder, 0 nothing
void sys_delete(const char *path);                                // one file or link, or an empty folder
int sys_link(const char *target, const char *path);
void sys_mode(const char *path, int mode);
uint64_t sys_free(const char *folder);                            // bytes
int sys_list(const char *folder, void (*each)(void *, const char *name, int kind), void *p);
int sys_temp(char *to, size_t room);                              // makes a new empty folder for files that are needed only for a while
void sys_wipe(const char *folder);                                // that folder and all in it
int sys_cores(void);
typedef struct sys_thread sys_thread;
sys_thread *sys_start(void (*f)(void *), void *p);
void sys_join(sys_thread *t);
typedef struct sys_mutex sys_mutex;
sys_mutex *sys_mutex_new(void);
void sys_lock(sys_mutex *m);
void sys_unlock(sys_mutex *m);
int sys_next(volatile int *v);                                    // the number, then one more (safe between threads)
#endif
