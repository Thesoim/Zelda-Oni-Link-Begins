package thesoim.zelda.onilink;

import android.os.Handler;
import android.os.Looper;
import android.util.SparseIntArray;
import android.view.KeyEvent;

import org.libsdl.app.SDLActivity;

/**
 * Single point through which every virtual input (touch buttons, gamepad)
 * reaches the engine as an ordinary keyboard event. Several sources can hold the
 * same key at once; the key is released only when the last source lets go.
 * Must be used from the UI thread.
 */
final class KeyRouter {
    static final int SRC_TOUCH = 1;
    static final int SRC_PAD_KEY = 2;
    static final int SRC_PAD_AXIS = 4;
    static final int SRC_PAD_TRIGGER = 8;
    static final int SRC_SYSTEM = 16;

    private final SparseIntArray held = new SparseIntArray();
    private final Handler handler = new Handler(Looper.getMainLooper());

    void set(int keyCode, int source, boolean down) {
        int before = held.get(keyCode);
        int after = down ? (before | source) : (before & ~source);
        if (after == before) return;
        held.put(keyCode, after);
        if (before == 0 && after != 0) {
            send(keyCode, true);
        } else if (before != 0 && after == 0) {
            send(keyCode, false);
        }
    }

    /** Presses and releases a key (used for the Back button). */
    void tap(final int keyCode) {
        set(keyCode, SRC_SYSTEM, true);
        handler.postDelayed(new Runnable() {
            @Override public void run() { set(keyCode, SRC_SYSTEM, false); }
        }, 90);
    }

    void releaseAll() {
        for (int i = 0; i < held.size(); i++) {
            if (held.valueAt(i) != 0) send(held.keyAt(i), false);
        }
        held.clear();
    }

    private static void send(int keyCode, boolean down) {
        try {
            if (down) SDLActivity.onNativeKeyDown(keyCode);
            else SDLActivity.onNativeKeyUp(keyCode);
        } catch (UnsatisfiedLinkError ignored) {
            // Native library not loaded yet / already gone.
        }
    }

    // Keys used by the engine (see the original keyboard mapping).
    static final int K_UP = KeyEvent.KEYCODE_DPAD_UP;
    static final int K_DOWN = KeyEvent.KEYCODE_DPAD_DOWN;
    static final int K_LEFT = KeyEvent.KEYCODE_DPAD_LEFT;
    static final int K_RIGHT = KeyEvent.KEYCODE_DPAD_RIGHT;
    static final int K_ATTACK = KeyEvent.KEYCODE_Z;
    static final int K_ATTACK2 = KeyEvent.KEYCODE_W;
    static final int K_ACTION = KeyEvent.KEYCODE_SPACE;
    static final int K_RUN = KeyEvent.KEYCODE_SHIFT_LEFT;
    static final int K_ITEM = KeyEvent.KEYCODE_X;
    static final int K_LIFT = KeyEvent.KEYCODE_C;
    static final int K_MONSTERS = KeyEvent.KEYCODE_M;
    static final int K_MAP = KeyEvent.KEYCODE_P;
    static final int K_ENTER = KeyEvent.KEYCODE_ENTER;
    static final int K_ESC = KeyEvent.KEYCODE_ESCAPE;
    static final int K_HELP = KeyEvent.KEYCODE_F1;
    static final int K_VIEW = KeyEvent.KEYCODE_CTRL_LEFT;   // hold + arrows: look around the room
    static final int K_MASK = KeyEvent.KEYCODE_O;           // mask: bunny / Oni transformation
    static final int K_ONI = KeyEvent.KEYCODE_T;            // Oni Link: back to the dungeon entrance
}
