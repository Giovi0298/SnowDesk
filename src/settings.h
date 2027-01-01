// settings.h - finestra delle impostazioni. Disegnata con GDI+, usabile anche da tastiera
// (Tab, frecce, Spazio). Ogni voce puo' dipendere da altre: se manca cio' che le serve, si disattiva e dice perche'.
#pragma once
#ifndef SNOWDESK_VERSION
#define SNOWDESK_VERSION "dev"
#endif
#define SD_W2(x) L##x
#define SD_W(x) SD_W2(x)

namespace ui {
using namespace Gdiplus;
static HWND wnd = 0, edTitle = 0, edBody = 0; static HFONT edFont = 0; static HBRUSH edBrush = 0;
static float K = 1; static int page = 0, focus = -1, hover = -1, dragIt = -1; static bool keys = false, saveLater = false, notedClip = false;
static int kind = 0;                                   // proposta: 0 idea, 1 problema
static const int WW = 760, HH = 640, NAVW = 196;
enum Type { TOGGLE, SLIDER, SEG, BUTTON, NOTE };

struct Item {
    int page; Type type; const wchar_t *label, *hint; int* val; int mn, mx, step;
    const wchar_t* (*why)();                           // nullptr = attiva; altrimenti il motivo per cui e' disattivata
    std::wstring(*fmt)(int); std::vector<const wchar_t*> opt; void (*act)(); int indent;
    RectF r, c;                                        // riga e controllo
};
static std::vector<Item> items; static int autoV = 0, outV = 0;
static const wchar_t* pages[7]; static const int NP = 7, P_SEND = 6;

static std::wstring pct(int v) { return v ? std::to_wstring(v) + L"%" : tr(L"Niente", L"None"); }
static std::wstring pix(int v) { return std::to_wstring(v) + L" px"; }
static std::wstring secs(int v) { return v < 60 ? std::to_wstring(v) + L" s" : std::to_wstring(v / 60) + L" min" + (v % 60 ? L" " + std::to_wstring(v % 60) + L" s" : L""); }

// ---- dipendenze
static const wchar_t* always() { return nullptr; }
static const wchar_t* nMount() { return cfg.mount ? nullptr : tr(L"Servono le montagne", L"Needs mountains"); }
static const wchar_t* nIcon() { return cfg.iconSnow ? nullptr : tr(L"Serve la neve sulle icone", L"Needs snow on icons"); }
static const wchar_t* nSnow() { return cfg.snow ? nullptr : tr(L"Serve la nevicata", L"Needs snowfall"); }
static const wchar_t* nSki() { return cfg.ski ? nullptr : tr(L"Servono gli sciatori", L"Needs skiers"); }
static const wchar_t* nSkiM() { return cfg.ski ? nMount() : nSki(); }
static const wchar_t* nCat() { return cfg.cat ? nullptr : tr(L"Serve il gatto delle nevi", L"Needs the snowcat"); }
static const wchar_t* nCatM() { return cfg.cat ? nMount() : nCat(); }
static const wchar_t* nThr() { return !cfg.cat ? nCat() : cfg.catMode == 0 ? nullptr : tr(L"Solo con \u201CNeve alta\u201D", L"Only with \u201CDeep snow\u201D"); }
static const wchar_t* nEvery() { return !cfg.cat ? nCat() : cfg.catMode == 1 ? nullptr : tr(L"Solo con \u201CA intervalli\u201D", L"Only with \u201CAt intervals\u201D"); }
static const wchar_t* nScene() { return cfg.own ? tr(L"Solo con il paesaggio invernale", L"Only with winter scenery") : nullptr; }

static const wchar_t* nSkyT() { return cfg.own ? nScene() : cfg.sky == 2 ? nullptr : tr(L"Solo con \u201CSegue l'ora\u201D", L"Only with \u201CFollows the time\u201D"); }

static void invalidate() { if (wnd) InvalidateRect(wnd, nullptr, FALSE); }
static void changed(int* v) {
    if (v == &autoV) setAutorun(autoV != 0);
    else if (v == &outV) outlines = outV != 0;
    else {
        if (v == &cfg.hi) cfg.lo = std::min(cfg.lo, cfg.hi - 3);
        if (v == &cfg.lo) cfg.hi = std::max(cfg.hi, cfg.lo + 3);
        applyCfg(); saveLater = true; SetTimer(wnd, 2, 400, nullptr);
    }
    invalidate();
}
static void doCat() { W.startCat(); }
static void doClear() { for (auto& s : W.surfs) std::fill(s->h.begin(), s->h.end(), 0.f); }
static void doScene() { seed = GetTickCount() * 2654435761u; relayout(0); }
static void doDefaults() {
    if (MessageBoxW(wnd, tr(L"Riportare tutti i parametri ai valori iniziali?", L"Reset every setting to its default?"), L"SnowDesk", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    cfg = Cfg(); applyCfg(); saveCfg(); invalidate();
}
static void doPage() { ShellExecuteW(wnd, L"open", L"https://github.com/Giovi0298/SnowDesk", nullptr, nullptr, SW_SHOWNORMAL); }

// ---- proposte: nessuna chiave nel programma. Si apre nel browser un modulo di GitHub gia' compilato,
//      che la persona rilegge e invia con il proprio account.
static std::string enc(const std::wstring& w) {
    std::string u((size_t)WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr), 0), o;
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &u[0], (int)u.size(), nullptr, nullptr);
    for (unsigned char c : u) { if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c; else { char b[4]; snprintf(b, sizeof b, "%%%02X", c); o += b; } }
    return o;
}
static std::wstring text(HWND h) { int n = GetWindowTextLengthW(h); std::wstring s((size_t)n + 1, 0); GetWindowTextW(h, &s[0], n + 1); s.resize(n); std::wstring o; for (wchar_t c : s) if (c != L'\r') o += c; return o; }
static std::string proposalUrl(const std::wstring& title, const std::wstring& body, bool withBody) {
    std::string u = "https://github.com/Giovi0298/SnowDesk/issues/new?template="; u += kind ? "problema.yml" : "idea.yml";
    u += "&title=" + enc(title) + "&versione=" SNOWDESK_VERSION; if (withBody) u += "&descrizione=" + enc(body); return u;
}
static void doSend() {
    std::wstring t = text(edTitle), b = text(edBody);
    if (t.empty() || b.empty()) { MessageBoxW(wnd, tr(L"Scrivi un titolo e una descrizione.", L"Write a title and a description."), L"SnowDesk", MB_ICONINFORMATION); SetFocus(t.empty() ? edTitle : edBody); return; }
    std::string u = proposalUrl(t, b, true); notedClip = false;
    if (u.size() > 1900) {                             // indirizzo troppo lungo per Windows: il testo passa dagli appunti
        u = proposalUrl(t, b, false); std::wstring c; for (wchar_t ch : b) { if (ch == L'\n') c += L'\r'; c += ch; }
        if (OpenClipboard(wnd)) { EmptyClipboard(); if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (c.size() + 1) * 2)) { memcpy(GlobalLock(g), c.c_str(), (c.size() + 1) * 2); GlobalUnlock(g); SetClipboardData(CF_UNICODETEXT, g); notedClip = true; } CloseClipboard(); }
        MessageBoxW(wnd, tr(L"Il testo \u00e8 lungo: l'ho copiato negli appunti. Nella pagina che si apre, incollalo nella descrizione con Ctrl+V.", L"The text is long, so it was copied to the clipboard. Paste it into the description on the page that opens with Ctrl+V."), L"SnowDesk", MB_ICONINFORMATION);
    }
