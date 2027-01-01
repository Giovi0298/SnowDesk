// SnowDesk - sfondo animato per Windows 10/11: neve procedurale che si posa
// sul fondo dello schermo e sulle icone del desktop. Nessuna connessione di rete,
// nessun hook: legge le posizioni delle icone tramite le interfacce COM della shell.
#ifndef UNICODE
#define UNICODE
#endif
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <initguid.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <exdisp.h>
#include <shellapi.h>
#include <commctrl.h>
#include <mmsystem.h>
#include <objidl.h>
#include <gdiplus.h>
#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include "sim.h"

#ifndef WS_EX_NOREDIRECTIONBITMAP
#define WS_EX_NOREDIRECTIONBITMAP 0x00200000L
#endif
static const GUID SID_TopBrowser = { 0x4C96BE40, 0x915C, 0x11CF, { 0x99, 0xD3, 0x00, 0xAA, 0x00, 0x4A, 0xE8, 0x37 } };
// Testi in italiano se Windows e' in italiano, altrimenti in inglese.
static const wchar_t* tr(const wchar_t* it, const wchar_t* en) {
    static const bool ital = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_ITALIAN;
    return ital ? it : en;
}
static const wchar_t* REGKEY = L"Software\\SnowDesk";
static const wchar_t* RUNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

// ------------------------------------------------------------ desktop e icone
struct Desk { HWND progman = 0, defview = 0, list = 0, parent = 0; bool raised = false; };

static Desk findDesk(bool spawn) {
    Desk d; d.progman = FindWindowW(L"Progman", nullptr);
    if (!d.progman) return d;
    if (spawn) { DWORD_PTR r; SendMessageTimeoutW(d.progman, 0x052C, 0xD, 1, SMTO_ABORTIFHUNG, 1000, &r); }
    HWND host = d.progman;
    d.defview = FindWindowExW(d.progman, nullptr, L"SHELLDLL_DefView", nullptr);
    if (!d.defview) {
        HWND w = nullptr;
        while ((w = FindWindowExW(nullptr, w, L"WorkerW", nullptr)))
            if (HWND v = FindWindowExW(w, nullptr, L"SHELLDLL_DefView", nullptr)) { d.defview = v; host = w; break; }
    }
    if (d.defview) d.list = FindWindowExW(d.defview, nullptr, L"SysListView32", nullptr);
    d.raised = (GetWindowLongPtrW(d.progman, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP) != 0;
    if (d.raised) d.parent = d.progman;                       // Windows 11 24H2 e successivi
    else {
        d.parent = FindWindowExW(nullptr, host, L"WorkerW", nullptr);
        if (d.parent && !IsWindowVisible(d.parent)) d.parent = nullptr;
        if (!d.parent) d.parent = d.progman;
    }
    return d;
}

struct Profile { int size = 0; std::vector<float> base; };
struct IconInfo { std::wstring name; int x, y; bool sel; std::shared_ptr<Profile> prof; };
struct Snapshot { DWORD tick = 0; bool ok = false; int spacing = 76; std::vector<IconInfo> icons; };

static std::mutex g_mx;
static Snapshot g_snap;
static std::atomic<bool> g_quit{ false }, g_fastPoll{ false }, g_idle{ false };
static HANDLE g_wake;

static std::vector<float> fallbackProfile(int s) {
    std::vector<float> b(s, NOBASE);
    for (int i = s / 12; i < s - s / 12; i++) b[i] = s * 0.06f;
    return b;
}

// Contorno superiore reale dell'icona, ricavato dalla sua trasparenza.
static std::vector<float> iconProfile(IShellItem* it, int s) {
    std::vector<float> out = fallbackProfile(s);
    IShellItemImageFactory* f = nullptr;
    if (FAILED(it->QueryInterface(IID_IShellItemImageFactory, (void**)&f))) return out;
    HBITMAP bm = nullptr; SIZE sz{ s, s };
    if (SUCCEEDED(f->GetImage(sz, SIIGBF_RESIZETOFIT, &bm)) && bm) {
        BITMAP b{}; GetObjectW(bm, sizeof b, &b);
        int w = b.bmWidth, h = std::abs(b.bmHeight);
        if (w > 0 && h > 0 && w <= 1024 && h <= 1024) {
            std::vector<uint32_t> px((size_t)w * h);
            BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
            bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
            HDC dc = GetDC(nullptr); int got = GetDIBits(dc, bm, 0, h, px.data(), &bi, DIB_RGB_COLORS); ReleaseDC(nullptr, dc);
            bool any = false; for (uint32_t p : px) if (p >> 24) { any = true; break; }
            if (got && w <= s && h <= s) {
                std::vector<float> r(s, NOBASE); int ox = (s - w) / 2, oy = s - h, n = 0;
                for (int x = 0; x < w; x++) for (int y = 0; y < h; y++)
                    if (!any || (px[(size_t)y * w + x] >> 24) > 110) { r[ox + x] = float(oy + y); n++; break; }
                if (n >= s / 6) out = r;
            }
        }
        DeleteObject(bm);
    }
    f->Release(); return out;
}

static IFolderView2* getDesktopView() {
    IShellWindows* sw = nullptr; IFolderView2* fv = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_ALL, IID_IShellWindows, (void**)&sw))) return nullptr;
    VARIANT loc, empty; VariantInit(&loc); VariantInit(&empty); loc.vt = VT_I4; loc.lVal = CSIDL_DESKTOP;
    long hw = 0; IDispatch* disp = nullptr;
    if (sw->FindWindowSW(&loc, &empty, SWC_DESKTOP, &hw, SWFO_NEEDDISPATCH, &disp) == S_OK && disp) {
        IServiceProvider* sp = nullptr; IShellBrowser* br = nullptr; IShellView* v = nullptr;
        if (SUCCEEDED(disp->QueryInterface(IID_IServiceProvider, (void**)&sp))) {
            if (SUCCEEDED(sp->QueryService(SID_TopBrowser, IID_IShellBrowser, (void**)&br))) {
                if (SUCCEEDED(br->QueryActiveShellView(&v))) { v->QueryInterface(IID_IFolderView2, (void**)&fv); v->Release(); }
                br->Release();
            }
            sp->Release();
        }
        disp->Release();
    }
    sw->Release(); return fv;
}

