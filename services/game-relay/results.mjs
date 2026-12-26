// SPDX-License-Identifier: GPL-3.0-or-later
const allowed = {
  completed: ["win", "loss", "draw"],
  surrender: ["loss"],
  disconnect: ["unresolved"],
  desync: ["unresolved"],
  aborted: ["unresolved"],
};

export async function recordResult(db, match, profile, map, outcome, reason) {
  if (!Object.hasOwn(allowed, reason) || !allowed[reason].includes(outcome)) return false;
  await db.prepare(
    `INSERT INTO match_results (match_id, profile_id, finished_at, map, outcome, exit_reason)
     VALUES (?, ?, ?, ?, ?, ?)
     ON CONFLICT (match_id, profile_id) DO NOTHING`
  ).bind(match, profile, Math.floor(Date.now() / 1000), map, outcome, reason).run();
  return true;
}

export async function authenticateProfile(db, id, authorization) {
  if (typeof id !== "string" || !/^[a-f0-9]{32}$/.test(id)) return false;
  const auth = /^Bearer ([a-f0-9]{64})$/.exec(authorization ?? "");
  if (!auth) return false;
  const digest = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(auth[1]));
  const owner = Array.from(new Uint8Array(digest), b => b.toString(16).padStart(2, "0")).join("");
  return !!await db.prepare("SELECT 1 FROM profiles WHERE id = ? AND owner_hash = ?").bind(id, owner).first();
}
