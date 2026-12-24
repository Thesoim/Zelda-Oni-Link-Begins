package thesoim.zelda.onilink;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.os.SystemClock;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;

/**
 * Pixel-art touch controls: 4-way virtual stick + action buttons, drawn with square "pixels" like the game.
 *
 * Layout: the game is shown 4:3 in the middle of the screen; on wide phones the black side bars are free.
 * The default layout puts the left-hand controls (stick, look / mask / Oni, map / monsters / help) in the left
 * bar and the right-hand controls (attack cluster, run, lift, OK / ESC) in the right bar, so nothing covers
 * the picture or the dialogue boxes. On narrower screens the cluster shrinks and only overlaps the picture's
 * outer edge.
 *
 * The buttons exist only during actual gameplay. Everywhere else (title, menus, map...) nothing is drawn and
 * the screen works by touch: tap a menu row / option / the Telegram icon directly, swipe = arrows (scrolling),
 * two-finger tap = Esc. The buttons fade in and out when the game switches between playing and a menu / dialogue. Real multi-touch: every finger is tracked by its pointer id.
 */
final class ControlsView extends View {

    interface Host {
        void onKey(int keyCode, boolean down);
        /** A tap outside gameplay, in view pixels: the game decides what it hits (menu rows, options, Telegram icon...). */
        void onTap(float x, float y);
    }

    private static final int TYPE_BUTTON = 0, TYPE_STICK = 1;

    private static final class Ctl {
        final String id, label;
        final int key, type, color;
        final boolean left, top;           // anchor corner of the default position
        final float dx, dy, rDp;           // distance from that corner (dp at design scale) and radius (dp)
        float x, y, size = 1f;             // current centre as a fraction of the view, size multiplier
        int pointerId = -1;
        boolean pressed;
        float kx, ky;                      // stick knob offset (px)
        boolean l, r, u, d;                // stick direction state

        Ctl(String id, String label, int key, int type, int color, boolean left, float dx, boolean top, float dy, float rDp) {
            this.id = id; this.label = label; this.key = key; this.type = type; this.color = color;
            this.left = left; this.dx = dx; this.top = top; this.dy = dy; this.rDp = rDp;
        }
    }

