// SnowDesk per Mac (sperimentale). Una finestra per schermo, sotto le icone della Scrivania; il motore gira su una coda sua.
// Le posizioni delle icone si chiedono al Finder (serve il consenso della persona). Nessuna connessione di rete.
#import <Carbon/Carbon.h>
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <ServiceManagement/ServiceManagement.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <objc/runtime.h>
#include <memory>
#include "host.h"

static bool debugOn() { static const bool d = getenv("SNOWDESK_DEBUG") != nullptr; return d; }
#define DBG(...) do { if (debugOn()) { fprintf(stderr, "SNOWDESK " __VA_ARGS__); fputc('\n', stderr); } } while (0)
static NSString* T(NSString* it, NSString* en) { static const BOOL ital = [NSLocale.preferredLanguages.firstObject hasPrefix:@"it"]; return ital ? it : en; }

// ---------------------------------------------------------------- preferenze (i primi nell'ordine di Host::NPARAM)
static NSArray<NSString*>* const kEngine() { static NSArray* a = @[ @"snow", @"wind", @"iconSnow", @"hold", @"pointer", @"mount", @"height", @"lift", @"tow", @"ski", @"skiFloor", @"skiMount", @"skiAmount", @"skiFall", @"cat", @"catFloor", @"catMount", @"catMode", @"catHi", @"catLo", @"catEvery" ]; return a; }
static NSDictionary* defaultsTable() { return @{ @"snow" : @100, @"wind" : @100, @"iconSnow" : @1, @"hold" : @100, @"pointer" : @1, @"mount" : @1, @"height" : @100, @"lift" : @1, @"tow" : @1, @"ski" : @1, @"skiFloor" : @1, @"skiMount" : @1, @"skiAmount" : @1, @"skiFall" : @1, @"cat" : @1, @"catFloor" : @1, @"catMount" : @1, @"catMode" : @0, @"catHi" : @25, @"catLo" : @10, @"catEvery" : @60, @"own" : @0, @"sky" : @0, @"seed" : @7, @"fps" : @30 }; }
static int pref(NSString* k) { return (int)[NSUserDefaults.standardUserDefaults integerForKey:k]; }

struct Icon { std::string key; double x, y, size; NSString* ext; bool folder; };      // centro, in punti, origine in alto a sinistra dello schermo principale

// ---------------------------------------------------------------- uno schermo
@interface SnowScreen : NSObject
@property(nonatomic, strong) NSScreen* screen;
- (instancetype)initWithScreen:(NSScreen*)s;
- (void)layout;
- (void)params;
- (void)start;
- (double)scale;
- (void)close;
- (void)run:(void (^)(Host&))job;
- (void)icons:(const std::vector<Icon>&)list;
- (void)moveFrom:(NSPoint)a to:(NSPoint)b dt:(float)dt;
- (BOOL)contains:(NSPoint)p;
@end

