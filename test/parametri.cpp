// Prova dei parametri regolabili dalle impostazioni.
#include "../src/sim.h"
#include <cstdio>
static int bad = 0; static void check(bool ok, const char* s) { fprintf(stderr, "%s %s\n", ok ? "ok    " : "ERRORE", s); bad += !ok; }
int main() {
    World w; const int W = 1920, FL = 1032; w.mons.push_back({ 0,0,W,FL });
    Surf* f = w.add(true, 0, FL, std::vector<float>(W, 0.f)); f->maxH = 134; Surf* ic = w.add(false, 900, 200, std::vector<float>(48, 3.f)); ic->maxH = 24;
    Surf* m = w.addMount(0, FL, W, 134, 3, 10); w.planMount(*m, { {20,30,172,700},{500,300,652,520},{930,640,1006,730},{1240,350,1392,600},{1560,760,1636,850},{1750,40,1902,240} }, 0);
    auto run = [&](float sec) { for (int i = 0; i < sec * 30; i++) w.step(1 / 30.f); };
    auto cats = [&](float sec) { int n = 0; size_t p = w.cats.size(); for (int i = 0; i < sec * 30; i++) { w.step(1 / 30.f); if (w.cats.size() > p) n += (int)(w.cats.size() - p); p = w.cats.size(); } return n; };
    auto on = [&](bool mount) { int n = 0; for (auto& k : w.skiers) for (auto& p : w.surfs) n += p->id == k.floorId && p->mount == mount; return n; };
    int sm = 0, sf = 0; auto watch = [&](float sec) { sm = sf = 0; for (int i = 0; i < sec; i++) { run(1); sm += on(true); sf += on(false); } };
    w.iconSnow = false; run(120); check(ic->total() < 1, "neve sulle icone spenta"); w.iconSnow = true; run(60); check(ic->total() > 20, "neve sulle icone accesa");
    auto count = [&](bool tow) { int n = 0; for (auto& l : w.lifts) n += l.tow == tow; return n; }; auto plan = [&](bool a, bool b) { w.liftOn = a; w.towOn = b; w.planLifts(*m); run(4); };
    check(count(false) > 0 && count(true) > 0, "seggiovie e skilift presenti"); plan(false, true); check(!count(false) && count(true) > 0, "solo skilift"); plan(true, false); check(count(false) > 0 && !count(true), "solo seggiovie");
    plan(false, false); check(w.lifts.empty(), "nessun impianto"); plan(true, true); check(count(false) > 0 && count(true) > 0, "impianti riaccesi");
    w.skiMount = false; watch(120); check(sm == 0 && sf > 0, "sciatori solo sulla base"); w.skiMount = true; w.skiFloor = false; watch(120); check(sf == 0 && sm > 0, "sciatori solo sui monti");
    w.skiOn = false; run(5); check(w.skiers.empty(), "sciatori spenti"); w.skiOn = w.skiFloor = true;
    w.cats.clear(); w.catAuto = false; w.catEvery = 20; w.catMount = false; int n = cats(300); check(n >= 6 && n <= 12, "gatto a intervalli, solo sulla base");
    w.catEvery = 0; run(40); check(cats(300) == 0, "gatto solo a comando"); w.catMount = true; check(w.startCat() && w.cats.size() == 2, "gatto a comando su base e monti");
    w.catOn = false; run(1); check(w.cats.empty() && !w.startCat(), "gatto spento");
    float a = f->total(); w.intensity = 0; run(40); a = f->total(); run(60); check(w.fl.size() < 30 && f->total() < a + 200, "nevicata a zero");
    w.mouseSnow = false; float h = 0; for (int c = 500; c < 700; c++) h += f->h[c]; w.brush(500, FL - 4, 700, FL - 4, .1f); float h2 = 0; for (int c = 500; c < 700; c++) h2 += f->h[c]; check(h == h2, "mouse che non sposta la neve");
    fprintf(stderr, "residui: nessuno\n"); return bad;
}
