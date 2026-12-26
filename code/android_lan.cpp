// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors
#include "android_lan.h"
#include "co_commanders_return.h"
#include <algorithm>
#include <cstring>

namespace {
constexpr size_t PROFILE_SIZE = 32;
constexpr size_t RULES_OFFSET = 177 + PROFILE_SIZE;
constexpr size_t STATE_SIZE = RULES_OFFSET + 9;
constexpr size_t SEAT_SIZE = 65 + PROFILE_SIZE;
constexpr size_t SNAPSHOT_SIZE = STATE_SIZE + 3 + 7 * SEAT_SIZE;
constexpr int DRAG_COORD_LIMIT = 131072;
bool Same(IPXAddressClass const & a, IPXAddressClass const & b)
{
	return a.Get_IP() == b.Get_IP() && a.Get_Port() == b.Get_Port();
}

uint32_t Read32(unsigned char const * p)
{
	return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
}

void Write32(unsigned char * p, uint32_t value)
{
	for (int i = 0; i < 4; ++i) p[i] = static_cast<unsigned char>(value >> (24 - 8 * i));
}

bool Valid_Text(std::string const & value, size_t capacity)
{
	return !value.empty() && value.size() < capacity
		&& std::all_of(value.begin(), value.end(), [](unsigned char c) { return c >= 32 && c <= 126; });
}

bool Valid_Profile(std::string const & id)
{
	return id.empty() || (id.size() == PROFILE_SIZE &&
		std::all_of(id.begin(), id.end(), [](unsigned char c) {
			return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
		}));
}

bool Read_Profile(unsigned char const * bytes, std::string & id)
{
	if (std::all_of(bytes, bytes + PROFILE_SIZE, [](unsigned char c) { return c == 0; })) return true;
	id.assign(reinterpret_cast<char const *>(bytes), PROFILE_SIZE);
	return Valid_Profile(id);
}

unsigned char Player_Choices(AndroidLanProbe::Player const & player)
{
	return (player.Team << 4) | player.Colour;
}

bool Read_Choices(unsigned char value, AndroidLanProbe::Player & player)
{
	player.Team = value >> 4;
	player.Colour = value & 15;
	return player.Team <= AndroidLanProbe::SPECTATOR && player.Colour <= AndroidLanProbe::AUTO_COLOUR;
}

bool Read_Text(unsigned char const * p, size_t capacity, std::string & out)
{
	auto end = std::find(p, p + capacity, 0);
	if (end == p + capacity) return false;
	out.assign(reinterpret_cast<char const *>(p), size_t(end - p));
	return Valid_Text(out, capacity);
}
}

AndroidLanProbe::AndroidLanProbe(std::unique_ptr<SocketClass> socket) : Socket(std::move(socket)) {}

bool AndroidLanProbe::Open(bool host, uint32_t nonce, bool discovery)
{
	if (!Socket) { Status = "LAN transport is unavailable."; return false; }
	Socket->Close();
	Hosts.clear(); Broadcasts.clear(); Connected = Joining = Active = false;
	ContinuationMaps.clear();
	Discovery = discovery; LocalGamePort = host && discovery; Hosting = host; Nonce = nonce; LastSend = LastPeer = Now = 0;
	LastLobby = 0; Revision = host ? 1 : 0; Sequence = RemoteSequence = AcknowledgedSequence = 0;
	Guests.clear(); HostRoster.clear(); Slot = 0; Capacity = MAX_SEATS;
	ChatHistory.clear(); ChatSequence = ReceivedChat = 0; LastChat = 0; ChatMuted = false;
	RemoteCameras = {};
	CameraSent = CameraReceived = 0;
	CameraSequence = 0;
	PresenceSent = PresenceReceived = PresenceStarted = 0;
	PresenceSequence = RemotePresenceSequence = 0;
	LastForegroundSent = RemoteForeground = true;
	Local = {}; Remote = {}; Map.clear(); Seed = 0; Credits = 10000; Ruleset = {};
	Content = {}; RemoteContent = {}; LaunchStage = 0;
	if (!Socket->Open(host ? PORT : 0) || (Discovery && !Socket->Set_Broadcast(true))) {
		Socket->Close(); Status = "Cannot open LAN socket."; return false;
	}
	std::vector<InterfaceType> interfaces;
	if (Discovery) Socket->Local_Interfaces(interfaces);
	for (auto const & entry : interfaces) {
		if (entry.Broadcast) Broadcasts.emplace_back(entry.Broadcast, Socket_Network_Port(PORT));
	}
	if (Broadcasts.empty()) Broadcasts.emplace_back(0xffffffffU, Socket_Network_Port(PORT));
	Active = true;
	Status = host ? "Waiting for a player..." : Discovery ? "Searching local Wi-Fi..." : "Enter the host IPv4 address.";
	return true;
}

bool AndroidLanProbe::Send(unsigned char type, uint32_t nonce, IPXAddressClass const & to)
{
	unsigned char bytes[12] = {'O','T','L','P',PROTOCOL,type,0,0,0,0,0,0};
	for (int i = 0; i < 4; ++i) bytes[8+i] = static_cast<unsigned char>(nonce >> (24 - 8*i));
	auto const result = Socket->Send_To(bytes, sizeof(bytes), to);
	return result.Error == SocketError::NONE && result.Length == sizeof(bytes);
}