@implementation SnowScreen {
    NSWindow* _win; NSView* _view; dispatch_queue_t _q; dispatch_source_t _timer; std::shared_ptr<Host> _h; double _k; BOOL _visible; CFTimeInterval _last; int _busy;
    NSMutableDictionary<NSString*, NSData*>* _shapes;
}
- (instancetype)initWithScreen:(NSScreen*)s {
    self = [super init]; _screen = s; _h = std::make_shared<Host>(); _shapes = [NSMutableDictionary new]; _k = 1;
    _q = dispatch_queue_create("snow", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_UTILITY, 0));
    _win = [[NSWindow alloc] initWithContentRect:s.frame styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
    _win.releasedWhenClosed = NO; _win.level = CGWindowLevelForKey(kCGDesktopWindowLevelKey);      // sopra lo sfondo, sotto le icone
    _win.ignoresMouseEvents = YES; _win.hasShadow = NO; _win.opaque = YES; _win.backgroundColor = NSColor.blackColor; _win.canHide = NO;
    _win.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorIgnoresCycle;
    _view = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, s.frame.size.width, s.frame.size.height)]; _view.wantsLayer = YES; _view.layer.contentsGravity = kCAGravityResize; _view.layer.opaque = YES; _win.contentView = _view;
    [self params]; [self layout]; [_win orderFront:nil];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(occlusion) name:NSWindowDidChangeOcclusionStateNotification object:_win];
    _visible = YES; [self start]; return self;
}
- (void)run:(void (^)(Host&))job { auto h = _h; dispatch_async(_q, ^{ job(*h); }); }
// Coperta del tutto dalle finestre: ci si ferma.
- (void)occlusion { BOOL v = (_win.occlusionState & NSWindowOcclusionStateVisible) != 0; if (v != _visible) { _visible = v; DBG("visibile %d", v); [self start]; } }
- (void)start {
    if (_timer) { dispatch_source_cancel(_timer); _timer = nil; }
    if (!_visible) return;
    const int fps = std::max(10, std::min(60, pref(@"fps"))); _last = CACurrentMediaTime(); _timer = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, _q);
    dispatch_source_set_timer(_timer, DISPATCH_TIME_NOW, NSEC_PER_SEC / fps, NSEC_PER_MSEC * 3); __weak SnowScreen* w = self; dispatch_source_set_event_handler(_timer, ^{ [w tick]; }); dispatch_resume(_timer);
}
- (void)tick {
    Host& h = *_h; const CFTimeInterval now = CACurrentMediaTime(); const float dt = std::min(.05, std::max(.001, now - _last)); _last = now; if (!h.w) return;
    h.step(dt); h.render();
    NSData* d = [NSData dataWithBytes:h.px.data() length:h.px.size() * 4]; static CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB); CGDataProviderRef p = CGDataProviderCreateWithCFData((__bridge CFDataRef)d);
    CGImageRef im = CGImageCreate(h.w, h.h, 8, 32, (size_t)h.w * 4, cs, kCGBitmapByteOrder32Little | (CGBitmapInfo)kCGImageAlphaNoneSkipFirst, p, nullptr, true, kCGRenderingIntentDefault); CGDataProviderRelease(p);
    id obj = (__bridge_transfer id)im; CALayer* l = _view.layer; dispatch_async(dispatch_get_main_queue(), ^{ [CATransaction begin]; [CATransaction setDisableActions:YES]; l.contents = obj; [CATransaction commit]; });
}
- (void)params { int v[Host::NPARAM]; for (int i = 0; i < Host::NPARAM; i++) v[i] = pref(kEngine()[i]); std::vector<int> a(v, v + Host::NPARAM); const int sky = pref(@"sky"); [self run:^(Host& h) { h.apply(a.data()); h.setSky(sky); }]; }
- (void)layout {
    const NSRect f = _screen.frame, vis = _screen.visibleFrame; [_win setFrame:f display:YES]; _view.frame = NSMakeRect(0, 0, f.size.width, f.size.height);
    _k = _screen.backingScaleFactor; _k *= std::min(1.0, 2560 / (f.size.width * _k));                 // schermi molto fitti: ingrandisce la scheda grafica
    const int w = (int)lround(f.size.width * _k), hh = (int)lround(f.size.height * _k), fl = (int)lround((f.size.height - std::max(0.0, vis.origin.y - f.origin.y)) * _k);   // la base sta sopra il Dock
    std::vector<uint32_t> img; if (pref(@"own")) img = [self wallpaper:w h:hh]; const float S = (float)_k; const uint32_t seed = (uint32_t)pref(@"seed");
    DBG("schermo %dx%d base %d scala %.2f", w, hh, fl, _k);
    [self run:^(Host& h) { const bool first = !h.w; h.resize(w, hh, fl, S, seed, img.size() == (size_t)w * hh ? img.data() : nullptr); if (first) h.advance(20); }];
}
- (std::vector<uint32_t>)wallpaper:(int)w h:(int)hh {
    std::vector<uint32_t> v; NSURL* u = [NSWorkspace.sharedWorkspace desktopImageURLForScreen:_screen]; NSImage* im = u ? [[NSImage alloc] initWithContentsOfURL:u] : nil; if (!im || im.size.width < 1) return v;
    v.resize((size_t)w * hh); CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB); CGContextRef c = CGBitmapContextCreate(v.data(), w, hh, 8, (size_t)w * 4, cs, kCGBitmapByteOrder32Little | (CGBitmapInfo)kCGImageAlphaNoneSkipFirst); CGColorSpaceRelease(cs); if (!c) { v.clear(); return v; }
    [NSGraphicsContext saveGraphicsState]; NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:c flipped:NO]; const double k = std::max(w / im.size.width, hh / im.size.height), iw = im.size.width * k, ih = im.size.height * k;
    [im drawInRect:NSMakeRect((w - iw) / 2, (hh - ih) / 2, iw, ih) fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1]; [NSGraphicsContext restoreGraphicsState]; CGContextRelease(c); return v;
}
// Profilo superiore dell'icona generica del suo tipo: cosi' non serve aprire i file della Scrivania.
- (std::vector<float>)shape:(const Icon&)i px:(int)px {
    NSString* key = [NSString stringWithFormat:@"%@/%d/%d", i.ext, i.folder, px]; NSData* hit = _shapes[key];
    if (!hit) {
        NSImage* im = nil; UTType* t = i.folder ? UTTypeFolder : i.ext.length ? [UTType typeWithFilenameExtension:i.ext] : UTTypeData; im = [NSWorkspace.sharedWorkspace iconForContentType:t ?: UTTypeData];
        std::vector<uint32_t> v((size_t)px * px); CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB(); CGContextRef c = CGBitmapContextCreate(v.data(), px, px, 8, (size_t)px * 4, cs, kCGBitmapByteOrder32Little | (CGBitmapInfo)kCGImageAlphaPremultipliedFirst); CGColorSpaceRelease(cs);
        std::vector<float> b(px, NOBASE); int n = 0;
        if (c) { [NSGraphicsContext saveGraphicsState]; NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:c flipped:NO]; [im drawInRect:NSMakeRect(0, 0, px, px)]; [NSGraphicsContext restoreGraphicsState]; CGContextRelease(c);
            for (int x = 0; x < px; x++) for (int y = 0; y < px; y++) if ((v[(size_t)y * px + x] >> 24) > 150) { b[x] = (float)y; n++; break; } }
        if (n < px / 6) b = iconShape(px, 2);
        hit = [NSData dataWithBytes:b.data() length:b.size() * sizeof(float)]; _shapes[key] = hit;
    }
    const float* f = (const float*)hit.bytes; return std::vector<float>(f, f + px);
}
- (void)icons:(const std::vector<Icon>&)list {
    struct P { std::string key; float x, y; std::vector<float> base; }; auto out = std::make_shared<std::vector<P>>(); const NSRect f = _screen.frame; const double mainH = NSScreen.screens.firstObject.frame.size.height, top = mainH - NSMaxY(f);
    for (auto& i : list) {
        const double x = i.x - f.origin.x, y = i.y - top; if (x < 0 || y < 0 || x >= f.size.width || y >= f.size.height) continue;
        const int px = std::max(8, (int)lround(i.size * _k)); out->push_back({ i.key, (float)round((x - i.size / 2) * _k), (float)round((y - i.size / 2) * _k), [self shape:i px:px] });
    }
    [self run:^(Host& h) { h.beginIcons(); for (auto& p : *out) h.place(p.key, p.x, p.y, p.base); h.endIcons(); }];
}
- (BOOL)contains:(NSPoint)p { return NSPointInRect(p, _screen.frame); }
- (CGPoint)local:(NSPoint)p { const NSRect f = _screen.frame; return CGPointMake((p.x - f.origin.x) * _k, (NSMaxY(f) - p.y) * _k); }
- (void)moveFrom:(NSPoint)a to:(NSPoint)b dt:(float)dt { const CGPoint p = [self local:a], q = [self local:b]; [self run:^(Host& h) { h.W.brush(p.x, p.y, q.x, q.y, dt); }]; }
- (double)scale { return _k; }
- (void)close { if (_timer) dispatch_source_cancel(_timer); _timer = nil; [NSNotificationCenter.defaultCenter removeObserver:self]; [_win close]; }
@end

