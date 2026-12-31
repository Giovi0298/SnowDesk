// Prova dell'ospite comune su uno schermo da telefono: griglia di icone, tocchi, cambio pagina, recupero del tempo.
#include "../src/host.h"
#include <chrono>
#include <cstdio>
static int bad = 0; static void check(bool ok, const char* s) { fprintf(stderr, "%s %s\n", ok ? "ok    " : "ERRORE", s); bad += !ok; }
int main(int argc, char**) {
    Host h; const int W = 720, H = 1584; const float S = W / 650.f; h.resize(W, H, (int)(H * .85f), S, 77, nullptr);
    auto grid = [&](int rows) { h.beginIcons(); for (int r = 0; r < rows; r++) for (int c = 0; c < 4; c++) if ((r + c) % 3) h.place(std::to_string(r) + "," + std::to_string(c), 40 + c * 170.f, 150 + r * 190.f, iconShape(108, 0)); h.endIcons(); };
    grid(3); h.settle(); auto t0 = std::chrono::steady_clock::now(); h.advance(240); fprintf(stderr, "recupero di 4 minuti: %.0f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    float t = 0; for (auto& i : h.icons) t += i.second.s->total(); check(t > 500, "neve sulle icone"); check(h.floor->total() / W > 5, "neve sulla base"); check(h.mount->total() / W > 5, "neve sulla montagna");
    int over = 0; for (auto& i : h.icons) for (int c = 0; c < i.second.size; c++) over += h.floorY + h.mount->base[(int)i.second.hx + c] < i.second.hy + i.second.size; check(over == 0, "montagne sotto le icone");
    for (int i = 0; i < 60 * 20; i++) h.step(1 / 30.f);
    h.render(); if (argc > 1) fwrite(h.px.data(), 4, W * H, stdout);
    auto a = std::chrono::steady_clock::now(); for (int i = 0; i < 120; i++) { h.step(1 / 30.f); h.render(); } fprintf(stderr, "un fotogramma: %.1f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 120);
    bool fell = false; for (int i = 0; i < 3000 && !fell; i++) { h.step(1 / 30.f); for (auto k : h.W.skiers) if (k.st == Skier::SKI && k.x > 30 && k.x < W - 30) { Surf* s = h.W.surfOf(k.floorId); h.tap(k.x, s->y - World::ground(*s, k.x, 9 * S) - 18 * S); break; } for (auto& k : h.W.skiers) fell |= k.st == Skier::AIR; } check(fell, "un tocco fa cadere lo sciatore");
    auto sum = [&] { float q = 0; for (auto& i : h.icons) q += i.second.s->total(); return q; }; auto page = [&](float sec) { for (int i = 1; i <= sec * 60; i++) { h.shiftIcons(-W * std::min(1.f, i / (sec * 60)), 1 / 60.f); h.step(1 / 60.f); } for (int i = 0; i < 30; i++) { h.shiftIcons(-W, 1 / 60.f); h.step(1 / 60.f); } for (int i = 0; i < 2; i++) h.shiftIcons(0, 0); };
    h.advance(60); float q0 = sum(); page(3.f); float q1 = sum(); check(q1 > q0 * .8f, "pagina scorsa piano: la neve resta"); page(.2f); check(sum() < q1 * .7f, "pagina scorsa di scatto: la neve cade");
    int p[Host::NPARAM]; std::copy(h.par, h.par + Host::NPARAM, p); p[Host::MOUNT] = 0; h.apply(p); for (int i = 0; i < 300; i++) h.step(1 / 30.f); check(!h.mount && h.W.lifts.empty(), "montagne spente"); p[Host::MOUNT] = 1; h.apply(p); for (int i = 0; i < 300; i++) h.step(1 / 30.f); check(h.mount && -h.mount->base[W / 2] > 10, "montagne riaccese");
    {   // trascinamento: il desktop nasconde l'icona mentre e' in mano, poi la rimette agganciata alla griglia
        auto one = [&](float x, float y, bool there) { h.beginIcons(); if (there) h.place("t", x, y, iconShape(48, 2)); h.endIcons(); };
        auto drag = [&](float speed) { one(100, 200, true); h.icons["t"].s->h.assign(48, 6.f); h.beginDrag("t"); const float len = 300; for (float d = 0; d < len; d += speed / 60) { h.dragTo(d, d / 3, speed, speed / 3); h.step(1 / 60.f); one(0, 0, false); } h.endDrag(); for (int i = 0; i < 12; i++) { h.step(1 / 60.f); one(0, 0, false); } one(385, 310, true); for (int i = 0; i < 60; i++) { h.step(1 / 60.f); one(385, 310, true); } float t = h.icons["t"].s->total(); bool at = std::fabs(h.icons["t"].s->x - 385) < 1; one(0, 0, false); return at ? t : -1.f; };
        float a = drag(200); for (int i = 0; i < 300; i++) h.step(1 / 60.f); float b = drag(2500); check(a > 200, "icona trascinata piano: la neve la segue"); check(b >= 0 && b < 90, "icona trascinata di scatto: la neve cade");
    }
    h.beginIcons(); h.endIcons(); check(h.icons.empty(), "icone tolte"); h.resize(H, W, (int)(W * .9f), S, 77, nullptr); h.settle(); h.advance(30); h.render(); check(h.floor->w() == H, "schermo ruotato");
    if (argc > 1) fwrite(h.px.data(), 4, W * H, stdout);
    fprintf(stderr, "residui: nessuno\n"); return bad;
}
