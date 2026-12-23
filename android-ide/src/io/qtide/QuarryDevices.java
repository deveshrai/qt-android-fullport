// Quarry: finding Android devices to run apps on, through Android's own service discovery.
//
// Wireless debugging (Developer options) advertises two DNS-SD services on the Wi-Fi network:
// _adb-tls-connect._tcp while it is on, and _adb-tls-pairing._tcp while a "Pair device" screen
// is open. Apps can't send the multicast queries themselves, so NsdManager does it. Quarry's
// C++ side polls snapshot() and runs adb (pair, connect) with what it finds.
//
// Pairing this device with itself: the pairing code is shown in a Settings dialog that closes
// when Quarry comes to the front, so Quarry asks for it in a notification with a reply field.
package io.qtide;

import android.app.Activity;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.RemoteInput;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.net.nsd.NsdManager;
import android.net.nsd.NsdServiceInfo;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;

import java.net.InetAddress;
import java.net.NetworkInterface;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

public class QuarryDevices
{
    public static final String CONNECT = "_adb-tls-connect._tcp";
    public static final String PAIRING = "_adb-tls-pairing._tcp";

    private static final String CHANNEL = "quarry-pairing";
    private static final int NOTIFICATION = 7301;
    private static final String KEY_CODE = "code";
    private static final String ACTION_CODE = "io.qtide.PAIRING_CODE";

    private static class Found
    {
        String type, name, host = "", port = "", label = "";
        boolean self;
        boolean fresh;  // resolved since discovery (re)started
        long lostAt;    // when discovery last reported it gone, 0 while it's there
    }

    // A device whose connect record lapses stays listed this long: phones in power saving
    // often miss the multicast queries that would refresh it, while its port still works.
    private static final long KEEP_LOST_MS = 10 * 60 * 1000;

    private static NsdManager s_nsd;
    private static Context s_context;
    private static final Map<String, Found> s_found = new LinkedHashMap<>();
    private static final List<NsdManager.DiscoveryListener> s_listeners = new ArrayList<>();
    private static final ArrayDeque<NsdServiceInfo> s_toResolve = new ArrayDeque<>();
    private static final java.util.HashSet<String> s_queued = new java.util.HashSet<>();
    private static final Handler s_handler = new Handler(Looper.getMainLooper());
    private static boolean s_resolving;
    private static String s_pairingCode;
    private static boolean s_askingCode, s_codePosted;
    private static String s_status = "";

    private static String key(String type, String name) { return type + "/" + name; }

    // Starts looking (again). Safe to call repeatedly.
    public static synchronized void start(Context context)
    {
        if (s_nsd != null)
            return;
        s_context = context.getApplicationContext();
        s_nsd = (NsdManager) s_context.getSystemService(Context.NSD_SERVICE);
        if (s_nsd == null)
            return;
        s_found.clear();
        s_queued.clear();
        s_status = "";
        s_handler.post(() -> {
            for (String type : new String[] {CONNECT, PAIRING})
                discover(type);
        });
    }

    // Starts asking afresh, keeping what was found: Android queries often at first and then
    // less and less, so a dialog that opens after a while would wait long for answers.
    public static synchronized void refresh(Context context)
    {
        if (s_nsd == null) {
            start(context);
            return;
        }
        stopListeners();
        for (Found f : s_found.values())
            f.fresh = false;
        s_handler.post(() -> {
            synchronized (QuarryDevices.class) {
                if (s_nsd == null)
                    return;
                for (String type : new String[] {CONNECT, PAIRING})
                    discover(type);
            }
        });
    }

    private static void stopListeners()
    {
        for (NsdManager.DiscoveryListener l : s_listeners) {
            try {
                s_nsd.stopServiceDiscovery(l);
            } catch (RuntimeException e) {
                // not running any more
            }
        }
        s_listeners.clear();
        s_toResolve.clear();
        s_queued.clear();
        s_resolving = false;
    }

    public static synchronized void stop()
    {
        if (s_nsd == null)
            return;
        stopListeners();
        s_found.clear();
        s_nsd = null;
    }