// ---------------------------------------------------------------- impostazioni
typedef NSString* (^Why)(void);          // nil = attiva; altrimenti il motivo per cui e' spenta
@interface Flip : NSView
@end
@implementation Flip
- (BOOL)isFlipped { return YES; }
@end

@interface App : NSObject <NSApplicationDelegate, NSWindowDelegate>
@end

static App* gApp;
static const double PW = 520;

@implementation App {
    NSMutableArray<SnowScreen*>* _screens; NSStatusItem* _item; NSWindow* _set; Flip* _body; double _y; NSMutableArray<void (^)(void)>* _refresh;
    std::vector<Icon> _icons; BOOL _asking, _denied; NSTimer* _poll; NSPoint _lastP, _press; NSTimeInterval _lastT, _overT; BOOL _over, _drag; std::string _held; double _vx, _vy; EventHotKeyRef _hot; BOOL _hotOk;
}
- (void)applicationDidFinishLaunching:(NSNotification*)n {
    gApp = self; [NSUserDefaults.standardUserDefaults registerDefaults:defaultsTable()]; _screens = [NSMutableArray new];
    for (NSScreen* s in NSScreen.screens) [_screens addObject:[[SnowScreen alloc] initWithScreen:s]];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(rebuild) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    _item = [NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength]; NSImage* im = [NSImage imageWithSystemSymbolName:@"snowflake" accessibilityDescription:@"SnowDesk"]; [im setTemplate:YES]; _item.button.image = im; _item.button.toolTip = @"SnowDesk";
    EventTypeSpec ev = { kEventClassKeyboard, kEventHotKeyPressed }; InstallApplicationEventHandler(&hotkey, 1, &ev, nullptr, nullptr); _hotOk = RegisterEventHotKey(kVK_ANSI_G, controlKey | optionKey, { 'snow', 1 }, GetApplicationEventTarget(), 0, &_hot) == noErr; [self menu];
    // solo eventi del mouse: non serve alcun permesso
    [NSEvent addGlobalMonitorForEventsMatchingMask:NSEventMaskMouseMoved | NSEventMaskLeftMouseDown | NSEventMaskLeftMouseDragged | NSEventMaskLeftMouseUp handler:^(NSEvent* e) { [self mouse:e]; }];
    [self ask]; _poll = [NSTimer scheduledTimerWithTimeInterval:4 target:self selector:@selector(ask) userInfo:nil repeats:YES]; _poll.tolerance = 1;
    if (![NSUserDefaults.standardUserDefaults boolForKey:@"started"]) { [NSUserDefaults.standardUserDefaults setBool:YES forKey:@"started"]; [self settings]; }
}
static OSStatus hotkey(EventHandlerCallRef, EventRef, void*) { [gApp cat]; return noErr; }
- (BOOL)applicationShouldHandleReopen:(NSApplication*)a hasVisibleWindows:(BOOL)v { [self settings]; return NO; }
- (void)menu {
    NSMenu* m = [NSMenu new]; auto add = [&](NSString* t, SEL s, NSString* k) { NSMenuItem* i = [m addItemWithTitle:t action:s keyEquivalent:k]; i.target = self; return i; };
    add(T(@"Impostazioni…", @"Settings…"), @selector(settings), @","); NSMenuItem* c = add(T(@"Fai passare il gatto delle nevi", @"Send out the snowcat"), @selector(cat), _hotOk ? @"g" : @""); c.keyEquivalentModifierMask = NSEventModifierFlagControl | NSEventModifierFlagOption; add(T(@"Togli la neve", @"Clear snow"), @selector(clear), @"");
    [m addItem:NSMenuItem.separatorItem]; add(T(@"Proponi un'idea…", @"Suggest an idea…"), @selector(suggest), @""); add(T(@"Esci da SnowDesk", @"Quit SnowDesk"), @selector(quit), @"q"); _item.menu = m;
}
- (void)quit { [NSApp terminate:nil]; }
- (void)cat { for (SnowScreen* s in _screens) [s run:^(Host& h) { h.W.startCat(); }]; }
- (void)clear { for (SnowScreen* s in _screens) [s run:^(Host& h) { h.clearSnow(); }]; }
- (void)suggest { NSString* v = NSBundle.mainBundle.infoDictionary[@"CFBundleShortVersionString"] ?: @""; [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:[NSString stringWithFormat:@"https://github.com/Giovi0298/SnowDesk/issues/new?template=idea.yml&versione=%@%%20Mac", v]]]; }
- (void)rebuild { for (SnowScreen* s in _screens) [s close]; [_screens removeAllObjects]; for (NSScreen* s in NSScreen.screens) [_screens addObject:[[SnowScreen alloc] initWithScreen:s]]; [self share]; }
- (void)share { for (SnowScreen* s in _screens) [s icons:_icons]; }

