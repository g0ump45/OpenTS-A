// SPDX-License-Identifier: GPL-3.0-or-later
import { DurableObject } from "cloudflare:workers";
import directory from "../room-directory/worker.mjs";
import { profileRequest } from "./profiles.mjs";
import { authenticateProfile, recordResult } from "./results.mjs";

const MAX_PEERS = 8;
const MAX_PACKET = 1400;
// Header: destination seat, channel (0 lobby, 1 gameplay), then datagram.
export function forwardPacket(sender, payload, peers) {
  if (!(payload instanceof ArrayBuffer) || payload.byteLength < 3 ||
      payload.byteLength > MAX_PACKET + 2) return false;
  const data = new Uint8Array(payload);
  const destination = data[0];
  if (destination >= MAX_PEERS || destination === sender || data[1] > 1) return false;
  const target = peers.get(destination);
  if (!target) return false;
  data[0] = sender;
  target.send(data);
  return true;
}

const hex = (value, length) =>
  typeof value === "string" && value.length === length && /^[a-f0-9]+$/.test(value);
const reject = (status, message) => new Response(message, { status });
async function digest(value) {
  const hash = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(value));
  return Array.from(new Uint8Array(hash), b => b.toString(16).padStart(2, "0")).join("");
}

export default {
  async fetch(request, env) {
    const { pathname } = new URL(request.url);
    if (pathname === "/health" && request.method === "GET") return new Response("OK");
    if (pathname.startsWith("/profiles/")) return profileRequest(request, env.ROOMS);
    if (pathname === "/rooms" || pathname.startsWith("/rooms/")) {
      const listing = /^\/rooms\/([a-f0-9]{32})$/.exec(pathname);
      if (request.method === "PUT" && listing) {
        const proof = await env.RELAY.getByName(listing[1]).verifyOwner(request.headers.get("Authorization"));
        if (!proof) return reject(403, "Start the relay before listing a room");
      }
      return directory.fetch(request, { ROOMS: env.ROOMS, RELAY_LISTINGS: true });
    }
    const match = /^\/relay\/([a-f0-9]{32})$/.exec(pathname);
    if (!match || request.method !== "GET") return reject(404, "Unknown route");
    if (request.headers.get("Upgrade")?.toLowerCase() !== "websocket")
      return reject(426, "WebSocket required");
    const headers = new Headers(request.headers);
    headers.set("X-Relay-Room-ID", match[1]);
    return env.RELAY.getByName(match[1]).fetch(new Request(request, { headers }));
  },
  scheduled(event, env) { return directory.scheduled(event, env); },
};

export class RelayRoom extends DurableObject {
  rate = new WeakMap();
  constructor(ctx, env) {
    super(ctx, env);
    this.ctx = ctx;
    this.db = env.ROOMS;
  }

  async fetch(request) {
    const auth = /^Bearer ([a-f0-9]{64})$/.exec(request.headers.get("Authorization") ?? "");
    if (!auth) return reject(401, "Room credential required");
    const host = request.headers.get("X-Relay-Role") === "host";
    const joinKey = request.headers.get("X-Relay-Join-Key");
    if (host && !hex(joinKey, 64)) return reject(400, "Join credential required");
    const credential = await digest(auth[1]);
    const guestCredential = host ? await digest(joinKey) : credential;
    const roomId = request.headers.get("X-Relay-Room-ID");
    if (!hex(roomId, 32)) return reject(400, "Invalid room ID");


    // Admission is serialized so simultaneous guests cannot claim the same seat.
    return this.ctx.blockConcurrencyWhile(async () => {
      const peers = this.peers();
      const room = await this.ctx.storage.get("room");
      let seat = 0;
      if (host) {
        if (peers.has(0)) return reject(409, "Host already connected");
        if (room && room.owner !== credential) return reject(403, "Host credential rejected");
        await this.ctx.storage.put("room", { owner: credential, guest: guestCredential });
      } else {
        if (!room || !peers.has(0)) return reject(404, "Room not open");
        if (room.guest !== guestCredential) return reject(403, "Join credential rejected");
        for (seat = 1; seat < MAX_PEERS && peers.has(seat); ++seat) {}
        if (seat === MAX_PEERS) return reject(409, "Room full");
      }

      const pair = new WebSocketPair();
      this.ctx.acceptWebSocket(pair[1]);
      pair[1].serializeAttachment({ seat, roomId });
      pair[1].send(JSON.stringify({ seat }));
      return new Response(null, { status: 101, webSocket: pair[0] });
    });
  }

  async verifyOwner(header) {
    const auth = /^Bearer ([a-f0-9]{64})$/.exec(header ?? "");
    if (!auth || !this.peers().has(0)) return false;
    const room = await this.ctx.storage.get("room");
    return room?.owner === await digest(auth[1]);
  }

  peers() {
    const result = new Map();
    for (const socket of this.ctx.getWebSockets()) {
      const info = socket.deserializeAttachment();
      if (info && socket.readyState === WebSocket.OPEN) result.set(info.seat, socket);
    }
    return result;
  }

  async webSocketMessage(socket, data) {
    const now = Date.now();
    let rate = this.rate.get(socket);
    if (!rate || now - rate.start >= 1000) {
      rate = { start: now, count: 0 };
      this.rate.set(socket, rate);
    }
    if (++rate.count > 240) return;
    const sender = socket.deserializeAttachment()?.seat;
    const peers = this.peers();
    if (sender === undefined || peers.get(sender) !== socket) return;
    if (typeof data === "string") {
      await this.ctx.blockConcurrencyWhile(() => this.matchMessage(socket, data));
      return;
    }
    if (!peers.has(0)) return;
    forwardPacket(sender, data, peers);
  }

  async matchMessage(socket, data) {
    if (data.length > 256) return;
    const info = socket.deserializeAttachment();
    if (!info) return;
    let message;
    try { message = JSON.parse(data); } catch { return; }
    if (message?.type === "started") {
      if (info.map || typeof message.map !== "string" || !/^[ -~]{1,63}$/.test(message.map)) return;
      const profile = await authenticateProfile(this.db, message.profile, "Bearer " + message.profileKey)
        ? message.profile : null;
      const alreadyUsed = profile && [...this.peers().values()].some(peer =>
        peer !== socket && peer.deserializeAttachment()?.profile === profile);
      socket.serializeAttachment({ ...info, profile: alreadyUsed ? null : profile,
        map: message.map, spectator: message.spectator === true });
    } else if (message?.type === "result" && info.map && !info.spectator) {
      if (!info.profile || await recordResult(this.db, info.roomId, info.profile, info.map, message.outcome, message.reason)) {
        socket.serializeAttachment({ ...info, finished: true });
      }
    }
  }

  async webSocketClose(socket) {
    const info = socket.deserializeAttachment();
    if (info?.profile && info.map && !info.spectator && !info.finished)
      await recordResult(this.db, info.roomId, info.profile, info.map, "unresolved", "disconnect");
    if (info?.seat === 0) {
      // Give guests a short window to send their own final result before closing.
      await this.ctx.storage.setAlarm(Date.now() + 5000);
    }
  }

  async alarm() {
    const peers = this.peers();
    if (peers.has(0)) return;
    for (const peer of peers.values()) peer.close(1001, "Room host disconnected");
  }

  async webSocketError(socket) {
    await this.webSocketClose(socket);
  }
}
