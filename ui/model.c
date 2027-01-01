#include "model.h"
#include "../core/sys.h"
#include "../core/disc.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct Model {
    Builder *b; int sys, state, details, at, wrong_from; unsigned want; char source[4096], look[4096], folder[4096], says[1024], shown[4400]; int source_wrong, foot_wrong;
    void (*changed)(void *); void *p; sys_mutex *k; sys_thread *t; volatile int stop; char names[VERSIONS][128], pack[128]; int packed;
    char line[LINES][2][128]; int lines, version; double part, all;
};
static const char *const title[] = {"Mac (Apple Silicon)", "Mac (Intel)", "Linux", "Windows"}, *const sub[] = {"App for macOS 11 or later", "App for macOS 10.14 or later", "One AppImage file, also for the Steam Deck", "One Setup .exe for Windows 10 and 11"};
static void say(Model *m, char *to, size_t n, const char *s) {    // Windows writes its buttons and headings in small letters
    snprintf(to, n, "%s", s); if (m->sys == SYS_WINDOWS) for (char *c = to + (*to != 0); *c; c++) if (c[-1] == ' ') *c = (char)tolower((unsigned char)*c);
}
static const char *base(const char *p) { const char *s = p; for (; *p; p++) if ((*p == '/' || *p == '\\') && p[1]) s = p + 1; return s; }
Model *model_new(const char *content, int sys, int here, const char *folder, const char *folder_says, void (*changed)(void *), void *p) {
    Model *m = calloc(1, sizeof *m); if (!m || !(m->k = sys_mutex_new())) return NULL; m->b = jto_new(content); m->sys = sys; m->want = 1u << here; m->changed = changed; m->p = p; m->version = -1;
    snprintf(m->folder, sizeof m->folder, "%s", folder); snprintf(m->says, sizeof m->says, "%s", folder_says && *folder_says ? folder_says : folder); if (!m->b) m->source_wrong = JTO_CONTENT; return m;
}
static void finish(Model *m) { sys_thread *t = m->t; m->t = NULL; sys_join(t); }
static void unpacking(void *p, const char *name, int percent) { Model *m = p; sys_lock(m->k); snprintf(m->pack, sizeof m->pack, "%.100s", name); m->packed = percent; sys_unlock(m->k); m->changed(m->p); }
static void looker(void *p) {
    Model *m = p; disc_tell = unpacking; disc_tell_p = m; const int r = jto_source(m->b, m->look); sys_lock(m->k); m->source_wrong = r; m->state = r ? S_START : S_READY; if (!r) snprintf(m->source, sizeof m->source, "%s", m->look); sys_unlock(m->k); m->changed(m->p);
}
void model_source(Model *m, const char *path) {
    sys_lock(m->k); const int no = !m->b || m->state == S_LOOKING || m->state == S_BUILDING; if (!no) { m->state = S_LOOKING; m->packed = -1; m->foot_wrong = 0; m->lines = 0; snprintf(m->look, sizeof m->look, "%s", path); } sys_unlock(m->k);
    if (no) return; finish(m); m->t = sys_start(looker, m); if (!m->t) looker(m); else m->changed(m->p);
}
void model_folder(Model *m, const char *path) { sys_lock(m->k); if (m->state != S_BUILDING) { snprintf(m->folder, sizeof m->folder, "%s", path); snprintf(m->says, sizeof m->says, "%s", path); m->foot_wrong = 0; } sys_unlock(m->k); m->changed(m->p); }
static int picking(Model *m) { return m->state == S_START || m->state == S_READY || m->state == S_LOOKING; }
void model_toggle(Model *m, int v) { sys_lock(m->k); if (picking(m) && v >= 0 && v < VERSIONS) m->want ^= 1u << v; m->foot_wrong = 0; sys_unlock(m->k); m->changed(m->p); }
void model_all(Model *m) { sys_lock(m->k); if (picking(m)) m->want = m->want == (1u << VERSIONS) - 1 ? 0 : (1u << VERSIONS) - 1; m->foot_wrong = 0; sys_unlock(m->k); m->changed(m->p); }
void model_details(Model *m) { sys_lock(m->k); m->details = !m->details; sys_unlock(m->k); m->changed(m->p); }
static void told(void *p, const Progress *n) {
    Model *m = p; sys_lock(m->k); m->version = n->version; m->part = n->part; m->all = n->all;
    if (n->line < LINES) { m->lines = n->line + 1; snprintf(m->line[n->line][0], 128, "%s", n->what); snprintf(m->line[n->line][1], 128, "%s", n->state); } sys_unlock(m->k); m->changed(m->p);
}
static void maker(void *p) {
    Model *m = p; char names[VERSIONS][128]; const int r = jto_build(m->b, m->want, m->folder, m->sys == SYS_MAC, told, m, &m->stop, names); sys_lock(m->k); memcpy(m->names, names, sizeof names);
    m->state = r ? S_READY : S_DONE; m->foot_wrong = r; snprintf(m->shown, sizeof m->shown, "%s", m->folder); for (int i = 0; !r && i < VERSIONS; i++) if (names[i][0]) { snprintf(m->shown, sizeof m->shown, "%s/%s", m->folder, names[i]); break; }
    sys_unlock(m->k); m->changed(m->p);
}
int model_main(Model *m) {
    sys_lock(m->k); const int s = m->state, go = s == S_READY && m->want; if (go) { m->state = S_BUILDING; m->stop = 0; m->foot_wrong = 0; m->lines = 0; m->version = -1; m->part = m->all = 0; } sys_unlock(m->k);
    if (s == S_DONE) return 1; if (go) { finish(m); m->t = sys_start(maker, m); if (!m->t) maker(m); else m->changed(m->p); } return 0;
}
void model_second(Model *m) { sys_lock(m->k); if (m->state == S_BUILDING) m->stop = 1; else if (m->state == S_DONE) m->state = S_READY; sys_unlock(m->k); m->changed(m->p); }
const char *model_shown(Model *m) { return m->shown; }
int model_busy(Model *m) { return m->state == S_BUILDING; }
void model_stop(Model *m) { m->stop = disc_stop = 1; finish(m); jto_free(m->b); m->b = NULL; }
void model_view(Model *m, View *v) {
    memset(v, 0, sizeof *v); sys_lock(m->k); const int s = v->state = m->state; int n = 0, done = 0, now = 0; for (int i = 0; i < VERSIONS; i++) if (m->want >> i & 1) { n++; if (i < m->version) done++; if (i == m->version) now = done + 1; }
    const char *src = s == S_LOOKING ? m->look : m->source; snprintf(v->source, sizeof v->source, "%.250s", base(src)); v->source_icon = s == S_LOOKING ? I_BUSY : I_OK; snprintf(v->source_sub, sizeof v->source_sub, "%s", s == S_LOOKING ? "Looking for the game…" : "Recognized. This is the copy the builder needs."); if (s == S_LOOKING && m->packed >= 0) snprintf(v->source_sub, sizeof v->source_sub, "Unpacking, %d%% of %.60s", m->packed, m->pack);
    v->hint_wrong = m->source_wrong; snprintf(v->hint, sizeof v->hint, "%s", m->source_wrong ? jto_why(m->b, m->source_wrong) : "Your files are only read, never changed.");
    say(m, v->list_title, sizeof v->list_title, picking(m) ? "Versions to Build" : "Versions"); v->all_shown = picking(m); say(m, v->all, sizeof v->all, m->want == (1u << VERSIONS) - 1 ? "Select None" : "Select All");
    for (int i = 0; i < VERSIONS; i++) {
        Row *r = v->row + i; const int on = m->want >> i & 1; snprintf(r->title, sizeof r->title, "%s", title[i]); snprintf(r->sub, sizeof r->sub, "%s", sub[i]);
        if (picking(m)) r->icon = on ? I_CHECKED : I_OPEN; else if (!on) { r->icon = I_NONE; snprintf(r->right, sizeof r->right, "Not chosen"); }
        else if (s == S_DONE) { r->icon = I_OK; snprintf(r->sub, sizeof r->sub, "%s", m->names[i]); }
        else if (i < m->version) { r->icon = I_OK; snprintf(r->right, sizeof r->right, "Finished"); } else if (i == m->version) { r->icon = I_BUSY; snprintf(r->right, sizeof r->right, "Building, %d%%", (int)(m->part * 100)); } else { r->icon = I_WAIT; snprintf(r->right, sizeof r->right, "Waiting"); }
    }
    snprintf(v->save_title, sizeof v->save_title, "%s", s == S_DONE ? "Saved in" : "Save in"); snprintf(v->save, sizeof v->save, "%s", m->says);
    v->lines = m->lines; v->details = m->details; memcpy(v->line, m->line, sizeof v->line); char t[64]; snprintf(t, sizeof t, "Build %d Version%s", n, n == 1 ? "" : "s"); say(m, v->main, sizeof v->main, n ? t : "Build"); v->main_on = s == S_READY && n;
    v->part = m->all; v->foot_wrong = m->foot_wrong && m->foot_wrong != JTO_STOPPED;
    if (m->foot_wrong && s == S_READY) snprintf(v->foot, sizeof v->foot, "%s", jto_says(m->foot_wrong));
    else if (s == S_START) snprintf(v->foot, sizeof v->foot, "Add your copy of the game to begin."); else if (s == S_READY && !n) snprintf(v->foot, sizeof v->foot, "Choose at least one version.");
    else if (s == S_READY) snprintf(v->foot, sizeof v->foot, "Needs about %.1f GB of free space.", (double)jto_space(m->b, m->want) / 1e9 + .04);
    else if (s == S_BUILDING) { if (now) snprintf(v->foot, sizeof v->foot, n == 1 ? "Building" : "Building version %d of %d", now, n); else snprintf(v->foot, sizeof v->foot, "Preparing your copy of the game"); say(m, v->second, sizeof v->second, m->stop ? "Stopping…" : "Cancel"); }
    else if (s == S_DONE) { snprintf(v->foot, sizeof v->foot, n == 1 ? "Ready to play. It needs no other files." : "All %d versions are ready to play.", n); snprintf(v->main, sizeof v->main, "%s", m->sys == SYS_MAC ? "Show in Finder" : m->sys == SYS_WINDOWS ? "Show in File Explorer" : "Show in Files"); v->main_on = 1; say(m, v->second, sizeof v->second, "Build Again"); }
    sys_unlock(m->k);
}
