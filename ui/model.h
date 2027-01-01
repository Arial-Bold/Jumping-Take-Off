// What the window shows and what its buttons do, the same on every system; each system only draws it with its own controls.
#ifndef MODEL_H
#define MODEL_H
#include "../core/build.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { S_START, S_LOOKING, S_READY, S_BUILDING, S_DONE };         // nothing chosen yet, looking at the copy, ready to build, building, finished
enum { I_NONE, I_CHECKED, I_OPEN, I_OK, I_BUSY, I_WAIT, I_WRONG }; // the sign in front of a line
#define LINES 20
typedef struct { int icon; char title[64], sub[160], right[48]; } Row;
typedef struct {
    int state; char source[256], source_sub[200]; int source_icon;      // the card with the player's copy (not in S_START)
    char hint[200]; int hint_wrong;                                     // the small line in the drop area
    char list_title[48], all[32]; int all_shown; Row row[VERSIONS];     // the versions; all: Select All or Select None
    char save_title[32], save[1024];                                    // where the games go
    char line[LINES][2][128]; int lines, details;                       // Show Details; details: open
    char foot[200]; int foot_wrong; double part; char main[48]; int main_on; char second[32];   // the line at the bottom, the bar (S_BUILDING), the blue button, the gray one ("" none)
} View;
typedef struct Model Model;
enum { SYS_MAC, SYS_WINDOWS, SYS_LINUX };
// here: the version for this computer, checked at the start. folder: where games go at first; folder_says: how to write that ("" as it is).
// changed: called from any thread when there is something new to show; then ask model_view from the window's own thread
Model *model_new(const char *content, int sys, int here, const char *folder, const char *folder_says, void (*changed)(void *), void *p);
void model_view(Model *m, View *v);
void model_source(Model *m, const char *path);
void model_folder(Model *m, const char *path);
void model_toggle(Model *m, int version);
void model_all(Model *m);
void model_details(Model *m);
int model_main(Model *m);                                         // the blue button; 1: show the folder with the games (model_shown)
void model_second(Model *m);                                      // the gray one: Cancel, or Build Again
const char *model_shown(Model *m);                                // the first finished file, or its folder
int model_busy(Model *m);
void model_stop(Model *m);                                        // the program ends: stops and waits
#ifdef __cplusplus
}
#endif
#endif
