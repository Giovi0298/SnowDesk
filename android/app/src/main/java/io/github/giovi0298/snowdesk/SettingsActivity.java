package io.github.giovi0298.snowdesk;

import static io.github.giovi0298.snowdesk.Prefs.t;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.app.WallpaperInfo;
import android.app.WallpaperManager;
import android.content.ComponentName;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.content.res.ColorStateList;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.location.Location;
import android.location.LocationListener;
import android.location.LocationManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.text.InputFilter;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;

/** Impostazioni: stesse voci della versione Windows, piu' quelle che servono a un telefono. */
@SuppressWarnings("deprecation")
public class SettingsActivity extends Activity {
    private interface Why { String get(); }          // null = attiva; altrimenti il motivo per cui e' spenta
    private interface Fmt { String get(int v); }
    private static final int BG = 0xFF111A2E, CARD = 0xFF1B2740, TXT = 0xFFF1F5FD, DIM = 0xFFA3B3D1, ACC = 0xFF5AB0F5, BTN = 0xFF2F6FAE;
    private static final int PICK_IMAGE = 1, PICK_SHOT = 2, PICK_PLACE = 3;
    private SharedPreferences p; private float d; private LinearLayout col; private final List<Runnable> refresh = new ArrayList<>(); private GridEditor grid; private TextView status; private boolean problem;