    // ---- pixel font (5x5, uppercase subset used by the labels) -------------
    private static final HashMap<Character, boolean[]> GLYPHS = new HashMap<>();
    static {
        String chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1=-+ ";
        String[] g = {
            ".###./#...#/#####/#...#/#...#", "####./#...#/####./#...#/####.", ".####/#..../#..../#..../.####",
            "####./#...#/#...#/#...#/####.", "#####/#..../###../#..../#####", "#####/#..../###../#..../#....",
            ".####/#..../#..##/#...#/.####", "#...#/#...#/#####/#...#/#...#", "#####/..#../..#../..#../#####",
            "..###/...#./...#./#..#./.##..", "#..#./#.#../##.../#.#../#..#.", "#..../#..../#..../#..../#####",
            "#...#/##.##/#.#.#/#...#/#...#", "#...#/##..#/#.#.#/#..##/#...#", ".###./#...#/#...#/#...#/.###.",
            "####./#...#/####./#..../#....", ".###./#...#/#.#.#/#..#./.##.#", "####./#...#/####./#..#./#...#",
            ".####/#..../.###./....#/####.", "#####/..#../..#../..#../..#..", "#...#/#...#/#...#/#...#/.###.",
            "#...#/#...#/#...#/.#.#./..#..", "#...#/#...#/#.#.#/##.##/#...#", "#...#/.#.#./..#../.#.#./#...#",
            "#...#/.#.#./..#../..#../..#..", "#####/...#./..#../.#.../#####",
            "..#../.##../..#../..#../.###.", "...../#####/...../#####/.....", "...../...../#####/...../.....",
            "..#../..#../#####/..#../..#..", "...../...../...../...../.....",
        };
        for (int i = 0; i < chars.length(); i++) {
            String[] rows = g[i].split("/");
            boolean[] bits = new boolean[25];
            for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) bits[r * 5 + c] = rows[r].charAt(c) == '#';
            GLYPHS.put(chars.charAt(i), bits);
        }
    }

    private final ControlPrefs prefs;
    private final Host host;
    private final float density;
    private final Paint paint = new Paint();
    private final Paint stroke = new Paint();
    private final List<Ctl> ctls = new ArrayList<>();

    private int uiMode = 0;                  // 0 = title/menus/map/other screens, 1 = gameplay (set by the engine)
    private boolean hiddenByPad = false;
    private boolean editMode = false;
    private Ctl selected;
    private float dragDX, dragDY;
    private float autoScale = 1f;

    // smooth appearance / disappearance of the buttons
    private float fade = 0f;
    private long fadeStamp = 0;
    private static final float FADE_IN_MS = 200f, FADE_OUT_MS = 120f;

    // pinch (resize while editing)
    private float pinchStartDist, pinchStartSize;
    private boolean pinching;

    ControlsView(Context ctx, ControlPrefs prefs, Host host) {
        super(ctx);
        this.prefs = prefs;
        this.host = host;
        this.density = ctx.getResources().getDisplayMetrics().density;
        paint.setAntiAlias(false);
        paint.setStyle(Paint.Style.FILL);
        stroke.setAntiAlias(false);
        stroke.setStyle(Paint.Style.STROKE);
        stroke.setStrokeWidth(2 * density);
        setHapticFeedbackEnabled(true);
        buildControls();
    }

    private void buildControls() {
        final int GOLD = 0xFFE8B018, RED = 0xFFD83A3A, GREEN = 0xFF3FA84A, BLUE = 0xFF3A6FD8,
                PURPLE = 0xFF8A4FC8, TEAL = 0xFF28A4A8, SLATE = 0xFF4A4F7A, STICK = 0xFF2C3260,
                ROSE = 0xFFB8482E, VIOLET = 0xFF7A2E8A, STEEL = 0xFF4A6F9A;
        // left bar: stick, then look / mask / Oni, then map / monsters / help on top
        ctls.add(new Ctl("stick", "", 0, TYPE_STICK, STICK, true, 90, false, 100, 62));
        ctls.add(new Ctl("view", "VIEW", KeyRouter.K_VIEW, TYPE_BUTTON, STEEL, true, 34, false, 204, 22));
        ctls.add(new Ctl("mask", "MASK", KeyRouter.K_MASK, TYPE_BUTTON, ROSE, true, 90, false, 204, 22));
        ctls.add(new Ctl("oni", "ONI", KeyRouter.K_ONI, TYPE_BUTTON, VIOLET, true, 146, false, 204, 22));
        ctls.add(new Ctl("map", "MAP", KeyRouter.K_MAP, TYPE_BUTTON, SLATE, true, 34, true, 30, 18));
        ctls.add(new Ctl("mon", "MON", KeyRouter.K_MONSTERS, TYPE_BUTTON, SLATE, true, 90, true, 30, 18));
        ctls.add(new Ctl("help", "F1", KeyRouter.K_HELP, TYPE_BUTTON, SLATE, true, 146, true, 30, 18));
        // right bar: attack cluster (diamond), lift / run above it, OK / ESC on top
        ctls.add(new Ctl("atk", "Z", KeyRouter.K_ATTACK, TYPE_BUTTON, GOLD, false, 38, false, 100, 34));
        ctls.add(new Ctl("act", "ACT", KeyRouter.K_ACTION, TYPE_BUTTON, GREEN, false, 92, false, 46, 32));
        ctls.add(new Ctl("item", "X", KeyRouter.K_ITEM, TYPE_BUTTON, BLUE, false, 146, false, 100, 30));
        ctls.add(new Ctl("atk2", "W", KeyRouter.K_ATTACK2, TYPE_BUTTON, RED, false, 92, false, 154, 30));
        ctls.add(new Ctl("lift", "C", KeyRouter.K_LIFT, TYPE_BUTTON, PURPLE, false, 38, false, 178, 26));
        ctls.add(new Ctl("run", "RUN", KeyRouter.K_RUN, TYPE_BUTTON, TEAL, false, 146, false, 172, 24));
        ctls.add(new Ctl("menu", "OK", KeyRouter.K_ENTER, TYPE_BUTTON, SLATE, false, 60, true, 30, 18));
        ctls.add(new Ctl("esc", "ESC", KeyRouter.K_ESC, TYPE_BUTTON, SLATE, false, 116, true, 30, 18));
    }

    @Override
    protected void onSizeChanged(int w, int h, int ow, int oh) {
        super.onSizeChanged(w, h, ow, oh);
        float barDp = Math.max(0f, (w - h * 4f / 3f) / 2f) / density;
        float hDp = h / density;
        // the right cluster is ~178 dp wide and ~205 dp tall at design scale
        autoScale = ControlPrefs.clamp(Math.min((barDp + 20f) / 178f, hDp / 330f), 0.62f, 1f);
        loadLayout();
    }

    /** Applies the default (bar-based) position, or the player's saved position, to every button. */
    void loadLayout() {
        int w = getWidth(), h = getHeight();
        if (w == 0 || h == 0) return;
        for (Ctl k : ctls) {
            if (prefs.hasPosition(k.id)) {
                k.x = prefs.x(k.id, 0.5f);
                k.y = prefs.y(k.id, 0.5f);
                k.size = prefs.size(k.id);
            } else {
                float px = k.dx * autoScale * density, py = k.dy * autoScale * density;
                k.x = (k.left ? px : w - px) / w;
                k.y = (k.top ? py : h - py) / h;
                k.size = 1f;
            }
        }
        invalidate();
    }

    // ------------------------------------------------------------ state API
    /** ui = 1 during actual gameplay, 0 elsewhere; mode = the engine's own screen number. */
    void setUiMode(int ui, int mode) {
        if (uiMode == ui) return;
        uiMode = ui;
        releaseControls();
        cancelGesture();
        invalidate();
    }

    void setHiddenByPad(boolean hidden) {
        if (hiddenByPad == hidden) return;
        hiddenByPad = hidden;
        if (!gameVisible()) releaseControls();
        invalidate();
    }

    void settingsChanged() {
        if (!gameVisible()) releaseControls();
        invalidate();
    }

    void setEditMode(boolean on) {
        if (editMode == on) return;
        releaseControls();
        cancelGesture();
        editMode = on;
        selected = null;
        pinching = false;
        invalidate();
    }

    void resetLayoutToDefaults() {
        prefs.resetLayout();
        selected = null;
        loadLayout();
    }

    private boolean gameVisible() { return prefs.visible() && !hiddenByPad; }

    // ------------------------------------------------------------- geometry
    private float radiusPx(Ctl k) { return k.rDp * density * autoScale * prefs.scale() * k.size; }

    private Ctl hit(float px, float py) {
        Ctl best = null;
        float bestD = Float.MAX_VALUE;
        int w = getWidth(), h = getHeight();
        for (Ctl k : ctls) {
            float dx = px - k.x * w, dy = py - k.y * h;
            float d = (float) Math.sqrt(dx * dx + dy * dy);
            float reach = radiusPx(k) * (k.type == TYPE_STICK ? 1.35f : 1.15f);
            if (d <= reach && d < bestD) { best = k; bestD = d; }
        }
        return best;
    }

    // ---------------------------------------------------------------- touch
    @Override
    public boolean onTouchEvent(MotionEvent e) {
        if (editMode) return editTouch(e);
        if (hiddenByPad && uiMode == 1) hiddenByPad = false;       // touching the screen brings the buttons back
        if (uiMode == 0) return menuGesture(e);                    // no visible buttons outside gameplay

        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                int i = e.getActionIndex();
                pressAt(e.getPointerId(i), e.getX(i), e.getY(i));
                break;
            }
            case MotionEvent.ACTION_MOVE:
                for (int i = 0; i < e.getPointerCount(); i++) {
                    Ctl k = byPointer(e.getPointerId(i));
                    if (k != null && k.type == TYPE_STICK) updateStick(k, e.getX(i), e.getY(i));
                }
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP:
                releasePointer(e.getPointerId(e.getActionIndex()));
                break;
            case MotionEvent.ACTION_CANCEL:
                releaseControls();
                break;
            default:
                break;
        }
        invalidate();
        return true;      // the game itself does not use the touch screen
    }

    private Ctl byPointer(int id) {
        for (Ctl k : ctls) if (k.pointerId == id) return k;
        return null;
    }

    private void pressAt(int pointerId, float x, float y) {
        if (!gameVisible()) return;
        Ctl k = hit(x, y);
        if (k == null || k.pointerId != -1) return;
        k.pointerId = pointerId;
        if (prefs.haptics()) performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
        if (k.type == TYPE_STICK) {
            updateStick(k, x, y);
        } else {
            k.pressed = true;
            host.onKey(k.key, true);
        }
    }

    private void releasePointer(int pointerId) {
        Ctl k = byPointer(pointerId);
        if (k != null) releaseCtl(k);
    }

    private void releaseCtl(Ctl k) {
        if (k.type == TYPE_STICK) {
            setDir(k, false, false, false, false);
            k.kx = k.ky = 0;
        } else if (k.pressed) {
            k.pressed = false;
            host.onKey(k.key, false);
        }
        k.pointerId = -1;
    }

    void releaseControls() {
        for (Ctl k : ctls) if (k.pointerId != -1 || k.pressed) releaseCtl(k);
    }

    private void updateStick(Ctl k, float x, float y) {
        float cx = k.x * getWidth(), cy = k.y * getHeight();
        float R = radiusPx(k);
        float dx = x - cx, dy = y - cy;
        float dist = (float) Math.sqrt(dx * dx + dy * dy);
        boolean l = false, r = false, u = false, d = false;
        if (dist > R * 0.25f) {
            float nx = dx / dist, ny = dy / dist;
            r = nx > 0.38f; l = nx < -0.38f; d = ny > 0.38f; u = ny < -0.38f;
        }
        float lim = R * 0.55f, kd = Math.min(dist, lim);
        k.kx = dist > 0 ? dx / dist * kd : 0;
        k.ky = dist > 0 ? dy / dist * kd : 0;
        setDir(k, l, r, u, d);
    }

    private void setDir(Ctl k, boolean l, boolean r, boolean u, boolean d) {
        if (k.l != l) { k.l = l; host.onKey(KeyRouter.K_LEFT, l); }
        if (k.r != r) { k.r = r; host.onKey(KeyRouter.K_RIGHT, r); }
        if (k.u != u) { k.u = u; host.onKey(KeyRouter.K_UP, u); }
        if (k.d != d) { k.d = d; host.onKey(KeyRouter.K_DOWN, d); }
    }

    // ------------------------------------------------- menu gestures (no buttons)
    // Title, menus, map, encyclopedia...: nothing is drawn. The game is still fully usable by touch:
    //   tap = Enter (accept / skip)     swipe = arrow keys (a long drag keeps scrolling)
    //   two-finger tap = Esc            Back button = Esc
    //   a tap is passed to the game, which picks the menu row / option / icon under the finger
    private boolean gActive, gMoved, gMulti, gFired;
    private float gAx, gAy;
    private long gDownT, lastTapT;
    private int lastTapKey = -1;

    private void cancelGesture() { gActive = false; }

    private void tapKey(final int code) {
        long now = SystemClock.uptimeMillis();
        if (code == lastTapKey && now - lastTapT < 130) return;
        lastTapKey = code;
        lastTapT = now;
        host.onKey(code, true);
        postDelayed(new Runnable() {
            @Override public void run() { host.onKey(code, false); }
        }, 90);
    }

    private boolean menuGesture(MotionEvent e) {
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                gActive = true; gMoved = false; gMulti = false; gFired = false;
                gAx = e.getX(); gAy = e.getY(); gDownT = e.getEventTime();
                break;
            case MotionEvent.ACTION_POINTER_DOWN:
                gMulti = true;
                break;
            case MotionEvent.ACTION_MOVE:
                if (gActive && !gMulti && !gFired) {
                    float dx = e.getX() - gAx, dy = e.getY() - gAy, step = 44 * density;
                    if (Math.abs(dx) >= step || Math.abs(dy) >= step) {
                        int key = Math.abs(dx) > Math.abs(dy)
                                ? (dx > 0 ? KeyRouter.K_RIGHT : KeyRouter.K_LEFT)
                                : (dy > 0 ? KeyRouter.K_DOWN : KeyRouter.K_UP);
                        tapKey(key);
                        gAx = e.getX(); gAy = e.getY();
                        gMoved = true;
                    }
                }
                break;
            case MotionEvent.ACTION_POINTER_UP:
                if (gMulti && !gMoved && !gFired && e.getPointerCount() == 2) {
                    gFired = true;
                    tapKey(KeyRouter.K_ESC);
                }
                break;
            case MotionEvent.ACTION_UP:
                if (gActive && !gMoved && !gMulti && !gFired && e.getEventTime() - gDownT < 450) {
                    host.onTap(e.getX(), e.getY());
                }
                gActive = false;
                break;
            case MotionEvent.ACTION_CANCEL:
                cancelGesture();
                break;
            default:
                break;
        }
        return true;
    }

    // ----------------------------------------------------------- edit touch
    // Edit Layout (engine screen 24): drag a button to move it, pinch with two fingers to resize it.
    // The instructions and the Back handling belong to the game's own screen.
    private boolean editTouch(MotionEvent e) {
        int w = getWidth(), h = getHeight();
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN: {
                float x = e.getX(), y = e.getY();
                selected = hit(x, y);
                pinching = false;
                if (selected != null) {
                    dragDX = selected.x * w - x;
                    dragDY = selected.y * h - y;
                }
                break;
            }
            case MotionEvent.ACTION_POINTER_DOWN:
                if (selected != null && e.getPointerCount() == 2) {
                    pinching = true;
                    pinchStartDist = distance(e);
                    pinchStartSize = selected.size;
                }
                break;
            case MotionEvent.ACTION_MOVE:
                if (selected != null && pinching && e.getPointerCount() >= 2) {
                    float d = distance(e);
                    if (pinchStartDist > 8) selected.size = ControlPrefs.clamp(pinchStartSize * d / pinchStartDist, 0.5f, 2.2f);
                } else if (selected != null && !pinching && w > 0 && h > 0) {
                    selected.x = ControlPrefs.clamp((e.getX() + dragDX) / w, 0.03f, 0.97f);
                    selected.y = ControlPrefs.clamp((e.getY() + dragDY) / h, 0.05f, 0.95f);
                }
                break;
            case MotionEvent.ACTION_POINTER_UP:
                if (pinching && selected != null) persist(selected);
                pinching = false;
                // keep dragging with the remaining finger from where it is
                if (selected != null && e.getPointerCount() == 2) {
                    int rest = e.getActionIndex() == 0 ? 1 : 0;
                    dragDX = selected.x * w - e.getX(rest);
                    dragDY = selected.y * h - e.getY(rest);
                }
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_CANCEL:
                if (selected != null) persist(selected);
                pinching = false;
                break;
            default:
                break;
        }
        invalidate();
        return true;
    }

    private static float distance(MotionEvent e) {
        float dx = e.getX(0) - e.getX(1), dy = e.getY(0) - e.getY(1);
        return (float) Math.sqrt(dx * dx + dy * dy);
    }

    private void persist(Ctl k) { prefs.saveControl(k.id, k.x, k.y, k.size); }

    // ----------------------------------------------------------------- draw
    @Override
    protected void onDraw(Canvas c) {
        super.onDraw(c);
        int w = getWidth(), h = getHeight();
        if (w == 0 || h == 0) return;
        boolean wanted = (uiMode == 1 && gameVisible()) || editMode;
        long now = SystemClock.uptimeMillis();
        float dt = fadeStamp == 0 ? 16f : Math.min(50f, (float) (now - fadeStamp));
        fadeStamp = now;
        if (wanted) fade = Math.min(1f, fade + dt / FADE_IN_MS);
        else fade = Math.max(0f, fade - dt / FADE_OUT_MS);
        if (fade <= 0.002f) { fade = 0f; fadeStamp = 0; return; }
        if (fade < 1f || !wanted) postInvalidateOnAnimation();     // keep animating until settled

        float eased = fade * fade * (3f - 2f * fade);              // smoothstep
        int a = (int) (prefs.alpha() * 255 * eased);
        if (editMode) a = Math.max(a, (int) (190 * eased));
        for (Ctl k : ctls) {
            if (k.type == TYPE_STICK) drawStick(c, k, a, w, h);
            else drawButton(c, k, a, w, h);
        }
    }

    private void drawStick(Canvas c, Ctl k, int a, int w, int h) {
        float cx = k.x * w, cy = k.y * h, R = radiusPx(k);
        disc(c, cx, cy, R, 0xFF2C3260, a * 6 / 10, false);
        disc(c, cx, cy, R * 0.82f, 0xFF171A38, a * 7 / 10, false);
        float p = Math.max(2f * density, R * 0.06f);
        int pip = 0xFFE8B018;
        drawRect(c, cx - p, cy - R * 0.70f - p, 2 * p, 2 * p, pip, a);
        drawRect(c, cx - p, cy + R * 0.70f - p, 2 * p, 2 * p, pip, a);
        drawRect(c, cx - R * 0.70f - p, cy - p, 2 * p, 2 * p, pip, a);
        drawRect(c, cx + R * 0.70f - p, cy - p, 2 * p, 2 * p, pip, a);
        disc(c, cx + k.kx, cy + k.ky, R * 0.42f, 0xFFE8B018, a, k.pointerId != -1);
        if (editMode && k == selected) outline(c, cx, cy, R * 1.05f);
    }

    private void drawButton(Canvas c, Ctl k, int a, int w, int h) {
        float cx = k.x * w, cy = k.y * h, r = radiusPx(k);
        disc(c, cx, cy, r, k.color, a, k.pressed);
        if (k.label.length() > 0) {
            int n = k.label.length();
            float px = Math.min(r * 0.18f, r * 1.45f / (n * 6 - 1));
            px = Math.max(1f, (float) Math.floor(px));
            text(c, k.label, cx, cy, px, 0xFFFFFFFF, a, 0xFF10122A);
        }
        if (editMode && k == selected) outline(c, cx, cy, r * 1.1f);
    }

    private void outline(Canvas c, float cx, float cy, float r) {
        stroke.setColor(0xFFFFFFFF);
        stroke.setAlpha(230);
        c.drawRect(cx - r, cy - r, cx + r, cy + r, stroke);
    }

    /** Pixel-art disc: dark outline, lit top-left, shaded bottom-right. */
    private void disc(Canvas c, float cx, float cy, float rad, int base, int a, boolean pressed) {
        float cell = Math.max(2f * density, (float) Math.floor(rad / 9f));
        int n = (int) Math.ceil(rad / cell);
        int outline = shade(base, 0.35f);
        int dark = shade(base, 0.72f);
        int light = tint(base, 0.38f);
        for (int j = -n; j <= n; j++) {
            for (int i = -n; i <= n; i++) {
                float d = (float) Math.sqrt(i * i + j * j) * cell;
                if (d > rad) continue;
                int col;
                if (d > rad - cell * 1.3f) col = outline;
                else if (d > rad - cell * 2.6f && (i + j) > 0) col = dark;
                else if (d > rad - cell * 3.0f && (i + j) < -n * 0.6f) col = light;
                else col = base;
                if (pressed) col = tint(col, 0.35f);
                drawRect(c, cx + i * cell - cell / 2f, cy + j * cell - cell / 2f, cell, cell, col, a);
            }
        }
    }

    private void drawRect(Canvas c, float x, float y, float w, float h, int color, int a) {
        paint.setColor(color);
        paint.setAlpha(a);
        c.drawRect(x, y, x + w, y + h, paint);
    }

    private void text(Canvas c, String s, float cx, float cy, float px, int color, int a, int shadow) {
        float wCells = s.length() * 6 - 1;
        float x0 = cx - wCells * px / 2f, y0 = cy - 5 * px / 2f;
        for (int pass = 0; pass < 2; pass++) {
            int col = pass == 0 ? shadow : color;
            float off = pass == 0 ? px : 0;
            for (int ci = 0; ci < s.length(); ci++) {
                boolean[] g = GLYPHS.get(s.charAt(ci));
                if (g == null) continue;
                for (int r = 0; r < 5; r++) for (int cc = 0; cc < 5; cc++) {
                    if (g[r * 5 + cc]) drawRect(c, x0 + (ci * 6 + cc) * px + off, y0 + r * px + off, px, px, col, a);
                }
            }
        }
    }

    // --------------------------------------------------------------- colors
    private static int shade(int c, float f) {
        return Color.rgb((int) (Color.red(c) * f), (int) (Color.green(c) * f), (int) (Color.blue(c) * f));
    }

    private static int tint(int c, float f) {
        int r = Color.red(c), g = Color.green(c), b = Color.blue(c);
        return Color.rgb((int) (r + (255 - r) * f), (int) (g + (255 - g) * f), (int) (b + (255 - b) * f));
    }
}