void AndroidLanProbe::Join(size_t index)
{
	if (!Active || Hosting || Connected || Joining || index >= Hosts.size()) return;
	Join_Peer(Hosts[index].Address);
}

void AndroidLanProbe::Join_Peer(IPXAddressClass const & address)
{
	if (!Active || Hosting || Connected || Joining) return;
	Peer = address; Joining = true; Connected = false;
	ChatHistory.clear(); ChatSequence = ReceivedChat = 0; LastChat = 0;
	LastPeer = Now; LastSend = 0;
	Status = "Connecting to " + std::string(Peer.As_String());
}

bool AndroidLanProbe::Join_Address(std::string const & address)
{
	if (!Active || Hosting || Connected || Joining) return false;
	unsigned char octets[4]{};
	size_t pos = 0;
	for (int i = 0; i < 4; ++i) {
		unsigned value = 0, digits = 0;
		while (pos < address.size() && address[pos] >= '0' && address[pos] <= '9') {
			value = value * 10 + unsigned(address[pos++] - '0');
			if (++digits > 3 || value > 255) return false;
		}
		if (!digits) return false;
		octets[i] = static_cast<unsigned char>(value);
		if (i != 3 && (pos == address.size() || address[pos++] != '.')) return false;
	}
	if (pos != address.size() || octets[0] == 0 || octets[0] == 127 || octets[0] >= 224 || octets[3] == 255) return false;
	uint32_t ip;
	memcpy(&ip, octets, sizeof(ip));
	Hosts = {{IPXAddressClass(ip, Socket_Network_Port(PORT)), Now}};
	Join(0);
	Hosts.clear();
	return true;
}

void AndroidLanProbe::Add_Chat(std::string const & name, std::string const & text)
{
	if (ChatMuted) return;
	if (ChatHistory.size() == 32) ChatHistory.erase(ChatHistory.begin());
	ChatHistory.push_back(name + ": " + text);
	++ChatRevision;
}

void AndroidLanProbe::Relay_Chat(std::string const & name, std::string const & text)
{
	Add_Chat(name, text);
	unsigned char bytes[16 + 24 + CHAT_LENGTH + 1] = {'O','T','L','P',PROTOCOL,8};
	Write32(bytes + 12, ++ChatSequence);
	memcpy(bytes + 16, name.data(), name.size());
	memcpy(bytes + 40, text.data(), text.size());
	for (auto const & guest : Guests) {
		Write32(bytes + 8, guest.Nonce);
		Socket->Send_To(bytes, sizeof(bytes), guest.SeatInfo.Address);
	}
}

bool AndroidLanProbe::Send_Chat(std::string const & text)
{
	if (!Connected || Starting() || !Valid_Text(Local.Name, 24) || !Valid_Text(text, CHAT_LENGTH + 1)
		|| (LastChat && Now - LastChat < 750)) return false;
	if (Hosting) {
		Relay_Chat(Local.Name, text);
	} else {
		unsigned char bytes[16 + CHAT_LENGTH + 1] = {'O','T','L','P',PROTOCOL,7};
		Write32(bytes + 8, Nonce);
		Write32(bytes + 12, ++ChatSequence);
		memcpy(bytes + 16, text.data(), text.size());
		auto const result = Socket->Send_To(bytes, sizeof(bytes), Peer);
		if (result.Error != SocketError::NONE || result.Length != sizeof(bytes)) return false;
	}
	LastChat = Now;
	return true;
}

void AndroidLanProbe::Send_Camera(Camera const & camera, DragBox const & drag)
{
	if (!Launch_Ready() || !Is_Co_Commanders() || (CameraSent && Now - CameraSent < 50)) return;
	unsigned char bytes[49] = {'O','T','L','P',PROTOCOL,9};
	bytes[48] = static_cast<unsigned char>(Slot);
	Write32(bytes + 12, ++CameraSequence);
	for (size_t i = 0; i < camera.size(); ++i) Write32(bytes + 16 + 4 * i, camera[i]);
	for (size_t i = 0; i < drag.size(); ++i) {
		int const coordinate = std::clamp(drag[i], -DRAG_COORD_LIMIT, DRAG_COORD_LIMIT);
		Write32(bytes + 32 + 4 * i, coordinate + DRAG_COORD_LIMIT);
	}
	if (Hosting) {
		for (auto const & guest : Guests) {
			Write32(bytes + 8, guest.Nonce);
			Socket->Send_To(bytes, sizeof(bytes), guest.SeatInfo.Address);
		}
	} else {
		Write32(bytes + 8, Nonce);
		Socket->Send_To(bytes, sizeof(bytes), Peer);
	}
	CameraSent = Now;
}

bool AndroidLanProbe::Peer_Camera(size_t slot, Camera & camera, DragBox * drag) const
{
	if (slot >= RemoteCameras.size()) return false;
	auto const & state = RemoteCameras[slot];
	if (!state.Received || Now - state.Received > 2000) return false;
	camera = state.View;
	if (drag) *drag = state.Drag;
	return true;
}

bool AndroidLanProbe::Leave_Commander(size_t slot)
{
    if(!Launch_Ready() || !Is_Co_Commanders() || !slot || slot==Slot || slot>=MAX_COMMANDERS)return false;
    if(Hosting){
        auto member=std::find_if(Guests.begin(),Guests.end(),[&](auto const& g){return g.SeatInfo.Slot==slot;});
        if(member==Guests.end())return false;
        Guests.erase(member);
    }else{
        auto member=std::find_if(HostRoster.begin(),HostRoster.end(),[&](auto const& p){return p.Slot==slot;});
        if(member==HostRoster.end())return false;
        HostRoster.erase(member);
    }
    RemoteCameras[slot]={};
    return true;
}

