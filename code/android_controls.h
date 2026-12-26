#pragma once
#include "battlefield_preview.h"

#ifdef __ANDROID__
#include <atomic>
#include <array>

enum AndroidControlScheme {
        ANDROID_CONTROL_ORIGINAL = 0,
        ANDROID_CONTROL_MODERN = 1
};

struct AndroidShortcutPosition {
	std::atomic<int> X{-1}, Y{-1};
};

namespace android_controller {
enum Action { None, Recall1, Recall2, Recall3, Recall4, Assign1, Assign2, Assign3, Assign4,
	CenterBase, Stop, Guard, Deselect, Options, AllUnits, ScatterUnits, ActionCount };
enum Button { Up, Right, Down, Left, A, B, X, Y, RightBumper, Start, ButtonCount };
constexpr int BindingCount = 2 * ButtonCount;
inline constexpr std::array<int, BindingCount> Defaults{
	Recall1, Recall2, Recall3, Recall4, Stop, Deselect, Guard, None, CenterBase, Options,
	Assign1, Assign2, Assign3, Assign4, None, None, None, None, None, None
};
void Tick(double scrollSteps, bool allowPan);
}

struct AndroidControlSettings {
        std::atomic<int> ControlScheme{ANDROID_CONTROL_MODERN};
	std::atomic<bool> DoubleTapRightClick{true};
	std::atomic<bool> SelectionBox{true};
	std::atomic<bool> SwapDragGestures{true};
	std::atomic<bool> EdgeScrolling{true};
	std::atomic<int> ShortcutPlacement{1};
	AndroidShortcutPosition GroupsPosition, OrdersPosition;
	std::atomic<bool> ConfirmPlacement{true};
	std::atomic<int> PanSpeed{8};
	std::atomic<int> ControllerSpeed{8};
	std::atomic<int> ControllerDeadZone{20};
	std::array<std::atomic<int>, android_controller::BindingCount> ControllerBindings{};
	std::atomic<int> DoubleTapMilliseconds{300};
};

extern AndroidControlSettings AndroidControls;
extern std::atomic<bool> AndroidMenuActive;
extern std::atomic<bool> AndroidEditShortcuts;
bool Android_Placement_Target_Ready();
int Android_Production_Hold(int &left, int &top);
void Android_Load_Control_Settings(char const* fileName="ANDROID-CONTROLS.cfg");
bool Android_Save_Control_Settings(char const* fileName="ANDROID-CONTROLS.cfg");
void Android_Reset_Control_Settings();
#endif
