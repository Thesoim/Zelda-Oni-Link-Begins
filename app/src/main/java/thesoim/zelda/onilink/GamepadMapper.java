package thesoim.zelda.onilink;

import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;

/**
 * Translates wired / Bluetooth gamepads (any Android-compatible controller) into
 * the keyboard keys the original engine reads. Mapping follows the original
 * handheld mapping of the game:
 *
 *   D-pad / left stick ... movement        A ........ Z      (attack / interact)
 *   B ................... W   (attack 2)   X ........ Shift  (run)
 *   Y ................... X   (use item)   L1 ....... C      (lift / throw)
 *   L2 .................. M   (monsters)   R2 ....... F1     (help)
 *   L3 .................. P   (map)        R3 ....... Space  (action)
 *   R1 / Select ......... Enter (accept)   Start ..... Esc    (pause)
 *   Right stick: left = O (mask), right = T (Oni: back to entrance), down = Ctrl (look around)
 */
final class GamepadMapper {

    interface Host {
        void onPadActivity();
    }

    private static final float STICK_DEAD = 0.45f;
    private static final float TRIGGER_ON = 0.5f;

    private final KeyRouter router;
    private final Host host;

    GamepadMapper(KeyRouter router, Host host) {
        this.router = router;
        this.host = host;
    }

    static boolean isPad(int source) {
        return (source & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
                || (source & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK
                || (source & InputDevice.SOURCE_DPAD) == InputDevice.SOURCE_DPAD;
    }

    private static int map(int code) {
        switch (code) {
            case KeyEvent.KEYCODE_DPAD_UP:        return KeyRouter.K_UP;
            case KeyEvent.KEYCODE_DPAD_DOWN:      return KeyRouter.K_DOWN;
            case KeyEvent.KEYCODE_DPAD_LEFT:      return KeyRouter.K_LEFT;
            case KeyEvent.KEYCODE_DPAD_RIGHT:     return KeyRouter.K_RIGHT;
            case KeyEvent.KEYCODE_BUTTON_A:       return KeyRouter.K_ATTACK;
            case KeyEvent.KEYCODE_BUTTON_B:       return KeyRouter.K_ATTACK2;
            case KeyEvent.KEYCODE_BUTTON_X:       return KeyRouter.K_RUN;
            case KeyEvent.KEYCODE_BUTTON_Y:       return KeyRouter.K_ITEM;
            case KeyEvent.KEYCODE_BUTTON_L1:      return KeyRouter.K_LIFT;
            case KeyEvent.KEYCODE_BUTTON_L2:      return KeyRouter.K_MONSTERS;
            case KeyEvent.KEYCODE_BUTTON_R2:      return KeyRouter.K_HELP;
            case KeyEvent.KEYCODE_BUTTON_THUMBL:  return KeyRouter.K_MAP;
            case KeyEvent.KEYCODE_BUTTON_THUMBR:  return KeyRouter.K_ACTION;
            case KeyEvent.KEYCODE_BUTTON_R1:
            case KeyEvent.KEYCODE_BUTTON_SELECT:  return KeyRouter.K_ENTER;
            case KeyEvent.KEYCODE_BUTTON_START:   return KeyRouter.K_ESC;
            default:                              return -1;
        }
    }

    /** @return true if the event was consumed. */
    boolean onKey(KeyEvent e) {
        if (!isPad(e.getSource())) return false;
        int code = e.getKeyCode();
        int target = map(code);
        if (target < 0) return false;
        host.onPadActivity();
        if (e.getAction() == KeyEvent.ACTION_DOWN) {
            if (e.getRepeatCount() == 0) router.set(target, KeyRouter.SRC_PAD_KEY, true);
        } else if (e.getAction() == KeyEvent.ACTION_UP) {
            router.set(target, KeyRouter.SRC_PAD_KEY, false);
        }
        return true;
    }

    /** Analog sticks, hat and analog triggers. @return true if consumed. */
    boolean onMotion(MotionEvent e) {
        if ((e.getSource() & InputDevice.SOURCE_JOYSTICK) != InputDevice.SOURCE_JOYSTICK
                || e.getActionMasked() != MotionEvent.ACTION_MOVE) {
            return false;
        }
        float x = e.getAxisValue(MotionEvent.AXIS_X) + e.getAxisValue(MotionEvent.AXIS_HAT_X);
        float y = e.getAxisValue(MotionEvent.AXIS_Y) + e.getAxisValue(MotionEvent.AXIS_HAT_Y);
        boolean l = x < -STICK_DEAD, r = x > STICK_DEAD, u = y < -STICK_DEAD, d = y > STICK_DEAD;
        if (l || r || u || d) host.onPadActivity();
        router.set(KeyRouter.K_LEFT, KeyRouter.SRC_PAD_AXIS, l);
        router.set(KeyRouter.K_RIGHT, KeyRouter.SRC_PAD_AXIS, r);
        router.set(KeyRouter.K_UP, KeyRouter.SRC_PAD_AXIS, u);
        router.set(KeyRouter.K_DOWN, KeyRouter.SRC_PAD_AXIS, d);

        float rx = e.getAxisValue(MotionEvent.AXIS_Z), ry = e.getAxisValue(MotionEvent.AXIS_RZ);
        router.set(KeyRouter.K_MASK, KeyRouter.SRC_PAD_AXIS, rx < -0.6f);
        router.set(KeyRouter.K_ONI, KeyRouter.SRC_PAD_AXIS, rx > 0.6f);
        router.set(KeyRouter.K_VIEW, KeyRouter.SRC_PAD_AXIS, ry > 0.6f);

        float lt = Math.max(e.getAxisValue(MotionEvent.AXIS_LTRIGGER), e.getAxisValue(MotionEvent.AXIS_BRAKE));
        float rt = Math.max(e.getAxisValue(MotionEvent.AXIS_RTRIGGER), e.getAxisValue(MotionEvent.AXIS_GAS));
        router.set(KeyRouter.K_MONSTERS, KeyRouter.SRC_PAD_TRIGGER, lt > TRIGGER_ON);
        router.set(KeyRouter.K_HELP, KeyRouter.SRC_PAD_TRIGGER, rt > TRIGGER_ON);
        return true;
    }
}
