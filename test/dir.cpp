#include "../src/sim.h"
#include <cstdio>
#include <map>
#include <string>
int main() { for (int seed = 1; seed < 4; seed++) { World w; w.rng.s = seed * 2654435761u | 1; const int W = 1920, FL = 1032; w.mons.push_back({ 0,0,W,FL });
    Surf* f = w.add(true, 0, FL, std::vector<float>(W, 0.f)); f->maxH = 134; Surf* m = w.addMount(0, FL, W, 134, seed, 10);
    std::vector<IRect> b = { {12,20,164,820},{582,320,810,410},{1082,420,1386,710},{1662,60,1814,150} }; w.planMount(*m, b, 0);
    size_t pc = 0; std::map<int, int> cat, ski, exits, first; int both = 0, any = 0; std::string seq, sk;
    std::map<int, int> last; size_t ls = 0; std::vector<Skier> prev;
    for (int i = 0; i < 3600 * 30; i++) { static float wb; wb = w.skiWait; w.step(1 / 30.f); if (w.skiWait > wb) { int d0 = m->skiDir; static int n0; if (!i) n0 = 0; int nn = 0; for (auto& k : w.skiers) if (k.floorId == m->id && std::fabs(k.dir > 0 ? k.x + 25 : k.x - W - 25) < 2) nn++; if (nn) sk += d0 > 0 ? '>' : '<'; }
        for (auto& c : w.cats) { int k = c.floorId == m->id; if (c.run < 6) { static float lt[2]; if (i / 30.f - lt[k] < 1 && i / 30.f >= lt[k]) continue; lt[k] = i / 30.f; cat[k * 10 + (c.dir > 0)]++; last[k] = c.dir; if (k) seq += c.dir > 0 ? '>' : '<'; } }
        static int run_, worst; if (!i) run_ = worst = 0; int r = 0, l = 0; for (auto& k : w.skiers) if (k.floorId == m->id) (k.dir > 0 ? r : l)++; run_ = (r && !l) ? run_ + 1 : (l && !r) ? run_ + 1 : 0; if (run_ > worst) worst = run_; if (i == 3600 * 30 - 1) printf("max %d s con un solo verso; ", worst / 30); if (r + l) { any++; both += r && l; ski[1] += r; ski[0] += l; } }
    printf("sciatori %s\n", sk.substr(0, 60).c_str()); printf("seme %d: gatto montagna > %d < %d  (%s) | sciatori montagna: tempo > %d%%, due versi insieme %d%%\n", seed, cat[11], cat[10], seq.substr(0, 24).c_str(), 100 * ski[1] / std::max(1, ski[0] + ski[1]), 100 * both / std::max(1, any)); } }
