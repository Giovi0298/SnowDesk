// sim.h - simulazione e disegno della neve, indipendente da Windows.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <vector>
#include "gatto.h"
#include "cielo.h"

static const float NOBASE = 1e9f; // colonna senza appoggio (icona trasparente in quel punto)

struct Rng {
    uint32_t s = 2463534242u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() >> 8) * (1.0f / 16777216.0f); }
    float f(float a, float b) { return a + (b - a) * f(); }
};

inline float hash1(int i, uint32_t seed) {
    uint32_t h = (uint32_t)i * 374761393u + seed * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return (h & 0xFFFFFF) / 16777216.f;
}
inline float noise1(float x, uint32_t seed) {
    int i = (int)std::floor(x); float t = x - i; t = t * t * (3 - 2 * t);
    return hash1(i, seed) * (1 - t) + hash1(i + 1, seed) * t;
}

// Una superficie su cui si posa la neve: il fondo di un monitor o un'icona.
struct Surf {
    int id = 0;
    bool floor = false;
    bool mount = false;         // montagna: come un fondo, ma con la base sagomata (base = -altezza)
    bool gone = false;          // montagna disattivata: si abbassa e poi sparisce
    float catWait = 0; int catDir = 1, skiDir = 1, catSame = 0, skiSame = 0;
    bool settled = false;
    std::vector<float> target;  // sagoma verso cui la montagna si trasforma
    std::vector<uint8_t> tex; int texH = 0; uint32_t seed = 1; int rev = 0;
    bool ground() const { return floor || mount; }
    bool groom = false;         // il gatto sta abbassando questo fondo fino alla soglia bassa
    bool held = false;          // icona trascinata: il mouse non la spazza
    float x = 0, y = 0;         // angolo in alto a sinistra
    float vx = 0, vy = 0;
    float maxH = 100;
    std::vector<float> base;    // distanza del piano d'appoggio da y, per colonna
    std::vector<float> h;       // altezza della neve, per colonna
    float spillL = 0, spillR = 0, shedAcc = 0;
    int w() const { return (int)base.size(); }
    float total() const { float t = 0; for (float v : h) t += v; return t; }
};

struct Flake {
    float x, y, vx, vy, r, mass, phase;
    uint8_t kind;               // 0 = fiocco, 1 = neve smossa
    int ignId; float ignT;
    uint8_t lane = 0;           // 0 = davanti (fondo), 1 = dietro (montagna)
};

struct IRect { int l, t, r, b; };

// Gatto delle nevi in transito su un fondo.
struct Cat {
    int floorId; int dir; float x, y, speed, lev, load = 0, acc = 0, run = 0, ang = 0; int cut = 0;  // ang: muso in su (rad); x: lato sinistro
};

// Sciatore di fondo (passo alternato).
struct Skier {
    int floorId, dir; float x, v0, v, ph, amp = 1, wait; uint32_t jacket, pants, hat, ski; bool pack;
    enum { SKI, AIR, DOWN, RISE, QUEUE, RIDE }; int st = SKI;   // in piedi, in volo, a terra, si rialza, in coda, in seggiovia
    int lift = 0, chair = 0, seat = 0, laps = 0; bool tow = false;   // tow: trainato dallo skilift, sci sulla neve
    float t = 0, T = 0, z = 0, vz = 0, vx = 0, rot = 0, r0 = 0, r1 = 0;   // rot > 0: cade all'indietro
};

// Seggiovia: xb stazione a valle, xt stazione a monte (coordinate schermo).
struct Lift {
    int id, surfId, d; float xb, xt, p = 0, g = 0; int chairs = 8, towers = 3; bool retire = false, tow = false;   // d: verso di salita; g: 0..1 montaggio; tow: skilift
    std::vector<float> gnd, top;   // per ogni sostegno: superficie della neve e altezza della fune
};

struct World {
    Sky sky;                    // luce su montagne, alberi e fari
    std::vector<Lift> lifts;
    bool liftOn = true, towOn = true;
    // parametri regolabili
    float windMul = 1, mountK = 1, catEvery = 0;        // catEvery > 0: gatto a intervalli (secondi)
    bool iconSnow = true, mouseSnow = true, skiFall = true, skiFloor = true, skiMount = true, catOn = true, catFloor = true, catMount = true;
    int skiAmount = 1;                                  // 0 pochi, 1 normali, 2 tanti
    bool catAllowed(const Surf& s) const { return catOn && (s.mount ? catMount : catFloor); }
    bool skiAllowed(const Surf& s) const { return skiOn && (s.mount ? skiMount : skiFloor); }
    std::vector<Cat> cats;
    std::vector<Skier> skiers;
    bool skiOn = true;
    float skiWait = 4;
    bool catAuto = true, hasMount = false;
    float catHi = 25, catLo = 10;   // soglie (px a 96 dpi): parte sopra catHi, smette sotto catLo
    Rng rng;
    float S = 1;                // scala DPI
    float wind = 0, time = 0;
    float intensity = 1;
    float dragSpeed = 700;      // px/s (a 96 dpi) oltre cui la neve cade dalle icone
    float brushR = 15;
    std::vector<IRect> mons;
    std::vector<float> spawnAcc;
    std::vector<std::unique_ptr<Surf>> surfs;
    std::vector<Flake> fl;
    int nextId = 1;
    size_t maxFlakes = 9000;

    Surf* add(bool floor, float x, float y, std::vector<float> base) {
        auto s = std::make_unique<Surf>();
        s->id = nextId++; s->floor = floor; s->x = x; s->y = y;
        s->h.assign(base.size(), 0.f); s->base = std::move(base);
        Surf* p = s.get(); surfs.push_back(std::move(s)); return p;
    }
    void remove(Surf* s) {
        for (size_t i = 0; i < surfs.size(); i++)
            if (surfs[i].get() == s) { surfs.erase(surfs.begin() + i); return; }
    }

    void chunk(float x, float y, float vx, float vy, float mass, int ign = 0, float ignT = 0) {
        if (fl.size() >= maxFlakes) return;
        Flake f; f.x = x; f.y = y; f.vx = vx; f.vy = vy; f.mass = mass;
        f.r = std::min(3.4f * S, std::max(0.8f, std::sqrt(mass / 3.14159f)));
        f.phase = rng.f(0, 6.28f); f.kind = 1; f.ignId = ign; f.ignT = ignT;
        const Surf* o = nullptr; if (ign) for (auto& p : surfs) if (p->id == ign) { o = p.get(); break; }
        f.lane = o && o->ground() ? o->mount : hasMount && rng.f() < 0.45f;
        fl.push_back(f);
    }
    float chunkMass() { return rng.f(2.5f, 8.f) * S * S; }

    // Tutta la neve della superficie cade (icona spostata di scatto, rimossa, ...)
    void shedAll(Surf* s) {
        float acc = 0;
        for (int c = 0; c < s->w(); c++) {
            if (s->base[c] >= NOBASE) { s->h[c] = 0; continue; }
            acc += s->h[c];
            while (acc > 0.5f) {
                float m = std::min(acc, chunkMass()); acc -= m;
                chunk(s->x + c + rng.f(), s->y + s->base[c] - rng.f() * s->h[c],
                      rng.f(-35, 35) * S, rng.f(-40, 30) * S, m, s->id, 0.6f);
            }
            s->h[c] = 0;
        }
    }

    // Neve che si stacca per la velocita' dell'icona.
    void shed(Surf* s, float dt) {
        float sp = std::sqrt(s->vx * s->vx + s->vy * s->vy) / S;
        float rate = 0;
        if (sp > dragSpeed) rate = 1.5f + 14.f * std::min(1.f, (sp - dragSpeed) / 1300.f);
        else if (sp > dragSpeed * 0.65f) rate = 0.12f; // solo qualche briciola
        if (rate <= 0) return;
        float k = 1 - std::exp(-rate * dt);
        for (int c = 0; c < s->w(); c++) {
            if (s->base[c] >= NOBASE || s->h[c] <= 0) continue;
            float m = s->h[c] * k + (rate > 1 ? std::min(s->h[c] * (1 - k), 1.5f * dt) : 0);
            s->h[c] -= m; s->shedAcc += m;
            float cm = chunkMass();
            if (s->shedAcc >= cm) {
                s->shedAcc -= cm;
                chunk(s->x + c, s->y + s->base[c] - rng.f() * (s->h[c] + 3),
                      s->vx * rng.f(0.1f, 0.45f) + rng.f(-40, 40) * S,
                      s->vy * rng.f(0.1f, 0.35f) + rng.f(-60, 20) * S, cm, s->id, 0.5f);
            }
        }
    }

    void relax(Surf& s, float dt) {
        const int n = s.w();
        // assestamento lento: arrotonda le creste
        const float D = std::min(0.2f, (s.ground() ? 9.f : 2.6f) * S * S * dt);
        for (int c = 0; c < n - 1; c++) {
            if (s.base[c] >= NOBASE || s.base[c + 1] >= NOBASE) continue;
            float d = s.h[c] - s.h[c + 1] + (s.base[c + 1] - s.base[c]) * (s.mount ? 0.02f : 0.2f);
            if (std::fabs(d) > 3 * S) continue;
            float m = d * D; m = m > 0 ? std::min(m, s.h[c]) : -std::min(-m, s.h[c + 1]);
            s.h[c] -= m; s.h[c + 1] += m;
        }
        const float slope = s.ground() ? 0.55f : 0.85f;
        const float lip = 2.5f * S;
        auto spill = [&](float& acc, int c, int dir) {
            float cm = 4.f * S * S;
            if (acc < cm) return;
            acc -= cm;
            chunk(s.x + c + 0.5f + dir * 1.5f, s.y + s.base[c] - s.h[c] * 0.5f,
                  dir * rng.f(8, 30) * S + s.vx, rng.f(0, 25) * S + s.vy, cm, s.id, 0.4f);
        };
        for (int pass = 0; pass < 8; pass++) {
            bool fwd = pass & 1;
            for (int k = 0; k < n - 1; k++) {
                int a = fwd ? k : n - 2 - k, b = a + 1;
                bool pa = s.base[a] < NOBASE, pb = s.base[b] < NOBASE;
                if (!pa || !pb) continue;
                float db = s.base[b] - s.base[a];
                if (s.mount) db *= 0.12f; else if (!s.floor && std::fabs(db) < 4 * S) db *= 0.35f; // la neve aderisce ai bordi curvi
                float d = db + s.h[a] - s.h[b];
                if (d > slope) {
                    float m = std::min(s.h[a], (d - slope) * 0.4f); s.h[a] -= m; s.h[b] += m;
                } else if (d < -slope) {
                    float m = std::min(s.h[b], (-d - slope) * 0.4f); s.h[b] -= m; s.h[a] += m;
                }
            }
            if (s.ground() || pass < 5) continue;
            for (int c = 0; c < n; c++) {   // bordi liberi: l'eccesso trabocca
                if (s.base[c] >= NOBASE || s.h[c] <= lip) continue;
                if (c == 0 || s.base[c - 1] >= NOBASE) { float m = (s.h[c] - lip) * 0.25f; s.h[c] -= m; s.spillL += m; spill(s.spillL, c, -1); }
                if (c == n - 1 || s.base[c + 1] >= NOBASE) { float m = (s.h[c] - lip) * 0.25f; s.h[c] -= m; s.spillR += m; spill(s.spillR, c, 1); }
            }
        }
    }

    void deposit(Surf& s, float relx, const Flake& f) {
        int c0 = (int)relx; int R = std::max(2, (int)(f.r * 1.6f + 1));
        float wsum = 0;
        for (int c = c0 - R; c <= c0 + R; c++)
            if (c >= 0 && c < s.w() && s.base[c] < NOBASE) wsum += R + 1 - std::abs(c - c0);
        if (wsum <= 0) return;
        for (int c = c0 - R; c <= c0 + R; c++)
            if (c >= 0 && c < s.w() && s.base[c] < NOBASE) {
                float m = f.mass * (R + 1 - std::abs(c - c0)) / wsum;
                // la neve fresca si compatta: il cumulo cresce sempre piu' piano
                if (f.kind == 0) m *= std::max(0.f, 1 - s.h[c] / s.maxH);
                s.h[c] += m;
            }
    }

