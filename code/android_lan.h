// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors
#pragma once

#include <cstdint>
#include "netsocket.h"
#include <array>
#include <string>
#include <vector>

// Lobby packets never enter the gameplay event queues.
class AndroidLanProbe {
public:
	static constexpr unsigned char PROTOCOL = 13;
	static constexpr size_t MAX_SEATS = 8;
	static constexpr size_t MAX_COMMANDERS = 4;
	// Reserved lobby identifiers for campaign missions.
	static constexpr char CO_COMMANDERS_MAP[] = "coop:scg01ea";
	static constexpr char CO_COMMANDERS_NOD_MAP[] = "coop:scn01ea";
	static constexpr char CO_COMMANDERS_GDI_SECOND[] = "coop:scg02ea";
	static constexpr char CO_COMMANDERS_NOD_SECOND[] = "coop:scn02ea";
	struct CampaignMission {
		char const * Id;
		char const * File;
		char const * Label;
		bool Nod;
		bool Firestorm;
	};
	static constexpr CampaignMission CampaignMissions[] = {
		{CO_COMMANDERS_MAP, "GDI1A.MAP", "GDI Mission 1", false, false},
		{CO_COMMANDERS_GDI_SECOND, "GDI2A.MAP", "GDI Mission 2", false, false},
		{"coop:gdi3a", "GDI3A.MAP", "GDI Mission 3A", false, false},
		{"coop:gdi3b", "GDI3B.MAP", "GDI Mission 3B", false, false},
		{"coop:gdi4a", "GDI4A.MAP", "GDI Mission 4", false, false},
		{"coop:gdi5a", "GDI5A.MAP", "GDI Mission 5A", false, false},
		{"coop:gdi5b", "GDI5B.MAP", "GDI Mission 5B", false, false},
		{"coop:gdi5c", "GDI5C.MAP", "GDI Mission 5C", false, false},
		{"coop:gdi6a", "GDI6A.MAP", "GDI Mission 6A", false, false},
		{"coop:gdi6b", "GDI6B.MAP", "GDI Mission 6B", false, false},
		{"coop:gdi7a", "GDI7A.MAP", "GDI Mission 7", false, false},
		{"coop:gdi8a", "GDI8A.MAP", "GDI Mission 8", false, false},
		{"coop:gdi9a", "GDI9A.MAP", "GDI Mission 9A", false, false},
		{"coop:gdi9b", "GDI9B.MAP", "GDI Mission 9B", false, false},
		{"coop:gdi9c", "GDI9C.MAP", "GDI Mission 9C", false, false},
		{"coop:gdi9d", "GDI9D.MAP", "GDI Mission 9D", false, false},
		{"coop:gdi10a", "GDI10A.MAP", "GDI Mission 10A", false, false},
		{"coop:gdi10b", "GDI10B.MAP", "GDI Mission 10B", false, false},
		{"coop:gdi11a", "GDI11A.MAP", "GDI Mission 11", false, false},
		{"coop:gdi12a", "GDI12A.MAP", "GDI Mission 12", false, false},
		{CO_COMMANDERS_NOD_MAP, "NOD1A.MAP", "Nod Mission 1", true, false},
		{CO_COMMANDERS_NOD_SECOND, "NOD2A.MAP", "Nod Mission 2", true, false},
		{"coop:nod3a", "NOD3A.MAP", "Nod Mission 3A", true, false},
		{"coop:nod3b", "NOD3B.MAP", "Nod Mission 3B", true, false},
		{"coop:nod4a", "NOD4A.MAP", "Nod Mission 4A", true, false},
		{"coop:nod4b", "NOD4B.MAP", "Nod Mission 4B", true, false},
		{"coop:nod5a", "NOD5A.MAP", "Nod Mission 5", true, false},
		{"coop:nod6a", "NOD6A.MAP", "Nod Mission 6A", true, false},
		{"coop:nod6b", "NOD6B.MAP", "Nod Mission 6B", true, false},
		{"coop:nod6c", "NOD6C.MAP", "Nod Mission 6C", true, false},
		{"coop:nod7a", "NOD7A.MAP", "Nod Mission 7A", true, false},
		{"coop:nod7b", "NOD7B.MAP", "Nod Mission 7B", true, false},
		{"coop:nod8a", "NOD8A.MAP", "Nod Mission 8", true, false},
		{"coop:nod9a", "NOD9A.MAP", "Nod Mission 9A", true, false},
		{"coop:nod9b", "NOD9B.MAP", "Nod Mission 9B", true, false},
		{"coop:nod10a", "NOD10A.MAP", "Nod Mission 10", true, false},
		{"coop:nod11a", "NOD11A.MAP", "Nod Mission 11", true, false},
		{"coop:nod12a", "NOD12A.MAP", "Nod Mission 12A", true, false},
		{"coop:nod12b", "NOD12B.MAP", "Nod Mission 12B", true, false},
		{"coop:fsgdi01", "FSGDI01.MAP", "GDI Mission 1", false, true},
		{"coop:fsgdi02", "FSGDI02.MAP", "GDI Mission 2", false, true},
		{"coop:fsgdi03", "FSGDI03.MAP", "GDI Mission 3", false, true},
		{"coop:fsgdi04", "FSGDI04.MAP", "GDI Mission 4", false, true},
		{"coop:fsgdi05", "FSGDI05.MAP", "GDI Mission 5", false, true},
		{"coop:fsgdi06", "FSGDI06.MAP", "GDI Mission 6", false, true},
		{"coop:fsgdi07", "FSGDI07.MAP", "GDI Mission 7", false, true},
		{"coop:fsgdi08", "FSGDI08.MAP", "GDI Mission 8", false, true},
		{"coop:fsgdi09", "FSGDI09.MAP", "GDI Mission 9", false, true},
		{"coop:fsnod01", "FSNOD01.MAP", "Nod Mission 1", true, true},
		{"coop:fsnod02", "FSNOD02.MAP", "Nod Mission 2", true, true},
		{"coop:fsnod03", "FSNOD03.MAP", "Nod Mission 3", true, true},
		{"coop:fsnod04", "FSNOD04.MAP", "Nod Mission 4", true, true},
		{"coop:fsnod05", "FSNOD05.MAP", "Nod Mission 5", true, true},
		{"coop:fsnod06", "FSNOD06.MAP", "Nod Mission 6", true, true},
		{"coop:fsnod07", "FSNOD07.MAP", "Nod Mission 7", true, true},
		{"coop:fsnod08", "FSNOD08.MAP", "Nod Mission 8", true, true},
		{"coop:fsnod09", "FSNOD09.MAP", "Nod Mission 9", true, true},
	};
	static CampaignMission const * Campaign_Mission(std::string const & map);
	static CampaignMission const * Campaign_Mission_For_File(std::string const & file);
	static char const * Campaign_Label(std::string const & map) {
		auto const * mission = Campaign_Mission(map);
		return mission ? mission->Label : nullptr;
	}
	static char const * Campaign_Scenario(std::string const & map) {
		auto const * mission = Campaign_Mission(map);
		return mission ? mission->File : nullptr;
	}
	bool Campaign_First_Mission() const { return Map == CO_COMMANDERS_MAP || Map == CO_COMMANDERS_NOD_MAP; }
	bool Begin_Campaign_Continuation(std::string const & map, uint32_t seed,
		std::vector<std::string> allowed = {});
	bool Is_Co_Commanders() const { return Campaign_Scenario(Map) != nullptr || Ruleset.Shared_AI(); }
	static constexpr unsigned char AUTO_COLOUR = MAX_SEATS;
	static constexpr unsigned char SPECTATOR = MAX_SEATS + 1;
	static constexpr unsigned short PORT = 49152;
	static constexpr unsigned short DIRECT_GAME_PORT = 49153;
	static constexpr unsigned short LAN_GAME_PORT = 49154;
	unsigned short Game_Port() const { return Campaign_Scenario(Map) || LocalGamePort ? LAN_GAME_PORT : DIRECT_GAME_PORT; }
	struct Host { IPXAddressClass Address; uint64_t Seen; };
	explicit AndroidLanProbe(std::unique_ptr<SocketClass> socket);
	bool Open(bool host, uint32_t nonce, bool discovery = true);
	bool Join_Address(std::string const & address);
	void Tick(uint64_t now);
	// Lepton centres and visible world-pixel extents.
	using Camera = std::array<uint32_t, 4>;
	using DragBox = std::array<int, 4>;
	void Send_Camera(Camera const & camera, DragBox const & drag = {});
	bool Peer_Camera(size_t slot, Camera & camera, DragBox * drag = nullptr) const;
	void Send_Commander_Presence(bool foreground);
    bool Leave_Commander(size_t slot);
	uint64_t Commander_Presence(bool & foreground) const;
	void Join(size_t index);
	void Join_Peer(IPXAddressClass const & address);
	bool Set_Player(std::string const & name, std::string const & side, std::string const & profile = {});
	bool Set_Map(std::string const & map, uint32_t seed, size_t capacity = MAX_SEATS);
	void Set_Available(bool available);
	void Set_Ready(bool ready);
	bool Set_Team_Colour(unsigned char team, unsigned char colour);
	bool Colours_Available() const;
	bool Set_Spawn(int spot);
	bool Spawns_Available() const;
	static constexpr size_t CHAT_LENGTH = 72;
	bool Send_Chat(std::string const & text);
	std::vector<std::string> ChatHistory;
	bool ChatMuted = false;
	uint32_t ChatRevision = 0;
	size_t Playing_Count() const;
	bool Valid_Player_Count() const;
	bool Resolve_Colours(std::vector<unsigned char> & colours) const;
	struct Player {
		std::string Name, Side, Profile;
		bool Ready = false, Available = false;
		unsigned char Team = 0, Colour = AUTO_COLOUR;
	int Spawn = -1;
	};
	struct Seat {
		Player Info;
		IPXAddressClass Address;
		size_t Slot;
	};
	std::vector<Seat> Roster() const;
	size_t Local_Slot() const { return Slot; }
	size_t Capacity = MAX_SEATS;
	Player Local, Remote;
	std::string Map;
	uint32_t Seed = 0, Revision = 0;
	uint32_t Credits = 10000;
	bool Set_Credits(uint32_t credits);
	struct MatchRules {
		enum Flag : uint32_t {
			ResumeBattle=1u<<30, Responsibilities = 1u << 29, CoopSkirmish = 1u << 27,
            ShortGame = 1u << 0, Crates = 1u << 1, Fog = 1u << 2, Bridges = 1u << 3,
			Redeploy = 1u << 4, MultiEngineer = 1u << 5, BuildOffAlly = 1u << 6,
			Alliances = 1u << 7, HarvesterTruce = 1u << 8,
			NoEngineerAttacks = 1u << 9, NoHarvesterScouting = 1u << 10,
			NoHarvesterBombing = 1u << 11, NoSuperweapons = 1u << 12,
			OneFactoryPerType = 1u << 13, RemakeOnDesync = 1u << 14,
			ForfeitOnQuit = 1u << 15, SwapStartsOnRematch = 1u << 16, NoSpectatorAdvice = 1u << 17, Bases = 1u << 18, NoBuildingPastMiddle = 1u << 19,
		};
		uint32_t Flags = ShortGame | Bridges | Redeploy | Alliances | Bases;
		unsigned char Units = 0, Speed = 2, Tech = 10, TruceMinutes = 0;
		bool operator==(MatchRules const & other) const {
			return Flags == other.Flags && Units == other.Units && Speed == other.Speed
				&& Tech == other.Tech && TruceMinutes == other.TruceMinutes;
		}
		// Co-op has no versus truce. Reuse its wire byte for four two-bit assignments.
        bool Resuming() const {return Flags & ResumeBattle;}
        bool Assigned() const {return Flags & Responsibilities;}
        int Duty(size_t slot) const {return Assigned() && slot<4 ? (TruceMinutes>>(2*slot))&3 : 0;}
        void Assign(size_t slot,int duty){
            if(Assigned() && slot<4 && duty>=0 && duty<=3)
                TruceMinutes=(TruceMinutes&~(3u<<(2*slot)))|(unsigned(duty)<<(2*slot));
        }
        static const char* Duty_Name(int duty){
            constexpr const char* names[]={"Flexible","Economy","Defence","Assault"};
            return names[duty&3];
        }
        bool Shared_AI() const { return Flags & CoopSkirmish; }
        bool Valid() const;
	};
	MatchRules const & Rules() const { return Ruleset; }
	bool Set_Rules(MatchRules const & rules);
	bool Both_Ready() const;
	void Set_Content(std::array<unsigned char, 20> const & digest);
	bool Compatible() const;
	bool Content_Mismatch() const;
	bool Request_Start();
	bool Starting() const { return LaunchStage != 0; }
	bool Launch_Ready() const { return LaunchStage == 4; }
	IPXAddressClass Peer_Address() const { return Peer; }
	bool Is_Host() const { return Hosting; }
	std::vector<Host> Hosts;
	std::string Status;
	bool Connected = false;
private:
	MatchRules Ruleset;
	std::vector<std::string> ContinuationMaps;
	struct CameraState {
		Camera View{};
		DragBox Drag{};
		uint64_t Received = 0;
		uint32_t Sequence = 0;
	};
	std::array<CameraState, MAX_SEATS> RemoteCameras{};
	uint64_t CameraSent = 0, CameraReceived = 0;
	uint32_t CameraSequence = 0;
	uint64_t PresenceSent = 0, PresenceReceived = 0, PresenceStarted = 0;
	uint32_t PresenceSequence = 0, RemotePresenceSequence = 0;
	bool LastForegroundSent = true, RemoteForeground = true;
	std::unique_ptr<SocketClass> Socket;
	std::vector<IPXAddressClass> Broadcasts;
	IPXAddressClass Peer;
	bool Hosting = false, Joining = false, Active = false, Discovery = true;
	bool LocalGamePort = false;
	struct Guest {
		Seat SeatInfo;
		uint32_t Nonce, Sequence = 0, Ack = 0;
		uint64_t Seen;
		std::array<unsigned char, 20> Digest{};
		unsigned char Stage = 0;
		uint32_t ChatSequence = 0;
		uint64_t LastChat = 0;
		uint64_t PresenceHeard = 0;
		uint32_t PresenceSequence = 0;
		bool Foreground = true;
	};
	std::vector<Guest> Guests;
	std::vector<Seat> HostRoster;
	size_t Slot = 0;
	uint32_t Nonce = 0;
	uint64_t LastSend = 0, LastPeer = 0, Now = 0;
	uint64_t LastLobby = 0;
	uint32_t Sequence = 0, RemoteSequence = 0;
	uint32_t AcknowledgedSequence = 0;
	std::array<unsigned char, 20> Content{}, RemoteContent{};
	unsigned char LaunchStage = 0;
	uint32_t ChatSequence = 0, ReceivedChat = 0;
	uint64_t LastChat = 0;
	void Relay_Chat(std::string const & name, std::string const & text);
	void Add_Chat(std::string const & name, std::string const & text);
	void Invalidate();
	void Send_Lobby();
	void Receive_Lobby(unsigned char const * bytes, Guest * guest);
	void Advance_Start();
	bool Send(unsigned char type, uint32_t nonce, IPXAddressClass const & to);
};
