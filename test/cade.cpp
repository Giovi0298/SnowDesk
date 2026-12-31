#include "../src/sim.h"
#include <cstdio>
#include <cstring>
int main() {
    const int W = 1280, H = 720, FL = H - 40; std::vector<uint32_t> bg(W * H), px, out; renderScene(bg.data(), W, { 0,0,W,H }, 1, 7);
    for (int y = FL; y < H; y++) for (int x = 0; x < W; x++) bg[y * W + x] = 0xFF1C2436;
    px = bg; World w; w.mons.push_back({ 0,0,W,FL }); Surf* f = w.add(true, 0, FL, std::vector<float>(W, 0.f)); f->maxH = 88; w.catAuto = false; w.skiOn = false;
    for (int i = 0; i < 300 * 60; i++) w.step(1 / 60.f);
    for (int i = 0; i < 300; i++) f->h[600 + i] += 42 * (.5f - .5f * cosf(i * 6.2832f / 300));
    w.skiOn = true; w.skiWait = 99; auto mk = [&](float x, int d, uint32_t j, float v) { Skier k{ f->id, d, x, v, v, 0, 1, 0, j, 0x4A6FB5, 0xF2B632, 0xE03A3A, d > 0 }; w.skiers.push_back(k); };
    mk(150, 1, 0xE8483F, 50); mk(95, 1, 0x35B5E5, 50); mk(1100, -1, 0x59C36A, 45);
    Canvas cv; cv.px = px.data(); cv.bg = bg.data(); cv.W = W; cv.H = H;
    float mx = 80, my = 500; int falls = 0, ups = 0; float amax = 0, amin = 0; std::vector<int> pr(3, 0);
    for (int n = 0; n < 60 * 32; n++) { float t = n / 60.f, tx = mx, ty = my;
        if (t > 2 && t < 2.5) { tx = 80 + (t - 2) * 700; ty = 640; } else if (t > 6.5 && t < 7) { tx = w.skiers[2].x + 60 - (t - 6.5f) * 500; ty = 640; } else if (t > 2.5 && t < 6.5) { tx = 1000; ty = 520; } else if (t >= 7) { tx = 1000; ty = 480; }
        float jump = std::hypot(tx - mx, ty - my), m = 25; float nx = jump > m ? mx + (tx - mx) * m / jump : tx, ny = jump > m ? my + (ty - my) * m / jump : ty;
        w.brush(mx, my, nx, ny, 1 / 60.f); mx = nx; my = ny;
        if (n == 60 * 9) { w.startCat(); } 
        w.step(1 / 60.f); cv.render(w);
        for (size_t i = 0; i < w.skiers.size() && i < 3; i++) { int s = w.skiers[i].st; if (s == 1 && pr[i] != 1) falls++; if (s == 0 && pr[i] == 3) ups++; pr[i] = s; }
        for (auto& c : w.cats) { amax = std::max(amax, c.ang); amin = std::min(amin, c.ang); }
        if (n % 2 == 0) { out = px; for (int y = 0; y < 18; y++) for (int x = 0; x <= y * 0.62f; x++) { int X = (int)mx + x, Y = (int)my + y; if (X < W && Y < H) out[Y * W + X] = (x == 0 || x >= y * 0.62f - 1 || y == 17) ? 0xFF000000 : 0xFFFFFFFF; } fwrite(out.data(), 4, W * H, stdout); } }
    cv.restore(); fprintf(stderr, "cadute %d rialzati %d; inclinazione gatto %.0f..%.0f gradi; residui: %s\n", falls, ups, amin * 57.3, amax * 57.3, px == bg ? "nessuno" : "SI");
}
