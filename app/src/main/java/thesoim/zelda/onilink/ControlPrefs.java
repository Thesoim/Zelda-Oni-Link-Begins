package thesoim.zelda.onilink;

import android.content.Context;
import android.content.SharedPreferences;

/**
 * Touch-control state. The settings (visibility, opacity, size, vibration, hide-with-gamepad) are owned by the
 * game's own "Port Settings" screen and pushed here by the engine; only the per-button layout the player
 * customised is stored on the Android side.
 */
final class ControlPrefs {
    private final SharedPreferences sp;

    // pushed by the engine (zelda_port_apply_settings)
    private volatile boolean visible = true;
    private volatile int alphaPct = 75;
    private volatile int scalePct = 100;
    private volatile boolean haptics = true;
    private volatile boolean hideOnPad = true;

    ControlPrefs(Context c) {
        sp = c.getSharedPreferences("port_layout", Context.MODE_PRIVATE);
    }

    void apply(int touch, int alpha, int scale, int hapticsOn, int hidePad) {
        visible = touch != 0;
        alphaPct = Math.max(20, Math.min(100, alpha));
        scalePct = Math.max(60, Math.min(180, scale));
        haptics = hapticsOn != 0;
        hideOnPad = hidePad != 0;
    }

    boolean visible()   { return visible; }
    float alpha()       { return alphaPct / 100f; }
    float scale()       { return scalePct / 100f; }
    boolean haptics()   { return haptics; }
    boolean hideOnPad() { return hideOnPad; }

    boolean hasPosition(String id) { return sp.contains("x_" + id); }
    float x(String id, float def)  { return sp.getFloat("x_" + id, def); }
    float y(String id, float def)  { return sp.getFloat("y_" + id, def); }
    float size(String id)          { return sp.getFloat("s_" + id, 1f); }

    void saveControl(String id, float x, float y, float size) {
        sp.edit().putFloat("x_" + id, x).putFloat("y_" + id, y).putFloat("s_" + id, size).apply();
    }

    void resetLayout() { sp.edit().clear().apply(); }

    static float clamp(float v, float lo, float hi) { return Math.max(lo, Math.min(hi, v)); }
}
