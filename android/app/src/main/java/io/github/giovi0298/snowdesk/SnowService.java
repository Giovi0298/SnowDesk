package io.github.giovi0298.snowdesk;

import android.app.WallpaperColors;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.PowerManager;
import android.os.SystemClock;
import android.service.wallpaper.WallpaperService;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import java.io.File;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/** Lo sfondo animato. Il motore vive su un thread solo suo e si ferma quando lo sfondo non si vede. */
public class SnowService extends WallpaperService {
    static final String IMAGE = "sfondo.jpg";
    private HandlerThread thread;
    private Handler snow;

    @Override public void onCreate() { super.onCreate(); thread = new HandlerThread("snow"); thread.start(); snow = new Handler(thread.getLooper()); }
    @Override public void onDestroy() { super.onDestroy(); thread.quitSafely(); }
    @Override public Engine onCreateEngine() { return new SnowEngine(); }

    private final class SnowEngine extends Engine implements SharedPreferences.OnSharedPreferenceChangeListener {
        private SharedPreferences prefs;
        // usati solo dal thread della neve
        private long p, last, hiddenAt, next; private int w, h, sw, sh; private float scale = 1, offX, offNow, offStep, lastShift = Float.NaN; private boolean ready, running;
        private int cmdCat, cmdClear;
        // usati solo dal thread principale
        private float tx, ty, tapX, tapY; private long tt, tapT, tapUp; private boolean moved;

        private volatile boolean day;

        private final Runnable tick = new Runnable() {
            private void notifyDay() { if (Build.VERSION.SDK_INT >= 27) notifyColorsChanged(); }
            @Override public void run() {
            if (!running || !ready) return;
            long now = SystemClock.uptimeMillis(); float dt = Math.min(.05f, Math.max(.001f, (now - last) / 1000f)); last = now;
            offNow += (offX - offNow) * Math.min(1f, dt * 25); if (Math.abs(offX - offNow) < .0005f) offNow = offX;
            float s = shiftPx(); if (s != lastShift || s != 0) { Native.shift(p, s, dt); lastShift = s; }
            Native.frame(p, dt);
            boolean d = Native.daylight(p) > .5f; if (d != day && Build.VERSION.SDK_INT >= 27) { day = d; new Handler(getMainLooper()).post(this::notifyDay); }
            int fps = Prefs.get(prefs, "fps"); if (saving()) fps = 20;
            next = Math.max(now + 4, next + 1000 / fps); if (next > now + 200) next = now + 33;
            snow.postAtTime(this, next);
        } };

        @Override public void onCreate(SurfaceHolder holder) {
            super.onCreate(holder); setTouchEventsEnabled(true); prefs = Prefs.of(SnowService.this);
            cmdCat = prefs.getInt(Prefs.CMD_CAT, 0); cmdClear = prefs.getInt(Prefs.CMD_CLEAR, 0); prefs.registerOnSharedPreferenceChangeListener(this);
            snow.post(() -> { p = Native.create(); Native.params(p, Prefs.engine(prefs)); sky(); });
        }
        @Override public void onDestroy() {
            prefs.unregisterOnSharedPreferenceChangeListener(this);
            snow.post(() -> { running = ready = false; snow.removeCallbacks(tick); Native.destroy(p); p = 0; }); super.onDestroy();
        }
        @Override public void onSurfaceChanged(SurfaceHolder holder, int format, int width, int height) {
            super.onSurfaceChanged(holder, format, width, height); final Surface s = holder.getSurface();
            snow.post(() -> { if (p == 0 || !s.isValid()) return; Native.surface(p, s); if (sw != width || sh != height || !ready) { sw = width; sh = height; build(true); } go(); });
        }
        @Override public void onSurfaceDestroyed(SurfaceHolder holder) {
            // la superficie va lasciata prima che il sistema la distrugga
            final CountDownLatch done = new CountDownLatch(1);
            snow.postAtFrontOfQueue(() -> { ready = false; snow.removeCallbacks(tick); if (p != 0) Native.surface(p, null); done.countDown(); });
            try { done.await(1, TimeUnit.SECONDS); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
            super.onSurfaceDestroyed(holder);
        }
        @Override public void onVisibilityChanged(boolean visible) {
            snow.post(() -> {
                if (visible == running) return;
                running = visible; long now = SystemClock.elapsedRealtime();
                if (!visible) { hiddenAt = now; snow.removeCallbacks(tick); return; }
                // a schermo coperto non si calcola nulla: al ritorno si recupera la neve caduta intanto (fino a due minuti)
                if (ready && hiddenAt > 0) Native.advance(p, Math.min(120f, (now - hiddenAt) / 1000f));
                go();
            });
        }
        private void sky() { double[] q = Prefs.get(prefs, "skyReal") == 1 ? Prefs.place(SnowService.this) : null; Native.sky(p, Prefs.get(prefs, "sky"), q == null ? Double.NaN : q[0], q == null ? Double.NaN : q[1]); }
        private void go() { snow.removeCallbacks(tick); last = SystemClock.uptimeMillis(); next = last; if (running && ready) snow.post(tick); }
        private boolean saving() { PowerManager m = (PowerManager) getSystemService(POWER_SERVICE); return m != null && m.isPowerSaveMode(); }

        private void build(boolean fresh) {
            if (p == 0 || sw < 1 || sh < 1) return;
            int[] q = { 540, 720, 1080 }; int shortSide = Math.min(sw, sh), want = Math.min(shortSide, q[Math.max(0, Math.min(2, Prefs.get(prefs, "quality")))]);
            scale = want / (float) shortSide; w = Math.max(1, Math.round(sw * scale)); h = Math.max(1, Math.round(sh * scale));
            Native.resize(p, w, h, Math.round(h * (1 - Prefs.get(prefs, "base") / 100f)), want / 650f, Prefs.get(prefs, "seed"), Prefs.get(prefs, "own") == 1 ? image() : null);
            placeIcons(); if (fresh) { Native.settle(p); Native.advance(p, isPreview() ? 200 : 120); }
            ready = true; lastShift = Float.NaN;
        }
        private void placeIcons() {
            if (Prefs.get(prefs, "icons") == 0) { Native.icons(p, new float[0], 1, 0, false); return; }
            Prefs.Grid g = Prefs.grid(prefs, w, h); Native.icons(p, g.xy, Math.max(4, Math.round(g.size)), Prefs.get(prefs, "shape"), Prefs.get(prefs, "follow") == 1);
        }
        /** Di quanto sono spostate le icone rispetto alla pagina scelta. */
        private float shiftPx() { return offStep > 0 && offStep <= 1 ? -((offNow / offStep) - (Prefs.get(prefs, "page") - 1)) * w : 0; }

        private int[] image() {
            try {
                File f = new File(getFilesDir(), IMAGE); BitmapFactory.Options o = new BitmapFactory.Options(); o.inJustDecodeBounds = true; BitmapFactory.decodeFile(f.getPath(), o);
                o.inSampleSize = Math.max(1, Math.min(o.outWidth / w, o.outHeight / h)); o.inJustDecodeBounds = false; Bitmap b = BitmapFactory.decodeFile(f.getPath(), o); if (b == null) return null;
                float k = Math.max(w / (float) b.getWidth(), h / (float) b.getHeight()), bw = b.getWidth() * k, bh = b.getHeight() * k;
                Bitmap d = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888); new Canvas(d).drawBitmap(b, null, new RectF((w - bw) / 2, (h - bh) / 2, (w + bw) / 2, (h + bh) / 2), new Paint(Paint.FILTER_BITMAP_FLAG));
                int[] v = new int[w * h]; d.getPixels(v, 0, w, 0, 0, w, h); b.recycle(); d.recycle(); return v;
            } catch (RuntimeException | OutOfMemoryError e) { return null; }
        }

