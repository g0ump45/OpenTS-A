#include <fstream>
// SPDX-License-Identifier: GPL-3.0-or-later
#include "always.h"
#ifdef __ANDROID__
#include "android_lan_game.h"
#include "infantry.h"
#include "infatype.h"
#include "unit.h"
#include "gamedirs.h"
#include "_keyboar.h"
#include "_map.h"
#include "_surface.h"
#include "chat.h"
#include "android_relay_socket.h"
#include "addon.h"
#include "ccfile.h"
#include "conquer.h"
#include "co_commanders_selection.h"
#include "co_commanders_production.h"
#include "co_commanders_return.h"
#include "movieskip.h"
#include "mschoice.h"
#include "android_options.h"
#include <random>
#include "building.h"
#include "unittype.h"
#include "_rules.h"
#include "_rect.h"
#include "builtype.h"
#include "factory.h"
#include "techno.h"
#include "tag.h"
#include "dbgprint.h"
#include "dialog.h"
#include "desyncdlg.h"
#include "enviro.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "ipxmgr.h"
#include "keyboard.h"
#include "netshare.h"
#include "netdlg.h"
#include <algorithm>
#include "nettime.h"
#include "queue.h"
#include "rules.h"
#include "savemgr.h"
#include "saveload.h"
#include "scenario.h"
#include "scheme.h"
#include "session.h"
#include "dsurface.h"
#include "sha.h"
#include "_rand.h"
#include <chrono>
#include <atomic>
#include <string_view>

extern bool Android_German_Game();
extern bool Android_Spanish_Game();
extern bool Android_French_Game();

