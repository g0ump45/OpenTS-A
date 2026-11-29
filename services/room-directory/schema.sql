CREATE TABLE rooms (
  id TEXT PRIMARY KEY,
  owner TEXT NOT NULL,
  host TEXT NOT NULL,
  name TEXT NOT NULL,
  map TEXT NOT NULL,
  protocol INTEGER NOT NULL,
  players INTEGER NOT NULL CHECK(players BETWEEN 1 AND capacity),
  capacity INTEGER NOT NULL CHECK(capacity BETWEEN 2 AND 8),
  expires INTEGER NOT NULL
);
CREATE INDEX rooms_expiry ON rooms(expires);