#ifdef TEST_MOCK
#include "../test/mock.h"
#else
static void iconThread() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    struct Cached { std::wstring name; std::shared_ptr<Profile> prof; };
    std::map<std::string, Cached> cache;
    IFolderView2* fv = nullptr; Desk d; int lastSize = 0;
    while (!g_quit) {
        Snapshot s; s.tick = GetTickCount();
        if (!d.list || !IsWindow(d.list)) { if (fv) { fv->Release(); fv = nullptr; } d = findDesk(false); }
        if (!fv && d.list) fv = getDesktopView();
        bool good = false;
        if (fv && d.list) {
            if (!IsWindowVisible(d.list)) good = true;         // icone nascoste: nessuna superficie
            else {
                int n = 0, isz = 48; FOLDERVIEWMODE vm;
                good = SUCCEEDED(fv->ItemCount(SVGIO_ALLVIEW, &n));
                fv->GetViewModeAndIconSize(&vm, &isz);
                DWORD_PTR sp = 0; SendMessageTimeoutW(d.list, LVM_GETITEMSPACING, FALSE, 0, SMTO_ABORTIFHUNG, 300, &sp);
                if (LOWORD(sp) > 16) s.spacing = LOWORD(sp);
                int size = MulDiv(isz, (int)GetDpiForWindow(d.list), 96);
                if (size > s.spacing * 9 / 10) size = isz;     // valore gia' in pixel fisici
                size = std::max(16, std::min(256, size));
                if (size != lastSize) { cache.clear(); lastSize = size; }
                POINT org{ 0, 0 }; ClientToScreen(d.list, &org);
                org.y += MulDiv(4, (int)GetDpiForWindow(d.list), 96);  // la lista disegna l'icona 4 px sotto la posizione dichiarata
                for (int i = 0; good && i < n && !g_quit; i++) {
                    LPITEMIDLIST id = nullptr;
                    if (FAILED(fv->Item(i, &id)) || !id) { good = false; break; }
                    std::string key((const char*)id, ILGetSize(id)); POINT p{};
                    HRESULT hr = fv->GetItemPosition(id, &p); CoTaskMemFree(id);
                    if (FAILED(hr)) { good = false; break; }
                    auto it = cache.find(key);
                    if (it == cache.end()) {
                        Cached c; IShellItem* si = nullptr; c.prof = std::make_shared<Profile>(); c.prof->size = size;
                        if (SUCCEEDED(fv->GetItem(i, IID_IShellItem, (void**)&si)) && si) {
                            LPWSTR nm = nullptr;
                            if (SUCCEEDED(si->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &nm)) && nm) { c.name = nm; CoTaskMemFree(nm); }
                            c.prof->base = iconProfile(si, size); si->Release();
                        } else c.prof->base = fallbackProfile(size);
                        if (c.name.empty()) c.name = L"#" + std::to_wstring(i);
                        if (cache.size() > 4000) cache.clear();
                        it = cache.emplace(key, c).first;
                    }
                    DWORD_PTR st = 0; SendMessageTimeoutW(d.list, LVM_GETITEMSTATE, i, LVIS_SELECTED, SMTO_ABORTIFHUNG, 200, &st);
                    s.icons.push_back({ it->second.name, p.x + org.x, p.y + org.y, (st & LVIS_SELECTED) != 0, it->second.prof });
                }
            }
            if (!good) { fv->Release(); fv = nullptr; }
        }
        if (good) { s.ok = true; std::lock_guard<std::mutex> lk(g_mx); g_snap = std::move(s); }
        // smaltisce i messaggi COM dell'apartment
        DWORD wait = !good ? 1000 : g_fastPoll ? 30 : g_idle ? 1500 : 200, t0 = GetTickCount();
        for (;;) {
            DWORD el = GetTickCount() - t0; if (el >= wait) break;
            DWORD r = MsgWaitForMultipleObjects(1, &g_wake, FALSE, wait - el, QS_ALLINPUT);
            MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
            if (r == WAIT_OBJECT_0 || r == WAIT_TIMEOUT) break;
        }
    }
    if (fv) fv->Release();
    CoUninitialize();
}
#endif

// ------------------------------------------------------------------ programma
struct Icon {
    std::wstring name; Surf* s; int size; std::shared_ptr<Profile> prof;
    float hx, hy;                 // posizione reale
    enum { REST, DRAG, DROP, SETTLE } st = REST;
    DWORD t = 0; bool sel = false, seen = false;
};

