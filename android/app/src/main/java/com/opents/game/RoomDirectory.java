// SPDX-License-Identifier: GPL-3.0-or-later
package com.opents.game;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import org.json.JSONArray;
import org.json.JSONObject;

final class RoomDirectory {
    static String request(String method, String id, String token, String name,
            String map, int protocol, int players, int capacity) {
        if (BuildConfig.ROOM_DIRECTORY_URL.isEmpty() && BuildConfig.GAME_RELAY_URL.isEmpty()) return "!Public directory has no server configured.";
        HttpURLConnection connection = null;
        try {
            boolean browse = method.equals("GET");
            String origin = BuildConfig.GAME_RELAY_URL.isEmpty() ? BuildConfig.ROOM_DIRECTORY_URL : BuildConfig.GAME_RELAY_URL;
            connection = (HttpURLConnection) new URL(origin + "/rooms"
                    + (browse ? "" : "/" + id)).openConnection();
            connection.setInstanceFollowRedirects(false);
            connection.setConnectTimeout(4000);
            connection.setReadTimeout(4000);
            connection.setRequestMethod(method);
            if (!browse) connection.setRequestProperty("Authorization", "Bearer " + token);
            if (method.equals("PUT")) {
                JSONObject data = new JSONObject();
                data.put("name", name);
                data.put("map", map);
                data.put("protocol", protocol);
                data.put("players", players);
                data.put("capacity", capacity);
                byte[] bytes = data.toString().getBytes(StandardCharsets.UTF_8);
                connection.setDoOutput(true);
                connection.setRequestProperty("Content-Type", "application/json");
                connection.setFixedLengthStreamingMode(bytes.length);
                try (java.io.OutputStream out = connection.getOutputStream()) { out.write(bytes); }
            }
            int status = connection.getResponseCode();
            if (status < 200 || status >= 300) return "!Room directory returned HTTP " + status + ".";
            if (!browse) return "";
            ByteArrayOutputStream data = new ByteArrayOutputStream();
            try (InputStream input = connection.getInputStream()) {
                byte[] buffer = new byte[4096];
                int size;
                while ((size = input.read(buffer)) != -1) {
                    if (data.size() + size > 65536) return "!Room list is too large.";
                    data.write(buffer, 0, size);
                }
            }
            JSONArray rooms = new JSONArray(data.toString("UTF-8"));
            StringBuilder result = new StringBuilder();
            for (int i = 0; i < rooms.length(); i++) {
                JSONObject room = rooms.getJSONObject(i);
                int count = room.getInt("players"), max = room.getInt("capacity");
                String host = room.getString("host");
                if (room.getInt("protocol") != protocol || count < 1 || max > 8 || count >= max
                        || !(host.matches("[0-9.]{7,15}") || (host.equals("relay") && room.getString("id").matches("[a-f0-9]{32}")))) continue;
                result.append(host.equals("relay") ? "relay:" + room.getString("id") : host).append('\t')
                      .append(display(room.getString("name"))).append(" / ")
                      .append(display(room.getString("map"))).append(" (")
                      .append(count).append('/').append(max).append(")\n");
            }
            return result.toString();
        } catch (Exception error) {
            return "!Could not reach the public room directory.";
        } finally {
            if (connection != null) connection.disconnect();
        }
    }

    private static String display(String text) {
        return text.replaceAll("[^ -~]", " ");
    }
}
