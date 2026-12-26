-- SPDX-License-Identifier: GPL-3.0-or-later
CREATE TABLE IF NOT EXISTS profiles (
  id TEXT PRIMARY KEY,
  owner_hash TEXT NOT NULL,
  name TEXT NOT NULL,
  created_at INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS match_results (
  match_id TEXT NOT NULL,
  profile_id TEXT NOT NULL REFERENCES profiles(id),
  finished_at INTEGER NOT NULL,
  map TEXT NOT NULL,
  outcome TEXT NOT NULL CHECK (outcome IN ('win','loss','draw','unresolved')),
  exit_reason TEXT NOT NULL CHECK (exit_reason IN ('completed','surrender','disconnect','desync','aborted')),
  PRIMARY KEY (match_id, profile_id)
);

CREATE INDEX IF NOT EXISTS match_results_profile_history
  ON match_results(profile_id, finished_at DESC, match_id DESC);