static World W;
static Canvas C;
static std::vector<Icon> icons;
static HWND hTray, hWnd;
static Desk desk;
static HDC memDC; static HBITMAP dib; static HGDIOBJ oldBmp;
static RECT vs;
static std::vector<uint32_t> bg;
static uint32_t seed;
static bool iconsReady = false, planNow = true; static std::vector<IRect> monFull;
static bool outlines = false, dirtyLayout = false;
static DWORD layoutAt = 0;
static NOTIFYICONDATAW nid;
static UINT WM_TBC;
static int spacing = 76;

static bool pressed = false, pendingDrag = false, dragging = false;
static POINT downPt, lastPt; static int hitIcon = -1; static DWORD pendT = 0;
static float cvx = 0, cvy = 0;

static int regGet(const wchar_t* n, int def) { DWORD v, c = sizeof v; return RegGetValueW(HKEY_CURRENT_USER, REGKEY, n, RRF_RT_REG_DWORD, nullptr, &v, &c) ? def : (int)v; }
static void regSet(const wchar_t* n, DWORD v) { RegSetKeyValueW(HKEY_CURRENT_USER, REGKEY, n, REG_DWORD, &v, sizeof v); }
static bool autorun() { return RegGetValueW(HKEY_CURRENT_USER, RUNKEY, L"SnowDesk", RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS; }
static void setAutorun(bool on) {
    if (!on) { RegDeleteKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"SnowDesk"); return; }
    wchar_t p[1024]; DWORD n = GetModuleFileNameW(nullptr, p, 1024); if (!n || n >= 1024) return;
    std::wstring q = L"\"" + std::wstring(p) + L"\"";
    RegSetKeyValueW(HKEY_CURRENT_USER, RUNKEY, L"SnowDesk", REG_SZ, q.c_str(), (DWORD)((q.size() + 1) * 2));
}

// ---------------------------------------------------------------- parametri (tutti interi, salvati nel registro)
static SkyClock skyClock;
struct Cfg {
    int snow = 100, wind = 100, iconSnow = 1, hold = 100, mouse = 1;
    int mount = 1, height = 100, lift = 1, tow = 1;
    int ski = 1, skiFloor = 1, skiMount = 1, skiAmount = 1, skiFall = 1;
    int cat = 1, catFloor = 1, catMount = 1, catMode = 0, hi = 25, lo = 10, every = 60;     // catMode: 0 neve alta, 1 a intervalli, 2 solo a comando
    int own = 0, sky = 0;                                                                   // sky: 0 notte, 1 giorno, 2 segue l'ora
};
static Cfg cfg;
struct CfgKey { const wchar_t* name; int Cfg::* v; int mn, mx; };
static const CfgKey cfgKeys[] = {
    { L"Neve", &Cfg::snow, 0, 300 }, { L"Vento", &Cfg::wind, 0, 300 }, { L"NeveIcone", &Cfg::iconSnow, 0, 1 }, { L"Tenuta", &Cfg::hold, 40, 300 }, { L"NeveMouse", &Cfg::mouse, 0, 1 },
    { L"Montagne", &Cfg::mount, 0, 1 }, { L"AltezzaMontagne", &Cfg::height, 50, 140 }, { L"Seggiovie", &Cfg::lift, 0, 1 }, { L"Skilift", &Cfg::tow, 0, 1 },
    { L"Sciatori", &Cfg::ski, 0, 1 }, { L"SciatoriBase", &Cfg::skiFloor, 0, 1 }, { L"SciatoriMonti", &Cfg::skiMount, 0, 1 }, { L"SciatoriQuanti", &Cfg::skiAmount, 0, 2 }, { L"SciatoriCadono", &Cfg::skiFall, 0, 1 },
    { L"Gatti", &Cfg::cat, 0, 1 }, { L"GattoBase", &Cfg::catFloor, 0, 1 }, { L"GattoMonti", &Cfg::catMount, 0, 1 }, { L"GattoQuando", &Cfg::catMode, 0, 2 },
    { L"SogliaAlta", &Cfg::hi, 8, 80 }, { L"SogliaBassa", &Cfg::lo, 2, 60 }, { L"GattoOgni", &Cfg::every, 10, 600 }, { L"SfondoPersonale", &Cfg::own, 0, 1 }, { L"Cielo", &Cfg::sky, 0, 2 } };
