/*
 * Updater — a new version of the game on Android (native/update.c, on a
 * thread of its own): GitHub's answer, the download of the app, and
 * Android's own installer opened on it. The installer asks the player, and
 * it only takes an app signed with the same key as this one.
 */
package io.github.rodriloy.harvestmoon;

import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.net.Uri;
import android.util.Log;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;

final class Updater {
    private static final String TAG = "HarvestMoon";
    static final String TYPE = "application/vnd.android.package-archive";

    private Updater() { }

    /* the page's body, copied out; false: the game said to stop (nativeProgress) */
    private static boolean read(String url, OutputStream out, int wait, boolean progress, int most) throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        try {
            c.setConnectTimeout(wait);
            c.setReadTimeout(wait);
            c.setRequestProperty("User-Agent", "HarvestMoonNative");
            if (c.getResponseCode() != HttpURLConnection.HTTP_OK) return false;
            byte[] piece = new byte[65536];
            int got = 0;
            try (InputStream in = c.getInputStream()) {
                for (int n; (n = in.read(piece)) > 0; ) {
                    got += n;
                    if (progress ? !nativeProgress(got) : got > most) return false;
                    out.write(piece, 0, n);
                }
            }
            return got > 0;
        } finally {
            c.disconnect();
        }
    }

    static byte[] text(String url, int most) {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        try {
            return read(url, out, 8000, false, most) ? out.toByteArray() : null;
        } catch (IOException | RuntimeException e) {
            Log.i(TAG, "no answer about new versions: " + e);
            return null;
        }
    }

    static boolean download(String url, String path) {
        try (FileOutputStream out = new FileOutputStream(path)) {
            return read(url, out, 15000, true, 0);
        } catch (IOException | RuntimeException e) {
            Log.w(TAG, "the download stopped", e);
            return false;
        }
    }

    static boolean install(HarvestMoonActivity a) {
        Intent i = new Intent(Intent.ACTION_VIEW);
        i.setDataAndType(new Uri.Builder().scheme("content").authority(a.getPackageName() + ".update")
                .appendPath(UpdateProvider.NAME).build(), TYPE);
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        try {
            a.startActivity(i);
            return true;
        } catch (ActivityNotFoundException | SecurityException e) {
            Log.w(TAG, "no installer", e);
            return false;
        }
    }

    static File file(android.content.Context c) {
        return new File(c.getCacheDir(), UpdateProvider.NAME);
    }

    /* native/net.c: how much has arrived; false: stop */
    static native boolean nativeProgress(int got);
}
