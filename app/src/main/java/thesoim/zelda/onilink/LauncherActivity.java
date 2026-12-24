package thesoim.zelda.onilink;

import android.app.Activity;
import android.content.Intent;
import android.content.res.AssetManager;
import android.graphics.Color;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * Copies the bundled game data (assets/game) into app-private storage the first
 * time (and after each app update), then starts the game immediately.
 * The savegames in data/save are never overwritten.
 *
 * IMPORTANT: the data goes to the ROOT of the internal storage (getFilesDir()/data/...), because
 * that is where SDL_RWFromFile() on Android resolves the engine's relative paths
 * ("data/images/..."), which is what SDL_image and SDL_mixer use to load every image and sound.
 * The native code also chdir()s there, so the engine's own fopen/ofstream (savegames) agree.
 */
public class LauncherActivity extends Activity {

    private static final String ASSET_ROOT = "game";
    private static final String MARKER = ".installed";

    private final Handler ui = new Handler(Looper.getMainLooper());
    private ProgressBar bar;
    private TextView status;
    private Button retry;

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        CrashReport.installJavaHandler(this);
        String report = CrashReport.read(this);
        if (report != null) {           // the previous run crashed: show why, instead of failing silently
            showCrashReport(report);
            return;
        }
        proceed();
    }

    private void proceed() {
        if (isInstalled()) {            // nothing to copy: go straight into the game
            startGame();
            return;
        }
        buildUi();
        startExtraction();
    }

    private void showCrashReport(final String report) {
        float d = getResources().getDisplayMetrics().density;
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.BLACK);
        int pad = (int) (14 * d);
        root.setPadding(pad, pad, pad, pad);

        TextView title = new TextView(this);
        title.setText(R.string.crash_title);
        title.setTextColor(0xFFE8B018);
        title.setTextSize(18);
        root.addView(title);

        TextView hint = new TextView(this);
        hint.setText(R.string.crash_hint);
        hint.setTextColor(Color.WHITE);
        hint.setTextSize(13);
        root.addView(hint);

        android.widget.ScrollView scroll = new android.widget.ScrollView(this);
        TextView body = new TextView(this);
        body.setText(report);
        body.setTextColor(0xFFB0F0B0);
        body.setTypeface(android.graphics.Typeface.MONOSPACE);
        body.setTextSize(11);
        body.setTextIsSelectable(true);
        scroll.addView(body);
        root.addView(scroll, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        Button share = new Button(this);
        share.setText(R.string.crash_share);
        share.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                Intent i = new Intent(Intent.ACTION_SEND);
                i.setType("text/plain");
                i.putExtra(Intent.EXTRA_SUBJECT, "Zelda OLB crash report");
                i.putExtra(Intent.EXTRA_TEXT, report);
                startActivity(Intent.createChooser(i, null));
            }
        });
        Button go = new Button(this);
        go.setText(R.string.crash_continue);
        go.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                CrashReport.clear(LauncherActivity.this);
                proceed();
            }
        });
        row.addView(share, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        row.addView(go, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        root.addView(row);
        setContentView(root);
    }

    private File gameDir() { return getFilesDir(); }

    private String stamp() { return BuildConfig.VERSION_NAME + "+" + BuildConfig.VERSION_CODE; }

    private boolean isInstalled() {
        File m = new File(gameDir(), MARKER);
        if (!m.isFile()) return false;
        try (InputStream in = new java.io.FileInputStream(m)) {
            byte[] buf = new byte[64];
            int n = in.read(buf);
            return n > 0 && new String(buf, 0, n, "UTF-8").trim().equals(stamp());
        } catch (IOException e) {
            return false;
        }
    }

    private void buildUi() {
        FrameLayout root = new FrameLayout(this);
        root.setBackgroundColor(Color.BLACK);

        ImageView cover = new ImageView(this);
        cover.setImageResource(R.drawable.cover);
        cover.setScaleType(ImageView.ScaleType.CENTER_CROP);
        cover.setAlpha(0.55f);
        root.addView(cover, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER_HORIZONTAL);
        int pad = (int) (24 * getResources().getDisplayMetrics().density);
        box.setPadding(pad, pad, pad, pad);

        status = new TextView(this);
        status.setTextColor(Color.WHITE);
        status.setTextSize(16);
        status.setShadowLayer(4, 2, 2, Color.BLACK);
        status.setGravity(Gravity.CENTER);
        status.setText(getString(R.string.preparing, 0));
        box.addView(status);

        bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        bar.setMax(1000);
        box.addView(bar, new LinearLayout.LayoutParams((int) (320 * getResources().getDisplayMetrics().density),
                ViewGroup.LayoutParams.WRAP_CONTENT));

        retry = new Button(this);
        retry.setText(R.string.retry);
        retry.setVisibility(View.GONE);
        retry.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { retry.setVisibility(View.GONE); startExtraction(); }
        });
        box.addView(retry);

        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
                ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
        root.addView(box, lp);
        setContentView(root);
    }

    private void startExtraction() {
        new Thread(new Runnable() {
            @Override public void run() {
                try {
                    extract();
                    ui.post(new Runnable() { @Override public void run() { startGame(); } });
                } catch (final IOException e) {
                    ui.post(new Runnable() {
                        @Override public void run() {
                            status.setText(getString(R.string.prep_error, String.valueOf(e.getMessage())));
                            retry.setVisibility(View.VISIBLE);
                        }
                    });
                }
            }
        }, "asset-extract").start();
    }

    /** Removes the data folder used by v1.0.0-beta builds (files/game), which the engine could not see. */
    private void deleteLegacyDir() {
        deleteRecursively(new File(getFilesDir(), "game"));
    }

    private static void deleteRecursively(File f) {
        File[] kids = f.listFiles();
        if (kids != null) for (File k : kids) deleteRecursively(k);
        f.delete();
    }

    private void extract() throws IOException {
        deleteLegacyDir();
        AssetManager am = getAssets();
        List<String> files = new ArrayList<>();
        collect(am, ASSET_ROOT, files);
        File root = gameDir();
        File marker = new File(root, MARKER);
        if (marker.exists()) marker.delete();
        int total = files.size(), done = 0;
        byte[] buf = new byte[64 * 1024];
        for (String path : files) {
            String rel = path.substring(ASSET_ROOT.length() + 1);
            File out = new File(root, rel);
            boolean isSave = rel.startsWith("data/save/");
            if (!(isSave && out.exists())) {
                File parent = out.getParentFile();
                if (parent != null && !parent.isDirectory() && !parent.mkdirs()) {
                    throw new IOException("mkdir " + parent);
                }
                try (InputStream in = am.open(path); OutputStream os = new FileOutputStream(out)) {
                    int n;
                    while ((n = in.read(buf)) > 0) os.write(buf, 0, n);
                }
            }
            done++;
            if (done % 8 == 0 || done == total) postProgress(done, total);
        }
        new File(root, "data/save").mkdirs();
        try (OutputStream os = new FileOutputStream(marker)) {
            os.write(stamp().getBytes("UTF-8"));
        }
    }

    private void collect(AssetManager am, String dir, List<String> out) throws IOException {
        String[] children = am.list(dir);
        if (children == null || children.length == 0) {
            out.add(dir);            // a file (or an empty directory, harmlessly handled below)
            return;
        }
        for (String c : children) collect(am, dir + "/" + c, out);
    }

    private void postProgress(final int done, final int total) {
        ui.post(new Runnable() {
            @Override public void run() {
                int permille = total == 0 ? 1000 : done * 1000 / total;
                bar.setProgress(permille);
                status.setText(getString(R.string.preparing, permille / 10));
            }
        });
    }

    private void startGame() {
        Intent i = new Intent(this, ZeldaActivity.class);
        i.addFlags(Intent.FLAG_ACTIVITY_NO_ANIMATION);
        startActivity(i);
        finish();
        overridePendingTransition(0, 0);
    }
}
