// Quarry: keeps Quarry running while it works out of sight.
//
// Android freezes an app about ten seconds after it leaves the screen. A build then stopped before
// its next step, and a debug session stopped answering while the app being debugged had the
// screen. With a foreground service, and the notification that goes with it, Quarry keeps going
// until the work is done (src/plugins/android/quarrytools.cpp starts and stops it).
package io.qtide;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.os.Build;
import android.os.IBinder;
import android.os.PowerManager;
import android.util.Log;

public class QuarryWork extends Service
{
    private static final String CHANNEL = "quarry.work";
    private static final int ID = 41;
    private static final String EXTRA_TEXT = "text", EXTRA_AWAKE = "awake";
    private static final long LONGEST_MS = 60 * 60 * 1000L;

    private PowerManager.WakeLock mAwake;

    /** Called from C++. awake: also keep going when the screen turns off (for builds). */
    public static void start(Context context, String text, boolean awake)
    {
        Intent i = new Intent(context, QuarryWork.class).putExtra(EXTRA_TEXT, text).putExtra(EXTRA_AWAKE, awake);
        try {
            if (Build.VERSION.SDK_INT >= 26)
                context.startForegroundService(i);
            else
                context.startService(i);
        } catch (RuntimeException e) { // Android doesn't allow it right now: work as before
            Log.w("Quarry", "can't start the background service", e);
        }
    }

    public static void stop(Context context)
    {
        context.stopService(new Intent(context, QuarryWork.class));
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId)
    {
        NotificationManager nm = getSystemService(NotificationManager.class);
        if (Build.VERSION.SDK_INT >= 26) {
            NotificationChannel ch = new NotificationChannel(CHANNEL, "Work in the background",
                                                            NotificationManager.IMPORTANCE_LOW);
            ch.setDescription("Shown while Quarry builds, runs or debugs behind another app");
            nm.createNotificationChannel(ch);
        }
        Intent open = getPackageManager().getLaunchIntentForPackage(getPackageName());
        PendingIntent pi = open == null ? null
            : PendingIntent.getActivity(this, 2, open, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_IMMUTABLE);
        String text = intent == null ? "" : intent.getStringExtra(EXTRA_TEXT);
        Notification.Builder b = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(this, CHANNEL)
                                                             : new Notification.Builder(this);
        startForeground(ID, b.setContentTitle(text)
            .setContentText("Quarry keeps going in the background until this is done.")
            .setSmallIcon(android.R.drawable.stat_notify_sync_noanim)
            .setContentIntent(pi).setOngoing(true).setShowWhen(false).build());

        boolean awake = intent != null && intent.getBooleanExtra(EXTRA_AWAKE, false);
        if (awake && mAwake == null) {
            mAwake = getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "Quarry:build");
            mAwake.acquire(LONGEST_MS);
        } else if (!awake) {
            release();
        }
        return START_NOT_STICKY;
    }

    private void release()
    {
        if (mAwake != null && mAwake.isHeld())
            mAwake.release();
        mAwake = null;
    }

    @Override
    public void onDestroy()
    {
        release();
        super.onDestroy();
    }

    @Override
    public IBinder onBind(Intent intent) { return null; }
}
