// SPDX-License-Identifier: GPL-3.0-or-later
#include "android_radar_view.h"
#include "co_commanders_selection.h"
#include "co_commanders_production.h"
#include "co_commanders_return.h"
#include "co_commanders_routing.h"
#include <cassert>
#include <cstdio>

int main()
{
	co_commanders::OrderRouting host;
	co_commanders::OrderRouting guest;
	assert(host.Local_Sender(6) == 6 && host.Command_House(4) == 4);
	assert(!host.Configure({4, 4}, 4, 2, 8));
	assert(!host.Configure({4, 7}, 5, 2, 8));
	assert(!host.Configure({4, 7}, 4, 8, 8));
	assert(host.Configure({4, 7}, 4, 2, 8));
	assert(guest.Configure({4, 7}, 7, 2, 8));
	assert(host.Local_Sender(2) == 4 && guest.Local_Sender(2) == 7);
	assert(host.Command_House(4) == 2 && host.Command_House(7) == 2);
	assert(guest.Command_House(4) == 2 && guest.Command_House(7) == 2);
	assert(guest.Command_House(3) == 3);
	assert(host.Configure({3, 0, 2, 1}, 3, 4, 8));
	for (int i = 0; i < 4; ++i) assert(host.Command_House(i) == 4);

	using Lines = co_commanders::ProductionLines<int>;
	using Result = Lines::PrimaryResult;
	using Category = co_commanders::ProductionCategory;
	Lines production;
	int firstQueue = 0, secondQueue = 0;
	assert(production.Toggle_Primary(0, Category::Vehicles, 100) == Result::Selected);
	assert(production.Toggle_Primary(1, Category::Vehicles, 100) == Result::Unavailable);
	assert(production.Toggle_Primary(1, Category::Vehicles, 101) == Result::Selected);
	assert(production.Set_Queue(0, Category::Vehicles, 100, &firstQueue));
	assert(!production.Set_Queue(1, Category::Vehicles, 101, &firstQueue));
	assert(production.Set_Queue(1, Category::Vehicles, 101, &secondQueue));
	assert(production.Owner(&firstQueue) == 0 && production.Owner(&secondQueue) == 1);
	assert(production.Queue(0, Category::Vehicles) == &firstQueue);
	assert(production.Queue(1, Category::Vehicles) == &secondQueue);
	assert(production.Queue(0, Category::Infantry) == nullptr);
	assert(production.Toggle_Primary(0, Category::Vehicles, 102) == Result::Busy);
	assert(production.Remove_Building(100) == &firstQueue);
	assert(production.Primary(0, Category::Vehicles) == Lines::NoBuilding);
	assert(production.Queue(1, Category::Vehicles) == &secondQueue);
	assert(production.Resolve_Seat(0, Category::Vehicles, false, 1) == 1);
	assert(production.Resolve_Seat(0, Category::Vehicles, true, 1) == -1);
	assert(production.Resolve_Seat(0, Category::Vehicles, false, -1) == -1);
	assert(production.Resolve_Seat(1, Category::Vehicles, true, -1) == 1);
	assert(production.Toggle_Primary(3, Category::Vehicles, 103) == Result::Selected);
	assert(production.Resolve_Seat(2, Category::Vehicles, false, 3) == 3);
	production.Remove_Queue(&secondQueue);
	assert(production.Owner(&secondQueue) == -1);
	assert(production.Toggle_Primary(1, Category::Vehicles, 101) == Result::Cleared);

	using ReturnWindow = co_commanders::ReturnWindow;
	using ReturnState = ReturnWindow::State;
	ReturnWindow returning;
	assert(returning.Update(1000, 0, 1000, true) == ReturnState::Playing);
	assert(returning.Update(2000, 0, 2000, false) == ReturnState::Waiting);
	assert(returning.Seconds_Left(2000) == 60);
	assert(returning.Update(61999, 0, 61999, true) == ReturnState::Playing);
	assert(returning.Update(70000, 0, 67500, true) == ReturnState::Waiting);
	assert(returning.Seconds_Left(70000) == 58);
	assert(returning.Update(130000, 0, 130000, true) == ReturnState::Expired);
	ReturnWindow local;
	assert(local.Update(8000, 5000, 8000, true) == ReturnState::Waiting);
	assert(local.Seconds_Left(8000) == 57);
	assert(local.Update(65000, 0, 65000, true) == ReturnState::Expired);

	co_commanders::SelectionReservations reservations;
	assert(reservations.Claim(0, 42));
	assert(reservations.Owner(42) == 0);
	assert(!reservations.Claim(1, 42));
	reservations.Release(1, 42);
	assert(reservations.Owns(0, 42));
	reservations.Release(0, 42);
	assert(reservations.Owner(42) == -1);
	assert(reservations.Claim(1, 42));
	assert(reservations.Claim(1, 43));
	assert(reservations.Claim(0, 44));
	reservations.Remove_Seat(1);
	assert(!reservations.Owns(1, 42) && !reservations.Owns(1, 43));
	assert(reservations.Owns(0, 44));
	reservations.Remove_Unit(44);
	assert(reservations.Claim(1, 44));

	using namespace android_radar;
	Bounds const radar{10, 20, 100, 100};
	assert((Project_View({25, 15, 120, 60}, radar, 0, 0, 1, 1, 60, 30) == Bounds{18, 58, 5, 4}));
	assert((Project_View({35, 15, 60, 30}, radar, 0, 0, 1, 1, 60, 30) == Bounds{29, 69, 3, 2}));
	assert((Project_View({10, 10, 120, 60}, radar, 0, 0, 1, 1, 60, 30) == Bounds{10, 38, 3, 4}));
	assert((Project_View({1000, 1000, 120, 60}, radar, 0, 0, 1, 1, 60, 30) == Bounds{}));
	std::puts("PASS: commander selection ownership, cleanup and independent radar projection");
}
