// SPDX-License-Identifier: GPL-3.0-or-later
package com.opents.game;

import android.content.Context;
import android.content.SharedPreferences;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;
import org.json.JSONArray;
import org.json.JSONObject;

final class PublicProfile {
    private static final SecureRandom RANDOM = new SecureRandom();

    private static String token(int size) {
        byte[] bytes = new byte[size];
        RANDOM.nextBytes(bytes);
        StringBuilder text = new StringBuilder(size * 2);
        for (byte value : bytes) {
            text.append(Character.forDigit((value & 255) >>> 4, 16));
            text.append(Character.forDigit(value & 15, 16));
        }
        return text.toString();
    }

    static SharedPreferences preferences(Context context) {
        return context.getSharedPreferences("public-profile", Context.MODE_PRIVATE);
    }

    private static JSONObject savedProfiles(SharedPreferences prefs) throws Exception {
        JSONObject saved = new JSONObject(prefs.getString("saved", "{}"));
        String oldId = prefs.getString("id", "");
        String oldKey = prefs.getString("key", "");
        if (!oldId.isEmpty() && !oldKey.isEmpty() && !saved.has(oldId)) {
            saved.put(oldId, new JSONObject().put("key", oldKey).put("name", prefs.getString("name", "Saved profile")));
        }
        return saved;
    }

    static synchronized String request(Context context, String operation, String name) {
        SharedPreferences prefs = preferences(context);
        try {
            if (operation.equals("PROFILE_ID")) return prefs.getString("id", "");
            if (operation.equals("PROFILE_SELECTED")) return prefs.getString("name", "");
            if (operation.equals("PROFILE_LIST")) {
                JSONObject saved = savedProfiles(prefs);
                StringBuilder list = new StringBuilder();
                java.util.Iterator<String> ids = saved.keys();
                while (ids.hasNext()) {
                    String id = ids.next();
                    list.append(id).append('\t').append(display(saved.getJSONObject(id).getString("name"))).append('\n');
                }
                return list.toString();
            }
            if (operation.equals("PROFILE_SELECT")) {
                if (name.isEmpty()) {
                    return prefs.edit().remove("id").remove("key").remove("name")
                        .putString("saved", savedProfiles(prefs).toString()).commit() ? "" : "!Could not save selection.";
                }
                JSONObject saved = savedProfiles(prefs);
                JSONObject profile = saved.getJSONObject(name);
                return prefs.edit().putString("id", name).putString("key", profile.getString("key"))
                    .putString("name", profile.getString("name")).putString("saved", saved.toString()).commit()
                    ? "" : "!Could not save selection.";
            }
            return accountRequest(prefs, operation, name);
        } catch (Exception error) {
            return "!Could not open saved profiles.";
        }
    }

    private static String accountRequest(SharedPreferences prefs, String operation, String name) throws Exception {
        if (BuildConfig.GAME_RELAY_URL.isEmpty()) return "!Public profiles require the game relay.";
        boolean create = operation.equals("PROFILE_CREATE");
        boolean update = create || operation.equals("PROFILE_SAVE");
        boolean lookup = operation.equals("PROFILE_LOOKUP");
        if (lookup && !name.matches("[a-f0-9]{32}")) return "!Invalid public profile.";
        String id = lookup ? name : create ? token(16) : prefs.getString("id", "");
        String key = create ? token(32) : prefs.getString("key", "");
        if (id.isEmpty() || (!lookup && key.isEmpty())) return "!No public profile selected.";
        HttpURLConnection connection = null;
        try {
            connection = (HttpURLConnection) new URL(BuildConfig.GAME_RELAY_URL + "/profiles/" + id).openConnection();
            connection.setInstanceFollowRedirects(false);
            connection.setConnectTimeout(4000);
            connection.setReadTimeout(4000);
            if (update) {
                connection.setRequestMethod("PUT");
                connection.setRequestProperty("Authorization", "Bearer " + key);
                connection.setRequestProperty("Content-Type", "application/json");
                byte[] body = new JSONObject().put("name", name).toString().getBytes(StandardCharsets.UTF_8);
                connection.setDoOutput(true);
                connection.setFixedLengthStreamingMode(body.length);
                try (OutputStream stream = connection.getOutputStream()) { stream.write(body); }
            }
            int status = connection.getResponseCode();
            if (status == 404 && !update) return lookup ? "!Public profile no longer available." : "!No public profile on this device yet.";
            if (status != 200) return "!Profile service returned HTTP " + status + ".";
            if (update) {
                JSONObject saved = savedProfiles(prefs);
                saved.put(id, new JSONObject().put("key", key).put("name", name.trim()));
                return prefs.edit().putString("id", id).putString("key", key).putString("name", name.trim())
                    .putString("saved", saved.toString()).commit() ? "" : "!Could not save your profile on this device.";
            }
            ByteArrayOutputStream data = new ByteArrayOutputStream();
            try (InputStream input = connection.getInputStream()) {
                byte[] buffer = new byte[4096];
                int count;
                while ((count = input.read(buffer)) != -1) {
                    if (data.size() + count > 65536) return "!Profile response is too large.";
                    data.write(buffer, 0, count);
                }
            }
            JSONObject profile = new JSONObject(data.toString("UTF-8"));
            JSONObject outcomes = profile.getJSONObject("outcomes"), exits = profile.getJSONObject("exits");
            if (!lookup) {
                JSONObject saved = savedProfiles(prefs);
                saved.put(id, new JSONObject().put("key", key).put("name", profile.getString("name")));
                prefs.edit().putString("name", profile.getString("name")).putString("saved", saved.toString()).apply();
            }
            StringBuilder result = new StringBuilder(display(profile.getString("name"))).append('\n')
                .append("ID ").append(id).append('\n')
                .append("Wins ").append(outcomes.getInt("win")).append("   Losses ").append(outcomes.getInt("loss"))
                .append("   Draws ").append(outcomes.getInt("draw")).append("   Unresolved ").append(outcomes.getInt("unresolved")).append('\n')
                .append("Surrenders ").append(exits.getInt("surrender")).append("   Disconnects ").append(exits.getInt("disconnect")).append('\n')
                .append("Desyncs ").append(exits.getInt("desync")).append("   Aborts ").append(exits.getInt("aborted")).append('\n');
            JSONObject activity = profile.optJSONObject("activity");
            if (activity != null) result.append("Last 7 days: ").append(activity.getInt("matches")).append(" matches / ")
                .append(activity.getInt("active_profiles")).append(" active profiles").append('\n');
            java.text.SimpleDateFormat date = new java.text.SimpleDateFormat("yyyy-MM-dd", java.util.Locale.ROOT);
            JSONArray history = profile.getJSONArray("history");
            for (int i = 0; i < history.length(); ++i) {
                JSONObject match = history.getJSONObject(i);
                result.append(date.format(new java.util.Date(match.getLong("finished_at") * 1000L))).append(" / ")
                    .append(display(match.getString("map"))).append('\n')
                    .append(display(match.getString("outcome"))).append(" / ")
                    .append(display(match.getString("exit_reason"))).append('\n');
                if (!match.isNull("players")) {
                    String players = "With " + display(match.getString("players"));
                    for (int offset = 0; offset < players.length(); offset += 55) {
                        result.append(players, offset, Math.min(offset + 55, players.length())).append('\n');
                    }
                }
            }
            return result.toString();
        } catch (Exception error) {
            return "!Could not reach the public profile service.";
        } finally {
            if (connection != null) connection.disconnect();
        }
    }

    private static String display(String value) {
        return value.replaceAll("[^ -~]", " ");
    }
}
