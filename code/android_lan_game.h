// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#ifdef __ANDROID__
#include "android_lan.h"

std::array<unsigned char, 20> Android_LAN_Content(std::string const & map);
class HouseClass;
class BuildingClass;
class FactoryClass;
class TechnoTypeClass;
class ObjectClass;
class xTargetClass;
class RelayConnection;
bool Android_LAN_Open_Transport(AndroidLanProbe const & lobby, std::shared_ptr<RelayConnection> relay = {});
bool Android_LAN_Check_Transport(AndroidLanProbe const & lobby, uint64_t now);
bool Android_LAN_Launch(std::unique_ptr<AndroidLanProbe> lobby);
void Android_LAN_Service();
void Android_LAN_Record_Start();
void Android_LAN_Record_Result(char const * outcome, char const * reason);
void Android_LAN_Mark_Surrender();
void Android_LAN_Reset();
bool Android_LAN_Active();
bool Android_LAN_Co_Commanders();
std::string Android_Commander_Checkpoint();
bool Android_Commander_Save();
bool Android_Commander_Resume_Setup(AndroidLanProbe* lobby);
bool Android_Commander_Matching_Save(AndroidLanProbe const& lobby);
bool Android_Commander_Resuming();
bool Android_Commander_Load();
void Android_Commander_Write_Pending();
std::string Android_Commander_Stats(int slot);
std::string Android_Commander_Name(int slot);
bool Android_Commander_Away(int id);
void Android_Commander_Request(int destination);
void Android_Commander_Apply(int sender,int kind,int value,xTargetClass const* target);
void Android_Commander_Order(int id,int category);
bool Android_Commander_Production(int id,int type,int index);
bool Android_Commander_Mark(int x,int y);
void Android_Commander_Draw(int x,int y);
bool Android_Commander_Point(int slot,int index,int& x,int& y,int& colour);
bool Android_Commander_Guest();
void Android_Commander_Reset();
bool Android_Shared_Skirmish();
bool Android_LAN_First_Campaign_Mission();
void Android_LAN_Advance_Campaign();
bool Android_LAN_Campaign_Pending();
bool Android_LAN_Take_Campaign_Continuation();
void Android_LAN_Set_Foreground(bool foreground);
bool Android_LAN_Return_Input_Blocked();
enum class AndroidCommanderReturn { Playing, Resumed, Ended };
AndroidCommanderReturn Android_LAN_Wait_For_Commander();
int Android_LAN_Commander_Colour(int fallback);
int Android_LAN_Selection_Colour(ObjectClass const & object);
void Android_LAN_Update_Commander_Drag(AndroidLanProbe::DragBox const & local);
void Android_LAN_Update_Commander_Camera(AndroidLanProbe::Camera const & local);
bool Android_LAN_Peer_Drag(size_t slot, AndroidLanProbe::DragBox & remote, int & colour);
bool Android_LAN_Peer_Camera(size_t slot, AndroidLanProbe::Camera & remote, int & colour);
bool Android_LAN_Bind_Commanders(HouseClass & house);
bool Android_LAN_Prepare_Commander_Seats();
bool Android_LAN_Is_Commander_Seat(int id);
bool Android_LAN_Request_Selection(ObjectClass const & object, bool selected);
bool Android_LAN_Selection_Allows(int sender, ObjectClass const & object);
void Android_LAN_Apply_Selection(int sender, xTargetClass const & target, bool selected);
void Android_LAN_Forget_Selection(ObjectClass const & object);

class AndroidProductionScope {
public:
	explicit AndroidProductionScope(int sender);
	~AndroidProductionScope();
	AndroidProductionScope(AndroidProductionScope const &) = delete;
	AndroidProductionScope & operator=(AndroidProductionScope const &) = delete;
private:
	int Previous;
};

int Android_LAN_Production_Owner(FactoryClass const * factory);
bool Android_LAN_Use_Production_Line(HouseClass const * house, int type, FactoryClass * & queue);
bool Android_LAN_Set_Production_Queue(HouseClass const * house, int type, FactoryClass * queue);
std::uint32_t Android_LAN_Production_Primary(HouseClass const * house, int type);
bool Android_LAN_Production_Builder_Allowed(BuildingClass const & building, std::uint32_t primary);
bool Android_LAN_Choose_Production_Primary(int sender, BuildingClass & building);
void Android_LAN_Forget_Production_Building(BuildingClass & building);
void Android_LAN_Forget_Production_Queue(FactoryClass const * factory);
bool Android_LAN_Production_Visible(HouseClass const * house, int type, FactoryClass * factory);
int Android_LAN_Queued_Production(HouseClass const & house, TechnoTypeClass const & type);
bool Android_LAN_Is_Local_Production_Primary(BuildingClass const & building);
bool Android_LAN_Uses_Relay();
std::string Android_LAN_Take_Error();
#endif