    // One line per service found: type, name, host, port, "self" or "", separated by tabs.
    // A first line "#status\t<text>" reports a discovery failure.
    public static synchronized String snapshot()
    {
        StringBuilder out = new StringBuilder();
        if (!s_status.isEmpty())
            out.append("#status\t").append(s_status).append('\n');
        long now = System.currentTimeMillis();
        s_found.values().removeIf(f -> f.lostAt != 0 && now - f.lostAt > KEEP_LOST_MS);
        for (Found f : s_found.values()) {
            out.append(f.type).append('\t').append(f.name).append('\t').append(f.host)
               .append('\t').append(f.port).append('\t').append(f.self ? "self" : "")
               .append('\t').append(f.label).append('\n');
        }
        return out.toString();
    }

    private static void discover(final String type)
    {
        NsdManager.DiscoveryListener l = new NsdManager.DiscoveryListener() {
            @Override public void onDiscoveryStarted(String t) {}
            @Override public void onDiscoveryStopped(String t) {}
            @Override public void onStartDiscoveryFailed(String t, int error)
            {
                synchronized (QuarryDevices.class) { s_status = "discovery failed (" + error + ")"; }
            }
            @Override public void onStopDiscoveryFailed(String t, int error) {}
            @Override public void onServiceFound(NsdServiceInfo info)
            {
                synchronized (QuarryDevices.class) {
                    String k = key(type, info.getServiceName());
                    if (!s_found.containsKey(k)) {
                        Found f = new Found();
                        f.type = type;
                        f.name = info.getServiceName();
                        s_found.put(k, f);
                    }
                    // Once per service: discovery reports the same ones again and again.
                    // Found again after a refresh or a loss, it's resolved again (the port
                    // changes when Wireless debugging is turned off and on).
                    Found f = s_found.get(k);
                    f.lostAt = 0;
                    if (!f.fresh && !s_queued.contains(k)) {
                        s_queued.add(k);
                        s_toResolve.add(info);
                        resolveNext();
                    }
                }
            }
            @Override public void onServiceLost(NsdServiceInfo info)
            {
                synchronized (QuarryDevices.class) {
                    String k = key(type, info.getServiceName());
                    s_queued.remove(k);
                    Found f = s_found.get(k);
                    // A pairing screen that closed is gone for good; a device that stopped
                    // answering is kept for a while (see KEEP_LOST_MS).
                    if (f == null)
                        return;
                    if (type.equals(PAIRING) || f.host.isEmpty()) {
                        s_found.remove(k);
                    } else {
                        f.fresh = false;
                        if (f.lostAt == 0)
                            f.lostAt = System.currentTimeMillis();
                    }
                }
            }
        };
        s_listeners.add(l);
        try {
            s_nsd.discoverServices(type, NsdManager.PROTOCOL_DNS_SD, l);
        } catch (RuntimeException e) {
            synchronized (QuarryDevices.class) { s_status = "discovery failed: " + e.getMessage(); }
        }
    }

    // NsdManager resolves one service at a time on older Androids: queue them.
    private static void resolveNext()
    {
        if (s_resolving || s_nsd == null || s_toResolve.isEmpty())
            return;
        final NsdServiceInfo info = s_toResolve.poll();
        s_resolving = true;
        try {
            s_nsd.resolveService(info, new NsdManager.ResolveListener() {
                @Override public void onResolveFailed(NsdServiceInfo i, int error)
                {
                    synchronized (QuarryDevices.class) {
                        s_resolving = false;
                        String t = i.getServiceType() != null && i.getServiceType().contains("pairing")
                                   ? PAIRING : CONNECT;
                        String k = key(t, i.getServiceName());
                        if (error == NsdManager.FAILURE_ALREADY_ACTIVE) {
                            // Busy: try again in a moment, never in a tight loop.
                            s_toResolve.add(i);
                            s_handler.postDelayed(() -> {
                                synchronized (QuarryDevices.class) { resolveNext(); }
                            }, 500);
                            return;
                        }
                        s_queued.remove(k); // found again later, it's resolved again
                        resolveNext();
                    }
                }
                @Override public void onServiceResolved(NsdServiceInfo i)
                {
                    synchronized (QuarryDevices.class) {
                        s_resolving = false;
                        String type = i.getServiceType();
                        // Resolved types come back as "._adb-tls-connect._tcp" or with a dot.
                        String t = type != null && type.contains("pairing") ? PAIRING : CONNECT;
                        s_queued.remove(key(t, i.getServiceName()));
                        Found f = s_found.get(key(t, i.getServiceName()));
                        if (f != null && i.getHost() != null) {
                            f.host = i.getHost().getHostAddress();
                            f.port = Integer.toString(i.getPort());
                            f.self = isLocal(i.getHost());
                            f.fresh = true;
                            String label = attribute(i, "given_name");
                            if (label.isEmpty())
                                label = attribute(i, "name");
                            if (!label.isEmpty())
                                f.label = label;
                        }
                        resolveNext();
                    }
                }
            });
        } catch (RuntimeException e) {
            s_resolving = false;
        }
    }