void AndroidLanProbe::Send_Commander_Presence(bool foreground)
{
	if (!Launch_Ready()) return;
	if (!PresenceStarted) PresenceStarted = Now;
	if (PresenceSent && LastForegroundSent == foreground && Now - PresenceSent < 250) return;
	unsigned char bytes[17] = {'O','T','L','P',PROTOCOL,10};
	Write32(bytes + 12, ++PresenceSequence);
	if (Hosting) {
		for (auto const & recipient : Guests) {
			Write32(bytes + 8, recipient.Nonce);
			bytes[16] = foreground && std::none_of(Guests.begin(), Guests.end(), [&](Guest const & member) {
				uint64_t const heard = member.PresenceHeard ? member.PresenceHeard : PresenceStarted;
				return &member != &recipient && (!member.Foreground
					|| Now - heard >= co_commanders::ReturnWindow::HeartbeatTimeoutMs);
			});
			Socket->Send_To(bytes, sizeof(bytes), recipient.SeatInfo.Address);
		}
	} else {
		Write32(bytes + 8, Nonce);
		bytes[16] = foreground;
		Socket->Send_To(bytes, sizeof(bytes), Peer);
	}
	PresenceSent = Now;
	LastForegroundSent = foreground;
}

uint64_t AndroidLanProbe::Commander_Presence(bool & foreground) const
{
	if (!Hosting) {
		foreground = RemoteForeground;
		return PresenceReceived ? PresenceReceived : PresenceStarted;
	}
	foreground = true;
	uint64_t heard = Now;
	for (auto const & member : Guests) {
		foreground = foreground && member.Foreground;
		uint64_t const last = member.PresenceHeard ? member.PresenceHeard : PresenceStarted;
		heard = std::min(heard, last);
	}
	return Guests.empty() ? 0 : heard;
}

