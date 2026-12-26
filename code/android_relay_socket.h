// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "netsocket.h"
#include <string>

// Both game sockets share one WebSocket connection. Each polls its own channel;
// the lobby remains active while the game initializes its reliable transport.
class RelayConnection {
public:
	virtual ~RelayConnection() = default;
	virtual int Seat() const = 0;
	virtual bool Connected() const = 0;
	virtual bool Match_Event(char const * type, char const * first, char const * second) = 0;
	virtual bool Send(unsigned channel, unsigned seat, void const * data, int length) = 0;
	virtual TransferResult Receive(unsigned channel, void * data, int capacity, unsigned & seat) = 0;
};

inline IPXAddressClass Relay_Address(unsigned seat, unsigned short port)
{
	unsigned char const bytes[] = {192, 0, 2, static_cast<unsigned char>(seat + 1)};
	uint32_t address;
	std::memcpy(&address, bytes, sizeof(address));
	return IPXAddressClass(address, Socket_Network_Port(port));
}

class RelaySocket final : public SocketClass {
public:
	RelaySocket(std::shared_ptr<RelayConnection> connection, unsigned channel)
		: Connection(std::move(connection)), Channel(channel) {}

	bool Open(unsigned short port) override
	{
		Port = port ? port : LobbyPort;
		Opened = Connection && Connection->Connected() && Channel <= 1;
		return Opened;
	}
	void Close() override { Opened = false; }
	bool Is_Open() const override { return Opened && Connection->Connected(); }
	bool Set_Broadcast(bool enable) override { return !enable; }
	bool Set_Buffer_Sizes(int, int) override { return true; }
	void Clear_Error() override {}
	bool Local_Interfaces(std::vector<InterfaceType> &) override { return false; }

	TransferResult Send_To(void const * bytes, int length, IPXAddressClass const & to) override
	{
		if (!Is_Open()) return {SocketError::RESET, 0};
		if (!bytes || length <= 0 || length > MaxDatagram) return {SocketError::MESSAGE_SIZE, 0};
		if (to.Get_Port() && to.Get_Port() != Socket_Network_Port(Port)) return {SocketError::OTHER, 0};
		for (unsigned seat = 0; seat < Seats; ++seat) {
			if (Relay_Address(seat, Port).Get_IP() != to.Get_IP()) continue;
			return Connection->Send(Channel, seat, bytes, length)
				? TransferResult{SocketError::NONE, length} : TransferResult{SocketError::WOULD_BLOCK, 0};
		}
		return {SocketError::OTHER, 0};
	}

	TransferResult Receive_From(void * bytes, int capacity, IPXAddressClass & from) override
	{
		// A disconnected relay has no queued packets. Keep the engine's normal
		// lobby and match timeout paths responsible for ending the connection.
		if (!Is_Open()) return {SocketError::WOULD_BLOCK, 0};
		unsigned seat = Seats;
		auto result = Connection->Receive(Channel, bytes, capacity, seat);
		if (result.Error == SocketError::NONE) {
			if (seat >= Seats || result.Length <= 0 || result.Length > capacity || result.Length > MaxDatagram)
				return {SocketError::MESSAGE_SIZE, 0};
			from = Relay_Address(seat, Port);
		}
		return result;
	}

private:
	static constexpr unsigned Seats = 8;
	static constexpr unsigned short LobbyPort = 49152;
	static constexpr int MaxDatagram = 1400;
	std::shared_ptr<RelayConnection> Connection;
	unsigned Channel;
	unsigned short Port = 0;
	bool Opened = false;
};

#ifdef __ANDROID__
#include <jni.h>
std::shared_ptr<RelayConnection> Android_Create_Relay(JavaVM * vm, jobject activity,
	std::string const & origin, std::string const & room, std::string const & token,
	std::string const & joinKey, bool host);
bool Android_Has_Relay();
std::shared_ptr<RelayConnection> Android_Open_Relay(std::string const & origin, std::string const & room,
	std::string const & token, std::string const & joinKey, bool host);
#endif