    // Wireless debugging's TXT record: given_name (the device name people chose), name (model).
    private static String attribute(NsdServiceInfo info, String key)
    {
        try {
            byte[] v = info.getAttributes().get(key);
            if (v == null)
                return "";
            return new String(v, java.nio.charset.StandardCharsets.UTF_8)
                .replace('\t', ' ').replace('\n', ' ').trim();
        } catch (RuntimeException e) {
            return "";
        }
    }

    private static boolean isLocal(InetAddress address)
    {
        try {
            if (address.isLoopbackAddress())
                return true;
            for (NetworkInterface ni : Collections.list(NetworkInterface.getNetworkInterfaces()))
                for (InetAddress a : Collections.list(ni.getInetAddresses()))
                    if (a.equals(address))
                        return true;
        } catch (Exception e) {
            // no interfaces: not local
        }
        return false;
    }

    // --- This device's own Settings page ---

    public static boolean developerOptionsOn(Context context)
    {
        try {
            return android.provider.Settings.Global.getInt(
                context.getContentResolver(),
                android.provider.Settings.Global.DEVELOPMENT_SETTINGS_ENABLED, 0) != 0;
        } catch (RuntimeException e) {
            return true; // can't tell: let Settings say so
        }
    }

    // Settings › About, where tapping the build number seven times turns Developer options on.
    // Until then Android closes the Developer options page as soon as it's opened.
    public static void openAbout(Context context)
    {
        for (String action : new String[] {android.provider.Settings.ACTION_DEVICE_INFO_SETTINGS,
                                           android.provider.Settings.ACTION_SETTINGS}) {
            try {
                context.startActivity(new Intent(action).addFlags(
                    Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_LAUNCH_ADJACENT
                    | Intent.FLAG_ACTIVITY_MULTIPLE_TASK));
                return;
            } catch (RuntimeException e) {
                // not on this device: the next one
            }
        }
    }

    // Whether Wireless debugging is switched on: known also where the network hides it.
    public static boolean wirelessDebuggingOn(Context context)
    {
        try {
            return android.provider.Settings.Global.getInt(
                context.getContentResolver(), "adb_wifi_enabled", 0) != 0;
        } catch (RuntimeException e) {
            return false; // not readable here
        }
    }

    // Opens Developer options › Wireless debugging, beside Quarry where the screen allows.
    public static boolean openWirelessDebugging(Context activity)
    {
        Intent i = new Intent("android.settings.APPLICATION_DEVELOPMENT_SETTINGS");
        Bundle args = new Bundle();
        args.putString(":settings:fragment_args_key", "toggle_adb_wireless");
        i.putExtra(":settings:fragment_args_key", "toggle_adb_wireless");
        i.putExtra(":settings:show_fragment_args", args);
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_LAUNCH_ADJACENT
                   | Intent.FLAG_ACTIVITY_MULTIPLE_TASK);
        try {
            activity.startActivity(i);
            return true;
        } catch (RuntimeException e) {
            try {
                activity.startActivity(new Intent(android.provider.Settings.ACTION_SETTINGS)
                                           .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
            } catch (RuntimeException e2) {
                return false;
            }
            return true;
        }
    }

    // --- The pairing code, typed into a notification ---

    public static synchronized void askPairingCode(Context context)
    {
        s_askingCode = true;
        s_codePosted = false;
        postPairingNotification(context);
    }

    // Called every second while Quarry waits for a code. The first time, Android asks whether
    // Quarry may show notifications only when one is wanted, and drops what was posted before
    // the answer: post it again once it's allowed.
    public static synchronized void repostPairingNotification(Context context)
    {
        if (s_askingCode && !s_codePosted)
            postPairingNotification(context);
    }