    private int v(String k) { return Prefs.get(p, k); }
    private void set(String k, int x) { p.edit().putInt(k, x).apply(); if (k.equals("skyReal")) { if (x == 1) locate(true); else Prefs.forgetPlace(this); } update(); }
    private void update() { for (Runnable r : refresh) r.run(); if (grid != null) grid.invalidate(); }
    private int dp(float x) { return Math.round(x * d); }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b); p = Prefs.of(this); d = getResources().getDisplayMetrics().density;
        ScrollView sv = new ScrollView(this); sv.setBackgroundColor(BG); sv.setClipToPadding(false); col = new LinearLayout(this); col.setOrientation(LinearLayout.VERTICAL); col.setPadding(dp(16), dp(12), dp(16), dp(32)); sv.addView(col); setContentView(sv);
        sv.setOnApplyWindowInsetsListener((w, i) -> { w.setPadding(i.getSystemWindowInsetLeft(), i.getSystemWindowInsetTop(), i.getSystemWindowInsetRight(), i.getSystemWindowInsetBottom()); return i; });
        TextView h = text("❄ SnowDesk", 28, TXT, true); h.setPadding(dp(4), dp(8), 0, dp(4)); col.addView(h); status = text("", 14, DIM, false); status.setPadding(dp(4), 0, 0, dp(10)); col.addView(status);
        button(null, null, null, t("Imposta come sfondo", "Set as wallpaper"), this::choose, null, true);

        final Why mount = () -> v("mount") == 1 ? null : t("Servono le montagne", "Needs mountains"), ski = () -> v("ski") == 1 ? null : t("Servono gli sciatori", "Needs skiers"), cat = () -> v("cat") == 1 ? null : t("Serve il gatto delle nevi", "Needs the snowcat"), icons = () -> v("icons") == 1 ? null : t("Serve la neve sulle icone", "Needs snow on icons");
        final Fmt pct = x -> x == 0 ? t("Niente", "None") : x + "%", px = x -> x + " px", num = x -> "" + x, secs = x -> x < 60 ? x + " s" : x / 60 + " min" + (x % 60 > 0 ? " " + x % 60 + " s" : "");

        section(t("Neve", "Snow"));
        slider("snow", t("Nevicata", "Snowfall"), t("Da niente a bufera", "From none to blizzard"), 0, 300, 5, pct, null, 0);
        slider("wind", t("Vento", "Wind"), t("Quanto spinge i fiocchi", "How hard it pushes the flakes"), 0, 300, 10, pct, () -> v("snow") > 0 ? null : t("Serve la nevicata", "Needs snowfall"), 1);
        toggle("pointer", t("Il dito sposta la neve", "Your finger moves the snow"), t("Scorri sulla schermata Home per spingerla o lanciarla", "Swipe on the home screen to push or throw it"), null, 0);
        button(t("Ricomincia da capo", "Start over"), t("Toglie la neve ovunque", "Clears all the snow"), null, t("Togli la neve", "Clear snow"), () -> bump(Prefs.CMD_CLEAR), null, false);

        section(t("Icone", "Icons"));
        toggle("icons", t("Neve sulle icone", "Snow on icons"), t("Android non dice dove sono le icone: segnale tu qui sotto", "Android does not reveal where icons are: mark them below"), null, 0);
        LinearLayout gc = card(icons, 1); TextView gt = text(t("Tocca le caselle dove hai un'icona. La linea chiara è la base della neve.", "Tap the cells that hold an icon. The light line is where the snow lies."), 13, DIM, false); gt.setPadding(0, 0, 0, dp(10)); gc.addView(gt);
        DisplayMetrics m = new DisplayMetrics(); getWindowManager().getDefaultDisplay().getRealMetrics(m); grid = new GridEditor(this, p, Math.max(m.heightPixels, m.widthPixels) / (float) Math.min(m.heightPixels, m.widthPixels));
        LinearLayout.LayoutParams gp = new LinearLayout.LayoutParams(-2, -2); gp.gravity = Gravity.CENTER_HORIZONTAL; gc.addView(grid, gp);
        button(t("Allinea con uno screenshot", "Line up with a screenshot"), t("Resta sul telefono, serve solo a sistemare la griglia", "It stays on the phone and is only used to place the grid"), icons, t("Scegli", "Choose"), () -> pick(PICK_SHOT), null, false, 1);
        slider("cols", t("Colonne", "Columns"), null, 3, 8, 1, num, icons, 1); slider("rows", t("Righe", "Rows"), null, 3, 10, 1, num, icons, 1);
        slider("gridTop", t("Inizio griglia", "Grid top"), null, 0, 50, 1, pct, icons, 1); slider("gridBottom", t("Fine griglia", "Grid bottom"), null, 55, 100, 1, pct, icons, 1); slider("gridSide", t("Margine ai lati", "Side margin"), null, 0, 15, 1, pct, icons, 1);
        slider("iconSize", t("Dimensione icone", "Icon size"), null, 30, 95, 1, pct, icons, 1);
        segment("shape", t("Forma", "Shape"), new String[] { t("Arrotondata", "Rounded"), t("Cerchio", "Circle"), t("Quadrata", "Square") }, new int[] { 0, 1, 2 }, icons, 1);
        slider("page", t("Pagina della Home", "Home screen page"), t("Quella con le icone segnate qui", "The one with the icons marked here"), 1, 9, 1, num, icons, 1);
        slider("hold", t("Tenuta", "Grip"), t("Velocità a cui cade se cambi pagina", "Page swipe speed that shakes it off"), 40, 300, 10, pct, icons, 1);

        section(t("Montagne", "Mountains"));
        toggle("mount", t("Montagne", "Mountains"), null, null, 0);
        slider("height", t("Altezza", "Height"), null, 50, 140, 5, pct, mount, 1);
        toggle("follow", t("Seguono le icone", "Follow the icons"), t("Restano sotto le icone segnate", "They stay below the marked icons"), () -> mount.get() != null ? mount.get() : icons.get(), 1);
        toggle("lift", t("Seggiovie", "Chairlifts"), t("Sui pendii più lunghi", "On the longest slopes"), mount, 1);
        toggle("tow", t("Skilift", "Drag lifts"), t("Solo sulle salite corte", "Only on short climbs"), mount, 1);

        section(t("Sciatori", "Skiers"));
        final Why skiM = () -> ski.get() != null ? ski.get() : mount.get(), catM = () -> cat.get() != null ? cat.get() : mount.get();
        toggle("ski", t("Sciatori di fondo", "Cross-country skiers"), null, null, 0);
        toggle("skiFloor", t("Sulla base", "Along the bottom"), null, ski, 1); toggle("skiMount", t("Sulle montagne", "On the mountains"), null, skiM, 1);
        segment("skiAmount", t("Quanti", "How many"), new String[] { t("Pochi", "Few"), t("Normali", "Normal"), t("Tanti", "Many") }, new int[] { 0, 1, 2 }, ski, 1);
        toggle("skiFall", t("Cadono se li tocchi", "Fall when touched"), null, ski, 1);

        section(t("Gatto delle nevi", "Snowcat"));
        toggle("cat", t("Gatto delle nevi", "Snowcat"), t("Spiana la neve e ne abbassa il livello", "Grooms the snow and lowers its level"), null, 0);
        toggle("catFloor", t("Sulla base", "Along the bottom"), null, cat, 1); toggle("catMount", t("Sulle montagne", "On the mountains"), null, catM, 1);
        segment("catMode", t("Quando passa", "When it runs"), new String[] { t("Neve alta", "Deep snow"), t("A intervalli", "At intervals"), t("A comando", "On demand") }, new int[] { 0, 1, 2 }, cat, 1);
        final Why thr = () -> cat.get() != null ? cat.get() : v("catMode") == 0 ? null : t("Solo con “Neve alta”", "Only with “Deep snow”");
        slider("catHi", t("Parte sopra", "Starts above"), null, 8, 80, 1, px, thr, 2); slider("catLo", t("Si ferma sotto", "Stops below"), null, 2, 60, 1, px, thr, 2);
        slider("catEvery", t("Pausa fra i passaggi", "Pause between runs"), null, 10, 600, 10, secs, () -> cat.get() != null ? cat.get() : v("catMode") == 1 ? null : t("Solo con “A intervalli”", "Only with “At intervals”"), 2);
        toggle("doubleTap", t("Doppio tocco per farlo partire", "Double-tap to send it out"), t("In un punto libero della Home", "On an empty spot of the home screen"), cat, 1);
        button(t("Fallo passare adesso", "Send it out now"), null, cat, t("Parti!", "Go!"), () -> bump(Prefs.CMD_CAT), null, false, 1);

        section(t("Sfondo e batteria", "Background and battery"));
        segment("own", t("Immagine", "Picture"), new String[] { t("Paesaggio", "Scenery"), t("La mia foto", "My photo") }, new int[] { 0, 1 }, null, 0);
        final Why scene = () -> v("own") == 0 ? null : t("Solo con il paesaggio", "Only with the scenery");
        segment("sky", t("Cielo", "Sky"), new String[] { t("Notte", "Night"), t("Giorno", "Day"), t("Segue l'ora", "By time") }, new int[] { 0, 1, 2 }, scene, 1);
        toggle("skyReal", t("Sole e luna come nel tuo cielo", "Sun and moon as in your sky"), t("Usa la posizione approssimativa, che resta sul telefono. Spento: si basa sul fuso orario.", "Uses your approximate location, which stays on the phone. Off: based on your time zone."), () -> scene.get() != null ? scene.get() : v("sky") == 2 ? null : t("Solo con “Segue l'ora”", "Only with “By time”"), 2);
        placeText = text("", 13, DIM, false); placeText.setPadding(dp(34), 0, dp(6), dp(8)); col.addView(placeText); refresh.add(this::placeLine);
        button(t("La mia foto", "My photo"), null, () -> v("own") == 1 ? null : t("Solo con “La mia foto”", "Only with “My photo”"), t("Scegli", "Choose"), () -> pick(PICK_IMAGE), null, false, 1);
        button(t("Nuovo paesaggio", "New scenery"), null, () -> v("own") == 0 ? null : t("Solo con il paesaggio", "Only with the scenery"), t("Genera", "Generate"), () -> set("seed", (int) (System.nanoTime() / 1000 & 0x7FFFFFFF)), null, false, 1);
        slider("base", t("Altezza della base", "Ground height"), t("Alzala sopra la barra delle app in basso", "Raise it above the app dock"), 0, 35, 1, pct, null, 0);
        segment("quality", t("Nitidezza", "Sharpness"), new String[] { t("Leggera", "Light"), t("Normale", "Normal"), t("Alta", "High") }, new int[] { 0, 1, 2 }, null, 0);
        segment("fps", t("Fluidità", "Smoothness"), new String[] { "20 fps", "30 fps", "60 fps" }, new int[] { 20, 30, 60 }, null, 0);
        TextView bt = text(t("Quando lo sfondo non si vede, SnowDesk si ferma. Con il risparmio energetico scende a 20 fps.", "When the wallpaper is not visible, SnowDesk stops. In battery saver it drops to 20 fps."), 13, DIM, false); bt.setPadding(dp(6), dp(4), dp(6), 0); col.addView(bt);

        section(t("Proponi un'idea", "Suggest an idea")); suggest();
        button("SnowDesk " + version(), t("Codice, novità e aggiornamenti", "Source, news and updates"), null, t("Apri GitHub", "Open GitHub"), () -> web("https://github.com/Giovi0298/SnowDesk"), null, false);
        button(t("Valori iniziali", "Defaults"), t("Riporta tutti i parametri all'inizio", "Resets every setting"), null, t("Ripristina", "Reset"), () -> new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert).setMessage(t("Riportare tutti i parametri ai valori iniziali?", "Reset every setting to its default?"))
                .setPositiveButton(t("Ripristina", "Reset"), (x, y) -> { SharedPreferences.Editor e = p.edit(); for (String k : Prefs.ENGINE) e.putInt(k, Prefs.def(k)); for (String k : Prefs.OTHER) e.putInt(k, Prefs.def(k)); e.apply(); Prefs.forgetPlace(this); recreate(); }).setNegativeButton(t("Annulla", "Cancel"), null).show(), null, false);
        update();
    }
    @Override protected void onResume() {
        super.onResume(); if (v("skyReal") == 1) locate(false); WallpaperInfo i = WallpaperManager.getInstance(this).getWallpaperInfo(); boolean on = i != null && i.getPackageName().equals(getPackageName());
        status.setText(on ? t("Attivo: le modifiche si vedono subito sulla Home.", "Active: changes show on your home screen right away.") : t("Non ancora attivo come sfondo.", "Not set as wallpaper yet."));
    }

    // ---- posizione approssimativa: si legge solo qui, con l'app aperta, mai dallo sfondo
    private TextView placeText;
    private void placeLine() {
        double[] q = v("skyReal") == 1 ? Prefs.place(this) : null; placeText.setVisibility(v("skyReal") == 1 && v("sky") == 2 && v("own") == 0 ? View.VISIBLE : View.GONE);
        placeText.setText(q == null ? t("Posizione non ancora disponibile: per ora si usa il fuso orario.", "Location not available yet: using the time zone for now.") : t("Posizione usata: ", "Location in use: ") + q[0] + "°, " + q[1] + "°. " + t("Si aggiorna quando apri questa pagina.", "Updated when you open this page."));
    }
    private void located(Location l) { if (l == null || v("skyReal") != 1) return; Prefs.savePlace(this, l.getLatitude(), l.getLongitude()); p.edit().putInt("place", p.getInt("place", 0) + 1).apply(); update(); }
    private void locate(boolean ask) {
        if (checkSelfPermission(Manifest.permission.ACCESS_COARSE_LOCATION) != PackageManager.PERMISSION_GRANTED) { if (ask) requestPermissions(new String[] { Manifest.permission.ACCESS_COARSE_LOCATION }, PICK_PLACE); return; }
        LocationManager m = (LocationManager) getSystemService(LOCATION_SERVICE); if (m == null) return;
        Location best = null; java.util.List<String> on = new java.util.ArrayList<>();
        for (String s : m.getProviders(true)) try { if (!s.equals(LocationManager.PASSIVE_PROVIDER)) on.add(s); Location l = m.getLastKnownLocation(s); if (l != null && (best == null || l.getTime() > best.getTime())) best = l; } catch (SecurityException e) { on.remove(s); }
        if (best != null) located(best);
        if (best != null && System.currentTimeMillis() - best.getTime() < 6 * 3600 * 1000L) return;
        if (on.isEmpty()) { if (ask) toast(t("Attiva la posizione del telefono e riapri questa pagina.", "Turn on the phone's location and reopen this page.")); return; }
        // una lettura sola da ogni fonte accesa: risponde la prima che puo'
        for (String s : on) try {
            if (Build.VERSION.SDK_INT >= 30) m.getCurrentLocation(s, null, getMainExecutor(), this::located);
            else m.requestSingleUpdate(s, new LocationListener() { @Override public void onLocationChanged(Location l) { located(l); } @Override public void onStatusChanged(String a, int b, Bundle c) {} @Override public void onProviderEnabled(String a) {} @Override public void onProviderDisabled(String a) {} }, getMainLooper());
        } catch (SecurityException | IllegalArgumentException e) { /* si prova la fonte successiva */ }
    }
    @Override public void onRequestPermissionsResult(int code, String[] what, int[] res) {
        super.onRequestPermissionsResult(code, what, res); if (code != PICK_PLACE) return;
        if (res.length > 0 && res[0] == PackageManager.PERMISSION_GRANTED) locate(true); else { set("skyReal", 0); toast(t("Senza posizione, sole e luna seguono il fuso orario.", "Without location, sun and moon follow your time zone.")); }
    }

    // ---- azioni
    private void bump(String k) { p.edit().putInt(k, p.getInt(k, 0) + 1).apply(); }
    private void choose() {
        try { startActivity(new Intent(WallpaperManager.ACTION_CHANGE_LIVE_WALLPAPER).putExtra(WallpaperManager.EXTRA_LIVE_WALLPAPER_COMPONENT, new ComponentName(this, SnowService.class))); }
        catch (RuntimeException e) { try { startActivity(new Intent(WallpaperManager.ACTION_LIVE_WALLPAPER_CHOOSER)); } catch (RuntimeException f) { toast(t("Scegli SnowDesk da Impostazioni > Sfondi", "Pick SnowDesk from Settings > Wallpapers")); } }
    }
    private void pick(int code) { try { startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("image/*"), code); } catch (RuntimeException e) { toast(t("Nessuna app per scegliere immagini", "No app can pick images")); } }
    @Override protected void onActivityResult(int code, int res, Intent data) {
        if (res != RESULT_OK || data == null || data.getData() == null) return;
        final Uri u = data.getData();
        try {
            if (code == PICK_SHOT) { BitmapFactory.Options o = new BitmapFactory.Options(); o.inSampleSize = 2; try (InputStream in = getContentResolver().openInputStream(u)) { Bitmap b = BitmapFactory.decodeStream(in, null, o); if (b != null) { grid.shot = b; grid.invalidate(); } } return; }
            try (InputStream in = getContentResolver().openInputStream(u); OutputStream out = new FileOutputStream(new File(getFilesDir(), SnowService.IMAGE))) { byte[] b = new byte[65536]; int n; while (in != null && (n = in.read(b)) > 0) out.write(b, 0, n); }
            p.edit().putInt("own", 1).putInt("image", p.getInt("image", 0) + 1).apply(); update();
        } catch (IOException | RuntimeException e) { toast(t("Non riesco ad aprire questa immagine", "This image cannot be opened")); }
    }
    private void web(String u) { try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(u))); } catch (RuntimeException e) { toast(u); } }
    private void toast(String s) { Toast.makeText(this, s, Toast.LENGTH_LONG).show(); }
    private String version() { try { return getPackageManager().getPackageInfo(getPackageName(), 0).versionName; } catch (android.content.pm.PackageManager.NameNotFoundException e) { return ""; } }

    private void suggest() {
        LinearLayout c = card(null, 0); final EditText a = edit(t("Titolo", "Title"), 1, 120), b = edit(t("Descrivi l'idea o il problema", "Describe the idea or the problem"), 4, 3000); c.addView(a); c.addView(b);
        final Switch s = new Switch(this); s.setText(t("È un problema, non un'idea", "This is a problem, not an idea")); s.setTextColor(DIM); s.setPadding(dp(4), dp(8), 0, dp(8)); s.setOnCheckedChangeListener((x, y) -> problem = y); c.addView(s);
        TextView n = text(t("Si apre su GitHub un modulo già compilato, che rileggi e invii tu: serve un account gratuito. Sarà pubblico, con il tuo nome utente: non scrivere dati personali.", "A pre-filled GitHub form opens for you to check and send: you need a free account. It will be public under your username, so leave out personal details."), 13, DIM, false); n.setPadding(dp(4), 0, 0, dp(10)); c.addView(n);
        c.addView(make(t("Continua su GitHub", "Continue on GitHub"), () -> {
            String x = a.getText().toString().trim(), y = b.getText().toString().trim(); if (x.isEmpty() || y.isEmpty()) { toast(t("Scrivi un titolo e una descrizione.", "Write a title and a description.")); return; }
            web("https://github.com/Giovi0298/SnowDesk/issues/new?template=" + (problem ? "problema.yml" : "idea.yml") + "&title=" + Uri.encode(x) + "&versione=" + Uri.encode(version() + " Android") + "&descrizione=" + Uri.encode(y)); }, true));
    }

    // ---- mattoni
    private TextView text(String s, float sp, int c, boolean bold) { TextView v = new TextView(this); v.setText(s); v.setTextSize(sp); v.setTextColor(c); if (bold) v.setTypeface(Typeface.DEFAULT_BOLD); return v; }
    private GradientDrawable round(int color, float r) { GradientDrawable g = new GradientDrawable(); g.setColor(color); g.setCornerRadius(dp(r)); return g; }
    private void section(String s) { TextView v = text(s, 20, TXT, true); v.setPadding(dp(4), dp(26), 0, dp(8)); if (android.os.Build.VERSION.SDK_INT >= 28) v.setAccessibilityHeading(true); col.addView(v); }
    private LinearLayout card(Why why, int indent) {
        LinearLayout c = new LinearLayout(this); c.setOrientation(LinearLayout.VERTICAL); c.setBackground(round(CARD, 14)); c.setPadding(dp(16), dp(12), dp(16), dp(12));
        LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(-1, -2); l.setMargins(dp(14 * indent), 0, 0, dp(8)); col.addView(c, l); if (why != null) refresh.add(() -> enable(c, why.get() == null)); return c;
    }
    private void enable(View v, boolean on) { v.setEnabled(on); if (v.getParent() == col) v.setAlpha(on ? 1f : .45f); if (v instanceof ViewGroup) for (int i = 0; i < ((ViewGroup) v).getChildCount(); i++) enable(((ViewGroup) v).getChildAt(i), on); }
    private LinearLayout head(LinearLayout c, String title, String hint, Why why) {
        LinearLayout row = new LinearLayout(this); row.setGravity(Gravity.CENTER_VERTICAL); LinearLayout l = new LinearLayout(this); l.setOrientation(LinearLayout.VERTICAL); l.addView(text(title, 16, TXT, true)); final TextView h = text("", 13, DIM, false); l.addView(h);
        refresh.add(() -> { String y = why == null ? null : why.get(), s = y != null ? y : hint; h.setText(s); h.setVisibility(s == null ? View.GONE : View.VISIBLE); }); row.addView(l, new LinearLayout.LayoutParams(0, -2, 1)); c.addView(row); return row;
    }
    private void toggle(String key, String title, String hint, Why why, int indent) {
        LinearLayout c = card(why, indent), r = head(c, title, hint, why); final Switch s = new Switch(this); s.setContentDescription(title); int[][] st = { { android.R.attr.state_checked }, {} };
        s.setThumbTintList(new ColorStateList(st, new int[] { 0xFFFFFFFF, 0xFFB8C4DB })); s.setTrackTintList(new ColorStateList(st, new int[] { ACC, 0xFF5A6A8C })); s.setChecked(v(key) == 1); s.setOnCheckedChangeListener((x, on) -> { if (v(key) != (on ? 1 : 0)) set(key, on ? 1 : 0); });
        refresh.add(() -> s.setChecked(v(key) == 1)); r.addView(s); c.setOnClickListener(x -> s.toggle());
    }
    private void slider(String key, String title, String hint, int mn, int mx, int step, Fmt f, Why why, int indent) {
        LinearLayout c = card(why, indent), r = head(c, title, hint, why); final TextView val = text("", 15, TXT, true); r.addView(val); final SeekBar s = new SeekBar(this); s.setContentDescription(title); s.setMax((mx - mn) / step); s.setProgressTintList(ColorStateList.valueOf(ACC)); s.setThumbTintList(ColorStateList.valueOf(0xFFFFFFFF)); s.setPadding(dp(10), dp(8), dp(10), dp(4));
        s.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override public void onProgressChanged(SeekBar b, int x, boolean user) { int n = mn + x * step; val.setText(f.get(n)); if (!user || n == v(key)) return; if (key.equals("catHi") && v("catLo") > n - 3) p.edit().putInt("catLo", n - 3).apply(); if (key.equals("catLo") && v("catHi") < n + 3) p.edit().putInt("catHi", n + 3).apply(); set(key, n); }
            @Override public void onStartTrackingTouch(SeekBar b) {} @Override public void onStopTrackingTouch(SeekBar b) {} });
        refresh.add(() -> { s.setProgress((v(key) - mn) / step); val.setText(f.get(v(key))); }); c.addView(s, new LinearLayout.LayoutParams(-1, dp(40)));
    }
    private void segment(String key, String title, String[] names, int[] vals, Why why, int indent) {
        LinearLayout c = card(why, indent); head(c, title, null, why); LinearLayout row = new LinearLayout(this); row.setBackground(round(BG, 10)); row.setPadding(dp(3), dp(3), dp(3), dp(3)); LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(-1, -2); l.topMargin = dp(10); c.addView(row, l);
        for (int i = 0; i < names.length; i++) { final int n = vals[i]; final TextView b = text(names[i], 14, DIM, false); b.setGravity(Gravity.CENTER); b.setMinHeight(dp(44)); b.setClickable(true); b.setFocusable(true); b.setOnClickListener(x -> set(key, n)); refresh.add(() -> { boolean on = v(key) == n; b.setBackground(on ? round(BTN, 8) : null); b.setTextColor(on ? 0xFFFFFFFF : DIM); b.setSelected(on); }); row.addView(b, new LinearLayout.LayoutParams(0, -2, 1)); }
    }
    private Button make(String s, Runnable act, boolean strong) { Button b = new Button(this, null, 0, android.R.style.Widget_DeviceDefault_Button_Borderless); b.setText(s); b.setAllCaps(false); b.setTextSize(15); b.setTextColor(0xFFFFFFFF); b.setTypeface(Typeface.DEFAULT_BOLD); b.setBackground(round(strong ? BTN : 0xFF304468, 10)); b.setMinHeight(dp(48)); b.setPadding(dp(18), 0, dp(18), 0); b.setOnClickListener(x -> act.run()); return b; }
    private void button(String title, String hint, Why why, String cap, Runnable act, Object unused, boolean strong) { button(title, hint, why, cap, act, unused, strong, 0); }
    private void button(String title, String hint, Why why, String cap, Runnable act, Object unused, boolean strong, int indent) {
        if (title == null) { LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(-1, dp(52)); l.bottomMargin = dp(4); col.addView(make(cap, act, strong), l); return; }
        LinearLayout r = head(card(why, indent), title, hint, why); r.addView(make(cap, act, strong));
    }
    private EditText edit(String hint, int lines, int max) { EditText e = new EditText(this); e.setHint(hint); e.setHintTextColor(0xFF8C9BB8); e.setTextColor(TXT); e.setTextSize(15); e.setMinLines(lines); e.setGravity(Gravity.TOP); e.setBackground(round(BG, 10)); e.setPadding(dp(12), dp(12), dp(12), dp(12)); e.setFilters(new InputFilter[] { new InputFilter.LengthFilter(max) }); LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(-1, -2); l.bottomMargin = dp(8); e.setLayoutParams(l); return e; }
}
