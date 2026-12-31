// gatto.h - il gatto delle nevi: disegno vettoriale (nessuna immagine esterna) e fotogrammi.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

struct CatSprite {
    static constexpr float UW = 150, UH = 72;   // misure in unita' (= pixel a 96 dpi), y verso l'alto
    static constexpr int FR = 6;                // fotogrammi dei cingoli
    float S = 0; int w = 0, h = 0;
    std::vector<uint32_t> px[FR];               // ARGB non premoltiplicato, muso a destra

    struct P { float x, y; };
    static constexpr int SS = 4;
    std::vector<uint32_t> hi; int HW = 0, HH = 0;

    void poly(const std::vector<P>& p, uint32_t rgb, float a = 1) {
        float k = S * SS, y0 = 1e9f, y1 = -1e9f; std::vector<P> q;
        for (auto v : p) { P t{ v.x * k, HH - v.y * k }; q.push_back(t); y0 = std::min(y0, t.y); y1 = std::max(y1, t.y); }
        std::vector<float> xs;
        for (int y = std::max(0, (int)y0); y < std::min(HH, (int)y1 + 1); y++) {
            float yc = y + .5f; xs.clear();
            for (size_t i = 0, j = q.size() - 1; i < q.size(); j = i++)
                if ((q[i].y > yc) != (q[j].y > yc)) xs.push_back(q[i].x + (yc - q[i].y) * (q[j].x - q[i].x) / (q[j].y - q[i].y));
            std::sort(xs.begin(), xs.end());
            for (size_t i = 0; i + 1 < xs.size(); i += 2)
                for (int x = std::max(0, (int)std::ceil(xs[i] - .5f)); x < std::min(HW, (int)std::ceil(xs[i + 1] - .5f)); x++) {
                    uint32_t& d = hi[(size_t)y * HW + x];
                    if (a >= 1 || !(d >> 24)) { d = ((uint32_t)(a * 255) << 24) | rgb; continue; }
                    auto m = [&](int s) { int o = (d >> s) & 255, n = (rgb >> s) & 255; return (uint32_t)(o + (n - o) * a) << s; };
                    d = (d & 0xFF000000u) | m(16) | m(8) | m(0);
                }
        }
    }
    void box(float x0, float y0, float x1, float y1, uint32_t c, float a = 1) { poly({ {x0,y0},{x1,y0},{x1,y1},{x0,y1} }, c, a); }
    void disc(float x, float y, float r, uint32_t c, float a = 1) {
        std::vector<P> p; for (int i = 0; i < 28; i++) p.push_back({ x + r * std::cos(i * .2244f), y + r * std::sin(i * .2244f) }); poly(p, c, a);
    }
    void line(float x0, float y0, float x1, float y1, float t, uint32_t c) {
        float dx = x1 - x0, dy = y1 - y0, l = std::max(.001f, std::hypot(dx, dy)); dx *= t / 2 / l; dy *= t / 2 / l;
        poly({ {x0 - dy, y0 + dx},{x1 - dy, y1 + dx},{x1 + dy, y1 - dx},{x0 + dy, y0 - dx} }, c); disc(x0, y0, t / 2, c); disc(x1, y1, t / 2, c);
    }

