package org.fsnr.port;

import android.Manifest;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.Toast;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.util.LinkedHashSet;
import android.os.storage.StorageManager;
import android.os.storage.StorageVolume;

/** Native Fate/stay night REMASTERED port: SDL2 + static engine in libmain.so */
public class MainActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };   // SDL2 is linked statically into libmain.so
    }

    /** Full immersive mode: status + navigation bars hidden (swipe shows them briefly), drawing under the cutout.
     *  SDL2 only sets the deprecated systemUiVisibility flags, which Android 15 (targetSdk 35) no longer honours fully. */
    private void hideSystemBars() {
        if (Build.VERSION.SDK_INT >= 28) {
            WindowManager.LayoutParams lp = getWindow().getAttributes();
            lp.layoutInDisplayCutoutMode = Build.VERSION.SDK_INT >= 30
                ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
                : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            getWindow().setAttributes(lp);
        }
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController c = getWindow().getInsetsController();
            if (c != null) {
                c.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
                c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN);
        }
    }

    // Called from the native SDL thread. Use Android's storage APIs rather
    // than guessing the UUID or treating /sdcard as a physical SD card.
    public String[] getGameStorageCandidates() {
        LinkedHashSet<String> removable = new LinkedHashSet<>();
        LinkedHashSet<String> primary = new LinkedHashSet<>();
        String suffix = "/Android/data/" + getPackageName() + "/files";
        for (File dir : getExternalFilesDirs(null)) {
            if (dir == null) continue;
            String state = Environment.getExternalStorageState(dir);
            if (!Environment.MEDIA_MOUNTED.equals(state) &&
                !Environment.MEDIA_MOUNTED_READ_ONLY.equals(state)) continue;
            boolean external = Environment.isExternalStorageRemovable(dir);
            LinkedHashSet<String> paths = external ? removable : primary;
            String path = dir.getAbsolutePath();
            // Public paths survive uninstall. Prefer these on a removable card.
            if (external && path.endsWith(suffix)) {
                addPublicPaths(paths, path.substring(0, path.length() - suffix.length()));
            }
            paths.add(path);
        }
        if (Build.VERSION.SDK_INT >= 30) {
            StorageManager sm = getSystemService(StorageManager.class);
            if (sm != null) for (StorageVolume volume : sm.getStorageVolumes()) {
                if (!volume.isRemovable()) continue;
                String state = volume.getState();
                if (!Environment.MEDIA_MOUNTED.equals(state) &&
                    !Environment.MEDIA_MOUNTED_READ_ONLY.equals(state)) continue;
                File dir = volume.getDirectory();
                if (dir != null) addPublicPaths(removable, dir.getAbsolutePath());
            }
        }
        String root = Environment.getExternalStorageDirectory().getAbsolutePath();
        primary.add(root + "/Download/fsnr");
        primary.add(root + "/Download");  // legacy layout
        primary.add(root + "/Documents/fsnr");
        primary.add(root + "/fsnr");
        removable.addAll(primary);
        return removable.toArray(new String[0]);
    }

    private static void addPublicPaths(LinkedHashSet<String> paths, String root) {
        paths.add(root + "/fsnr");
        paths.add(root + "/Download/fsnr");
        paths.add(root + "/Documents/fsnr");
    }

    private static boolean hasGameFiles(File dir) {
        if (dir == null || !new File(dir, "boot.dat").canRead()) return false;
        return new File(dir, "fsnr.keys").canRead() ||
            (new File(dir, "fsn2-win64vc14-release.exe").canRead() &&
             new File(dir, "fzmedia-win64vc14-release-dynamic.dll").canRead());
    }

    @Override
    protected void onResume() {
        super.onResume();
        hideSystemBars();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideSystemBars();
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        hideSystemBars();
        // game data may live in Download/ or Documents/fsnr (kept on uninstall); the engine waits for it to become readable
        // App-owned directories on both internal storage and a removable
        // card do not require broad access. A public SD folder does.
        boolean inPrivate = false;
        for (File dir : getExternalFilesDirs(null)) {
            if (hasGameFiles(dir)) { inPrivate = true; break; }
        }
        if (inPrivate) return;
        if (Build.VERSION.SDK_INT >= 30) {
            if (!Environment.isExternalStorageManager()) {
                Toast.makeText(this, "Allow \"All files access\" to read and save game data in public folders or on your SD card", Toast.LENGTH_LONG).show();
                try {
                    startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:" + getPackageName())));
                } catch (Exception e) {
                    startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                }
            }
        } else if (Build.VERSION.SDK_INT >= 23 && checkSelfPermission(Manifest.permission.READ_EXTERNAL_STORAGE) != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(new String[] { Manifest.permission.READ_EXTERNAL_STORAGE, Manifest.permission.WRITE_EXTERNAL_STORAGE }, 1);
        }
    }
}
