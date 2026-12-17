package com.generalsx.zerohour;

import android.app.Activity;
import android.content.Context;
import android.content.res.Configuration;
import android.view.Window;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsControllerCompat;

/**
 * The launcher's appearance (Interface -> Appearance): the standard dark look by default, the
 * "navy" (navy and gold) or "day" (light) palette, "system" (follows the phone), or one of the
 * five AIO HUB PSM themes -- red, blue, jade, thingyan, gold. Launcher only; the game is never
 * affected.
 *
 * A palette is a set of colours named like the standard ones with a prefix (colors_palettes.xml,
 * colors_aio_palettes.xml): UiKit.color() maps a standard colour to the chosen palette, and
 * apply() sets the matching Material theme, so screens keep naming the standard colours.
 */
final class ThemeHelper {
    static final int STANDARD = 0;
    static final int NAVY = 1;
    static final int DAY = 2;
    static final int SYSTEM = 3;
    static final int AIO_RED = 4;
    static final int AIO_BLUE = 5;
    static final int AIO_JADE = 6;
    static final int AIO_THINGYAN = 7;
    static final int AIO_GOLD = 8;
    private static final String PREF_MODE = "launcher_theme_mode";
    private static final String[] PREFIXES = {
        null, "gzh_navy_", "gzh_day_", null,
        "gzh_aio_red_", "gzh_aio_blue_", "gzh_aio_jade_", "gzh_aio_thingyan_", "gzh_aio_gold_"
    };
    private static final android.util.SparseIntArray[] CACHES = new android.util.SparseIntArray[9];
    static {
        for (int i = 0; i < CACHES.length; i++) {
            CACHES[i] = new android.util.SparseIntArray();
        }
    }
    private ThemeHelper() {}

    static int getMode(Context context) {
        int stored = context.getSharedPreferences(LocaleHelper.PREFS_NAME, Context.MODE_PRIVATE)
            .getInt(PREF_MODE, STANDARD);
        return stored >= STANDARD && stored <= AIO_GOLD ? stored : STANDARD;
    }

    static void setMode(Context context, int mode) {
        if (mode < STANDARD || mode > AIO_GOLD) {
            throw new IllegalArgumentException("Unsupported launcher theme");
        }
        context.getSharedPreferences(LocaleHelper.PREFS_NAME, Context.MODE_PRIVATE)
            .edit().putInt(PREF_MODE, mode).apply();
    }

    /** The palette in use (SYSTEM resolved against the phone). */
    static int palette(Context context) {
        int mode = getMode(context);
        if (mode != SYSTEM) {
            return mode;
        }
        int night = context.getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK;
        return night == Configuration.UI_MODE_NIGHT_NO ? DAY : STANDARD;
    }

    /** The colour resource to use for a standard gzh_* colour under the chosen palette. */
    static int mapColor(Context context, int colorRes) {
        int palette = palette(context);
        if (palette == STANDARD || PREFIXES[palette] == null) {
            return colorRes;
        }
        android.util.SparseIntArray cache = CACHES[palette];
        synchronized (cache) {
            int mapped = cache.get(colorRes, 0);
            if (mapped == 0) {
                android.content.res.Resources res = context.getResources();
                String name = res.getResourceEntryName(colorRes);
                mapped = colorRes;
                if (name.startsWith("gzh_")) {
                    int id = res.getIdentifier(PREFIXES[palette] + name.substring(4),
                        "color", context.getPackageName());
                    if (id != 0) {
                        mapped = id;
                    }
                }
                cache.put(colorRes, mapped);
            }
            return mapped;
        }
    }

    static void apply(Activity activity) {
        switch (palette(activity)) {
            case NAVY: activity.setTheme(R.style.Theme_GeneralsZHSettingsNavy); break;
            case DAY: activity.setTheme(R.style.Theme_GeneralsZHSettingsLight); break;
            case AIO_RED: activity.setTheme(R.style.Theme_GeneralsZHSettingsRed); break;
            case AIO_BLUE: activity.setTheme(R.style.Theme_GeneralsZHSettingsBlue); break;
            case AIO_JADE: activity.setTheme(R.style.Theme_GeneralsZHSettingsJade); break;
            case AIO_THINGYAN: activity.setTheme(R.style.Theme_GeneralsZHSettingsThingyan); break;
            case AIO_GOLD: activity.setTheme(R.style.Theme_GeneralsZHSettingsGold); break;
            default: activity.setTheme(R.style.Theme_GeneralsZHSettings); break;
        }
    }

    static void applyBars(Activity activity) {
        Window window = activity.getWindow();
        WindowInsetsControllerCompat controller =
            WindowCompat.getInsetsController(window, window.getDecorView());
        boolean light = palette(activity) == DAY;
        controller.setAppearanceLightStatusBars(light);
        controller.setAppearanceLightNavigationBars(light);
    }
}
