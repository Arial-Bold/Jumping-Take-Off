// The part of AppKit that mac.m uses, written out by hand (no SDK needed). Classes are looked up by name, so only the messages need their types.
#ifdef GNUSTEP                       // only for trying the window on Linux
#include "gnustep.h"
#else
#include <stddef.h>
#if defined(__aarch64__) 
typedef _Bool BOOL;
#define RIGHTALIGN 2
#define CENTERALIGN 1
#else
typedef signed char BOOL;
#define RIGHTALIGN 1
#define CENTERALIGN 2
#endif
#define YES ((BOOL)1)
#define NO ((BOOL)0)
#define nil ((id)0)
typedef struct objc_class *Class; typedef struct objc_object { Class isa; } *id; typedef struct objc_selector *SEL;
extern Class objc_getClass(const char *);
typedef unsigned long NSUInteger; typedef long NSInteger; typedef double CGFloat;
typedef struct CGPoint { CGFloat x, y; } NSPoint; typedef struct CGSize { CGFloat width, height; } NSSize; typedef struct CGRect { NSPoint origin; NSSize size; } NSRect;
extern id NSHomeDirectory(void);
__attribute__((objc_root_class))
@interface NSObject { Class isa; }
+ (id)alloc; - (id)init; - (id)retain; - (void)release; + (BOOL)respondsToSelector:(SEL)s; - (BOOL)respondsToSelector:(SEL)s; - (void)performSelectorOnMainThread:(SEL)s withObject:(id)o waitUntilDone:(BOOL)w;
@end
@interface NSObject (JTOUsed)
+ (id)string; + (id)stringWithUTF8String:(const char *)c; - (const char *)UTF8String; - (BOOL)isEqualToString:(id)s; + (id)arrayWithObject:(id)o; - (id)objectAtIndex:(NSUInteger)i; + (id)URLFromPasteboard:(id)p; - (id)path; - (id)URLs; + (id)mainBundle; - (id)pathForResource:(id)n ofType:(id)t; + (id)processInfo; - (id)beginActivityWithOptions:(unsigned long long)o reason:(id)r; - (void)endActivity:(id)a;
+ (id)sharedApplication; - (BOOL)setActivationPolicy:(NSInteger)p; - (void)setMainMenu:(id)m; - (void)setWindowsMenu:(id)m; - (void)setDelegate:(id)d; - (void)activateIgnoringOtherApps:(BOOL)y; - (void)run; - (BOOL)isActive; - (NSInteger)requestUserAttention:(NSUInteger)k; - (void)orderFrontStandardAboutPanel:(id)s; - (void)hide:(id)s; - (void)hideOtherApplications:(id)s; - (void)unhideAllApplications:(id)s; - (void)terminate:(id)s; - (void)performMiniaturize:(id)s; - (void)performClose:(id)s;
- (id)initWithTitle:(id)t; - (id)addItemWithTitle:(id)t action:(SEL)s keyEquivalent:(id)k; - (void)addItem:(id)i; + (id)separatorItem; - (void)setSubmenu:(id)m; - (void)setKeyEquivalentModifierMask:(NSUInteger)m;
+ (id)systemFontOfSize:(CGFloat)s weight:(CGFloat)w; + (id)labelColor; + (id)secondaryLabelColor; + (id)separatorColor; + (id)linkColor; + (id)systemRedColor; + (id)systemGreenColor; + (id)whiteColor; - (id)colorWithAlphaComponent:(CGFloat)a; - (void)setFill; - (void)setStroke;
+ (id)bezierPath; + (id)bezierPathWithRoundedRect:(NSRect)r xRadius:(CGFloat)x yRadius:(CGFloat)y; + (void)fillRect:(NSRect)r; - (void)moveToPoint:(NSPoint)p; - (void)lineToPoint:(NSPoint)p; - (void)setLineWidth:(CGFloat)w; - (void)setLineCapStyle:(NSUInteger)s; - (void)setLineJoinStyle:(NSUInteger)s; - (void)setLineDash:(const CGFloat *)d count:(NSInteger)n phase:(CGFloat)p; - (void)fill; - (void)stroke;
+ (id)imageNamed:(id)n; + (id)imageWithSystemSymbolName:(id)n accessibilityDescription:(id)d; - (void)drawInRect:(NSRect)r fromRect:(NSRect)f operation:(NSUInteger)o fraction:(CGFloat)a respectFlipped:(BOOL)y hints:(id)h;
- (id)initWithContentRect:(NSRect)r styleMask:(NSUInteger)m backing:(NSUInteger)b defer:(BOOL)d; - (void)setTitle:(id)t; - (id)title; - (void)setReleasedWhenClosed:(BOOL)y; - (void)setRestorable:(BOOL)y; - (void)setTitlebarAppearsTransparent:(BOOL)y; - (id)contentView; - (id)screen; + (id)mainScreen; - (NSRect)visibleFrame; - (NSRect)frameRectForContentRect:(NSRect)r; - (void)setFrame:(NSRect)r display:(BOOL)d animate:(BOOL)a; - (void)setDocumentEdited:(BOOL)y; - (void)center; - (void)makeKeyAndOrderFront:(id)s; - (void)orderOut:(id)s;
- (id)initWithFrame:(NSRect)r; - (void)addSubview:(id)v; - (NSRect)frame; - (void)setFrame:(NSRect)r; - (void)setHidden:(BOOL)y; - (void)setNeedsDisplay:(BOOL)y; - (NSPoint)convertPoint:(NSPoint)p fromView:(id)v; - (void)registerForDraggedTypes:(id)a; - (id)draggingPasteboard; - (NSPoint)locationInWindow;
- (void)setDrawsBackground:(BOOL)y; - (void)setBorderType:(NSUInteger)t; - (void)setHasVerticalScroller:(BOOL)y; - (void)setAutohidesScrollers:(BOOL)y; - (void)setScrollerStyle:(NSInteger)s; - (void)setAutomaticallyAdjustsContentInsets:(BOOL)y; - (void)setDocumentView:(id)v;
+ (id)labelWithString:(id)s; - (id)cell; - (void)setLineBreakMode:(NSUInteger)m; - (id)stringValue; - (void)setStringValue:(id)s; - (void)setFont:(id)f; - (void)setTextColor:(id)c; - (void)setAlignment:(NSInteger)a;
- (void)setTarget:(id)t; - (void)setAction:(SEL)s; - (void)setButtonType:(NSUInteger)t; - (void)setBezelStyle:(NSUInteger)s; - (void)setBordered:(BOOL)y; - (void)setContentTintColor:(id)c; - (void)setControlSize:(NSUInteger)s; - (void)setKeyEquivalent:(id)k; - (void)setEnabled:(BOOL)y; - (void)setState:(NSInteger)s; - (void)sizeToFit; - (void)setAccessibilityLabel:(id)s;
- (void)setIndeterminate:(BOOL)y; - (void)setMinValue:(double)v; - (void)setMaxValue:(double)v; - (void)setDoubleValue:(double)v; - (void)setStyle:(NSUInteger)s; - (void)setDisplayedWhenStopped:(BOOL)y; - (void)startAnimation:(id)s; - (void)stopAnimation:(id)s;
+ (id)openPanel; - (void)setCanChooseDirectories:(BOOL)y; - (void)setCanChooseFiles:(BOOL)y; - (void)setAllowsMultipleSelection:(BOOL)y; - (void)setCanCreateDirectories:(BOOL)y; - (void)setPrompt:(id)s; - (void)setMessage:(id)s; - (NSInteger)runModal; + (id)sharedWorkspace; - (BOOL)selectFile:(id)f inFileViewerRootedAtPath:(id)r;
@end
@interface NSView : NSObject { char room[8]; }
@end
#endif
