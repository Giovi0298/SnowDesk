#include "../src/sim.h"
#include <cstdio>
#include <cstring>
int main(int c, char** v) {
    const int W = 1280, H = 720, FL = H - 40; std::vector<uint32_t> bg(W * H), px, out; renderScene(bg.data(), W, { 0,0,W,H }, 1, 7);
    for (int y = FL; y < H; y++) for (int x = 0; x < W; x++) bg[y * W + x] = 0xFF1C2436; px = bg;
    World w; w.mons.push_back({ 0,0,W,FL }); Surf* f = w.add(true, 0, FL, std::vector<float>(W, 0.f)); f->maxH = 94;
    w.catAuto = false; auto avg = [&] { return f->total() / W; };
    for (int i = 0; i < 300 * 60; i++) w.step(1 / 60.f);
    for (int i = 0; i < 60; i++) f->h[600 + i] += 26 * sinf(i * 3.1416f / 60);   // un mucchio da spianare
    Canvas cv; cv.px = px.data(); cv.bg = bg.data(); cv.W = W; cv.H = H;
    for (int p = 0; p < 2; p++) {
        float a = avg(); w.startCat(); int n = 0;
        while (!w.cats.empty()) { w.step(1 / 60.f); cv.render(w); if (n++ % 2 == 0) fwrite(px.data(), 4, W * H, stdout); }
        fprintf(stderr, "passaggio %d: %.1f s, neve media %.2f -> %.2f\n", p, n / 60.f, a, avg());
    }
    cv.restore(); fprintf(stderr, "residui sullo sfondo: %s\n", px == bg ? "nessuno" : "SI");
    // regime: tre ore con passaggi automatici
    w.catAuto = true; int st = 0; bool on = false; for (int i = 0; i < 3 * 3600 * 60; i++) { w.step(1 / 60.f); if (!w.cats.empty() && !on) st++; on = !w.cats.empty(); if (i % (1800 * 60) == 0) fprintf(stderr, "min %d: %.1f px\n", i / 3600, avg()); }
    fprintf(stderr, "passaggi in 3 ore: %d (uno ogni %.0f s)\n", st, 10800.f / st);
}
