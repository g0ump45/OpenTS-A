package com.opents.game;

import android.app.NativeActivity;
import android.graphics.Bitmap;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.ViewGroup;
import android.view.PointerIcon;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

public class GameActivity extends NativeActivity {
    public String roomDirectoryRequest(String method, String id, String token, String name,
            String map, int protocol, int players, int capacity) {
        if (method.startsWith("PROFILE_")) {
            return PublicProfile.request(this, method, name);
        }
        return RoomDirectory.request(method, id, token, name, map, protocol, players, capacity);
    }

    public GameRelay openGameRelay(String origin, String room, String token, String joinKey, boolean host) {
        return new GameRelay(this, BuildConfig.GAME_RELAY_URL, room, token, joinKey, host);
    }

    public boolean hasGameRelay() { return !BuildConfig.GAME_RELAY_URL.isEmpty(); }

    private PointerIcon transparentPointer;

    private void hideSystemPointer() {
        if (transparentPointer == null) {
            Bitmap blank = Bitmap.createBitmap(16, 16, Bitmap.Config.ARGB_8888);
            transparentPointer = PointerIcon.create(blank, 0, 0);
        }
        applyPointer(getWindow().getDecorView(), transparentPointer);
    }
    private void applyPointer(View view, PointerIcon icon) {
        view.setPointerIcon(icon);
        if (view instanceof ViewGroup) {
            ViewGroup group = (ViewGroup)view;
            for (int i = 0; i < group.getChildCount(); ++i) applyPointer(group.getChildAt(i), icon);
        }
    }
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        hideSystemBars();
        hideSystemPointer();
    }

    @Override protected void onResume() {
        super.onResume();
        hideSystemBars();
        hideSystemPointer();
    }

    @Override public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (focused) { hideSystemBars(); hideSystemPointer(); }
    }

    private void hideSystemBars() {
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            WindowInsetsController controller = getWindow().getInsetsController();
            if (controller != null) {
                controller.setSystemBarsBehavior(
                    WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                controller.hide(WindowInsets.Type.systemBars());
            }
        } else {
            getWindow().getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        }
    }
}