static void loadCfg() {
    // chi viene dalla 1.1 ritrova le sue scelte
    const int si[] = { 45, 100, 260 }, th[][2] = { { 15, 6 }, { 25, 10 }, { 45, 18 } };
    int o = regGet(L"Intensita", 1); if (o >= 0 && o < 3) cfg.snow = si[o];
    o = regGet(L"SogliaGatto", 1); if (o >= 0 && o < 3) { cfg.hi = th[o][0]; cfg.lo = th[o][1]; }
    if (!regGet(L"GattoAuto", 1)) cfg.catMode = 2;
    for (auto& k : cfgKeys) cfg.*k.v = std::max(k.mn, std::min(k.mx, regGet(k.name, cfg.*k.v)));
    if (cfg.lo > cfg.hi - 3) cfg.lo = cfg.hi - 3;
}
static void saveCfg() { for (auto& k : cfgKeys) regSet(k.name, cfg.*k.v); }
static void setMounts(bool on);
static void relayout(DWORD ms);
// Porta i parametri nel motore. Si puo' chiamare a ogni ritocco.
static void applyCfg() {
    static Cfg old; static bool first = true;
    W.intensity = cfg.snow / 100.f; W.windMul = cfg.wind / 100.f; W.mouseSnow = cfg.mouse; W.dragSpeed = 7.f * cfg.hold;
    if (W.iconSnow && !cfg.iconSnow) for (auto& p : W.surfs) if (!p->ground()) W.shedAll(p.get());
    W.iconSnow = cfg.iconSnow;
    W.mountK = cfg.height / 100.f; W.skiOn = cfg.ski; W.skiFloor = cfg.skiFloor; W.skiMount = cfg.skiMount; W.skiAmount = cfg.skiAmount; W.skiFall = cfg.skiFall;
    W.catOn = cfg.cat; W.catFloor = cfg.catFloor; W.catMount = cfg.catMount; W.catAuto = cfg.catMode == 0; W.catEvery = cfg.catMode == 1 ? (float)cfg.every : 0.f;
    skyClock.set(cfg.sky, SkyClock::NOWHERE, SkyClock::NOWHERE); W.catHi = (float)cfg.hi; W.catLo = (float)cfg.lo; W.liftOn = cfg.lift; W.towOn = cfg.tow;
    if (!first) {
        if (old.mount != cfg.mount) setMounts(cfg.mount);
        if (old.height != cfg.height) planNow = true;
        if (old.lift != cfg.lift || old.tow != cfg.tow) for (auto& p : W.surfs) if (p->mount) W.planLifts(*p);
        if (old.own != cfg.own) relayout(0);
        if (old.ski != cfg.ski || old.skiFloor != cfg.skiFloor || old.skiMount != cfg.skiMount || old.skiAmount != cfg.skiAmount) W.skiWait = std::min(W.skiWait, 1.5f);
    }
    old = cfg; first = false;
}

static bool drawOwnWallpaper(const std::vector<RECT>& full) {
    wchar_t path[MAX_PATH] = L"";
    SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, path, 0);
    Gdiplus::Bitmap* im = path[0] ? Gdiplus::Bitmap::FromFile(path) : nullptr;
    if (!im || im->GetLastStatus() != Gdiplus::Ok) {
        delete im; ExpandEnvironmentStringsW(L"%APPDATA%\\Microsoft\\Windows\\Themes\\TranscodedWallpaper", path, MAX_PATH);
        im = Gdiplus::Bitmap::FromFile(path);
    }
    bool ok = im && im->GetLastStatus() == Gdiplus::Ok && im->GetWidth() && im->GetHeight();
    if (ok) {
        Gdiplus::Bitmap dst(C.W, C.H, C.W * 4, PixelFormat32bppRGB, (BYTE*)bg.data());
        Gdiplus::Graphics g(&dst); g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        for (auto& m : full) {
            float mw = float(m.right - m.left), mh = float(m.bottom - m.top), iw = (float)im->GetWidth(), ih = (float)im->GetHeight();
            float k = std::max(mw / iw, mh / ih), sw = mw / k, sh = mh / k;
            g.DrawImage(im, Gdiplus::RectF(float(m.left - vs.left), float(m.top - vs.top), mw, mh), (iw - sw) / 2, (ih - sh) / 2, sw, sh, Gdiplus::UnitPixel);
        }
        g.Flush();
    }
    delete im; return ok;
}

static BOOL CALLBACK monCb(HMONITOR m, HDC, LPRECT, LPARAM p) {
    MONITORINFO mi{}; mi.cbSize = sizeof mi;
    if (GetMonitorInfoW(m, &mi)) ((std::vector<MONITORINFO>*)p)->push_back(mi);
    return TRUE;
}

static SkyPainter skyPainter; static int skyTag = 0; static bool skyOwn = false; static std::vector<IRect> skyMons;
static std::vector<uint32_t> paintScenes(const Sky& s, int w, int h, std::vector<IRect> mons, float S, uint32_t sd) {
    std::vector<uint32_t> v((size_t)w * h, 0xFF000000u); for (size_t i = 0; i < mons.size(); i++) renderScene(v.data(), w, mons[i], S, sd + (uint32_t)i * 31, s); return v;
}
// Il cielo segue l'ora: si ridipinge in disparte, poi si scambia.
static void stepSky() {
    if (skyPainter.take() && skyPainter.tag == skyTag) { W.sky = skyPainter.sky; C.swapScene(std::move(skyPainter.out)); }
    Sky s; if (skyOwn || skyPainter.busy() || !skyClock.due(C.W, C.H, s)) return;
    const int w = C.W, h = C.H; const float S = W.S; const uint32_t sd = seed; auto m = skyMons; skyPainter.start(s, skyTag, [=](const Sky& k) { return paintScenes(k, w, h, m, S, sd); });
}

static void buildBackground(const std::vector<RECT>& full) {
    skyTag++; skyMons.clear(); for (auto& r : full) skyMons.push_back({ r.left - vs.left, r.top - vs.top, r.right - vs.left, r.bottom - vs.top });
    std::fill(bg.begin(), bg.end(), 0xFF000000u);
    skyOwn = cfg.own && drawOwnWallpaper(full); skyClock.force = false; skyClock.shown = W.sky = skyOwn ? cielo::night() : skyClock.now();
    if (!skyOwn)
        bg = paintScenes(W.sky, C.W, C.H, skyMons, W.S, seed), C.bg = bg.data();
    for (auto& p : bg) p |= 0xFF000000u;
    C.scene = bg; C.drawn.clear();
    std::copy(bg.begin(), bg.end(), C.px); C.dirty.clear();
}