    // Il mouse passa da (x0,y0) a (x1,y1): sposta la neve lentamente, la lancia se veloce.
    void brush(float x0, float y0, float x1, float y1, float dt) {
        float dx = x1 - x0, dy = y1 - y0, len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.5f || dt <= 0) return;
        const float R = brushR * S;
        float vx = dx / dt, vy = dy / dt, sp = len / dt;
        float cap = 2200 * S; if (sp > cap) { vx *= cap / sp; vy *= cap / sp; sp = cap; }
        if (mouseSnow) for (auto& f : fl) { // anche i fiocchi in aria sentono lo spostamento
            float ax = f.x - x1, ay = f.y - y1, d2 = ax * ax + ay * ay, rr = 9 * R * R;
            if (d2 < rr) { float k = (1 - d2 / rr) * std::min(1.f, dt * 6); f.vx += vx * k * .5f; f.vy += vy * k * .5f; }
        }
        if (skiFall) hitSkiers(x0, y0, x1, y1, vx, sp);
        if (!mouseSnow) return;
        int steps = std::max(1, (int)std::ceil(len / (R * 0.35f)));
        steps = std::min(steps, 400);
        float flyF = std::min(0.8f, std::max(0.04f, sp / (1500 * S)));
        std::vector<Surf*> hit;
        float lx = std::min(x0, x1) - R, rx = std::max(x0, x1) + R;
        float ty = std::min(y0, y1) - R, by = std::max(y0, y1) + R;
        for (auto& p : surfs) {
            if (p->held || p->x > rx || p->x + p->w() < lx) continue;
            float bot = p->y, top = p->y - 4 * p->maxH;
            if (!p->floor) bot += p->w() * 1.2f;
            if (p->mount) { top = -1e9f; bot = p->y; }
            if (by < top || ty > bot + 1) continue;
            hit.push_back(p.get());
        }
        for (Surf* s : hit) for (int i = 1; i <= steps; i++) {
            float cx = x0 + dx * i / steps, cy = y0 + dy * i / steps, acc = 0;
            int a = std::max(0, (int)(cx - R - s->x)), b = std::min(s->w() - 1, (int)(cx + R - s->x));
            for (int c = a; c <= b; c++) {
                if (s->base[c] >= NOBASE || s->h[c] < 0.05f) continue;
                float off = s->x + c + 0.5f - cx, q = R * R - off * off;
                if (q <= 0) continue;
                float half = std::sqrt(q), bot = s->y + s->base[c], top = bot - s->h[c];
                float ov = std::min(bot, cy + half) - std::max(top, cy - half);
                if (ov <= 0) continue;
                float m = std::min(s->h[c], ov * 0.55f);
                s->h[c] -= m;
                float fly = m * flyF; acc += fly; m -= fly;
                int dir = std::fabs(dx) > std::fabs(dy) * 0.5f ? (dx > 0 ? 1 : -1) : (off > 0 ? 1 : -1);
                int t = (int)(cx - s->x + dir * R * rng.f(0.9f, 2.6f));
                if (t >= 0 && t < s->w() && s->base[t] < NOBASE) s->h[t] += m;
                else if (s->ground()) s->h[std::min(s->w() - 1, std::max(0, t))] += m;
                else acc += m;
                float cm = chunkMass();
                if (acc >= cm) {
                    acc -= cm;
                    chunk(s->x + c, top + rng.f() * 3, vx * rng.f(0.15f, 0.5f) + rng.f(-25, 25) * S,
                          std::min(0.f, vy * 0.3f) - rng.f(20, 60 + 190 * flyF) * S, cm, s->id, 0.08f);
                }
            }
            if (acc > 0) chunk(cx, s->mount ? cy : std::min(cy, s->y), vx * 0.3f, -rng.f(20, 90) * S, acc, s->id, 0.08f);
        }
    }

    void spawn(float dt) {
        spawnAcc.resize(mons.size(), 0.f);
        for (size_t i = 0; i < mons.size(); i++) {
            const IRect& m = mons[i]; float w = float(m.r - m.l);
            spawnAcc[i] += dt * intensity * 0.027f * w / S * (hasMount ? 1.7f : 1.f);
            while (spawnAcc[i] >= 1) {
                spawnAcc[i] -= 1;
                if (fl.size() >= maxFlakes * 2 / 3) continue;
                Flake f; float q = rng.f();
                f.r = (0.8f + 2.0f * q * q) * S;
                f.x = m.l + rng.f(-0.1f, 1.1f) * w; f.y = m.t - 4 * S - rng.f() * 10;
                f.vx = wind * S; f.vy = 40 * S; f.mass = (1.6f + 3.2f * q) * S * S;
                f.phase = rng.f(0, 6.28f); f.kind = 0; f.ignId = 0; f.ignT = 0; f.lane = hasMount && rng.f() < 0.41f;
                if (f.x < m.l) f.x += w;
                if (f.x >= m.r) f.x -= w;
                fl.push_back(f);
            }
        }
    }

    // Verso di partenza a caso, ma mai piu' di due volte di fila lo stesso.
    int nextDir(int last, int& same) {
        int d = same >= 2 ? -last : rng.f() < 0.5f ? 1 : -1;
        same = d == last ? same + 1 : 1; return d;
    }
    // Un gatto per ogni fondo e uno per ogni montagna. false se stanno gia' passando tutti.
    bool startOn(Surf& p) {
        for (auto& c : cats) if (c.floorId == p.id) return false;
        if (p.gone || !catAllowed(p)) return false;
        Cat c; float W = (float)p.w(), L = CatSprite::UW * S; const int d = p.catDir = nextDir(p.catDir, p.catSame);
        c.floorId = p.id; c.dir = d; c.x = d > 0 ? p.x - L : p.x + W;
        c.speed = std::max(130 * S, W / 16);
        int n = std::min(p.w(), (int)(60 * S)), a = d > 0 ? 0 : p.w() - n; float t = 0;
        for (int i = 0; i < n; i++) t += p.h[a + i];
        c.lev = n ? t / n : 0; c.y = c.lev - (n ? p.base[d > 0 ? 0 : p.w() - 1] : 0); c.cut = d > 0 ? -1 : p.w(); cats.push_back(c);
        p.catWait = 2; return true;
    }
    bool startCat() { bool any = false; for (auto& p : surfs) if (p->ground()) any |= startOn(*p); return any; }
    float pivot(const Cat& c) const { return c.dir > 0 ? c.x + 64.5f * S : c.x + (CatSprite::UW - 64.5f) * S; }   // centro dei cingoli
    void stepCats(float dt) {
        for (auto& p : surfs) if (p->ground() && p->w()) {
            bool busy = false; for (auto& c : cats) busy |= c.floorId == p->id;
            if (busy) continue;
            float m = p->total() / p->w() / S;
            if (!catAuto || catEvery > 0 || !catAllowed(*p) || m <= catLo) p->groom = false; else if (m >= catHi) p->groom = true;
            if (catEvery > 0) {                                     // a intervalli regolari
                p->catWait = std::min(p->catWait, catEvery) - dt;
                if (p->catWait <= 0 && startOn(*p)) p->catWait = catEvery;
                continue;
            }
            p->catWait -= dt;
            if (p->groom && p->catWait <= 0) startOn(*p);
        }
        const float L = CatSprite::UW * S;
        for (size_t i = 0; i < cats.size();) {
            Cat& c = cats[i]; Surf* s = nullptr;
            for (auto& p : surfs) if (p->id == c.floorId) s = p.get();
            if (!s || !catAllowed(*s)) { cats.erase(cats.begin() + i); continue; }
            const int n = s->w();
            c.x += c.dir * c.speed * dt * std::cos(c.ang) * (1 - 0.25f * std::max(0.f, std::sin(c.ang))); c.run += c.speed * dt;
            int b = (int)std::floor(pivot(c) + c.dir * 69.5f * S * std::cos(c.ang) - s->x);     // posizione della lama
            for (int k = c.cut + c.dir; c.dir > 0 ? k <= b : k >= b; k += c.dir) {
                c.cut = k; if (k < 0 || k >= n) continue;
                float& h = s->h[k];
                c.lev += (h - c.lev) / (28 * S);
                // spiana dossi e buche e porta via uno strato sottile
                // lo strato cresce con l'intensita': toglie sempre piu' di quanta ne cada durante il passaggio
                float layer = std::min(c.lev * 0.85f, (4 + 3 * intensity) * S + std::max(0.f, c.lev - catHi * S) * 0.35f), target = c.lev - layer;
                if (h > target) {
                    float m = h - target, thin = std::min(m, layer); h = target;
                    c.load = std::min(c.load + (m - thin), 1500 * S * S); c.acc += thin * 0.12f;   // il resto dello strato sparisce
                } else { float f = std::min(c.load, target - h); h += f; c.load -= f; }
                float cm = chunkMass() * 0.7f;
                if (c.acc >= cm) {
                    c.acc -= cm; float y = s->y + s->base[k] - target;
                    chunk(s->x + k + c.dir * rng.f(2, 12) * S, y - rng.f(1, 9) * S, c.dir * (c.speed * rng.f(.7f, 1.25f) + rng.f(0, 50) * S), -rng.f(30, 150) * S, cm, s->id, 0.1f);
                }
            }
            // appoggia i cingoli sulla neve: retta dei minimi quadrati -> altezza e inclinazione
            float sw = 0, sh = 0, sf = 0, sff = 0, sfh = 0; const float mid = pivot(c) - s->x;
            for (float u = -41 * S; u <= 41 * S; u += 2) {
                int k = (int)std::floor(mid + c.dir * u); k = std::max(0, std::min(n - 1, k));
                float h = s->h[k] - s->base[k]; sw++; sh += h; sf += u; sff += u * u; sfh += u * h;
            }
            float den = sw * sff - sf * sf, sl = den > 1 ? (sw * sfh - sf * sh) / den : 0, e = std::min(1.f, dt * 9);
            c.y += (sh / sw - c.y) * e; c.ang += (std::max(-.85f, std::min(.85f, std::atan(sl))) - c.ang) * e;
            if (c.dir > 0 ? c.x > s->x + n + 80 * S : c.x + L < s->x - 80 * S) cats.erase(cats.begin() + i); else i++;
        }
    }

    static float ground(const Surf& s, float wx, float rad) {     // altezza media della neve attorno a wx
        int a = std::max(0, (int)(wx - s.x - rad)), b = std::min(s.w() - 1, (int)(wx - s.x + rad)); float t = 0; int n = 0;
        for (int i = a; i <= b; i++) { t += s.h[i] - s.base[i]; n++; }
        int e = wx < s.x ? 0 : s.w() - 1; return n ? t / n : (s.w() ? s.h[e] - s.base[e] : 0);
    }
    void addSkiers(Surf& s) {
        static const uint32_t J[] = { 0xE8483F, 0xF2B632, 0x35B5E5, 0x59C36A, 0xF07CB0, 0xF08030, 0xB58CF0 }, K[] = { 0x4A6FB5, 0x6B7488, 0x8A4A6A, 0x3E8C8A }, A[] = { 0xE03A3A, 0x2467D0, 0xF0A020, 0x20A070 };
        s.skiDir = nextDir(s.skiDir, s.skiSame);
        int n = rng.f() < 0.35f ? 2 + (rng.f() < 0.3f) : 1, dir = s.skiDir; float v = rng.f(38, 66) * S, back = 0;
        for (int i = 0; i < n; i++) {
            Skier k; k.floorId = s.id; k.dir = dir; k.v0 = k.v = v; k.ph = rng.f(0, 6.28f); k.wait = 0;
            k.x = (dir > 0 ? s.x - 25 * S : s.x + s.w() + 25 * S) - dir * back; back += rng.f(42, 65) * S;
            k.jacket = J[rng.next() % 7]; k.pants = K[rng.next() % 4]; k.hat = J[rng.next() % 7]; k.ski = A[rng.next() % 4]; k.pack = rng.f() < 0.35f;
            skiers.push_back(k);
        }
    }
    // Il mouse in movimento ha colpito uno sciatore? Allora vola via.
    void hitSkiers(float x0, float y0, float x1, float y1, float vx, float sp) {
        if (sp < 120 * S) return;
        float dx = x1 - x0, dy = y1 - y0, l2 = std::max(1e-3f, dx * dx + dy * dy);
        for (auto& k : skiers) {
            if ((k.st == Skier::AIR || k.st == Skier::DOWN) && k.t < 0.3f) continue;
            Surf* s = nullptr; for (auto& p : surfs) if (p->id == k.floorId) s = p.get();
            if (!s) continue;
            float gy = s->y - ground(*s, k.x, 9 * S) - k.z, top = k.st == Skier::DOWN ? 8.f : 36.f; bool hit = false;
            for (int i = 0; i <= 5 && !hit; i++) {
                float px = k.x, py = gy - top * S * i / 5, u = std::max(0.f, std::min(1.f, ((px - x0) * dx + (py - y0) * dy) / l2));
                hit = std::hypot(x0 + dx * u - px, y0 + dy * u - py) < 9 * S;
            }
            if (!hit) continue;
            float f = std::min(1.f, sp / (1600 * S)), push = std::fabs(vx) > 40 * S ? (vx > 0 ? 1.f : -1.f) : (rng.f() < .5f ? 1.f : -1.f);
            float side = push * k.dir > 0 ? -1.f : 1.f;                                    // spinto in avanti -> cade a faccia in giu'
            k.lift = 0; k.st = Skier::AIR; k.t = 0; k.vz = (95 + 130 * f) * S; k.vx = push * (25 + 150 * f) * S; k.T = (k.vz + std::sqrt(k.vz * k.vz + 2 * 520 * S * std::max(0.f, k.z))) / (520 * S);
            k.rot = std::remainder(k.rot, 6.28318f); k.r0 = k.rot; k.r1 = side * (1.5f + (f > .55f ? 6.28318f : 0));   // colpo forte: capriola
            puff(*s, k.x, 5, push);
        }
    }
    void puff(Surf& s, float x, int n, float push) {      // sbuffo: la neve viene presa dal fondo
        for (int i = 0; i < n; i++) {
            float wx = x + rng.f(-11, 11) * S; int c = (int)(wx - s.x); if (c < 0 || c >= s.w()) continue;
            float m = std::min(s.h[c], rng.f(1.2f, 3.2f) * S * S); if (m < .3f) continue;
            s.h[c] -= m; chunk(wx, s.y + s.base[c] - s.h[c] - 2 * S, push * rng.f(0, 60) * S + rng.f(-55, 55) * S, -rng.f(40, 150) * S, m, s.id, .1f);
        }
    }
    void fallStep(Skier& k, Surf& s, float dt) {
        auto ease = [](float u) { u = std::max(0.f, std::min(1.f, u)); return u * u * (3 - 2 * u); };
        k.t += dt; k.v = 0; k.x += k.vx * dt;
        float lo = s.x + 12 * S, hi = s.x + s.w() - 12 * S;                                // non finisce fuori schermo
        if (k.x < lo && k.vx < 0) { k.x = std::max(k.x, lo - 40 * S); k.vx = 0; }
        if (k.x > hi && k.vx > 0) { k.x = std::min(k.x, hi + 40 * S); k.vx = 0; }
        if (k.st == Skier::AIR) {
            k.vz -= 520 * S * dt; k.z += k.vz * dt; k.ph += 15 * dt; k.amp += (1 - k.amp) * std::min(1.f, dt * 8);
            k.rot = k.r0 + (k.r1 - k.r0) * ease(k.t / k.T * 1.05f);
            if (k.z <= 0 && k.vz < 0) { k.z = 0; k.st = Skier::DOWN; k.t = 0; k.rot = std::remainder(k.r1, 6.28318f); k.T = rng.f(1.1f, 2.3f); puff(s, k.x, 11, k.vx > 0 ? .6f : -.6f); }
        } else if (k.st == Skier::DOWN) {
            k.vx += (ground(s, k.x - 10 * S, 5 * S) - ground(s, k.x + 10 * S, 5 * S)) / (20 * S) * 300 * S * dt;   // scivola a valle
            k.vx *= std::exp(-5 * dt); k.ph += 5 * dt; k.amp += (.45f - k.amp) * std::min(1.f, dt * 6);
            if (k.t > k.T) { k.st = Skier::RISE; k.t = 0; k.r0 = k.rot; k.vx = 0; }
        } else {
            k.amp += (.1f - k.amp) * std::min(1.f, dt * 6); k.rot = k.r0 * (1 - ease(k.t / 1.0f));
            if (k.t > 1.25f) { k.st = Skier::SKI; k.rot = 0; k.t = 0; }
        }
        k.ph = std::fmod(k.ph, 6.28318f);
    }
    void stepSkiers(float dt) {
        if ((skiWait -= dt) <= 0) {
            skiWait = rng.f(6, 18) * (skiAmount == 0 ? 1.8f : skiAmount == 2 ? 0.45f : 1.f);
            for (auto& p : surfs) if (p->ground() && !p->gone && skiAllowed(*p) && (!hasMount || rng.f() < 0.75f)) {
                int n = 0; for (auto& k : skiers) n += k.floorId == p->id;
                int cap = std::min(5, 1 + (int)(p->w() / (640 * S))); cap = skiAmount == 0 ? std::max(1, cap / 2) : cap * std::max(1, skiAmount);
                for (auto& l : lifts) if (l.surfId == p->id) cap += l.tow ? 2 : 3;
                if (n < cap && p->total() / std::max(1, p->w()) > 2.5f * S) addSkiers(*p);
            }
        }
        for (size_t i = 0; i < skiers.size();) {
            Skier& k = skiers[i]; Surf* s = nullptr;
            for (auto& p : surfs) if (p->id == k.floorId) s = p.get();
            if (!s || !skiAllowed(*s)) { skiers.erase(skiers.begin() + i); continue; }
            if (k.st == Skier::QUEUE || k.st == Skier::RIDE) { rideStep(k, *s, dt); i++; continue; }
            if (k.st != Skier::SKI) { fallStep(k, *s, dt); i++; continue; }
            float up = (ground(*s, k.x + k.dir * 14 * S, 6 * S) - ground(*s, k.x - k.dir * 10 * S, 6 * S)) / (24 * S);   // pendenza davanti
            float want = k.v0 * std::max(0.45f, std::min(1.9f, 1 - 1.7f * up)), e = std::min(1.f, dt * 2.2f);
            k.v += (want - k.v) * e;
            k.amp += ((up < -0.16f ? 0.12f : 1.f) - k.amp) * e * 1.5f;                       // in discesa scivola raccolto
            float ox = k.x, o = std::sin(k.ph); k.x += k.dir * k.v * dt; k.ph += k.v * dt / (46 * S) * 6.2832f;
            if (k.ph > 6.2832f) k.ph -= 6.2832f;
            float c0 = std::sin(k.ph);
            if ((o < 0.9f) != (c0 < 0.9f) && k.amp > 0.6f) {                                 // puntata del bastoncino: sbuffo di neve
                int c = (int)(k.x - s->x - k.dir * 4 * S);
                if (c >= 0 && c < s->w() && s->h[c] > 1.5f * S) { float m = 1.1f * S * S; s->h[c] = std::max(0.f, s->h[c] - m);
                    chunk(s->x + c, s->y + s->base[c] - s->h[c] - S, -k.dir * rng.f(5, 35) * S, -rng.f(30, 70) * S, m, s->id, 0.1f); }
            }
            if (s->mount && tryBoard(k, ox)) { i++; continue; }
            bool out = k.dir > 0 ? k.x > s->x + s->w() + 30 * S : k.x < s->x - 30 * S;
            if (out) skiers.erase(skiers.begin() + i); else i++;
        }
    }

    // ---- seggiovie
    static float baseAt(const Surf& s, float x) { return s.w() ? -s.base[std::max(0, std::min(s.w() - 1, (int)(x - s.x)))] : 0; }
    // Altezza della fune sopra la barra, nel punto x.
    float cable(const Lift& l, const Surf& s, float x) const {
        const int m = l.towers + 1; if ((int)l.top.size() != m + 1) return ground(s, x, 6 * S);
        float t = std::max(0.f, std::min(1.f, (x - l.xb) / (l.xt - l.xb))) * m; int i = std::min(m - 1, (int)t); t -= i;
        auto top = [&](int k) { return l.gnd[k] + (l.top[k] - l.gnd[k]) * l.g; };
        return top(i) + (top(i + 1) - top(i)) * t - (l.tow ? 6 : 14) * S * t * (1 - t) * l.g;
    }
    // Stazioni e piloni poggiano SOPRA la neve e salgono con lei: niente resta sepolto.
    void settleLift(Lift& l, const Surf& s, float dt) {
        const int m = l.towers + 1; const bool init = (int)l.top.size() != m + 1; l.gnd.resize(m + 1); l.top.resize(m + 1);
        std::vector<float> want(m + 1); auto X = [&](float k) { return l.xb + (l.xt - l.xb) * k / m; };
        const float hEnd = (l.tow ? 27 : 33) * S, hMid = (l.tow ? 42 : 74) * S, clear = (l.tow ? 24 : 40) * S;
        for (int k = 0; k <= m; k++) { l.gnd[k] = ground(s, X((float)k), 8 * S); want[k] = l.gnd[k] + (k == 0 || k == m ? hEnd : hMid); }
        for (int k = 0; k < m; k++) {                                              // dossi fra due piloni: la fune passa sopra
            float need = 0; for (int q = 1; q < 6; q++) { float t = q / 6.f, c = want[k] + (want[k + 1] - want[k]) * t - (l.tow ? 6 : 14) * S * t * (1 - t);
                float edge = (k == 0 ? t : k == m - 1 ? 1 - t : 1.f); need = std::max(need, ground(s, X(k + t), 5 * S) + hEnd + (clear - hEnd) * std::min(1.f, edge * 1.5f) - c); }
            if (need > 0) { if (k > 0) want[k] += need; if (k + 1 < m) want[k + 1] += need; }
        }
        const float e = init ? 1 : std::min(1.f, dt * 4); for (int k = 0; k <= m; k++) l.top[k] += (want[k] - l.top[k]) * e;
    }
    // Quota su cui poggia la casetta (il punto piu' alto della neve sotto di lei).
    float hutGround(const Lift& l, const Surf& s, bool top) const {
        const float x = top ? l.xt : l.xb, o = (float)(top ? l.d : -l.d), a = l.tow ? 5.f : 6.f, b = l.tow ? 21.f : 36.f; float h = -1e9f;
        for (int i = 0; i <= 4; i++) h = std::max(h, ground(s, x + o * (a + (b - a) * i / 4) * S, 5 * S)); return h;
    }
    static float chairU(const Lift& l, int k) { float u = l.p + (float)k / l.chairs; return u - std::floor(u); }   // 0-0.5 sale, 0.5-1 scende
    Surf* surfOf(int id) { for (auto& p : surfs) if (p->id == id) return p.get(); return nullptr; }
    // Sceglie i pendii piu' lunghi di una montagna: al massimo due.
    void planLifts(Surf& s) {
        const int n = s.w(); std::vector<Lift> want;
        if ((liftOn || towOn) && !s.gone && n > 10) {
            auto H = [&](int c) { return -s.target[c]; }; const float hy = 25 * S;
            std::vector<int> ext{ 0 }; int lo = 0, hi = 0, dir = 0;               // minimi e massimi alternati
            for (int c = 1; c < n; c++) {
                if (H(c) < H(lo)) lo = c;
                if (H(c) > H(hi)) hi = c;
                if (dir >= 0 && H(c) < H(hi) - hy) { ext.push_back(hi); dir = -1; lo = c; }
                else if (dir <= 0 && H(c) > H(lo) + hy) { ext.push_back(lo); dir = 1; hi = c; }
            }
            ext.push_back(dir > 0 ? hi : dir < 0 ? lo : n - 1);
            struct Run { float len, rise, raw; Lift l; bool chair = false; }; std::vector<Run> run; const int edge = (int)(48 * S);
            for (size_t i = 0; i + 1 < ext.size(); i++) {
                int a = ext[i], b = ext[i + 1]; if (H(a) > H(b)) std::swap(a, b);
                const int d = b > a ? 1 : -1; if (a == b) continue;
                float ha = H(a), hb = H(b); const float trim = std::min(1.f, (hb - ha) / (70 * S));
                while (a != b && H(a) < ha + 12 * S * trim) a += d;                      // dove il pendio comincia davvero
                while (a != b && H(b) > hb - 6 * S * trim) b -= d;
                a = std::max(edge, std::min(n - 1 - edge, a)); b = std::max(edge, std::min(n - 1 - edge, b));
                float len = std::hypot(float(b - a), H(b) - H(a));
                if ((b - a) * d < 60 * S) continue;
                run.push_back({ len, H(b) - H(a), hb - ha, Lift{ 0, s.id, d, s.x + a, s.x + b } });
            }
            std::sort(run.begin(), run.end(), [](const Run& x, const Run& y) { return x.len > y.len; });
            std::vector<std::pair<float, float>> busy;                             // spazio gia' occupato dalle casette
            auto spot = [&](float x, int o, float w) { float a = x - o * 8 * S, b = x + o * w * S; return std::make_pair(std::min(a, b), std::max(a, b)); };
            auto freeAt = [&](std::pair<float, float> q) { for (auto& z : busy) if (q.first < z.second && q.second > z.first) return false; return true; };
            int nc = 0; float longest = 0;                                         // seggiovie: i pendii piu' lunghi
            for (auto& q : run) {
                if (std::fabs(q.l.xt - q.l.xb) < 190 * S || q.rise < 95 * S || nc >= 2 || q.len < longest * 0.65f) continue;
                longest = std::max(longest, q.len); q.chair = true; nc++; if (!liftOn) continue;
                q.l.towers = std::max(2, (int)std::lround(std::fabs(q.l.xt - q.l.xb) / (125 * S)) - 1); q.l.chairs = std::max(4, (int)(2 * q.len / (78 * S)));
                busy.push_back(spot(q.l.xb, -q.l.d, 41)); busy.push_back(spot(q.l.xt, q.l.d, 41)); want.push_back(q.l);
            }
            int nt = 0;                                                            // skilift: solo le salite corte
            if (towOn) for (auto& q : run) {
                if (q.chair || q.len > 420 * S || q.raw < 28 * S || nt >= 3) continue;
                Lift l = q.l; l.tow = true;
                for (int k = 0; k < 8 && !freeAt(spot(l.xb, -l.d, 25)); k++) l.xb += l.d * 8 * S;       // la casetta si sposta se il posto e' preso
                for (int k = 0; k < 8 && !freeAt(spot(l.xt, l.d, 25)); k++) l.xt -= l.d * 8 * S;
                float w = (l.xt - l.xb) * l.d; if (w < 60 * S || !freeAt(spot(l.xb, -l.d, 25)) || !freeAt(spot(l.xt, l.d, 25))) continue;
                l.towers = std::max(1, (int)std::lround(w / (95 * S)) - 1); l.chairs = std::max(3, (int)(2 * w / (62 * S))); nt++;
                busy.push_back(spot(l.xb, -l.d, 25)); busy.push_back(spot(l.xt, l.d, 25)); want.push_back(l);
            }
        }
        for (auto& l : lifts) if (l.surfId == s.id && !l.retire) {
            bool keep = false;
            for (size_t i = 0; i < want.size(); i++) if (want[i].tow == l.tow && want[i].d == l.d && std::fabs(want[i].xb - l.xb) < 40 * S && std::fabs(want[i].xt - l.xt) < 40 * S) { keep = true; want.erase(want.begin() + i); break; }
            l.retire = !keep;
        }
        for (auto& l : want) { l.id = nextId++; lifts.push_back(l); }
    }
    void stepLifts(float dt) {
        for (size_t i = 0; i < lifts.size();) {
            Lift& l = lifts[i]; Surf* s = surfOf(l.surfId);
            l.g += ((l.retire ? 0.f : 1.f) > l.g ? 1 : -1) * dt / 1.4f; l.g = std::min(1.f, l.g);
            if (!s || s->gone || (l.retire && l.g <= 0)) {
                for (auto& k : skiers) if (k.lift == l.id) dropRider(k);
                lifts.erase(lifts.begin() + i); continue;
            }
            settleLift(l, *s, dt);
            float len = std::hypot(l.xt - l.xb, baseAt(*s, l.xt) - baseAt(*s, l.xb)), op = l.p;
            if (l.g >= 1 || l.retire) l.p += (l.tow ? 32 : 40) * S * dt / (2 * std::max(60 * S, len));
            if (l.g >= 1 && !l.retire) for (int k = 0; k < l.chairs; k++) {       // un seggiolino passa a valle: salgono in due
                float a = op + (float)k / l.chairs, b = l.p + (float)k / l.chairs; if (std::floor(a) == std::floor(b)) continue;
                int seat = 0; for (auto& q : skiers) if (seat < (l.tow ? 1 : 2) && q.lift == l.id && q.st == Skier::QUEUE && std::fabs(q.x - l.xb) < 17 * S) { q.st = Skier::RIDE; q.chair = k; q.seat = seat++; q.t = 0; }
            }
            l.p -= std::floor(l.p) * (l.p > 1000 ? 1 : 0); i++;
        }
        for (auto& k : skiers) if (k.lift && k.st != Skier::AIR) { bool ok = false; for (auto& l : lifts) ok |= l.id == k.lift && !(l.retire && k.st == Skier::QUEUE); if (!ok) dropRider(k); }
    }
    void dropRider(Skier& k) {
        k.lift = 0;
        if (k.st == Skier::QUEUE) k.st = Skier::SKI;
        if (k.st != Skier::RIDE) return;
        if (k.tow) { k.st = Skier::SKI; k.z = 0; return; }           // era gia' con gli sci a terra
        k.st = Skier::AIR; k.t = 0; k.vz = 20 * S; k.vx = 0; k.T = (k.vz + std::sqrt(k.vz * k.vz + 1040 * S * std::max(0.f, k.z))) / (520 * S); k.r0 = k.rot = 0; k.r1 = 1.5f;
    }
    // Uno sciatore passa davanti alla stazione a valle: sale? Chi scende dalla pista puo' fare un altro giro.
    bool tryBoard(Skier& k, float ox) {
        for (auto& l : lifts) {
            if (l.surfId != k.floorId || l.retire || l.g < 1 || (ox - l.xb) * (k.x - l.xb) > 0 || ox == k.x) continue;
            int q = 0; for (auto& o : skiers) q += o.lift == l.id && o.st == Skier::QUEUE;
            if (q >= 5 || k.laps >= 3 || rng.f() > (k.dir == l.d ? 0.88f : 0.6f)) continue;
            k.st = Skier::QUEUE; k.lift = l.id; k.tow = l.tow; k.dir = l.d; k.v = 0; return true;
        }
        return false;
    }
    void rideStep(Skier& k, Surf& s, float dt) {
        Lift* l = nullptr; for (auto& q : lifts) if (q.id == k.lift) l = &q;
        if (!l) { dropRider(k); return; }
        if (k.st == Skier::QUEUE) {
            int pos = 0; for (auto& o : skiers) { if (&o == &k) break; pos += o.lift == l->id && o.st == Skier::QUEUE; }
            float to = l->xb - l->d * (pos / 2 * 15 + pos % 2 * 6) * S, dx = to - k.x, m = 30 * S * dt;
            k.x += std::max(-m, std::min(m, dx)); k.amp += ((std::fabs(dx) > 2 * S ? .5f : .08f) - k.amp) * std::min(1.f, dt * 5); k.ph = std::fmod(k.ph + dt * 5, 6.2832f); k.z = 0;
            return;
        }
        float u = chairU(*l, k.chair); k.t += dt;
        if (u >= 0.492f || (u < 0.45f && k.t > 2 && u < 0.001f)) {                // arrivo a monte
            k.st = Skier::SKI; k.z = 0; k.x = l->xt; k.lift = 0; k.laps++; k.v = 15 * S; k.amp = .4f;
            k.dir = rng.f() < 0.68f ? -l->d : l->d; return;
        }
        k.x = l->xb + (l->xt - l->xb) * 2 * u;
        if (l->tow) { k.z = 0; k.amp += (.05f - k.amp) * std::min(1.f, dt * 6); return; }
        k.z = std::max(0.f, cable(*l, s, k.x) - 21 * S - ground(s, k.x, 4 * S));
    }

    // ---- montagne
    Surf* addMount(float x, float y, int w, float maxH, uint32_t seed, int texH) {
        Surf* s = add(false, x, y, std::vector<float>(w, 0.f)); s->mount = true; s->maxH = maxH; s->target = s->base; s->catDir = -1; s->seed = seed;
        // roccia a bassorilievo: ombreggiatura precalcolata in coordinate (colonna, profondita' sotto la cresta)
        s->texH = texH; std::vector<float> n((size_t)w * texH); s->tex.resize(n.size());
        auto h2 = [&](int a, int b, uint32_t k) { uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u + (seed + k) * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xFFFF) / 65536.f; };
        const float fx[] = { 95, 38, 13 }, fy[] = { 60, 26, 10 }, am[] = { 1, .5f, .22f };
        for (int o = 0; o < 3; o++) for (int d = 0; d < texH; d++) {
            float v = d / (fy[o] * S); int iv = (int)v; v -= iv; v = v * v * (3 - 2 * v); int last = -(1 << 30); float a0 = 0, a1 = 0;
            for (int c = 0; c < w; c++) {
                float u = (c + d * .55f) / (fx[o] * S); int iu = (int)u; u -= iu; u = u * u * (3 - 2 * u);
                if (iu != last) { last = iu; a0 = h2(iu, iv, o) * (1 - v) + h2(iu, iv + 1, o) * v; a1 = h2(iu + 1, iv, o) * (1 - v) + h2(iu + 1, iv + 1, o) * v; }
                n[(size_t)d * w + c] += am[o] * std::fabs((a0 + (a1 - a0) * u) * 2 - 1);       // creste
            }
        }
        int g = std::max(2, (int)(3 * S));
        for (int d = 0; d < texH; d++) for (int c = 0; c < w; c++) {
            float a = n[(size_t)d * w + c], b = n[(size_t)std::max(0, d - g) * w + std::max(0, c - g)];
            s->tex[(size_t)d * w + c] = (uint8_t)std::max(0.f, std::min(255.f, 128 + (a - b) * 330));
        }
        hasMount = true; return s;
    }
    // Profilo in base alle icone: alto dove sotto c'e' spazio, basso dove le icone arrivano in fondo.
    void planMount(Surf& s, const std::vector<IRect>& icons, float monTop) {
        const int n = s.w(); const float H = s.y - monTop, foot = 24 * S;
        std::vector<float> a(n, H * std::min(0.85f, 0.72f * mountK)), h(n), t(n);
        for (auto& b : icons) { if (b.b < monTop || b.t > s.y) continue;
            for (int c = std::max(0, (int)(b.l - s.x)); c < std::min(n, (int)(b.r - s.x)); c++) a[c] = std::min(a[c], std::max(0.f, s.y - b.b)); }
        for (int c = 1; c < n; c++) a[c] = std::min(a[c], a[c - 1] + 1.4f);          // spazio libero: cresce allontanandosi dalle icone
        for (int c = n - 2; c >= 0; c--) a[c] = std::min(a[c], a[c + 1] + 1.4f);
        for (int c = 0; c < n; c++) {
            float k = 0.36f + 0.34f * noise1(c / (330 * S), s.seed + 300) + 0.10f * noise1(c / (120 * S), s.seed + 301);
            h[c] = std::max(foot, a[c] * k * mountK - 10 * S);
        }
        auto limit = [&](float m) { for (int c = 1; c < n; c++) h[c] = std::min(h[c], h[c - 1] + m); for (int c = n - 2; c >= 0; c--) h[c] = std::min(h[c], h[c + 1] + m); };
        auto blur = [&](int R) { for (int p = 0; p < 3; p++) { double q = 0; int m = 0; for (int c = -R; c < n; c++) { if (c + R < n) { q += h[c + R]; m++; } if (c - R - 1 >= 0) { q -= h[c - R - 1]; m--; } if (c >= 0) t[c] = (float)(q / m); } h.swap(t); } };
        limit(0.8f); blur((int)(24 * S));
        for (int c = 0; c < n; c++) h[c] = std::max(foot, std::min(h[c], a[c] - 26 * S));   // mai sopra le icone, neve compresa
        limit(0.8f); blur((int)(9 * S));
        for (int c = 0; c < n; c++) s.target[c] = -h[c];
    }
    void stepMounts(float dt) {
        hasMount = false;
        for (size_t i = 0; i < surfs.size();) {
            Surf& s = *surfs[i]; if (!s.mount) { i++; continue; }
            float mx = 0, top = 0; for (int c = 0; c < s.w(); c++) { mx = std::max(mx, std::fabs((s.gone ? 0 : s.target[c]) - s.base[c])); top = std::max(top, -s.base[c]); }
            if (mx > 0.05f) {
                float k = 1 - std::exp(-1.5f * dt);
                for (int c = 0; c < s.w(); c++) s.base[c] += ((s.gone ? 0 : s.target[c]) - s.base[c]) * k;
                if (s.gone) for (float& v : s.h) v *= 1 - k;
                s.rev++;
            }
            if (s.gone && top < 1.5f) { surfs.erase(surfs.begin() + i); continue; }
            if (mx > 4 * S) s.settled = false; else if (!s.settled) { s.settled = true; planLifts(s); }     // montagna ferma: posiziona le seggiovie
            hasMount |= !s.gone; i++;
        }
    }

    void step(float dt) {
        stepMounts(dt); stepLifts(dt); stepCats(dt); stepSkiers(dt);
        time += dt;
        wind = 16 * std::sin(time * 0.11f) + 11 * std::sin(time * 0.37f + 1.3f)
             + (intensity > 1.8f ? 70 + 45 * std::sin(time * 0.23f) : 0);
        wind *= windMul;
        spawn(dt);
        for (auto& p : surfs) { if (!p->floor && (p->vx || p->vy)) shed(p.get(), dt); relax(*p, dt); }
        int minx = 1 << 30, maxx = -(1 << 30), maxy = -(1 << 30);
        for (auto& m : mons) { minx = std::min(minx, m.l); maxx = std::max(maxx, m.r); maxy = std::max(maxy, m.b); }
        for (size_t i = 0; i < fl.size();) {
            Flake& f = fl[i];
            float py = f.y; f.ignT -= dt;
            if (f.kind == 0) {
                float sz = f.r / S, tvx = (wind * (0.6f + 0.25f * sz) + 14 * std::sin(time * 1.3f + f.phase)) * S;
                float tvy = (34 + 22 * sz + 6 * std::sin(time * 0.9f + f.phase * 2)) * S;
                float k = std::min(1.f, dt * 1.8f);
                f.vx += (tvx - f.vx) * k; f.vy += (tvy - f.vy) * k;
            } else {
                f.vy += 900 * S * dt;
                float k = std::exp(-1.6f * dt); f.vx *= k; f.vy *= k;
            }
            f.x += f.vx * dt; f.y += f.vy * dt;
            if (f.kind == 0) {          // il vento non svuota lo schermo: chi esce da un lato rientra dall'altro
                if (f.x < minx) f.x += float(maxx - minx); else if (f.x >= maxx) f.x -= float(maxx - minx);
            }
            bool dead = f.y > maxy + 20 || f.x < minx - 60 * S || f.x > maxx + 60 * S;
            for (size_t j = 0; !dead && j < surfs.size(); j++) {
                Surf& s = *surfs[j];
                float rx = f.x - s.x;
                if (rx < 0 || rx >= s.w()) continue;
                if (f.ignT > 0 && f.ignId == s.id) continue;
                if (s.mount && !f.lane) continue;
                if (!iconSnow && !s.ground()) continue;
                float bs = s.base[(int)rx];
                if (bs >= NOBASE) continue;
                float top = s.y + bs - s.h[(int)rx], d = f.y - top;
                if (d < 0) continue;
                if (f.kind == 1 && f.vy - s.vy < 0 && !s.held) continue;
                float reach = s.mount ? 1e9f : s.floor ? s.h[(int)rx] + 40 * S + std::fabs(f.y - py)
                                      : 5 * S + std::fabs(f.y - py) + std::fabs(s.vy) * dt + (s.held ? s.h[(int)rx] : 0);
                if (d > reach) continue;
                deposit(s, rx, f); dead = true;
            }
            if (dead) { fl[i] = fl.back(); fl.pop_back(); } else i++;
        }
    }
};

