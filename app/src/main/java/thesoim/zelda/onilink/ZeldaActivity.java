package thesoim.zelda.onilink;

import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;
import android.graphics.Color;
import android.net.Uri;
import android.os.Bundle;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.MotionEvent;
import android.view.ViewGroup;
import android.widget.ImageButton;
import android.widget.ImageView;
import android.widget.RelativeLayout;
import android.widget.TextView;

import org.libsdl.app.SDLActivity;

import java.util.ArrayList;

/**
 * Hosts the Zelda OLB SDL2 engine. SDLActivity owns the GL surface, audio and lifecycle; this class adds the
 * touch overlay and gamepad translation on top of it, and the methods the engine calls through JNI
 * (see glue/android_entry.cpp): settings, layout editing, and Android-rendered Arabic text.
 */
public class ZeldaActivity extends SDLActivity {

    private static final String TELEGRAM_APP = "tg://resolve?domain=thesoim";
    private static final String TELEGRAM_WEB = "https://t.me/thesoim";

    /** A tap converted to game coordinates (320x240); the engine decides what it hits. */
    private static native void nativeTap(int lx, int ly);

    private ControlPrefs prefs;
    private KeyRouter router;
    private ControlsView controls;
    private GamepadMapper pad;
    private View portOverlay;

    @Override
    protected String[] getLibraries() {
        return new String[] {"SDL2", "SDL2_image", "SDL2_mixer", "main"};
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        CrashReport.installJavaHandler(this);
        super.onCreate(savedInstanceState);
        if (mLayout == null) return;        // SDL failed to load its libraries (it shows its own error)

        prefs = new ControlPrefs(this);
        router = new KeyRouter();

        controls = new ControlsView(this, prefs, new ControlsView.Host() {
            @Override public void onKey(int keyCode, boolean down) {
                router.set(keyCode, KeyRouter.SRC_TOUCH, down);
            }
            @Override public void onTap(float x, float y) { sendTap(x, y); }
        });

        pad = new GamepadMapper(router, new GamepadMapper.Host() {
            @Override public void onPadActivity() {
                if (prefs.hideOnPad()) {
                    runOnUiThread(new Runnable() {
                        @Override public void run() { controls.setHiddenByPad(true); }
                    });
                }
            }
        });

        mLayout.addView(controls, new RelativeLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Branding is a native Android overlay, not part of the game's 320x240 framebuffer.
        // It is visible only on the title and player-selection screens (modes 3 and 4).
        portOverlay = createPortOverlay();
        mLayout.addView(portOverlay, new RelativeLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
    }

    private int dp(float value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private View createPortOverlay() {
        RelativeLayout overlay = new RelativeLayout(this);
        overlay.setVisibility(View.GONE);
        overlay.setClipChildren(false);
        overlay.setClipToPadding(false);

        ImageButton telegram = new ImageButton(this);
        telegram.setImageResource(R.drawable.telegram);
        telegram.setScaleType(ImageView.ScaleType.FIT_CENTER);
        telegram.setBackgroundColor(Color.TRANSPARENT);
        telegram.setPadding(dp(3), dp(3), dp(3), dp(3));
        telegram.setContentDescription("Open The Soim Telegram channel");
        telegram.setFocusable(true);
        telegram.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { openTelegram(); }
        });
        RelativeLayout.LayoutParams telegramParams = new RelativeLayout.LayoutParams(dp(56), dp(56));
        telegramParams.addRule(RelativeLayout.ALIGN_PARENT_LEFT);
        telegramParams.addRule(RelativeLayout.ALIGN_PARENT_TOP);
        telegramParams.setMargins(dp(14), dp(12), 0, 0);
        overlay.addView(telegram, telegramParams);

        TextView portName = portLabel("Port By: The Soim");
        RelativeLayout.LayoutParams portParams = new RelativeLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        portParams.addRule(RelativeLayout.ALIGN_PARENT_LEFT);
        portParams.addRule(RelativeLayout.ALIGN_PARENT_BOTTOM);
        portParams.setMargins(dp(14), 0, 0, dp(11));
        overlay.addView(portName, portParams);

        TextView release = portLabel("Release: v" + BuildConfig.VERSION_NAME);
        release.setGravity(Gravity.RIGHT | Gravity.CENTER_VERTICAL);
        RelativeLayout.LayoutParams releaseParams = new RelativeLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        releaseParams.addRule(RelativeLayout.ALIGN_PARENT_RIGHT);
        releaseParams.addRule(RelativeLayout.ALIGN_PARENT_BOTTOM);
        releaseParams.setMargins(0, 0, dp(14), dp(11));
        overlay.addView(release, releaseParams);

        return overlay;
    }

    private TextView portLabel(String value) {
        TextView label = new TextView(this);
        label.setText(value);
        label.setTextColor(Color.WHITE);
        label.setTextSize(11);
        label.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        label.setIncludeFontPadding(false);
        label.setSingleLine(true);
        label.setTextDirection(View.TEXT_DIRECTION_LTR);
        label.setGravity(Gravity.LEFT | Gravity.CENTER_VERTICAL);
        label.setShadowLayer(dp(2), dp(1), dp(1), 0xFF000070);
        return label;
    }

    // ------------------------------------------------------------------- touch -> game
    private void sendTap(float x, float y) {
        int w = controls.getWidth(), h = controls.getHeight();
        float sc = Math.min(w / 320f, h / 240f);
        float gx = (w - 320f * sc) / 2f, gy = (h - 240f * sc) / 2f;
        int lx = Math.round((x - gx) / sc), ly = Math.round((y - gy) / sc);
        try {
            nativeTap(lx, ly);
        } catch (UnsatisfiedLinkError e) {          // the game library is not ready: behave like Enter
            router.tap(KeyRouter.K_ENTER);
        }
    }

    // ---------------------------------------------------------------- Telegram
    /** Opens the official Telegram app directly on The Soim channel, with a web fallback. */
    public void openTelegram() {
        runOnUiThread(new Runnable() {
            @Override public void run() {
                try {
                    // Prefer the original Telegram Android application.
                    Intent telegram = new Intent(Intent.ACTION_VIEW, Uri.parse(TELEGRAM_APP));
                    telegram.setPackage("org.telegram.messenger");
                    startActivity(telegram);
                } catch (ActivityNotFoundException e) {
                    try {
                        // Android App Links can open Telegram directly when installed; otherwise use the web page.
                        startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(TELEGRAM_WEB)));
                    } catch (ActivityNotFoundException ignored) {
                    }
                }
            }
        });
    }

    // ------------------------------------------------------ called by the engine (JNI)
    /** ui = 1 during actual gameplay, 0 in menus / title / map; mode = the engine's own screen number. */
    public void setUiMode(final int ui, final int mode) {
        runOnUiThread(new Runnable() {
            @Override public void run() {
                if (controls != null) controls.setUiMode(ui, mode);
                if (portOverlay != null) {
                    portOverlay.setVisibility((mode == 3 || mode == 4) ? View.VISIBLE : View.GONE);
                }
            }
        });
    }

    /** The game's own Port Settings screen pushes its values here. */
    public void applySettings(final int touch, final int alpha, final int scale, final int haptics, final int hidePad) {
        runOnUiThread(new Runnable() {
            @Override public void run() {
                if (prefs == null) return;
                prefs.apply(touch, alpha, scale, haptics, hidePad);
                if (controls != null) controls.settingsChanged();
            }
        });
    }

    /** Edit Layout screen of the game: the player drags / pinches the buttons while on != 0. */
    public void setEditMode(final int on) {
        runOnUiThread(new Runnable() {
            @Override public void run() { if (controls != null) controls.setEditMode(on != 0); }
        });
    }

    public void resetLayout() {
        runOnUiThread(new Runnable() {
            @Override public void run() { if (controls != null) controls.resetLayoutToDefaults(); }
        });
    }

    // ------------------------------------------- Arabic text for the game (shaping + RTL)
    // The game's bitmap font is Latin/Cyrillic only; Arabic lines are rendered here at the game's own
    // resolution (320x240) with the same colours as its font: white fill, dark-blue outline.
    private Paint textPaint(int px, boolean edge) {
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        p.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));
        p.setTextSize(px + 1f);
        if (edge) {
            p.setStyle(Paint.Style.STROKE);
            p.setStrokeWidth(2f);
            p.setStrokeJoin(Paint.Join.ROUND);
            p.setColor(0xFF000070);
        } else {
            p.setColor(0xFFF8F8F8);
        }
        return p;
    }

    /** @return {width, height, ARGB pixels...} of the line, or null. */
    public int[] renderText(String text, int px) {
        try {
            Paint fill = textPaint(px, false), edge = textPaint(px, true);
            int w = (int) Math.ceil(fill.measureText(text)) + 5, h = px + 6;
            if (w <= 5 || w > 2000) return null;
            Bitmap bmp = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888);
            Canvas c = new Canvas(bmp);
            c.drawText(text, 2.5f, 14f, edge);
            c.drawText(text, 2.5f, 14f, fill);
            int[] out = new int[2 + w * h];
            out[0] = w;
            out[1] = h;
            bmp.getPixels(out, 2, w, 0, 0, w, h);
            bmp.recycle();
            return out;
        } catch (Throwable t) {
            return null;
        }
    }

    /** Greedy word wrap. @return the UTF-16 start index of every line ('\n' = hard line break). */
    public int[] wrapText(String text, int maxW, int px) {
        Paint p = textPaint(px, false);
        ArrayList<Integer> starts = new ArrayList<>();
        int pos = 0;
        String[] paragraphs = text.split("\n", -1);
        for (String para : paragraphs) {
            starts.add(pos);
            int idx = pos;
            String cur = "";
            for (String word : para.split(" ", -1)) {
                String trial = cur.isEmpty() ? word : cur + " " + word;
                if (!cur.isEmpty() && p.measureText(trial) > maxW) {
                    starts.add(idx);          // this word starts a new line
                    cur = word;
                } else {
                    cur = trial;
                }
                idx += word.length() + 1;
            }
            pos += para.length() + 1;
        }
        int[] out = new int[starts.size()];
        for (int i = 0; i < out.length; i++) out[i] = starts.get(i);
        return out;
    }

    // ----------------------------------------------------------------- input
    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        if (pad != null && pad.onKey(event)) return true;
        return super.dispatchKeyEvent(event);
    }

    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent event) {
        if (pad != null && pad.onMotion(event)) return true;
        return super.dispatchGenericMotionEvent(event);
    }

    @Override
    public void onBackPressed() {
        if (router == null) { super.onBackPressed(); return; }
        router.tap(KeyRouter.K_ESC);                // Back == Esc: pause / back in the game's own menus
    }

    @Override
    protected void onPause() {
        if (router != null) router.releaseAll();
        if (controls != null) controls.releaseControls();
        super.onPause();
    }
}
