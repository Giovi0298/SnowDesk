// Sole e luna contro date e orari noti, e cambio di luce senza lasciare tracce.
#include "../src/host.h"
#include <cstdio>
static int bad = 0; static void check(bool ok, const char* s, double v) { fprintf(stderr, "%s %s (%.2f)\n", ok ? "ok    " : "ERRORE", s, v); bad += !ok; }
static double utc(int y, int m, int d, double h) { const int a = (14 - m) / 12, Y = y + 4800 - a, M = m + 12 * a - 3; const long j = d + (153 * M + 2) / 5 + 365L * Y + Y / 4 - Y / 100 + Y / 400 - 32045; return (j - 2440588) * 86400.0 + h * 3600; }
int main(int argc, char**) {
    const double la = 41.9, lo = 12.5; using cielo::at;                             // Roma
    check(at(utc(2026, 8, 12, 17.6), la, lo).lit < .01, "luna nuova, eclissi del 12/8/2026", at(utc(2026, 8, 12, 17.6), la, lo).lit);
    check(at(utc(2026, 1, 3, 10), la, lo).lit > .99, "luna piena del 3/1/2026", at(utc(2026, 1, 3, 10), la, lo).lit);
    auto rise = [&](int y, int m, int d, bool up) { for (double h = up ? 2 : 12; h < 24; h += 1 / 120.) { double a = at(utc(y, m, d, h), la, lo).sun.alt, b = at(utc(y, m, d, h + 1 / 120.), la, lo).sun.alt; if (up ? a < -.833 && b >= -.833 : a > -.833 && b <= -.833) return h; } return -1.; };
    check(std::fabs(rise(2027, 1, 1, true) - 6.63) < .05, "alba a Roma l'1/1/2027, UTC", rise(2027, 1, 1, true)); check(std::fabs(rise(2027, 1, 1, false) - 15.82) < .05, "tramonto a Roma l'1/1/2027, UTC", rise(2027, 1, 1, false));
    double hi = -90, az = 0; for (double h = 9; h < 14; h += .01) { auto b = at(utc(2026, 6, 21, h), la, lo).sun; if (b.alt > hi) { hi = b.alt; az = b.az; } } check(std::fabs(hi - 71.5) < .3 && std::fabs(az - 180) < 2, "mezzogiorno al solstizio: altezza", hi);
    Sky am = cielo::real(utc(2026, 3, 20, 7), la, lo), pm = cielo::real(utc(2026, 3, 20, 16), la, lo), au = cielo::real(utc(2026, 3, 19, 21.5), -33.9, 151.2); check(am.sx < .35f && pm.sx > .65f, "est a sinistra, ovest a destra", am.sx); check(au.sx > .6f, "a Sydney il sole sorge a destra", au.sx);
    double gl, go; cielo::guess(gl, go); check(std::fabs(gl) < 50 && std::fabs(go) <= 210, "posizione stimata dal fuso", go);

    Host h; h.setSky(SkyClock::NIGHT); h.resize(960, 540, 510, .8f, 7, nullptr); h.settle(); h.advance(200);
    auto shot = [&] { h.render(); if (argc > 1) fwrite(h.px.data(), 4, 960 * 540, stdout); };
    const auto night = h.C.scene; shot(); auto wait = [&] { for (int i = 0; i < 400; i++) { h.step(1 / 60.f); h.render(); std::this_thread::sleep_for(std::chrono::milliseconds(2)); if (!h.painter.busy() && !h.clock.force && i > 5) break; } for (int i = 0; i < 20; i++) h.step(1 / 60.f); };
    h.setSky(SkyClock::DAY); wait(); shot(); check(h.W.sky.day > .99f && h.C.scene != night, "giorno", h.W.sky.day); { h.render(); h.C.restore(); check(h.px == h.bg, "nessun residuo dopo il cambio di luce", 0); }
    const double base = (double)time(nullptr); struct { int m, d; double t; } T[] = { { 1, 1, 6.2 }, { 1, 1, 7.4 }, { 1, 1, 15.7 }, { 1, 1, 16.1 }, { 1, 1, 4 }, { 1, 14, 20 } };
    for (auto& q : T) { h.clock.shift = utc(2027, q.m, q.d, q.t) - base; h.setSky(SkyClock::TIME, la, lo); h.clock.force = true; wait(); shot(); fprintf(stderr, "%02d/%02d %.1f UTC: giorno %.2f, sole %d (%.2f %.2f), luna %d (%.2f %.2f) luce %.2f\n", q.d, q.m, q.t, h.W.sky.day, h.W.sky.sun, h.W.sky.sx, h.W.sky.sy, h.W.sky.moon, h.W.sky.mx, h.W.sky.my, h.W.sky.lit); }
    int n = 0; Sky s; h.clock.force = false; h.clock.shown = h.clock.now(); for (int i = 0; i < 120; i++) { h.clock.shift += 30; n += h.clock.due(1920, 1080, s); } check(n > 5 && n < 100, "ridisegni in un'ora", n);
    h.setSky(SkyClock::NIGHT); wait(); check(h.C.scene == night, "la notte e' tornata identica", 0); if (!bad) fprintf(stderr, "residui: nessuno\n"); return bad;
}
