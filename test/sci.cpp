#include "../src/sim.h"
#include <cstdio>
#include <cstring>
int main() {
    const int W = 1280, H = 720, FL = H - 40; std::vector<uint32_t> bg(W * H), px; renderScene(bg.data(), W, { 0,0,W,H }, 1, 7);
    for (int y = FL; y < H; y++) for (int x = 0; x < W; x++) bg[y * W + x] = 0xFF1C2436;
    px = bg;
    for (int in = 0; in < 3; in++) for (int th = 0; th < 3; th++) for (int wd = 1280; wd <= 3840; wd += 2560) { if (th == 2 || in == 0) continue;
        const float I[] = { .45f, 1, 2.6f }, T[][2] = { {15,6},{25,10},{45,18} };
        World w; w.intensity = I[in]; w.catHi = T[th][0]; w.catLo = T[th][1]; w.mons.push_back({ 0,0,wd,1040 }); Surf* f = w.add(true, 0, 1040, std::vector<float>(wd, 0.f)); f->maxH = 135;
        int cyc = 0, pass = 0; float mx = 0, mn = 99, first = 0; bool g = false, c = false; size_t ms = 0;
        for (int i = 0; i < 3600 * 30; i++) { w.step(1 / 30.f); float a = f->total() / wd; if (f->groom && !g) { if (!cyc++) first = i / 1800.f; } if (!w.cats.empty() && !c) pass++; g = f->groom; c = !w.cats.empty(); if (cyc) { mx = std::max(mx, a); mn = std::min(mn, a); } ms = std::max(ms, w.skiers.size()); }
        fprintf(stderr, "neve %.2f soglia %g/%g largh %d: primo %.1f min, cicli/1h %d, passaggi per ciclo %.1f, livello %.1f-%.1f, sciatori max %zu\n", I[in], T[th][0], T[th][1], wd, first, cyc, pass / (float)std::max(1, cyc), mn, mx, ms);
    }
    World w; w.mons.push_back({ 0,0,W,FL }); Surf* f = w.add(true, 0, FL, std::vector<float>(W, 0.f)); f->maxH = 88;
    while (!f->groom) w.step(1 / 60.f);
    for (int i = 0; i < 130; i++) f->h[700 + i] += 24 * sinf(i * 3.1416f / 130);
    w.skiers.clear(); w.addSkiers(*f);
    Canvas cv; cv.px = px.data(); cv.bg = bg.data(); cv.W = W; cv.H = H;
    for (int n = 0; n < 60 * 50; n++) { w.step(1 / 60.f); cv.render(w); if (n % 2 == 0) fwrite(px.data(), 4, W * H, stdout); }
    cv.restore(); fprintf(stderr, "residui: %s\n", px == bg ? "nessuno" : "SI");
}