static void createWindowInDesktop() {
    desk = findDesk(true);
    if (!desk.parent) return;
    POINT o{ vs.left, vs.top }; ScreenToClient(desk.parent, &o);
    DWORD ex = WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | (desk.raised ? WS_EX_LAYERED : 0);
    hWnd = CreateWindowExW(ex, L"SnowDeskWnd", L"", WS_CHILD | WS_CLIPSIBLINGS, o.x, o.y, C.W, C.H, desk.parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!hWnd) return;
    if (desk.raised) SetLayeredWindowAttributes(hWnd, 0, 255, LWA_ALPHA);
    // subito sotto le icone, sopra lo sfondo originale
    HWND after = desk.defview && GetParent(desk.defview) == desk.parent ? desk.defview : HWND_TOP;
    SetWindowPos(hWnd, after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

static void layout() {
    std::vector<MONITORINFO> ms; EnumDisplayMonitors(nullptr, nullptr, monCb, (LPARAM)&ms);
    if (ms.empty()) return;
    RECT v = ms[0].rcMonitor; for (auto& m : ms) UnionRect(&v, &v, &m.rcMonitor);
    vs = v; W.S = std::max(1.f, GetDpiForSystem() / 96.f);
    int w = v.right - v.left, h = v.bottom - v.top;
    if (memDC) { SelectObject(memDC, oldBmp); DeleteObject(dib); DeleteDC(memDC); memDC = nullptr; }
    BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr; memDC = CreateCompatibleDC(nullptr); dib = CreateDIBSection(memDC, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!dib) { MessageBoxW(nullptr, tr(L"Memoria grafica insufficiente.", L"Not enough graphics memory."), L"SnowDesk", MB_ICONERROR); ExitProcess(1); }
    oldBmp = SelectObject(memDC, dib);
    C.px = (uint32_t*)bits; C.W = w; C.H = h; C.ox = v.left; C.oy = v.top; bg.assign((size_t)w * h, 0); C.bg = bg.data();
    std::vector<RECT> full; for (auto& m : ms) full.push_back(m.rcMonitor);
    buildBackground(full);
    // un fondo per monitor, appoggiato sopra la barra delle applicazioni; conserva la neve se possibile
    std::vector<std::vector<float>> old; std::vector<std::unique_ptr<Surf>> oldM;
    for (size_t i = 0; i < W.surfs.size();) { if (W.surfs[i]->floor) { old.push_back(W.surfs[i]->h); W.surfs.erase(W.surfs.begin() + i); }
        else if (W.surfs[i]->mount) { oldM.push_back(std::move(W.surfs[i])); W.surfs.erase(W.surfs.begin() + i); } else i++; }
    monFull.clear(); planNow = true;
    W.mons.clear(); W.spawnAcc.clear();
    for (size_t i = 0; i < ms.size(); i++) {
        RECT m = ms[i].rcMonitor; int bot = std::min(m.bottom, ms[i].rcWork.bottom);
        W.mons.push_back({ m.left, m.top, m.right, bot });
        Surf* s = W.add(true, (float)m.left, (float)bot, std::vector<float>(m.right - m.left, 0.f));
        s->maxH = (bot - m.top) * 0.13f;
        if (i < old.size() && old[i].size() == s->h.size()) s->h = old[i];
        monFull.push_back({ m.left, m.top, m.right, bot });
        if (cfg.mount) {
            Surf* g = W.addMount((float)m.left, (float)bot, m.right - m.left, s->maxH, seed + (uint32_t)i * 17, (int)((bot - m.top) * 0.75f));
            if (i < oldM.size() && oldM[i]->h.size() == g->h.size()) { g->h = oldM[i]->h; g->base = oldM[i]->base; g->target = oldM[i]->target; }
        }
    }
    if (hWnd && IsWindow(hWnd)) DestroyWindow(hWnd);
    hWnd = nullptr; createWindowInDesktop();
}

static bool overDesktop(POINT p) {
    HWND w = WindowFromPoint(p); if (!w) return false;
    if (w == hWnd) return true;
    wchar_t c[64] = L""; GetClassNameW(GetAncestor(w, GA_ROOT), c, 64);
    return !wcscmp(c, L"Progman") || !wcscmp(c, L"WorkerW");
}
static bool desktopVisible() { // almeno un punto del desktop non coperto da finestre
    for (auto& m : W.mons) for (int j = 0; j < 6; j++) for (int i = 0; i < 8; i++) {
        POINT p{ m.l + (m.r - m.l) * (2 * i + 1) / 16, m.t + (m.b - m.t) * (2 * j + 1) / 12 };
        if (overDesktop(p)) return true;
    }
    return false;
}

static void place(Icon& ic, float x, float y) { ic.s->x = x; ic.s->y = y; }
static void rest(Icon& ic) { ic.st = Icon::REST; ic.s->held = false; ic.s->vx = ic.s->vy = 0; place(ic, ic.hx, ic.hy); }

static void syncIcons() {
    static DWORD last = 0; Snapshot s;
    { std::lock_guard<std::mutex> lk(g_mx); if (!g_snap.ok || g_snap.tick == last) return; s = g_snap; }
    last = s.tick; iconsReady = true; spacing = s.spacing;
    for (auto& i : icons) i.seen = false;
    std::map<std::wstring, size_t> idx; for (size_t i = 0; i < icons.size(); i++) idx[icons[i].name] = i;
    for (auto& n : s.icons) {
        auto it = idx.find(n.name);
        if (it == idx.end()) {
            Icon ic; ic.name = n.name; ic.prof = n.prof; ic.size = n.prof->size; ic.hx = (float)n.x; ic.hy = (float)n.y;
            ic.s = W.add(false, ic.hx, ic.hy, n.prof->base); ic.s->maxH = ic.size * 0.5f; ic.seen = true; ic.sel = n.sel;
            idx[n.name] = icons.size(); icons.push_back(ic); continue;
        }
        Icon& ic = icons[it->second]; ic.seen = true; ic.sel = n.sel;
        if (ic.prof != n.prof) {
            if (ic.prof->base != n.prof->base) {
                if (ic.prof->base.size() != n.prof->base.size()) { W.shedAll(ic.s); ic.s->h.assign(n.prof->base.size(), 0.f); }
                ic.s->base = n.prof->base; ic.s->maxH = n.prof->size * 0.5f;
                for (int c = 0; c < ic.s->w(); c++) if (ic.s->base[c] >= NOBASE) ic.s->h[c] = 0;
            }
            ic.prof = n.prof; ic.size = n.prof->size;
        }
        bool moved = std::fabs(ic.hx - n.x) > 1 || std::fabs(ic.hy - n.y) > 1;
        ic.hx = (float)n.x; ic.hy = (float)n.y;
        if (ic.st == Icon::REST && moved) { W.shedAll(ic.s); rest(ic); }       // spostata di colpo (es. "Ordina per")
        else if (ic.st == Icon::DROP) {
            float d = std::hypot(ic.hx - ic.s->x, ic.hy - ic.s->y);
            // dopo il rilascio Windows aggancia l'icona alla griglia: la neve la segue
            if (d < 2 * W.S || (moved && d < spacing * 1.8f)) ic.st = Icon::SETTLE;
            else if (moved || (int)(s.tick - ic.t) > 700) {
                if (d < spacing * 0.6f) ic.st = Icon::SETTLE; else { W.shedAll(ic.s); rest(ic); }
            }
        }
    }
    for (size_t i = 0; i < icons.size();) {
        if (icons[i].seen) { i++; continue; }
        W.shedAll(icons[i].s); W.remove(icons[i].s); icons.erase(icons.begin() + i);
        hitIcon = -1; if (pendingDrag) pendingDrag = false;
    }
    if (pendingDrag && (int)(s.tick - pendT) > 0) {
        pendingDrag = false;
        if (hitIcon >= 0 && hitIcon < (int)icons.size() && icons[hitIcon].sel) {
            dragging = true;
            for (auto& ic : icons) if (ic.sel) { rest(ic); ic.st = Icon::DRAG; ic.s->held = true; }
        }
    }
}

// Ricalcola le montagne quando un'icona cambia posto, anche durante il trascinamento.
static void planMounts() {
    static DWORD last = 0; static uint64_t sig = 0; DWORD now = GetTickCount();
    if (!iconsReady || (!planNow && now - last < 150)) return;
    last = now; std::vector<IRect> box; uint64_t h = 1469598103934665603ull;
    for (auto& ic : icons) {
        float x = ic.s->x + ic.size * .5f, y = ic.s->y;
        IRect r{ (int)(x - spacing * .5f), (int)y, (int)(x + spacing * .5f), (int)(y + ic.size + 40 * W.S) }; box.push_back(r);
        h = (h ^ (uint32_t)r.l) * 1099511628211ull; h = (h ^ (uint32_t)r.t) * 1099511628211ull;
    }
    if (h == sig && !planNow) return;
    sig = h; planNow = false;
    for (auto& p : W.surfs) if (p->mount && !p->gone) for (auto& m : monFull) if (m.l == (int)p->x && m.b == (int)p->y) W.planMount(*p, box, (float)m.t);
}
static void setMounts(bool on) {
    planNow = true;
    if (!on) { for (auto& p : W.surfs) if (p->mount) p->gone = true; return; }
    for (size_t i = 0; i < W.surfs.size();) { if (W.surfs[i]->mount) W.surfs.erase(W.surfs.begin() + i); else i++; }
    for (size_t i = 0; i < monFull.size(); i++) { auto& m = monFull[i]; W.addMount((float)m.l, (float)m.b, m.r - m.l, (m.b - m.t) * 0.13f, seed + (uint32_t)i * 17, (int)((m.b - m.t) * 0.75f)); }
}

static int hitTest(POINT p) {
    for (size_t i = 0; i < icons.size(); i++) {
        const Icon& c = icons[i]; float dx = std::fabs(p.x - (c.hx + c.size * .5f)), y = p.y - c.hy;
        if (y >= -4 && y < c.size + 4 && dx <= c.size * .5f + 6 * W.S) return (int)i;
        if (y >= 0 && y < c.size + 40 * W.S && dx <= spacing * 0.48f) return (int)i;
    }
    return -1;
}
static void endDrag() {
    if (dragging) for (auto& ic : icons) if (ic.st == Icon::DRAG) { ic.st = Icon::DROP; ic.t = GetTickCount(); ic.s->held = false; ic.s->vx = ic.s->vy = 0; }
    dragging = pendingDrag = false; hitIcon = -1;
}

static void mouse(float dt) {
    POINT p; if (!GetCursorPos(&p)) return;
    float a = 1 - std::exp(-dt / 0.05f);
    cvx += ((p.x - lastPt.x) / dt - cvx) * a; cvy += ((p.y - lastPt.y) / dt - cvy) * a;
    bool dn = ((GetAsyncKeyState(VK_LBUTTON) | GetAsyncKeyState(VK_RBUTTON)) & 0x8000) != 0;
    if (dn && !pressed) { downPt = p; hitIcon = overDesktop(p) ? hitTest(p) : -1; }
    if (dn && hitIcon >= 0 && !dragging && !pendingDrag &&
        (std::abs(p.x - downPt.x) > GetSystemMetrics(SM_CXDRAG) || std::abs(p.y - downPt.y) > GetSystemMetrics(SM_CYDRAG))) {
        pendingDrag = true; pendT = GetTickCount(); g_fastPoll = true; SetEvent(g_wake);
    }
    if ((!dn && pressed) || (dragging && (GetAsyncKeyState(VK_ESCAPE) & 0x8000))) endDrag();
    pressed = dn;
    bool busy = pendingDrag || dragging;
    for (auto& ic : icons) {
        if (ic.st == Icon::DRAG) { place(ic, ic.hx + p.x - downPt.x, ic.hy + p.y - downPt.y); ic.s->vx = cvx; ic.s->vy = cvy; }
        else if (ic.st == Icon::DROP) busy = true;
        else if (ic.st == Icon::SETTLE) {
            float k = 1 - std::exp(-dt * 18), nx = ic.s->x + (ic.hx - ic.s->x) * k, ny = ic.s->y + (ic.hy - ic.s->y) * k;
            place(ic, nx, ny); if (std::hypot(ic.hx - nx, ic.hy - ny) < 0.6f) rest(ic);
        }
    }
    g_fastPoll = busy;
    if (!dragging && !pendingDrag && (p.x != lastPt.x || p.y != lastPt.y) && overDesktop(p))
        W.brush((float)lastPt.x, (float)lastPt.y, (float)p.x, (float)p.y, dt);
    lastPt = p;
}

static void present() {
    if (!hWnd) return;
    HDC dc = GetDC(hWnd); if (!dc) return;
    BitBlt(dc, 0, 0, C.W, C.H, memDC, 0, 0, SRCCOPY);
    ReleaseDC(hWnd, dc);
}

static void frame() {
    static LARGE_INTEGER fq, prev; static bool vis = true; static DWORD visT = 0; LARGE_INTEGER now;
    if (!fq.QuadPart) { QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&prev); GetCursorPos(&lastPt); }
    DWORD tk = GetTickCount();
    if (dirtyLayout && (int)(tk - layoutAt) > 0) { dirtyLayout = false; layout(); }
    if (tk - visT > 400) {
        visT = tk; bool v = desktopVisible();
        if (v && !vis) { QueryPerformanceCounter(&prev); GetCursorPos(&lastPt); }
        vis = v; g_idle = !v;
        if (!hWnd || !IsWindow(hWnd)) { // Esplora risorse riavviato
            static DWORD retry = 0; hWnd = nullptr; if (tk - retry > 2000) { retry = tk; createWindowInDesktop(); }
        }
    }
    if (!vis) return;
    QueryPerformanceCounter(&now);
    float dt = float(double(now.QuadPart - prev.QuadPart) / fq.QuadPart);
    if (dt < 0.004f) return;
    prev = now; dt = std::min(dt, 0.05f);
    GdiFlush(); syncIcons(); mouse(dt); planMounts(); stepSky(); W.step(dt); C.render(W);
    if (outlines) for (auto& ic : icons) for (int c = 0; c < ic.s->w(); c++) if (ic.s->base[c] < NOBASE) {
        IRect r{ (int)std::lround(ic.s->x) - C.ox + c, (int)(ic.s->y + ic.s->base[c]) - C.oy - 2, 0, 0 }; r.r = r.l + 1; r.b = r.t + 2;
        if (C.clip(r)) { for (int y = r.t; y < r.b; y++) C.px[(size_t)y * C.W + r.l] = 0xFFFF3040; C.dirty.push_back(r); }
    }
    present();
}

#ifdef TEST_MOCK
#include "../test/mocklog.h"
#endif

static const UINT WM_CAT = WM_APP + 1, WM_OPEN = WM_APP + 2;
static const wchar_t* hotName = nullptr;
static void relayout(DWORD ms) { dirtyLayout = true; layoutAt = GetTickCount() + ms; }
#include "settings.h"

static void menu() {
    HMENU m = CreatePopupMenu(); enum { SET = 1, CAT, QUIT };
    std::wstring cat = tr(L"Fai passare il gatto delle nevi", L"Send out the snowcat"); if (hotName) cat += std::wstring(L"\t") + hotName;
    AppendMenuW(m, MF_STRING, SET, tr(L"Impostazioni\u2026", L"Settings\u2026")); SetMenuDefaultItem(m, SET, FALSE);
    AppendMenuW(m, MF_STRING | (cfg.cat ? 0 : MF_GRAYED), CAT, cat.c_str());
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr); AppendMenuW(m, MF_STRING, QUIT, tr(L"Esci", L"Quit"));
    POINT p; GetCursorPos(&p); SetForegroundWindow(hTray); SetTimer(hTray, 1, 16, nullptr);
    int c = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, hTray, nullptr);
    KillTimer(hTray, 1); DestroyMenu(m);
    if (c == SET) ui::open(); else if (c == CAT) W.startCat(); else if (c == QUIT) PostQuitMessage(0);
}

