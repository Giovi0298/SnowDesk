package io.github.giovi0298.snowdesk;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.MotionEvent;
import android.view.View;
import java.util.HashSet;
import java.util.Set;

/** Sagoma del telefono: si toccano le caselle dove c'e' un'icona. Sotto si puo' mettere uno screenshot per allineare. */
final class GridEditor extends View {
    private final SharedPreferences prefs; private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG); private final float d; private final float ratio; Bitmap shot;

    GridEditor(Context c, SharedPreferences p, float ratio) { super(c); prefs = p; this.ratio = ratio; d = getResources().getDisplayMetrics().density; setContentDescription(Prefs.t("Griglia delle icone: tocca le caselle occupate", "Icon grid: tap the occupied cells")); }
    @Override protected void onMeasure(int ws, int hs) { int w = Math.min(MeasureSpec.getSize(ws), (int) (300 * d)); setMeasuredDimension(w, (int) (w * ratio)); }

    @Override protected void onDraw(Canvas c) {
        final float w = getWidth(), h = getHeight(); final RectF all = new RectF(0, 0, w, h);
        paint.setStyle(Paint.Style.FILL); paint.setColor(0xFF111A2E); c.drawRoundRect(all, 14 * d, 14 * d, paint);
        if (shot != null) { paint.setAlpha(255); c.drawBitmap(shot, null, all, paint); c.drawColor(0x55081020); }
        final int cols = Prefs.get(prefs, "cols"), rows = Prefs.get(prefs, "rows"); final float side = w * Prefs.get(prefs, "gridSide") / 100f, top = h * Prefs.get(prefs, "gridTop") / 100f, bot = h * Prefs.get(prefs, "gridBottom") / 100f, cw = (w - 2 * side) / cols, ch = (bot - top) / rows;
        paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(d); paint.setColor(0x88A3B3D1);
        for (int r = 0; r < rows; r++) for (int k = 0; k < cols; k++) c.drawRect(side + k * cw, top + r * ch, side + (k + 1) * cw, top + (r + 1) * ch, paint);
        final Prefs.Grid g = Prefs.grid(prefs, w, h); final int shape = Prefs.get(prefs, "shape"); final float rad = g.size * (shape == 1 ? .5f : shape == 0 ? .28f : .08f);
        for (int i = 0; i < g.xy.length; i += 2) {
            RectF q = new RectF(g.xy[i], g.xy[i + 1], g.xy[i] + g.size, g.xy[i + 1] + g.size); paint.setStyle(Paint.Style.FILL); paint.setColor(shot != null ? 0x665AB0F5 : 0xFF5AB0F5); c.drawRoundRect(q, rad, rad, paint);
            paint.setColor(0xFFFFFFFF); c.drawRoundRect(new RectF(q.left + g.size * .12f, q.top - g.size * .1f, q.right - g.size * .12f, q.top + g.size * .06f), g.size * .08f, g.size * .08f, paint);
        }
        final float fy = h * (1 - Prefs.get(prefs, "base") / 100f); paint.setColor(0xCCE9F1FC); c.drawRect(0, fy - 1.5f * d, w, fy + 1.5f * d, paint);
    }
    @Override public boolean onTouchEvent(MotionEvent e) {
        if (e.getAction() == MotionEvent.ACTION_DOWN) return true;
        if (e.getAction() != MotionEvent.ACTION_UP) return super.onTouchEvent(e);
        final float w = getWidth(), h = getHeight(), side = w * Prefs.get(prefs, "gridSide") / 100f, top = h * Prefs.get(prefs, "gridTop") / 100f, bot = h * Prefs.get(prefs, "gridBottom") / 100f;
        final int c = (int) Math.floor((e.getX() - side) / ((w - 2 * side) / Prefs.get(prefs, "cols"))), r = (int) Math.floor((e.getY() - top) / ((bot - top) / Prefs.get(prefs, "rows")));
        if (c < 0 || r < 0 || c >= Prefs.get(prefs, "cols") || r >= Prefs.get(prefs, "rows")) return true;
        Set<String> s = new HashSet<>(Prefs.cells(prefs)); String k = c + "," + r; if (!s.remove(k)) s.add(k); prefs.edit().putStringSet(Prefs.CELLS, s).apply(); performClick(); invalidate(); return true;
    }
    @Override public boolean performClick() { return super.performClick(); }
}