// ---- icone: nome, posizione e dimensione dal Finder. In un processo a parte, per non bloccare l'animazione.
- (void)ask {
    if (_asking || _drag || !pref(@"iconSnow")) return;
    _asking = YES; static NSString* const src =
        @"set r to character id 30\nset u to character id 31\nset o to \"\"\ntell application \"Finder\"\nset s to 64\ntry\nset s to icon size of icon view options of window of desktop\nend try\nset a to name of every item of desktop\nset p to desktop position of every item of desktop\nset k to class of every item of desktop\nend tell\nrepeat with i from 1 to count of a\nset f to \"0\"\nif (item i of k as string) contains \"folder\" then set f to \"1\"\nset q to item i of p\nset o to o & item i of a & u & (item 1 of q as integer) & u & (item 2 of q as integer) & u & f & r\nend repeat\nreturn (s as integer as string) & r & o";
    NSTask* t = [NSTask new]; t.executableURL = [NSURL fileURLWithPath:@"/usr/bin/osascript"]; t.arguments = @[ @"-e", src ]; NSPipe *o = [NSPipe pipe], *e = [NSPipe pipe]; t.standardOutput = o; t.standardError = e;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
        NSError* err = nil; NSData *d = nil, *x = nil; if ([t launchAndReturnError:&err]) { d = [o.fileHandleForReading readDataToEndOfFile]; x = [e.fileHandleForReading readDataToEndOfFile]; [t waitUntilExit]; }
        NSString* s = d ? [[NSString alloc] initWithData:d encoding:NSUTF8StringEncoding] : nil; NSString* m = x ? [[NSString alloc] initWithData:x encoding:NSUTF8StringEncoding] : nil; const BOOL ok = d && t.terminationStatus == 0;
        dispatch_async(dispatch_get_main_queue(), ^{ [self answer:ok ? s : nil error:m]; });
    });
}
- (void)answer:(NSString*)s error:(NSString*)m {
    _asking = NO; const BOOL no = !s && [m containsString:@"-1743"]; if (no != _denied) { _denied = no; for (void (^r)(void) in _refresh) r(); }
    if (!s) { DBG("Finder: %s", m.UTF8String ?: "nessuna risposta"); return; }
    if (_drag) return;
    NSArray* rows = [s componentsSeparatedByString:@"\x1e"]; const double size = [rows.firstObject doubleValue] ?: 64; std::vector<Icon> v;
    for (NSUInteger i = 1; i < rows.count; i++) { NSArray* c = [rows[i] componentsSeparatedByString:@"\x1f"]; if (c.count < 4) continue; v.push_back({ [c[0] UTF8String], [c[1] doubleValue], [c[2] doubleValue], size, [c[0] pathExtension].lowercaseString, (bool)[c[3] isEqualToString:@"1"] }); }
    if (debugOn() && v.size() != _icons.size()) { DBG("icone %zu, lato %.0f", v.size(), size); for (auto& i : v) DBG("  %s %.0f,%.0f cartella %d", i.key.c_str(), i.x, i.y, i.folder); }
    _icons = v; [self share];
}