namespace {
char const * MatchText(char const * en, char const * de, char const * es, char const * fr)
{
    if (Android_German_Game()) return de;
    if (Android_Spanish_Game()) return es;
    return Android_French_Game() ? fr : en;
}

std::unique_ptr<AndroidLanProbe> ActiveLobby;
co_commanders::SelectionReservations Reservations;
using ProductionLines = co_commanders::ProductionLines<FactoryClass>;
using ProductionCategory = co_commanders::ProductionCategory;
ProductionLines Production;
int ProductionSender = -1;
AndroidLanProbe::Camera LocalCamera{};
AndroidLanProbe::DragBox LocalDrag{};
struct CommanderView {
	AndroidLanProbe::Camera Camera{};
	AndroidLanProbe::DragBox Drag{};
};
std::array<CommanderView, AndroidLanProbe::MAX_SEATS> CommanderViews{};
uint64_t LastCameraDisplay = 0;
std::atomic<uint64_t> LocalAwaySince{0};
std::atomic<bool> ReturnInputBlocked{false};
using ReturnState = co_commanders::ReturnWindow::State;
co_commanders::ReturnWindow CommanderReturn;
ReturnState CommanderState = ReturnState::Playing;
int MatchSeatCount = 0;
bool CampaignPending = false;
short CampaignStage = -1;
std::string NetworkError;
bool TransportOpen = false;
bool TransportUsesRelay = false;
std::shared_ptr<RelayConnection> MatchRelay;
bool MatchStarted = false, MatchRecorded = false, LocalSurrender = false;
std::vector<IPXAddressClass> TransportPeers;
std::vector<uint32_t> TransportSeen;
uint64_t LastTransportSend = 0;

uint64_t Milliseconds()
{
	return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

IPXAddressClass Game_Address(AndroidLanProbe const & lobby, AndroidLanProbe::Seat const & seat)
{
	return IPXAddressClass(seat.Address.Get_IP(), Socket_Network_Port(lobby.Game_Port()));
}
}

std::array<unsigned char, 20> Android_LAN_Content(std::string const & map)
{
	std::array<unsigned char, 20> digest{};
	auto const * campaign = AndroidLanProbe::Campaign_Mission(map);
	if (campaign && campaign->Firestorm && !Addon_Installed(ADDON_FIRESTORM)) return digest;
	CCFileClass file(campaign ? campaign->File : map.c_str());
	if (!file.Open(FileClass::READ)) return digest;
	SHAEngine sha;
	if (campaign) {
		constexpr char format[] = "Co-Commander 11";
		sha.Hash(format, sizeof(format));
		sha.Hash(map.data(), map.size());
	}
	char buffer[16384];
	int remaining = file.Size();
	if (remaining <= 0) return digest;
	while (remaining > 0) {
		int count = file.Read(buffer, std::min(remaining, int(sizeof(buffer))));
		if (count <= 0) return digest;
		sha.Hash(buffer, count); remaining -= count;
	}
	uint32_t const compatibility[] = {3, uint32_t(sizeof(EventClass)), uint32_t(sizeof(GlobalPacketType)),
		uint32_t(Addon_Enabled(ADDON_FIRESTORM)), uint32_t(RulesClass::Get_Rule_Unique_ID()),
		uint32_t(RulesClass::Get_Art_Unique_ID()), uint32_t(RulesClass::Get_AI_Unique_ID())};
	sha.Hash(compatibility, sizeof(compatibility));
	sha.Result(digest.data());
	return digest;
}

bool Android_LAN_Open_Transport(AndroidLanProbe const & lobby, std::shared_ptr<RelayConnection> relay)
{
	TransportUsesRelay = bool(relay);
	MatchRelay = relay;
	Ipx.Configure_Direct_Peers(lobby.Game_Port(), relay ? std::make_unique<RelaySocket>(relay, 1) : nullptr);
	TransportPeers.clear();
	for (auto const & seat : lobby.Roster()) {
		if (seat.Slot == lobby.Local_Slot()) continue;
		TransportPeers.push_back(Game_Address(lobby, seat));
		Ipx.Add_Peer(TransportPeers.back());
	}
	TransportSeen.clear(); LastTransportSend = 0;
	TransportOpen = Ipx.Init() != 0;
	if (!TransportOpen) Ipx.Shutdown();
	else Ipx.Set_Timing(TIMER_SECOND, unsigned(-1), 10 * TIMER_SECOND);
	return TransportOpen;
}

bool Android_LAN_Check_Transport(AndroidLanProbe const & lobby, uint64_t now)
{
	if (!TransportOpen) return false;
	unsigned char expected[12] = {'O','T','G','A','M','E','3',0};
	for (int i = 0; i < 4; ++i) expected[8 + i] = static_cast<unsigned char>(lobby.Seed >> (24 - i * 8));

	if (LastTransportSend == 0 || now - LastTransportSend >= 500) {
		for (auto & peer : TransportPeers) Ipx.Send_Global_Message(expected, sizeof(expected), 0, &peer);
		LastTransportSend = now;
	}
	Ipx.Service();
	unsigned char bytes[sizeof(GlobalPacketType)];
	int length; unsigned short product; IPXAddressClass from;
	for (int i = 0; i < 32 && Ipx.Get_Global_Message(bytes, sizeof(bytes), &length, &from, &product); ++i) {
		if (length == sizeof(expected) && !memcmp(bytes, expected, sizeof(expected))
			&& from.Get_Port() == Socket_Network_Port(lobby.Game_Port())
			&& product == IPXGlobalConnClass::COMMAND_AND_CONQUER2
			&& std::any_of(TransportPeers.begin(), TransportPeers.end(), [&](auto const & peer) { return from.Get_IP() == peer.Get_IP(); })
			&& std::find(TransportSeen.begin(), TransportSeen.end(), from.Get_IP()) == TransportSeen.end())
			TransportSeen.push_back(from.Get_IP());
	}
	return !TransportPeers.empty() && TransportSeen.size() == TransportPeers.size();
}

bool Android_LAN_Launch(std::unique_ptr<AndroidLanProbe> lobby)
{
	if (!lobby || !lobby->Launch_Ready() || !TransportOpen || TransportPeers.empty() || TransportSeen.size() != TransportPeers.size()) return false;
	int map = -1;
	for (int i = 0; i < Session.Scenarios.Count(); ++i)
		if (lobby->Map == Session.Scenarios[i]->Get_Filename()) map = i;
	auto const * campaign = AndroidLanProbe::Campaign_Scenario(lobby->Map);
	bool const coCommanders = campaign != nullptr;
	if (coCommanders) {
		if (!CCFileClass(campaign).Is_Available()) return false;
	} else if (map < 0) {
		return false;
	}
	auto const& hostSide=lobby->Is_Host()?lobby->Local.Side:lobby->Remote.Side;
    bool shared=lobby->Rules().Shared_AI();
    int const localSide = HouseTypeClass::From_Name((shared?hostSide:lobby->Local.Side).c_str());
	auto const roster = lobby->Roster();
	std::vector<unsigned char> colours;
	if (!lobby->Resolve_Colours(colours) || !lobby->Spawns_Available()) return false;
	auto byColour = roster;
	std::sort(byColour.begin(), byColour.end(), [&](auto const & a, auto const & b) {
		return colours[a.Slot] < colours[b.Slot];
	});
	if (localSide < 0 || !lobby->Valid_Player_Count() || roster.size() > AndroidLanProbe::MAX_SEATS
		|| (!coCommanders && (shared?2:int(lobby->Playing_Count())) > RandomMapWaypointCount(map))) return false;
	for (auto const & seat : roster)
		if (HouseTypeClass::From_Name(seat.Info.Side.c_str()) < 0) return false;
	Session.Options = {};
	if (coCommanders) {
		Scen->Set_Scenario_Name(campaign);
	} else if (!Set_Scenario_Info_From_Index(map)) {
		return false;
	}
	Session.Options.ScenarioIndex = map;
	Session.Options.Credits = lobby->Credits;
	using Rules = AndroidLanProbe::MatchRules;
	auto const & rules = lobby->Rules();
	Session.Options.Bases = rules.Flags & Rules::Bases;
	Session.Options.BridgeDestruction = rules.Flags & Rules::Bridges;
	Session.Options.ShortGame = rules.Flags & Rules::ShortGame;
	Session.Options.Goodies = rules.Flags & Rules::Crates;
	Session.Options.FogOfWar = rules.Flags & Rules::Fog;
	Session.Options.MCVRedeploy = rules.Flags & Rules::Redeploy;
	Session.Options.CrapEngineers = rules.Flags & Rules::MultiEngineer;
	Session.Options.BuildOffAlly = rules.Flags & Rules::BuildOffAlly;
	Session.Options.HarvTruce = rules.Flags & Rules::HarvesterTruce;
	Session.Options.AlliesAllowed = rules.Flags & Rules::Alliances;
	Session.Options.GameSpeed = rules.Speed;
	Session.Options.UnitCount = rules.Units + (Session.Options.Bases ? 1 : 0); // The engine counts the starting MCV.
	Session.Options.AIPlayers = shared ? 1 : 0;
    Session.Options.AIDifficulty = DIFF_NORMAL;
	BuildLevel = rules.Tech;
	Options.GameSpeed = rules.Speed;
	Options.Difficulty = DIFF_NORMAL;
	for (int i = 0; i < Session.Players.Count(); ++i) delete Session.Players[i];
	Session.Players.Clear();
	for (int i = 0; i < Session.Computers.Count(); ++i) delete Session.Computers[i];
	Session.Computers.Clear();
	for (auto const & seat : roster) {
		auto * node = new NodeNameType{};
		snprintf(node->Name, sizeof(node->Name), "%u: %s", unsigned(seat.Slot + 1), seat.Info.Name.c_str());
		// Movie votes need distinct, stable IDs before the scenario creates houses.
        if (coCommanders) node->Player.ID = seat.Slot;
        node->Player.Color = colours[seat.Slot];
		node->Player.SpawnChoice = shared ? -1 : seat.Info.Spawn;
		node->Player.IsObserver = seat.Info.Team == AndroidLanProbe::SPECTATOR;
		// Assign_Houses gives players house IDs in colour order.
		if (!shared && seat.Info.Team != 0 && !node->Player.IsObserver) {
			for (size_t i = 0; i < byColour.size(); ++i)
				if (byColour[i].Slot != seat.Slot && byColour[i].Info.Team == seat.Info.Team)
					node->Player.AlliesMask |= 1u << i;
		}
		node->Player.House = shared ? localSide : HouseTypeClass::From_Name(seat.Info.Side.c_str());
		node->Player.ProcessTime = -1;
		if (seat.Slot == lobby->Local_Slot()) node->Address.Set_Address(0, Socket_Network_Port(lobby->Game_Port()));
		else node->Address = Game_Address(*lobby, seat);
		Session.Players.Add(node);
		if (seat.Slot == 0) snprintf(Session.MasterPlayerName, sizeof(Session.MasterPlayerName), "%s", node->Name);
	}
	snprintf(Session.Handle, sizeof(Session.Handle), "%s", Session.Players[0]->Name);
	Session.House = HousesType(localSide); Session.ColorIdx = colours[lobby->Local_Slot()];
	Session.PrefColor = Session.ColorIdx; Session.MasterPlayerID = -1;
	Session.NumPlayers = roster.size();
	Session.MaxPlayers = std::max(lobby->Capacity, roster.size());
	Session.Type = GAME_IPX; Session.CommProtocol = COMM_PROTOCOL_MULTI_E_COMP;
	Session.NetOpen = false; Session.LoadGame = Session.Suspended = Session.Play = false;
	Session.IsWDT = false; Session.SquadAlliances = false; Session.Solo = false;
	Session.FrameSendRate = DEFAULT_FRAME_SEND_RATE; Session.MaxAhead = Session.FrameSendRate * 3;
	Session.MaxMaxAhead = Session.MaxAhead; Session.ConnTimeout = 120 * TIMER_SECOND;
	Session.ReconnectTimeout = 60 * TIMER_SECOND;
	MatchSeatCount = Session.Players.Count();
	snprintf(Session.GameName, sizeof(Session.GameName), "Android LAN");
	Seed = lobby->Seed;
	new (&Environment) EnvironmentClass;
	DebugString("Android LAN launch: map=%s seed=%u local=%s remote=%s endpoint=%s\n",
		lobby->Map.c_str(), unsigned(Seed), Session.Players[0]->Name, Session.Players[1]->Name,
		Session.Players[1]->Address.As_String());
	MovieSkip::Begin_Match();
	CampaignStage = -1;
    ActiveLobby = std::move(lobby);
    Android_Commander_Reset();
    Android_Commander_Save();
	return true;
}

void Android_LAN_Service()
{
	if (!ActiveLobby) return;
	uint64_t const now = Milliseconds();
	ActiveLobby->Tick(now);
	uint64_t const away = LocalAwaySince.load();
	ActiveLobby->Send_Commander_Presence(away == 0);
	if (GameActive && ScenarioActive && MatchSeatCount>1 && Session.Players.Count() == MatchSeatCount) {
		bool peerForeground;
		uint64_t const peerHeard = ActiveLobby->Commander_Presence(peerForeground);
		CommanderState = CommanderReturn.Update(now, away, peerHeard, peerForeground);
		ReturnInputBlocked.store(CommanderState != ReturnState::Playing);
	}
	if (!Android_LAN_Co_Commanders()) return;
	if (LocalCamera[2] != 0) ActiveLobby->Send_Camera(LocalCamera, LocalDrag);
	bool changed = false;
	int64_t const elapsed = std::clamp<uint64_t>(now - LastCameraDisplay, 1, 75);
	for (size_t slot = 0; slot < CommanderViews.size(); ++slot) {
		if (slot == ActiveLobby->Local_Slot()) continue;
		auto & view = CommanderViews[slot];
		auto camera = view.Camera;
		AndroidLanProbe::DragBox drag{};
		if (ActiveLobby->Peer_Camera(slot, camera, &drag) && view.Camera[2] != 0) {
			for (size_t i = 0; i < camera.size(); ++i) {
				int64_t const delta = int64_t(camera[i]) - view.Camera[i];
				int64_t const step = (std::abs(delta) * elapsed + 74) / 75;
				camera[i] = uint32_t(int64_t(view.Camera[i]) + (delta < 0 ? -step : step));
			}
		}
		changed |= camera != view.Camera || drag != view.Drag;
		view = {camera, drag};
	}
	LastCameraDisplay = now;
	if (changed) Map.Flag_To_Redraw();
}

bool Android_LAN_Active() { return ActiveLobby != nullptr; }

bool Android_LAN_Co_Commanders()
{
	return ActiveLobby && ActiveLobby->Is_Co_Commanders();
}

bool Android_Shared_Skirmish(){return ActiveLobby && ActiveLobby->Rules().Shared_AI();}

bool Android_LAN_First_Campaign_Mission()
{
	return ActiveLobby && ActiveLobby->Campaign_First_Mission();
}

bool Android_LAN_Campaign_Pending() { return CampaignPending; }

bool Android_LAN_Take_Campaign_Continuation()
{
	bool const pending = CampaignPending;
	CampaignPending = false;
	return pending;
}

// Campaign stages own the route graph. Scenario NextScenario fields are used
// only for stages that bypass the map selection screen.
struct CampaignRoute {
	std::string Map;
	short Stage;
};

static std::vector<CampaignRoute> Campaign_Routes(AndroidLanProbe::CampaignMission const & current)
{
	std::vector<CampaignRoute> routes;
	MapChoice choices;
	if (!choices.Initialize(current.Nod ? "Nod" : "GDI")) return routes;
	auto const * forced = Scen->IsNoMapSel ? AndroidLanProbe::Campaign_Mission_For_File(
		Scen->GlobalFlags[1].Value ? Scen->AltNextScenarioName : Scen->NextScenarioName) : nullptr;
	for (unsigned short i = 0; auto * stage = choices.Find_Stage_By_ID(i); ++i) {
		if (CampaignStage >= 0 && i != CampaignStage) continue;
		// Firestorm's opening stage uses its map stem as the stage label
		// and omits Scenario because the campaign entry supplies it.
		auto const * filename = stage->Get_Scenario_Name();
		if (!filename && current.Firestorm) filename = stage->Get_Stage_Label();
		if (!filename || AndroidLanProbe::Campaign_Mission_For_File(filename) != &current) continue;
		for (int j = 0; j < stage->Get_Selection_Count(); ++j) {
			auto * selection = stage->Get_Selection(j);
			auto * next = selection ? choices.Find_Stage_By_Name(selection->Get_Stage_Label()) : nullptr;
			if (!next || !next->Get_Scenario_Name()) continue;
			auto const * mission = AndroidLanProbe::Campaign_Mission_For_File(next->Get_Scenario_Name());
			if (mission && mission != &current && mission->Nod == current.Nod
				&& mission->Firestorm == current.Firestorm
				&& (!Scen->IsNoMapSel || mission == forced)) {
				routes.push_back({mission->Id, choices.Get_Stage_ID(next)});
			}
		}
		break;
	}
	return routes;
}

void Android_LAN_Advance_Campaign()
{
	if (!Android_LAN_Co_Commanders() || Android_Shared_Skirmish() || MatchSeatCount<2 || Session.Players.Count() != MatchSeatCount
		|| Scen->IsEndOfGame || Scen->IsOneTimeOnly) return;
	auto & lobby = *ActiveLobby;
	auto const * current = AndroidLanProbe::Campaign_Mission(lobby.Map);
	auto const progression = Campaign_Routes(*current);
	if (progression.empty()) return;
	std::vector<std::string> routes;
	for (auto const & route : progression) routes.push_back(route.Map);
	std::string mission;
	if (lobby.Is_Host()) {
		mission = routes.size() == 1 ? routes.front() : Android_Co_Commander_Choose_Next(routes, [&] {
			return !lobby.Connected;
		});
		if (mission.empty()) return;
	}
	if (!lobby.Begin_Campaign_Continuation(mission, std::random_device{}(), routes)) return;
	std::array<unsigned char, 20> digest{};

	Session.NetOpen = true;
	auto const relay = MatchRelay;
	Ipx.Shutdown();
	bool const opened = Android_LAN_Open_Transport(lobby, relay);
	bool transportReady = false;
	uint64_t const deadline = Milliseconds() + 120000;
	bool const completed = opened && Android_Co_Commander_Wait([&] {
		auto const now = Milliseconds();
		if (!lobby.Connected || Session.Players.Count() != MatchSeatCount
			|| int(lobby.Roster().size()) != MatchSeatCount || now >= deadline) return true;
		if (std::find(routes.begin(), routes.end(), lobby.Map) == routes.end()) return false;
		if (digest == std::array<unsigned char, 20>{}) {
			digest = Android_LAN_Content(lobby.Map);
			if (digest == std::array<unsigned char, 20>{}) return true;
		}
		if (!lobby.Launch_Ready()) {
			lobby.Set_Content(digest);
			transportReady = Android_LAN_Check_Transport(lobby, now);
			lobby.Set_Available(transportReady);
			lobby.Set_Ready(transportReady && lobby.Compatible());
			if (lobby.Is_Host() && lobby.Both_Ready()) lobby.Request_Start();
		}
		return lobby.Launch_Ready();
	});
	Session.NetOpen = false;
	if (!completed || !lobby.Launch_Ready() || !transportReady) {
		NetworkError = MatchText("Could not continue together to the next campaign mission.", "Nächste Mission konnte nicht gestartet werden.", "No se pudo iniciar la siguiente misión.", "Impossible de lancer la mission suivante.");
		return;
	}
	auto const selected = std::find_if(progression.begin(), progression.end(), [&](CampaignRoute const & route) {
		return route.Map == lobby.Map;
	});
	CampaignStage = selected->Stage;
    Android_Commander_Reset();
    Android_Commander_Save();
	Environment.Store();
	Seed = lobby.Seed;
	Scen->Set_Scenario_Name(AndroidLanProbe::Campaign_Scenario(lobby.Map));
	Reservations = {};
	Production = {};
	ProductionSender = -1;
	LocalCamera = {};
	LocalDrag = {};
	CommanderViews = {};
	LastCameraDisplay = 0;
	CommanderReturn = {};
	CommanderState = ReturnState::Playing;
	ReturnInputBlocked.store(false);
	Session.FrameSendRate = DEFAULT_FRAME_SEND_RATE;
	Session.MaxAhead = Session.FrameSendRate * 3;
	Session.MaxMaxAhead = Session.MaxAhead;
	snprintf(Session.GameName, sizeof(Session.GameName), "Android LAN");
	MovieSkip::Begin_Match();
	CampaignPending = true;
}

void Android_LAN_Set_Foreground(bool foreground)
{
	if (foreground) {
		LocalAwaySince.store(0);
	} else {
		uint64_t expected = 0;
		LocalAwaySince.compare_exchange_strong(expected, Milliseconds());
	}
}

bool Android_LAN_Return_Input_Blocked()
{
	return ReturnInputBlocked.load();
}

AndroidCommanderReturn Android_LAN_Wait_For_Commander()
{
	if (!Android_LAN_Active() || CommanderState == ReturnState::Playing) return AndroidCommanderReturn::Playing;
	bool const timerWasRunning = Scen->ElapsedTimer.Is_Active();
	Scen->ElapsedTimer.Stop();
	Map.Abort_Drag_Select();
	if (Keyboard) Keyboard->Clear();
	unsigned lastSeconds = 61;
	while (GameActive && CommanderState == ReturnState::Waiting && Session.Players.Count() == MatchSeatCount) {
		unsigned const seconds = CommanderReturn.Seconds_Left(Milliseconds());
		if (!LocalAwaySince.load() && CompositeSurface && seconds != lastSeconds) {
			lastSeconds = seconds;
			Map.Flag_To_Redraw(GS_REDRAW_ALL);
			Map.Render();
			Rect const screen = CompositeSurface->Get_Rect();
			int const x = screen.Width / 2;
			Rect const panel(x - 150, 30, 300, 48);
			CompositeSurface->Fill_Rect(panel, 0);
			char countdown[64];
			char const * message = Android_LAN_Co_Commanders() ? (MatchSeatCount == 2 ? MatchText("Waiting for your co-commander (%us)", "Warte auf Partner (%us)", "Esperando al aliado (%us)", "Attente de l'allié (%us)") : MatchText("Waiting for co-commanders (%us)", "Warte auf Partner (%us)", "Esperando a los aliados (%us)", "Attente des alliés (%us)"))
				: MatchSeatCount == 2 ? MatchText("Waiting for enemy commander (%us)", "Warte auf Gegner (%us)", "Esperando al rival (%us)", "Attente de l'adversaire (%us)") : MatchText("Waiting for enemy commanders (%us)", "Warte auf Gegner (%us)", "Esperando a los rivales (%us)", "Attente des adversaires (%us)");
			snprintf(countdown, sizeof(countdown), message, seconds);
			auto const style = TextPrintType(TPF_CENTER | TPF_FULLSHADOW | TPF_8POINT);
			Fancy_Text_Print(MatchText("Match paused", "Spiel pausiert", "Partida en pausa", "Partie en pause"), *CompositeSurface, screen, Point2D(x, 38), Fetch_Scheme_By_Name("LightGrey"), 0, style);
			Fancy_Text_Print(countdown, *CompositeSurface, screen, Point2D(x, 55), Fetch_Scheme_By_Name("LightGrey"), 0, style);
			Update_Visible_Surface(CompositeSurface, nullptr);
		}
		Sleep(20);
		Call_Back();
	}
	ReturnInputBlocked.store(false);
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
	if (!GameActive) return AndroidCommanderReturn::Ended;
	if (CommanderState == ReturnState::Expired || Session.Players.Count() != MatchSeatCount) {
		bool const expired = CommanderState == ReturnState::Expired;
		if (Android_LAN_Co_Commanders()) {
			NetworkError = expired ? MatchText("Your co-commander did not return within 60 seconds.", "Dein Partner blieb länger als 60 Sekunden offline.", "Tu aliado no volvió en 60 segundos.", "Ton allié n'est pas revenu dans les 60 secondes.") : MatchText("Your co-commander disconnected.", "Dein Partner hat die Verbindung verloren.", "Tu aliado se ha desconectado.", "Ton allié s'est déconnecté.");
		} else {
			NetworkError = expired ? MatchText("A commander did not return within 60 seconds.", "Ein Kommandant blieb länger als 60 Sekunden offline.", "Un comandante no volvió en 60 segundos.", "Un commandant n'est pas revenu dans les 60 secondes.") : MatchText("A commander disconnected.", "Ein Kommandant hat die Verbindung verloren.", "Un comandante se ha desconectado.", "Un commandant s'est déconnecté.");
		}
		Sign_Off_Match();
		return AndroidCommanderReturn::Ended;
	}
	if (timerWasRunning) Scen->ElapsedTimer.Start();
	return AndroidCommanderReturn::Resumed;
}

static int Commander_Seat_Colour(int id, int fallback)
{
	if (id < 0 || id >= Houses.Count() || Houses[id] == nullptr || Houses[id] == PlayerPtr) return fallback;
	auto const & colour = Houses[id]->RemapColorRGB;
	return DSurface::Build_Hicolor_Pixel(colour.Get_Red(), colour.Get_Green(), colour.Get_Blue());
}

int Android_LAN_Commander_Colour(int fallback)
{
	return Android_LAN_Co_Commanders() ? Commander_Seat_Colour(Session.Local_Network_Player_ID(), fallback) : fallback;
}

int Android_LAN_Selection_Colour(ObjectClass const & object)
{
	if (!Android_LAN_Co_Commanders() || object.Owner_HouseClass() != PlayerPtr) return -1;
	int owner = Reservations.Owner(TargetClass(&object).Value());
	if (owner < 0 && object.IsSelected) owner = Session.Local_Network_Player_ID();
	return Commander_Seat_Colour(owner, -1);
}

static int Commander_Slot_Colour(size_t slot)
{
	for (int i = 0; i < Session.Players.Count(); ++i) {
		auto const * player = Session.Players[i];
		if (player->Name[0] == '1' + int(slot) && player->Name[1] == ':')
			return Commander_Seat_Colour(player->Player.ID, -1);
	}
	return -1;
}

#include "commander_tools.inc"

void Android_LAN_Update_Commander_Drag(AndroidLanProbe::DragBox const & local)
{
	if (Android_LAN_Co_Commanders()) LocalDrag = local;
}

void Android_LAN_Update_Commander_Camera(AndroidLanProbe::Camera const & local)
{
	if (Android_LAN_Co_Commanders()) LocalCamera = local;
}

bool Android_LAN_Peer_Drag(size_t slot, AndroidLanProbe::DragBox & remote, int & colour)
{
	if (!Android_LAN_Co_Commanders() || slot >= CommanderViews.size()
		|| CommanderViews[slot].Drag == AndroidLanProbe::DragBox{}) return false;
	remote = CommanderViews[slot].Drag;
	colour = Commander_Slot_Colour(slot);
	return colour >= 0;
}

bool Android_LAN_Peer_Camera(size_t slot, AndroidLanProbe::Camera & remote, int & colour)
{
	if (!Android_LAN_Co_Commanders() || slot >= CommanderViews.size() || CommanderViews[slot].Camera[2] == 0) return false;
	remote = CommanderViews[slot].Camera;
	colour = Commander_Slot_Colour(slot);
	return colour >= 0;
}

bool Android_LAN_Selection_Allows(int sender, ObjectClass const & object)
{
	return !Android_LAN_Co_Commanders() || (!Android_Commander_Away(sender) && Reservations.Can_Claim(sender, TargetClass(&object).Value()));
}

bool Android_LAN_Request_Selection(ObjectClass const & object, bool selected)
{
	if (!Android_LAN_Co_Commanders() || !object.Is_Techno() || object.Owner_HouseClass() != PlayerPtr) return true;
	int const sender = Session.Local_Network_Player_ID();
	if (selected && !Android_LAN_Selection_Allows(sender, object)) return false;
	OutList.push_back(EventClass(sender, selected ? EventClass::COMMANDER_SELECT : EventClass::COMMANDER_DESELECT,
		TargetClass(&object)));
	return true;
}

void Android_LAN_Apply_Selection(int sender, xTargetClass const & target, bool selected)
{
	if (!Android_LAN_Is_Commander_Seat(sender) || target != RTTI_ABSTRACT) return;
	if (!selected) {
		if (Reservations.Owns(sender, target.Value())) {
			Reservations.Release(sender, target.Value());
			Map.Flag_To_Redraw();
		}
		return;
	}
	auto * object = target.As_Techno();
	if (object == nullptr || !object->IsActive || object->IsInLimbo || object->Strength <= 0
		|| object->House != PlayerPtr) return;
	if (Android_Commander_Away(sender) || Reservations.Owns(sender, target.Value())
        || !Reservations.Claim(sender, target.Value())) return;
	Map.Flag_To_Redraw();
	if (!Reservations.Can_Claim(Session.Local_Network_Player_ID(), target.Value()) && object->IsSelected) {
		object->Unselect();
        Map.Flag_To_Redraw(GS_REDRAW_ALL);
    }
    // Script actions may destroy the unit. Run them last on the agreed frame.
    if (object->Tag) object->Tag->Spring(TEVENT_SELECTED, object);
}

void Android_LAN_Forget_Selection(ObjectClass const & object)
{
	if (Android_LAN_Co_Commanders()) Reservations.Remove_Unit(TargetClass(&object).Value());
}

AndroidProductionScope::AndroidProductionScope(int sender) : Previous(ProductionSender)
{
	if (sender != -1) ProductionSender = sender;
}

AndroidProductionScope::~AndroidProductionScope()
{
	ProductionSender = Previous;
}

static int Production_Seat()
{
	return ProductionSender == -1 ? Session.Local_Network_Player_ID() : ProductionSender;
}

static ProductionCategory Production_Category(int type)
{
	switch (type) {
		case RTTI_INFANTRY: case RTTI_INFANTRYTYPE: return ProductionCategory::Infantry;
		case RTTI_UNIT: case RTTI_UNITTYPE: return ProductionCategory::Vehicles;
		case RTTI_AIRCRAFT: case RTTI_AIRCRAFTTYPE: return ProductionCategory::Aircraft;
		case RTTI_BUILDING: case RTTI_BUILDINGTYPE: return ProductionCategory::Structures;
		default: return static_cast<ProductionCategory>(-1);
	}
}

static int Resolve_Production_Seat(HouseClass const * house, ProductionCategory category)
{
	int const seat = Production_Seat();
	if (!Android_LAN_Is_Commander_Seat(seat) || house != PlayerPtr) return -1;
	if (Production.Primary(seat, category) != ProductionLines::NoBuilding) return seat;
	bool unclaimed = false;
	int peer = -1;
	for (int i = 0; i < Buildings.Count(); ++i) {
		auto const * building = Buildings[i];
		if (!building || !building->IsActive || building->IsInLimbo || building->Strength <= 0
			|| building->House != house || Production_Category(building->Class->ToBuild) != category
			|| building->Mission == MISSION_DECONSTRUCTION || building->MissionQueue == MISSION_DECONSTRUCTION) continue;
		auto const id = TargetClass(building).Value();
		if (!building->IsOn) continue;
		if (!Production.Is_Claimed(id)) unclaimed = true;
		for (int i = 0; i < Session.Players.Count(); ++i) {
			int const sender = Session.Players[i]->Player.ID;
			if (sender != seat && (peer < 0 || sender < peer) && Production.Primary(sender, category) == id)
				peer = sender;
		}
	}
	return Production.Resolve_Seat(seat, category, unclaimed, peer);
}

int Android_LAN_Production_Owner(FactoryClass const * factory)
{
	return Production.Owner(factory);
}

bool Android_LAN_Use_Production_Line(HouseClass const * house, int type, FactoryClass * & queue)
{
	if (!Android_LAN_Co_Commanders() || house != PlayerPtr) return false;
	auto const category = Production_Category(type);
	int const seat = Resolve_Production_Seat(house, category);
	if (Production.Primary(seat, category) == ProductionLines::NoBuilding) return false;
	queue = Production.Queue(seat, category);
	return true;
}

bool Android_LAN_Set_Production_Queue(HouseClass const * house, int type, FactoryClass * queue)
{
	if (!Android_LAN_Co_Commanders() || house != PlayerPtr) return false;
	auto const category = Production_Category(type);
	int const seat = Resolve_Production_Seat(house, category);
	auto const building = Production.Primary(seat, category);
	if (building == ProductionLines::NoBuilding) return false;
	Production.Set_Queue(seat, category, building, queue);
	return true;
}

std::uint32_t Android_LAN_Production_Primary(HouseClass const * house, int type)
{
	auto const category = Production_Category(type);
	return Production.Primary(Resolve_Production_Seat(house, category), category);
}

bool Android_LAN_Production_Builder_Allowed(BuildingClass const & building, std::uint32_t primary)
{
	if (!Android_LAN_Co_Commanders() || building.House != PlayerPtr) return true;
	auto const id = TargetClass(&building).Value();
	return primary == ProductionLines::NoBuilding ? !Production.Is_Claimed(id) : primary == id;
}

bool Android_LAN_Choose_Production_Primary(int sender, BuildingClass & building)
{
	if (!Android_LAN_Is_Commander_Seat(sender)) return false;
	if (building.House != PlayerPtr || building.IsInLimbo || building.Strength <= 0) return true;
	int const type = building.Class->ToBuild;
	{
		// Finish the existing shared queue before moving one of its buildings.
		AndroidProductionScope shared(-2);
		if (building.House->Fetch_Factory(static_cast<RTTIType>(type))) return true;
	}
	auto const result = Production.Toggle_Primary(sender, Production_Category(type), TargetClass(&building).Value());
	if (result == ProductionLines::PrimaryResult::Selected || result == ProductionLines::PrimaryResult::Cleared) {
		Map.Column[0].Flag_To_Redraw();
		Map.Column[1].Flag_To_Redraw();
		Map.Flag_To_Redraw();
	}
	return true;
}

void Android_LAN_Forget_Production_Building(BuildingClass & building)
{
	if (!Android_LAN_Co_Commanders() || building.House != PlayerPtr) return;
	auto const category = Production_Category(building.Class->ToBuild);
	auto const id = TargetClass(&building).Value();
	for (int seat : {0, 1, 2, 3}) {
		if (Production.Primary(seat, category) != id) continue;
		if (auto * queue = Production.Queue(seat, category)) {
			AndroidProductionScope owner(seat);
			queue->Discard_Queue();
			building.House->Abandon_Production(building.Class->ToBuild, -1);
		}
		Production.Remove_Building(id);
		break;
	}
}

void Android_LAN_Forget_Production_Queue(FactoryClass const * factory)
{
	Production.Remove_Queue(factory);
}

bool Android_LAN_Production_Visible(HouseClass const * house, int type, FactoryClass * factory)
{
	if (house != PlayerPtr) return false;
	if (!Android_LAN_Co_Commanders()) return true;
	AndroidProductionScope local(Session.Local_Network_Player_ID());
	return house->Fetch_Factory(static_cast<RTTIType>(type)) == factory;
}

int Android_LAN_Queued_Production(HouseClass const & house, TechnoTypeClass const & type)
{
	AndroidProductionScope shared(-2);
	int total = 0;
	if (auto * queue = house.Fetch_Factory(type.RTTI)) total += queue->Total(&type);
	for (int seat : {0, 1, 2, 3}) {
		if (auto * queue = Production.Queue(seat, Production_Category(type.RTTI))) total += queue->Total(&type);
	}
	return total;
}

bool Android_LAN_Is_Local_Production_Primary(BuildingClass const & building)
{
	if (!Android_LAN_Co_Commanders() || building.House != PlayerPtr) return false;
	return Production.Primary(Session.Local_Network_Player_ID(), Production_Category(building.Class->ToBuild))
		== TargetClass(&building).Value();
}

bool Android_LAN_Is_Commander_Seat(int id)
{
	if (!Android_LAN_Co_Commanders()) return false;
	for (int i = 0; i < Session.Players.Count(); ++i)
		if (Session.Players[i]->Player.ID == id) return true;
	return false;
}

bool Android_LAN_Prepare_Commander_Seats()
{
	int const count = Session.Players.Count();
	if (count < 2 || count > int(AndroidLanProbe::MAX_COMMANDERS) || Houses.Count() != 0 || Scen->PlayerHouse < 0
		|| Scen->PlayerHouse >= HouseTypes.Count()) return false;
	// Allocate in colour order so every machine assigns the same network IDs.
	std::vector<NodeNameType *> players;
	for (int i = 0; i < count; ++i) players.push_back(Session.Players[i]);
	std::sort(players.begin(), players.end(), [](auto const * a, auto const * b) {
		return a->Player.Color < b->Player.Color;
	});
	for (auto * player : players) {
		auto * seat = new HouseClass(HouseTypes[Scen->PlayerHouse]);
		seat->IniName = player->Name;
		seat->IsHuman = true;
		seat->IsDefeated = true;
		seat->Scheme = Session.Color_Index_To_Scheme(player->Player.Color);
		seat->Initialize_Radar_Color();
		player->Player.ID = seat->HeapID;
	}
	return true;
}

bool Android_LAN_Bind_Commanders(HouseClass & house)
{
	if (Session.Players.Count() < 2) return false;
	std::vector<int> seats;
	for (int i = 0; i < Session.Players.Count(); ++i) seats.push_back(Session.Players[i]->Player.ID);
	return Session.Configure_Co_Commanders(seats, seats.front(), house.HeapID);
}
bool Android_LAN_Uses_Relay() { return ActiveLobby && TransportOpen && TransportUsesRelay; }

void Android_LAN_Record_Start()
{
	if (!ActiveLobby || !MatchRelay || MatchStarted) return;
	bool const spectator = ActiveLobby->Local.Team == AndroidLanProbe::SPECTATOR;
	MatchStarted = MatchRelay->Match_Event("started", ActiveLobby->Map.c_str(), spectator ? "yes" : "no");
}

void Android_LAN_Record_Result(char const * outcome, char const * reason)
{
	if (!MatchStarted || MatchRecorded || !MatchRelay || !ActiveLobby ||
		ActiveLobby->Local.Team == AndroidLanProbe::SPECTATOR) return;
	if (LocalSurrender && std::string_view(outcome) == "loss") reason = "surrender";
	MatchRecorded = MatchRelay->Match_Event("result", outcome, reason);
}

void Android_LAN_Mark_Surrender()
{
	LocalSurrender = true;
}

void Android_LAN_Reset()
{
	CampaignPending = false;
	Reservations = {};
	Production = {};
	ProductionSender = -1;
	LocalCamera = {};
	LocalDrag = {};
	CommanderViews = {};
	LastCameraDisplay = 0;
	CommanderReturn = {};
	CommanderState = ReturnState::Playing;
	ReturnInputBlocked.store(false);
	Session.Reset_Co_Commanders();
	Android_Reset_Match_Chat();
	ActiveLobby.reset();
	MatchRelay.reset();
	MatchStarted = MatchRecorded = LocalSurrender = false;
	if (TransportOpen) Ipx.Shutdown();
	TransportOpen = TransportUsesRelay = false;
	TransportPeers.clear(); TransportSeen.clear();
}

std::string Android_LAN_Take_Error()
{
	std::string error = std::move(NetworkError); NetworkError.clear(); return error;
}

void Shutdown_Network()
{
	Session.GameName[0] = 0;
	Android_LAN_Reset();
	Ipx.Shutdown();
}

void Destroy_Connection(int id, int error)
{
	if (id < 0 || id >= Houses.Count() || !Houses[id] || !Houses[id]->IsHuman) return;
	int departing=SlotFor(id);
    bool planned=error==0 && Android_LAN_Is_Commander_Seat(id) && departing>0 && ActiveLobby->Leave_Commander(departing);
    Reservations.Remove_Seat(id);
    if (Android_LAN_Is_Commander_Seat(id)) {
		for (int index = 0; index < Buildings.Count(); ++index) {
			auto * building = Buildings[index];
			if (!building || building->House != PlayerPtr) continue;
			auto const primary = Production.Primary(id, Production_Category(building->Class->ToBuild));
			if (primary == TargetClass(building).Value()) Android_LAN_Forget_Production_Building(*building);
		}
	}
	SaveManager.Disable_Multiplayer_Saving();
	DebugString("Android LAN peer left: house=%d error=%d\n", id, error);
	for (int i = Session.Players.Count() - 1; i >= 0; --i) {
		if (Session.Players[i]->Player.ID == id) {
			delete Session.Players[i]; Session.Players.Delete_Index(i);
		}
	}
	Ipx.Delete_Connection(id);
	Session.NumPlayers = Session.Players.Count();
    if(planned){
        Session.Remove_Network_Timing_Player(id,Frame>=0?unsigned(Frame):0u);
        MatchSeatCount=Session.NumPlayers;
        CommanderReturn={};
        CommanderState=ReturnState::Playing;
        ReturnInputBlocked.store(false);
        CommanderViews[departing]={};
        teamData[departing].away=true;
        Houses[id]->IsHuman=false;
        Houses[id]->IsObserver=true;
        char msg[]="Commander left. Their duties are available.";
        Session.Messages.Add_Message(nullptr,0,msg,PlayerPtr->Scheme,TextPrintType(TPF_6PT_GRAD|TPF_FULLSHADOW),90);
        return;
    }
    if (PlayerPtr) OutList.push_back(EventClass(PlayerPtr->HeapID, EventClass::REMOVEPLAYER, id));
	if (ActiveLobby) NetworkError = MatchText("A player disconnected.", "Ein Spieler hat die Verbindung verloren.", "Un jugador se ha desconectado.", "Un joueur s'est déconnecté.");
}

void Sign_Off_Match()
{
	if (TransportOpen) {
		GlobalPacketType packet{}; packet.Command = NET_SIGN_OFF;
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1);
		uint64_t until = Milliseconds() + 500;
		while (Ipx.Global_Num_Send() && Milliseconds() < until) { Ipx.Service(); Sleep(10); }
	}
	GameActive = false;
}

DesyncDialogClass DesyncDialog;
DesyncDialogClass::OutcomeType DesyncDialogClass::Run()
{
	Android_LAN_Record_Result("unresolved", "desync");
	NetworkError = MatchText("LAN test stopped: the games went out of sync.", "Spiel wegen Synchronisationsfehler beendet.", "Partida terminada por desincronización.", "Partie interrompue pour désynchronisation.");
	DebugString("Android LAN: desync detected; ending match.\n");
	return OutcomeType::Quit;
}
void DesyncDialogClass::Service() {}
void DesyncDialogClass::Notify_Chat(char const *, char const *) {}
void DesyncDialogClass::Notify_Heartbeat(int) {}
void DesyncDialogClass::Notify_Continue() {}
void DesyncDialogClass::Notify_Player_Left(int, char const *) {}
void DesyncDialogClass::Notify_Master_Changed() {}
#endif
