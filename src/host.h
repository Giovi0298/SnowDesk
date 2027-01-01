// host.h - tutto cio' che serve a una piattaforma per ospitare il motore: schermo, parametri, icone, disegno.
// Usato da Android e KDE. La versione Windows ha la sua (main.cpp), perche' gestisce piu' monitor.
#pragma once
#include "sim.h"
#include <map>
#include <string>

struct Host {
    enum { SNOW, WIND, ICON_SNOW, HOLD, POINTER, MOUNT, HEIGHT, LIFT, TOW, SKI, SKI_FLOOR, SKI_MOUNT, SKI_AMOUNT, SKI_FALL, CAT, CAT_FLOOR, CAT_MOUNT, CAT_MODE, CAT_HI, CAT_LO, CAT_EVERY, NPARAM };
    int par[NPARAM] = { 100, 100, 1, 100, 1, 1, 100, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 25, 10, 60 };
    enum { REST, DRAG, DROP, SETTLE };
    struct HIcon { Surf* s; float hx, hy; int size; bool seen, plan; int st = REST; float t = 0; };

    World W; Canvas C; std::vector<uint32_t> px, bg; std::map<std::string, HIcon> icons;
    int w = 0, h = 0, floorY = 0; uint32_t seed = 1; Surf *floor = nullptr, *mount = nullptr; bool replan = false; float planWait = 0;

    SkyClock clock; SkyPainter painter; bool own = false;
    static std::vector<uint32_t> paint(int w, int h, int floorY, float S, uint32_t seed, const Sky& sky) {
        std::vector<uint32_t> v((size_t)w * h, 0xFF000000u); renderScene(v.data(), w, { 0, 0, w, floorY }, S, seed, sky); const float D = sky.day; auto m = [&](float a, float b) { return a + (b - a) * D; };
        for (int y = floorY; y < h; y++) {                  // sotto la base: manto nevoso, dove il telefono tiene la barra delle app
            float t = std::min(1.f, (y - floorY) / (150.f * S)); int r = (int)(m(178, 206) - m(92, 34) * t), g = (int)(m(201, 222) - m(90, 30) * t), b = (int)(m(231, 240) - m(80, 22) * t);
            for (int x = 0; x < w; x++) { int n = (int)(hash1(x * 7919 + y * 104729, seed) * 5) - 2; v[(size_t)y * w + x] = 0xFF000000u | ((r + n) << 16) | ((g + n) << 8) | (b + n); }
        }
        return v;
    }
    // modo: SkyClock::NIGHT, DAY o TIME; lat e lon NOWHERE se non si conoscono
    void setSky(int mode, double lat = SkyClock::NOWHERE, double lon = SkyClock::NOWHERE) { clock.set(mode, lat, lon); }
    void stepSky() {
        if (own || !w) return;
        if (painter.take()) { W.sky = painter.sky; C.swapScene(std::move(painter.out)); }
        Sky s; if (!painter.busy() && clock.due(w, h, s)) { const int a = w, b = h, f = floorY; const float S = W.S; const uint32_t sd = seed; painter.start(s, 0, [=](const Sky& k) { return paint(a, b, f, S, sd, k); }); }
    }

    // custom: immagine w*h 0xAARRGGBB al posto del paesaggio, oppure nullptr
    void resize(int w_, int h_, int floorY_, float S, uint32_t seed_, const uint32_t* custom) {
        const bool same = floor && w_ == w && h_ == h && floorY_ == floorY && S == W.S; std::vector<float> hf, hm, bm;
        if (same) { hf = floor->h; if (mount) { hm = mount->h; bm = mount->base; } }
        w = w_; h = h_; floorY = std::max(8, std::min(h_, floorY_)); W.S = S; seed = seed_; W.rng.s = seed | 1;
        W.surfs.clear(); W.cats.clear(); W.skiers.clear(); W.lifts.clear(); W.fl.clear(); W.mons.clear(); W.spawnAcc.clear(); W.hasMount = false; mount = nullptr;
        W.mons.push_back({ 0, 0, w, floorY }); W.maxFlakes = 5000;
        floor = W.add(true, 0, (float)floorY, std::vector<float>(w, 0.f)); floor->maxH = std::max(60 * S, floorY * 0.13f);
        bg.assign((size_t)w * h, 0xFF000000u);
        painter.cancel(); own = custom != nullptr; clock.force = false; clock.shown = W.sky = own ? cielo::night() : clock.now();
        if (custom) for (size_t i = 0; i < bg.size(); i++) bg[i] = custom[i] | 0xFF000000u; else bg = paint(w, h, floorY, S, seed, W.sky);
        C.W = w; C.H = h; C.ox = C.oy = 0; C.scene = bg; C.drawn.clear(); C.dirty.clear(); px = bg; C.px = px.data(); C.bg = bg.data();
        if (same) floor->h = hf;
        if (par[MOUNT]) { newMount(); if (same && !hm.empty()) { mount->h = hm; mount->base = bm; mount->target = bm; } }
        auto old = icons; icons.clear(); for (auto& i : old) if (same) place(i.first, i.second.hx, i.second.hy, std::vector<float>(i.second.size, 0.f), i.second.plan);
        replan = true; planWait = 0;
    }
    void newMount() { mount = W.addMount(0, (float)floorY, w, floor->maxH, seed, (int)(floorY * 0.75f)); replan = true; }