void AndroidLanProbe::Tick(uint64_t now)
{
	if (!Active) return;
	Now = now;
	if (Joining && LastPeer == 0) LastPeer = now;
	if (!Hosting && (LastSend == 0 || now - LastSend >= 1000)) {
		if (Joining) Send(3, Nonce, Peer);
		else if (Discovery && !Connected) for (auto const & address : Broadcasts) Send(1, Nonce, address);
		LastSend = now;
	}
	// Bound work even when another host floods the socket.
	for (int count = 0; count < 32; ++count) {
		unsigned char bytes[SNAPSHOT_SIZE + 1]; IPXAddressClass from;
		auto const result = Socket->Receive_From(bytes, sizeof(bytes), from);
		if (result.Error == SocketError::WOULD_BLOCK) break;
		if (result.Error != SocketError::NONE) { Socket->Clear_Error(); break; }
		if (result.Length < 12 || memcmp(bytes, "OTLP", 4) || bytes[4] != PROTOCOL || bytes[6] || bytes[7]) continue;
		uint32_t nonce = 0;
		for (int i = 8; i < 12; ++i) nonce = (nonce << 8) | bytes[i];
		auto guest = std::find_if(Guests.begin(), Guests.end(), [&](Guest const & member) {
			return Same(member.SeatInfo.Address, from) && member.Nonce == nonce;
		});
		if (bytes[5] == (Hosting ? 5 : 6)) {
			// A match packet confirms that the peer has finished the launch handshake.
			if (Launch_Ready() && (PresenceReceived || CameraReceived)) continue;
			if (Hosting && result.Length == STATE_SIZE && guest != Guests.end()) Receive_Lobby(bytes, &*guest);
			if (!Hosting && result.Length == SNAPSHOT_SIZE && Connected && Same(Peer, from) && nonce == Nonce)
				Receive_Lobby(bytes, nullptr);
			continue;
		}
		if (bytes[5] == 7 || bytes[5] == 8) {
			if (!Connected || Starting()) continue;
			std::string text, name;
			if (Hosting && bytes[5] == 7 && result.Length == 16 + CHAT_LENGTH + 1 && guest != Guests.end()
				&& Valid_Text(guest->SeatInfo.Info.Name, 24) && Read_Text(bytes + 16, CHAT_LENGTH + 1, text)) {
				uint32_t const sequence = Read32(bytes + 12);
				if (sequence <= guest->ChatSequence || (guest->LastChat && now - guest->LastChat < 500)) continue;
				guest->ChatSequence = sequence;
				guest->LastChat = now;
				Relay_Chat(guest->SeatInfo.Info.Name, text);
			} else if (!Hosting && bytes[5] == 8 && result.Length == 16 + 24 + CHAT_LENGTH + 1
				&& nonce == Nonce && Same(Peer, from) && Read_Text(bytes + 16, 24, name)
				&& Read_Text(bytes + 40, CHAT_LENGTH + 1, text) && Read32(bytes + 12) > ReceivedChat) {
				ReceivedChat = Read32(bytes + 12);
				Add_Chat(name, text);
			}
			continue;
		}
		if (bytes[5] == 10) {
			if (!Launch_Ready() || result.Length != 17 || bytes[16] > 1) continue;
			if (Hosting ? guest == Guests.end() : nonce != Nonce || !Same(Peer, from)) continue;
			uint32_t const sequence = Read32(bytes + 12);
			if (Hosting) {
				if (sequence <= guest->PresenceSequence) continue;
				guest->PresenceSequence = sequence;
				guest->Foreground = bytes[16] != 0;
				guest->PresenceHeard = guest->Seen = now;
			} else {
				if (sequence <= RemotePresenceSequence) continue;
				RemotePresenceSequence = sequence;
				RemoteForeground = bytes[16] != 0;
				LastPeer = now;
			}
			PresenceReceived = now;
			continue;
		}
		if (bytes[5] == 9) {
			if (!Launch_Ready() || !Is_Co_Commanders() || result.Length != 49) continue;
			if (Hosting ? guest == Guests.end() : nonce != Nonce || !Same(Peer, from)) continue;
			uint32_t const sequence = Read32(bytes + 12);
			size_t const origin = bytes[48];
			if (origin >= RemoteCameras.size() || origin == Slot) continue;
			if (Hosting && origin != guest->SeatInfo.Slot) continue;
			if (!Hosting && origin != 0 && std::none_of(HostRoster.begin(), HostRoster.end(),
				[&](Seat const & seat) { return seat.Slot == origin; })) continue;
			auto & state = RemoteCameras[origin];
			if (sequence <= state.Sequence) continue;
			Camera camera{};
			for (size_t i = 0; i < camera.size(); ++i) camera[i] = Read32(bytes + 16 + 4 * i);
			if (camera[0] > 131072 || camera[1] > 131072 || camera[2] == 0 || camera[3] == 0
				|| camera[2] > 32768 || camera[3] > 32768) continue;
			DragBox drag{};
			for (size_t i = 0; i < drag.size(); ++i) {
				uint32_t const coordinate = Read32(bytes + 32 + 4 * i);
				if (coordinate <= 2 * DRAG_COORD_LIMIT) drag[i] = int(coordinate) - DRAG_COORD_LIMIT;
			}
			state = {camera, drag, now, sequence};
			CameraReceived = now;
			if (Hosting) {
				guest->Seen = now;
				for (auto const & recipient : Guests) {
					if (&recipient == &*guest) continue;
					Write32(bytes + 8, recipient.Nonce);
					Socket->Send_To(bytes, result.Length, recipient.SeatInfo.Address);
				}
			} else LastPeer = now;
			continue;
		}
		if (result.Length != 12) continue;
		if (Hosting) {
			if (bytes[5] == 1 && !Starting() && Guests.size() + 1 < (Is_Co_Commanders() ? MAX_COMMANDERS : MAX_SEATS)) Send(2, nonce, from);
			if (bytes[5] != 3) continue;
			if (guest != Guests.end()) { Send(4, nonce, from); continue; }
			if (Starting() || !ContinuationMaps.empty() || Guests.size() + 1 >= (Is_Co_Commanders() ? MAX_COMMANDERS : MAX_SEATS)) continue;
			// Gameplay uses a fixed port, so each peer must have a distinct IPv4 address.
			if (std::any_of(Guests.begin(), Guests.end(), [&](Guest const & member) {
				return member.SeatInfo.Address.Get_IP() == from.Get_IP();
			})) continue;
			size_t slot = 1;
			while (std::any_of(Guests.begin(), Guests.end(), [&](Guest const & member) {
				return member.SeatInfo.Slot == slot;
			})) ++slot;
			if (Send(4, nonce, from)) {
				Guests.push_back({{{}, from, slot}, nonce, 0, 0, now});
				Connected = true;
				Status = "Lobby open";
				Invalidate();
			}
		} else if (nonce == Nonce) {
			if (bytes[5] == 2 && Discovery && !Joining && from.Get_Port() == Socket_Network_Port(PORT)) {
				auto found = std::find_if(Hosts.begin(), Hosts.end(), [&](Host const & h) { return Same(h.Address, from); });
				if (found != Hosts.end()) found->Seen = now;
				else if (Hosts.size() < 5) Hosts.push_back({from, now});
			} else if (bytes[5] == 4 && Joining && Same(Peer, from)) {
				Connected = true; Joining = false; LastPeer = now;
				Status = "Connected: " + std::string(Peer.As_String());
			}
		}
	}
	// During a match the gameplay transport owns disconnect detection.
	if (Launch_Ready() && (PresenceReceived || CameraReceived)) return;
	Hosts.erase(std::remove_if(Hosts.begin(), Hosts.end(), [&](Host const & h) { return now - h.Seen > 5000; }), Hosts.end());
	if (Hosting) {
		auto expired = std::remove_if(Guests.begin(), Guests.end(), [&](Guest const & member) {
			return now - member.Seen > (Launch_Ready() || !ContinuationMaps.empty() ? 120000u : 5000u);
		});
		if (expired != Guests.end()) {
			Guests.erase(expired, Guests.end());
			Connected = !Guests.empty();
			Status = "A player disconnected.";
			Invalidate();
		}
	} else if ((Connected || Joining) && now - LastPeer > (Launch_Ready() || !ContinuationMaps.empty() ? 120000u : 5000u)) {
		Connected = Joining = false;
		Remote = {}; RemoteSequence = AcknowledgedSequence = 0; Local.Ready = false;
		RemoteContent = {}; LaunchStage = 0;
		Revision = 0; Map.clear(); Local.Available = false; HostRoster.clear();
		Status = Hosting ? "Player disconnected. Waiting..." : (Discovery ? "Connection timed out. Searching..." : "Timed out. Back and check IP / port forwarding.");
	}
	if (Connected && (LastLobby == 0 || now - LastLobby >= 250)) {
		Send_Lobby(); LastLobby = now;
	}
}