static LRESULT CALLBACK trayProc(HWND h, UINT u, WPARAM w, LPARAM l) {
    if (u == WM_TBC && WM_TBC) { Shell_NotifyIconW(NIM_ADD, &nid); relayout(1500); return 0; }
    switch (u) {
    case WM_APP: if (LOWORD(l) == WM_RBUTTONUP) menu(); else if (LOWORD(l) == WM_LBUTTONUP) ui::open(); return 0;
    case WM_OPEN: ui::open(); return 0;
    case WM_TIMER: frame(); return 0;
    case WM_HOTKEY: case WM_CAT: W.startCat(); return 0;
    case WM_DISPLAYCHANGE: relayout(800); return 0;
    case WM_SETTINGCHANGE: if (w == SPI_SETWORKAREA || (w == SPI_SETDESKWALLPAPER && cfg.own)) relayout(600); return 0;
    case WM_CLOSE: case WM_ENDSESSION: if (u == WM_CLOSE || w) PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, u, w, l);
}
static LRESULT CALLBACK wndProc(HWND h, UINT u, WPARAM w, LPARAM l) {
    if (u == WM_ERASEBKGND) return 1;
    if (u == WM_NCHITTEST) return HTTRANSPARENT;
    if (u == WM_PAINT) { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); if (memDC) BitBlt(dc, 0, 0, C.W, C.H, memDC, 0, 0, SRCCOPY); EndPaint(h, &ps); return 0; }
    return DefWindowProcW(h, u, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR cmd, int) {
    const bool wantCat = cmd && wcsstr(cmd, L"/gatto");   // "SnowDesk.exe /gatto" fa partire il gatto
    CreateMutexW(nullptr, TRUE, L"SnowDesk_istanza");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (wantCat) { if (HWND h = FindWindowW(L"SnowDeskTray", nullptr)) PostMessageW(h, WM_CAT, 0, 0); return 0; }
        if (HWND h = FindWindowW(L"SnowDeskTray", nullptr)) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(h, WM_OPEN, 0, 0); }   // gia' in funzione: mostra le impostazioni
        return 0;
    }
    ULONG_PTR gdi; Gdiplus::GdiplusStartupInput gi; Gdiplus::GdiplusStartup(&gdi, &gi, nullptr);
    timeBeginPeriod(1);
    seed = GetTickCount() * 2654435761u; W.rng.s = seed | 1;
    const bool firstRun = !regGet(L"Avviato", 0); loadCfg(); applyCfg();
    WNDCLASSW a{}; a.lpfnWndProc = trayProc; a.hInstance = inst; a.lpszClassName = L"SnowDeskTray"; RegisterClassW(&a);
    WNDCLASSW b{}; b.lpfnWndProc = wndProc; b.hInstance = inst; b.lpszClassName = L"SnowDeskWnd"; b.hCursor = LoadCursor(nullptr, IDC_ARROW); RegisterClassW(&b);
    WM_TBC = RegisterWindowMessageW(L"TaskbarCreated");
    hTray = CreateWindowExW(WS_EX_TOOLWINDOW, L"SnowDeskTray", L"SnowDesk", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
#ifdef TEST_MOCK
    mockStart();
#endif
    layout();
    nid.cbSize = sizeof nid; nid.hWnd = hTray; nid.uID = 1; nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; nid.uCallbackMessage = WM_APP;
    nid.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); lstrcpynW(nid.szTip, L"SnowDesk", 64); Shell_NotifyIconW(NIM_ADD, &nid);
    if (RegisterHotKey(hTray, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'G')) hotName = L"Ctrl+Alt+G";
    else if (RegisterHotKey(hTray, 1, MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'G')) hotName = tr(L"Ctrl+Alt+Maiusc+G", L"Ctrl+Alt+Shift+G");
    if (wantCat) W.startCat();
    if (firstRun) { regSet(L"Avviato", 1); ui::open(); }
    g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr); std::thread th(iconThread);

    LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); bool run = true;
    while (run) {
        QueryPerformanceCounter(&t0);
        MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { if (m.message == WM_QUIT) { run = false; break; } if (ui::preTranslate(m)) continue; TranslateMessage(&m); DispatchMessageW(&m); }
        if (!run) break;
        frame();
        QueryPerformanceCounter(&t1);
        int left = g_idle ? 200 : 16 - (int)((t1.QuadPart - t0.QuadPart) * 1000 / fq.QuadPart);
        MsgWaitForMultipleObjects(0, nullptr, FALSE, (DWORD)std::max(1, left), QS_ALLINPUT);
    }
    ui::close();
    if (hotName) UnregisterHotKey(hTray, 1);
    Shell_NotifyIconW(NIM_DELETE, &nid);
    if (hWnd && IsWindow(hWnd)) { HWND p = desk.parent; DestroyWindow(hWnd); RedrawWindow(p, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN); }
    g_quit = true; SetEvent(g_wake); th.join();
    timeEndPeriod(1); return 0;
}