    void apply(const int* v) {
        const std::vector<int> o(par, par + NPARAM); std::copy(v, v + NPARAM, par);
        W.intensity = par[SNOW] / 100.f; W.windMul = par[WIND] / 100.f; W.mouseSnow = par[POINTER]; W.dragSpeed = 7.f * par[HOLD];
        if (W.iconSnow && !par[ICON_SNOW]) for (auto& p : W.surfs) if (!p->ground()) W.shedAll(p.get());
        W.iconSnow = par[ICON_SNOW]; W.mountK = par[HEIGHT] / 100.f; W.liftOn = par[LIFT]; W.towOn = par[TOW];
        W.skiOn = par[SKI]; W.skiFloor = par[SKI_FLOOR]; W.skiMount = par[SKI_MOUNT]; W.skiAmount = par[SKI_AMOUNT]; W.skiFall = par[SKI_FALL];
        W.catOn = par[CAT]; W.catFloor = par[CAT_FLOOR]; W.catMount = par[CAT_MOUNT]; W.catAuto = par[CAT_MODE] == 0; W.catEvery = par[CAT_MODE] == 1 ? (float)par[CAT_EVERY] : 0.f;
        W.catHi = (float)par[CAT_HI]; W.catLo = (float)std::min(par[CAT_LO], par[CAT_HI] - 3);
        if (!floor) return;
        if (o[MOUNT] != par[MOUNT]) {
            if (!par[MOUNT]) { if (mount) mount->gone = true; }
            else { for (size_t i = 0; i < W.surfs.size();) { if (W.surfs[i]->mount) W.surfs.erase(W.surfs.begin() + i); else i++; } newMount(); }
            mount = nullptr; for (auto& p : W.surfs) if (p->mount && !p->gone) mount = p.get();
        }
        if (o[HEIGHT] != par[HEIGHT]) replan = true;
        if (mount && (o[LIFT] != par[LIFT] || o[TOW] != par[TOW])) W.planLifts(*mount);
        if (o[SKI] != par[SKI] || o[SKI_FLOOR] != par[SKI_FLOOR] || o[SKI_MOUNT] != par[SKI_MOUNT] || o[SKI_AMOUNT] != par[SKI_AMOUNT]) W.skiWait = std::min(W.skiWait, 1.5f);
    }

