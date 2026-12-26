// SPDX-License-Identifier: GPL-3.0-or-later
const ttl = 90;
const json = (value, status = 200) => Response.json(value, {
  status,
  headers: { "Cache-Control": "no-store" },
});

export default {
  async fetch(request, env) {
    const { pathname } = new URL(request.url);
    const now = Math.floor(Date.now() / 1000);
    if (pathname === "/rooms" && request.method === "GET") {
      const { results } = await env.ROOMS.prepare(
        "SELECT id, host, name, map, protocol, players, capacity FROM rooms WHERE expires > ? ORDER BY expires DESC LIMIT 100"
      ).bind(now).all();
      return json(results);
    }

    const route = /^\/rooms\/([a-f0-9]{32})$/.exec(pathname);
    if (!route || !["PUT", "DELETE"].includes(request.method)) {
      return json({ error: "Unknown route" }, 404);
    }
    const token = /^Bearer ([a-f0-9]{64})$/.exec(request.headers.get("Authorization") ?? "");
    if (!token) return json({ error: "Owner token required" }, 401);
    const digest = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(token[1]));
    const owner = Array.from(new Uint8Array(digest), byte => byte.toString(16).padStart(2, "0")).join("");
    const id = route[1];

    if (request.method === "DELETE") {
      await env.ROOMS.prepare("DELETE FROM rooms WHERE id = ? AND owner = ?").bind(id, owner).run();
      return new Response(null, { status: 204 });
    }

    const host = env.RELAY_LISTINGS ? "relay" : request.headers.get("CF-Connecting-IP") ?? "";
    const octets = host.split(".");
    if (!env.RELAY_LISTINGS && (octets.length !== 4 || !octets.every(part => /^\d{1,3}$/.test(part) && Number(part) <= 255))) {
      return json({ error: "An IPv4 connection is required to list a room" }, 400);
    }
    let room;
    try {
      const reader = request.body.getReader();
      const buffer = new Uint8Array(2048);
      let length = 0;
      for (;;) {
        const { done, value } = await reader.read();
        if (done) break;
        if (length + value.length > buffer.length) {
          await reader.cancel();
          return json({ error: "Room details are too large" }, 413);
        }
        buffer.set(value, length);
        length += value.length;
      }
      room = JSON.parse(new TextDecoder("utf-8", { fatal: true }).decode(buffer.subarray(0, length)));
    } catch {
      return json({ error: "Invalid room details" }, 400);
    }
    const validText = value => typeof value === "string" && value.trim().length > 0 &&
      value.length <= 80 && !/[\x00-\x1f\x7f]/.test(value);
    if (!room || !validText(room.name) || !validText(room.map) ||
        !Number.isInteger(room.protocol) || room.protocol < 1 || room.protocol > 65535 ||
        !Number.isInteger(room.capacity) || room.capacity < 2 || room.capacity > 8 ||
        !Number.isInteger(room.players) || room.players < 1 || room.players > room.capacity) {
      return json({ error: "Invalid room details" }, 400);
    }

    const result = await env.ROOMS.prepare(
      `INSERT INTO rooms (id, owner, host, name, map, protocol, players, capacity, expires)
       VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)
       ON CONFLICT(id) DO UPDATE SET
         owner = excluded.owner, host = excluded.host, name = excluded.name, map = excluded.map,
         protocol = excluded.protocol, players = excluded.players, capacity = excluded.capacity,
         expires = excluded.expires
       WHERE rooms.owner = excluded.owner OR rooms.expires <= ?`
    ).bind(id, owner, host, room.name.trim(), room.map.trim(), room.protocol, room.players,
      room.capacity, now + ttl, now).run();
    if (!result.meta.changes) return json({ error: "Room belongs to another host" }, 409);
    return json({ expiresIn: ttl });
  },

  async scheduled(_event, env) {
    const now = Math.floor(Date.now() / 1000);
    await env.ROOMS.prepare(
      "DELETE FROM rooms WHERE id IN (SELECT id FROM rooms WHERE expires <= ? ORDER BY expires LIMIT 1000)"
    ).bind(now).run();
  },
};