void AndroidLanProbe::Invalidate()
{
	LaunchStage = 0;
	if (Hosting) {
		++Revision;
		for (auto & guest : Guests) {
			guest.SeatInfo.Info.Ready = false;
			guest.Stage = 0;
		}
	}
	Local.Ready = Remote.Ready = false;
	++Sequence; LastLobby = 0;
}


bool AndroidLanProbe::Set_Player(std::string const & name, std::string const & side, std::string const & profile)
{
	if (Starting()) return false;
	if (!Valid_Text(name, 24) || !Valid_Text(side, 32) || !Valid_Profile(profile)) return false;
	if (Local.Name != name || Local.Side != side || Local.Profile != profile) {
		Local.Name = name; Local.Side = side; Local.Profile = profile; Invalidate();
	}
	return true;
}


AndroidLanProbe::CampaignMission const * AndroidLanProbe::Campaign_Mission(std::string const & map)
{
	for (auto const & mission : CampaignMissions) {
		if (map == mission.Id) return &mission;
	}
	return nullptr;
}

AndroidLanProbe::CampaignMission const * AndroidLanProbe::Campaign_Mission_For_File(std::string const & file)
{
	auto name = file.substr(file.find_last_of("/\\") + 1);
	for (char & ch : name) {
		if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
	}
	name = name.substr(0, name.find_last_of('.'));
	if (name.size() == 7 && name.substr(0, 2) == "SC" && name[5] == 'E'
		&& (name[2] == 'G' || name[2] == 'N')) {
		auto const number = name.substr(name[3] == '0' ? 4 : 3, name[3] == '0' ? 1 : 2);
		name = (name[2] == 'G' ? "GDI" : "NOD") + number + name[6];
	}
	for (auto const & mission : CampaignMissions) {
		if (name + ".MAP" == mission.File) return &mission;
	}
	return nullptr;
}

bool AndroidLanProbe::Begin_Campaign_Continuation(std::string const & map, uint32_t seed,
	std::vector<std::string> allowed)
{
	auto const * current = Campaign_Mission(Map);
	if (!Launch_Ready() || !current) return false;
	if (allowed.empty()) allowed.push_back(map);
	for (auto const & candidate : allowed) {
		auto const * mission = Campaign_Mission(candidate);
		if (!mission || mission == current || mission->Nod != current->Nod
			|| mission->Firestorm != current->Firestorm) return false;
	}
	if (Hosting) {
		if (std::find(allowed.begin(), allowed.end(), map) == allowed.end()) return false;
		allowed = {map};
	}
	ContinuationMaps = std::move(allowed);
	PresenceReceived = PresenceSent = PresenceStarted = 0;
	CameraReceived = CameraSent = 0;
	for (auto & camera : RemoteCameras) {
		camera.View = {};
		camera.Drag = {};
		camera.Received = 0;
	}
	RemoteForeground = true;
	LastPeer = Now;
	for (auto & guest : Guests) {
		guest.Seen = Now;
		guest.PresenceHeard = 0;
		guest.Foreground = true;
	}
	Invalidate();
	Local.Available = false;
	return !Hosting || Set_Map(map, seed, MAX_COMMANDERS);
}


bool AndroidLanProbe::Set_Map(std::string const & map, uint32_t seed, size_t capacity)
{
	if (Starting()) return false;
	if (Campaign_Scenario(map)) {
		if (Roster().size() > MAX_COMMANDERS || Local.Team == SPECTATOR || Playing_Count() != Roster().size()) return false;
		capacity = MAX_COMMANDERS;
	}
	if (!Hosting || capacity < 2 || capacity > MAX_SEATS || capacity < Playing_Count() || !Valid_Text(map, 64)) return false;
	if (Map != map || Seed != seed || Capacity != capacity) {
        Ruleset.Flags &= ~MatchRules::ResumeBattle;
        if (Ruleset.Assigned() && !Ruleset.Shared_AI() && !Campaign_Scenario(map)) Ruleset={};
        if ((Ruleset.Shared_AI() && Campaign_Scenario(map))) { Ruleset={}; Credits=10000; }
		if (Map != map) {
			Local.Spawn = -1;
			for (auto & guest : Guests) guest.SeatInfo.Info.Spawn = -1;
		}
		Capacity = capacity; Map = map; Seed = seed; Local.Available = false; Remote.Available = false; Invalidate();
	}
	return true;
}


bool AndroidLanProbe::Set_Credits(uint32_t credits)
{
	if (Starting() || !Hosting) return false;
	if (credits < 2500 || credits > 10000 || credits % 500 != 0) return false;

	if (Credits != credits) {
		Credits = credits;
		Invalidate();
	}
	return true;
}

bool AndroidLanProbe::MatchRules::Valid() const
{
    constexpr uint32_t supportedFlags = ((NoBuildingPastMiddle << 1) - 1) | CoopSkirmish | ResumeBattle | Responsibilities;
    if (Shared_AI() && (Resuming() || !(Flags & Bases))) return false;
	return !(Flags & ~supportedFlags) && Units <= 9 && ((Flags & Bases) || Units >= 1) && Speed <= 6 && Tech >= 1 && Tech <= 10
		&& (Assigned() || TruceMinutes == 0 || TruceMinutes == 3 || TruceMinutes == 5 || TruceMinutes == 10 || TruceMinutes == 15);
}

