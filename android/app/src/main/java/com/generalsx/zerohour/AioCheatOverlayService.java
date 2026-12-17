package com.generalsx.zerohour;

import android.app.Activity;
import android.app.Application;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Environment;
import android.os.Bundle;
import android.os.IBinder;
import android.provider.Settings;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;

/**
 * AIO HUB PSM: the round floating "AIO Cheat" overlay icon (Android overlay window,
 * TYPE_APPLICATION_OVERLAY -- needs the "Display over other apps" permission, asked
 * for on the Setup Home AIO Cheat Menu card and at app entry).
 *
 * Drag it anywhere; a plain tap writes the aio_cheat_open marker into both games'
 * user-data folders and the engine (CheatMenu.cpp, EnsureFloatingCheatButton) polls
 * for it and toggles the AIO Hub PSM cheat panel. Position is remembered.
 */
public class AioCheatOverlayService extends Service {
    static final String OPEN_MARKER = "aio_cheat_open";
    private static final String PREFS = "aio_cheat_overlay";
    private static boolean running;

    private WindowManager windowManager;
    private Application.ActivityLifecycleCallbacks lifecycleCallbacks;
    // The service is only ever started while an app activity is already in front
    // (Setup onResume / switch / size bar), so that activity counts as the first one;
    // without this, Setup stopping as the game starts would read as "app left".
    private int startedActivities = 1;
    private TextView icon;
    private WindowManager.LayoutParams params;

    static boolean isRunning() {
        return running;
    }

    static boolean canDraw(Context ctx) {
        return Settings.canDrawOverlays(ctx);
    }

    static void start(Context ctx) {
        if (canDraw(ctx)) {
            ctx.startService(new Intent(ctx, AioCheatOverlayService.class));
        }
    }

    static void stop(Context ctx) {
        ctx.stopService(new Intent(ctx, AioCheatOverlayService.class));
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        return START_STICKY;
    }

    @Override
    public void onCreate() {
        super.onCreate();
        running = true;
        windowManager = (WindowManager) getSystemService(WINDOW_SERVICE);

        float density = getResources().getDisplayMetrics().density;
        int sizeDp = getSharedPreferences("generalszh_setup", MODE_PRIVATE)
            .getInt("aio_cheat_icon_size", 68);
        sizeDp = Math.max(44, Math.min(110, sizeDp));
        int size = Math.round(sizeDp * density);

        GradientDrawable bg = new GradientDrawable();
        bg.setShape(GradientDrawable.OVAL);
        bg.setColor(Color.rgb(8, 8, 8));
        bg.setStroke(Math.round(3 * density), Color.rgb(255, 190, 1));

        icon = new TextView(this);
        icon.setText("AIO\nCheat");
        icon.setTextColor(Color.rgb(255, 190, 1));
        icon.setTextSize(Math.max(9, sizeDp * 13 / 68));
        icon.setTypeface(Typeface.DEFAULT_BOLD);
        icon.setGravity(Gravity.CENTER);
        icon.setBackground(bg);

        SharedPreferences prefs = getSharedPreferences(PREFS, MODE_PRIVATE);
        int screenW = getResources().getDisplayMetrics().widthPixels;
        int defaultX = Math.max(0, screenW - size - Math.round(16 * density));
        int defaultY = Math.round(80 * density);

        params = new WindowManager.LayoutParams(
            size, size,
            WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE,
            PixelFormat.TRANSLUCENT);
        params.gravity = Gravity.TOP | Gravity.START;
        params.x = prefs.getInt("x", defaultX);
        params.y = prefs.getInt("y", defaultY);

        icon.setOnTouchListener(new View.OnTouchListener() {
            private int startX, startY;
            private float touchX, touchY;
            private boolean moved;

            @Override
            public boolean onTouch(View v, MotionEvent event) {
                switch (event.getAction()) {
                    case MotionEvent.ACTION_DOWN:
                        startX = params.x;
                        startY = params.y;
                        touchX = event.getRawX();
                        touchY = event.getRawY();
                        moved = false;
                        return true;
                    case MotionEvent.ACTION_MOVE: {
                        int dx = Math.round(event.getRawX() - touchX);
                        int dy = Math.round(event.getRawY() - touchY);
                        if (Math.abs(dx) > 12 || Math.abs(dy) > 12) {
                            moved = true;
                        }
                        if (moved) {
                            params.x = Math.max(0, startX + dx);
                            params.y = Math.max(0, startY + dy);
                            windowManager.updateViewLayout(icon, params);
                        }
                        return true;
                    }
                    case MotionEvent.ACTION_UP:
                        if (moved) {
                            getSharedPreferences(PREFS, MODE_PRIVATE).edit()
                                .putInt("x", params.x).putInt("y", params.y).apply();
                        } else {
                            writeOpenMarker();
                        }
                        return true;
                    default:
                        return false;
                }
            }
        });

        windowManager.addView(icon, params);

        // AIO HUB PSM: the icon lives only while the app is in front. Home, Back, or
        // switching to another app stops the last started activity -> hide and stop.
        // SetupActivity restarts the service when the app comes back (onResume).
        lifecycleCallbacks = new Application.ActivityLifecycleCallbacks() {
            @Override public void onActivityCreated(Activity a, Bundle b) {}
            @Override public void onActivityStarted(Activity a) { startedActivities++; }
            @Override public void onActivityResumed(Activity a) {}
            @Override public void onActivityPaused(Activity a) {}
            @Override public void onActivityStopped(Activity a) {
                startedActivities--;
                if (startedActivities <= 0) {
                    stopSelf();
                }
            }
            @Override public void onActivitySaveInstanceState(Activity a, Bundle b) {}
            @Override public void onActivityDestroyed(Activity a) {}
        };
        getApplication().registerActivityLifecycleCallbacks(lifecycleCallbacks);
    }

    /** The engine polls for this marker and toggles the cheat panel. */
    private void writeOpenMarker() {
        File[] dirs = new File[] {
            new File(Environment.getExternalStorageDirectory(),
                "Generals/Command and Conquer Generals Data"),
            DataPackInstaller.userDataDir()
        };
        for (File dir : dirs) {
            try {
                dir.mkdirs();
                File marker = new File(dir, OPEN_MARKER);
                if (!marker.isFile()) {
                    new FileOutputStream(marker).close();
                }
            } catch (Exception ignored) {
            }
        }
    }

    @Override
    public void onDestroy() {
        running = false;
        if (lifecycleCallbacks != null) {
            getApplication().unregisterActivityLifecycleCallbacks(lifecycleCallbacks);
            lifecycleCallbacks = null;
        }
        if (icon != null && windowManager != null) {
            try {
                windowManager.removeView(icon);
            } catch (Exception ignored) {
            }
            icon = null;
        }
        super.onDestroy();
    }
}
