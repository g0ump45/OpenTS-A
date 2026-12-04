// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors
#pragma once

#include <cstdint>
#include "netsocket.h"
#include <array>
#include <string>

// Lobby packets never enter the gameplay event queues.
class AndroidLanProbe {
public:
	static constexpr unsigned char PROTOCOL = 10;
	static constexpr size_t MAX_SEATS = 8;
	static constexpr unsigned char AUTO_COLOUR = MAX_SEATS;
	static constexpr unsigned char SPECTATOR = MAX_SEATS + 1;
	static constexpr unsigned short PORT = 49152;
	struct Host { IPXAddressClass Address; uint64_t Seen; };
	explicit AndroidLanProbe(std::unique_ptr<SocketClass> socket);
	bool Open(bool host, uint32_t nonce, bool discovery = true);
	bool Join_Address(std::string const & address);
	void Tick(uint64_t now);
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
	std::unique_ptr<SocketClass> Socket;
	std::vector<IPXAddressClass> Broadcasts;
	IPXAddressClass Peer;
	bool Hosting = false, Joining = false, Active = false, Discovery = true;
	struct Guest {
		Seat SeatInfo;
		uint32_t Nonce, Sequence = 0, Ack = 0;
		uint64_t Seen;
		std::array<unsigned char, 20> Digest{};
		unsigned char Stage = 0;
		uint32_t ChatSequence = 0;
		uint64_t LastChat = 0;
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
