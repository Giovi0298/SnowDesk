#include "../src/sim.h"
#include <cstdio>
#include <cstring>
#include <chrono>
int main() {
    const int W = 1920, H = 1080, FL = 1032; std::vector<uint32_t> bg(W * H), px, out; renderScene(bg.data(), W, { 0,0,W,H }, 1, 7);
    for (int y = FL; y < H; y++) for (int x = 0; x < W; x++) bg[y * W + x] = 0xFF1C1C1E;
    Canvas cv; cv.scene = bg; px = bg; World w; w.mons.push_back({ 0,0,W,FL });
    Surf* f = w.add(true, 0, FL, std::vector<float>(W, 0.f)); f->maxH = 134;
    auto T0 = std::chrono::steady_clock::now(); Surf* m = w.addMount(0, FL, W, 134, 7, 774); fprintf(stderr, "texture %.0f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count());
    // disposizione di esempio (centro x, alto y): colonna a sinistra, gruppetto in alto, isola a destra
    std::vector<std::pair<int, int>> ic = { {1700,60},{1776,60} };
    for (int c = 0; c < 2; c++) for (int r = 0; r < 8 - 2 * c; r++) ic.push_back({ 50 + 76 * c, 20 + 100 * r });
    for (int c = 0; c < 3; c++) ic.push_back({ 620 + 76 * c, 320 });
    for (int c = 0; c < 4; c++) for (int r = 0; r < 3 - c % 2; r++) ic.push_back({ 1120 + 76 * c, 420 + 100 * r });
    std::vector<Surf*> is; for (auto& p : ic) { std::vector<float> b(48, 3.f); is.push_back(w.add(false, p.first - 24.f, p.second, b)); is.back()->maxH = 24; }
    auto plan = [&] { std::vector<IRect> b; for (auto s : is) b.push_back({ (int)s->x - 14, (int)s->y, (int)s->x + 62, (int)s->y + 88 }); w.planMount(*m, b, 0); };
    plan(); m->base = m->target; m->rev++;
    int bad = 0; for (auto s : is) for (int c = 0; c < 48; c++) { int x = (int)s->x + c; if (s->y + 88 < FL - 60 && FL + m->target[x] < s->y + 88) bad++; } float ms = 0; for (int c = 1; c < W; c++) ms = std::max(ms, std::fabs(m->target[c] - m->target[c - 1]));
    fprintf(stderr, "colonne di montagna sopra le icone: %d, pendenza max %.2f\n", bad, ms);
    cv.px = px.data(); cv.bg = bg.data(); cv.W = W; cv.H = H;
    for (int i = 0; i < 60 * 60 * 5; i++) { w.step(1 / 60.f); }
    fprintf(stderr, "dopo 5 min: neve fondo %.1f, montagna %.1f, icona %.0f\n", f->total() / W, m->total() / W, is[1]->total());
    int seenM = 0, seenF = 0; double tr = 0; int nf = 0; auto run = [&](float sec, int moveIcon) {
        for (int n = 0; n < sec * 60; n++) {
            if (moveIcon >= 0) { float u = std::min(1.f, n / 60.f / 3); is[moveIcon]->x = 1676 + (900 - 1676) * u; is[moveIcon]->y = 60 + 700 * u; if (n % 9 == 0) plan(); }
            w.step(1 / 60.f); auto a = std::chrono::steady_clock::now(); cv.render(w); tr += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); nf++;
            for (auto& c : w.cats) { if (c.floorId == m->id) seenM++; else seenF++; }
            if (n % 2) continue;
            out = px; for (auto s : is) for (int y = 3; y < 48; y++) for (int c = 2; c < 46; c++) { int X = (int)s->x + c, Y = (int)s->y + y; if (X >= 0 && X < W && Y >= 0 && Y < H) out[Y * W + X] = 0xFF000000 | (s->id * 2654435761u >> 8 & 0x7F7F7F) + 0x404040; }
            for (auto s : is) for (int l = 0; l < 2; l++) for (int c = -4; c < 52; c++) for (int y = 0; y < 5; y++) { int X = (int)s->x + c, Y = (int)s->y + 56 + l * 14 + y; if (X >= 0 && X < W && Y < H && (c + 4) % 9 < 7) out[Y * W + X] = 0xFFD8DCE4; }
            fwrite(out.data(), 4, W * H, stdout);
        } };
    int rides = 0, tops = 0, queue = 0; std::vector<int> prev;
    for (auto& p : w.surfs) if (p->mount) { w.addSkiers(*p); w.addSkiers(*p); }
    for (int i = 0; i < 60 * 60 * 20; i++) { size_t b = w.skiers.size(); std::vector<std::pair<int, int>> o; for (auto& k : w.skiers) o.push_back({ k.st, k.laps }); w.step(1 / 60.f); if (w.skiers.size() == b) for (size_t j = 0; j < b; j++) { rides += o[j].first == Skier::QUEUE && w.skiers[j].st == Skier::RIDE; tops += w.skiers[j].laps > o[j].second; } int q = 0; for (auto& k : w.skiers) q += k.st == Skier::QUEUE; queue = std::max(queue, q); }
    for (auto& l : w.lifts) fprintf(stderr, "seggiovia da %.0f a %.0f, seggiolini %d, piloni %d\n", l.xb, l.xt, l.chairs, l.towers);
    fprintf(stderr, "in 20 minuti: %d salite, %d arrivi in cima, coda massima %d\n", rides, tops, queue);
    if (rides < 10 || tops < 10) fprintf(stderr, "ERRORE seggiovia\n");
    run(24, -1); fprintf(stderr, "disegno a regime %.1f ms\n", tr / nf); tr = nf = 0; run(6, 0); run(5, -1); size_t nl = w.lifts.size(); m->gone = true; run(4, -1);
    fprintf(stderr, "dopo lo spostamento: %zu seggiovie; senza montagna: %zu\n", nl, w.lifts.size());
    w.cats.clear(); w.skiers.clear(); w.lifts.clear(); w.fl.clear(); for (auto& p : w.surfs) std::fill(p->h.begin(), p->h.end(), 0.f); cv.render(w); cv.restore(); fprintf(stderr, "residui: %s\n", px == cv.scene ? "nessuno" : "SI");
}