    // ---- icone: begin, place per ognuna, end. plan: le montagne ne tengono conto
    void beginIcons() { for (auto& i : icons) i.second.seen = false; }
    void place(const std::string& key, float x, float y, std::vector<float> base, bool plan = true) {
        auto it = icons.find(key); const int size = (int)base.size();
        if (it != icons.end() && it->second.s->w() != size) { W.shedAll(it->second.s); W.remove(it->second.s); icons.erase(it); it = icons.end(); }
        if (it == icons.end()) { Surf* s = W.add(false, x, y, std::move(base)); s->maxH = size * 0.5f; icons[key] = { s, x, y, size, true, plan }; replan = true; return; }
        HIcon& i = it->second; i.seen = true; i.plan = plan; if (i.s->base != base) { i.s->base = std::move(base); for (int c = 0; c < size; c++) if (i.s->base[c] >= NOBASE) i.s->h[c] = 0; }
        if (std::fabs(i.hx - x) < .5f && std::fabs(i.hy - y) < .5f) return;
        if (i.st == DROP) {                                 // rilasciata: se si e' agganciata vicino, la neve la segue
            if (std::hypot(x - i.s->x, y - i.s->y) < size * 2.2f) i.st = SETTLE; else { W.shedAll(i.s); i.st = REST; i.s->x = x; i.s->y = y; }
        } else if (i.st == SETTLE || i.st == DRAG) {}
        else if (i.s->x == i.hx && i.s->y == i.hy) { if (std::hypot(i.hx - x, i.hy - y) > size * 2.5f) W.shedAll(i.s); i.s->x = x; i.s->y = y; }   // spostata di colpo lontano: la neve cade
        i.hx = x; i.hy = y; replan = true;
    }
    void endIcons() { for (auto it = icons.begin(); it != icons.end();) { if (it->second.seen || it->second.st == DRAG || it->second.st == DROP) { ++it; continue; }   // in mano: il desktop puo' nasconderla
            W.shedAll(it->second.s); W.remove(it->second.s); it = icons.erase(it); replan = true; } }
    // ---- trascinamento di un'icona (desktop): la neve segue la copia che si sposta
    void beginDrag(const std::string& key) { auto it = icons.find(key); if (it != icons.end()) it->second.st = DRAG; }
    bool dragging() const { for (auto& p : icons) if (p.second.st == DRAG) return true; return false; }
    void dragTo(float dx, float dy, float vx, float vy) { for (auto& p : icons) if (p.second.st == DRAG) { HIcon& i = p.second; i.s->held = true; i.s->x = i.hx + dx; i.s->y = i.hy + dy; i.s->vx = vx; i.s->vy = vy; } }
    void endDrag() { for (auto& p : icons) if (p.second.st == DRAG) { HIcon& i = p.second; i.st = DROP; i.t = 0; i.s->held = false; i.s->vx = i.s->vy = 0; } }
    void stepDrag(float dt) {
        for (auto& p : icons) {
            HIcon& i = p.second; const float d = std::hypot(i.hx - i.s->x, i.hy - i.s->y);
            if (i.st == DROP && (i.t += dt) > 0.8f) { if (d < i.size * .7f) i.st = SETTLE; else { W.shedAll(i.s); i.st = REST; i.s->x = i.hx; i.s->y = i.hy; } }   // non si e' mossa: la neve cade
            else if (i.st == SETTLE) { const float k = 1 - std::exp(-dt * 18); i.s->x += (i.hx - i.s->x) * k; i.s->y += (i.hy - i.s->y) * k; if (d < .6f) { i.st = REST; i.s->x = i.hx; i.s->y = i.hy; } }
        }
    }

    // Scorrimento delle pagine (telefono): tutte le icone si spostano insieme, la neve cade se il gesto e' brusco.
    void shiftIcons(float dx, float dt) {
        for (auto& p : icons) { HIcon& i = p.second; float nx = i.hx + dx; i.s->vx = dt > 0 ? i.s->vx + ((nx - i.s->x) / dt - i.s->vx) * std::min(1.f, dt / 0.05f) : 0; if (std::fabs(i.s->vx) < 1) i.s->vx = 0; i.s->x = nx; i.s->held = i.s->vx != 0; }
    }

    // Un tocco: colpisce gli sciatori vicini e smuove la neve.
    void tap(float x, float y) { const float S = W.S, r = 7 * S; if (W.skiFall) W.hitSkiers(x - r, y, x + r, y, (W.rng.f() < .5f ? -1 : 1) * 700 * S, 700 * S); if (W.mouseSnow) W.brush(x - r, y, x + r, y, .06f); }

    void step(float dt) {
        if (!floor) return;
        stepSky(); stepDrag(dt); planWait -= dt;
        if (mount && (replan || dragging()) && planWait <= 0) {
            replan = false; planWait = 0.15f; std::vector<IRect> b;
            for (auto& p : icons) if (p.second.plan) { const HIcon& i = p.second; const float m = i.size * 0.29f; const float x = i.st == REST ? i.hx : i.s->x, y = i.st == REST ? i.hy : i.s->y; b.push_back({ (int)(x - m), (int)y, (int)(x + i.size + m), (int)(y + i.size * 1.8f) }); }
            W.planMount(*mount, b, 0);
        }
        W.step(dt);
    }
    // Recupera il tempo passato a schermo coperto, senza disegnare.
    void advance(float sec) { for (float t = 0; t < sec; t += 1 / 20.f) step(1 / 20.f); }
    void settle() { if (!mount) return; planWait = 0; step(1 / 60.f); mount->base = mount->target; mount->rev++; }     // montagne gia' formate
    void clearSnow() { for (auto& s : W.surfs) std::fill(s->h.begin(), s->h.end(), 0.f); }
    void render() { C.render(W); }
};

// Contorno superiore di un'icona quadrata: 0 angoli arrotondati, 1 cerchio, 2 quadrata.
inline std::vector<float> iconShape(int size, int shape) {
    std::vector<float> b(size, 0.f); const float r = shape == 1 ? size / 2.f : shape == 0 ? size * 0.28f : size * 0.08f;
    for (int i = 0; i < size; i++) { float d = std::max(0.f, std::max(r - (i + .5f), (i + .5f) - (size - r))); b[i] = r - std::sqrt(std::max(0.f, r * r - d * d)); }
    return b;
}