    private static void postPairingNotification(Context context)
    {
        Context app = context.getApplicationContext();
        NotificationManager nm = (NotificationManager) app.getSystemService(Context.NOTIFICATION_SERVICE);
        if (nm == null)
            return;
        if (Build.VERSION.SDK_INT >= 26) {
            NotificationChannel ch = new NotificationChannel(
                CHANNEL, "Pairing", NotificationManager.IMPORTANCE_HIGH);
            ch.setDescription("The wireless debugging pairing code");
            nm.createNotificationChannel(ch);
        }
        RemoteInput input = new RemoteInput.Builder(KEY_CODE).setLabel("6-digit pairing code").build();
        Intent intent = new Intent(ACTION_CODE).setClass(app, PairingReceiver.class);
        int flags = PendingIntent.FLAG_UPDATE_CURRENT | (Build.VERSION.SDK_INT >= 31 ? PendingIntent.FLAG_MUTABLE : 0);
        PendingIntent pi = PendingIntent.getBroadcast(app, 1, intent, flags);
        Notification.Action action = new Notification.Action.Builder(
            android.R.drawable.ic_menu_edit, "Enter code", pi).addRemoteInput(input).build();
        Notification.Builder b = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(app, CHANNEL)
                                                             : new Notification.Builder(app);
        b.setSmallIcon(android.R.drawable.stat_sys_data_bluetooth)
         .setContentTitle("Pair Quarry with this device")
         .setContentText("In Wireless debugging, tap \"Pair device with pairing code\", then enter the code here")
         .setStyle(new Notification.BigTextStyle().bigText(
             "In Settings › Developer options › Wireless debugging, tap \"Pair device with pairing code\". "
             + "Then pull down this notification and enter the 6-digit code it shows."))
         .addAction(action)
         .setOnlyAlertOnce(true)
         .setAutoCancel(true);
        if (nm.areNotificationsEnabled()) {
            nm.notify(NOTIFICATION, b.build());
            s_codePosted = true;
        }
    }

    public static boolean notificationsAllowed(Context context)
    {
        NotificationManager nm = (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
        return nm == null || nm.areNotificationsEnabled();
    }

    public static void openNotificationSettings(Context context)
    {
        try {
            context.startActivity(new Intent(android.provider.Settings.ACTION_APP_NOTIFICATION_SETTINGS)
                .putExtra(android.provider.Settings.EXTRA_APP_PACKAGE, context.getPackageName())
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
        } catch (RuntimeException e) {
            // no such page: the code can still be typed into Quarry
        }
    }

    public static synchronized void cancelPairingNotification(Context context)
    {
        s_askingCode = false;
        NotificationManager nm = (NotificationManager) context.getApplicationContext()
                                     .getSystemService(Context.NOTIFICATION_SERVICE);
        if (nm != null)
            nm.cancel(NOTIFICATION);
    }

    // The code typed into the notification since the last call, or "".
    public static synchronized String takePairingCode()
    {
        String c = s_pairingCode == null ? "" : s_pairingCode;
        s_pairingCode = null;
        return c;
    }

    public static class PairingReceiver extends BroadcastReceiver
    {
        @Override
        public void onReceive(Context context, Intent intent)
        {
            Bundle results = RemoteInput.getResultsFromIntent(intent);
            CharSequence code = results != null ? results.getCharSequence(KEY_CODE) : null;
            if (code != null) {
                synchronized (QuarryDevices.class) {
                    s_pairingCode = code.toString().replaceAll("[^0-9]", "");
                }
            }
            // Replace the reply spinner with a short note; Quarry finishes the pairing.
            NotificationManager nm = (NotificationManager) context.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm == null)
                return;
            Notification.Builder b = Build.VERSION.SDK_INT >= 26 ? new Notification.Builder(context, CHANNEL)
                                                                 : new Notification.Builder(context);
            b.setSmallIcon(android.R.drawable.stat_sys_data_bluetooth)
             .setContentTitle("Pairing Quarry…")
             .setContentText("You can go back to Quarry")
             .setTimeoutAfter(8000)
             .setAutoCancel(true);
            nm.notify(NOTIFICATION, b.build());
        }
    }
}
