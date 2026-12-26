// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace co_commanders {

class ReturnWindow {
public:
	static constexpr std::uint64_t GraceMs = 60000;
	static constexpr std::uint64_t HeartbeatTimeoutMs = 2500;

	enum class State { Playing, Waiting, Expired };

	State Update(std::uint64_t now, std::uint64_t localAwaySince,
		std::uint64_t peerHeard, bool peerForeground)
	{
		if (Since && now - Since >= GraceMs) return State::Expired;
		bool const peerMissing = peerHeard && now - peerHeard >= HeartbeatTimeoutMs;
		bool const peerAway = peerHeard && (!peerForeground || peerMissing);
		if (!localAwaySince && !peerAway) {
			Since = 0;
			return State::Playing;
		}
		if (!Since) Since = now;
		if (peerMissing && peerHeard < Since) Since = peerHeard;
		if (localAwaySince && localAwaySince < Since) Since = localAwaySince;
		return now - Since >= GraceMs ? State::Expired : State::Waiting;
	}

	unsigned Seconds_Left(std::uint64_t now) const
	{
		if (!Since || now - Since >= GraceMs) return 0;
		return static_cast<unsigned>((GraceMs - (now - Since) + 999) / 1000);
	}

private:
	std::uint64_t Since = 0;
};

} // namespace co_commanders