#ifdef TEST_MOCK
    if (FILE* f = fopen("url.txt", "w")) { fputs(u.c_str(), f); fclose(f); } return;
#endif
    std::wstring w(u.begin(), u.end()); ShellExecuteW(wnd, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

static void build() {
    items.clear(); autoV = autorun(); outV = outlines;
    pages[0] = tr(L"Neve", L"Snow"); pages[1] = tr(L"Montagne", L"Mountains"); pages[2] = tr(L"Sciatori", L"Skiers"); pages[3] = tr(L"Gatto delle nevi", L"Snowcat");
    pages[4] = tr(L"Sfondo", L"Background"); pages[5] = tr(L"Generale", L"General"); pages[6] = tr(L"Proponi un'idea", L"Suggest an idea");
    auto tog = [&](int p, const wchar_t* l, const wchar_t* h, int* v, const wchar_t* (*why)() = always, int ind = 0) { items.push_back({ p, TOGGLE, l, h, v, 0, 1, 1, why, nullptr, {}, nullptr, ind, {}, {} }); };
    auto sli = [&](int p, const wchar_t* l, const wchar_t* h, int* v, int a, int b, int st, std::wstring(*f)(int), const wchar_t* (*why)() = always, int ind = 0) { items.push_back({ p, SLIDER, l, h, v, a, b, st, why, f, {}, nullptr, ind, {}, {} }); };
    auto seg = [&](int p, const wchar_t* l, const wchar_t* h, int* v, std::vector<const wchar_t*> o, const wchar_t* (*why)() = always, int ind = 0) { items.push_back({ p, SEG, l, h, v, 0, (int)o.size() - 1, 1, why, nullptr, o, nullptr, ind, {}, {} }); };
    auto but = [&](int p, const wchar_t* l, const wchar_t* h, const wchar_t* cap, void (*act)(), const wchar_t* (*why)() = always, int ind = 0) { items.push_back({ p, BUTTON, l, h, nullptr, 0, 0, 0, why, nullptr, { cap }, act, ind, {}, {} }); };
    sli(0, tr(L"Nevicata", L"Snowfall"), tr(L"Da niente a bufera", L"From none to blizzard"), &cfg.snow, 0, 300, 5, pct);
    sli(0, tr(L"Vento", L"Wind"), tr(L"Quanto spinge i fiocchi", L"How hard it pushes the flakes"), &cfg.wind, 0, 300, 10, pct, nSnow, 1);
    tog(0, tr(L"Neve sulle icone", L"Snow on icons"), tr(L"Si posa seguendone la forma", L"Settles along their outline"), &cfg.iconSnow);
    sli(0, tr(L"Tenuta", L"Grip"), tr(L"Velocit\u00e0 a cui cade se trascini", L"Drag speed that shakes it off"), &cfg.hold, 40, 300, 10, pct, nIcon, 1);
    tog(0, tr(L"Il mouse sposta la neve", L"Mouse moves the snow"), tr(L"Passaci sopra per spingerla o lanciarla", L"Sweep over it to push or throw it"), &cfg.mouse);
    but(0, tr(L"Ricomincia da capo", L"Start over"), tr(L"Toglie la neve da icone, base e montagne", L"Clears icons, ground and mountains"), tr(L"Togli la neve", L"Clear snow"), doClear);
    tog(1, tr(L"Montagne sotto le icone", L"Mountains below the icons"), tr(L"Cambiano forma quando sposti le icone", L"They reshape as you move icons"), &cfg.mount);
    sli(1, tr(L"Altezza", L"Height"), tr(L"Non coprono mai le icone", L"They never cover the icons"), &cfg.height, 50, 140, 5, pct, nMount, 1);
    tog(1, tr(L"Seggiovie", L"Chairlifts"), tr(L"Sui pendii pi\u00f9 lunghi, portano su gli sciatori", L"On the longest slopes, carrying skiers up"), &cfg.lift, nMount, 1);
    tog(1, tr(L"Skilift", L"Drag lifts"), tr(L"Solo sulle salite corte, trainano gli sciatori", L"Only on short climbs, towing skiers up"), &cfg.tow, nMount, 1);
    tog(2, tr(L"Sciatori di fondo", L"Cross-country skiers"), tr(L"Da soli o in gruppo", L"Alone or in groups"), &cfg.ski);
    tog(2, tr(L"Sulla base", L"Along the bottom"), tr(L"Sopra la barra delle applicazioni", L"Above the taskbar"), &cfg.skiFloor, nSki, 1);
    tog(2, tr(L"Sulle montagne", L"On the mountains"), tr(L"Seguono i pendii e usano gli impianti", L"They follow slopes and use the lifts"), &cfg.skiMount, nSkiM, 1);
    seg(2, tr(L"Quanti", L"How many"), L"", &cfg.skiAmount, { tr(L"Pochi", L"Few"), tr(L"Normali", L"Normal"), tr(L"Tanti", L"Many") }, nSki, 1);
    tog(2, tr(L"Cadono se li colpisci", L"Fall when hit"), tr(L"Colpiscili col mouse in movimento", L"Hit them with the moving mouse"), &cfg.skiFall, nSki, 1);
    tog(3, tr(L"Gatto delle nevi", L"Snowcat"), tr(L"Spiana la neve e ne abbassa il livello", L"Grooms the snow and lowers its level"), &cfg.cat);
    tog(3, tr(L"Sulla base", L"Along the bottom"), nullptr, &cfg.catFloor, nCat, 1);
    tog(3, tr(L"Sulle montagne", L"On the mountains"), nullptr, &cfg.catMount, nCatM, 1);
    seg(3, tr(L"Quando passa", L"When it runs"), L"", &cfg.catMode, { tr(L"Neve alta", L"Deep snow"), tr(L"A intervalli", L"At intervals"), tr(L"A comando", L"On demand") }, nCat, 1);
    sli(3, tr(L"Parte sopra", L"Starts above"), nullptr, &cfg.hi, 8, 80, 1, pix, nThr, 2);
    sli(3, tr(L"Si ferma sotto", L"Stops below"), nullptr, &cfg.lo, 2, 60, 1, pix, nThr, 2);
    sli(3, tr(L"Pausa fra i passaggi", L"Pause between runs"), nullptr, &cfg.every, 10, 600, 10, secs, nEvery, 2);
    but(3, tr(L"Fallo passare adesso", L"Send it out now"), hotName, tr(L"Parti!", L"Go!"), doCat, nCat, 1);
    seg(4, tr(L"Immagine", L"Picture"), L"", &cfg.own, { tr(L"Paesaggio invernale", L"Winter scenery"), tr(L"Il mio sfondo", L"My wallpaper") });
    seg(4, tr(L"Cielo", L"Sky"), L"", &cfg.sky, { tr(L"Notte", L"Night"), tr(L"Giorno", L"Day"), tr(L"Segue l'ora", L"Follows the time") }, nScene, 1);
    items.push_back({ 4, NOTE, tr(L"Sole e luna", L"Sun and moon"), tr(L"Calcolati da data, ora e fuso orario, con alba, tramonto e fasi lunari", L"Worked out from date, time and time zone, with sunrise, sunset and moon phases"), nullptr, 0, 0, 0, nSkyT, nullptr, {}, nullptr, 2, {}, {} });
    but(4, tr(L"Nuovo paesaggio", L"New scenery"), tr(L"Cambia monti, boschi e luna", L"New mountains, woods and moon"), tr(L"Genera", L"Generate"), doScene, nScene, 1);
    tog(5, tr(L"Avvia con Windows", L"Start with Windows"), tr(L"Parte da solo quando accendi il PC", L"Runs by itself when you sign in"), &autoV);
    tog(5, tr(L"Mostra i contorni rilevati", L"Show detected outlines"), tr(L"Diagnosi: linea rossa sul bordo delle icone", L"Diagnostics: red line along icon edges"), &outV);
    but(5, tr(L"Valori iniziali", L"Defaults"), tr(L"Riporta tutti i parametri all'inizio", L"Resets every setting"), tr(L"Ripristina", L"Reset"), doDefaults);
    but(5, L"SnowDesk " SD_W(SNOWDESK_VERSION), tr(L"Codice, novit\u00e0 e aggiornamenti", L"Source, news and updates"), tr(L"Apri GitHub", L"Open GitHub"), doPage);
    seg(P_SEND, tr(L"Che cosa vuoi mandare?", L"What would you like to send?"), L"", &kind, { tr(L"Un'idea", L"An idea"), tr(L"Un problema", L"A problem") });
    but(P_SEND, L"", nullptr, tr(L"Continua su GitHub", L"Continue on GitHub"), doSend);
    float y[NP]; for (float& v : y) v = 84;
    for (auto& i : items) {
        const float h = i.type == SEG ? 84.f : i.hint && *i.hint ? 62.f : 50.f, x = NAVW + 24.f + i.indent * 20, w = WW - 24 - x;
        if (i.page == P_SEND && i.type == BUTTON) { i.r = RectF(NAVW + 24.f, HH - 74.f, (float)WW - NAVW - 48, 50); i.c = RectF(WW - 24.f - 210, HH - 68.f, 210, 38); continue; }
        i.r = RectF(x, y[i.page], w, h); y[i.page] += h + 7;
        i.c = i.type == TOGGLE ? RectF(x + w - 62, i.r.Y + h / 2 - 12, 46, 24) : i.type == SLIDER ? RectF(x + w - 196, i.r.Y + h / 2 - 1, 180, 18)
            : i.type == NOTE ? RectF(x + w, i.r.Y, 0, 0): i.type == SEG ? RectF(x + 14, i.r.Y + 40, w - 28, 32) : RectF(x + w - 150, i.r.Y + h / 2 - 17, 136, 34);
    }
}

// ---- disegno
static Color A(uint32_t rgb, int a = 255) { return Color((BYTE)a, (BYTE)(rgb >> 16), (BYTE)(rgb >> 8), (BYTE)rgb); }
static void round(GraphicsPath& p, RectF r, float d) { d = std::min(d, std::min(r.Width, r.Height)); p.AddArc(r.X, r.Y, d, d, 180, 90); p.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90); p.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90); p.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90); p.CloseFigure(); }
static void fill(Graphics& g, RectF r, float rad, Color c) { GraphicsPath p; round(p, r, rad * 2); SolidBrush b(c); g.FillPath(&b, &p); }
static void line(Graphics& g, RectF r, float rad, Color c, float w = 1) { GraphicsPath p; round(p, r, rad * 2); Pen n(c, w); g.DrawPath(&n, &p); }
static void txt(Graphics& g, const std::wstring& s, RectF r, float size, Color c, int style = FontStyleRegular, StringAlignment al = StringAlignmentNear, bool wrap = false) {
    static const bool has = FontFamily(L"Segoe UI").IsAvailable(); FontFamily ff(has ? L"Segoe UI" : L"Tahoma"); Font f(has || ff.IsAvailable() ? &ff : FontFamily::GenericSansSerif(), size, style, UnitPixel);
    StringFormat sf; sf.SetAlignment(al); sf.SetLineAlignment(wrap ? StringAlignmentNear : StringAlignmentCenter); if (!wrap) { sf.SetFormatFlags(StringFormatFlagsNoWrap); sf.SetTrimming(StringTrimmingEllipsisCharacter); }
    SolidBrush b(c); g.DrawString(s.c_str(), (INT)s.size(), &f, r, &sf, &b);
}
static const uint32_t cBG = 0x111A2E, cNAV = 0x0C1322, cCARD = 0x1B2740, cLINE = 0x33456B, cTXT = 0xF1F5FD, cDIM = 0xA3B3D1, cOFF = 0x74839F, cACC = 0x5AB0F5, cRED = 0xD83A3F;

