#include "always.h"

#ifdef __ANDROID__
#include "android_controls.h"
#include "gamedirs.h"
#include <algorithm>
#include <cstdio>

AndroidControlSettings AndroidControls;
std::atomic<bool> AndroidMenuActive{false};
std::atomic<bool> AndroidEditShortcuts{false};

void Android_Reset_Control_Settings()
{
        AndroidControls.ControlScheme = ANDROID_CONTROL_MODERN;
	AndroidControls.DoubleTapRightClick = true;
	AndroidControls.SelectionBox = true;
	AndroidControls.SwapDragGestures = true;
	AndroidControls.EdgeScrolling = true;
	AndroidControls.ShortcutPlacement = 1;
	AndroidControls.GroupsPosition.X = AndroidControls.GroupsPosition.Y = -1;
	AndroidControls.OrdersPosition.X = AndroidControls.OrdersPosition.Y = -1;
	AndroidControls.ConfirmPlacement = true;
	AndroidEditShortcuts = false;
	AndroidControls.PanSpeed = 8;
	AndroidControls.ControllerSpeed = 8;
	AndroidControls.ControllerDeadZone = 20;
	for (int i = 0; i < android_controller::BindingCount; ++i)
		AndroidControls.ControllerBindings[i] = android_controller::Defaults[i];
	AndroidControls.DoubleTapMilliseconds = 300;
}

void Android_Load_Control_Settings(char const* fileName)
{
        Android_Reset_Control_Settings();
        field2::persist(User_File_Write_Name(fileName)+std::string(".wheel"),false);
        FILE * file = std::fopen(User_File_Write_Name(fileName).c_str(), "r");
        if (!file) return;

        int version = 0;
        if (std::fscanf(file, "%d", &version) != 1) {
                std::fclose(file);
                return;
        }

        int scheme = ANDROID_CONTROL_MODERN;
        int right, box, edge, speed, delay;
        int count = 0;
        int swap = 1;
        int placement = 1;
        int gx, gy, ox, oy, confirm;

        if (version == 1) {
                count = std::fscanf(file, "%d %d %d %d %d", &right, &box, &edge, &speed, &delay);
        } else if (version >= 3 && version <= 6) {
                count = std::fscanf(file, "%d %d %d %d %d %d %d %d", &scheme, &right, &box, &edge, &speed, &delay, &swap, &placement);
        } else if (version == 2) {
                count = std::fscanf(file, "%d %d %d %d %d %d", &scheme, &right, &box, &edge, &speed, &delay);
                if (count == 6) std::fscanf(file, "%d", &swap);
        }

        if ((version >= 4 && version <= 6) && count == 8) {
                if (std::fscanf(file, "%d %d %d %d %d", &gx, &gy, &ox, &oy, &confirm) == 5) {
                        AndroidControls.GroupsPosition.X = std::clamp(gx, -1, 1000);
                        AndroidControls.GroupsPosition.Y = std::clamp(gy, -1, 1000);
                        AndroidControls.OrdersPosition.X = std::clamp(ox, -1, 1000);
                        AndroidControls.OrdersPosition.Y = std::clamp(oy, -1, 1000);
                        // Prior versions saved instant placement by default. Enable previews once on upgrade.
                        AndroidControls.ConfirmPlacement = version < 6 || confirm != 0;
                }
        }
        if ((version == 5 || version == 6) && count == 8) {
                int speed, deadZone;
                if (std::fscanf(file, "%d %d", &speed, &deadZone) == 2) {
                        AndroidControls.ControllerSpeed = std::clamp(speed, 1, 16);
                        AndroidControls.ControllerDeadZone = std::clamp(deadZone, 5, 50);
                        for (auto & binding : AndroidControls.ControllerBindings) {
                                int value;
                                if (std::fscanf(file, "%d", &value) != 1) break;
                                if (value >= 0 && value < android_controller::ActionCount) binding = value;
                        }
                }
        }
        std::fclose(file);

        if ((version == 1 && count != 5) || (version == 2 && count != 6)) return;
        if ((version >= 3 && count != 8) || version < 1 || version > 6) return;
        AndroidControls.ShortcutPlacement = std::clamp(placement, 0, 3);

        AndroidControls.ControlScheme = ANDROID_CONTROL_MODERN;
        AndroidControls.DoubleTapRightClick = true;
        AndroidControls.SelectionBox = true;
        AndroidControls.SwapDragGestures = swap != 0;
        AndroidControls.EdgeScrolling = edge != 0;
        AndroidControls.PanSpeed = std::clamp(speed, 1, 16);
        AndroidControls.DoubleTapMilliseconds = std::clamp(delay, 150, 500);
}

bool Android_Save_Control_Settings(char const* fileName)
{
        std::string const path = User_File_Write_Name(fileName);
        std::string const temporary = path + ".tmp";
        FILE * file = std::fopen(temporary.c_str(), "w");
        if (!file) return false;
        bool written = std::fprintf(file, "6 %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
                AndroidControls.ControlScheme.load(),
                int(AndroidControls.DoubleTapRightClick.load()),
                int(AndroidControls.SelectionBox.load()),
                int(AndroidControls.EdgeScrolling.load()),
                AndroidControls.PanSpeed.load(),
                AndroidControls.DoubleTapMilliseconds.load(),
                int(AndroidControls.SwapDragGestures.load()), AndroidControls.ShortcutPlacement.load(),
                AndroidControls.GroupsPosition.X.load(), AndroidControls.GroupsPosition.Y.load(),
                AndroidControls.OrdersPosition.X.load(), AndroidControls.OrdersPosition.Y.load(),
                int(AndroidControls.ConfirmPlacement.load())) > 0;
        written = std::fprintf(file, "%d %d", AndroidControls.ControllerSpeed.load(),
                AndroidControls.ControllerDeadZone.load()) > 0 && written;
        for (auto const & binding : AndroidControls.ControllerBindings)
                written = std::fprintf(file, " %d", binding.load()) > 0 && written;
        written = std::fputc('\n', file) != EOF && written;
        bool const closed = std::fclose(file) == 0;
        if (!written || !closed) return false;
        return std::rename(temporary.c_str(), path.c_str()) == 0 && field2::persist(path+".wheel",true);
}
#endif
