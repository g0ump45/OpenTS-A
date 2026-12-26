// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace co_commanders {

enum class ProductionCategory { Infantry, Vehicles, Aircraft, Structures };

// The network seats choose the buildings. The attached factory still belongs
// to the shared house, which pays for production and owns the finished object.
template<class Factory>
class ProductionLines {
public:
	using Building = std::uint32_t;
	using Seat = std::size_t;
	static constexpr Building NoBuilding = static_cast<Building>(-1);

	enum class PrimaryResult { Selected, Cleared, Unavailable, Busy, Invalid };

	PrimaryResult Toggle_Primary(Seat seat, ProductionCategory category, Building building)
	{
		auto * line = Find(seat, category);
		if (!line || building == NoBuilding) return PrimaryResult::Invalid;
		if (line->Queue) return PrimaryResult::Busy;
		if (line->Primary == building) {
			line->Primary = NoBuilding;
			return PrimaryResult::Cleared;
		}
		for (auto const & commander : Lines) {
			for (auto const & other : commander) {
				if (other.Primary == building) return PrimaryResult::Unavailable;
			}
		}
		line->Primary = building;
		return PrimaryResult::Selected;
	}

	Building Primary(Seat seat, ProductionCategory category) const
	{
		auto const * line = Find(seat, category);
		return line ? line->Primary : NoBuilding;
	}

	int Resolve_Seat(Seat seat, ProductionCategory category, bool hasUnclaimedBuilding, int availablePeer) const
	{
		if (!Find(seat, category)) return -1;
		if (Primary(seat, category) != NoBuilding) return static_cast<int>(seat);
		if (hasUnclaimedBuilding || availablePeer < 0 || Seat(availablePeer) == seat) return -1;
		return Primary(availablePeer, category) != NoBuilding ? availablePeer : -1;
	}

	Factory * Queue(Seat seat, ProductionCategory category) const
	{
		auto const * line = Find(seat, category);
		return line ? line->Queue : nullptr;
	}

	bool Is_Claimed(Building building) const
	{
		if (building == NoBuilding) return false;
		for (auto const & commander : Lines) {
			for (auto const & line : commander) {
				if (line.Primary == building) return true;
			}
		}
		return false;
	}

	int Owner(Factory const * queue) const
	{
		if (!queue) return -1;
		for (Seat seat = 0; seat < SeatCount; ++seat) {
			for (auto const & line : Lines[seat]) {
				if (line.Queue == queue) return static_cast<int>(seat);
			}
		}
		return -1;
	}

	void Remove_Queue(Factory const * queue)
	{
		if (!queue) return;
		for (auto & commander : Lines) {
			for (auto & line : commander) {
				if (line.Queue == queue) line.Queue = nullptr;
			}
		}
	}

	bool Set_Queue(Seat seat, ProductionCategory category, Building building, Factory * queue)
	{
		auto * line = Find(seat, category);
		if (!line || building == NoBuilding || line->Primary != building) return false;
		if (line->Queue && queue && line->Queue != queue) return false;
		if (queue && line->Queue != queue && Owner(queue) >= 0) return false;
		line->Queue = queue;
		return true;
	}

	Factory * Remove_Building(Building building)
	{
		if (building == NoBuilding) return nullptr;
		for (auto & commander : Lines) {
			for (auto & line : commander) {
				if (line.Primary != building) continue;
				auto * queue = line.Queue;
				line = {};
				return queue;
			}
		}
		return nullptr;
	}

private:
	struct Line {
		Building Primary = NoBuilding;
		Factory * Queue = nullptr;
	};

	static constexpr std::size_t SeatCount = 4;
	static constexpr std::size_t CategoryCount = 4;
	std::array<std::array<Line, CategoryCount>, SeatCount> Lines{};

	Line const * Find(Seat seat, ProductionCategory category) const
	{
		std::size_t const index = static_cast<std::size_t>(category);
		return seat < SeatCount && index < CategoryCount ? &Lines[seat][index] : nullptr;
	}

	Line * Find(Seat seat, ProductionCategory category)
	{
		std::size_t const index = static_cast<std::size_t>(category);
		return seat < SeatCount && index < CategoryCount ? &Lines[seat][index] : nullptr;
	}
};

} // namespace co_commanders
