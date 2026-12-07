package org.ariaofsorrow.recomp;

import android.app.Activity;
import android.content.ContentResolver;
import android.content.ContentUris;
import android.content.ContentValues;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.view.View;
import android.view.WindowManager;
import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.concurrent.CountDownLatch;

public class MainActivity extends SDLActivity {
    private static final int REQ_PICK_ROM = 4102;
    private static volatile MainActivity sInstance = null;

    private final Object pickerLock = new Object();
    private CountDownLatch pickerLatch = null;
    private String pickerResultPath = null;

    @Override
    protected String[] getLibraries() {
        return new String[] {
            "main"
        };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
        super.onCreate(savedInstanceState);
        sInstance = this;
        enableImmersiveFullscreen();
    }

    @Override
    protected void onResume() {
        super.onResume();
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
        enableImmersiveFullscreen();
    }

    @Override
    protected void onDestroy() {
        if (sInstance == this) {
            sInstance = null;
        }
        super.onDestroy();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            enableImmersiveFullscreen();
        }
    }

    private void enableImmersiveFullscreen() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        View decorView = getWindow().getDecorView();
        decorView.setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_FULLSCREEN
        );
    }

    /**
     * Called via JNI from C++ OpenNativeFileDialog() on the SDL thread.
     * Opens the native Android Storage Access Framework (ACTION_OPEN_DOCUMENT)
     * file picker, copies the chosen ROM into app-private storage, and returns
     * its real filesystem path (or empty string if cancelled).
     */
    public static String openRomPickerBlocking() {
        final MainActivity act = sInstance;
        if (act == null) return "";

        final CountDownLatch latch = new CountDownLatch(1);
        synchronized (act.pickerLock) {
            act.pickerResultPath = "";
            act.pickerLatch = latch;
        }

        act.runOnUiThread(new Runnable() {
            @Override
            public void run() {
                try {
                    Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                    intent.addCategory(Intent.CATEGORY_OPENABLE);
                    intent.setType("*/*");
                    act.startActivityForResult(intent, REQ_PICK_ROM);
                } catch (Exception e) {
                    synchronized (act.pickerLock) {
                        act.pickerResultPath = "";
                        if (act.pickerLatch != null) {
                            act.pickerLatch.countDown();
                            act.pickerLatch = null;
                        }
                    }
                }
            }
        });

        try {
            latch.await();
        } catch (InterruptedException ignored) {
        }

        synchronized (act.pickerLock) {
            return act.pickerResultPath != null ? act.pickerResultPath : "";
        }
    }

    private String queryDisplayName(Uri uri) {
        String name = "selected_rom.gba";
        Cursor cursor = null;
        try {
            cursor = getContentResolver().query(uri, null, null, null, null);
            if (cursor != null && cursor.moveToFirst()) {
                int idx = cursor.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (idx >= 0) {
                    String candidate = cursor.getString(idx);
                    if (candidate != null && !candidate.trim().isEmpty()) {
                        name = candidate.replace("/", "_").replace("\\", "_");
                    }
                }
            }
        } catch (Exception ignored) {
        } finally {
            if (cursor != null) cursor.close();
        }
        return name;
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == REQ_PICK_ROM) {
            String copiedPath = "";
            if (resultCode == Activity.RESULT_OK && data != null && data.getData() != null) {
                Uri uri = data.getData();
                String fileName = queryDisplayName(uri);
                File outDir = new File(getFilesDir(), "roms");
                outDir.mkdirs();
                File outFile = new File(outDir, fileName);
                try (InputStream in = getContentResolver().openInputStream(uri);
                     OutputStream out = new FileOutputStream(outFile)) {
                    if (in != null) {
                        byte[] buf = new byte[65536];
                        int n;
                        while ((n = in.read(buf)) > 0) {
                            out.write(buf, 0, n);
                        }
                        out.flush();
                        copiedPath = outFile.getAbsolutePath();
                    }
                } catch (Exception ignored) {
                    copiedPath = "";
                }
            }

            synchronized (pickerLock) {
                pickerResultPath = copiedPath;
                if (pickerLatch != null) {
                    pickerLatch.countDown();
                    pickerLatch = null;
                }
            }
            // Restore locked Landscape & edge-to-edge immersive mode immediately after picker closes
            runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);
                    enableImmersiveFullscreen();
                }
            });
        }
    }

    /**
     * Mirrors a local SRAM save file into public Documents/<appFolder>/saves/<filename>
     * using MediaStore (API 29+) so saves survive full APK uninstall.
     */
    public static boolean syncSaveToDocuments(String appFolder, String fileName, String srcPath) {
        final MainActivity act = sInstance;
        if (act == null || srcPath == null || srcPath.isEmpty()) return false;
        File srcFile = new File(srcPath);
        if (!srcFile.exists() || srcFile.length() <= 0) return false;

        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                ContentResolver cr = act.getContentResolver();
                Uri collection = MediaStore.Files.getContentUri("external");
                String relPath = Environment.DIRECTORY_DOCUMENTS + "/" + appFolder + "/saves/";

                Uri targetUri = null;
                String selection = MediaStore.MediaColumns.RELATIVE_PATH + "=? AND " + MediaStore.MediaColumns.DISPLAY_NAME + "=?";
                String[] selArgs = new String[] { relPath, fileName };
                try (Cursor c = cr.query(collection, new String[] { MediaStore.MediaColumns._ID }, selection, selArgs, null)) {
                    if (c != null && c.moveToFirst()) {
                        long id = c.getLong(0);
                        targetUri = ContentUris.withAppendedId(collection, id);
                    }
                }

                if (targetUri == null) {
                    ContentValues values = new ContentValues();
                    values.put(MediaStore.MediaColumns.DISPLAY_NAME, fileName);
                    values.put(MediaStore.MediaColumns.MIME_TYPE, "application/octet-stream");
                    values.put(MediaStore.MediaColumns.RELATIVE_PATH, relPath);
                    targetUri = cr.insert(collection, values);
                }
                if (targetUri == null) return false;

                try (InputStream in = new FileInputStream(srcFile);
                     OutputStream out = cr.openOutputStream(targetUri, "wt")) {
                    if (out == null) return false;
                    byte[] buf = new byte[16384];
                    int n;
                    while ((n = in.read(buf)) > 0) {
                        out.write(buf, 0, n);
                    }
                    out.flush();
                    return true;
                }
            } else {
                File docs = Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOCUMENTS);
                File outDir = new File(docs, appFolder + "/saves");
                outDir.mkdirs();
                File dstFile = new File(outDir, fileName);
                try (InputStream in = new FileInputStream(srcFile);
                     OutputStream out = new FileOutputStream(dstFile)) {
                    byte[] buf = new byte[16384];
                    int n;
                    while ((n = in.read(buf)) > 0) {
                        out.write(buf, 0, n);
                    }
                    out.flush();
                    return true;
                }
            }
        } catch (Exception ignored) {
            return false;
        }
    }

    /**
     * Attempts to restore a save file from public Documents/<appFolder>/saves/<filename>
     * into dstPath (e.g. after reinstalling the APK).
     */
    public static boolean restoreSaveFromDocuments(String appFolder, String fileName, String dstPath) {
        final MainActivity act = sInstance;
        if (act == null || dstPath == null || dstPath.isEmpty()) return false;
        File dstFile = new File(dstPath);
        if (dstFile.getParentFile() != null) dstFile.getParentFile().mkdirs();

        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                ContentResolver cr = act.getContentResolver();
                Uri collection = MediaStore.Files.getContentUri("external");
                String relPath = Environment.DIRECTORY_DOCUMENTS + "/" + appFolder + "/saves/";
                String selection = MediaStore.MediaColumns.RELATIVE_PATH + "=? AND " + MediaStore.MediaColumns.DISPLAY_NAME + "=?";
                String[] selArgs = new String[] { relPath, fileName };
                Uri srcUri = null;
                try (Cursor c = cr.query(collection, new String[] { MediaStore.MediaColumns._ID }, selection, selArgs, null)) {
                    if (c != null && c.moveToFirst()) {
                        long id = c.getLong(0);
                        srcUri = ContentUris.withAppendedId(collection, id);
                    }
                }
                if (srcUri == null) return false;
                try (InputStream in = cr.openInputStream(srcUri);
                     OutputStream out = new FileOutputStream(dstFile)) {
                    if (in == null) return false;
                    byte[] buf = new byte[16384];
                    int n;
                    while ((n = in.read(buf)) > 0) {
                        out.write(buf, 0, n);
                    }
                    out.flush();
                    return true;
                }
            } else {
                File docs = Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOCUMENTS);
                File srcFile = new File(docs, appFolder + "/saves/" + fileName);
                if (!srcFile.exists() || srcFile.length() <= 0) return false;
                try (InputStream in = new FileInputStream(srcFile);
                     OutputStream out = new FileOutputStream(dstFile)) {
                    byte[] buf = new byte[16384];
                    int n;
                    while ((n = in.read(buf)) > 0) {
                        out.write(buf, 0, n);
                    }
                    out.flush();
                    return true;
                }
            }
        } catch (Exception ignored) {
            return false;
        }
    }
}