bool AndroidLanProbe::Set_Rules(MatchRules const & rules)
{
	if (!Hosting || Starting() || !rules.Valid() || ((rules.Resuming() || rules.Assigned()) && !rules.Shared_AI() && !Campaign_Scenario(Map))) return false;
	if (!(Ruleset == rules)) {
		Ruleset = rules;
		Invalidate();
	}
	return true;
}

void AndroidLanProbe::Set_Available(bool available)
{
	if (Starting()) return;
	if (Local.Available != available) {
		Local.Available = available; Invalidate();
	}
}


bool AndroidLanProbe::Set_Team_Colour(unsigned char team, unsigned char colour)
{
	if (Starting() || team > SPECTATOR || colour > AUTO_COLOUR) return false;
	if (Is_Co_Commanders() && team == SPECTATOR) return false;
	if (Local.Team != team || Local.Colour != colour) {
		Local.Team = team;
		Local.Colour = colour;
		if (team == SPECTATOR) Local.Spawn = -1;
		Invalidate();
	}
	return true;
}

bool AndroidLanProbe::Set_Spawn(int spot)
{
	if (Starting() || Local.Team == SPECTATOR || spot < -1 || spot >= int(MAX_SEATS)) return false;
	if (Is_Co_Commanders() && spot >= 0) return false;
	if (spot >= 0) {
		for (auto const & seat : Roster())
			if (seat.Slot != Slot && seat.Info.Spawn == spot) return false;
	}
	if (Local.Spawn != spot) {
		Local.Spawn = spot;
		Invalidate();
	}
	return true;
}

bool AndroidLanProbe::Spawns_Available() const
{
	std::array<bool, MAX_SEATS> occupied{};
	for (auto const & seat : Roster()) {
		int const spot = seat.Info.Spawn;
		if (spot < 0) continue;
		if (occupied[spot]) return false;
		occupied[spot] = true;
	}
	return true;
}

bool AndroidLanProbe::Resolve_Colours(std::vector<unsigned char> & colours) const
{
	auto roster = Roster();
	std::sort(roster.begin(), roster.end(), [](Seat const & a, Seat const & b) { return a.Slot < b.Slot; });
	colours.assign(MAX_SEATS, AUTO_COLOUR);
	std::array<bool, MAX_SEATS> used{};
	for (auto const & seat : roster) {
		auto const colour = seat.Info.Colour;
		if (colour == AUTO_COLOUR) continue;
		if (used[colour]) return false;
		used[colour] = true;
		colours[seat.Slot] = colour;
	}
	for (auto const & seat : roster) {
		if (seat.Info.Colour != AUTO_COLOUR) continue;
		auto free = std::find(used.begin(), used.end(), false);
		if (free == used.end()) return false;
		colours[seat.Slot] = static_cast<unsigned char>(free - used.begin());
		*free = true;
	}
	return true;
}

bool AndroidLanProbe::Colours_Available() const
{
	std::vector<unsigned char> colours;
	return Resolve_Colours(colours);
}

void AndroidLanProbe::Set_Ready(bool ready)
{
	if (Starting()) return;
	ready = ready && Connected && Local.Available && Compatible() && Colours_Available() && !Map.empty() && Revision != 0;
	if (Local.Ready != ready) { Local.Ready = ready; ++Sequence; LastLobby = 0; }
}


size_t AndroidLanProbe::Playing_Count() const
{
	auto const roster = Roster();
	return std::count_if(roster.begin(), roster.end(), [](Seat const & seat) {
		return seat.Info.Team != SPECTATOR;
	});
}

bool AndroidLanProbe::Valid_Player_Count() const
{
	size_t const players = Playing_Count();
    if (Ruleset.Shared_AI() && (Campaign_Scenario(Map) || Capacity!=MAX_COMMANDERS)) return false;
    if (Is_Co_Commanders()) return players >= 2 && players <= MAX_COMMANDERS && players == Roster().size();
	return players >= 2 && players <= Capacity;
}

bool AndroidLanProbe::Both_Ready() const
{
	if (!Valid_Player_Count()) return false;
	if (!Colours_Available() || !Spawns_Available()) return false;
	if (Hosting) {
		return Connected && Local.Ready && Local.Available && Compatible()
			&& std::all_of(Guests.begin(), Guests.end(), [&](Guest const & guest) {
				return guest.SeatInfo.Info.Ready && guest.SeatInfo.Info.Available && guest.Ack == Sequence;
			});
	}
	return Connected && Local.Ready && Remote.Ready && Local.Available && Remote.Available
		&& Compatible() && AcknowledgedSequence == Sequence;
}


void AndroidLanProbe::Set_Content(std::array<unsigned char, 20> const & digest)
{
	if (!Starting() && Content != digest) { Content = digest; Invalidate(); }
}


bool AndroidLanProbe::Compatible() const
{
	if (Content == std::array<unsigned char, 20>{}) return false;
	if (!Hosting) return Content == RemoteContent;
	return !Guests.empty() && std::all_of(Guests.begin(), Guests.end(), [&](Guest const & guest) {
		return guest.Digest == Content;
	});
}


