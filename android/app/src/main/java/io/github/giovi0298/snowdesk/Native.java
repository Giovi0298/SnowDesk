package io.github.giovi0298.snowdesk;

import android.view.Surface;

/** Il motore in C++ (src/host.h). */
final class Native {
    static { System.loadLibrary("snowdesk"); }
    static native long create();
    static native void destroy(long p);
    static native void surface(long p, Surface s);
    static native void resize(long p, int w, int h, int floorY, float scale, int seed, int[] image);
    static native void params(long p, int[] v);
    static native void icons(long p, float[] xy, int size, int shape, boolean plan);
    static native void shift(long p, float dx, float dt);
    static native void swipe(long p, float x0, float y0, float x1, float y1, float dt);
    static native void tap(long p, float x, float y);
    static native void sky(long p, int mode, double lat, double lon);
    static native float daylight(long p);
    static native void cat(long p);
    static native void clear(long p);
    static native void settle(long p);
    static native void advance(long p, float seconds);
    static native boolean frame(long p, float dt);
    private Native() {}
}