        @Override public void onSharedPreferenceChanged(SharedPreferences sp, String key) {
            snow.post(() -> {
                if (p == 0) return;
                int c = sp.getInt(Prefs.CMD_CAT, 0), l = sp.getInt(Prefs.CMD_CLEAR, 0);
                if (c != cmdCat) { cmdCat = c; Native.cat(p); } if (l != cmdClear) { cmdClear = l; Native.clear(p); }
                if (key == null || key.startsWith("cmd")) return;
                Native.params(p, Prefs.engine(prefs)); sky(); if (!ready) return;
                if (key.equals("base") || key.equals("own") || key.equals("seed") || key.equals("quality") || key.equals("image")) build(true);
                else if (key.equals(Prefs.CELLS) || java.util.Arrays.asList(Prefs.OTHER).contains(key)) { placeIcons(); lastShift = Float.NaN; }
            });
        }

        @Override public void onOffsetsChanged(float x, float y, float xStep, float yStep, int px, int py) { snow.post(() -> { offX = x; if (offStep != xStep) { offStep = xStep; offNow = x; } }); }

        @Override public void onTouchEvent(MotionEvent e) {
            final float x = e.getX(), y = e.getY(); final long t = e.getEventTime(); final float slop = 12 * getResources().getDisplayMetrics().density;
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN: tx = tapX = x; ty = tapY = y; tt = tapT = t; moved = false; break;
                case MotionEvent.ACTION_MOVE: {
                    if (Math.hypot(x - tapX, y - tapY) > slop) moved = true;
                    final float ax = tx, ay = ty, dt = Math.max(.004f, (t - tt) / 1000f); tx = x; ty = y; tt = t; snow.post(() -> { if (ready) Native.swipe(p, ax * scale, ay * scale, x * scale, y * scale, dt); }); break; }
                case MotionEvent.ACTION_UP:
                    if (!moved && t - tapT < 350) {
                        final boolean twice = t - tapUp < 350 && Prefs.get(prefs, "doubleTap") == 1; tapUp = twice ? 0 : t;
                        snow.post(() -> { if (!ready) return; Native.tap(p, x * scale, y * scale); if (twice) Native.cat(p); });
                    }
                    break;
                default: break;
            }
        }
        @Override public WallpaperColors onComputeColors() {
            return Build.VERSION.SDK_INT >= 27 ? new WallpaperColors(Color.valueOf(day ? 0xFF5E93C8 : 0xFF1D2F57), Color.valueOf(0xFF5AB0F5), Color.valueOf(0xFFDCE8F8)) : null;
        }
    }
}
