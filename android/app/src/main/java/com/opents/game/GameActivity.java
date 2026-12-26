package com.opents.game;

import android.app.AlertDialog;
import android.app.NativeActivity;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Intent;
import android.net.Uri;
import android.widget.Toast;
import android.text.InputFilter;
import android.text.InputType;
import android.view.WindowManager;
import android.widget.EditText;
import android.graphics.Bitmap;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.InputDevice;
import android.view.ViewGroup;
import android.view.PointerIcon;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

public class GameActivity extends NativeActivity {
    private volatile String chatResult = "";
    private AlertDialog chatDialog;

    private String chatInput(String method, String title) {
        if (method.equals("CHAT_POLL")) return chatResult;
        if (method.equals("CHAT_CANCEL")) {
            runOnUiThread(() -> { if (chatDialog != null) chatDialog.dismiss(); });
            return "";
        }
        chatResult = "";
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed()) {
                chatResult = "cancel";
                return;
            }
            MultiplayerText words = new MultiplayerText(this);
            EditText input = new EditText(this);
            input.setSingleLine(true);
            input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES);
            input.setFilters(new InputFilter[] { new InputFilter.LengthFilter(72) });
            chatDialog = new AlertDialog.Builder(this).setTitle(words.get(title)).setView(input)
                .setPositiveButton(method.equals("CHAT_PLAYER_NAME") ? words.get("Save") : method.equals("CHAT_ROOM_CODE") ? words.get("Join") : words.get("Send"), (dialog, which) -> chatResult = "send:" + input.getText())
                .setNegativeButton(words.get("Cancel"), null).create();
            chatDialog.setOnDismissListener(dialog -> {
                if (chatResult.isEmpty()) chatResult = "cancel";
                chatDialog = null;
            });
            input.requestFocus();
            chatDialog.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
            chatDialog.show();
        });
        return "";
    }

    public String roomDirectoryRequest(String method, String id, String token, String name,
            String map, int protocol, int players, int capacity) {
        if (method.equals("CONTROLLER_CONNECTED")) {
            return InputDevice.getDevice(Integer.parseInt(name)) != null ? "yes" : "";
        }
        if (method.equals("CHAT_COPY_ROOM")) {
            runOnUiThread(() -> {
                ClipboardManager clipboard = getSystemService(ClipboardManager.class);
                if (clipboard != null) clipboard.setPrimaryClip(ClipData.newPlainText(new MultiplayerText(this).get("OpenTS-A room code"), name));
            });
            return "";
        }
        if (method.equals("CHAT_REPORT")) {
            runOnUiThread(() -> {
                Uri draft = Uri.parse("mailto:g0ump45digital@gmail.com?subject=" + Uri.encode(new MultiplayerText(this).get("OpenTS-A chat report"))
                    + "&body=" + Uri.encode(name));
                try {
                    startActivity(new Intent(Intent.ACTION_SENDTO, draft));
                } catch (ActivityNotFoundException error) {
                    Toast.makeText(this, new MultiplayerText(this).get("No email app is available."), Toast.LENGTH_LONG).show();
                }
            });
            return "";
        }
        if (method.startsWith("CHAT_")) return chatInput(method, name);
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
    // NativeActivity's framework loader does not register the library with this
    // Java class loader. Explicit loading makes the Back callback's JNI entry
    // available as well as the framework's NativeActivity entry point.
    static { System.loadLibrary("GameD"); }
    private native void requestGameOptions();
    @Override public boolean dispatchKeyEvent(android.view.KeyEvent event) {
        if (event.getKeyCode() == android.view.KeyEvent.KEYCODE_BACK) {
            if (event.getAction() == android.view.KeyEvent.ACTION_UP && !event.isCanceled()) requestGameOptions();
            return true;
        }
        return super.dispatchKeyEvent(event);
    }
    @Override public void onBackPressed() { requestGameOptions(); }
    public void commandFeedback() {
        runOnUiThread(() -> getWindow().getDecorView().performHapticFeedback(android.view.HapticFeedbackConstants.VIRTUAL_KEY));
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        if (Build.VERSION.SDK_INT >= 33) {
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT, this::requestGameOptions);
        }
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
