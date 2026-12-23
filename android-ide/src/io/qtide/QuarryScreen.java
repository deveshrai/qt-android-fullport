// Quarry: the size of the screen it is on, for the IDE's scale (src/app/qtide_android.cpp).
package io.qtide;

import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Rect;
import android.os.Build;
import android.util.DisplayMetrics;
import android.view.WindowManager;

public class QuarryScreen
{
    // "<shorter side in dp> <font scale>" of the whole display, not Quarry's share of it.
    public static String metrics(Context context)
    {
        DisplayMetrics m = context.getResources().getDisplayMetrics();
        Configuration c = context.getResources().getConfiguration();
        int w = m.widthPixels, h = m.heightPixels;
        try {
            if (Build.VERSION.SDK_INT >= 30) {
                Rect r = context.getSystemService(WindowManager.class).getMaximumWindowMetrics().getBounds();
                w = r.width();
                h = r.height();
            }
        } catch (RuntimeException e) {
            // not a visual context yet: the window's size will do
        }
        if (m.density <= 0 || w <= 0 || h <= 0)
            return "0 1";
        return Math.min(w, h) / m.density + " " + c.fontScale;
    }
}
