# Public room directory

The directory lists opted-in OpenTS-A hosts over HTTPS. It stores the host's public IPv4 address and room details for 90 seconds after each update. Gameplay traffic goes directly between players. Hosts still need working inbound UDP.

Create a D1 database on the Cloudflare Workers Free plan, copy `wrangler.example.toml` to `wrangler.toml`, and insert the database ID. Apply `schema.sql` to that database before deploying the Worker. Build Android with -ProomDirectoryUrl=https://YOUR-WORKER.workers.dev (the HTTPS origin without a trailing slash). To test, choose Internet > Host Lobby > Public on the host and Internet > Browse Public Rooms on the guest.

- `GET /rooms` returns up to 100 unexpired rooms.
- `PUT /rooms/{id}` creates or refreshes a listing. Use a random 16-byte hex room ID and a random 32-byte hex bearer token. Send JSON with `name`, `map`, `protocol`, `players`, and `capacity`. Refresh every 30 seconds while the room is open.
- `DELETE /rooms/{id}` closes a listing using the same bearer token. The scheduled cleanup removes expired entries.

The directory accepts a capacity of up to eight. The Android lobby must enforce available slots, the selected map's player limit, and the limit supported by its network protocol.
