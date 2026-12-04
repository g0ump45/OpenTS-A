# Android multiplayer

Install the same OpenTS-A version and matching game data on every device. On the same Wi-Fi, one player chooses **Local Wi-Fi > Host Lobby** and the others choose **Find LAN Hosts**. The selected map limits the lobby size. An eight-player lobby needs a map with at least eight starting positions, and the host occupies one seat.

For Internet play, use **Browse Public Rooms** to join a hosted room. Public rooms use a built-in relay so players on hotspots or behind a router can play without port forwarding. **Join by IP** is also available for manually configured direct connections.

Choose your side, team, colour, and saved public profile or play as a guest. Tap a profile name in the lobby to view its stats and recent matches. Players who pick the same numbered team start allied. Spectators take a lobby seat and can watch with the full map visible.

Tap **Map Preview** to see numbered starts and choose a free position. **Auto** lets the game assign a spot. The host can start once everyone is ready, content checks pass, and players have resolved any duplicate colours or starts. Everyone needs a build using lobby protocol 11.

Open **Game Rules** to review the host's settings. The host controls starting cash,
extra starting units, starting speed, tech level, Short Game, crates, fog, bridge
destruction, MCV redeploy, Multi Engineer, building off allies, in-match alliances,
and harvester immunity. **House Rules** records player agreements, including a timed
no-rush period and restrictions on engineers, harvesters, factories, and superweapons.
The game displays these agreements without enforcing them or adjudicating forfeits.
Any rules edit clears readiness. The host can start after everyone readies up again.
The game selection still determines whether the room uses Tiberian Sun or Firestorm.

The host waits for each guest to acknowledge the start request and commit. The game then uses the engine's loading barrier and synchronized command queues. The standalone lobby test covers discovery, direct IP, eight seats, rejection of a ninth player, map capacity, and launch retries.

On devices, verify that all players can join, ready up, load the map, and issue orders without losing synchronization. Return to the menu and repeat with a fresh lobby. For Internet testing, repeat over separate networks using a public relay room. See the [room directory service](../services/room-directory/README.md) for deployment and APK configuration.