    void draw(float phase) {
        const uint32_t RED = 0xD81F2A, REDL = 0xF04A4C, REDD = 0x9C1220, BLK = 0x17191F, GRY = 0x3A3F4A, STL = 0x8A93A3, GLS = 0x27405A, GLL = 0x7FB0CC;
        // fresa posteriore e braccio
        line(24, 17, 11, 9, 2.6f, GRY); line(22, 24, 12, 11, 1.6f, STL);
        poly({ {3,4},{5,10},{15,11},{18,6},{16,2},{6,2} }, BLK); box(6, 7.5f, 15, 9, GRY);
        poly({ {0,.5f},{4,5},{7,3},{4,0} }, 0x2A2D35);
        // cingolo: percorso a capsula con pattini che scorrono
        const float xl = 31, xr = 98, r = 8, cy = 8.6f, ln = xr - xl, per = 2 * ln + 6.2832f * r, st = per / 34;
        poly({ {xl,cy - r},{xr,cy - r},{xr,cy + r},{xl,cy + r} }, 0x0F1116); disc(xl, cy, r, 0x0F1116); disc(xr, cy, r, 0x0F1116);
        for (int i = 0; i < 34; i++) {
            float d = std::fmod((i + phase) * st, per), x, y, nx, ny;
            if (d < ln) { x = xr - d; y = cy - r; nx = 0; ny = -1; }
            else if (d < ln + 3.1416f * r) { float a = (d - ln) / r; nx = -std::sin(a); ny = -std::cos(a); x = xl + nx * r; y = cy + ny * r; }
            else if (d < 2 * ln + 3.1416f * r) { x = xl + d - ln - 3.1416f * r; y = cy + r; nx = 0; ny = 1; }
            else { float a = (d - 2 * ln - 3.1416f * r) / r; nx = std::sin(a); ny = std::cos(a); x = xr + nx * r; y = cy + ny * r; }
            line(x - nx * 1.2f, y - ny * 1.2f, x + nx * .5f, y + ny * .5f, 1.5f, STL);
        }
        for (int i = 0; i < 5; i++) {
            float x = xl + 1 + i * (ln - 2) / 4, a = -phase * st / 6 ; disc(x, cy, 5.6f, GRY); disc(x, cy, 4, 0x5B6270); disc(x, cy, 1.5f, BLK);
            for (int k = 0; k < 3; k++) { float b = a + k * 2.0944f; disc(x + 2.7f * std::cos(b), cy + 2.7f * std::sin(b), .7f, BLK); }
        }
        // telaio e pianale posteriore
        poly({ {20,17},{112,17},{114,21},{110,25},{20,25} }, REDD); box(20, 22.5f, 111, 25, RED);
        box(18, 25, 60, 27, GRY);
        poly({ {30,27},{58,27},{58,40},{34,40},{30,37} }, 0x2A2E37); for (int i = 0; i < 5; i++) box(34, 29 + i * 2.1f, 54, 30 + i * 2.1f, 0x4A505D);
        // tubi del roll-bar sul pianale
        line(21, 27, 21, 36, 1.5f, STL); line(21, 36, 25, 42, 1.5f, STL); line(25, 42, 31, 42, 1.5f, STL); line(31, 42, 35, 27, 1.5f, STL); line(21, 33, 33, 33, 1.1f, STL);
        line(56, 38, 56, 49, 2.4f, GRY); line(56, 49, 54, 51, 2.2f, GRY); // scarico
        // cabina
        poly({ {59,24},{59,57},{63,61},{91,61},{95,58},{105,36},{113,33},{115,27},{113,21},{59,21} }, RED);
        poly({ {59,57},{63,61},{91,61},{95,58},{95.5f,56.5f},{59,56.5f} }, REDL);
        poly({ {59,21},{113,21},{114,24},{59,24} }, REDD);
        poly({ {92.5f,55.5f},{95,55.5f},{104,36},{92.5f,36} }, GLS); poly({ {94,53},{95.2f,53},{101,40.5f},{98,40.5f} }, GLL, .55f); // parabrezza
        poly({ {74,55},{90,55},{90,31},{79,31},{74,36} }, GLS); poly({ {77,53},{82,53},{77,41},{76,41} }, GLL, .5f);           // porta
        poly({ {62,55},{71.5f,55},{71.5f,38},{62,38} }, GLS); poly({ {64,53},{67,53},{64,45} }, GLL, .5f);
        poly({ {80,33},{86,33},{86,42},{84,45},{81,45},{80,42} }, 0x10141C); disc(83, 48, 2.5f, 0xD9A98A); poly({ {80.2f,48.5f},{85.8f,48.5f},{85,51.5f},{81,51.5f} }, 0xF2C230); // pilota
        line(86, 40, 89, 38, 1, 0x10141C);
        line(73, 29, 73, 55.5f, .7f, REDD); line(91.3f, 25, 91.3f, 55.5f, .7f, REDD); box(75, 27.5f, 78, 28.6f, BLK);
        poly({ {60,31},{72,31},{70,33.5f},{60,33.5f} }, 0xF3F5F8); poly({ {93,29},{108,29},{106,31.5f},{93,31.5f} }, 0xF3F5F8); // fascia bianca
        // specchio, fari sul tetto, lampeggiante
        line(95, 55, 101, 55, .9f, BLK); poly({ {100,47},{102.6f,47},{102.6f,56},{100,56} }, BLK);
        box(66, 61, 94, 62.4f, BLK); for (int i = 0; i < 4; i++) { disc(73 + i * 6.5f, 64, 2.2f, BLK); disc(73.6f + i * 6.5f, 64, 1.5f, 0xFFF3C4); }
        box(62.5f, 61, 67.5f, 62.6f, BLK); poly({ {63,62.6f},{67,62.6f},{66.4f,67},{63.6f,67} }, 0xF08A1C);
        disc(111, 29.8f, 2.4f, BLK); disc(111.6f, 29.8f, 1.7f, 0xFFF6D2);
        // bracci e lama: scorcio di tre quarti, con griglia in alto
        line(104, 17, 122, 11, 3, GRY); line(108, 23, 123, 17, 1.8f, STL);
        poly({ {119,1},{118,21},{122,24},{124,24},{124,1} }, 0x2B2F38);
        poly({ {124,0},{122.5f,8},{123.5f,18},{143,16},{141.5f,7},{146,0} }, BLK);
        poly({ {123.5f,18},{124,24.5f},{144,22},{143,16} }, GRY);
        for (int i = 0; i < 6; i++) for (int j = 0; j < 2; j++) box(125.5f + i * 3.1f, 18.8f + j * 2.5f - i * .32f, 127.4f + i * 3.1f, 20.4f + j * 2.5f - i * .32f, 0xAEB9CA);
        line(133, 1, 133, 22.5f, .8f, 0x4A505D); poly({ {124,0},{123.6f,1.8f},{145.2f,1.8f},{146,0} }, STL);
    }
    void build(float s) {
        if (s == S) return;
        S = s; w = (int)std::ceil(UW * S); h = (int)std::ceil(UH * S); HW = w * SS; HH = h * SS;
        for (int f = 0; f < FR; f++) {
            hi.assign((size_t)HW * HH, 0); draw((float)f / FR); px[f].assign((size_t)w * h, 0);
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                uint32_t a = 0, r = 0, g = 0, b = 0;
                for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) { uint32_t c = hi[(size_t)(y * SS + j) * HW + x * SS + i], t = c >> 24; a += t; r += ((c >> 16) & 255) * t; g += ((c >> 8) & 255) * t; b += (c & 255) * t; }
                if (a) px[f][(size_t)y * w + x] = ((a / (SS * SS)) << 24) | ((r / a) << 16) | ((g / a) << 8) | (b / a);
            }
        }
        hi.clear(); hi.shrink_to_fit();
    }
};
