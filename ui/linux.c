// The window on Linux: GTK 4 and libadwaita, GNOME's own controls.
#include "model.h"
#include <adwaita.h>
#include <string.h>
static Model *M; static const char *given; static GtkWindow *W; static int pending, updating;
static GtkWidget *stack, *src_row, *src_icon, *src_spin, *src_change, *hint, *list_title, *all, *row[VERSIONS], *check[VERSIONS], *icon[VERSIONS], *spin[VERSIONS], *right[VERSIONS], *sign[VERSIONS], *save_row, *save_change, *save_group, *more, *more_group, *lines[LINES], *foot, *foot2, *bar, *bar_box, *main_, *second, *drop;
static void text(GtkWidget *l, const char *t) { if (strcmp(gtk_label_get_text(GTK_LABEL(l)), t)) gtk_label_set_text(GTK_LABEL(l), t); }
static void css(GtkWidget *w, const char *c, int on) { if (on) gtk_widget_add_css_class(w, c); else gtk_widget_remove_css_class(w, c); }
static char *safe(const char *t) { return g_markup_escape_text(t, -1); }
static void titles(GtkWidget *r, const char *a, const char *b) { char *x = safe(a), *y = safe(b); adw_preferences_row_set_title(ADW_PREFERENCES_ROW(r), x); adw_action_row_set_subtitle(ADW_ACTION_ROW(r), y); g_free(x); g_free(y); }
static gboolean show(gpointer p) {
    (void)p; static View v; __atomic_store_n(&pending, 0, __ATOMIC_SEQ_CST); if (!M) return G_SOURCE_REMOVE; model_view(M, &v); updating = 1; const int pick = v.state <= S_READY, work = v.state == S_BUILDING;
    gtk_stack_set_visible_child_name(GTK_STACK(stack), v.state == S_START ? "drop" : "file"); text(hint, v.hint); css(hint, "error", v.hint_wrong); css(hint, "dim-label", !v.hint_wrong);
    titles(src_row, v.source, v.source_sub); gtk_widget_set_visible(src_icon, v.source_icon == I_OK); gtk_widget_set_visible(src_spin, v.source_icon == I_BUSY); gtk_spinner_set_spinning(GTK_SPINNER(src_spin), v.source_icon == I_BUSY); gtk_widget_set_visible(src_change, v.state == S_READY);
    text(list_title, v.list_title); gtk_widget_set_visible(all, v.all_shown); gtk_button_set_label(GTK_BUTTON(all), v.all);
    for (int i = 0; i < VERSIONS; i++) {
        const Row *r = v.row + i; titles(row[i], r->title, r->sub); gtk_widget_set_visible(check[i], pick); gtk_widget_set_visible(sign[i], !pick); gtk_check_button_set_active(GTK_CHECK_BUTTON(check[i]), r->icon == I_CHECKED);
        gtk_widget_set_visible(icon[i], r->icon == I_OK); gtk_widget_set_visible(spin[i], r->icon == I_BUSY); gtk_spinner_set_spinning(GTK_SPINNER(spin[i]), r->icon == I_BUSY); text(right[i], r->right); gtk_widget_set_sensitive(row[i], r->icon != I_NONE); gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(row[i]), pick);
    }
    gtk_widget_set_visible(save_group, !work); titles(save_row, v.save_title, v.save); gtk_widget_set_visible(save_change, pick);
    gtk_widget_set_visible(more_group, !pick); adw_preferences_row_set_title(ADW_PREFERENCES_ROW(more), v.details ? "Hide Details" : "Show Details"); adw_expander_row_set_expanded(ADW_EXPANDER_ROW(more), v.details);
    for (int i = 0; i < LINES; i++) { const int on = i < v.lines; GtkWidget *a = gtk_widget_get_first_child(lines[i]), *b = gtk_widget_get_last_child(lines[i]); gtk_widget_set_visible(lines[i], on); if (!on) continue; text(a, v.line[i][0]); text(b, v.line[i][1]); css(a, "dim-label", i < v.lines - 1 || !work); css(b, "dim-label", i < v.lines - 1 || !work); }
    gtk_widget_set_visible(foot, !work); gtk_widget_set_visible(bar_box, work); text(foot, v.foot); text(foot2, v.foot); css(foot, "error", v.foot_wrong); css(foot, "dim-label", !v.foot_wrong); gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), v.part);
    gtk_widget_set_visible(main_, !work); gtk_button_set_label(GTK_BUTTON(main_), v.main); gtk_widget_set_sensitive(main_, v.main_on); gtk_widget_set_visible(second, v.second[0]); if (v.second[0]) gtk_button_set_label(GTK_BUTTON(second), v.second);
    updating = 0; return G_SOURCE_REMOVE;
}
static void changed(void *p) { (void)p; if (!__atomic_exchange_n(&pending, 1, __ATOMIC_SEQ_CST)) g_idle_add(show, NULL); }
static void add_file(GFile *f) { char *p = f ? g_file_get_path(f) : NULL; if (p) model_source(M, p); g_free(p); }
static void chosen(GtkNativeDialog *d, int r, gpointer what) {
    if (r == GTK_RESPONSE_ACCEPT) { GFile *f = gtk_file_chooser_get_file(GTK_FILE_CHOOSER(d)); if (what) { char *p = f ? g_file_get_path(f) : NULL; if (p) model_folder(M, p); g_free(p); } else add_file(f); if (f) g_object_unref(f); } g_object_unref(d);
}
static void ask(const char *title, int folder, int save) {
    GtkFileChooserNative *d = gtk_file_chooser_native_new(title, W, folder ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER : GTK_FILE_CHOOSER_ACTION_OPEN, "Choose", "Cancel");
    if (!folder) {
        GtkFileFilter *f = gtk_file_filter_new(); gtk_file_filter_set_name(f, "Disc images"); static const char *const k[] = {"gdi", "cue", "cdi", "iso", "bin", "img", "mdf", "nrg", "dat"}; char u[16], l[16];
        for (unsigned i = 0; i < G_N_ELEMENTS(k); i++) { g_snprintf(l, sizeof l, "*.%s", k[i]); gtk_file_filter_add_pattern(f, l); char *up = g_ascii_strup(k[i], -1); g_snprintf(u, sizeof u, "*.%s", up); g_free(up); gtk_file_filter_add_pattern(f, u); } gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
        f = gtk_file_filter_new(); gtk_file_filter_set_name(f, "All files"); gtk_file_filter_add_pattern(f, "*"); gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(d), f);
    }
    gtk_native_dialog_set_modal(GTK_NATIVE_DIALOG(d), TRUE); g_signal_connect(d, "response", G_CALLBACK(chosen), save ? M : NULL); gtk_native_dialog_show(GTK_NATIVE_DIALOG(d));
}
static void on_image(void) { ask("Choose Disc Image", 0, 0); }
static void on_folder(void) { ask("Choose Preflight Folder", 1, 0); }
static void on_save(void) { ask("Choose Where to Save", 1, 1); }
static void on_check(GtkCheckButton *c, gpointer i) { (void)c; if (!updating) model_toggle(M, GPOINTER_TO_INT(i)); }
static void on_all(void) { model_all(M); }
static void on_more(void) { if (!updating) model_details(M); }
static void on_main(void) {
    if (!model_main(M)) return; GFile *f = g_file_new_for_path(model_shown(M)); char *u = g_file_get_uri(f); const char *const us[] = {u, NULL}; GError *e = NULL;
    GDBusConnection *c = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL); GVariant *r = c ? g_dbus_connection_call_sync(c, "org.freedesktop.FileManager1", "/org/freedesktop/FileManager1", "org.freedesktop.FileManager1", "ShowItems", g_variant_new("(^ass)", us, ""), NULL, G_DBUS_CALL_FLAGS_NONE, 5000, NULL, &e) : NULL;
    if (r) g_variant_unref(r); else { GFile *d = g_file_get_parent(f); char *du = g_file_get_uri(d); gtk_show_uri(W, du, GDK_CURRENT_TIME); g_free(du); g_object_unref(d); } g_clear_error(&e); if (c) g_object_unref(c); g_free(u); g_object_unref(f);
}
static void on_second(void) { model_second(M); }
static gboolean dropped(GtkDropTarget *t, const GValue *v, double x, double y, gpointer p) { (void)t; (void)x; (void)y; (void)p; GSList *l = g_value_get_boxed(v); if (!l) return FALSE; add_file(l->data); return TRUE; }
static gboolean closing(GtkWindow *w, gpointer p) { (void)w; (void)p; Model *m = M; if (m) { gtk_widget_set_visible(GTK_WIDGET(W), FALSE); M = NULL; model_stop(m); } return FALSE; }
static GtkWidget *label(const char *t, const char *c, float x) { GtkWidget *l = gtk_label_new(t); gtk_label_set_xalign(GTK_LABEL(l), x); if (c) gtk_widget_add_css_class(l, c); return l; }
static GtkWidget *button(const char *t, void (*f)(void)) { GtkWidget *b = gtk_button_new_with_label(t); gtk_widget_set_valign(b, GTK_ALIGN_CENTER); g_signal_connect(b, "clicked", G_CALLBACK(f), NULL); return b; }
static GtkWidget *ok(void) { GtkWidget *i = gtk_image_new_from_icon_name("object-select-symbolic"); gtk_widget_add_css_class(i, "okay"); gtk_widget_set_valign(i, GTK_ALIGN_CENTER); gtk_widget_set_halign(i, GTK_ALIGN_CENTER); return i; }
static GtkWidget *list(void) { GtkWidget *l = gtk_list_box_new(); gtk_list_box_set_selection_mode(GTK_LIST_BOX(l), GTK_SELECTION_NONE); gtk_widget_add_css_class(l, "boxed-list"); return l; }
static GtkWidget *box(int dir, int gap) { return gtk_box_new(dir ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL, gap); }
#define ADD(a, b) gtk_box_append(GTK_BOX(a), b)
static void start(GApplication *app, gpointer p) {
    (void)p; if (W) { gtk_window_present(W); return; }
    GtkCssProvider *cs = gtk_css_provider_new(); gtk_css_provider_load_from_data(cs, ".okay{background:#2ec27e;color:#fff;border-radius:99px;-gtk-icon-size:12px;min-width:20px;min-height:20px;}.drop{border:2px dashed alpha(currentColor,.22);border-radius:12px;background:alpha(currentColor,.03);padding:18px;}.drop:drop(active){border-color:@accent_bg_color;background:alpha(@accent_bg_color,.1);box-shadow:none;}.all{color:@accent_color;padding:0 2px;min-height:22px;font-weight:500;}.name{font-size:20px;font-weight:800;}.small{font-size:12.5px;}.foot progressbar trough,.foot progressbar progress{min-height:8px;border-radius:9px;}", -1);
    gtk_style_context_add_provider_for_display(gdk_display_get_default(), GTK_STYLE_PROVIDER(cs), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    W = GTK_WINDOW(adw_application_window_new(GTK_APPLICATION(app))); gtk_window_set_title(W, "Jumping Take Off"); gtk_window_set_default_size(W, 600, -1); gtk_window_set_resizable(W, FALSE); gtk_window_set_icon_name(W, "jumping-take-off"); g_signal_connect(W, "close-request", G_CALLBACK(closing), NULL);
    GtkWidget *all_ = box(1, 0), *b = box(1, 20), *h = box(0, 14), *t = box(1, 2), *x, *y; ADD(all_, adw_header_bar_new()); gtk_widget_add_css_class(gtk_widget_get_first_child(all_), "flat"); gtk_widget_set_margin_start(b, 30); gtk_widget_set_margin_end(b, 30); gtk_widget_set_margin_bottom(b, 4); gtk_widget_set_margin_top(b, 6); gtk_widget_set_size_request(b, 540, -1);
    const char *here = g_getenv("JTO_HERE"); char *ip = g_build_filename(here ? here : ".", "icon.png", NULL); GdkTexture *tx = gdk_texture_new_from_filename(ip, NULL); g_free(ip); x = gtk_image_new_from_paintable(GDK_PAINTABLE(tx)); gtk_image_set_pixel_size(GTK_IMAGE(x), 60); ADD(h, x);
    ADD(t, label("Jumping Take Off", "name", 0)); x = label("Builds Propeller Arena " VER " from your own copy of the game", "small", 0); gtk_widget_add_css_class(x, "dim-label"); ADD(t, x); gtk_widget_set_valign(t, GTK_ALIGN_CENTER); ADD(h, t); ADD(b, h);
    y = box(1, 10); ADD(y, label("Your Copy of the Game", "heading", 0)); stack = gtk_stack_new(); gtk_stack_set_vhomogeneous(GTK_STACK(stack), FALSE); ADD(y, stack); ADD(b, y);
    drop = box(1, 5); gtk_widget_add_css_class(drop, "drop"); x = gtk_image_new_from_icon_name("media-optical-symbolic"); gtk_image_set_pixel_size(GTK_IMAGE(x), 28); gtk_widget_add_css_class(x, "dim-label"); ADD(drop, x); ADD(drop, label("Drop your disc image or Preflight folder here", NULL, .5f)); hint = label("", "small", .5f); gtk_label_set_wrap(GTK_LABEL(hint), TRUE); ADD(drop, hint);
    x = box(0, 8); gtk_widget_set_halign(x, GTK_ALIGN_CENTER); gtk_widget_set_margin_top(x, 8); ADD(x, button("Choose Disc Image…", on_image)); ADD(x, button("Choose Folder…", on_folder)); ADD(drop, x); gtk_stack_add_named(GTK_STACK(stack), drop, "drop");
    x = list(); src_row = adw_action_row_new(); adw_action_row_add_prefix(ADW_ACTION_ROW(src_row), src_icon = ok()); adw_action_row_add_prefix(ADW_ACTION_ROW(src_row), src_spin = gtk_spinner_new()); adw_action_row_set_title_lines(ADW_ACTION_ROW(src_row), 1);
    src_change = gtk_menu_button_new(); gtk_menu_button_set_label(GTK_MENU_BUTTON(src_change), "Change…"); gtk_menu_button_set_always_show_arrow(GTK_MENU_BUTTON(src_change), FALSE); gtk_widget_set_valign(src_change, GTK_ALIGN_CENTER); GMenu *mn = g_menu_new(); g_menu_append(mn, "Choose Disc Image…", "app.image"); g_menu_append(mn, "Choose Folder…", "app.folder"); gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(src_change), G_MENU_MODEL(mn)); adw_action_row_add_suffix(ADW_ACTION_ROW(src_row), src_change); gtk_list_box_append(GTK_LIST_BOX(x), src_row); gtk_stack_add_named(GTK_STACK(stack), x, "file");
    y = box(1, 10); x = box(0, 0); list_title = label("", "heading", 0); gtk_widget_set_hexpand(list_title, TRUE); ADD(x, list_title); all = button("", on_all); gtk_widget_add_css_class(all, "flat"); gtk_widget_add_css_class(all, "small"); gtk_widget_add_css_class(all, "all"); ADD(x, all); ADD(y, x); x = list(); ADD(y, x); ADD(b, y);
    for (int i = 0; i < VERSIONS; i++) {
        row[i] = adw_action_row_new(); GtkWidget *r = row[i]; sign[i] = box(0, 0); gtk_widget_set_size_request(sign[i], 20, -1); ADD(sign[i], icon[i] = ok()); ADD(sign[i], spin[i] = gtk_spinner_new()); adw_action_row_add_prefix(ADW_ACTION_ROW(r), sign[i]);
        check[i] = gtk_check_button_new(); gtk_widget_set_valign(check[i], GTK_ALIGN_CENTER); g_signal_connect(check[i], "toggled", G_CALLBACK(on_check), GINT_TO_POINTER(i)); adw_action_row_add_prefix(ADW_ACTION_ROW(r), check[i]); adw_action_row_set_activatable_widget(ADW_ACTION_ROW(r), check[i]);
        right[i] = label("", "dim-label", 1); gtk_widget_add_css_class(right[i], "small"); adw_action_row_add_suffix(ADW_ACTION_ROW(r), right[i]); gtk_list_box_append(GTK_LIST_BOX(x), r);
    }
    more_group = list(); more = adw_expander_row_new(); g_signal_connect(more, "notify::expanded", G_CALLBACK(on_more), NULL); GtkWidget *ls = box(1, 4); gtk_widget_set_margin_top(ls, 10); gtk_widget_set_margin_bottom(ls, 10); gtk_widget_set_margin_start(ls, 14); gtk_widget_set_margin_end(ls, 14);
    for (int i = 0; i < LINES; i++) { lines[i] = box(0, 8); GtkWidget *l = label("", "small", 0); gtk_widget_set_hexpand(l, TRUE); ADD(lines[i], l); ADD(lines[i], label("", "small", 1)); ADD(ls, lines[i]); } x = gtk_list_box_row_new(); gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(x), ls); gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(x), FALSE); adw_expander_row_add_row(ADW_EXPANDER_ROW(more), x); gtk_list_box_append(GTK_LIST_BOX(more_group), more); ADD(b, more_group);
    save_group = list(); save_row = adw_action_row_new(); save_change = button("Change…", on_save); adw_action_row_add_suffix(ADW_ACTION_ROW(save_row), save_change); gtk_list_box_append(GTK_LIST_BOX(save_group), save_row); ADD(b, save_group);
    x = box(0, 10); gtk_widget_add_css_class(x, "foot"); foot = label("", "small", 0); gtk_label_set_wrap(GTK_LABEL(foot), TRUE); gtk_widget_set_hexpand(foot, TRUE); ADD(x, foot); bar_box = box(1, 7); gtk_widget_set_hexpand(bar_box, TRUE); gtk_widget_set_valign(bar_box, GTK_ALIGN_CENTER); foot2 = label("", "small", 0); gtk_widget_add_css_class(foot2, "dim-label"); ADD(bar_box, foot2); bar = gtk_progress_bar_new(); ADD(bar_box, bar); ADD(x, bar_box);
    second = button("", on_second); gtk_widget_add_css_class(second, "pill"); main_ = button("", on_main); gtk_widget_add_css_class(main_, "pill"); gtk_widget_add_css_class(main_, "suggested-action"); ADD(x, second); ADD(x, main_);
    GtkWidget *sc = gtk_scrolled_window_new(); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC); gtk_scrolled_window_set_propagate_natural_height(GTK_SCROLLED_WINDOW(sc), TRUE); gtk_scrolled_window_set_propagate_natural_width(GTK_SCROLLED_WINDOW(sc), TRUE); gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(sc), b);
    GdkMonitor *mo = g_list_model_get_item(gdk_display_get_monitors(gdk_display_get_default()), 0); GdkRectangle mr = {0, 0, 1280, 800}; if (mo) { gdk_monitor_get_geometry(mo, &mr); g_object_unref(mo); } gtk_scrolled_window_set_max_content_height(GTK_SCROLLED_WINDOW(sc), MAX(mr.height - 230, 300));      // (small screens, such as the Steam Deck's: the middle scrolls)
    gtk_widget_set_margin_start(x, 30); gtk_widget_set_margin_end(x, 30); gtk_widget_set_margin_bottom(x, 24); gtk_widget_set_margin_top(x, 16); ADD(all_, sc); ADD(all_, x);
    GtkDropTarget *d = gtk_drop_target_new(GDK_TYPE_FILE_LIST, GDK_ACTION_COPY); g_signal_connect(d, "drop", G_CALLBACK(dropped), NULL); gtk_widget_add_controller(drop, GTK_EVENT_CONTROLLER(d)); d = gtk_drop_target_new(GDK_TYPE_FILE_LIST, GDK_ACTION_COPY); g_signal_connect(d, "drop", G_CALLBACK(dropped), NULL); gtk_widget_add_controller(src_row, GTK_EVENT_CONTROLLER(d));
    static const GActionEntry ac[] = {{.name = "image", .activate = (void *)on_image}, {.name = "folder", .activate = (void *)on_folder}}; g_action_map_add_action_entries(G_ACTION_MAP(app), ac, 2, NULL);
    adw_application_window_set_content(ADW_APPLICATION_WINDOW(W), all_);
    const char *desk = g_get_user_special_dir(G_USER_DIRECTORY_DESKTOP), *home = g_get_home_dir(); char *dir = g_build_filename(desk ? desk : home, "Propeller Arena", NULL), *says = g_str_has_prefix(dir, home) ? g_strconcat("~", dir + strlen(home), NULL) : g_strdup(dir), *c = g_build_filename(here ? here : ".", "content.bin", NULL);
    M = model_new(c, SYS_LINUX, V_LINUX, dir, says, changed, NULL); g_free(dir); g_free(says); g_free(c); show(NULL); gtk_window_present(W); if (given) { GFile *f = g_file_new_for_commandline_arg(given); add_file(f); g_object_unref(f); }
}
int main(int n, char **v) { if (n > 1 && v[1][0] != '-') { given = v[1]; n = 1; } g_set_application_name("Jumping Take Off"); AdwApplication *a = adw_application_new("io.github.jumpingtakeoff", G_APPLICATION_NON_UNIQUE); g_signal_connect(a, "activate", G_CALLBACK(start), NULL); const int r = g_application_run(G_APPLICATION(a), n, v); g_object_unref(a); return r; }