bool AndroidLanProbe::Content_Mismatch() const
{
	if (Content == std::array<unsigned char, 20>{}) return false;
	auto differs = [&](auto const & digest) {
		return digest != std::array<unsigned char, 20>{} && digest != Content;
	};
	if (!Hosting) return differs(RemoteContent);
	return std::any_of(Guests.begin(), Guests.end(), [&](Guest const & guest) {
		return differs(guest.Digest);
	});
}

bool AndroidLanProbe::Request_Start()
{
	if (!Hosting || Starting() || !Both_Ready()) return false;
	LaunchStage = 1; ++Sequence; LastLobby = 0;
	return true;
}


void AndroidLanProbe::Send_Lobby()
{
	unsigned char bytes[SNAPSHOT_SIZE] = {'O','T','L','P',PROTOCOL,static_cast<unsigned char>(Hosting ? 6 : 5)};
	Write32(bytes + 8, Nonce);
	Write32(bytes + 12, Revision); Write32(bytes + 16, Sequence);
	bytes[20] = Local.Ready; bytes[21] = Local.Available;
	memcpy(bytes + 22, Local.Name.data(), Local.Name.size());
	memcpy(bytes + 46, Local.Side.data(), Local.Side.size());
	memcpy(bytes + 78, Map.data(), Map.size()); Write32(bytes + 142, Seed);
	Write32(bytes + 148, RemoteSequence);
	bytes[146] = LaunchStage;
	bytes[147] = Player_Choices(Local);
	std::copy(Content.begin(), Content.end(), bytes + 152);
	Write32(bytes + 172, Credits);
	memcpy(bytes + 176, Local.Profile.data(), Local.Profile.size());
	bytes[RULES_OFFSET - 1] = Local.Spawn + 1;
	Write32(bytes + RULES_OFFSET, Ruleset.Flags);
	bytes[RULES_OFFSET + 4] = Ruleset.Units;
	bytes[RULES_OFFSET + 5] = Ruleset.Speed;
	bytes[RULES_OFFSET + 6] = Ruleset.Tech;
	bytes[RULES_OFFSET + 7] = Ruleset.TruceMinutes;
	bytes[RULES_OFFSET + 8] = LocalGamePort;
	if (!Hosting) {
		Socket->Send_To(bytes, STATE_SIZE, Peer);
		return;
	}
	bytes[STATE_SIZE] = static_cast<unsigned char>(Capacity);
	for (auto const & guest : Guests) {
		Write32(bytes + 8, guest.Nonce);
		Write32(bytes + 148, guest.Sequence);
		bytes[STATE_SIZE + 1] = static_cast<unsigned char>(guest.SeatInfo.Slot);
		bytes[STATE_SIZE + 2] = 0;
		for (auto const & other : Guests) {
			if (other.SeatInfo.Slot == guest.SeatInfo.Slot) continue;
			auto * entry = bytes + STATE_SIZE + 3 + SEAT_SIZE * bytes[STATE_SIZE + 2]++;
			auto const & seat = other.SeatInfo;
			std::fill(entry, entry + SEAT_SIZE, 0);
			entry[0] = static_cast<unsigned char>(seat.Slot);
			Write32(entry + 1, seat.Address.Get_IP());
			entry[5] = seat.Info.Ready;
			entry[6] = seat.Info.Available;
			memcpy(entry + 7, seat.Info.Name.data(), seat.Info.Name.size());
			memcpy(entry + 31, seat.Info.Side.data(), seat.Info.Side.size());
			entry[63] = Player_Choices(seat.Info);
			memcpy(entry + 64, seat.Info.Profile.data(), seat.Info.Profile.size());
			entry[SEAT_SIZE - 1] = seat.Info.Spawn + 1;
		}
		Socket->Send_To(bytes, sizeof(bytes), guest.SeatInfo.Address);
	}
}