static RectF navR(int i) { return RectF(12, 84 + i * 44.f, NAVW - 24.f, 38); }
static void paint(HDC out) {
    RECT cr; GetClientRect(wnd, &cr); if (cr.right < 1 || cr.bottom < 1) return;
    HDC dc = CreateCompatibleDC(out); HBITMAP bm = CreateCompatibleBitmap(out, cr.right, cr.bottom); HGDIOBJ ob = SelectObject(dc, bm);
    {
        Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit); g.Clear(A(cBG)); g.ScaleTransform(K, K);
        SolidBrush nb(A(cNAV)); g.FillRectangle(&nb, 0.f, 0.f, (float)NAVW, (float)HH + 9);
        // cresta innevata in fondo alla colonna
        PointF m[] = { {0,HH + 9.f},{0,HH - 62.f},{34,HH - 96.f},{66,HH - 70.f},{104,HH - 122.f},{146,HH - 78.f},{170,HH - 92.f},{(float)NAVW,HH - 66.f},{(float)NAVW,HH + 9.f} }; SolidBrush mb(A(0x22345A)); g.FillPolygon(&mb, m, 9);
        Pen sn(A(0xE9F1FC), 4); sn.SetLineJoin(LineJoinRound); g.DrawLines(&sn, m + 1, 7);
        Pen fl(A(cACC), 2.4f); fl.SetStartCap(LineCapRound); fl.SetEndCap(LineCapRound);
        for (int k = 0; k < 6; k++) { float a = k * 1.0472f + .5236f, cx = 32, cy = 40, c = std::cos(a), s = std::sin(a); g.DrawLine(&fl, cx, cy, cx + 13 * c, cy + 13 * s); for (int q = -1; q < 2; q += 2) g.DrawLine(&fl, cx + 7 * c, cy + 7 * s, cx + 11 * std::cos(a + q * .5f), cy + 11 * std::sin(a + q * .5f)); }
        txt(g, L"SnowDesk", RectF(52, 20, 140, 40), 20, A(cTXT), FontStyleBold);
        for (int i = 0; i < NP; i++) {
            RectF r = navR(i); if (i == page) fill(g, r, 9, A(cACC, 52)); else if (hover == 1000 + i) fill(g, r, 9, A(0xFFFFFF, 16));
            if (i == page) fill(g, RectF(r.X, r.Y + 9, 3.5f, 20), 1.7f, A(cACC));
            txt(g, pages[i], RectF(r.X + 14, r.Y, r.Width - 16, r.Height), 14.5f, A(i == page ? cTXT : cDIM), i == page ? FontStyleBold : FontStyleRegular);
            if (keys && focus == 1000 + i) line(g, r, 9, A(cTXT), 2);
        }
        txt(g, pages[page], RectF(NAVW + 24.f, 20, 500, 44), 25, A(cTXT), FontStyleBold);
        for (size_t n = 0; n < items.size(); n++) {
            Item& i = items[n]; if (i.page != page) continue;
            const wchar_t* why = i.why(); const bool on = !why; const bool foc = keys && focus == (int)n; const uint32_t t1 = on ? cTXT : cOFF, t2 = on ? cDIM : cOFF; const uint32_t acc = on ? cACC : 0x4A5876;
            const bool bare = page == P_SEND && i.type == BUTTON;
            if (!bare) { fill(g, i.r, 10, A(cCARD, on ? 255 : 140)); }
            const std::wstring hint = why ? why : i.hint ? i.hint : L""; const float tw = i.type == SEG ? i.r.Width - 28 : i.c.X - i.r.X - 24 - (i.type == SLIDER ? 74 : 0);
            if (i.type == SEG) { txt(g, i.label, RectF(i.r.X + 14, i.r.Y + 9, tw, 24), 15, A(t1), FontStyleBold); if (why) txt(g, why, RectF(i.r.X + 14, i.r.Y + 9, tw, 24), 12.5f, A(t2), FontStyleRegular, StringAlignmentFar); }
            else if (!bare) {
                const bool two = !hint.empty() && i.r.Height > 55; txt(g, i.label, RectF(i.r.X + 14, i.r.Y + (two ? 9 : 0), tw, two ? 24 : i.r.Height), 15, A(t1), FontStyleBold);
                if (two) txt(g, hint, RectF(i.r.X + 14, i.r.Y + 32, tw + (i.type == SLIDER ? 70 : 0), 20), 12.5f, A(t2));
                else if (!hint.empty()) { if (i.type == TOGGLE || i.type == BUTTON) txt(g, hint, RectF(i.r.X + 14, i.r.Y, tw, i.r.Height), 12.5f, A(t2), FontStyleRegular, StringAlignmentFar); }
            }
            if (i.type == TOGGLE) {
                const bool v = *i.val != 0; fill(g, i.c, 12, v ? A(acc) : A(0x33415F)); if (!v) line(g, i.c, 12, A(on ? 0x7F90B2 : 0x4A5876), 1.3f);
                SolidBrush kb(A(on ? 0xFFFFFF : 0x9AA7C0)); g.FillEllipse(&kb, i.c.X + (v ? i.c.Width - 21 : 3), i.c.Y + 3, 18.f, 18.f); if (foc) line(g, RectF(i.c.X - 4, i.c.Y - 4, i.c.Width + 8, i.c.Height + 8), 15, A(cTXT), 2);
            } else if (i.type == SLIDER) {
                const float f = float(*i.val - i.mn) / (i.mx - i.mn), y = i.r.Y + i.r.Height / 2, x = i.c.X + 9, w = i.c.Width - 18;
                fill(g, RectF(x, y - 2.5f, w, 5), 2.5f, A(0x3A4A6E)); if (f > 0.01f) fill(g, RectF(x, y - 2.5f, std::max(5.f, w * f), 5), 2.5f, A(acc));
                SolidBrush kb(A(on ? 0xFFFFFF : 0x9AA7C0)); g.FillEllipse(&kb, x + w * f - 9, y - 9, 18.f, 18.f); if (foc) { Pen p(A(cACC), 2.5f); g.DrawEllipse(&p, x + w * f - 12, y - 12, 24.f, 24.f); }
                txt(g, i.fmt(*i.val), RectF(i.c.X - 100, y - 24, 98, 24 * (i.r.Height > 55 ? 1.f : 2.f)), 13.5f, A(on ? cTXT : cOFF), FontStyleBold, StringAlignmentFar);
            } else if (i.type == SEG) {
                fill(g, i.c, 8, A(0x111A2E)); const float w = i.c.Width / i.opt.size();
                for (size_t k = 0; k < i.opt.size(); k++) { RectF s(i.c.X + w * k + 2, i.c.Y + 2, w - 4, i.c.Height - 4); const bool sel = *i.val == (int)k; if (sel) fill(g, s, 7, A(on ? 0x2F6FAE : 0x33415F)); txt(g, i.opt[k], s, 13.5f, A(sel ? (on ? 0xFFFFFF : 0x9AA7C0) : t2), sel ? FontStyleBold : FontStyleRegular, StringAlignmentCenter); }
                if (foc) line(g, RectF(i.c.X - 2, i.c.Y - 2, i.c.Width + 4, i.c.Height + 4), 9, A(cTXT), 2);
            } else if (i.type == BUTTON) {
                const bool strong = bare; fill(g, i.c, 8, A(!on ? 0x26324D : strong ? 0x2F6FAE : hover == (int)n ? 0x3D5380 : 0x304468)); txt(g, i.opt[0], i.c, 14, A(on ? 0xFFFFFF : cOFF), FontStyleBold, StringAlignmentCenter);
                if (foc) line(g, RectF(i.c.X - 3, i.c.Y - 3, i.c.Width + 6, i.c.Height + 6), 10, A(cTXT), 2);
            }
        }
        if (page == P_SEND) {
            const float x = NAVW + 24.f, w = WW - NAVW - 48.f;
            txt(g, tr(L"Titolo", L"Title"), RectF(x, 180, w, 22), 14, A(cTXT), FontStyleBold); line(g, RectF(x, 204, w, 36), 7, A(cLINE), 1.5f); fill(g, RectF(x + 1, 205, w - 2, 34), 6, A(cCARD));
            txt(g, kind ? tr(L"Che cosa succede? Come si ripete?", L"What happens? How can it be repeated?") : tr(L"Descrivi la tua idea", L"Describe your idea"), RectF(x, 250, w, 22), 14, A(cTXT), FontStyleBold); line(g, RectF(x, 274, w, 176), 7, A(cLINE), 1.5f); fill(g, RectF(x + 1, 275, w - 2, 174), 6, A(cCARD));
            txt(g, tr(L"Si apre una pagina di GitHub gi\u00e0 compilata: rileggi e premi \u201CSubmit new issue\u201D. Serve un account GitHub gratuito. Finch\u00e9 non premi quel pulsante la proposta non viene pubblicata.\nSar\u00e0 pubblica, con il tuo nome utente: non scrivere dati personali. Oltre al testo si aggiunge solo la versione di SnowDesk.",
                L"A pre-filled GitHub page opens: check it and press \u201CSubmit new issue\u201D. You need a free GitHub account. The suggestion is not published until you press that button.\nIt will be public under your username, so leave out personal details. Only the SnowDesk version is added to your text."), RectF(x, 462, w, 100), 13, A(cDIM), FontStyleRegular, StringAlignmentNear, true);
        }
    }
    BitBlt(out, 0, 0, cr.right, cr.bottom, dc, 0, 0, SRCCOPY); SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
}

