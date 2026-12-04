// SPDX-License-Identifier: GPL-3.0-or-later
const categories = ["win", "loss", "draw", "unresolved"];
const reasons = ["completed", "surrender", "disconnect", "desync", "aborted"];

const json = (value, status = 200) =>
  Response.json(value, { status, headers: { "Cache-Control": "no-store" } });

export async function profileRequest(request, db) {
  const route = /^\/profiles\/([a-f0-9]{32})$/.exec(new URL(request.url).pathname);
  if (!route) return json({ error: "Unknown profile route" }, 404);
  const id = route[1];

  if (request.method === "GET") {
    const profile = await db.prepare("SELECT id, name, created_at FROM profiles WHERE id = ?").bind(id).first();
    if (!profile) return json({ error: "Profile not found" }, 404);
    const [totals, history, activity] = await Promise.all([
      db.prepare("SELECT outcome, exit_reason, COUNT(*) AS total FROM match_results WHERE profile_id = ? GROUP BY outcome, exit_reason").bind(id).all(),
      db.prepare(`SELECT r.match_id, r.finished_at, r.map, r.outcome, r.exit_reason,
        (SELECT group_concat(p.name, ', ') FROM match_results other JOIN profiles p ON p.id = other.profile_id
         WHERE other.match_id = r.match_id AND other.profile_id <> r.profile_id) AS players
        FROM match_results r WHERE r.profile_id = ? ORDER BY r.finished_at DESC, r.match_id DESC LIMIT 50`).bind(id).all(),
      db.prepare("SELECT COUNT(DISTINCT match_id) AS matches, COUNT(DISTINCT profile_id) AS active_profiles FROM match_results WHERE finished_at >= ?")
        .bind(Math.floor(Date.now() / 1000) - 7 * 86400).first(),
    ]);
    const outcomes = Object.fromEntries(categories.map(category => [category, 0]));
    const exits = Object.fromEntries(reasons.map(reason => [reason, 0]));
    for (const result of totals.results) {
      outcomes[result.outcome] += result.total;
      exits[result.exit_reason] += result.total;
    }
    return json({ ...profile, outcomes, exits, history: history.results, activity });
  }

  if (request.method !== "PUT") return json({ error: "Method not allowed" }, 405);
  const auth = /^Bearer ([a-f0-9]{64})$/.exec(request.headers.get("Authorization") ?? "");
  if (!auth) return json({ error: "Profile owner credential required" }, 401);
  let name;
  try {
    const reader = request.body.getReader();
    const buffer = new Uint8Array(512);
    let length = 0;
    for (;;) {
      const { done, value } = await reader.read();
      if (done) break;
      if (value.length > buffer.length - length) {
        await reader.cancel();
        return json({ error: "Profile request too large" }, 413);
      }
      buffer.set(value, length);
      length += value.length;
    }
    name = JSON.parse(new TextDecoder("utf-8", { fatal: true }).decode(buffer.subarray(0, length))).name;
  } catch {
    return json({ error: "Invalid profile details" }, 400);
  }
  if (typeof name !== "string" || !/^[ -~]{1,23}$/.test(name.trim())) {
    return json({ error: "Use a display name of 1 to 23 characters" }, 400);
  }

  const digest = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(auth[1]));
  const owner = Array.from(new Uint8Array(digest), byte => byte.toString(16).padStart(2, "0")).join("");
  const result = await db.prepare(
    `INSERT INTO profiles (id, owner_hash, name, created_at) VALUES (?, ?, ?, ?)
     ON CONFLICT(id) DO UPDATE SET name = excluded.name WHERE profiles.owner_hash = excluded.owner_hash`
  ).bind(id, owner, name.trim(), Math.floor(Date.now() / 1000)).run();
  if (!result.meta.changes) return json({ error: "Profile belongs to another player" }, 409);
  return json({ id, name: name.trim() });
}