// ---- mouse
// Il puntatore e' sulla Scrivania, non sopra una finestra?
- (BOOL)overDesktop:(NSPoint)p {
    const double H = NSScreen.screens.firstObject.frame.size.height; CGPoint q = CGPointMake(p.x, H - p.y); BOOL over = YES; NSArray* l = CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID));
    // dal livello 20 in su ci sono Dock e barra dei menu, con finestre trasparenti grandi come lo schermo
    for (NSDictionary* w in l) { const int lv = [w[(id)kCGWindowLayer] intValue]; if (lv < 0 || lv >= 20 || [w[(id)kCGWindowAlpha] doubleValue] < .05) continue; CGRect r; if (CGRectMakeWithDictionaryRepresentation((CFDictionaryRef)w[(id)kCGWindowBounds], &r) && CGRectContainsPoint(r, q)) { over = NO; break; } }
    return over;
}
- (void)mouse:(NSEvent*)e {
    const NSPoint p = NSEvent.mouseLocation; const NSTimeInterval t = e.timestamp; const float dt = (float)std::max(.004, t - _lastT); SnowScreen* s = nil; for (SnowScreen* c in _screens) if ([c contains:p]) s = c;
    const double a = 1 - exp(-dt / .05); _vx += ((p.x - _lastP.x) / dt - _vx) * a; _vy += ((p.y - _lastP.y) / dt - _vy) * a;
    if (t - _overT > .12 || e.type == NSEventTypeLeftMouseDown) { _overT = t; _over = [self overDesktop:p]; }
    if (e.type == NSEventTypeLeftMouseDown) { _press = p; _held.clear(); if (_over) { const double H = NSScreen.screens.firstObject.frame.size.height; for (auto& i : _icons) if (fabs(p.x - i.x) < i.size * .62 && H - p.y > i.y - i.size * .55 && H - p.y < i.y + i.size * .95) _held = i.key; } }
    else if (e.type == NSEventTypeLeftMouseDragged && !_held.empty()) {
        const std::string k = _held; if (!_drag && hypot(p.x - _press.x, p.y - _press.y) > 4) { _drag = YES; _vx = _vy = 0; DBG("trascino %s", k.c_str()); for (SnowScreen* c in _screens) [c run:^(Host& h) { h.beginDrag(k); }]; }
        if (_drag) for (SnowScreen* c in _screens) { const double z = c.scale; const float dx = (p.x - _press.x) * z, dy = (_press.y - p.y) * z, vx = _vx * z, vy = -_vy * z; [c run:^(Host& h) { h.dragTo(dx, dy, vx, vy); }]; }
    } else if (e.type == NSEventTypeLeftMouseUp) {
        if (_drag) { _drag = NO; DBG("rilascio"); for (SnowScreen* c in _screens) [c run:^(Host& h) { h.endDrag(); }]; for (double w : { .12, .5, 1.2 }) dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(w * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{ [self ask]; }); }
        _held.clear();
    } else if (s && _over && dt < .4f) [s moveFrom:_lastP to:p dt:dt];
    _lastP = p; _lastT = t;
}

