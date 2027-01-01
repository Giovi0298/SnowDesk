// Ponte fra lo sfondo animato di Android e il motore. Tutte le chiamate arrivano dallo stesso thread.
#include <android/native_window_jni.h>
#include <jni.h>
#include "host.h"

struct App { Host h; ANativeWindow* win = nullptr; };
#define F(ret, name) extern "C" JNIEXPORT ret JNICALL Java_io_github_giovi0298_snowdesk_Native_##name
static App* A(jlong p) { return reinterpret_cast<App*>(p); }

F(jlong, create)(JNIEnv*, jclass) { return reinterpret_cast<jlong>(new App()); }
F(void, destroy)(JNIEnv*, jclass, jlong p) { if (A(p)->win) ANativeWindow_release(A(p)->win); delete A(p); }
F(void, surface)(JNIEnv* e, jclass, jlong p, jobject s) {
    if (A(p)->win) ANativeWindow_release(A(p)->win);
    A(p)->win = s ? ANativeWindow_fromSurface(e, s) : nullptr;
}
F(void, resize)(JNIEnv* e, jclass, jlong p, jint w, jint h, jint floorY, jfloat S, jint seed, jintArray img) {
    std::vector<uint32_t> c;
    if (img && e->GetArrayLength(img) == w * h) { c.resize((size_t)w * h); e->GetIntArrayRegion(img, 0, w * h, reinterpret_cast<jint*>(c.data())); }
    A(p)->h.W.brushR = 22;                                 // il dito e' piu' largo del mouse
    A(p)->h.resize(w, h, floorY, S, (uint32_t)seed, c.empty() ? nullptr : c.data());
}
F(void, params)(JNIEnv* e, jclass, jlong p, jintArray v) { int b[Host::NPARAM]; if (e->GetArrayLength(v) != Host::NPARAM) return; e->GetIntArrayRegion(v, 0, Host::NPARAM, b); A(p)->h.apply(b); }
// xy: coppie x,y dell'angolo in alto a sinistra di ogni icona
F(void, icons)(JNIEnv* e, jclass, jlong p, jfloatArray xy, jint size, jint shape, jboolean plan) {
    Host& h = A(p)->h; const int n = e->GetArrayLength(xy) / 2; std::vector<float> v(n * 2); e->GetFloatArrayRegion(xy, 0, n * 2, v.data());
    h.beginIcons(); for (int i = 0; i < n; i++) h.place(std::to_string((int)v[i * 2]) + "," + std::to_string((int)v[i * 2 + 1]), v[i * 2], v[i * 2 + 1], iconShape(size, shape), plan); h.endIcons();
}
F(void, shift)(JNIEnv*, jclass, jlong p, jfloat dx, jfloat dt) { A(p)->h.shiftIcons(dx, dt); }
F(void, swipe)(JNIEnv*, jclass, jlong p, jfloat x0, jfloat y0, jfloat x1, jfloat y1, jfloat dt) { A(p)->h.W.brush(x0, y0, x1, y1, dt); }
F(void, tap)(JNIEnv*, jclass, jlong p, jfloat x, jfloat y) { A(p)->h.tap(x, y); }
// lat e lon 999 se non si conoscono
F(void, sky)(JNIEnv*, jclass, jlong p, jint mode, jdouble lat, jdouble lon) { A(p)->h.setSky(mode, lat, lon); }
F(jfloat, daylight)(JNIEnv*, jclass, jlong p) { return A(p)->h.W.sky.day; }
F(void, cat)(JNIEnv*, jclass, jlong p) { A(p)->h.W.startCat(); }
F(void, clear)(JNIEnv*, jclass, jlong p) { A(p)->h.clearSnow(); }
F(void, settle)(JNIEnv*, jclass, jlong p) { A(p)->h.settle(); }
F(void, advance)(JNIEnv*, jclass, jlong p, jfloat sec) { A(p)->h.advance(sec); }
F(jboolean, frame)(JNIEnv*, jclass, jlong p, jfloat dt) {
    Host& h = A(p)->h; ANativeWindow* win = A(p)->win; if (!win || !h.w) return JNI_FALSE;
    h.step(dt); h.render();
    // si disegna a risoluzione ridotta: ingrandisce il compositore, quasi gratis
    if (ANativeWindow_setBuffersGeometry(win, h.w, h.h, WINDOW_FORMAT_RGBX_8888)) return JNI_FALSE;
    ANativeWindow_Buffer b; if (ANativeWindow_lock(win, &b, nullptr)) return JNI_FALSE;
    const int w = std::min(b.width, h.w), hh = std::min(b.height, h.h);
    for (int y = 0; y < hh; y++) {
        const uint32_t* s = h.px.data() + (size_t)y * h.w; uint32_t* d = static_cast<uint32_t*>(b.bits) + (size_t)y * b.stride;
        for (int x = 0; x < w; x++) { uint32_t c = s[x]; d[x] = 0xFF000000u | (c & 0xFF00u) | ((c >> 16) & 0xFF) | ((c & 0xFF) << 16); }
    }
    return ANativeWindow_unlockAndPost(win) == 0;
}
