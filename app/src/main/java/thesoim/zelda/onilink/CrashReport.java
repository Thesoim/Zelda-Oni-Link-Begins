package thesoim.zelda.onilink;

import android.content.Context;
import android.os.Build;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.PrintWriter;
import java.io.StringWriter;

/**
 * In-app crash reports. A native crash (signal) is written by crash_handler.cpp, a Java crash by the
 * handler installed here; both go to files/crash.log. LauncherActivity shows the report on the next
 * start, so a failure can be diagnosed without adb/logcat.
 */
final class CrashReport {
    private static boolean installed;

    static File file(Context c) { return new File(c.getFilesDir(), "crash.log"); }

    static synchronized void installJavaHandler(final Context ctx) {
        if (installed) return;
        installed = true;
        final Context app = ctx.getApplicationContext();
        final Thread.UncaughtExceptionHandler previous = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler(new Thread.UncaughtExceptionHandler() {
            @Override public void uncaughtException(Thread t, Throwable e) {
                try {
                    StringWriter sw = new StringWriter();
                    e.printStackTrace(new PrintWriter(sw));
                    String text = "JAVA CRASH\nthread: " + t.getName() + "\n\n" + sw;
                    FileOutputStream os = new FileOutputStream(file(app));
                    os.write(text.getBytes("UTF-8"));
                    os.close();
                } catch (Throwable ignored) {
                }
                if (previous != null) previous.uncaughtException(t, e);
            }
        });
    }

    /** @return the report text (with device info), or null if the last run did not crash. */
    static String read(Context c) {
        File f = file(c);
        if (!f.isFile() || f.length() == 0) return null;
        try (FileInputStream in = new FileInputStream(f)) {
            byte[] buf = new byte[(int) Math.min(f.length(), 16384)];
            int n = in.read(buf);
            String body = new String(buf, 0, Math.max(n, 0), "UTF-8");
            return deviceInfo() + "\n" + body;
        } catch (IOException e) {
            return null;
        }
    }

    static void clear(Context c) { file(c).delete(); }

    private static String deviceInfo() {
        return "Zelda OLB " + BuildConfig.VERSION_NAME + " (" + BuildConfig.VERSION_CODE + ")\n"
                + Build.MANUFACTURER + " " + Build.MODEL + " · Android " + Build.VERSION.RELEASE
                + " (API " + Build.VERSION.SDK_INT + ") · " + (Build.SUPPORTED_ABIS.length > 0 ? Build.SUPPORTED_ABIS[0] : "?");
    }
}