// ---- finestra
- (void)changed:(NSString*)k {
    if ([k isEqual:@"own"] || [k isEqual:@"seed"]) for (SnowScreen* s in _screens) [s layout]; else if ([k isEqual:@"fps"]) for (SnowScreen* s in _screens) [s start]; else for (SnowScreen* s in _screens) [s params];
    if ([k isEqual:@"own"] || [k isEqual:@"seed"] || [k isEqual:@"iconSnow"]) { [self share]; [self ask]; }
    for (void (^r)(void) in _refresh) r();
}
- (void)set:(NSString*)k to:(int)v { if (pref(k) == v) return; [NSUserDefaults.standardUserDefaults setInteger:v forKey:k]; [self changed:k]; }
- (NSTextField*)label:(NSString*)s size:(double)z bold:(BOOL)b { NSTextField* f = [NSTextField labelWithString:s]; f.font = b ? [NSFont boldSystemFontOfSize:z] : [NSFont systemFontOfSize:z]; f.lineBreakMode = NSLineBreakByTruncatingTail; return f; }
- (void)section:(NSString*)s { _y += 18; NSTextField* f = [self label:s size:16 bold:YES]; f.frame = NSMakeRect(20, _y, PW - 40, 22); [_body addSubview:f]; _y += 30; }
// Una riga: nome, spiegazione (o motivo per cui e' spenta) e controllo a destra.
- (void)row:(NSString*)title hint:(NSString*)hint why:(Why)why indent:(int)n control:(NSControl*)c width:(double)w {
    const double x = 20 + n * 18; NSTextField *a = [self label:title size:13 bold:NO], *b = [self label:hint ?: @"" size:11 bold:NO]; b.textColor = NSColor.secondaryLabelColor; a.frame = NSMakeRect(x, _y + (hint || why ? 0 : 7), PW - x - w - 30, 18); b.frame = NSMakeRect(x, _y + 18, PW - x - w - 30, 15); c.frame = NSMakeRect(PW - 20 - w, _y + 3, w, 26); c.accessibilityLabel = title;
    for (NSView* v in @[ a, b, c ]) [_body addSubview:v];
    [_refresh addObject:^{ NSString* y = why ? why() : nil; c.enabled = !y; a.textColor = y ? NSColor.tertiaryLabelColor : NSColor.labelColor; b.stringValue = y ?: hint ?: @""; }]; _y += 40;
}
- (void)act:(NSControl*)c run:(void (^)(NSControl*))f { c.target = self; c.action = @selector(fire:); objc_setAssociatedObject(c, "f", f, OBJC_ASSOCIATION_COPY); }
- (void)fire:(NSControl*)c { void (^f)(NSControl*) = objc_getAssociatedObject(c, "f"); if (f) f(c); }
- (void)toggle:(NSString*)k title:(NSString*)t hint:(NSString*)h why:(Why)w indent:(int)n { NSSwitch* s = [NSSwitch new]; [self act:s run:^(NSControl* c) { [self set:k to:((NSSwitch*)c).state == NSControlStateValueOn]; }]; [self row:t hint:h why:w indent:n control:s width:44]; [_refresh addObject:^{ s.state = pref(k) ? NSControlStateValueOn : NSControlStateValueOff; }]; }
- (void)slider:(NSString*)k title:(NSString*)t hint:(NSString*)h min:(int)a max:(int)b step:(int)st fmt:(NSString* (^)(int))f why:(Why)w indent:(int)n {
    NSSlider* s = [NSSlider sliderWithValue:a minValue:a maxValue:b target:nil action:nil]; s.continuous = YES; NSTextField* v = [self label:@"" size:12 bold:NO]; v.alignment = NSTextAlignmentRight; v.textColor = NSColor.secondaryLabelColor; v.frame = NSMakeRect(PW - 20 - 170 - 92, _y + 1, 84, 17); [_body addSubview:v];
    [self act:s run:^(NSControl* c) { int q = a + (int)lround((c.doubleValue - a) / st) * st; if ([k isEqual:@"catHi"] && pref(@"catLo") > q - 3) [NSUserDefaults.standardUserDefaults setInteger:std::max(2, q - 3) forKey:@"catLo"]; if ([k isEqual:@"catLo"] && pref(@"catHi") < q + 3) [NSUserDefaults.standardUserDefaults setInteger:q + 3 forKey:@"catHi"]; [self set:k to:q]; }];
    [self row:t hint:h why:w indent:n control:s width:170]; [_refresh addObject:^{ if (fabs(s.doubleValue - pref(k)) >= st) s.doubleValue = pref(k); v.stringValue = f(pref(k)); }];
}
- (void)choice:(NSString*)k title:(NSString*)t names:(NSArray<NSString*>*)names vals:(NSArray<NSNumber*>*)vals why:(Why)w indent:(int)n { NSPopUpButton* p = [NSPopUpButton new]; [p addItemsWithTitles:names]; [self act:p run:^(NSControl* c) { [self set:k to:vals[((NSPopUpButton*)c).indexOfSelectedItem].intValue]; }]; [self row:t hint:nil why:w indent:n control:p width:170]; [_refresh addObject:^{ NSUInteger i = [vals indexOfObject:@(pref(k))]; if (i != NSNotFound) [p selectItemAtIndex:i]; }]; }
- (void)button:(NSString*)t hint:(NSString*)h cap:(NSString*)cap why:(Why)w indent:(int)n run:(void (^)(void))f { NSButton* b = [NSButton buttonWithTitle:cap target:nil action:nil]; [self act:b run:^(NSControl*) { f(); }]; [self row:t hint:h why:w indent:n control:b width:150]; }