void AndroidLanProbe::Receive_Lobby(unsigned char const * bytes, Guest * guest)
{
	Player player;
	std::string map;
	uint32_t const credits = Read32(bytes + 172);
	if (credits < 2500 || credits > 10000 || credits % 500 != 0
		|| bytes[20] > 1 || bytes[21] > 1 || bytes[146] > 4 || !Read_Choices(bytes[147], player)
		|| !Read_Text(bytes + 22, 24, player.Name) || !Read_Text(bytes + 46, 32, player.Side)
		|| !Read_Text(bytes + 78, 64, map) || !Read_Profile(bytes + 176, player.Profile)) return;
	MatchRules const rules{Read32(bytes + RULES_OFFSET), bytes[RULES_OFFSET + 4], bytes[RULES_OFFSET + 5],
		bytes[RULES_OFFSET + 6], bytes[RULES_OFFSET + 7]};
	if ((rules.Resuming() || rules.Assigned()) && !rules.Shared_AI() && !Campaign_Scenario(map))return;
    if (!rules.Valid() || bytes[RULES_OFFSET - 1] > MAX_SEATS) return;
	if (!ContinuationMaps.empty() && std::find(ContinuationMaps.begin(), ContinuationMaps.end(), map) == ContinuationMaps.end()) return;
	player.Spawn = player.Team == SPECTATOR ? -1 : int(bytes[RULES_OFFSET - 1]) - 1;
	uint32_t const revision = Read32(bytes + 12), sequence = Read32(bytes + 16);
	if (revision == 0 || Read32(bytes + 148) > Sequence) return;
	std::array<unsigned char, 20> digest;
	std::copy(bytes + 152, bytes + 172, digest.begin());
	if (guest) {
		if (sequence < guest->Sequence || revision > Revision) return;
		auto & info = guest->SeatInfo.Info;
		if (map != Map) player.Spawn = -1;
		if (player.Name != info.Name || player.Side != info.Side || player.Team != info.Team
			|| player.Colour != info.Colour || player.Spawn != info.Spawn || player.Profile != info.Profile || digest != guest->Digest) Invalidate();
		player.Available = bytes[21] && revision == Revision && map == Map
			&& Read32(bytes + 142) == Seed && credits == Credits && rules == Ruleset && digest == Content;
		player.Ready = bytes[20] && player.Available;
		if (info.Ready != player.Ready || info.Available != player.Available) {
			++Sequence;
			LastLobby = 0;
		}
		info = std::move(player);
		guest->Sequence = sequence;
		guest->Ack = Read32(bytes + 148);
		guest->Stage = revision == Revision ? bytes[146] : 0;
		guest->Digest = digest;
		guest->Seen = Now;
		Advance_Start();
		return;
	}

	if (sequence < RemoteSequence || revision < Revision || bytes[RULES_OFFSET + 8] > 1) return;
	size_t const capacity = bytes[STATE_SIZE], slot = bytes[STATE_SIZE + 1], count = bytes[STATE_SIZE + 2];
	if (capacity < 2 || capacity > MAX_SEATS || slot == 0 || slot >= MAX_SEATS || count + 2 > MAX_SEATS) return;
	std::vector<Seat> roster;
	bool occupied[MAX_SEATS]{};
	occupied[0] = occupied[slot] = true;
	for (size_t i = 0; i < count; ++i) {
		auto const * entry = bytes + STATE_SIZE + 3 + i * SEAT_SIZE;
		size_t const index = entry[0];
		uint32_t const ip = Read32(entry + 1);
		if (index >= MAX_SEATS || occupied[index] || !ip || entry[5] > 1 || entry[6] > 1) return;
		Player info;
		if (!Read_Choices(entry[63], info) || !Read_Profile(entry + 64, info.Profile)) return;
		if (entry[7] && !Read_Text(entry + 7, 24, info.Name)) return;
		if (entry[31] && !Read_Text(entry + 31, 32, info.Side)) return;
		if (entry[SEAT_SIZE - 1] > MAX_SEATS) return;
		info.Spawn = info.Team == SPECTATOR ? -1 : int(entry[SEAT_SIZE - 1]) - 1;
		info.Ready = entry[5]; info.Available = entry[6];
		roster.push_back({std::move(info), IPXAddressClass(ip, 0), index});
		occupied[index] = true;
	}
	if (revision != Revision) {
		Local.Ready = false; ++Sequence; LastLobby = 0;
		if (map != Map) { Local.Available = false; Local.Spawn = -1; }
	}
	Revision = revision; Map = map; Seed = Read32(bytes + 142); Credits = credits; Ruleset = rules;
	LocalGamePort = bytes[RULES_OFFSET + 8] != 0;
	Capacity = capacity; Slot = slot; HostRoster = std::move(roster);
	player.Available = bytes[21]; player.Ready = bytes[20] && player.Available;
	Remote = std::move(player); RemoteSequence = sequence;
	AcknowledgedSequence = std::max(AcknowledgedSequence, Read32(bytes + 148));
	LastPeer = Now;
	if (RemoteContent != digest) {
		RemoteContent = digest;
		Invalidate();
	}
	if (!Compatible()) { Local.Ready = Remote.Ready = false; LaunchStage = 0; }
	bool const ready = Connected && Local.Ready && Remote.Ready && Local.Available && Remote.Available && Compatible() && Colours_Available() && Valid_Player_Count();
	if (Starting() && !Launch_Ready() && !ready) { Invalidate(); return; }
	unsigned char next = LaunchStage;
	if (LaunchStage == 0 && bytes[146] == 1 && ready) next = 2;
	if (LaunchStage == 2 && bytes[146] == 3 && ready) next = 4;
	if (LaunchStage == 2 && bytes[146] == 0) { next = 0; Local.Ready = false; }
	if (next != LaunchStage) { LaunchStage = next; ++Sequence; LastLobby = 0; }
}

void AndroidLanProbe::Advance_Start()
{
	if (LaunchStage == 0 || Launch_Ready()) return;
	if (!Local.Ready || !Compatible() || !Valid_Player_Count() || !Colours_Available() || std::any_of(Guests.begin(), Guests.end(), [](Guest const & guest) {
		return !guest.SeatInfo.Info.Ready;
	})) {
		Invalidate();
		return;
	}
	unsigned char const expected = LaunchStage == 1 ? 2 : 4;
	if (std::all_of(Guests.begin(), Guests.end(), [&](Guest const & guest) {
		return guest.Stage == expected && guest.Ack == Sequence;
	})) {
		LaunchStage = expected == 2 ? 3 : 4;
		++Sequence;
		LastLobby = 0;
	}
}

std::vector<AndroidLanProbe::Seat> AndroidLanProbe::Roster() const
{
	std::vector<Seat> roster{{Local, {}, Slot}};
	if (Hosting) {
		for (auto const & guest : Guests) roster.push_back(guest.SeatInfo);
	} else if (Connected) {
		roster.push_back({Remote, Peer, 0});
		roster.insert(roster.end(), HostRoster.begin(), HostRoster.end());
	}
	return roster;
}