// ---- interazione
static void placeEdits() {
    if (!edTitle) return; const int x = (int)((NAVW + 34) * K), w = (int)((WW - NAVW - 68) * K); const int sh = page == P_SEND ? SW_SHOW : SW_HIDE;
    HFONT f = CreateFontW(-(int)(15 * K), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); for (HWND h : { edTitle, edBody }) SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE); if (edFont) DeleteObject(edFont); edFont = f;
    MoveWindow(edTitle, x, (int)(212 * K), w, (int)(22 * K), TRUE); MoveWindow(edBody, x, (int)(282 * K), w, (int)(160 * K), TRUE); ShowWindow(edTitle, sh); ShowWindow(edBody, sh);
}
static void setPage(int p) { page = p; hover = -1; dragIt = -1; placeEdits(); invalidate(); }
static int hit(float x, float y, bool ctl = false) {
    for (int i = 0; i < NP; i++) if (navR(i).Contains(x, y)) return 1000 + i;
    for (size_t n = 0; n < items.size(); n++) { Item& i = items[n]; if (i.page != page) continue; RectF r = i.type == TOGGLE && !ctl ? i.r : i.c; if (i.type == SLIDER) r.Inflate(6, 12); if (r.Contains(x, y)) return (int)n; }
    return -1;
}
static void slideTo(Item& i, float x) {
    float f = std::max(0.f, std::min(1.f, (x - i.c.X - 9) / (i.c.Width - 18))); int v = i.mn + (int)std::lround(f * (i.mx - i.mn) / i.step) * i.step; v = std::max(i.mn, std::min(i.mx, v));
    if (v != *i.val) { *i.val = v; changed(i.val); }
}
static void press(int n, float x) {
    if (n >= 1000) { setPage(n - 1000); return; }
    if (n < 0) return;
    Item& i = items[n]; if (i.why()) return;
    if (i.type == TOGGLE) { *i.val = !*i.val; changed(i.val); }
    else if (i.type == SLIDER) { dragIt = n; SetCapture(wnd); slideTo(i, x); }
    else if (i.type == SEG) { int k = std::max(0, std::min(i.mx, (int)((x - i.c.X) / (i.c.Width / i.opt.size())))); if (*i.val != k) { *i.val = k; if (i.val == &kind) invalidate(); else changed(i.val); } }
    else if (i.type == BUTTON) i.act();
}
static void moveFocus(int dir) {
    std::vector<int> o; for (int i = 0; i < NP; i++) o.push_back(1000 + i);
    for (size_t n = 0; n < items.size(); n++) if (items[n].page == page && !items[n].why() && items[n].type != NOTE) { if (page == P_SEND && items[n].type == BUTTON) { o.push_back(2000); o.push_back(2001); } o.push_back((int)n); }
    HWND f = GetFocus(); int cur = f == edTitle ? 2000 : f == edBody ? 2001 : focus; auto it = std::find(o.begin(), o.end(), cur);
    int k = it == o.end() ? (dir > 0 ? page : (int)o.size() - 1) : (int)((it - o.begin() + dir + (int)o.size()) % (int)o.size());
    keys = true; focus = o[k]; SetFocus(focus == 2000 ? edTitle : focus == 2001 ? edBody : wnd); invalidate();
}
static bool preTranslate(MSG& m) {
    if (!wnd || (m.hwnd != wnd && !IsChild(wnd, m.hwnd)) || m.message != WM_KEYDOWN) return false;
    if (m.wParam == VK_TAB) { moveFocus(GetKeyState(VK_SHIFT) & 0x8000 ? -1 : 1); return true; }
    if (m.wParam == VK_ESCAPE) { DestroyWindow(wnd); return true; }
    if ((m.hwnd == edTitle || m.hwnd == edBody) && m.wParam == 'A' && (GetKeyState(VK_CONTROL) & 0x8000)) { SendMessageW(m.hwnd, EM_SETSEL, 0, -1); return true; }
    return false;
}
static void key(WPARAM k) {
    const int d = k == VK_RIGHT || k == VK_UP ? 1 : k == VK_LEFT || k == VK_DOWN ? -1 : 0;
    if (focus >= 1000 && focus < 2000) { if (k == VK_UP || k == VK_DOWN) { focus = 1000 + (focus - 1000 + (k == VK_DOWN ? 1 : NP - 1)) % NP; keys = true; setPage(focus - 1000); } else if (k == VK_SPACE || k == VK_RETURN) setPage(focus - 1000); return; }
    if (focus < 0 || focus >= (int)items.size() || items[focus].page != page) return;
    Item& i = items[focus]; if (i.why()) return; keys = true;
    if ((i.type == TOGGLE || i.type == BUTTON) && (k == VK_SPACE || k == VK_RETURN)) press(focus, 0);
    else if ((i.type == SLIDER || i.type == SEG) && d) { int v = std::max(i.mn, std::min(i.mx, *i.val + (i.type == SEG && (k == VK_UP || k == VK_DOWN) ? -d : d) * i.step)); if (v != *i.val) { *i.val = v; if (i.val == &kind) invalidate(); else changed(i.val); } }
}
static void sizeFor(int dpi, RECT* at) {
    K = dpi / 96.f; RECT r{ 0, 0, (int)(WW * K), (int)(HH * K) }; const DWORD st = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX; AdjustWindowRectExForDpi(&r, st, FALSE, 0, dpi);
    int w = r.right - r.left, h = r.bottom - r.top, x, y;
    if (at) { x = at->left; y = at->top; } else { MONITORINFO mi{}; mi.cbSize = sizeof mi; POINT p; GetCursorPos(&p); GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &mi); 
        const int ah = mi.rcWork.bottom - mi.rcWork.top, aw = mi.rcWork.right - mi.rcWork.left;
        if (h > ah || w > aw) { K *= std::min((float)ah / h, (float)aw / w); RECT q{ 0, 0, (int)(WW * K), (int)(HH * K) }; AdjustWindowRectExForDpi(&q, st, FALSE, 0, dpi); w = q.right - q.left; h = q.bottom - q.top; }   // schermi piccoli
        x = mi.rcWork.left + (aw - w) / 2; y = mi.rcWork.top + (ah - h) / 2; }
    SetWindowPos(wnd, nullptr, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE); placeEdits();
}
static LRESULT CALLBACK proc(HWND h, UINT u, WPARAM w, LPARAM l) {
    const float x = GET_X_LPARAM(l) / K, y = GET_Y_LPARAM(l) / K;
    switch (u) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); paint(dc); EndPaint(h, &ps); return 0; }
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: { SetFocus(h); int n = hit(x, y); keys = false; focus = n; press(n, x); invalidate(); return 0; }
    case WM_MOUSEMOVE: {
        if (dragIt >= 0) { slideTo(items[dragIt], x); return 0; }
        int n = hit(x, y); if (n != hover) { hover = n; invalidate(); } TRACKMOUSEEVENT t{ sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); return 0; }
    case WM_MOUSELEAVE: hover = -1; invalidate(); return 0;
    case WM_LBUTTONUP: case WM_CAPTURECHANGED: if (dragIt >= 0) { dragIt = -1; if (u == WM_LBUTTONUP) ReleaseCapture(); } return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT && (HWND)w == h) { bool hand = hover >= 1000 || (hover >= 0 && !items[hover].why()); SetCursor(LoadCursor(nullptr, hand ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
    case WM_KEYDOWN: key(w); return 0;
    case WM_CTLCOLOREDIT: SetTextColor((HDC)w, RGB(0xF1, 0xF5, 0xFD)); SetBkColor((HDC)w, RGB(0x1B, 0x27, 0x40)); return (LRESULT)edBrush;
    case WM_TIMER: if (w == 1) frame(); else if (w == 2) { KillTimer(h, 2); if (saveLater) { saveLater = false; saveCfg(); } } return 0;
    case WM_ENTERSIZEMOVE: SetTimer(h, 1, 16, nullptr); return 0;          // lo sfondo resta vivo mentre si sposta la finestra
    case WM_EXITSIZEMOVE: KillTimer(h, 1); return 0;
    case WM_ACTIVATE: if (LOWORD(w)) { autoV = autorun(); outV = outlines; invalidate(); } break;
    case WM_DPICHANGED: sizeFor(HIWORD(w), (RECT*)l); invalidate(); return 0;
    case WM_DESTROY: if (saveLater) { saveLater = false; saveCfg(); } wnd = edTitle = edBody = 0; focus = hover = dragIt = -1; return 0;
    }
    return DefWindowProcW(h, u, w, l);
}
static void open() {
    if (wnd) { ShowWindow(wnd, SW_RESTORE); SetForegroundWindow(wnd); return; }
    HINSTANCE I = GetModuleHandleW(nullptr); static bool reg = false;
    if (!reg) { reg = true; WNDCLASSW c{}; c.style = CS_DBLCLKS; c.lpfnWndProc = proc; c.hInstance = I; c.lpszClassName = L"SnowDeskSettings"; c.hIcon = LoadIconW(I, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursor(nullptr, IDC_ARROW); RegisterClassW(&c); edBrush = CreateSolidBrush(RGB(0x1B, 0x27, 0x40)); }
    build();
    wnd = CreateWindowExW(0, L"SnowDeskSettings", tr(L"SnowDesk \u2013 Impostazioni", L"SnowDesk \u2013 Settings"), WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN, 0, 0, 100, 100, nullptr, nullptr, I, nullptr);
    if (!wnd) return;
    if (HMODULE dw = LoadLibraryW(L"dwmapi.dll")) { typedef HRESULT(WINAPI* F)(HWND, DWORD, LPCVOID, DWORD); if (F f = (F)(void*)GetProcAddress(dw, "DwmSetWindowAttribute")) { BOOL on = TRUE; f(wnd, 20, &on, sizeof on); } }   // barra del titolo scura
    edTitle = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 10, 10, wnd, nullptr, I, nullptr); SendMessageW(edTitle, EM_SETLIMITTEXT, 120, 0);
    edBody = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL, 0, 0, 10, 10, wnd, nullptr, I, nullptr); SendMessageW(edBody, EM_SETLIMITTEXT, 3000, 0);
    POINT p; GetCursorPos(&p); sizeFor((int)GetDpiForWindow(wnd), nullptr);
    { RECT r; GetWindowRect(wnd, &r); UINT d = GetDpiForWindow(wnd); if (std::fabs(d / 96.f - K) > .01f && K >= 1) sizeFor((int)d, nullptr); }
    ShowWindow(wnd, SW_SHOW); SetForegroundWindow(wnd);
}
static void close() { if (wnd) DestroyWindow(wnd); }
}