- (void)settings {
    if (_set) { [NSApp activateIgnoringOtherApps:YES]; [_set makeKeyAndOrderFront:nil]; return; }
    _refresh = [NSMutableArray new]; _body = [[Flip alloc] initWithFrame:NSMakeRect(0, 0, PW, 100)]; _y = 0;
    Why mount = ^{ return pref(@"mount") ? (NSString*)nil : T(@"Servono le montagne", @"Needs mountains"); }, ski = ^{ return pref(@"ski") ? (NSString*)nil : T(@"Servono gli sciatori", @"Needs skiers"); }, cat = ^{ return pref(@"cat") ? (NSString*)nil : T(@"Serve il gatto delle nevi", @"Needs the snowcat"); };
    Why skiM = ^{ return ski() ?: mount(); }, catM = ^{ return cat() ?: mount(); }, thr = ^{ return cat() ?: pref(@"catMode") == 0 ? cat() : T(@"Solo con “Neve alta”", @"Only with “Deep snow”"); }, every = ^{ return cat() ?: pref(@"catMode") == 1 ? cat() : T(@"Solo con “A intervalli”", @"Only with “At intervals”"); };
    NSString* (^pct)(int) = ^(int v) { return v ? [NSString stringWithFormat:@"%d%%", v] : T(@"Niente", @"None"); }; NSString* (^px)(int) = ^(int v) { return [NSString stringWithFormat:@"%d px", v]; }; NSString* (^sec)(int) = ^(int v) { return v < 60 ? [NSString stringWithFormat:@"%d s", v] : v % 60 ? [NSString stringWithFormat:@"%d min %d s", v / 60, v % 60] : [NSString stringWithFormat:@"%d min", v / 60]; };
    [self section:T(@"Neve", @"Snow")];
    [self slider:@"snow" title:T(@"Nevicata", @"Snowfall") hint:T(@"Da niente a bufera", @"From none to blizzard") min:0 max:300 step:5 fmt:pct why:nil indent:0];
    [self slider:@"wind" title:T(@"Vento", @"Wind") hint:nil min:0 max:300 step:10 fmt:pct why:^{ return pref(@"snow") ? (NSString*)nil : T(@"Serve la nevicata", @"Needs snowfall"); } indent:1];
    [self toggle:@"iconSnow" title:T(@"Neve sulle icone", @"Snow on icons") hint:T(@"Le posizioni le dice il Finder", @"Finder tells where they are") why:nil indent:0];
    [self button:T(@"Permesso per il Finder", @"Finder permission") hint:T(@"Serve solo a sapere dove sono le icone", @"Only used to know where icons are") cap:T(@"Apri Privacy…", @"Open Privacy…") why:^{ return self->_denied ? (NSString*)nil : T(@"Nessun problema rilevato", @"No problem detected"); } indent:1 run:^{ [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:@"x-apple.systempreferences:com.apple.preference.security?Privacy_Automation"]]; }];
    [self slider:@"hold" title:T(@"Tenuta", @"Grip") hint:T(@"Velocità a cui cade se trascini", @"Drag speed that shakes it off") min:40 max:300 step:10 fmt:pct why:^{ return pref(@"iconSnow") ? (NSString*)nil : T(@"Serve la neve sulle icone", @"Needs snow on icons"); } indent:1];
    [self toggle:@"pointer" title:T(@"Il mouse sposta la neve", @"Mouse moves the snow") hint:nil why:nil indent:0];
    [self section:T(@"Montagne", @"Mountains")];
    [self toggle:@"mount" title:T(@"Montagne sotto le icone", @"Mountains below the icons") hint:nil why:nil indent:0]; [self slider:@"height" title:T(@"Altezza", @"Height") hint:nil min:50 max:140 step:5 fmt:pct why:mount indent:1];
    [self toggle:@"lift" title:T(@"Seggiovie", @"Chairlifts") hint:T(@"Sui pendii più lunghi", @"On the longest slopes") why:mount indent:1]; [self toggle:@"tow" title:T(@"Skilift", @"Drag lifts") hint:T(@"Solo sulle salite corte", @"Only on short climbs") why:mount indent:1];
    [self section:T(@"Sciatori", @"Skiers")];
    [self toggle:@"ski" title:T(@"Sciatori di fondo", @"Cross-country skiers") hint:nil why:nil indent:0]; [self toggle:@"skiFloor" title:T(@"Sulla base", @"Along the bottom") hint:nil why:ski indent:1]; [self toggle:@"skiMount" title:T(@"Sulle montagne", @"On the mountains") hint:nil why:skiM indent:1];
    [self choice:@"skiAmount" title:T(@"Quanti", @"How many") names:@[ T(@"Pochi", @"Few"), T(@"Normali", @"Normal"), T(@"Tanti", @"Many") ] vals:@[ @0, @1, @2 ] why:ski indent:1]; [self toggle:@"skiFall" title:T(@"Cadono se li colpisci", @"Fall when hit") hint:nil why:ski indent:1];
    [self section:T(@"Gatto delle nevi", @"Snowcat")];
    [self toggle:@"cat" title:T(@"Gatto delle nevi", @"Snowcat") hint:T(@"Control+Opzione+G per farlo partire", @"Control+Option+G to send it out") why:nil indent:0]; [self toggle:@"catFloor" title:T(@"Sulla base", @"Along the bottom") hint:nil why:cat indent:1]; [self toggle:@"catMount" title:T(@"Sulle montagne", @"On the mountains") hint:nil why:catM indent:1];
    [self choice:@"catMode" title:T(@"Quando passa", @"When it runs") names:@[ T(@"Neve alta", @"Deep snow"), T(@"A intervalli", @"At intervals"), T(@"A comando", @"On demand") ] vals:@[ @0, @1, @2 ] why:cat indent:1];
    [self slider:@"catHi" title:T(@"Parte sopra", @"Starts above") hint:nil min:8 max:80 step:1 fmt:px why:thr indent:2]; [self slider:@"catLo" title:T(@"Si ferma sotto", @"Stops below") hint:nil min:2 max:60 step:1 fmt:px why:thr indent:2]; [self slider:@"catEvery" title:T(@"Pausa fra i passaggi", @"Pause between runs") hint:nil min:10 max:600 step:10 fmt:sec why:every indent:2];
    [self section:T(@"Sfondo e generale", @"Background and general")];
    [self choice:@"own" title:T(@"Immagine", @"Picture") names:@[ T(@"Paesaggio", @"Scenery"), T(@"Il mio sfondo", @"My wallpaper") ] vals:@[ @0, @1 ] why:nil indent:0];
    [self choice:@"sky" title:T(@"Cielo", @"Sky") names:@[ T(@"Notte", @"Night"), T(@"Giorno", @"Day"), T(@"Segue l'ora", @"Follows the time") ] vals:@[ @0, @1, @2 ] why:^{ return pref(@"own") ? T(@"Solo con il paesaggio", @"Only with the scenery") : (NSString*)nil; } indent:1];
    [self button:T(@"Nuovo paesaggio", @"New scenery") hint:nil cap:T(@"Genera", @"Generate") why:^{ return pref(@"own") ? T(@"Solo con il paesaggio", @"Only with the scenery") : (NSString*)nil; } indent:1 run:^{ [self set:@"seed" to:(int)arc4random_uniform(2147483647)]; }];
    [self choice:@"fps" title:T(@"Fluidità", @"Smoothness") names:@[ @"20 fps", @"30 fps", @"60 fps" ] vals:@[ @20, @30, @60 ] why:nil indent:0];
    if (@available(macOS 13.0, *)) { NSSwitch* s = [NSSwitch new]; [self act:s run:^(NSControl* c) { if (@available(macOS 13.0, *)) { NSError* e = nil; if (((NSSwitch*)c).state == NSControlStateValueOn) [SMAppService.mainAppService registerAndReturnError:&e]; else [SMAppService.mainAppService unregisterAndReturnError:&e]; for (void (^r)(void) in self->_refresh) r(); } }]; [self row:T(@"Apri al login", @"Open at login") hint:nil why:nil indent:0 control:s width:44]; [_refresh addObject:^{ if (@available(macOS 13.0, *)) s.state = SMAppService.mainAppService.status == SMAppServiceStatusEnabled ? NSControlStateValueOn : NSControlStateValueOff; }]; }
    [self button:T(@"Valori iniziali", @"Defaults") hint:nil cap:T(@"Ripristina", @"Reset") why:nil indent:0 run:^{ for (NSString* k in defaultsTable()) [NSUserDefaults.standardUserDefaults removeObjectForKey:k]; [self changed:@"own"]; [self changed:@"fps"]; [self changed:@"snow"]; }];
    [self button:[@"SnowDesk " stringByAppendingString:NSBundle.mainBundle.infoDictionary[@"CFBundleShortVersionString"] ?: @""] hint:T(@"Versione sperimentale per Mac", @"Experimental Mac version") cap:T(@"Proponi un'idea", @"Suggest an idea") why:nil indent:0 run:^{ [self suggest]; }];
    _body.frame = NSMakeRect(0, 0, PW, _y + 20); for (void (^r)(void) in _refresh) r();
    _set = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, PW + 16, 620) styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO]; _set.releasedWhenClosed = NO; _set.delegate = self; _set.title = T(@"SnowDesk – Impostazioni", @"SnowDesk – Settings"); _set.contentMinSize = NSMakeSize(PW + 16, 300); _set.contentMaxSize = NSMakeSize(PW + 16, _y + 20);
    NSScrollView* v = [[NSScrollView alloc] initWithFrame:_set.contentView.bounds]; v.hasVerticalScroller = YES; v.drawsBackground = NO; v.documentView = _body; v.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable; [_set.contentView addSubview:v]; [_set center]; [NSApp activateIgnoringOtherApps:YES]; [_set makeKeyAndOrderFront:nil]; [_body scrollPoint:NSZeroPoint];
}
- (void)windowWillClose:(NSNotification*)n { _set = nil; _body = nil; _refresh = nil; }
@end

int main() { @autoreleasepool { NSApplication* a = NSApplication.sharedApplication; App* d = [App new]; a.delegate = d; [a setActivationPolicy:NSApplicationActivationPolicyAccessory]; [a run]; } return 0; }
