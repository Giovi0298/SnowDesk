// cielo.h - sole, luna e colori del cielo. Notte fissa, giorno fisso oppure l'ora vera:
// posizioni calcolate con formule astronomiche semplificate (errore sotto mezzo grado), senza internet.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <functional>
#include <thread>
#include <vector>

struct Sky {
    float day = 0;                      // 0 notte, 1 giorno pieno: luce su monti, alberi e roccia
    float glow = 0;                     // alba e tramonto
    float stars = 1;
    bool classic = true;                // la notte originale: luna piena in un punto scelto dal paesaggio
    bool sun = false, moon = true;
    float sx = .7f, sy = .7f, mx = .7f, my = .766f;     // x: frazione della larghezza; y: 0 orizzonte, 1 in alto
    float lit = 1, limb = 0;            // parte illuminata della luna e direzione della luce (radianti, y in alto)
    float col[4][3] = { { 9, 15, 36 }, { 23, 38, 74 }, { 62, 84, 128 }, { 126, 138, 172 } };    // dallo zenit all'orizzonte
};

namespace cielo {
inline double rad(double d) { return d * 0.017453292519943295; }
inline double deg(double r) { return r * 57.29577951308232; }
struct Body { double alt, az; };        // gradi; azimut da nord verso est
struct Now { Body sun, moon; double lit; };

inline Body horizon(double ra, double dec, double d, double lat, double lon) {
    const double H = rad(280.46061837 + 360.98564736629 * d + lon) - ra, f = rad(lat);
    return { deg(std::asin(std::sin(f) * std::sin(dec) + std::cos(f) * std::cos(dec) * std::cos(H))), std::fmod(deg(std::atan2(std::sin(H), std::cos(H) * std::sin(f) - std::tan(dec) * std::cos(f))) + 540, 360) };
}
inline Now at(double unix_, double lat, double lon) {
    const double d = unix_ / 86400 + 2440587.5 - 2451545.0, T = d / 36525, e = rad(23.439 - 3.6e-7 * d), g = rad(357.529 + 0.98560028 * d);
    const double L = rad(280.459 + 0.98564736 * d + 1.915 * std::sin(g) + 0.020 * std::sin(2 * g));
    auto s = [&](double a, double b) { return std::sin(rad(a + b * T)); };
    const double l = rad(218.32 + 481267.881 * T + 6.29 * s(135.0, 477198.87) - 1.27 * s(259.3, -413335.36) + 0.66 * s(235.7, 890534.22) + 0.21 * s(269.9, 954397.74) - 0.19 * s(357.5, 35999.05) - 0.11 * s(186.5, 966404.03));
    const double b = rad(5.13 * s(93.3, 483202.02) + 0.28 * s(228.2, 960400.89) - 0.28 * s(318.3, 6003.15) - 0.17 * s(217.6, -407332.21));
    Now n; n.sun = horizon(std::atan2(std::cos(e) * std::sin(L), std::cos(L)), std::asin(std::sin(e) * std::sin(L)), d, lat, lon);
    n.moon = horizon(std::atan2(std::sin(l) * std::cos(e) - std::tan(b) * std::sin(e), std::cos(l)), std::asin(std::sin(b) * std::cos(e) + std::cos(b) * std::sin(e) * std::sin(l)), d, lat, lon);
    n.moon.alt -= 0.95 * std::cos(rad(n.moon.alt));                     // parallasse
    n.lit = (1 - std::cos(b) * std::cos(l - L)) / 2; return n;
}
// Senza una posizione vera: longitudine dal fuso orario, latitudine media dell'emisfero (dedotto dall'ora legale).
inline void guess(double& lat, double& lon) {
    const time_t t = time(nullptr); struct tm now = *localtime(&t);
    auto off = [&](int month) { struct tm a = {}; a.tm_year = now.tm_year; a.tm_mon = month; a.tm_mday = 10; a.tm_hour = 12; a.tm_isdst = -1; const time_t u = mktime(&a); struct tm g = *gmtime(&u); g.tm_isdst = 0; struct tm l = *localtime(&u); l.tm_isdst = 0; return difftime(mktime(&l), mktime(&g)) / 3600; };
    const double jan = off(0), jul = off(6); lon = std::min(jan, jul) * 15; lat = jan > jul ? -35 : 45;
}
inline float smooth(float a, float b, float x) { x = std::max(0.f, std::min(1.f, (x - a) / (b - a))); return x * x * (3 - 2 * x); }
// Guardando il cielo verso sud: est a sinistra, ovest a destra. Nell'emisfero australe si guarda a nord, e si scambiano.
inline void place(const Body& b, bool south, float& x, float& y) {
    const double a = south ? std::fmod(b.az + 180, 360) - 180 : b.az - 180; x = (float)std::max(.05, std::min(.95, .5 + a / 250)); y = (float)std::min(1.0, std::sin(rad(std::max(-90.0, b.alt))) / std::sin(rad(68)));
}
inline void colors(Sky& s, float alt) {
    static const float A[4] = { -13, -5, 2, 14 };
    static const float P[4][4][3] = { { { 9, 15, 36 }, { 23, 38, 74 }, { 62, 84, 128 }, { 126, 138, 172 } }, { { 20, 29, 66 }, { 55, 64, 118 }, { 146, 110, 144 }, { 226, 158, 138 } },
        { { 54, 92, 158 }, { 114, 146, 194 }, { 212, 178, 170 }, { 250, 204, 160 } }, { { 44, 104, 184 }, { 88, 148, 212 }, { 142, 188, 228 }, { 192, 216, 236 } } };
    int k = alt < A[1] ? 0 : alt < A[2] ? 1 : 2; const float t = smooth(A[k], A[k + 1], alt);
    for (int i = 0; i < 4; i++) for (int c = 0; c < 3; c++) s.col[i][c] = P[k][i][c] + (P[k + 1][i][c] - P[k][i][c]) * t;
    s.day = smooth(-9, 9, alt); s.glow = smooth(-10, -2, alt) * (1 - smooth(3, 13, alt)); s.stars = 1 - smooth(-12, -4, alt);
}
inline Sky night() { return Sky(); }
inline Sky noon() { Sky s; s.classic = false; s.moon = false; s.sun = true; s.sx = .74f; s.sy = .78f; colors(s, 40); return s; }
inline Sky real(double unix_, double lat, double lon) {
    const Now n = at(unix_, lat, lon); Sky s; s.classic = false; const bool south = lat < 0; colors(s, (float)n.sun.alt); place(n.sun, south, s.sx, s.sy); place(n.moon, south, s.mx, s.my);
    s.sun = n.sun.alt > -3; s.moon = n.moon.alt > -3; s.lit = (float)n.lit;
    s.limb = (float)std::atan2(n.sun.alt - n.moon.alt, std::remainder(n.sun.az - n.moon.az, 360) * std::cos(rad(n.moon.alt))); return s;
}
}

