// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <vector>

namespace co_commanders {

class OrderRouting {
public:
    bool Configure(std::vector<int> const & seats, int local, int house, int limit)
    {
        if (seats.size() < 2 || seats.size() > 4 || house < 0 || house >= limit
            || std::find(seats.begin(), seats.end(), local) == seats.end()) return false;
        auto sorted = seats;
        std::sort(sorted.begin(), sorted.end());
        if (sorted.front() < 0 || sorted.back() >= limit
            || std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end()) return false;
        Seats = std::move(sorted);
        Local = local;
        House = house;
        return true;
    }

    int Local_Sender(int fallback) const { return Local >= 0 ? Local : fallback; }

    int Command_House(int sender) const
    {
        return House >= 0 && std::binary_search(Seats.begin(), Seats.end(), sender) ? House : sender;
    }

private:
    std::vector<int> Seats;
    int Local = -1;
    int House = -1;
};

} // namespace co_commanders
