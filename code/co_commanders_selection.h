// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <map>

namespace co_commanders {

// Apply requests in simulation order on every peer. A seat identifies a
// network participant independently of the faction issuing the unit order.
class SelectionReservations {
public:
	using Seat = std::uint8_t;
	using Unit = std::uint32_t;

	bool Claim(Seat seat, Unit unit)
	{
		auto const [position, inserted] = Owners.try_emplace(unit, seat);
		return inserted || position->second == seat;
	}

	bool Can_Claim(Seat seat, Unit unit) const
	{
		auto const position = Owners.find(unit);
		return position == Owners.end() || position->second == seat;
	}

	bool Owns(Seat seat, Unit unit) const
	{
		auto const position = Owners.find(unit);
		return position != Owners.end() && position->second == seat;
	}

	int Owner(Unit unit) const
	{
		auto const position = Owners.find(unit);
		return position == Owners.end() ? -1 : position->second;
	}

	void Release(Seat seat, Unit unit)
	{
		if (Owns(seat, unit)) Owners.erase(unit);
	}

	void Remove_Unit(Unit unit) { Owners.erase(unit); }

	void Remove_Seat(Seat seat)
	{
		for (auto it = Owners.begin(); it != Owners.end();) {
			if (it->second == seat) it = Owners.erase(it);
			else ++it;
		}
	}

private:
	std::map<Unit, Seat> Owners;
};

} // namespace co_commanders
