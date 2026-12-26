// SPDX-License-Identifier: GPL-3.0-or-later
package com.opents.game;

import android.content.Context;
import android.content.SharedPreferences;
import java.util.ArrayDeque;
import java.util.concurrent.TimeUnit;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.Response;
import okhttp3.WebSocket;
import okhttp3.WebSocketListener;
import okio.ByteString;
import org.json.JSONObject;

final class GameRelay extends WebSocketListener {
    private static final OkHttpClient CLIENT = new OkHttpClient.Builder()
            .connectTimeout(5, TimeUnit.SECONDS)
            .pingInterval(20, TimeUnit.SECONDS)
            .build();
    private static final int MAX_PACKET = 1400;
    private static final int MAX_QUEUED = 256;
    private static final int MAX_SEND_BYTES = 128 * 1024;
    private final ArrayDeque<byte[]> lobby = new ArrayDeque<>();
    private final ArrayDeque<byte[]> game = new ArrayDeque<>();
    private final WebSocket socket;
    private final SharedPreferences profilePreferences;
    private int seat = -1;
    private boolean closed;

    GameRelay(Context context, String origin, String room, String token, String joinKey, boolean host) {
        if (!origin.matches("https://[A-Za-z0-9.-]+(:[0-9]+)?")
                || !room.matches("[a-f0-9]{32}") || !token.matches("[a-f0-9]{64}")
                || (host && !joinKey.matches("[a-f0-9]{64}"))) {
            throw new IllegalArgumentException("Invalid relay details");
        }
        Request.Builder request = new Request.Builder().url(origin + "/relay/" + room)
                .header("Authorization", "Bearer " + token);
        if (host) request.header("X-Relay-Role", "host").header("X-Relay-Join-Key", joinKey);
        profilePreferences = PublicProfile.preferences(context);
        socket = CLIENT.newWebSocket(request.build(), this);
    }

    synchronized int seat() { return closed ? -2 : seat; }

    @Override public synchronized void onMessage(WebSocket ws, String text) {
        if (closed || seat >= 0) return;
        try {
            int assigned = new JSONObject(text).getInt("seat");
            if (assigned < 0 || assigned > 7) throw new IllegalArgumentException();
            seat = assigned;
        } catch (Exception invalid) {
            close();
        }
    }

    @Override public synchronized void onMessage(WebSocket ws, ByteString packet) {
        if (closed || seat < 0 || packet.size() < 3 || packet.size() > MAX_PACKET + 2) return;
        int sender = packet.getByte(0) & 255, channel = packet.getByte(1) & 255;
        if (sender > 7 || sender == seat || channel > 1) return;
        ArrayDeque<byte[]> queue = channel == 0 ? lobby : game;
        if (queue.size() == MAX_QUEUED) queue.removeFirst();
        queue.addLast(packet.toByteArray());
    }

    synchronized byte[] receive(int channel) {
        if (closed || (channel != 0 && channel != 1)) return null;
        return (channel == 0 ? lobby : game).pollFirst();
    }

    synchronized boolean send(byte[] packet) {
        return !closed && seat >= 0 && packet.length >= 3 && packet.length <= MAX_PACKET + 2
                && socket.queueSize() + packet.length <= MAX_SEND_BYTES
                && socket.send(ByteString.of(packet));
    }

    synchronized boolean matchEvent(String type, String first, String second) {
        if (closed || seat < 0) return false;
        try {
            JSONObject data = new JSONObject().put("type", type);
            if (type.equals("started")) {
                data.put("map", first).put("spectator", second.equals("yes"));
                data.put("profile", profilePreferences.getString("id", ""));
                data.put("profileKey", profilePreferences.getString("key", ""));
            }
            else if (type.equals("result")) data.put("outcome", first).put("reason", second);
            else return false;
            return socket.send(data.toString());
        } catch (Exception invalid) {
            return false;
        }
    }

    synchronized void close() {
        if (closed) return;
        clear();
        if (!socket.close(1000, null)) socket.cancel();
    }

    private void clear() {
        closed = true;
        lobby.clear();
        game.clear();
    }

    @Override public synchronized void onClosing(WebSocket ws, int code, String reason) {
        clear();
        ws.close(code, null);
    }

    @Override public synchronized void onFailure(WebSocket ws, Throwable error, Response response) {
        clear();
    }
}
