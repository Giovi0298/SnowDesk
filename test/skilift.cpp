// Impianti: seggiovie sui pendii lunghi, skilift su quelli corti, casette sempre visibili anche con molta neve.
#include "../src/sim.h"
#include <cstdio>
int main(int argc, char**) {
    const int W = 1920, H = 1080, FL = 1032; std::vector<uint32_t> bg(W * H), px, out; renderScene(bg.data(), W, { 0,0,W,H }, 1, 11);
    for (int y = FL; y < H; y++) for (int x = 0; x < W; x++) bg[y * W + x] = 0xFF1C1C1E;
    Canvas cv; cv.scene = bg; px = bg; cv.px = px.data(); cv.bg = bg.data(); cv.W = W; cv.H = H; int bad = 0;
    std::vector<IRect> ic = { {20,30,172,700},{500,300,652,520},{930,640,1006,730},{1240,350,1392,600},{1560,760,1636,850},{1750,40,1902,240} };   // esempio inventato
    for (int seed = 3; seed < 7; seed++) {
        World w; w.rng.s = seed * 7919; w.mons.push_back({ 0,0,W,FL }); Surf* f = w.add(true, 0, FL, std::vector<float>(W, 0.f)); f->maxH = 134; Surf* m = w.addMount(0, FL, W, 134, seed, 774);
        w.catAuto = false; w.planMount(*m, ic, 0); for (int i = 0; i < 60 * 12; i++) w.step(1 / 60.f);
        int nc = 0, nt = 0; float minC = 1e9f, maxT = 0; for (auto& l : w.lifts) { float len = std::fabs(l.xt - l.xb); if (l.tow) { nt++; maxT = std::max(maxT, len); } else { nc++; minC = std::min(minC, len); } }
        for (float snow : { 0.f, 25.f, 60.f, 110.f }) {                        // casette visibili: conta i pixel delle finestre illuminate
            w.cats.clear(); w.skiers.clear(); w.fl.clear(); for (float& h : m->h) h = snow; for (int i = 0; i < 180; i++) w.step(1 / 60.f);
            w.skiers.clear(); w.fl.clear(); cv.render(w); int hidden = 0;
            for (auto& l : w.lifts) for (int e = 0; e < 2; e++) {
                int o = e ? l.d : -l.d, cx = (int)((e ? l.xt : l.xb) + o * (l.tow ? 13 : 21)), n = 0, gy = (int)(FL - w.hutGround(l, *m, e)), hh = l.tow ? 19 : 25, wall = 0;
                for (int y = std::max(0, gy - hh); y < gy; y++) for (int x = std::max(0, cx - 16); x < std::min(W, cx + 16); x++) { uint32_t p = px[y * W + x] & 0xFFFFFF; n += p == 0xFFD98A; wall += p == (l.tow ? 0x2F5F6Eu : 0x6E3A33u); }
                if (n < (l.tow ? 12 : 40) || wall < (l.tow ? 60 : 180)) { hidden++; fprintf(stderr, "ERRORE casetta coperta: seme %d neve %.0f x %d finestra %d parete %d\n", seed, snow, cx, n, wall); }
            }
            bad += hidden; if (argc > 1 && seed < 6 && snow == 60) fwrite(px.data(), 4, W * H, stdout);
        }
        w.skiAmount = 2; for (float& h : m->h) h = 25; int tows = 0, tops = 0; std::vector<Skier> o;
        for (int i = 0; i < 60 * 60 * 15; i++) { o = w.skiers; w.step(1 / 60.f); if (o.size() == w.skiers.size()) for (size_t j = 0; j < o.size(); j++) { tows += o[j].st == Skier::QUEUE && w.skiers[j].st == Skier::RIDE && w.skiers[j].tow; tops += o[j].tow && o[j].st == Skier::RIDE && w.skiers[j].laps > o[j].laps; } }
        fprintf(stderr, "seme %d: seggiovie %d (min %.0f px), skilift %d (max %.0f px); in 15 minuti %d traini, %d arrivi\n", seed, nc, nc ? minC : 0, nt, maxT, tows, tops);
        if (nt && (tows < 5 || tops < 5)) { fprintf(stderr, "ERRORE skilift inutilizzato\n"); bad++; }
        w.towOn = false; w.planLifts(*m); for (int i = 0; i < 200; i++) w.step(1 / 60.f); for (auto& l : w.lifts) if (l.tow) { fprintf(stderr, "ERRORE skilift spento\n"); bad++; }
        if (argc > 1 && seed < 6) { w.towOn = true; w.planLifts(*m); for (int i = 0; i < 60 * 70; i++) w.step(1 / 60.f); cv.render(w); fwrite(px.data(), 4, W * H, stdout); }
        w.cats.clear(); w.skiers.clear(); w.lifts.clear(); w.fl.clear(); for (auto& p : w.surfs) { std::fill(p->h.begin(), p->h.end(), 0.f); if (p->mount) p->gone = true; } for (int i = 0; i < 900 && w.surfs.size() > 1; i++) w.stepMounts(1 / 60.f); cv.render(w); cv.restore();
        if (px != cv.scene) { fprintf(stderr, "ERRORE residui\n"); bad++; }
    }
    if (!bad) fprintf(stderr, "residui: nessuno\n");
    return bad;
}
