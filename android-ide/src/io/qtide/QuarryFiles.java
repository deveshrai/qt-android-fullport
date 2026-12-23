// Quarry: access to the device's shared folders (Documents, Download, SD cards), so projects
// can live where people want them. Quarry targets SDK 28, for which Android's one-tap storage
// permission gives plain read and write paths under /storage/emulated/0; "All files access"
// does too, and covers SD cards. Programs can't run from there: Quarry builds such projects
// in its own storage (ProjectExplorer's BuildConfiguration).
package io.qtide;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.Settings;

public class QuarryFiles
{
    private static final int REQUEST = 7302;

    public static boolean allFilesAccess()
    {
        return Build.VERSION.SDK_INT >= 30 && Environment.isExternalStorageManager();
    }

    public static boolean hasAccess(Context context)
    {
        return allFilesAccess()
               || context.checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE)
                      == PackageManager.PERMISSION_GRANTED;
    }

    // Asks with Android's own prompt; once that was refused for good (Android then shows
    // nothing), opens the "All files access" switch in Settings instead.
    public static void request(Context context)
    {
        if (hasAccess(context))
            return;
        if (!(context instanceof Activity)) {
            openAllFilesAccess(context);
            return;
        }
        final Activity activity = (Activity) context;
        SharedPreferences prefs = activity.getSharedPreferences("quarry", Context.MODE_PRIVATE);
        boolean asked = prefs.getBoolean("storageAsked", false);
        if (asked && !activity.shouldShowRequestPermissionRationale(Manifest.permission.WRITE_EXTERNAL_STORAGE)) {
            openAllFilesAccess(activity);
            return;
        }
        prefs.edit().putBoolean("storageAsked", true).apply();
        activity.runOnUiThread(() -> activity.requestPermissions(
            new String[] {Manifest.permission.READ_EXTERNAL_STORAGE,
                          Manifest.permission.WRITE_EXTERNAL_STORAGE}, REQUEST));
    }

    public static void openAllFilesAccess(Context context)
    {
        Uri self = Uri.parse("package:" + context.getPackageName());
        Intent[] tries = {
            new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, self),
            new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION),
            new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, self),
        };
        for (Intent i : tries) {
            try {
                context.startActivity(i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
                return;
            } catch (RuntimeException e) {
                // not on this device: the next one
            }
        }
    }
}
