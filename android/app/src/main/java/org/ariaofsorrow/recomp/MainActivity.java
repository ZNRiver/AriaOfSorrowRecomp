package org.ariaofsorrow.recomp;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.OpenableColumns;
import android.view.View;
import android.view.WindowManager;
import org.libsdl.app.SDLActivity;

import java.io.File;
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
        }
    }
}
