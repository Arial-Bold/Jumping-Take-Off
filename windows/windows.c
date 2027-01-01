// The window on Windows: real buttons and check boxes, so that the keyboard and screen readers work, painted in Windows 11's style.
#define UNICODE
#define _UNICODE
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#define SYS_MAC JTO_MAC          // (Windows has a SYS_MAC of its own)
#include "../ui/model.h"
typedef struct GpG GpG; typedef struct GpP GpP; typedef struct GpB GpB; typedef struct GpN GpN; typedef struct GpI GpI;
#define GP(x) int WINAPI x
GP(GdiplusStartup)(ULONG_PTR *, const void *, void *); GP(GdipCreateFromHDC)(HDC, GpG **); GP(GdipDeleteGraphics)(GpG *); GP(GdipSetSmoothingMode)(GpG *, int); GP(GdipSetPixelOffsetMode)(GpG *, int); GP(GdipSetInterpolationMode)(GpG *, int);
GP(GdipCreatePath)(int, GpP **); GP(GdipDeletePath)(GpP *); GP(GdipAddPathArc)(GpP *, float, float, float, float, float, float); GP(GdipClosePathFigure)(GpP *); GP(GdipCreateSolidFill)(DWORD, GpB **); GP(GdipDeleteBrush)(GpB *); GP(GdipFillPath)(GpG *, GpB *, GpP *);
GP(GdipCreatePen1)(DWORD, float, int, GpN **); GP(GdipDeletePen)(GpN *); GP(GdipSetPenDashStyle)(GpN *, int); GP(GdipSetPenStartCap)(GpN *, int); GP(GdipSetPenEndCap)(GpN *, int); GP(GdipSetPenLineJoin)(GpN *, int); GP(GdipDrawPath)(GpG *, GpN *, GpP *); GP(GdipDrawLines)(GpG *, GpN *, const float *, int); GP(GdipDrawArc)(GpG *, GpN *, float, float, float, float, float, float); GP(GdipDrawEllipse)(GpG *, GpN *, float, float, float, float);
GP(GdipCreateBitmapFromStream)(IStream *, GpI **); GP(GdipDrawImageRect)(GpG *, GpI *, float, float, float, float);
enum { C_IMAGE = 100, C_FOLDER, C_CHANGE, C_ALL, C_ROW, C_MORE = C_ROW + VERSIONS, C_SAVE, C_MAIN, C_SECOND, C_COUNT = C_SECOND - C_IMAGE + 1, M_CHANGED = WM_APP + 1 };
static Model *M; static View V; static HWND W, P, B[C_COUNT]; static HINSTANCE Inst; static int dpi = 96, dark, high, turn, scroll, cut, tall, footh = 80; static GpI *icon; static volatile LONG pending;
static HFONT F[5]; enum { BODY, SMALL, BOLD, BIG }; static DWORD bg, foot, card, edge, line, tx, t2, accent, accent2, ontx, btn, btnh, btnd, btne, okc, bad, cke, ckb, dash, dropc, trough;
static int px(double v) { return (int)(v * dpi / 96 + .5); }
static COLORREF cr(DWORD c) { return RGB(c >> 16 & 255, c >> 8 & 255, c & 255); }
static wchar_t *wide(const char *s) { static wchar_t b[8][2048]; static int k; k = (k + 1) & 7; if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, b[k], 2048)) b[k][0] = 0; return b[k]; }
static DWORD mix(DWORD a, DWORD b, int pc) { DWORD r = 0; for (int s = 0; s < 24; s += 8) r |= (((a >> s & 255) * (DWORD)(100 - pc) + (b >> s & 255) * (DWORD)pc) / 100) << s; return r; }
static DWORD reg(const wchar_t *k, const wchar_t *n, DWORD def) { DWORD v, z = sizeof v; return RegGetValueW(HKEY_CURRENT_USER, k, n, RRF_RT_REG_DWORD, NULL, &v, &z) ? def : v; }
static DWORD sysc(int i) { const COLORREF c = GetSysColor(i); return (DWORD)GetRValue(c) << 16 | (DWORD)GetGValue(c) << 8 | GetBValue(c); }
static void colors(void) {
    dark = !reg(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", 1); wchar_t e[8]; if (GetEnvironmentVariableW(L"JTO_DARK", e, 8)) dark = e[0] == '1';
    HIGHCONTRASTW h = {.cbSize = sizeof h}; high = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof h, &h, 0) && h.dwFlags & HCF_HIGHCONTRASTON; BYTE a[32]; DWORD z = sizeof a; accent = dark ? 0x60CDFF : 0x005FB8;
    if (!RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent", L"AccentPalette", RRF_RT_REG_BINARY, NULL, a, &z) && z == 32) { const BYTE *c = a + (dark ? 4 : 16); accent = (DWORD)c[0] << 16 | (DWORD)c[1] << 8 | c[2]; }
    if (dark) { bg = 0x202020; foot = 0x1A1A1A; card = 0x2B2B2B; edge = 0x1D1D1D; line = 0x232323; tx = 0xFFFFFF; t2 = 0xC5C5C5; ontx = 0; btn = 0x2D2D2D; btnh = 0x323232; btnd = 0x272727; btne = 0x3A3A3A; okc = 0x6CCB5F; bad = 0xFF99A4; cke = 0x9B9B9B; ckb = 0x1C1C1C; dash = 0x6B6B6B; dropc = 0x262626; trough = 0x6E6E6E; }
    else { bg = 0xF3F3F3; foot = 0xEDEDED; card = 0xFBFBFB; edge = 0xE5E5E5; line = 0xEBEBEB; tx = 0x1A1A1A; t2 = 0x5F5F5F; ontx = 0xFFFFFF; btn = 0xFDFDFD; btnh = 0xF9F9F9; btnd = 0xF5F5F5; btne = 0xD8D8D8; okc = 0x0F7B0F; bad = 0xC42B1C; cke = 0x8A8A8A; ckb = 0xF7F7F7; dash = 0xB9B9B9; dropc = 0xF9F9F9; trough = 0xC9C9C9; }
    if (high) { bg = foot = card = dropc = ckb = sysc(COLOR_WINDOW); tx = t2 = okc = bad = edge = line = cke = dash = trough = sysc(COLOR_WINDOWTEXT); btn = btnd = sysc(COLOR_BTNFACE); btnh = btn; btne = sysc(COLOR_BTNTEXT); accent = sysc(COLOR_HIGHLIGHT); ontx = sysc(COLOR_HIGHLIGHTTEXT); }
    accent2 = mix(accent, bg, 10);
    HMODULE d = LoadLibraryW(L"dwmapi.dll"); HRESULT (WINAPI *set)(HWND, DWORD, const void *, DWORD) = d ? (void *)GetProcAddress(d, "DwmSetWindowAttribute") : NULL; if (set && W) { BOOL on = dark; set(W, 20, &on, 4); COLORREF c = cr(bg); if (!high) set(W, 35, &c, 4); }
}
static int CALLBACK have(const LOGFONTW *l, const TEXTMETRICW *t, DWORD k, LPARAM p) { (void)l; (void)t; (void)k; *(int *)p = 1; return 0; }
static void fonts(void) {
    int v = 0; HDC d = GetDC(NULL); LOGFONTW l = {.lfCharSet = DEFAULT_CHARSET}; wcscpy(l.lfFaceName, L"Segoe UI Variable Text"); EnumFontFamiliesExW(d, &l, have, (LPARAM)&v, 0); ReleaseDC(NULL, d); static const struct { double z; int w; } s[] = {{14, 400}, {12, 400}, {14, 600}, {22, 600}};
    for (int i = 0; i < 4; i++) { if (F[i]) DeleteObject(F[i]); F[i] = CreateFontW(-px(s[i].z), 0, 0, 0, s[i].w, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, !v ? L"Segoe UI" : i == BIG ? L"Segoe UI Variable Display" : i == SMALL ? L"Segoe UI Variable Small" : L"Segoe UI Variable Text"); }
}
static GpP *round_(double x, double y, double w, double h, double r) { GpP *p; GdipCreatePath(0, &p); const float d = (float)(2 * r), X = (float)x, Y = (float)y, R = (float)(x + w) - d, L = (float)(y + h) - d; GdipAddPathArc(p, X, Y, d, d, 180, 90); GdipAddPathArc(p, R, Y, d, d, 270, 90); GdipAddPathArc(p, R, L, d, d, 0, 90); GdipAddPathArc(p, X, L, d, d, 90, 90); GdipClosePathFigure(p); return p; }
static void shape(GpG *g, double x, double y, double w, double h, double r, DWORD fill, DWORD rim, double thick, int dashed) {
    GpP *p = round_(x, y, w, h, r); GpB *b; GdipCreateSolidFill(0xFF000000 | fill, &b); GdipFillPath(g, b, p); GdipDeleteBrush(b); GdipDeletePath(p);
    if (thick > 0) { p = round_(x + thick / 2, y + thick / 2, w - thick, h - thick, r - thick / 2); GpN *n; GdipCreatePen1(0xFF000000 | rim, (float)thick, 2, &n); if (dashed) GdipSetPenDashStyle(n, 1); GdipDrawPath(g, n, p); GdipDeletePen(n); GdipDeletePath(p); }
}
static void lines_(GpG *g, const float *q, int n, DWORD c, double w) { GpN *p; GdipCreatePen1(0xFF000000 | c, (float)w, 2, &p); GdipSetPenStartCap(p, 2); GdipSetPenEndCap(p, 2); GdipSetPenLineJoin(p, 2); GdipDrawLines(g, p, q, n); GdipDeletePen(p); }
static void tick(GpG *g, double x, double y, double s, DWORD c) { const float q[] = {(float)(x + s * .24), (float)(y + s * .53), (float)(x + s * .43), (float)(y + s * .71), (float)(x + s * .77), (float)(y + s * .31)}; lines_(g, q, 3, c, s * .09); }
static void text(HDC d, int f, DWORD c, const char *s, int x, int y, int w, int h, UINT how) { RECT r = {x, y, x + w, y + h}; SelectObject(d, F[f]); SetTextColor(d, cr(c)); SetBkMode(d, TRANSPARENT); DrawTextW(d, wide(s), -1, &r, DT_NOPREFIX | DT_END_ELLIPSIS | how | (how & DT_WORDBREAK ? 0 : DT_SINGLELINE | DT_VCENTER)); }
static void sign(GpG *g, int k, double x, double y) {
    if (k == I_OK) { shape(g, x, y, px(20), px(20), px(10), okc, 0, 0, 0); tick(g, x, y, px(20), dark || high ? 0 : 0xFFFFFF); }
    else if (k == I_BUSY) { GpN *p; GdipCreatePen1(0xFF000000 | accent, (float)px(2.5), 2, &p); GdipSetPenStartCap(p, 2); GdipSetPenEndCap(p, 2); GdipDrawArc(g, p, (float)(x + px(2)), (float)(y + px(2)), (float)px(16), (float)px(16), (float)(turn * 12 % 360), 100); GdipDeletePen(p); }
}
// ---- where everything is, in 96ths of an inch; the same numbers for painting and for the buttons
enum { WIDE = 600, PAD = 24, CARD = WIDE - 2 * PAD, ROWH = 54 };
static struct { int src, srch, head, rows, more, moreh, save, end; } Y;
static void places(void) {
    const int pick = V.state <= S_READY; int y = 78; y += 28; Y.src = y; Y.srch = V.state == S_START ? 156 : ROWH; y += Y.srch + 18; Y.head = y; y += 30; Y.rows = y; y += ROWH * VERSIONS + 20; Y.more = pick ? -1 : y; Y.moreh = 42 + (V.details && V.lines ? V.lines * 21 + 20 : 0); if (!pick) y += Y.moreh + 20;
    Y.save = V.state == S_BUILDING ? -1 : y; if (Y.save >= 0) y += ROWH + 20; Y.end = y;
}
static HWND btn_(int c) { return B[c - C_IMAGE]; }
static void put(int c, double x, double y, double w, double h, int on, int able, const char *s) {
    HWND b = btn_(c); wchar_t old[256]; if (on) { const wchar_t *t = wide(s); GetWindowTextW(b, old, 256); if (wcscmp(old, t)) SetWindowTextW(b, t); EnableWindow(b, able); RECT r; GetWindowRect(b, &r); MapWindowPoints(NULL, GetParent(b), (POINT *)&r, 2); const int X = px(x), Yy = px(y) - (GetParent(b) == P ? scroll : cut), W_ = px(w), H = px(h); if (r.left != X || r.top != Yy || r.right - r.left != W_ || r.bottom - r.top != H) SetWindowPos(b, NULL, X, Yy, W_, H, SWP_NOZORDER | SWP_NOACTIVATE); }
    if (on != !!(GetWindowLongW(b, GWL_STYLE) & WS_VISIBLE)) { if (!on && GetFocus() == b) SetFocus(W); ShowWindow(b, on ? SW_SHOWNA : SW_HIDE); }
}
static int text_w(int f, const char *s) { HDC d = GetDC(W); SelectObject(d, F[f]); SIZE z; const wchar_t *t = wide(s); GetTextExtentPoint32W(d, t, (int)wcslen(t), &z); ReleaseDC(W, d); return z.cx * 96 / dpi + 1; }
static void arrange(void) {
    places(); const int full = Y.end; RECT wa = {0, 0, 1280, 800}; MONITORINFO mi = {.cbSize = sizeof mi}; if (GetMonitorInfoW(MonitorFromWindow(W, MONITOR_DEFAULTTONEAREST), &mi)) wa = mi.rcWork;
    RECT r = {0, 0, px(WIDE), px(full + footh)}; const DWORD st = (DWORD)GetWindowLongW(W, GWL_STYLE); BOOL (WINAPI *adj)(RECT *, DWORD, BOOL, DWORD, UINT) = (void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "AdjustWindowRectExForDpi"); if (adj) adj(&r, st, FALSE, 0, (UINT)dpi); else AdjustWindowRectEx(&r, st, FALSE, 0);
    int h = r.bottom - r.top, over = h - (int)(wa.bottom - wa.top); if (over < 0) over = 0; h -= over; cut = over; const int view = px(full) - over, bar = over ? GetSystemMetrics(SM_CXVSCROLL) : 0; tall = px(full); if (scroll > tall - view) scroll = tall - view; if (scroll < 0) scroll = 0;
    RECT now; GetWindowRect(W, &now); const int w = r.right - r.left + bar; int top = now.top; if (top + h > wa.bottom) top = wa.bottom - h; if (top < wa.top) top = wa.top; if (now.right - now.left != w || now.bottom - now.top != h || top != now.top) SetWindowPos(W, NULL, now.left, top, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowPos(P, NULL, 0, 0, px(WIDE) + bar, view, SWP_NOZORDER | SWP_NOACTIVATE); SCROLLINFO si = {sizeof si, SIF_RANGE | SIF_PAGE | SIF_POS, 0, tall - 1, (UINT)view, scroll, 0}; ShowScrollBar(P, SB_VERT, over > 0); if (over) SetScrollInfo(P, SB_VERT, &si, TRUE);
    const int s = V.state, start = s == S_START, pick = s <= S_READY; const double a = text_w(BODY, "Choose disc image…") + 30, b = text_w(BODY, "Choose folder…") + 30, x = (WIDE - a - b - 8) / 2;
    put(C_IMAGE, x, Y.src + 110, a, 32, start, 1, "Choose disc image…"); put(C_FOLDER, x + a + 8, Y.src + 110, b, 32, start, 1, "Choose folder…"); const double c = text_w(BODY, "Change…") + 30; put(C_CHANGE, WIDE - PAD - 16 - c, Y.src + 11, c, 32, s == S_READY, 1, "Change…");
    const double al = text_w(SMALL, V.all) + 12; put(C_ALL, WIDE - PAD - al + 6, Y.head, al, 24, V.all_shown, 1, V.all); for (int i = 0; i < VERSIONS; i++) { char t[300]; snprintf(t, sizeof t, "%s, %s", V.row[i].title, V.row[i].sub); put(C_ROW + i, PAD + 1, Y.rows + ROWH * i + 1, CARD - 2, ROWH - 1 - (i == VERSIONS - 1), pick, 1, t); SendMessageW(btn_(C_ROW + i), BM_SETCHECK, V.row[i].icon == I_CHECKED, 0); }
    put(C_MORE, PAD + 1, Y.more + 1, CARD - 2, 40, !pick, 1, V.details ? "Hide details" : "Show details"); put(C_SAVE, WIDE - PAD - 16 - c, Y.save + 11, c, 32, pick, 1, "Change…");
    const double m = text_w(BODY, V.main) + 44, n = text_w(BODY, V.second) + 44; const int work = s == S_BUILDING; put(C_MAIN, WIDE - PAD - m, full + 24, m, 32, !work, V.main_on, V.main); put(C_SECOND, WIDE - PAD - n - (work ? 0 : m + 8), full + 24, n, 32, V.second[0] != 0, 1, V.second);
    RedrawWindow(W, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN); if (s == S_LOOKING || work) SetTimer(W, 1, 33, NULL); else KillTimer(W, 1);
}
static void update(void) { InterlockedExchange(&pending, 0); if (!M) return; const View old = V; model_view(M, &V); if (old.state != V.state) { turn = 0; if (V.state == S_BUILDING) scroll = 0; } arrange(); }
static void changed(void *p) { (void)p; if (!InterlockedExchange(&pending, 1)) PostMessageW(W, M_CHANGED, 0, 0); }
static void card_(GpG *g, double y, double h) { shape(g, px(PAD), px(y), px(CARD), px(h), px(5), card, edge, px(1), 0); }
static void rule(GpG *g, double y) { const float q[] = {(float)px(PAD + 1), (float)px(y) + .5f, (float)px(PAD + CARD - 1), (float)px(y) + .5f}; lines_(g, q, 2, line, px(1)); }
static void two(HDC d, double x, double y, double w, const char *a, const char *b) { text(d, BODY, tx, a, px(x), px(y + 8), px(w), px(20), 0); text(d, SMALL, t2, b, px(x), px(y + 27), px(w), px(18), strchr(b, '\\') ? DT_PATH_ELLIPSIS : 0); }
static void row_(HDC d, GpG *g, int i, double x, double y) {          // one version, in a card or on its button
    const Row *r = V.row + i; if (r->icon == I_CHECKED) { shape(g, px(x), px(y + 17), px(20), px(20), px(4), accent, 0, 0, 0); tick(g, px(x), px(y + 17), px(20), ontx); } else if (r->icon == I_OPEN) shape(g, px(x), px(y + 17), px(20), px(20), px(4), ckb, cke, px(1), 0); else sign(g, r->icon, px(x), px(y + 17));
    two(d, x + 36, y, 340, r->title, r->sub); if (r->right[0]) text(d, SMALL, t2, r->right, px(WIDE - PAD - 16 - 130 - (x < PAD ? PAD + 1 : 0)), px(y), px(130), px(ROWH), DT_RIGHT);
}
static GpG *begin(HDC d) { GpG *g; GdipCreateFromHDC(d, &g); GdipSetSmoothingMode(g, 4); GdipSetPixelOffsetMode(g, 4); GdipSetInterpolationMode(g, 7); return g; }
static void wash(HDC d, RECT r, DWORD c) { HBRUSH b = CreateSolidBrush(cr(c)); FillRect(d, &r, b); DeleteObject(b); }
static void paint_panel(HDC d, RECT r) {
    wash(d, r, bg); SetViewportOrgEx(d, 0, -scroll, NULL); GpG *g = begin(d); if (icon) GdipDrawImageRect(g, icon, (float)px(PAD), (float)px(10), (float)px(54), (float)px(54));
    text(d, BIG, tx, "Jumping Take Off", px(PAD + 68), px(9), px(440), px(32), 0); text(d, SMALL, t2, "Builds Propeller Arena " VER " from your own copy of the game", px(PAD + 68), px(41), px(440), px(18), 0); text(d, BOLD, tx, "Your copy of the game", px(PAD), px(Y.src - 26), px(300), px(20), 0);
    if (V.state == S_START) {
        shape(g, px(PAD), px(Y.src), px(CARD), px(Y.srch), px(5), dropc, dash, px(1), 1); GpN *p; GdipCreatePen1(0xFF000000 | t2, (float)px(1.6), 2, &p); const double m = WIDE / 2.; GdipDrawEllipse(g, p, (float)px(m - 11), (float)px(Y.src + 16), (float)px(22), (float)px(22)); GdipDrawEllipse(g, p, (float)px(m - 3), (float)px(Y.src + 24), (float)px(6), (float)px(6)); GdipDeletePen(p);
        text(d, BODY, tx, "Drop your disc image or Preflight folder here", px(PAD), px(Y.src + 46), px(CARD), px(22), DT_CENTER); text(d, SMALL, V.hint_wrong ? bad : t2, V.hint, px(PAD + 10), px(Y.src + 71), px(CARD - 20), px(text_w(SMALL, V.hint) > CARD - 24 ? 36 : 20), DT_CENTER | (text_w(SMALL, V.hint) > CARD - 24 ? DT_WORDBREAK : DT_TOP));
    } else { card_(g, Y.src, Y.srch); sign(g, V.source_icon, px(PAD + 16), px(Y.src + 17)); two(d, PAD + 52, Y.src, 350, V.source, V.source_sub); }
    text(d, BOLD, tx, V.list_title, px(PAD), px(Y.head + 2), px(300), px(20), 0); card_(g, Y.rows, ROWH * VERSIONS); for (int i = 0; i < VERSIONS; i++) { if (i) rule(g, Y.rows + ROWH * i); if (V.state > S_READY) row_(d, g, i, PAD + 16, Y.rows + ROWH * i); }
    if (Y.more >= 0) { card_(g, Y.more, Y.moreh); if (V.details && V.lines) { rule(g, Y.more + 42); for (int i = 0; i < V.lines; i++) { const int now = i == V.lines - 1 && V.state == S_BUILDING; text(d, SMALL, now ? tx : t2, V.line[i][0], px(PAD + 16), px(Y.more + 52 + 21 * i), px(360), px(21), 0); text(d, SMALL, now ? tx : t2, V.line[i][1], px(WIDE - PAD - 166), px(Y.more + 52 + 21 * i), px(150), px(21), DT_RIGHT); } } }
    if (Y.save >= 0) { card_(g, Y.save, ROWH); two(d, PAD + 16, Y.save, 410, V.save_title, V.save); } GdipDeleteGraphics(g); SetViewportOrgEx(d, 0, 0, NULL);
}
static void paint_foot(HDC d, RECT r) {
    wash(d, r, foot); RECT l = {0, 0, r.right, px(1)}; wash(d, l, mix(foot, dark ? 0 : 0x808080, 15)); GpG *g = begin(d); const double w = WIDE - 2 * PAD;
    if (V.state == S_BUILDING) { const double n = w - text_w(BODY, V.second) - 44 - 24; text(d, SMALL, t2, V.foot, px(PAD), px(22), px(n), px(18), 0); shape(g, px(PAD), px(47), px(n), px(3), px(1.5), trough, 0, 0, 0); if (V.part > .005) shape(g, px(PAD), px(47), px(n * V.part), px(3), px(1.5), accent, 0, 0, 0); }
    else text(d, SMALL, V.foot_wrong ? bad : t2, V.foot, px(PAD), px(22), px(w - text_w(BODY, V.main) - 54 - (V.second[0] ? text_w(BODY, V.second) + 52 : 0)), px(36), DT_WORDBREAK * (text_w(SMALL, V.foot) > 330)); GdipDeleteGraphics(g);
}
static LRESULT paint_button(NMCUSTOMDRAW *n) {
    if (n->dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT; const int id = (int)n->hdr.idFrom, hot = n->uItemState & CDIS_HOT, down = n->uItemState & CDIS_SELECTED, off = !IsWindowEnabled(n->hdr.hwndFrom); RECT r; GetClientRect(n->hdr.hwndFrom, &r);
    HDC d = CreateCompatibleDC(n->hdc); HBITMAP b = CreateCompatibleBitmap(n->hdc, r.right, r.bottom); SelectObject(d, b); const int foots = id == C_MAIN || id == C_SECOND, flat = id >= C_ROW && id <= C_MORE; const DWORD under = foots ? foot : id == C_ALL ? bg : id == C_IMAGE || id == C_FOLDER ? dropc : card;
    wash(d, r, flat && hot && !high ? mix(card, tx, down ? 2 : 3) : under); GpG *g = begin(d); char t[256]; wchar_t w[256]; GetWindowTextW(n->hdr.hwndFrom, w, 256); WideCharToMultiByte(CP_UTF8, 0, w, -1, t, 256, NULL, NULL); const int W_ = r.right, H = r.bottom;
    if (id >= C_ROW && id < C_MORE) row_(d, g, id - C_ROW, 15, -1);
    else if (id == C_MORE) { text(d, BODY, tx, t, px(15), 0, W_, H, 0); const double x = W_ - px(28), y = H / 2., s = V.details ? 1 : -1; const float q[] = {(float)x, (float)(y + s * px(2.5)), (float)(x + px(5)), (float)(y - s * px(2.5)), (float)(x + px(10)), (float)(y + s * px(2.5))}; lines_(g, q, 3, tx, px(10) / 10. * 1.2); }
    else if (id == C_ALL) text(d, SMALL, hot ? accent2 : accent, t, 0, 0, W_, H, DT_CENTER);
    else if (id == C_MAIN) { const DWORD c = off ? mix(foot, accent, 45) : down ? mix(accent, bg, 20) : hot ? accent2 : accent; shape(g, 0, 0, W_, H, px(4), c, mix(c, dark ? 0xFFFFFF : 0, 12), px(1), 0); text(d, BODY, off && dark ? mix(ontx, foot, 30) : ontx, t, 0, 0, W_, H - px(1), DT_CENTER); }
    else { shape(g, 0, 0, W_, H, px(4), down ? btnd : hot ? btnh : btn, btne, px(1), 0); text(d, BODY, down ? t2 : tx, t, 0, 0, W_, H - px(1), DT_CENTER); }
    if (n->uItemState & CDIS_FOCUS && !(SendMessageW(n->hdr.hwndFrom, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) { GpP *p = round_(px(1), px(1), W_ - px(2), H - px(2), px(4)); GpN *q; GdipCreatePen1(0xFF000000 | (id == C_MAIN ? ontx : tx), (float)px(2), 2, &q); GdipDrawPath(g, q, p); GdipDeletePen(q); GdipDeletePath(p); }
    GdipDeleteGraphics(g); BitBlt(n->hdc, 0, 0, W_, H, d, 0, 0, SRCCOPY); DeleteDC(d); DeleteObject(b); return CDRF_SKIPDEFAULT;
}
static char *utf8(const wchar_t *w) { static char b[4096]; if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, b, sizeof b, NULL, NULL)) b[0] = 0; return b; }
static void ask(int folder, int save) {
    IFileOpenDialog *d; if (FAILED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_ALL, &IID_IFileOpenDialog, (void **)&d))) return; DWORD o = 0; IFileOpenDialog_GetOptions(d, &o); IFileOpenDialog_SetOptions(d, o | FOS_FORCEFILESYSTEM | (folder ? FOS_PICKFOLDERS : 0)); IFileOpenDialog_SetTitle(d, save ? L"Choose where to save" : folder ? L"Choose Preflight folder" : L"Choose disc image");
    static const COMDLG_FILTERSPEC k[] = {{L"Disc images", L"*.gdi;*.cue;*.cdi;*.iso;*.bin;*.img;*.mdf;*.nrg;*.dat"}, {L"All files", L"*.*"}}; if (!folder) IFileOpenDialog_SetFileTypes(d, 2, k);
    IShellItem *i; if (SUCCEEDED(IFileOpenDialog_Show(d, W)) && SUCCEEDED(IFileOpenDialog_GetResult(d, &i))) { PWSTR p; if (SUCCEEDED(IShellItem_GetDisplayName(i, SIGDN_FILESYSPATH, &p))) { if (save) model_folder(M, utf8(p)); else model_source(M, utf8(p)); CoTaskMemFree(p); } IShellItem_Release(i); } IFileOpenDialog_Release(d);
}
static void show_games(void) { wchar_t p[4096]; MultiByteToWideChar(CP_UTF8, 0, model_shown(M), -1, p, 4096); for (wchar_t *c = p; *c; c++) if (*c == '/') *c = '\\'; PIDLIST_ABSOLUTE i = ILCreateFromPathW(p); if (i) { SHOpenFolderAndSelectItems(i, 0, NULL, 0); ILFree(i); } }
static void command(int id) {
    if (id >= C_ROW && id < C_MORE) { model_toggle(M, id - C_ROW); return; }
    switch (id) {
    case C_IMAGE: ask(0, 0); break; case C_FOLDER: ask(1, 0); break; case C_SAVE: ask(1, 1); break; case C_ALL: model_all(M); break; case C_MORE: model_details(M); break; case C_MAIN: if (model_main(M)) show_games(); break; case C_SECOND: model_second(M); break;
    case C_CHANGE: { HMENU m = CreatePopupMenu(); AppendMenuW(m, 0, C_IMAGE, L"Choose disc image…"); AppendMenuW(m, 0, C_FOLDER, L"Choose folder…"); RECT r; GetWindowRect(btn_(C_CHANGE), &r); const int k = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTALIGN, r.right, r.bottom + px(2), 0, W, NULL); DestroyMenu(m); if (k) command(k); } break;
    }
}
static void drop(HDROP h) { wchar_t p[4096]; if (DragQueryFileW(h, 0, p, 4096)) model_source(M, utf8(p)); DragFinish(h); }
static void blit(HWND w, void (*f)(HDC, RECT), int from) {
    PAINTSTRUCT ps; HDC d = BeginPaint(w, &ps), m = CreateCompatibleDC(d); RECT r; GetClientRect(w, &r); r.bottom -= from; if (r.bottom < 1) r.bottom = 1; HBITMAP b = CreateCompatibleBitmap(d, r.right, r.bottom); SelectObject(m, b); f(m, r); BitBlt(d, 0, from, r.right, r.bottom, m, 0, 0, SRCCOPY); DeleteDC(m); DeleteObject(b); EndPaint(w, &ps);
}
static void roll(int to) { RECT r; GetClientRect(P, &r); if (to > tall - r.bottom) to = tall - r.bottom; if (to < 0) to = 0; if (to != scroll) { scroll = to; arrange(); } }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM l) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: if (w == P) blit(w, paint_panel, 0); else { RECT r; GetClientRect(P, &r); blit(w, paint_foot, r.bottom); } return 0;
    case WM_NOTIFY: if (((NMHDR *)l)->code == NM_CUSTOMDRAW) return paint_button((NMCUSTOMDRAW *)l); break;
    case WM_COMMAND: if (M && HIWORD(a) == BN_CLICKED && LOWORD(a) >= C_IMAGE) command(LOWORD(a)); return 0;
    case WM_DROPFILES: if (M) drop((HDROP)a); return 0;
    case WM_MOUSEWHEEL: roll(scroll - GET_WHEEL_DELTA_WPARAM(a) * px(60) / WHEEL_DELTA); return 0;
    case WM_VSCROLL: { SCROLLINFO s = {.cbSize = sizeof s, .fMask = SIF_ALL}; GetScrollInfo(w, SB_VERT, &s); const int k = LOWORD(a); roll(k == SB_THUMBTRACK ? s.nTrackPos : k == SB_LINEUP ? scroll - px(40) : k == SB_LINEDOWN ? scroll + px(40) : k == SB_PAGEUP ? scroll - (int)s.nPage : k == SB_PAGEDOWN ? scroll + (int)s.nPage : scroll); return 0; }
    case WM_SETFOCUS: break;
    }
    if (w == P || !M) return DefWindowProcW(w, m, a, l);
    switch (m) {
    case M_CHANGED: update(); return 0;
    case WM_TIMER: turn++; { RECT r = {0, px(Y.src) - scroll, px(WIDE), px(Y.rows + ROWH * VERSIONS) - scroll}; InvalidateRect(P, &r, FALSE); } return 0;
    case WM_SETTINGCHANGE: case WM_THEMECHANGED: colors(); arrange(); return 0;
    case WM_DPICHANGED: dpi = HIWORD(a); fonts(); SetWindowPos(W, NULL, ((RECT *)l)->left, ((RECT *)l)->top, 0, 0, SWP_NOSIZE | SWP_NOZORDER); arrange(); return 0;
    case WM_QUERYENDSESSION: return !model_busy(M);
    case WM_CLOSE: { ShowWindow(w, SW_HIDE); Model *k = M; M = NULL; model_stop(k); DestroyWindow(w); return 0; }
    }
    return DefWindowProcW(w, m, a, l);
}
static LRESULT CALLBACK over(HWND w, UINT m, WPARAM a, LPARAM l, UINT_PTR i, DWORD_PTR p) {       // a button: hover, and Enter presses it too
    (void)i; (void)p; if (m == WM_KEYDOWN && a == VK_RETURN) { SendMessageW(w, BM_CLICK, 0, 0); return 0; } if (m == WM_GETDLGCODE && l && ((MSG *)l)->wParam == VK_RETURN) return DLGC_WANTALLKEYS; if (m == WM_ERASEBKGND) return 1; if (m == WM_MOUSEWHEEL) return SendMessageW(P, m, a, l);
    if (m == WM_SETFOCUS && GetParent(w) == P) { RECT r, c; GetWindowRect(w, &r); MapWindowPoints(NULL, P, (POINT *)&r, 2); GetClientRect(P, &c); if (r.top < 0) roll(scroll + r.top - px(10)); else if (r.bottom > c.bottom) roll(scroll + r.bottom - c.bottom + px(10)); } return DefSubclassProc(w, m, a, l);
}
int WINAPI wWinMain(HINSTANCE in, HINSTANCE prev, wchar_t *cmd, int how) {
    (void)prev; Inst = in; BOOL (WINAPI *aw)(HANDLE) = (void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext"); if (aw) aw((HANDLE)-4); CoInitializeEx(NULL, COINIT_APARTMENTTHREADED); INITCOMMONCONTROLSEX ic = {sizeof ic, ICC_STANDARD_CLASSES}; InitCommonControlsEx(&ic);
    struct { UINT32 v; void *a; BOOL b, c; } gi = {1, NULL, 0, 0}; ULONG_PTR tok; GdiplusStartup(&tok, &gi, NULL); HRSRC rs = FindResourceW(in, MAKEINTRESOURCEW(2), (LPCWSTR)RT_RCDATA); if (rs) { const DWORD n = SizeofResource(in, rs); HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, n); memcpy(GlobalLock(g), LockResource(LoadResource(in, rs)), n); GlobalUnlock(g); IStream *st; if (SUCCEEDED(CreateStreamOnHGlobal(g, TRUE, &st))) GdipCreateBitmapFromStream(st, &icon); }
    WNDCLASSEXW c = {.cbSize = sizeof c, .lpfnWndProc = proc, .hInstance = in, .hIcon = LoadIconW(in, MAKEINTRESOURCEW(1)), .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW), .lpszClassName = L"JumpingTakeOff"}; RegisterClassExW(&c); c.lpszClassName = L"JumpingTakeOffPanel"; RegisterClassExW(&c);
    W = CreateWindowExW(WS_EX_CONTROLPARENT, L"JumpingTakeOff", L"Jumping Take Off", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 600, 700, NULL, NULL, in, NULL); UINT (WINAPI *gd)(HWND) = (void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"); if (gd) dpi = (int)gd(W); wchar_t e[8]; if (GetEnvironmentVariableW(L"JTO_DPI", e, 8)) dpi = _wtoi(e);
    P = CreateWindowExW(WS_EX_CONTROLPARENT, L"JumpingTakeOffPanel", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_VSCROLL, 0, 0, 10, 10, W, NULL, in, NULL); fonts(); colors();
    for (int i = C_IMAGE; i <= C_SECOND; i++) { const int box = i >= C_ROW && i < C_MORE, ft = i == C_MAIN || i == C_SECOND; B[i - C_IMAGE] = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_TABSTOP | (box ? BS_CHECKBOX : BS_PUSHBUTTON), 0, 0, 1, 1, ft ? W : P, (HMENU)(INT_PTR)i, in, NULL); SetWindowSubclass(B[i - C_IMAGE], over, 1, 0); }
    wchar_t self[4096], dir[MAX_PATH]; GetModuleFileNameW(NULL, self, 4096); char s8[4096], d8[4096]; strcpy(s8, utf8(self)); if (FAILED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, dir))) wcscpy(dir, L"C:"); snprintf(d8, sizeof d8, "%s\\Propeller Arena", utf8(dir));
    M = model_new(s8, SYS_WINDOWS, V_WINDOWS, d8, "", changed, NULL); DragAcceptFiles(W, TRUE); update(); RECT r, wa; GetWindowRect(W, &r); SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0); SetWindowPos(W, NULL, (wa.left + wa.right - r.right + r.left) / 2, (wa.top + wa.bottom - r.bottom + r.top) / 2, 0, 0, SWP_NOSIZE | SWP_NOZORDER); ShowWindow(W, how); SetFocus(btn_(C_IMAGE));
    if (cmd && *cmd) { int n; wchar_t **v = CommandLineToArgvW(GetCommandLineW(), &n); if (v && n > 1) model_source(M, utf8(v[1])); } MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) { if (!IsWindow(W)) break; if (!IsDialogMessageW(W, &m)) { TranslateMessage(&m); DispatchMessageW(&m); } } return 0;
}
