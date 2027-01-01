package io.github.giovi0298.snowdesk;

import android.content.Context;
import android.content.SharedPreferences;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;

/** Preferenze. I primi parametri sono nello stesso ordine di Host::NPARAM. */
final class Prefs {
    static final String[] ENGINE = { "snow", "wind", "iconSnow", "hold", "pointer", "mount", "height", "lift", "tow", "ski", "skiFloor", "skiMount", "skiAmount", "skiFall",
            "cat", "catFloor", "catMount", "catMode", "catHi", "catLo", "catEvery" };
    private static final int[] ENGINE_DEF = { 100, 100, 1, 100, 1, 1, 100, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 25, 10, 60 };
    static final String[] OTHER = { "doubleTap", "base", "own", "sky", "skyReal", "seed", "quality", "fps", "icons", "follow", "cols", "rows", "gridTop", "gridBottom", "gridSide", "iconSize", "shape", "page" };
    private static final int[] OTHER_DEF = { 1, 15, 0, 0, 0, 7, 1, 30, 0, 1, 4, 6, 6, 82, 4, 60, 0, 1 };
    static final String CELLS = "cells", CMD_CAT = "cmdCat", CMD_CLEAR = "cmdClear";

    // ---- posizione approssimativa (facoltativa): resta in un file escluso dai backup e non esce mai dal telefono
    private static File placeFile(Context c) { return new File(c.getNoBackupFilesDir(), "luogo"); }
    static void savePlace(Context c, double lat, double lon) { try (FileWriter w = new FileWriter(placeFile(c))) { w.write(Math.round(lat * 10) / 10.0 + "," + Math.round(lon * 10) / 10.0); } catch (IOException e) { /* si resta sul fuso orario */ } }
    static void forgetPlace(Context c) { placeFile(c).delete(); }
    /** Latitudine e longitudine arrotondate al decimo di grado, oppure null. */
    static double[] place(Context c) { try (BufferedReader r = new BufferedReader(new FileReader(placeFile(c)))) { String[] v = r.readLine().split(","); return new double[] { Double.parseDouble(v[0]), Double.parseDouble(v[1]) }; } catch (IOException | RuntimeException e) { return null; } }

    static SharedPreferences of(Context c) { return c.getSharedPreferences("snowdesk", Context.MODE_PRIVATE); }
    static int def(String k) {
        for (int i = 0; i < ENGINE.length; i++) if (ENGINE[i].equals(k)) return ENGINE_DEF[i];
        for (int i = 0; i < OTHER.length; i++) if (OTHER[i].equals(k)) return OTHER_DEF[i];
        return 0;
    }
    static int get(SharedPreferences p, String k) { return p.getInt(k, def(k)); }
    static int[] engine(SharedPreferences p) {
        int[] v = new int[ENGINE.length]; for (int i = 0; i < v.length; i++) v[i] = get(p, ENGINE[i]);
        if (get(p, "icons") == 0) v[2] = 0;
        return v;
    }
    static Set<String> cells(SharedPreferences p) { return new HashSet<>(p.getStringSet(CELLS, new HashSet<String>())); }

    /** Lato dell'icona e angoli in alto a sinistra delle icone segnate, per uno schermo w*h. */
    static final class Grid { float size; float[] xy; }
    static Grid grid(SharedPreferences p, float w, float h) {
        Grid g = new Grid(); int cols = get(p, "cols"), rows = get(p, "rows");
        float side = w * get(p, "gridSide") / 100f, top = h * get(p, "gridTop") / 100f, cw = (w - 2 * side) / cols, ch = Math.max(1, h * get(p, "gridBottom") / 100f - top) / rows;
        g.size = cw * get(p, "iconSize") / 100f; List<Float> l = new ArrayList<>();
        for (String s : cells(p)) {
            int k = s.indexOf(','), c = Integer.parseInt(s.substring(0, k)), r = Integer.parseInt(s.substring(k + 1)); if (c >= cols || r >= rows) continue;
            l.add(side + cw * (c + .5f) - g.size / 2); l.add(top + ch * r + (ch - g.size * 1.35f) / 2);
        }
        g.xy = new float[l.size()]; for (int i = 0; i < g.xy.length; i++) g.xy[i] = l.get(i);
        return g;
    }
    static String t(String it, String en) { return Locale.getDefault().getLanguage().equals("it") ? it : en; }
    private Prefs() {}
}
