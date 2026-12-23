/*
 * UpdateProvider — hands the downloaded new version (update.apk in the
 * app's cache: that file and no other, only to read) to Android's
 * installer, which cannot open the app's private folder by itself.
 */
package io.github.rodriloy.harvestmoon;

import android.content.ContentProvider;
import android.content.ContentValues;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;

import java.io.FileNotFoundException;

public class UpdateProvider extends ContentProvider {
    static final String NAME = "update.apk";

    @Override public boolean onCreate() { return true; }
    @Override public String getType(Uri uri) { return Updater.TYPE; }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        if (!"r".equals(mode)) throw new FileNotFoundException("only to read");
        return ParcelFileDescriptor.open(Updater.file(getContext()), ParcelFileDescriptor.MODE_READ_ONLY);
    }

    @Override
    public Cursor query(Uri uri, String[] projection, String selection, String[] args, String order) {
        String[] columns = projection != null ? projection : new String[] { OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE };
        MatrixCursor c = new MatrixCursor(columns, 1);
        Object[] row = new Object[columns.length];
        for (int i = 0; i < columns.length; i++)
            row[i] = OpenableColumns.DISPLAY_NAME.equals(columns[i]) ? NAME
                   : OpenableColumns.SIZE.equals(columns[i]) ? (Object) Updater.file(getContext()).length() : null;
        c.addRow(row);
        return c;
    }

    @Override public Uri insert(Uri uri, ContentValues values) { return null; }
    @Override public int delete(Uri uri, String selection, String[] args) { return 0; }
    @Override public int update(Uri uri, ContentValues values, String selection, String[] args) { return 0; }
}
