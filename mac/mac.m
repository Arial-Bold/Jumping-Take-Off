// The window on the Mac: the system's own buttons, check boxes and bars, so it looks the way that macOS version looks. Made without Apple's SDK, so what is used of AppKit is declared here.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../ui/model.h"
#include "appkit.h"
#define K(c) ((id)objc_getClass(#c))
static Model *M; static View V; static volatile int pending; static id W, P, Scroll, Foot, App, Awake; static int modern;       // modern: macOS 11 or later
enum { PAD = 24, WIDE = 600, CARD = WIDE - 2 * PAD, ROWH = 52, FOOTH = 74, TOP = 2 };
static struct { double src, srch, head, rows, more, det, deth, save, end; } Y;
static id s_(const char *c) { id s = [K(NSString) stringWithUTF8String:c]; return s ? s : [K(NSString) string]; }
static const char *c_(id s) { const char *c = [s UTF8String]; return c ? c : ""; }
static NSRect rc(double x, double y, double w, double h) { NSRect r = {{x, y}, {w, h}}; return r; }
// ---- labels: real ones, so that VoiceOver reads them
enum { BODY, SMALL, BOLD, BIG }; enum { INK, GRAY, RED }; enum { LEFT, RIGHT, CENTER };
enum { L_TITLE, L_SUB, L_COPY, L_DROP, L_HINT, L_SRC, L_SRC2, L_LIST, L_SAVE, L_SAVE2, L_FOOT, L_ROW, L_LINE = L_ROW + 3 * VERSIONS, L_ALL = L_LINE + 2 * LINES };
static id L[L_ALL], font[4], color[3];
static void lab(int i, int on, const char *t, double x, double y, double w, double h, int f, int c, int al) {
    id l = L[i]; if (!l) { l = L[i] = [[K(NSTextField) labelWithString:s_("")] retain]; [[l cell] setLineBreakMode:i == L_SAVE2 || i == L_SRC ? 5 : i == L_HINT || i == L_FOOT ? 0 : 4]; [i == L_FOOT ? Foot : P addSubview:l]; }
    [l setHidden:!on]; if (!on) return; id s = s_(t); if (![[l stringValue] isEqualToString:s]) [l setStringValue:s]; [l setFont:font[f]]; [l setTextColor:color[c]]; [l setAlignment:al == LEFT ? 0 : al == RIGHT ? RIGHTALIGN : CENTERALIGN]; [l setFrame:rc(x - 2, y, w + 4, h)];
}
// ---- buttons
enum { B_CHOOSE, B_CHANGE, B_ALL, B_TRI, B_MORE, B_SAVE, B_MAIN, B_SECOND, B_ROW, B_COUNT = B_ROW + VERSIONS }; static id B[B_COUNT], Bar, Spin;
static void but(int i, int on, int able, const char *t, double right, double mid, int center) {      // right: its right edge (or its middle)
    id b = B[i]; [b setHidden:!on]; if (!on) return; id s = s_(t); if (![[b title] isEqualToString:s]) [b setTitle:s]; [b setEnabled:able]; [b sizeToFit]; NSRect f = [b frame]; f.size.width += i == B_ALL || i == B_MORE ? 0 : i >= B_MAIN ? 16 : 6; f.origin.x = center ? right - f.size.width / 2 : right - f.size.width; f.origin.y = mid - f.size.height / 2; [b setFrame:f];
}
static id shape(NSRect r, double k) { return [K(NSBezierPath) bezierPathWithRoundedRect:r xRadius:k yRadius:k]; }
static void tick(double x, double y) {          // a green circle with a check mark, 20 wide
    [[K(NSColor) systemGreenColor] setFill]; [shape(rc(x, y, 20, 20), 10) fill]; id p = [K(NSBezierPath) bezierPath]; NSPoint a = {x + 5.6, y + 10.4}, b = {x + 8.8, y + 13.6}, c = {x + 14.4, y + 6.9}; [p moveToPoint:a]; [p lineToPoint:b]; [p lineToPoint:c]; [p setLineWidth:1.9]; [p setLineCapStyle:1]; [p setLineJoinStyle:1]; [[K(NSColor) whiteColor] setStroke]; [p stroke];
}
static void places(void) {
    const int pick = V.state <= S_READY; double y = TOP + 76; y += 20; Y.src = y; Y.srch = V.state == S_START ? 150 : ROWH; y += Y.srch + 20; Y.head = y; y += 20; Y.rows = y; y += ROWH * VERSIONS + 20; Y.more = Y.det = -1;
    if (!pick) { Y.more = y; y += 22; if (V.details && V.lines) { Y.det = y + 4; Y.deth = V.lines * 21 + 22; y = Y.det + Y.deth; } y += 14; }
    Y.save = V.state == S_BUILDING ? -1 : y; if (Y.save >= 0) y += ROWH + 20; Y.end = y;
}
static void arrange(void) {
    places(); const int s = V.state, start = s == S_START, pick = s <= S_READY, work = s == S_BUILDING; const double in = PAD + 14, right = WIDE - PAD - 14;
    lab(L_TITLE, 1, "Jumping Take Off", PAD + 62, TOP + 5, 440, 28, BIG, INK, LEFT); lab(L_SUB, 1, "Builds Propeller Arena " VER " from your own copy of the game", PAD + 62, TOP + 31, 440, 17, SMALL, GRAY, LEFT); lab(L_COPY, 1, "Your Copy of the Game", PAD, Y.src - 23, 300, 17, BOLD, INK, LEFT);
    lab(L_DROP, start, "Drop your disc image or Preflight folder here", PAD, Y.src + 52, CARD, 18, BODY, INK, CENTER); lab(L_HINT, start, V.hint, PAD + 16, Y.src + 72, CARD - 32, 32, SMALL, V.hint_wrong ? RED : GRAY, CENTER); but(B_CHOOSE, start, 1, "Choose…", WIDE / 2., Y.src + 122, 1);
    lab(L_SRC, !start, V.source, in + 32, Y.src + 9, 340, 17, BODY, INK, LEFT); lab(L_SRC2, !start, V.source_sub, in + 32, Y.src + 26, 380, 16, SMALL, GRAY, LEFT); but(B_CHANGE, s == S_READY, 1, "Change…", right, Y.src + ROWH / 2., 0);
    lab(L_LIST, 1, V.list_title, PAD, Y.head - 3, 300, 17, BOLD, INK, LEFT); but(B_ALL, V.all_shown, 1, V.all, WIDE - PAD, Y.head + 5, 0); double sx = -1, sy = 0; if (V.source_icon == I_BUSY && !start) { sx = in; sy = Y.src; }
    for (int i = 0; i < VERSIONS; i++) {
        const Row *r = V.row + i; const double y = Y.rows + ROWH * i; [B[B_ROW + i] setHidden:!pick]; [B[B_ROW + i] setState:r->icon == I_CHECKED]; [B[B_ROW + i] setFrame:rc(in - 2, y + 16, 22, 20)]; const double x = in + (pick ? 28 : 32);
        lab(L_ROW + 3 * i, 1, r->title, x, y + 9, 320, 17, BODY, INK, LEFT); lab(L_ROW + 3 * i + 1, 1, r->sub, x, y + 26, 340, 16, SMALL, GRAY, LEFT); lab(L_ROW + 3 * i + 2, r->right[0] != 0, r->right, right - 130, y + 18, 130, 16, SMALL, GRAY, RIGHT); if (r->icon == I_BUSY) { sx = in; sy = y; }
    }
    [Spin setHidden:sx < 0]; if (sx >= 0) { [Spin setFrame:rc(sx + 2, sy + 18, 16, 16)]; [Spin startAnimation:nil]; } else [Spin stopAnimation:nil];
    [B[B_TRI] setHidden:pick]; [B[B_MORE] setHidden:pick]; if (!pick) { but(B_MORE, 1, 1, V.details ? "Hide Details" : "Show Details", 0, Y.more + 11, 0); NSRect f = [B[B_MORE] frame]; f.origin.x = PAD + 16; [B[B_MORE] setFrame:f]; [B[B_TRI] setState:V.details]; [B[B_TRI] setFrame:rc(PAD - 2, Y.more + 4, 14, 14)]; }
    for (int i = 0; i < LINES; i++) { const int on = Y.det >= 0 && i < V.lines, c = i == V.lines - 1 && work ? INK : GRAY; lab(L_LINE + 2 * i, on, V.line[i][0], in, Y.det + 11 + 21 * i, 360, 17, SMALL, c, LEFT); lab(L_LINE + 2 * i + 1, on, V.line[i][1], right - 150, Y.det + 11 + 21 * i, 150, 17, SMALL, c, RIGHT); }
    lab(L_SAVE, Y.save >= 0, V.save_title, in, Y.save + 9, 200, 17, BODY, INK, LEFT); lab(L_SAVE2, Y.save >= 0, V.save, in, Y.save + 26, 400, 16, SMALL, GRAY, LEFT); but(B_SAVE, pick, 1, "Change…", right, Y.save + ROWH / 2., 0);
    const double fm = 26; but(B_MAIN, !work, V.main_on, V.main, WIDE - PAD, fm, 0); double edge = work ? WIDE - PAD : [B[B_MAIN] frame].origin.x - 8; but(B_SECOND, V.second[0] != 0, 1, V.second, edge, fm, 0); if (V.second[0]) edge = [B[B_SECOND] frame].origin.x - 8; const double fw = edge - PAD - 12, two = V.foot_wrong ? 8 : 0;
    lab(L_FOOT, 1, V.foot, PAD, work ? fm - 15 : fm - 8 - two, fw, 16 + 2 * two, SMALL, V.foot_wrong ? RED : GRAY, LEFT); [Bar setHidden:!work]; if (work) { [Bar setFrame:rc(PAD, fm + 2, fw, 12)]; [Bar setDoubleValue:V.part]; }
    // the window keeps its upper edge; what doesn't fit on the screen scrolls
    NSRect win = [W frame], vis = [([W screen] ? [W screen] : [K(NSScreen) mainScreen]) visibleFrame], all = [W frameRectForContentRect:rc(0, 0, WIDE, Y.end + FOOTH)]; double h = all.size.height; if (h > vis.size.height) h = vis.size.height; const double bar = all.size.height - (Y.end + FOOTH), view = h - bar - FOOTH;
    NSRect n = rc(win.origin.x, win.origin.y + win.size.height - h, WIDE, h); if (n.origin.y < vis.origin.y) n.origin.y = vis.origin.y; if (n.size.height != win.size.height || n.origin.y != win.origin.y) [W setFrame:n display:YES animate:NO];
    [Scroll setFrame:rc(0, FOOTH, WIDE, view)]; [Foot setFrame:rc(0, 0, WIDE, FOOTH)]; [P setFrame:rc(0, 0, WIDE, Y.end)]; [P setNeedsDisplay:YES]; [W setDocumentEdited:NO];
}
static void update(void) {
    if (!M) return; const int old = V.state; model_view(M, &V); arrange(); if (V.state == S_BUILDING && !Awake) Awake = [[[K(NSProcessInfo) processInfo] beginActivityWithOptions:0x00FFFFFFULL reason:s_("Building")] retain]; else if (V.state != S_BUILDING && Awake) { [[K(NSProcessInfo) processInfo] endActivity:Awake]; [Awake release]; Awake = nil; }
    if (V.state == S_DONE && old == S_BUILDING && ![App isActive]) [App requestUserAttention:10];
}
static void changed(void *p) { (void)p; if (__sync_lock_test_and_set(&pending, 1)) return; id pool = [[K(NSAutoreleasePool) alloc] init]; [P performSelectorOnMainThread:@selector(jtoChanged:) withObject:nil waitUntilDone:NO]; [pool release]; }
static void ask(int save) {
    id o = [K(NSOpenPanel) openPanel]; [o setCanChooseDirectories:YES]; [o setCanChooseFiles:!save]; [o setAllowsMultipleSelection:NO]; [o setCanCreateDirectories:save]; [o setPrompt:s_("Choose")]; [o setMessage:s_(save ? "Choose where to save the games" : "Choose your disc image, or the folder Preflight made")];
    if ([o runModal] != 1) return; id u = [[o URLs] objectAtIndex:0]; if (!u || !M) return; if (save) model_folder(M, c_([u path])); else model_source(M, c_([u path]));
}
@interface JTOPanel : NSView
@end
@implementation JTOPanel
- (BOOL)isFlipped { return YES; }
- (void)jtoChanged:(id)x { __sync_lock_release(&pending); update(); }
- (void)drawRect:(NSRect)d {
    if (!W || !Y.end) return; id fill = [[K(NSColor) labelColor] colorWithAlphaComponent:.05], line = [K(NSColor) separatorColor];
    id ic = [K(NSImage) imageNamed:s_("picture")]; [ic drawInRect:rc(PAD, TOP + 3, 48, 48) fromRect:rc(0, 0, 0, 0) operation:2 fraction:1 respectFlipped:YES hints:nil];
    if (V.state == S_START) {
        [[[K(NSColor) labelColor] colorWithAlphaComponent:.025] setFill]; id p = shape(rc(PAD + .5, Y.src + .5, CARD - 1, Y.srch - 1), 12); [p fill]; const double dash[] = {4, 3}; [p setLineDash:dash count:2 phase:0]; [[[K(NSColor) labelColor] colorWithAlphaComponent:.25] setStroke]; [p stroke];
        [[K(NSColor) secondaryLabelColor] setStroke]; const double m = WIDE / 2., y = Y.src + 32; static const double k[] = {11, 3.2}; for (int i = 0; i < 2; i++) { id c = shape(rc(m - k[i], y - k[i], 2 * k[i], 2 * k[i]), k[i]); [c setLineWidth:1.5]; [c stroke]; }
    } else { [fill setFill]; [shape(rc(PAD, Y.src, CARD, Y.srch), 12) fill]; if (V.source_icon == I_OK) tick(PAD + 14, Y.src + 16); }
    [fill setFill]; [shape(rc(PAD, Y.rows, CARD, ROWH * VERSIONS), 12) fill]; for (int i = 0; i < VERSIONS; i++) { if (V.row[i].icon == I_OK) tick(PAD + 14, Y.rows + ROWH * i + 16); if (i) { [line setFill]; [K(NSBezierPath) fillRect:rc(PAD, Y.rows + ROWH * i, CARD, 1)]; } }
    [fill setFill]; if (Y.det >= 0) [shape(rc(PAD, Y.det, CARD, Y.deth), 12) fill]; if (Y.save >= 0) [shape(rc(PAD, Y.save, CARD, ROWH), 12) fill];
}
- (void)mouseDown:(id)e { const NSPoint p = [self convertPoint:[e locationInWindow] fromView:nil]; if (M && V.state <= S_READY && p.x > PAD && p.x < WIDE - PAD && p.y >= Y.rows && p.y < Y.rows + ROWH * VERSIONS) model_toggle(M, (int)((p.y - Y.rows) / ROWH)); }
- (BOOL)acceptsFirstMouse:(id)e { return NO; }
- (void)pressed:(id)b {
    if (!M) return; for (int i = 0; i < B_COUNT; i++) if (b == B[i]) {
        if (i >= B_ROW) { model_toggle(M, i - B_ROW); return; }
        switch (i) { case B_CHOOSE: case B_CHANGE: ask(0); break; case B_ALL: model_all(M); break; case B_TRI: case B_MORE: model_details(M); break; case B_SAVE: ask(1); break; case B_MAIN: if (model_main(M)) [[K(NSWorkspace) sharedWorkspace] selectFile:s_(model_shown(M)) inFileViewerRootedAtPath:s_("")]; break; case B_SECOND: model_second(M); break; }
    }
}
- (NSUInteger)draggingEntered:(id)i { return V.state <= S_READY && V.state != S_LOOKING ? 1 : 0; }
- (BOOL)performDragOperation:(id)i { id u = [K(NSURL) URLFromPasteboard:[i draggingPasteboard]]; if (!u || !M) return NO; model_source(M, c_([u path])); return YES; }
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(id)a { return YES; }
- (BOOL)applicationSupportsSecureRestorableState:(id)a { return YES; }
- (void)applicationWillTerminate:(id)n { [W orderOut:nil]; Model *m = M; M = NULL; if (m) model_stop(m); }
- (BOOL)application:(id)a openFile:(id)f { if (M) model_source(M, c_(f)); return M != NULL; }
@end
@interface JTOFoot : NSView
@end
@implementation JTOFoot
- (BOOL)isFlipped { return YES; }
@end
static id item(id menu, const char *t, SEL s, const char *key, unsigned long mods) { id i = [menu addItemWithTitle:s_(t) action:s keyEquivalent:s_(key)]; if (mods) [i setKeyEquivalentModifierMask:mods]; return i; }
static id submenu(id bar, const char *t) { id m = [[K(NSMenu) alloc] initWithTitle:s_(t)], i = [bar addItemWithTitle:s_(t) action:NULL keyEquivalent:s_("")]; [i setSubmenu:m]; return m; }
int main(int n, char **v) {
    id pool = [[K(NSAutoreleasePool) alloc] init]; App = [K(NSApplication) sharedApplication]; [App setActivationPolicy:0]; modern = [K(NSImage) respondsToSelector:@selector(imageWithSystemSymbolName:accessibilityDescription:)];
    id bar = [[K(NSMenu) alloc] initWithTitle:s_("")], m = submenu(bar, "Jumping Take Off"); item(m, "About Jumping Take Off", @selector(orderFrontStandardAboutPanel:), "", 0); [m addItem:[K(NSMenuItem) separatorItem]]; item(m, "Hide Jumping Take Off", @selector(hide:), "h", 0); item(m, "Hide Others", @selector(hideOtherApplications:), "h", 1 << 20 | 1 << 19); item(m, "Show All", @selector(unhideAllApplications:), "", 0); [m addItem:[K(NSMenuItem) separatorItem]]; item(m, "Quit Jumping Take Off", @selector(terminate:), "q", 0);
    m = submenu(bar, "Window"); item(m, "Minimize", @selector(performMiniaturize:), "m", 0); item(m, "Close", @selector(performClose:), "w", 0); [App setMainMenu:bar]; [App setWindowsMenu:m];
    static const double size[] = {13, 11, 13, 20}, weight[] = {0, 0, .3, .4}; for (int i = 0; i < 4; i++) font[i] = [[K(NSFont) systemFontOfSize:size[i] weight:weight[i]] retain]; color[INK] = [[K(NSColor) labelColor] retain]; color[GRAY] = [[K(NSColor) secondaryLabelColor] retain]; color[RED] = [[K(NSColor) systemRedColor] retain];
    id w = [[K(NSWindow) alloc] initWithContentRect:rc(0, 0, WIDE, 620) styleMask:7 backing:2 defer:YES]; [w setTitle:s_("Jumping Take Off")]; [w setReleasedWhenClosed:NO]; [w setRestorable:NO]; if ([w respondsToSelector:@selector(setTitlebarAppearsTransparent:)]) [w setTitlebarAppearsTransparent:YES];
    P = [[JTOPanel alloc] initWithFrame:rc(0, 0, WIDE, 500)]; Foot = [[JTOFoot alloc] initWithFrame:rc(0, 0, WIDE, FOOTH)]; Scroll = [[K(NSScrollView) alloc] initWithFrame:rc(0, FOOTH, WIDE, 500)]; [Scroll setDrawsBackground:NO]; [Scroll setBorderType:0]; [Scroll setHasVerticalScroller:YES]; [Scroll setAutohidesScrollers:YES]; [Scroll setScrollerStyle:1]; if ([Scroll respondsToSelector:@selector(setAutomaticallyAdjustsContentInsets:)]) [Scroll setAutomaticallyAdjustsContentInsets:NO]; [Scroll setDocumentView:P]; [[w contentView] addSubview:Scroll]; [[w contentView] addSubview:Foot];
    for (int i = 0; i < B_COUNT; i++) {
        id b = B[i] = [[K(NSButton) alloc] initWithFrame:rc(0, 0, 80, 32)]; [b setTarget:P]; [b setAction:@selector(pressed:)]; [b setTitle:s_("")]; if (i >= B_ROW) { [b setButtonType:3]; char t[300]; View *q = &V; (void)q; static const char *const a[] = {"Mac (Apple Silicon)", "Mac (Intel)", "Linux", "Windows"}; snprintf(t, sizeof t, "%s", a[i - B_ROW]); if ([b respondsToSelector:@selector(setAccessibilityLabel:)]) [b setAccessibilityLabel:s_(t)]; }
        else if (i == B_TRI) { [b setBezelStyle:5]; [b setButtonType:1]; if ([b respondsToSelector:@selector(setAccessibilityLabel:)]) [b setAccessibilityLabel:s_("Details")]; } else if (i == B_ALL || i == B_MORE) { [b setBordered:NO]; [b setButtonType:7]; [b setFont:font[SMALL]]; if (i == B_ALL && [b respondsToSelector:@selector(setContentTintColor:)]) [b setContentTintColor:[K(NSColor) linkColor]]; }
        else { [b setBezelStyle:1]; [b setButtonType:7]; if (i >= B_MAIN && modern) [b setControlSize:3]; } [i == B_MAIN || i == B_SECOND ? Foot : P addSubview:b];
    }
    [B[B_MAIN] setKeyEquivalent:s_("\r")]; [B[B_SECOND] setKeyEquivalent:s_("\033")]; Bar = [[K(NSProgressIndicator) alloc] initWithFrame:rc(0, 0, 100, 12)]; [Bar setIndeterminate:NO]; [Bar setMinValue:0]; [Bar setMaxValue:1]; [Foot addSubview:Bar]; Spin = [[K(NSProgressIndicator) alloc] initWithFrame:rc(0, 0, 16, 16)]; [Spin setStyle:1]; [Spin setControlSize:1]; [Spin setDisplayedWhenStopped:NO]; [P addSubview:Spin];
    char home[4096], folder[4200]; snprintf(home, sizeof home, "%s", c_(NSHomeDirectory())); snprintf(folder, sizeof folder, "%s/Desktop/Propeller Arena", home); id con = [[K(NSBundle) mainBundle] pathForResource:s_("content") ofType:s_("bin")];
#if defined(__aarch64__)
    const int here = V_MAC_ARM;
#else
    const int here = V_MAC_INTEL;
#endif
    W = w; M = model_new(con ? c_(con) : "content.bin", SYS_MAC, here, folder, "Desktop, in the folder “Propeller Arena”", changed, NULL); [P registerForDraggedTypes:[K(NSArray) arrayWithObject:s_("public.file-url")]]; [App setDelegate:P]; update(); [w center]; [w makeKeyAndOrderFront:nil]; [App activateIgnoringOtherApps:YES];
    if (n > 1 && v[1][0] == '/') model_source(M, v[1]); [pool release]; [App run]; return 0;
}