// Decide quando il cielo va ridisegnato.
struct SkyClock {
    static constexpr double NOWHERE = 999;              // posizione sconosciuta (non NaN: con -ffast-math il confronto non funziona)
    enum { NIGHT, DAY, TIME }; int mode = NIGHT; double lat = NOWHERE, lon = NOWHERE, shift = 0;       // shift: secondi, per le prove
    Sky shown; double last = 0; bool force = false;     // last: ora vera dell'ultimo controllo, cosi' dopo una pausa si aggiorna subito
    Sky now() const {
        if (mode == NIGHT) return cielo::night();
        if (mode == DAY) return cielo::noon();
        double a = lat, o = lon; if (std::fabs(a) > 90 || std::fabs(o) > 360) cielo::guess(a, o);
        return cielo::real((double)time(nullptr) + shift, a, o);
    }
    void set(int m, double a, double o) { if (m != mode || a != lat || o != lon) { mode = m; lat = a; lon = o; force = true; } }
    bool due(int w, int h, Sky& out) {
        const double t = (double)time(nullptr) + shift; if (!force && (mode != TIME || std::fabs(t - last) < 30)) return false;
        last = t; out = now(); const Sky& a = shown; float c = 0; for (int i = 0; i < 4; i++) for (int k = 0; k < 3; k++) c = std::max(c, std::fabs(out.col[i][k] - a.col[i][k]));
        auto moved = [&](bool on, bool was, float x, float y, float u, float v) { return on != was || (on && std::hypot((x - u) * w, (y - v) * h * .5f) > 2.5f); };
        if (!force && c < 2 && !moved(out.sun, a.sun, out.sx, out.sy, a.sx, a.sy) && !moved(out.moon, a.moon, out.mx, out.my, a.mx, a.my)) return false;
        force = false; shown = out; return true;
    }
};

// Dipinge il paesaggio su un altro thread: l'animazione non si ferma.
struct SkyPainter {
    std::thread th; std::atomic<int> state{ 0 }; std::vector<uint32_t> out; Sky sky; int tag = 0;
    bool busy() const { return state != 0; }
    void start(const Sky& s, int tag_, std::function<std::vector<uint32_t>(const Sky&)> f) { if (th.joinable()) th.join(); sky = s; tag = tag_; state = 1; th = std::thread([this, f] { out = f(sky); state = 2; }); }
    bool take() { if (state != 2) return false; th.join(); state = 0; return true; }
    void cancel() { if (th.joinable()) th.join(); state = 0; }
    ~SkyPainter() { cancel(); }
};