// ------------------------------------------------------------------ disegno
struct Canvas {
    uint32_t *px = nullptr, *bg = nullptr;
    int W = 0, H = 0, ox = 0, oy = 0;   // ox,oy: coordinate schermo del pixel (0,0)
    std::vector<IRect> dirty;
    std::vector<uint32_t> scene;        // paesaggio senza montagne; bg = paesaggio + montagne
    struct Drawn { int id, rev, top, x0, x1, bot; bool live; }; std::vector<Drawn> drawn;

    static uint32_t blend(uint32_t d, int r, int g, int b, float a) {
        int k = (int)(a * 256); if (k <= 0) return d; if (k > 256) k = 256;
        int dr = (d >> 16) & 255, dg = (d >> 8) & 255, db = d & 255;
        dr += ((r - dr) * k) >> 8; dg += ((g - dg) * k) >> 8; db += ((b - db) * k) >> 8;
        return 0xFF000000u | (dr << 16) | (dg << 8) | db;
    }
    bool clip(IRect& r) const {
        r.l = std::max(r.l, 0); r.t = std::max(r.t, 0); r.r = std::min(r.r, W); r.b = std::min(r.b, H);
        return r.l < r.r && r.t < r.b;
    }
    void restore() {
        for (auto& r : dirty) for (int y = r.t; y < r.b; y++)
            std::copy(bg + (size_t)y * W + r.l, bg + (size_t)y * W + r.r, px + (size_t)y * W + r.l);
        dirty.clear();
    }
    // Nuovo paesaggio (e' cambiata la luce): neve e personaggi restano dove sono.
    void swapScene(std::vector<uint32_t>&& s) { if (s.size() != (size_t)W * H) return; scene = std::move(s); std::copy(scene.begin(), scene.end(), bg); for (auto& d : drawn) d.rev = -1; dirty.push_back({ 0, 0, W, H }); }
    // Ridisegna in bg il corpo delle montagne cambiate.
    void composeMounts(const World& w) {
        if (scene.size() != (size_t)W * H) return;
        for (auto& d : drawn) d.live = false;
        for (auto& p : w.surfs) if (p->mount) {
            const Surf& s = *p; const float S = w.S; const int n = s.w();
            Drawn* d = nullptr; for (auto& q : drawn) if (q.id == s.id) d = &q;
            if (!d) { drawn.push_back({ s.id, -1, 1 << 30, 0, 0, 0, true }); d = &drawn.back(); }
            d->live = true; if (d->rev == s.rev) continue;
            const int sx = (int)s.x - ox, bot = std::min(H, (int)s.y - oy), x0 = std::max(0, sx), x1 = std::min(W, sx + n);
            std::vector<float> top(n); float mn = 1e9f; for (int c = 0; c < n; c++) { top[c] = s.y - oy + s.base[c]; mn = std::min(mn, top[c]); }
            const int newTop = std::max(0, (int)mn - 1), y0 = std::min(d->top, newTop);
            uint8_t cr[512], cg[512], cb[512]; const float D = w.sky.day, G = w.sky.glow * .22f;       // dalla cresta (chiara) alla base (scura)
            auto mx = [&](float a, float b) { return a + (b - a) * D; }; auto warm = [&](float v, float k) { return (int)(v + (k - v) * G); };
            for (int i = 0; i < 512; i++) { float t = i / 511.f; t = 1 - (1 - t) * (1 - t); cr[i] = (uint8_t)(mx(74, 146) - mx(48, 66) * t); cg[i] = (uint8_t)(mx(94, 164) - mx(57, 64) * t); cb[i] = (uint8_t)(mx(138, 194) - mx(77, 62) * t); }
            const int or_ = warm(mx(168, 232), 255), og = warm(mx(186, 240), 186), ob = warm(mx(220, 250), 160), tr_ = (int)mx(24, 44), tg = (int)mx(36, 76), tb = (int)mx(58, 74), lr = (int)mx(186, 240), lg = (int)mx(204, 246), lb = (int)mx(234, 252);
            const float inv = 511 / (300 * S), fr = 1 / (26 * S);
            for (int y = y0; y < bot; y++) {
                uint32_t* o = bg + (size_t)y * W; const uint32_t* q = scene.data() + (size_t)y * W;
                for (int x = x0; x < x1; x++) {
                    float dd = y + 1 - top[x - sx]; if (dd <= 0) { o[x] = q[x]; continue; }
                    int di = (int)dd, t = std::min(511, (int)(dd * inv)), v = s.texH ? s.tex[(size_t)std::min(di, s.texH - 1) * n + x - sx] - 128 : 0;
                    v = v * 3 / 16; int r = cr[t] + v, g = cg[t] + v, b = cb[t] + v * 5 / 4;
                    float f = dd * fr + v * .03f; if (f < 1) { f = (1 - std::max(0.f, f)) * .55f; r += (int)((or_ - r) * f); g += (int)((og - g) * f); b += (int)((ob - b) * f); }   // neve vecchia sotto la cresta
                    r = std::max(0, std::min(255, r)); g = std::max(0, std::min(255, g)); b = std::max(0, std::min(255, b));
                    o[x] = dd < 1 ? blend(q[x], r, g, b, dd) : 0xFF000000u | (r << 16) | (g << 8) | b;
                }
            }
            // abeti sparsi sui fianchi, dal piu' lontano al piu' vicino
            struct Tr { float x, y, h; int i; }; std::vector<Tr> tr; int N = (int)(n / (17 * S));
            for (int i = 0; i < N; i++) {
                float tx = hash1(i * 5, s.seed + 400) * n, th = (24 + 26 * hash1(i * 5 + 1, s.seed + 400)) * S, hh = -s.base[std::min(n - 1, (int)tx)];
                float lo = th * 1.25f + 14 * S, room = hh - lo; if (room < 0) continue;
                float dp = lo + room * hash1(i * 5 + 2, s.seed + 400); th *= .8f + .5f * std::min(1.f, dp / (300 * S)); if (dp < th * 1.2f + 12 * S) continue;
                tr.push_back({ tx + sx, s.y - oy - hh + dp, th, i });
            }
            std::sort(tr.begin(), tr.end(), [](const Tr& a, const Tr& b) { return a.y < b.y; });
            for (auto& T : tr) {
                int tiers = 5 + T.i % 3; float k = .8f + .25f * hash1(T.i, s.seed + 410);
                for (int y = std::max(0, (int)(T.y - T.h)); y < std::min(bot, (int)T.y); y++) {
                    float u = (y - (T.y - T.h)) / T.h, tt = u * tiers, ft = tt - (int)tt, hw = T.h * .22f * (u * .8f + .05f) * (.62f + .5f * ft);
                    for (int x = std::max(x0, (int)(T.x - hw)); x <= std::min(x1 - 1, (int)(T.x + hw)); x++) {
                        if (y < top[x - sx] + 8 * S) continue;
                        float sn = ft < .4f && u > .04f ? (.4f - ft) * (x < T.x ? 1.5f : 2.1f) : 0;
                        bg[(size_t)y * W + x] = blend(0xFF000000u | ((int)(tr_ * k) << 16) | ((int)(tg * k) << 8) | (int)(tb * k), lr, lg, lb, std::min(.8f, sn));
                    }
                }
            }
            d->rev = s.rev; d->top = newTop; d->x0 = x0; d->x1 = x1; d->bot = bot;
            IRect q{ x0, y0, x1, bot }; if (clip(q)) dirty.push_back(q);
        }
        for (size_t i = 0; i < drawn.size();) {
            Drawn& d = drawn[i]; if (d.live) { i++; continue; }
            IRect q{ d.x0, d.top, d.x1, d.bot };
            if (clip(q)) { for (int y = q.t; y < q.b; y++) std::copy(scene.begin() + (size_t)y * W + q.l, scene.begin() + (size_t)y * W + q.r, bg + (size_t)y * W + q.l); dirty.push_back(q); }
            drawn.erase(drawn.begin() + i);
        }
    }
    void drawSurf(const Surf& s, float S) {
        const int n = s.w();
        static std::vector<float> a, b;
        a = s.h; b.resize(n);
        for (int p = 0; p < 2; p++) {
            for (int c = 0; c < n; c++) {
                bool L = c > 0 && s.base[c - 1] < NOBASE, R = c < n - 1 && s.base[c + 1] < NOBASE;
                b[c] = (2 * a[c] + (L ? a[c - 1] : a[c]) + (R ? a[c + 1] : a[c])) * 0.25f;
            }
            std::swap(a, b);
        }
        auto topAt = [&](int c, float def) { return c < 0 || c >= n || s.base[c] >= NOBASE ? def : s.base[c] - a[c]; };
        int sx = (int)std::lround(s.x) - ox; float sy = s.y - oy;
        float mn = 1e9f, mx = -1e9f; int from = 0;
        auto flush = [&](int to) { if (mx > mn) { IRect r{ sx + from, (int)std::floor(mn), sx + to, (int)std::ceil(mx) + 1 }; if (clip(r)) dirty.push_back(r); } mn = 1e9f; mx = -1e9f; from = to; };
        const int pad = s.floor ? 0 : (int)(2 * S);
        const float inv = 1.f / (16 * S);
        for (int c = 0; c < n; c++) {
            if (c - from >= 48) flush(c);
            if (s.base[c] >= NOBASE || a[c] < 0.3f) continue;
            int X = sx + c; if (X < 0 || X >= W) continue;
            float bot = sy + s.base[c], top = bot - a[c];
            mn = std::min(mn, top); mx = std::max(mx, bot + pad);
            float t0 = topAt(c, 0), sl = (topAt(c + 3, t0) - topAt(c - 3, t0)) / 6;
            sl = std::max(-1.f, std::min(1.f, sl));
            float thin = std::min(1.f, a[c] / (1.4f * S));
            int y0 = (int)std::floor(top), y1 = (int)std::ceil(bot) + pad;
            for (int y = std::max(0, y0); y < std::min(H, y1); y++) {
                float d = y + 1 - top, cov = std::min(1.f, d) * thin;
                float t = 1 - std::exp(-std::max(0.f, d - 2 * S) * inv);
                float sh = 1 - 0.13f * std::max(0.f, sl) * std::exp(-d * inv * 1.3f);
                uint32_t hh = (uint32_t)((s.ground() ? X : c) * 73856093) ^ (uint32_t)((y1 - y) * 19349663); hh ^= hh >> 13; hh *= 0x5bd1e995; hh ^= hh >> 15;
                float g = ((hh & 255) / 255.f - 0.5f) * 7 * t;
                uint32_t& p = px[(size_t)y * W + X];
                p = blend(p, (int)((252 - 74 * t) * sh + g), (int)((253 - 52 * t) * sh + g), (int)(std::min(255.f, (255 - 24 * t) * (0.4f + 0.6f * sh) + g)), cov);
            }
        }
        flush(n);
    }
    void drawFlake(const Flake& f, float S) {
        float x = f.x - ox, y = f.y - oy, r = f.r;
        IRect q{ (int)std::floor(x - r - 1), (int)std::floor(y - r - 1), (int)std::ceil(x + r + 1), (int)std::ceil(y + r + 1) };
        if (!clip(q)) return;
        float al = f.kind ? 0.95f : std::min(0.95f, 0.45f + 0.22f * r / S), soft = f.kind ? 1.f : 1.f + 0.35f * r;
        for (int j = q.t; j < q.b; j++) for (int i = q.l; i < q.r; i++) {
            float dx = i + .5f - x, dy = j + .5f - y, c = (r + 0.5f - std::sqrt(dx * dx + dy * dy)) / soft;
            if (c > 0) { uint32_t& p = px[(size_t)j * W + i]; p = blend(p, 246, 249, 255, std::min(1.f, c) * al); }
        }
        dirty.push_back(q);
    }
    CatSprite cat;
    void drawCat(const Cat& c, const World& w) {
        const Surf* s = nullptr; for (auto& p : w.surfs) if (p->id == c.floorId) s = p.get();
        if (!s) return;
        const float S = w.S; cat.build(S);
        const int cl = std::max(0, (int)s->x - ox), cr = std::min(W, (int)s->x + s->w() - ox);   // non sconfina sui monitor vicini
        const float PX = w.pivot(c) - ox, PY = s->y - c.y + 1.5f * S - oy, ca = std::cos(c.ang), sa = std::sin(c.ang);
        // punto dello sprite (unita', muso a destra) -> schermo, con l'inclinazione
        auto T = [&](float ux, float uy, float& x, float& y) { float f = (ux - 64.5f) * S, u = uy * S; x = PX + c.dir * (f * ca - u * sa); y = PY - (f * sa + u * ca); };
        auto gr = [&](int x) { int k = x + ox - (int)s->x; return s->y - oy + s->base[std::max(0, std::min(s->w() - 1, k))]; };   // roccia o barra: sotto non si disegna
        auto beam = [&](float ux, float uy, float len, float a0, float slope) {      // fascio dei fari
            float bx, y0; T(ux, uy, bx, y0); slope -= std::tan(c.ang); int n = (int)(len * S); float lo = y0, hi = y0;
            for (int i = 0; i < n; i++) {
                int x = (int)bx + c.dir * i; if (x < cl || x >= cr) continue;
                float k = i / (float)n, hw = (2 + k * 15) * S, cy = y0 + i * slope, a = a0 * (1 - k) * (1 - k);
                lo = std::min(lo, cy - hw); hi = std::max(hi, cy + hw);
                for (int y = std::max(0, (int)(cy - hw)); y < std::min({ H, (int)(cy + hw), (int)gr(x) }); y++) {
                    float e = 1 - std::fabs(y - cy) / hw; uint32_t& p = px[(size_t)y * W + x]; p = blend(p, 255, 240, 190, a * std::min(1.f, e * 2));
                }
            }
            IRect r{ c.dir > 0 ? (int)bx - 1 : (int)bx - n - 1, (int)lo - 2, 0, (int)hi + 2 }; r.r = r.l + n + 3; if (clip(r)) dirty.push_back(r);
        };
        const float dark = 1 - .85f * w.sky.day; beam(113, 30, 120, 0.34f * dark, 0.10f); beam(96, 64, 130, 0.16f * dark, 0.24f);
        const auto& f = cat.px[(int)(c.run / (5.5f * S) * CatSprite::FR) % CatSprite::FR];
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
        for (int i = 0; i < 4; i++) { float x, y; T(i & 1 ? CatSprite::UW : 0, i & 2 ? CatSprite::UH : 0, x, y); x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
        IRect q{ std::max(cl, (int)x0 - 2), (int)y0 - 2, std::min(cr, (int)x1 + 3), std::min((int)y1 + 3, (int)s->y - oy) };
        if (clip(q)) {
            for (int y = q.t; y < q.b; y++) for (int x = q.l; x < q.r; x++) {        // rotazione con campionamento bilineare
                if (s->mount && y >= gr(x)) continue;
                float fx = c.dir * (x + .5f - PX), u = PY - (y + .5f), sx = fx * ca + u * sa + 64.5f * S - .5f, sy = cat.h - (u * ca - fx * sa) - .5f;
                int ix = (int)std::floor(sx), iy = (int)std::floor(sy); if (ix < -1 || iy < -1 || ix >= cat.w || iy >= cat.h) continue;
                float tx = sx - ix, ty = sy - iy, A = 0, R = 0, G = 0, B = 0;
                for (int k = 0; k < 4; k++) {
                    int xx = ix + (k & 1), yy = iy + (k >> 1); if (xx < 0 || yy < 0 || xx >= cat.w || yy >= cat.h) continue;
                    uint32_t v = f[(size_t)yy * cat.w + xx]; float m = ((k & 1) ? tx : 1 - tx) * ((k >> 1) ? ty : 1 - ty) * (v >> 24) / 255.f;
                    A += m; R += m * ((v >> 16) & 255); G += m * ((v >> 8) & 255); B += m * (v & 255);
                }
                if (A > .004f) { uint32_t& p = px[(size_t)y * W + x]; p = blend(p, (int)(R / A), (int)(G / A), (int)(B / A), A); }
            }
            dirty.push_back(q);
        }
        float bl = std::max(0.f, std::sin(w.time * 7)); bl *= bl;                       // lampeggiante
        float bx, by, R = 15 * S; T(65, 65, bx, by);
        IRect g{ (int)(bx - R), (int)(by - R), (int)(bx + R) + 1, (int)(by + R) + 1 }; g.l = std::max(g.l, cl); g.r = std::min(g.r, cr);
        if (clip(g)) {
            for (int y = g.t; y < g.b; y++) for (int x = g.l; x < g.r; x++) { float d = std::hypot(x - bx, y - by) / R; if (d < 1) { uint32_t& p = px[(size_t)y * W + x]; p = blend(p, 255, 170, 50, (1 - d) * (1 - d) * bl * .9f); } }
            dirty.push_back(g);
        }
    }
    void capsule(float x0, float y0, float x1, float y1, float r0, float r1, uint32_t c, int cl, int cr) {
        float R = std::max(r0, r1) + 1; int a = std::max(cl, (int)(std::min(x0, x1) - R)), b = std::min(cr, (int)(std::max(x0, x1) + R) + 1);
        int t = std::max(0, (int)(std::min(y0, y1) - R)), u = std::min(H, (int)(std::max(y0, y1) + R) + 1);
        float dx = x1 - x0, dy = y1 - y0, l2 = std::max(1e-4f, dx * dx + dy * dy);
        for (int y = t; y < u; y++) for (int x = a; x < b; x++) {
            float px_ = x + .5f - x0, py = y + .5f - y0, k = std::max(0.f, std::min(1.f, (px_ * dx + py * dy) / l2));
            float d = std::hypot(px_ - dx * k, py - dy * k), al = r0 + (r1 - r0) * k + 0.5f - d;
            if (al > 0) { uint32_t& p = px[(size_t)y * W + x]; p = blend(p, (c >> 16) & 255, (c >> 8) & 255, c & 255, std::min(1.f, al)); }
        }
    }
    void drawSkier(const Skier& k, const World& w) {
        const Surf* s = nullptr; for (auto& p : w.surfs) if (p->id == k.floorId) s = p.get();
        if (!s) return;
        const float S = w.S; const int cl = std::max(0, (int)s->x - ox), cr = std::min(W, (int)s->x + s->w() - ox);
        const float gy = World::ground(*s, k.x, 9 * S) / S, by = s->y - oy, bx = k.x - ox;
        const bool fallen = k.st == Skier::AIR || k.st == Skier::DOWN || k.st == Skier::RISE;
        auto G = [&](float ux) { if (fallen) return gy; return World::ground(*s, k.x + k.dir * ux * S, 4 * S) / S; };
        auto dark = [](uint32_t c, float f) { return ((uint32_t)(((c >> 16) & 255) * f) << 16) | ((uint32_t)(((c >> 8) & 255) * f) << 8) | (uint32_t)((c & 255) * f); };
        // coordinate del corpo: x in avanti, y in alto dal piano della barra (unita' a 96 dpi)
        const float gs = fallen ? k.dir * (World::ground(*s, k.x + 10 * S, 5 * S) - World::ground(*s, k.x - 10 * S, 5 * S)) / (20 * S) : 0;   // pendenza in avanti
        const float ro = k.rot + std::atan(gs) * std::fabs(std::sin(k.rot)), rc = std::cos(ro), rs = std::sin(ro), cz = gy + 4.5f + 10.5f * std::fabs(rc) + k.z / S;   // centro del corpo quando ruota
        auto L = [&](float x0, float y0, float x1, float y1, float r0, float r1, uint32_t c) {
            if (fallen) {
                auto tr = [&](float& x, float& y, float r) { float a = x - 1, b = y - gy - 15; x = 1 + a * rc - b * rs; y = std::max(cz + a * rs + b * rc, gy + gs * x + r * .6f); };   // sotto la neve non si va
                tr(x0, y0, r0); tr(x1, y1, r1);
            }
            capsule(bx + k.dir * x0 * S, by - y0 * S, bx + k.dir * x1 * S, by - y1 * S, r0 * S, r1 * S, c, cl, cr); };
        const float A = k.amp, cr_ = (1 - A) * 3.5f;                                  // cr_: raccolto in discesa
        const float hx = -1, hy = gy + 17.2f - cr_ + 0.7f * std::cos(2 * k.ph) * A, sx = hx + 5.5f + cr_ * .9f, sy = hy + 11 - cr_ * .5f;
        auto leg = [&](float ph, uint32_t col, uint32_t ski, uint32_t boot) {
            float q = std::sin(ph) * A, fw = std::cos(ph), fx = 9 * q + (1 - A) * 1.5f, lift = q < 0.3f && fw > 0 ? 2.6f * fw * A * (0.3f - q) : 0, g = G(fx), fy = g + 1.6f + lift;
            float t0 = fx - 10, t1 = fx + 13;                                         // sci: segue la neve, si solleva dietro nella spinta
            float g0 = G(t0) + .9f + lift * 1.7f, g1 = G(t1) + .9f + lift * .25f;
            L(t0, g0, t1, g1, .8f, .8f, ski); L(t1, g1, t1 + 3, g1 + 2, .8f, .6f, ski);
            float ax = fx - .6f, ay = fy + 1.8f, dx = ax - hx, dy = ay - hy, d = std::min(18.2f, std::hypot(dx, dy)), h = std::sqrt(std::max(0.f, 9.2f * 9.2f - d * d / 4)), n = std::max(.1f, std::hypot(dx, dy));
            float kx = hx + dx / 2 - dy / n * h, ky = hy + dy / 2 + dx / n * h;        // ginocchio in avanti
            L(hx, hy, kx, ky, 2.7f, 2.1f, col); L(kx, ky, ax, ay, 2.1f, 1.5f, col); L(ax, fy + .3f, ax + 2.6f, fy, 1.6f, 1.2f, boot);
        };
        auto arm = [&](float ph, uint32_t col, uint32_t glove) {                      // braccio opposto alla gamba, col bastoncino
            float q = std::sin(ph) * A, fw = std::cos(ph), hhx = sx + 9 * q + 1.5f - (1 - A) * 1, hhy = sy - 6.5f + 3.2f * q, ex = (sx + hhx) / 2 - 1.8f, ey = (sy + hhy) / 2 - 2.6f;
            float tx = hhx - 8 - 5 * (1 - q) * .5f, ty = G(tx) + (fw > 0 ? 3.5f * fw * A : 0) + (1 - A) * 7; if (A < .5f) tx -= 5;
            L(hhx, hhy + 1, tx, ty, .55f, .45f, 0xC9D2E0); L(tx - .9f, ty + 1.4f, tx + .9f, ty + 1.4f, .45f, .45f, 0x30343E);
            L(sx, sy - .8f, ex, ey, 1.7f, 1.5f, col); L(ex, ey, hhx, hhy, 1.5f, 1.2f, col); L(hhx, hhy, hhx + .1f, hhy, 1.5f, 1.5f, glove);
        };
        arm(k.ph, dark(k.jacket, .68f), 0x2A2E38);
        leg(k.ph + 3.1416f, dark(k.pants, .7f), dark(k.ski, .75f), 0x20232B);
        if (k.pack) L(hx - 1.2f, hy + 4, sx - 4.6f, sy - 1, 2.6f, 2.4f, 0x39507A);
        leg(k.ph, k.pants, k.ski, 0x2C303A);
        L(hx, hy + .5f, sx, sy - .5f, 3.1f, 3.3f, k.jacket);
        L(sx, sy, sx + 1.6f, sy + 3, 1.5f, 1.5f, 0xE3AE8C);
        const float X = sx + 2.6f, Y = sy + 5.6f;
        L(X, Y, X + .1f, Y, 3, 3, 0xEDBE9E); L(X - 1.3f, Y + 1.5f, X + 1.4f, Y + 1.9f, 2.3f, 1.9f, k.hat); L(X - 2.6f, Y + 4.3f, X - 2.5f, Y + 4.3f, 1.3f, 1.3f, 0xF6F8FC);
        L(X + 1.7f, Y + .1f, X + 2.6f, Y + .1f, .9f, .9f, 0x1E2430);                  // occhiali
        arm(k.ph + 3.1416f, dark(k.jacket, .88f), 0x2A2E38);
        IRect q{ (int)(bx - 42 * S), (int)(by - (gy + 58) * S - k.z), (int)(bx + 42 * S), (int)by + 3 }; q.l = std::max(q.l, cl); q.r = std::min(q.r, cr);
        if (clip(q)) dirty.push_back(q);
    }
    void quad(float x0, float y0, float x1, float y1, uint32_t c, int cl, int cr, const Surf* g = nullptr) {   // g: non scende sotto la roccia
        if (x0 > x1) std::swap(x0, x1);
        for (int y = std::max(0, (int)y0); y < std::min(H, (int)std::ceil(y1)); y++) for (int x = std::max(cl, (int)std::floor(x0)); x < std::min(cr, (int)std::ceil(x1)); x++) {
            float a = std::max(0.f, std::min(x1, x + 1.f) - std::max(x0, (float)x)) * std::max(0.f, std::min(y1, y + 1.f) - std::max(y0, (float)y));
            if (g && y >= g->y - oy - World::baseAt(*g, (float)(x + ox))) continue;
            uint32_t& p = px[(size_t)y * W + x]; p = blend(p, (c >> 16) & 255, (c >> 8) & 255, c & 255, a);
        }
    }
    void drawRider(const Skier& k, const World& w, float X, float Y, int cl, int cr) {      // seduto sul seggiolino in (X,Y)
        const float S = w.S; auto dark = [](uint32_t c, float f) { return ((uint32_t)(((c >> 16) & 255) * f) << 16) | ((uint32_t)(((c >> 8) & 255) * f) << 8) | (uint32_t)((c & 255) * f); };
        const float sw = 0.6f * std::sin(w.time * 2 + k.ph);                        // le gambe dondolano
        auto L = [&](float x0, float y0, float x1, float y1, float r0, float r1, uint32_t c) { capsule(X + k.dir * x0 * S, Y - y0 * S, X + k.dir * x1 * S, Y - y1 * S, r0 * S, r1 * S, c, cl, cr); };
        L(8.5f + sw, -8.5f, 21 + sw, -7, .8f, .8f, k.ski); L(8.5f + sw, -8.5f, -1 + sw, -9.6f, .8f, .8f, k.ski); L(21 + sw, -7, 23.5f + sw, -5, .8f, .6f, k.ski);
        L(0, 2.6f, 7.5f, 2.6f, 2.6f, 2.1f, k.pants); L(7.5f, 2.6f, 8.6f + sw, -5.6f, 2.1f, 1.6f, k.pants); L(8.6f + sw, -6.8f, 11 + sw, -6.9f, 1.6f, 1.2f, 0x2C303A);
        if (k.pack) L(-3.6f, 5, -3.8f, 11, 2.3f, 2.2f, 0x39507A);
        L(0, 3, -.6f, 11.5f, 3, 3.2f, k.jacket); L(-.5f, 12, 0, 15, 1.5f, 1.5f, 0xE3AE8C); L(.6f, 17.6f, .7f, 17.6f, 3, 3, 0xEDBE9E);
        L(-.7f, 19.1f, 2, 19.5f, 2.3f, 1.9f, k.hat); L(-2, 21.9f, -1.9f, 21.9f, 1.3f, 1.3f, 0xF6F8FC); L(2.3f, 17.7f, 3.2f, 17.7f, .9f, .9f, 0x1E2430);
        L(6.5f, 5.5f, 1, -6.5f, .5f, .45f, 0xC9D2E0); L(0, 11, 3, 6.6f, 1.7f, 1.5f, dark(k.jacket, .85f)); L(3, 6.6f, 6.4f, 5.4f, 1.5f, 1.3f, dark(k.jacket, .85f)); L(6.6f, 5.4f, 6.7f, 5.4f, 1.4f, 1.4f, 0x2A2E38);
    }
    void drawLift(const Lift& l, const World& w) {
        const Surf* s = nullptr; for (auto& p : w.surfs) if (p->id == l.surfId) s = p.get();
        if (!s || l.g <= 0) return;
        const float S = w.S; const int cl = std::max(0, (int)s->x - ox), cr = std::min(W, (int)s->x + s->w() - ox);
        auto Yc = [&](float x) { return s->y - oy - w.cable(l, *s, x); }; auto Yg = [&](float x) { return s->y - oy - World::ground(*s, x, 5 * S); };   // superficie della neve
        const float x0 = std::min(l.xb, l.xt), x1 = std::max(l.xb, l.xt); const int N = std::max(4, (int)((x1 - x0) / (14 * S)));
        auto rope = [&](float up, float r, uint32_t c) { for (int i = 0; i < N; i++) { float a = x0 + (x1 - x0) * i / N, b = x0 + (x1 - x0) * (i + 1) / N; capsule(a - ox, Yc(a) - up, b - ox, Yc(b) - up, r, r, c, cl, cr); } };
        auto chair = [&](float x, float up, int d, float k) {
            float X = x - ox, Y = Yc(x) - up, sy = Y + 21 * S; auto col = [&](int r, int g, int b) { return ((uint32_t)(r * k) << 16) | ((uint32_t)(g * k) << 8) | (uint32_t)(b * k); };
            capsule(X, Y, X - d * 4 * S, Y + 8 * S, .8f * S, .8f * S, col(150, 160, 178), cl, cr); capsule(X - d * 4 * S, Y + 8 * S, X - d * 4 * S, sy, .8f * S, .8f * S, col(150, 160, 178), cl, cr);
            capsule(X - d * 4.5f * S, sy + S, X + d * 6 * S, sy + S, 1.3f * S, 1.3f * S, col(196, 52, 52), cl, cr); capsule(X - d * 4.5f * S, sy + S, X - d * 5.5f * S, sy - 9 * S, 1.2f * S, 1.2f * S, col(196, 52, 52), cl, cr);
            quad(X - 2 * S, Y - 1.4f * S, X + 2 * S, Y + 1.4f * S, col(70, 78, 96), cl, cr);
        };
        auto bar = [&](float x, float up, int d, float k, bool rider) {            // skilift: fune con piattello
            float X = x - ox, Y = Yc(x) - up; auto col = [&](int r, int g, int b) { return ((uint32_t)(r * k) << 16) | ((uint32_t)(g * k) << 8) | (uint32_t)(b * k); };
            float bx = X - d * (rider ? 4.5f : 3) * S, by = rider ? Yg(x - d * 4.5f * S) - 14.5f * S : Y + 13 * S;
            capsule(X, Y, bx, by, .55f * S, .55f * S, col(176, 186, 204), cl, cr); capsule(bx - d * .6f * S, by - 1.6f * S, bx - d * .6f * S, by + 1.8f * S, 1.1f * S, 1.1f * S, col(240, 180, 41), cl, cr);
            quad(X - 1.6f * S, Y - 1.2f * S, X + 1.6f * S, Y + 1.2f * S, col(70, 78, 96), cl, cr);
        };
        auto ridden = [&](int k) { for (auto& q : w.skiers) if (q.st == Skier::RIDE && q.lift == l.id && q.chair == k) return true; return false; };
        const float back = l.tow ? 3.5f * S : 5 * S;
        rope(back, .45f * S, 0x4C566C);                                             // ramo di discesa, piu' lontano
        if (l.g > .9f) for (int k = 0; k < l.chairs; k++) { float u = World::chairU(l, k); if (u < .5f) continue; float x = l.xt + (l.xb - l.xt) * 2 * (u - .5f); if (l.tow) bar(x, back, -l.d, .62f, false); else chair(x, back, -l.d, .62f); }
        for (int e = 0; e < 2; e++) {                                                // stazioni
            float x = e ? l.xt : l.xb; const int o = e ? l.d : -l.d; const float z = l.tow ? .62f : 1.f, X = x - ox, g = Yg(x), t = Yc(x), hx = X + o * 21 * S * z, hh = (l.tow ? 19 : 25) * S * l.g;
            const float gt = s->y - oy - w.hutGround(l, *s, e == 1) + S, bot = gt + 30 * S; const uint32_t wall = l.tow ? 0x2F5F6E : 0x6E3A33, edge = l.tow ? 0x21444F : 0x54291F;
            quad(hx - 15 * S * z, gt - hh, hx + 15 * S * z, bot, wall, cl, cr, s); quad(hx - 15 * S * z, gt - hh, hx - 12 * S * z, bot, edge, cl, cr, s);
            quad(hx - 8 * S * z, gt - hh * .74f, hx + 2 * S * z, gt - hh * .38f, 0xFFD98A, cl, cr); quad(hx - 3.6f * S * z, gt - hh * .74f, hx - 2.6f * S * z, gt - hh * .38f, edge, cl, cr);
            quad(hx + 5.5f * S * z, gt - hh * .7f, hx + 11 * S * z, bot, edge, cl, cr, s);                              // porta
            capsule(hx - 18 * S * z, gt - hh, hx + 18 * S * z, gt - hh, 2.6f * S * z, 2.6f * S * z, 0xF2F6FD, cl, cr);
            capsule(X, g + 2 * S, X, t - 3 * S, 2.2f * S * z, 1.7f * S * z, 0x59637A, cl, cr);
            capsule(X - 6 * S * z, t - 2.f * S, X + 6 * S * z, t - 2.f * S, 3.2f * S * z, 3.2f * S * z, 0x2B313E, cl, cr); capsule(X - 5 * S * z, t - 2.f * S, X + 5 * S * z, t - 2.f * S, 1.2f * S * z, 1.2f * S * z, 0xF0B429, cl, cr);
        }
        for (int i = 1; i <= l.towers; i++) {                                        // piloni
            float x = l.xb + (l.xt - l.xb) * i / (l.towers + 1), X = x - ox, t = Yc(x), g = Yg(x);
            const float z = l.tow ? .68f : 1.f;
            capsule(X, g + 2 * S, X, t - 6 * S * z, 2.3f * S * z, 1.4f * S * z, 0x59637A, cl, cr); capsule(X - .8f * S * z, g + 2 * S, X - .5f * S * z, t - 5 * S * z, .7f * S * z, .4f * S * z, 0x98A4BC, cl, cr);
            capsule(X - 7 * S * z, t + 1.4f * S, X + 7 * S * z, t + 1.4f * S, 1.1f * S * z, 1.1f * S * z, 0x3B4354, cl, cr); capsule(X - 7 * S * z, t - back + 1.4f * S, X + 7 * S * z, t - back + 1.4f * S, .9f * S * z, .9f * S * z, 0x3B4354, cl, cr);
            capsule(X - 2 * S * z, t - 7.5f * S * z, X + 2 * S * z, t - 7.5f * S * z, 1.5f * S * z, 1.5f * S * z, 0xF2F6FD, cl, cr);
        }
        rope(0, .6f * S, 0x20262F);
        if (l.g > .9f) for (int k = 0; k < l.chairs; k++) { float u = World::chairU(l, k); if (u >= .5f) continue; float x = l.xb + (l.xt - l.xb) * 2 * u; if (l.tow) bar(x, 0, l.d, 1, ridden(k)); else chair(x, 0, l.d, 1); }
        if (!l.tow) for (int seat = 1; seat >= 0; seat--) for (auto& k : w.skiers) if (k.st == Skier::RIDE && k.lift == l.id && k.seat == seat) {
            float u = World::chairU(l, k.chair); if (u >= .5f) continue; float x = l.xb + (l.xt - l.xb) * 2 * u; drawRider(k, w, x - ox - l.d * seat * 3 * S, Yc(x) + (20 - seat * 1.5f) * S, cl, cr); }
        // aree da ripristinare: a strisce, per non ridisegnare tutto il pendio
        for (float a = x0 - 44 * S; a < x1 + 44 * S; a += 40 * S) {
            float b = a + 40 * S, t = 1e9f, u = -1e9f; for (int i = 0; i <= 4; i++) { float x = a + (b - a) * i / 4; t = std::min({ t, Yc(x), Yg(x) - 46 * S }); u = std::max({ u, Yc(x) + 36 * S, Yg(x) + 34 * S }); }
            IRect q{ (int)a - ox - 1, (int)(t - 16 * S), (int)b - ox + 2, (int)u + 2 }; if (clip(q)) dirty.push_back(q);
        }
    }
    void render(const World& w) {
        composeMounts(w); restore();
        auto isM = [&](int id) { for (auto& p : w.surfs) if (p->id == id) return p->mount; return false; };
        for (int m = 1; m >= 0; m--) {          // prima le montagne, poi il fondo davanti
            if (m) for (auto& l : w.lifts) drawLift(l, w);
            for (auto& c : w.cats) if (isM(c.floorId) == (m == 1)) drawCat(c, w);
            for (auto& s : w.surfs) if (s->mount == (m == 1)) drawSurf(*s, w.S);
            for (auto& k : w.skiers) if ((k.st != Skier::RIDE || k.tow) && isM(k.floorId) == (m == 1)) drawSkier(k, w);
        }
        for (auto& f : w.fl) drawFlake(f, w.S);
    }
};

// ------------------------------------------------- paesaggio procedurale
inline float fbm(float x, uint32_t seed, int oct) {
    float a = .5f, s = 0; for (int i = 0; i < oct; i++) { s += a * noise1(x, seed + i); x *= 2.03f; a *= .5f; } return s;
}

inline void renderScene(uint32_t* buf, int stride, IRect m, float S, uint32_t seed, const Sky& sky = Sky()) {
    const int w = m.r - m.l, h = m.b - m.t; const float D = sky.day, G = sky.glow;
    auto mix = [](float a, float b, float t) { return a + (b - a) * t; };
    auto Y = [&](float f) { return h * (0.56f - 0.47f * f); };                      // da quota a pixel
    const float mxx = w * (sky.classic ? 0.62f + 0.2f * hash1(1, seed) : sky.mx), my = sky.classic ? h * 0.2f : Y(sky.my), mr = h * 0.036f, sxx = w * sky.sx, syy = Y(sky.sy), sr = h * 0.041f;
    const auto& cols = sky.col; const float low = 1 - cielo::smooth(0.05f, 0.5f, sky.sy), sc[3] = { 255, mix(248, 214, low), mix(226, 150, low) }, mg = (sky.classic ? 1 : .25f + .75f * sky.lit) * (1 - .8f * D);
    const float ca = std::cos(sky.limb), sa = std::sin(sky.limb), term = 1 - 2 * sky.lit;
    for (int y = 0; y < h; y++) {
        float t = std::min(1.f, y / (h * 0.78f)) * 3; int k = std::min(2, (int)t); t -= k;
        float row[3]; for (int i = 0; i < 3; i++) row[i] = mix(cols[k][i], cols[k + 1][i], t);
        for (int x = 0; x < w; x++) {
            float c[3] = { row[0], row[1], row[2] };
            const float dither = (hash1(x * 7919 + y * 104729, seed) - .5f) * 1.6f;
            if (sky.sun) {
                const float d = std::sqrt((x - sxx) * (x - sxx) + (y - syy) * (y - syy)), gl = std::min(.9f, std::exp(-d / (h * mix(.13f, .26f, G))) * mix(.5f, .66f, G)), disc = std::min(1.f, std::max(0.f, sr - d + .5f));
                for (int i = 0; i < 3; i++) { c[i] = mix(c[i], sc[i], gl); c[i] = mix(c[i], i == 2 ? mix(240, 190, low) : sc[i], disc); }
            }
            if (sky.moon) {
                const float dx = x - mxx, dy = y - my, d = std::sqrt(dx * dx + dy * dy); const float gl = std::exp(-d / (h * 0.16f)) * 0.34f * mg; float disc = std::min(1.f, std::max(0.f, mr - d + .5f)); static const float mc[3] = { 238, 240, 246 };
                if (gl > .002f) for (int i = 0; i < 3; i++) c[i] = mix(c[i], 205, gl);
                if (disc > 0) {
                    float on = 1; if (!sky.classic) { const float u = (dx * ca - dy * sa) / mr, v = (dx * sa + dy * ca) / mr; on = std::max(0.f, std::min(1.f, (u - term * std::sqrt(std::max(0.f, 1 - v * v))) * mr * .8f + .5f)); }
                    const float a = disc * (on * (1 - .45f * D) + (1 - on) * .10f * (1 - D)); for (int i = 0; i < 3; i++) c[i] = mix(c[i], mc[i], a);
                }
            }
            for (int i = 0; i < 3; i++) c[i] = std::max(0.f, std::min(255.f, c[i] + dither));
            buf[(size_t)(m.t + y) * stride + m.l + x] = 0xFF000000u | ((int)c[0] << 16) | ((int)c[1] << 8) | (int)c[2];
        }
    }
    int stars = sky.stars > .02f ? (int)(w * (float)h / (7000 * S * S)) : 0;
    for (int i = 0; i < stars; i++) {
        int x = (int)(hash1(i * 3, seed + 9) * (w - 2)), y = (int)(hash1(i * 3 + 1, seed + 9) * h * 0.5f);
        float a = hash1(i * 3 + 2, seed + 9); a = a * a * 0.85f * (1 - y / (h * 0.5f)) * sky.stars;
        if (sky.moon && std::hypot(x - mxx, y - my) < mr * 1.6f) continue;
        int z = hash1(i * 3 + 2, seed + 9) > 0.73f && S >= 1 ? 2 : 1;
        for (int j = 0; j < z; j++) for (int q = 0; q < z; q++) { uint32_t& p = buf[(size_t)(m.t + y + j) * stride + m.l + x + q]; p = Canvas::blend(p, 225, 232, 255, a); }
    }
    auto warm = [&](float v, float k) { return mix(v, k, G * .55f); }; const float fr = cols[3][0], fg = cols[3][1], fb = cols[3][2], lr = warm(mix(200, 242, D), 255), lg = warm(mix(214, 247, D), 178), lb = warm(mix(238, 253, D), 150), lk = 1 + .3f * D;
    for (int L = 0; L < 2; L++) { // montagne con creste innevate
        float freq = (L ? 5.2f : 3.4f) / std::max((float)w, h * 1.25f), baseY = h * (L ? 0.68f : 0.58f), amp = h * (L ? 0.24f : 0.32f);
        float r = mix(L ? 54 : 84, L ? 96 : 130, D), g = mix(L ? 72 : 103, L ? 124 : 156, D), b = mix(L ? 112 : 148, L ? 168 : 194, D);
        for (int x = 0; x < w; x++) {
            float n = fbm(x * freq, seed + 20 + L * 7, 7), top = baseY - (n - 0.45f) * amp * 1.6f;
            float n2 = fbm((x + 3 * S) * freq, seed + 20 + L * 7, 7), sl = (n - n2) * amp / (3 * S);
            float snow = h * 0.055f * fbm(x * freq * 9, seed + 60 + L, 4) * 1.7f;
            for (int y = std::max(0, (int)top); y < h; y++) {
                float d = y - top, a = std::min(1.f, d + 1), k = std::max(0.f, 1 - d / std::max(1.f, snow));
                k = std::min(1.f, k * 2.2f) * (0.42f + 0.4f * std::max(-1.f, std::min(1.f, sl)));
                k = std::min(1.f, std::max(0.f, k) * lk);
                float fog = std::min(1.f, d / (h * 0.36f)) * 0.42f;
                uint32_t& p = buf[(size_t)(m.t + y) * stride + m.l + x];
                p = Canvas::blend(p, (int)mix(mix(r, lr, k), fr, fog), (int)mix(mix(g, lg, k), fg, fog), (int)mix(mix(b, lb, k), fb, fog), a);
            }
        }
    }
    for (int L = 0; L < 3; L++) { // tre file di abeti
        float gy = h * (0.80f + 0.075f * L), th = h * (0.075f + 0.045f * L);
        int cr = (int)mix(48 - 15.f * L, 112 - 34.f * L, D), cg = (int)mix(65 - 18.f * L, 142 - 32.f * L, D), cb = (int)mix(96 - 25.f * L, 156 - 42.f * L, D); const int tr = (int)mix(176, 238, D), tg = (int)mix(196, 245, D), tb = (int)mix(228, 251, D);
        auto ground = [&](float x) { return gy + (fbm(x * 3.f / w, seed + 80 + L, 3) - .45f) * h * 0.10f; };
        for (int x = 0; x < w; x++) for (int y = std::max(0, (int)ground((float)x)); y < h; y++)
            buf[(size_t)(m.t + y) * stride + m.l + x] = 0xFF000000u | (cr << 16) | (cg << 8) | cb;
        float x = -th * 0.3f; int i = 0;
        while (x < w + th) {
            float H = th * (0.55f + 0.75f * hash1(i, seed + 90 + L)), bx = x, by = ground(std::min((float)w, std::max(0.f, x))) + 3 * S;
            int tiers = 5 + (int)(hash1(i, seed + 95 + L) * 4);
            for (int y = std::max(0, (int)(by - H)); y < std::min(h, (int)by); y++) {
                float u = (y - (by - H)) / H, tt = u * tiers, ft = tt - std::floor(tt);
                float hw = H * 0.21f * (u * 0.8f + 0.05f) * (0.62f + 0.5f * ft);
                int xa = std::max(0, (int)(bx - hw)), xb = std::min(w - 1, (int)(bx + hw));
                for (int q = xa; q <= xb; q++) {
                    float e = std::fabs(q - bx) / std::max(1.f, hw);
                    float sn = ft < 0.38f && u > 0.05f ? (0.38f - ft) * (0.5f + 0.5f * e) * (q < bx ? 0.75f : 1.15f) : 0;
                    uint32_t& p = buf[(size_t)(m.t + y) * stride + m.l + q];
                    p = Canvas::blend(0xFF000000u | (cr << 16) | (cg << 8) | cb, tr, tg, tb, std::min(1.f, sn * (1.1f - 0.12f * L) * (1 + .6f * D)));
                }
            }
            x += H * (0.16f + 0.5f * hash1(i, seed + 99 + L) * hash1(i / 5, seed + 101 + L) * 2); i++;
        }
    }
}
