#include "android_compat.h"
#ifdef __ANDROID__
#include <android/log.h>
#include <android_native_app_glue.h>
#include <android/window.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <algorithm>
#include <cmath>
#include <thread>
#include <chrono>
#include <mutex>
#include <string_view>
#include "android_video.h"
#include "android_cursor.h"
#include "route_toolbar.h"
#include "house.h"
#include "waypoint.h"
#include "android_controls.h"
#include "android_lan_game.h"
#include "android_relay_socket.h"
#include "android_shortcuts.h"
#include "android_hardware_input.h"
#include "scenario.h"
#include "session.h"
#include "queue.h"
#include "keyboard.h"
#include "_xmouse.h"
#include "wwmouse.h"
#include "classfactory.h"
#include "_map.h"
#include "_rect.h"
#include "_tactica.h"
#include "tactical.h"
#include "display.h"
#include "goptions.h"
#include "movies.h"
#include "init.h"
#include "conquer.h"
#include "audio/audioengine.h"

#define LOG_TAG "OpenTS"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

extern void Main_Game(int argc, char * argv[]);
extern void Android_Init_Language(AAssetManager * assets);
#include "android_options.h"
#include "special.hh"
#include "globals.h"

extern bool Android_Options_Tab_Hit(int x, int y);

static bool Android_Chat_Hit(int x, int y)
{
    int left;
    return y >= 0 && y < 16 && Android_Match_Chat_Button(left) && x >= left && x < left + 64;
}
extern WWKeyboardClass* Keyboard;
extern bool GameInFocus;
static android_app * AndroidApp = nullptr;
static std::atomic<bool> AndroidBackRequested{false};

extern "C" JNIEXPORT void JNICALL Java_com_opents_game_GameActivity_requestGameOptions(JNIEnv*, jobject)
{
    AndroidBackRequested.store(true);
    if (AndroidApp && AndroidApp->looper) ALooper_wake(AndroidApp->looper);
}

static bool Android_Open_Activity(char const * activityName)
{
    if (!AndroidApp || !AndroidApp->activity) return false;
    ANativeActivity * activity = AndroidApp->activity;
    JNIEnv * env = nullptr;
    bool const attached = activity->vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK;
    if (attached && activity->vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return false;
    jclass intentClass = env->FindClass("android/content/Intent");
    jobject intent = env->NewObject(intentClass, env->GetMethodID(intentClass, "<init>", "()V"));
    jstring packageName = env->NewStringUTF("com.opents.game");
    jstring className = env->NewStringUTF(activityName);
    jobject namedIntent = env->CallObjectMethod(intent, env->GetMethodID(intentClass, "setClassName",
        "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;"), packageName, className);
    jclass activityClass = env->GetObjectClass(activity->clazz);
    env->CallVoidMethod(activity->clazz, env->GetMethodID(activityClass, "startActivity", "(Landroid/content/Intent;)V"), intent);
    bool const success = !env->ExceptionCheck();
    if (!success) { env->ExceptionDescribe(); env->ExceptionClear(); }
    env->DeleteLocalRef(namedIntent); env->DeleteLocalRef(intent); env->DeleteLocalRef(intentClass);
    env->DeleteLocalRef(activityClass); env->DeleteLocalRef(packageName); env->DeleteLocalRef(className);
    if (attached) activity->vm->DetachCurrentThread();
    return success;
}

bool Android_Open_Url(char const * url)
{
    if (!url || std::string_view(url).substr(0, 8) != "https://" || !AndroidApp || !AndroidApp->activity) return false;
    ANativeActivity * activity = AndroidApp->activity;
    JNIEnv * env = nullptr;
    bool const attached = activity->vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK;
    if (attached && activity->vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return false;
    bool success = false;
    if (env->PushLocalFrame(16) == JNI_OK) {
        success = [&]() {
            jclass uriClass = env->FindClass("android/net/Uri");
            if (!uriClass || env->ExceptionCheck()) return false;
            jmethodID parse = env->GetStaticMethodID(uriClass, "parse", "(Ljava/lang/String;)Landroid/net/Uri;");
            if (!parse || env->ExceptionCheck()) return false;
            jstring address = env->NewStringUTF(url);
            if (!address || env->ExceptionCheck()) return false;
            jobject uri = env->CallStaticObjectMethod(uriClass, parse, address);
            if (!uri || env->ExceptionCheck()) return false;
            jclass intentClass = env->FindClass("android/content/Intent");
            if (!intentClass || env->ExceptionCheck()) return false;
            jmethodID constructor = env->GetMethodID(intentClass, "<init>", "(Ljava/lang/String;Landroid/net/Uri;)V");
            if (!constructor || env->ExceptionCheck()) return false;
            jstring action = env->NewStringUTF("android.intent.action.VIEW");
            if (!action || env->ExceptionCheck()) return false;
            jobject intent = env->NewObject(intentClass, constructor, action, uri);
            if (!intent || env->ExceptionCheck()) return false;
            jclass activityClass = env->GetObjectClass(activity->clazz);
            if (!activityClass || env->ExceptionCheck()) return false;
            jmethodID start = env->GetMethodID(activityClass, "startActivity", "(Landroid/content/Intent;)V");
            if (!start || env->ExceptionCheck()) return false;
            env->CallVoidMethod(activity->clazz, start, intent);
            return !env->ExceptionCheck();
        }();
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->PopLocalFrame(nullptr);
    } else if (env->ExceptionCheck()) env->ExceptionClear();
    if (attached) activity->vm->DetachCurrentThread();
    return success;
}

bool Android_Has_Relay()
{
    if (!AndroidApp || !AndroidApp->activity) return false;
    auto * activity = AndroidApp->activity;
    JNIEnv * env = nullptr;
    bool const attached = activity->vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK;
    if (attached && activity->vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return false;
    auto type = env->GetObjectClass(activity->clazz);
    auto method = type ? env->GetMethodID(type, "hasGameRelay", "()Z") : nullptr;
    bool const enabled = method && env->CallBooleanMethod(activity->clazz, method);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (type) env->DeleteLocalRef(type);
    if (attached) activity->vm->DetachCurrentThread();
    return enabled;
}

std::shared_ptr<RelayConnection> Android_Open_Relay(std::string const & origin, std::string const & room,
    std::string const & token, std::string const & joinKey, bool host)
{
    if (!AndroidApp || !AndroidApp->activity) return {};
    return Android_Create_Relay(AndroidApp->activity->vm, AndroidApp->activity->clazz, origin, room, token, joinKey, host);
}

std::string Android_Room_Request(std::string const & method, std::string const & id, std::string const & token,
    std::string const & name, std::string const & map, int protocol, int players, int capacity)
{
    std::string result = "!Could not access the room directory.";
    if (!AndroidApp || !AndroidApp->activity) return result;
    auto * activity = AndroidApp->activity;
    JNIEnv * env = nullptr;
    bool const attached = activity->vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6) != JNI_OK;
    if (attached && activity->vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return result;
    if (env->PushLocalFrame(8) == JNI_OK) {
        auto type = env->GetObjectClass(activity->clazz);
        auto call = type ? env->GetMethodID(type, "roomDirectoryRequest",
            "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;III)Ljava/lang/String;") : nullptr;
        if (call) {
            auto response = static_cast<jstring>(env->CallObjectMethod(activity->clazz, call,
                env->NewStringUTF(method.c_str()), env->NewStringUTF(id.c_str()), env->NewStringUTF(token.c_str()),
                env->NewStringUTF(name.c_str()), env->NewStringUTF(map.c_str()), protocol, players, capacity));
            if (response && !env->ExceptionCheck()) {
                if (char const * chars = env->GetStringUTFChars(response, nullptr)) {
                    result = chars;
                    env->ReleaseStringUTFChars(response, chars);
                }
            }
        }
        env->PopLocalFrame(nullptr);
    }
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (attached) activity->vm->DetachCurrentThread();
    return result;
}

void Command_Feedback(){
    if(!field2::haptic||!AndroidApp||!AndroidApp->activity)return;
    auto a=AndroidApp->activity;JNIEnv* e=nullptr;
    bool attach=a->vm->GetEnv((void**)&e,JNI_VERSION_1_6)!=JNI_OK;
    if(attach&&a->vm->AttachCurrentThread(&e,nullptr)!=JNI_OK)return;
    auto c=e->GetObjectClass(a->clazz);auto m=e->GetMethodID(c,"commandFeedback","()V");
    if(m)e->CallVoidMethod(a->clazz,m);
    if(e->ExceptionCheck())e->ExceptionClear();
    e->DeleteLocalRef(c);if(attach)a->vm->DetachCurrentThread();
}
bool Android_Open_Updates() { return Android_Open_Activity("com.opents.game.UpdatesActivity"); }
bool Android_Open_Game_Importer() { return Android_Open_Activity("com.opents.game.GameFilesActivity"); }
bool Android_Open_Connection_Help() { return Android_Open_Activity("com.opents.game.ConnectionHelpActivity"); }
bool Android_Open_Host_Address() { return Android_Open_Activity("com.opents.game.HostAddressActivity"); }

static void Android_End_Selection(bool complete, int x, int y);
static bool AndroidResumed = false;
static bool AndroidFocused = false;
static bool AndroidTouchActive = false;
static int AndroidMouseButtons = 0;

static bool AndroidPendingTap = false;
static int AndroidPendingTapX = 0;
static int AndroidPendingTapY = 0;
static int64_t AndroidPendingTapDeadline = 0;

static int64_t Android_Now()
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

static void Android_Flush_Tap()
{
    if (!AndroidPendingTap) return;
    AndroidPendingTap = false;
    int x = AndroidPendingTapX, y = AndroidPendingTapY;
    // Snap only a completed touch tap. Leave drags, mouse aiming and sidebar taps alone.
    if (ScenarioActive && TacticalMap && PlayerPtr && !AndroidMenuActive.load() && !Movie_Is_Playing()
        && !Map.PendingObjectPtr && !Map.IsRepairMode && !Map.IsSellMode && !Map.IsPowerMode
        && Map.IsTargettingMode==SUPER_NONE && x>=TacticalRect.X && x<TacticalRect.X+TacticalRect.Width
        && y>=TacticalRect.Y && y<TacticalRect.Y+TacticalRect.Height) {
        Point2D tap(x,y);
        auto cell=TacticalMap->Pixel_To_Cell(tap);
        if(!route_ui::hidden && Map.In_Radar(cell) && !PlayerPtr->Waypoint_At(cell)
           && (Map.IsWaypointMode || !Map.Cell_Object(cell,tap))){
            int best=24*24;
            for(PathType p=PATH_FIRST;p<PATH_COUNT;p=PathType(int(p)+1)){
                auto path=PlayerPtr->Paths[p];if(!path)continue;
                for(int i=0;i<path->Waypoint_Count();++i){
                    Point2D pt;
                    if(!TacticalMap->Coord_To_Pixel(path->Get_Waypoint(i)->Location,pt))continue;
                    pt+=TacticalRect.TopLeft;
                    int dx=pt.X-tap.X,dy=pt.Y-tap.Y,d=dx*dx+dy*dy;
                    if(d<best&&pt.X>=TacticalRect.X&&pt.X<TacticalRect.X+TacticalRect.Width
                       &&pt.Y>=TacticalRect.Y&&pt.Y<TacticalRect.Y+TacticalRect.Height){
                        best=d;x=pt.X;y=pt.Y;
                    }
                }
            }
        }
    }
    Keyboard->Set_Mouse_Position(x, y);
    Keyboard->AndroidTouchX = x;
    Keyboard->AndroidTouchY = y;
    Map.Message_Handler(MainWindow, WM_LBUTTONDOWN, 0, MAKELPARAM(x, y));
    Keyboard->Put_Mouse_Message(VK_LBUTTON, x, y, false);
    Map.Message_Handler(MainWindow, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
    Keyboard->Put_Mouse_Message(VK_LBUTTON, x, y, true);
}

static ObjectClass const * AndroidPlacementObject = nullptr;
static constexpr int AndroidTouchDragThreshold = 12;
static Cell AndroidPlacementCell{};
static int AndroidPlacementX = 0, AndroidPlacementY = 0;

bool Android_Placement_Target_Ready()
{
    if (AndroidPlacementObject != Map.PendingObjectPtr || !AndroidControls.ConfirmPlacement.load()) {
        AndroidPlacementObject = nullptr;
    }
    return AndroidPlacementObject != nullptr;
}

static bool Android_Touch_Action_Hit(int x, int y)
{
    int const center = TacticalRect.X + TacticalRect.Width / 2;
    return x >= center - 48 && x < center + 48 && y >= TacticalRect.Y + 5 && y < TacticalRect.Y + 35;
}

static bool Android_Shortcut_Touch(touch_shortcuts::Phase phase, int x, int y, int64_t time)
{
    using namespace touch_shortcuts;
    static bool donePressed = false;
    if(!ScenarioActive||AndroidMenuActive.load()||Movie_Is_Playing()||Map.PendingObjectPtr)field2::reset();
    auto& bar=route_ui::bar;
    static bool routeTouch=false;
    if(phase==Phase::Down)routeTouch=bar.visible&&Map.IsWaypointMode&&bar.down(x,y);
    if(routeTouch){
        if(phase==Phase::Up){bar.up(x,y);routeTouch=false;}
        if(phase==Phase::Extra||phase==Phase::Cancel){bar.pressed=route_ui::None;if(phase==Phase::Cancel)routeTouch=false;}
        return true;
    }
    if(field2::open||field2::line||field2::consume){
        using namespace field2;
        if(phase==Phase::Cancel||phase==Phase::Extra){reset();return true;}
        if(phase==Phase::Down){x0=x;field2::y0=y;drag=true;}
        x1=x;field2::y1=y;
        if(phase==Phase::Up){
            if(drag&&open){
                if(abs(x-cx)<34&&abs(y-cy)<18&&abs(x0-cx)<34&&abs(field2::y0-cy)<18)pending="@Visibility";
                for(int i=0;i<8;i++)if(abs(x-cx-dx[i])<35&&abs(y-cy-dy[i])<20)pending=orders[slots[i]];
            }else if(drag&&line&&abs(x1-x0)+abs(field2::y1-field2::y0)>16)pending="@Form";
            drag=open=line=consume=false;
        }
        return true;
    }
    bool const edit = AndroidEditShortcuts.load() && ScenarioActive && !AndroidMenuActive.load()
        && !Movie_Is_Playing() && GameInFocus;
    if (phase == Phase::Down) donePressed = edit && Android_Touch_Action_Hit(x, y);
    if (donePressed) {
        if (phase == Phase::Cancel || phase == Phase::Up) {
            donePressed = false;
            if (phase == Phase::Up && Android_Touch_Action_Hit(x, y)) {
                AndroidEditShortcuts = false;
                Android_Save_Control_Settings();
            }
        }
        return true;
    }
    auto const handle = [&](Panel & shortcut, AndroidShortcutPosition & position) {
        if (!shortcut.touch(phase, x, y, time, edit)) return false;
        int newX, newY;
        if (shortcut.take_position(newX, newY)) {
            position.X = newX;
            position.Y = newY;
            if (phase == Phase::Up) Android_Save_Control_Settings();
        }
        return true;
    };
    bool split = AndroidControls.ShortcutPlacement.load() == 3;
    return handle(groupsPanel, AndroidControls.GroupsPosition)
        || handle(panel, split ? AndroidControls.OrdersPosition : AndroidControls.GroupsPosition) || edit;
}

static bool Android_Adjust_Placement(touch_shortcuts::Phase phase, int sx, int sy, int x, int y)
{
    using touch_shortcuts::Phase;
    static bool moving = false, placing = false, captured = false;
    static bool sameTile = false;
    static int startX = 0, startY = 0;
    bool const ready = Android_Placement_Target_Ready();
    bool const enabled = AndroidControls.ConfirmPlacement.load() && ScenarioActive && !AndroidMenuActive.load()
        && !Movie_Is_Playing() && Map.PendingObject && Map.PendingObjectPtr;
    bool const battlefield = sx >= TacticalRect.X && sx < TacticalRect.X + TacticalRect.Width
        && sy >= TacticalRect.Y && sy < TacticalRect.Y + TacticalRect.Height;
    if (phase == Phase::Down) {
        placing = enabled && ready && Android_Touch_Action_Hit(sx, sy);
        moving = enabled && battlefield && !placing;
        // Only a fresh press on the previous preview can confirm. Compare
        // map cells after zoom mapping, before changing the preview.
        sameTile = moving && ready && TacticalMap &&
            TacticalMap->Pixel_To_Cell(Point2D(x, y)) == AndroidPlacementCell;
        startX = sx;
        startY = sy;
        captured = placing || moving;
    }
    if (!captured) return false;
    if (phase == Phase::Extra) {
        captured = moving = placing = sameTile = false;
        return false;
    }
    AndroidPendingTap = false;
    Keyboard->AndroidLeftMouseDown = false;
    if (!enabled || phase == Phase::Cancel) moving = placing = sameTile = false;
    if (sameTile && (!ready || !battlefield || !TacticalMap ||
        std::abs(sx - startX) > AndroidTouchDragThreshold ||
        std::abs(sy - startY) > AndroidTouchDragThreshold ||
        !(TacticalMap->Pixel_To_Cell(Point2D(x, y)) == AndroidPlacementCell))) {
        sameTile = false;
    }
    if (moving && battlefield && TacticalMap) {
        AndroidPlacementCell = TacticalMap->Pixel_To_Cell(Point2D(x, y));
        AndroidPlacementObject = Map.PendingObjectPtr;
        AndroidPlacementX = sx;
        AndroidPlacementY = sy;
        Keyboard->Set_Mouse_Position(x, y);
        Keyboard->AndroidTouchX = x;
        Keyboard->AndroidTouchY = y;
        Map.Message_Handler(MainWindow, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
    }
    if (phase == Phase::Up) {
        if (ready && (sameTile || (placing && Android_Touch_Action_Hit(sx, sy)))) {
            AndroidPlacementObject = nullptr;
            Android_Video_Map_Touch(AndroidPlacementX, AndroidPlacementY, x, y);
            AndroidPendingTapX = x;
            AndroidPendingTapY = y;
            AndroidPendingTap = true;
            Android_Flush_Tap();
        }
        moving = placing = captured = false;
    } else if (phase == Phase::Cancel) {
        captured = false;
    }
    return true;
}

namespace android_controller { namespace { void Reset(); } }

// Keep the press in the original strip until release, even if it crosses the map.
using ProductionStrip = SidebarClass::StripClass;
static int productionColumn = -1, productionAnchorY;
static bool productionDragged;
static std::atomic<int64_t> productionHoldStart{0};
static std::atomic<int> productionLeft{0}, productionTop{0};

static void Android_Update_Focus(android_app * app)
{
    GameInFocus = AndroidResumed && AndroidFocused && app->window != nullptr;
    if (!GameInFocus) android_controller::Reset();
    Android_LAN_Set_Foreground(AndroidResumed);
    if (GameInFocus) AudioEngine.Focus_Restore();
    else {
        productionHoldStart = 0;
        productionDragged = true;
        AudioEngine.Focus_Loss();
        touch_shortcuts::panel.frame(false);
        touch_shortcuts::groupsPanel.frame(false);
        AndroidPlacementObject = nullptr;
        AndroidPendingTap = false;
        AndroidTouchActive = false;
        Map.Android_Right_Mouse_Button(Point2D(), false, true);
        AndroidMouseButtons = 0;
        if (Keyboard) {
            Keyboard->AndroidLeftMouseDown = false;
            Keyboard->AndroidMousePresent = false;
            for (auto & key : Keyboard->AndroidHardwareKeys) key = false;
        }
        Android_End_Selection(false, 0, 0);
    }
}


static bool AndroidPauseOnResume = false;
static void Handle_App_Command(struct android_app * app, int32_t cmd)
{
    switch (cmd) {
        case APP_CMD_PAUSE:
        case APP_CMD_STOP:
            if (ScenarioActive && (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH)) AndroidPauseOnResume = true;
            AndroidResumed = false;
            break;
        case APP_CMD_RESUME:
            AndroidResumed = true;
            break;
        case APP_CMD_GAINED_FOCUS:
            AndroidFocused = true;
            break;
        case APP_CMD_LOST_FOCUS:
            AndroidFocused = false;
            break;
        case APP_CMD_TERM_WINDOW:
            AndroidFocused = false;
            Android_Video_Set_Window(nullptr);
            break;
        case APP_CMD_INIT_WINDOW:
            if (app->window != nullptr) Android_Video_Set_Window(app->window);
            break;
        default:
            return;
    }
    Android_Update_Focus(app);
    if (GameInFocus && AndroidPauseOnResume && PlayerPtr) {
        AndroidPauseOnResume=false;
        if (!AndroidMenuActive.load()) touch_shortcuts::resumeMenuRequested=true;
    }
}
static int64_t AndroidLastTapTime = 0;
static int AndroidLastTapX = -1000;
static int AndroidLastTapY = -1000;
static bool AndroidRightTap = false;
static bool AndroidTouchDragging = false;
static bool AndroidSelectionDragging = false;
static bool AndroidSwapDragForTouch = false;
static int AndroidTouchStartX = 0;
static int AndroidTouchStartY = 0;
static int AndroidTouchLastX = 0;
static int AndroidTouchLastY = 0;
static int64_t AndroidTouchDownTime = 0;
static constexpr int64_t AndroidLongPressMilliseconds = 500;
static bool AndroidPinching = false;
static float AndroidPinchLastDistance = 0.0f;
static bool AndroidMovieTouchActive = false;
static bool AndroidBlockedTouchActive = false;
static bool AndroidTwoFingerTap = false;
static constexpr int64_t AndroidTwoFingerTapMilliseconds = 250;
static int AndroidTapPointerIds[2] = {-1, -1};
static float AndroidTapPointerX[2] = {};
static float AndroidTapPointerY[2] = {};


int Android_Production_Hold(int &left, int &top)
{
    auto const start = productionHoldStart.load();
    if (!start) return 0;
    left = productionLeft.load();
    top = productionTop.load();
    return int(std::clamp<int64_t>((Android_Now() - start) / 1000000LL * 100 /
        AndroidLongPressMilliseconds, 0, 100));
}

static void Android_Right_Click(int x, int y)
{
    Keyboard->Set_Mouse_Position(x, y);
    Keyboard->AndroidTouchX = x;
    Keyboard->AndroidTouchY = y;
    Map.Message_Handler(MainWindow, WM_RBUTTONDOWN, 0, MAKELPARAM(x, y));
    Keyboard->Put_Mouse_Message(VK_RBUTTON, x, y, false);
    Map.Message_Handler(MainWindow, WM_RBUTTONUP, 0, MAKELPARAM(x, y));
    Keyboard->Put_Mouse_Message(VK_RBUTTON, x, y, true);
}

static bool Android_Production_Touch(AInputEvent *event, int action, int x, int y,
                                     float rawX, float rawY)
{
    constexpr int height = ProductionStrip::OBJECT_HEIGHT;
    int64_t const now = AMotionEvent_getEventTime(event);
    bool const enabled = ScenarioActive && !AndroidMenuActive.load() && Map.IsSidebarActive;
    if (action == AMOTION_EVENT_ACTION_DOWN) {
        if (!enabled) return false;
        int const col = x < SidebarRect.X + SidebarClass::COLUMN_TWO_X ? 0 : 1;
        int const left = SidebarRect.X + Map.Column[col].X;
        int const top = SidebarRect.Y + Map.Column[col].Y;
        if (x < left || x >= left + ProductionStrip::OBJECT_WIDTH ||
            y < top || y >= top + height * Map.Max_Visible()) return false;
        Android_Flush_Tap();
        productionColumn = col;
        productionDragged = AndroidTouchDragging = AndroidPinching = AndroidTwoFingerTap = false;
        AndroidTapPointerIds[0] = AMotionEvent_getPointerId(event, 0);
        AndroidTapPointerX[0] = rawX;
        AndroidTapPointerY[0] = rawY;
        AndroidTouchDownTime = now;
        AndroidTouchStartX = x;
        AndroidTouchStartY = productionAnchorY = y;
        AndroidRightTap = AndroidControls.ControlScheme.load() == ANDROID_CONTROL_ORIGINAL &&
            AndroidControls.DoubleTapRightClick.load() && AndroidLastTapTime > 0 &&
            now - AndroidLastTapTime <= int64_t(AndroidControls.DoubleTapMilliseconds.load()) * 1000000LL &&
            std::abs(AndroidLastTapX - x) <= 24 && std::abs(AndroidLastTapY - y) <= 24;
        AndroidLastTapTime = 0;
        productionLeft = left;
        productionTop = top + (y - top) / height * height;
        productionHoldStart = Android_Now();
        return true;
    }
    if (productionColumn < 0) return false;
    if (action == AMOTION_EVENT_ACTION_POINTER_DOWN && !productionDragged) {
        productionHoldStart = 0;
        productionColumn = -1;
        return false; // hand off to the normal two-finger recogniser
    }
    int const dx = x - AndroidTouchStartX, dy = y - AndroidTouchStartY;
    if (!enabled || action == AMOTION_EVENT_ACTION_CANCEL ||
        dx * dx + dy * dy > AndroidTouchDragThreshold * AndroidTouchDragThreshold) {
        productionDragged = true;
        productionHoldStart = 0;
    }
    if (productionDragged && enabled && (action == AMOTION_EVENT_ACTION_MOVE || action == AMOTION_EVENT_ACTION_UP)
        && AMotionEvent_getPointerId(event, 0) == AndroidTapPointerIds[0]) {
        // Require half an icon of travel for each step, including direction changes.
        while (std::abs(y - productionAnchorY) >= height / 2) {
            bool const down = y > productionAnchorY;
            Map.Scroll(down, productionColumn);
            productionAnchorY += down ? height / 2 : -(height / 2);
        }
    }
    if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL) {
        productionColumn = -1;
        productionHoldStart = 0;
        if (!productionDragged) {
            if (AndroidRightTap || now - AndroidTouchDownTime >= AndroidLongPressMilliseconds * 1000000LL) {
                Android_Right_Click(AndroidTouchStartX, AndroidTouchStartY);
            } else {
                AndroidPendingTapX = AndroidLastTapX = AndroidTouchStartX;
                AndroidPendingTapY = AndroidLastTapY = AndroidTouchStartY;
                AndroidLastTapTime = now;
                AndroidPendingTap = true;
                Android_Flush_Tap();
            }
        }
        AndroidRightTap = false;
    }
    return true;
}

static void Android_End_Selection(bool complete, int x, int y)
{
    if (!AndroidSelectionDragging) return;
    AndroidSelectionDragging = false;
    Keyboard->AndroidLeftMouseDown = false;
    if (complete) {
        Map.Message_Handler(MainWindow, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
    }
    if (TacticalMap != nullptr) Map.Abort_Drag_Select();
    Keyboard->Put_Mouse_Message(VK_LBUTTON, x, y, true);
    AndroidRightTap = false;
    AndroidLastTapTime = 0;
    AndroidLastTapX = -1000;
    AndroidLastTapY = -1000;
}

namespace android_controller {
namespace {
std::mutex inputMutex;
float stickX = 0, stickY = 0;
unsigned keyButtons = 0, hatButtons = 0;
bool modifier = false;
int deviceId = -1;
std::vector<Action> actions;

void Reset()
{
    std::lock_guard<std::mutex> lock(inputMutex);
    stickX = stickY = 0;
    keyButtons = hatButtons = 0;
    modifier = false;
    deviceId = -1;
    actions.clear();
}

bool Handle(AInputEvent * event)
{
    int const source = AInputEvent_getSource(event);
    int const type = AInputEvent_getType(event);
    bool const joystick = (source & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK;
    bool const gamepad = (source & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD
        || (source & AINPUT_SOURCE_DPAD) == AINPUT_SOURCE_DPAD;
    if (!(type == AINPUT_EVENT_TYPE_MOTION && joystick) && !(type == AINPUT_EVENT_TYPE_KEY && (gamepad || joystick)))
        return false;

    std::lock_guard<std::mutex> lock(inputMutex);
    int const device = AInputEvent_getDeviceId(event);
    if (device != deviceId) {
        deviceId = device;
        stickX = stickY = 0;
        keyButtons = hatButtons = 0;
        modifier = false;
    }
    unsigned const previous = keyButtons | hatButtons;
    if (type == AINPUT_EVENT_TYPE_MOTION) {
        if ((AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK) == AMOTION_EVENT_ACTION_CANCEL) {
            stickX = stickY = 0;
            hatButtons = 0;
        } else {
            stickX = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_X, 0);
            stickY = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_Y, 0);
            float const x = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_HAT_X, 0);
            float const y = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_HAT_Y, 0);
            hatButtons = (y < -.5f ? 1u << Up : 0) | (x > .5f ? 1u << Right : 0)
                | (y > .5f ? 1u << Down : 0) | (x < -.5f ? 1u << Left : 0);
        }
    } else {
        int const key = AKeyEvent_getKeyCode(event);
        int const action = AKeyEvent_getAction(event);
        if (action != AKEY_EVENT_ACTION_DOWN && action != AKEY_EVENT_ACTION_UP) return true;
        bool const down = action == AKEY_EVENT_ACTION_DOWN;
        if (key == AKEYCODE_BUTTON_L1) {
            modifier = down;
            return true;
        }
        static constexpr int keys[] = {AKEYCODE_DPAD_UP, AKEYCODE_DPAD_RIGHT, AKEYCODE_DPAD_DOWN, AKEYCODE_DPAD_LEFT,
            AKEYCODE_BUTTON_A, AKEYCODE_BUTTON_B, AKEYCODE_BUTTON_X, AKEYCODE_BUTTON_Y, AKEYCODE_BUTTON_R1, AKEYCODE_BUTTON_START};
        auto const found = std::find(std::begin(keys), std::end(keys), key);
        if (found == std::end(keys)) return true;
        unsigned const bit = 1u << (found - std::begin(keys));
        if (down) keyButtons |= bit;
        else keyButtons &= ~bit;
    }
    if (AndroidMenuActive.load() || !ScenarioActive || !GameInFocus || Movie_Is_Playing()) return true;
    unsigned const pressed = (keyButtons | hatButtons) & ~previous;
    for (int i = 0; i < ButtonCount; ++i) {
        if (!(pressed & (1u << i))) continue;
        int const binding = AndroidControls.ControllerBindings[i + (modifier ? ButtonCount : 0)].load();
        if (binding != None && actions.size() < 32) actions.push_back(Action(binding));
    }
    return true;
}
}

void Tick(double scrollSteps, bool allowPan)
{
    static double fractionX = 0, fractionY = 0;
    float x, y;
    int device;
    std::vector<Action> pending;
    {
        std::lock_guard<std::mutex> lock(inputMutex);
        x = stickX;
        y = stickY;
        device = deviceId;
        pending.swap(actions);
    }
    bool const active = GameActive && TacticalActive && ScenarioActive && GameInFocus && !Session.Play
        && !AndroidMenuActive.load() && !AndroidEditShortcuts.load() && !Movie_Is_Playing()
        && !Android_LAN_Return_Input_Blocked() && SpecialDialog == SDLG_NONE && !Session.Messages.Is_Edit();
    bool const locked = Scen && Scen->IsInputLocked;
    if (active) for (Action action : pending) {
        if (action == Options) { Queue_Options(); break; }
        if (locked) continue;
        if (action >= Recall1 && action <= Recall4)
            Execute_Command(("TeamSelect_" + std::to_string(action - Recall1 + 1)).c_str());
        else if (action >= Assign1 && action <= Assign4)
            Execute_Command(("TeamCreate_" + std::to_string(action - Assign1 + 1)).c_str());
        else if (action == CenterBase) Execute_Command("CenterBase");
        else if (action == Stop) Execute_Command("StopObject");
        else if (action == AllUnits) Execute_Command("AllUnits");
        else if (action == ScatterUnits) Execute_Command("ScatterObject");
        else if (action == Guard) Execute_Command("GuardObject");
        else if (action == Deselect) Unselect_All();
    }
    double const magnitude = std::hypot(x, y);
    double const deadZone = AndroidControls.ControllerDeadZone.load() / 100.0;
    if (!active || locked || !allowPan || magnitude <= deadZone || !std::isfinite(magnitude)
        || SpecialDialog != SDLG_NONE) {
        fractionX = fractionY = 0;
        return;
    }
    // A detached controller need not send a final neutral joystick event.
    static auto nextConnectionCheck = std::chrono::steady_clock::time_point{};
    static int checkedDevice = -1;
    auto const now = std::chrono::steady_clock::now();
    if (device != checkedDevice || now >= nextConnectionCheck) {
        checkedDevice = device;
        nextConnectionCheck = now + std::chrono::seconds(1);
        if (Android_Room_Request("CONTROLLER_CONNECTED", "", "", std::to_string(device), "", 0, 0, 0) != "yes") {
            std::lock_guard<std::mutex> lock(inputMutex);
            if (deviceId == device) {
                stickX = stickY = 0;
                keyButtons = hatButtons = 0;
                modifier = false;
            }
            fractionX = fractionY = 0;
            return;
        }
    }
    double const scale = (std::min(1.0, magnitude) - deadZone) / ((1.0 - deadZone) * magnitude)
        * scrollSteps * AndroidControls.ControllerSpeed.load();
    fractionX += x * scale;
    fractionY += y * scale;
    int const dx = static_cast<int>(fractionX), dy = static_cast<int>(fractionY);
    fractionX -= dx;
    fractionY -= dy;
    int distanceX = std::abs(dx), distanceY = std::abs(dy);
    if (distanceX) Map.Scroll_Map(dx < 0 ? FACING_W : FACING_E, distanceX, true);
    if (distanceY) Map.Scroll_Map(dy < 0 ? FACING_N : FACING_S, distanceY, true);
}
}

static int32_t Android_Hardware_Input(android_app * app, AInputEvent * event)
{
    if (!Keyboard || !GameInFocus) return 0;
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY) {
        int const code = AKeyEvent_getKeyCode(event);
        int const key = android_hardware::virtual_key(code);
        if (!key) return 0;
        int const action = AKeyEvent_getAction(event);
        if (action != AKEY_EVENT_ACTION_DOWN && action != AKEY_EVENT_ACTION_UP) return 0;
        bool const release = action == AKEY_EVENT_ACTION_UP;
        int const meta = AKeyEvent_getMetaState(event);
        Keyboard->AndroidHardwareKeys[key] = !release;
        Keyboard->AndroidCapsLock = (meta & AMETA_CAPS_LOCK_ON) != 0;
        Keyboard->AndroidHardwareKeys[VK_SHIFT] = (meta & AMETA_SHIFT_ON) != 0;
        Keyboard->AndroidHardwareKeys[VK_CONTROL] = (meta & AMETA_CTRL_ON) != 0;
        Keyboard->AndroidHardwareKeys[VK_MENU] = (meta & AMETA_ALT_ON) != 0;
        if (!AndroidMenuActive.load() && ScenarioActive && Scen && Scen->IsInputLocked) {
            if (key == VK_ESCAPE && !release) Queue_Options();
            return 1;
        }
        unsigned short value = key;
        if (meta & AMETA_SHIFT_ON) value |= WWKEY_SHIFT_BIT;
        if (meta & AMETA_CTRL_ON) value |= WWKEY_CTRL_BIT;
        if (meta & AMETA_ALT_ON) value |= WWKEY_ALT_BIT;
        if (release) value |= WWKEY_RLS_BIT;
        Keyboard->Put(value);
        return 1;
    }
    if (!app->window) return 0;
    int const action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
    int buttons = AMotionEvent_getButtonState(event);
    Keyboard->AndroidMousePresent = true;
    Keyboard->AndroidPointerWindowX = int(AMotionEvent_getX(event, 0));
    Keyboard->AndroidPointerWindowY = int(AMotionEvent_getY(event, 0));
    int width, height, view_x, view_y;
    Android_Video_Get_Input_View(view_x, view_y, width, height);
    int const ww = ANativeWindow_getWidth(app->window), wh = ANativeWindow_getHeight(app->window);
    if (width <= 0 || height <= 0 || ww <= 0 || wh <= 0) return 0;
    int const sw = std::min(ww, width * wh / height), sh = std::min(wh, height * ww / width);
    if (sw <= 0 || sh <= 0) return 0;
    int const sx = view_x + int((AMotionEvent_getX(event, 0) - (ww-sw)/2) * width / sw);
    int const sy = view_y + int((AMotionEvent_getY(event, 0) - (wh-sh)/2) * height / sh);
    if (action == AMOTION_EVENT_ACTION_CANCEL || action == AMOTION_EVENT_ACTION_UP) buttons = 0;
    int const changed = buttons ^ AndroidMouseButtons;
    int x = std::clamp(sx, view_x, view_x+width-1), y = std::clamp(sy, view_y, view_y+height-1);
    if (!AndroidMenuActive.load() && ScenarioActive) Android_Video_Map_Touch(x, y, x, y);
    Keyboard->Set_Mouse_Position(x, y);
    Keyboard->AndroidTouchX = sx;
    Keyboard->AndroidTouchY = sy;
    if (Movie_Is_Playing()) {
        Map.Android_Right_Mouse_Button(Point2D(), false, true);
        Keyboard->AndroidHardwareKeys[VK_RBUTTON] = false;
        Keyboard->AndroidLeftMouseDown = (buttons & AMOTION_EVENT_BUTTON_PRIMARY) != 0;
        AndroidMouseButtons = buttons;
        return 1;
    }
    if (!AndroidMenuActive.load() && ScenarioActive && Scen && Scen->IsInputLocked) {
        Map.Android_Right_Mouse_Button(Point2D(), false, true);
        Keyboard->AndroidHardwareKeys[VK_RBUTTON] = false;
        if ((changed & AMOTION_EVENT_BUTTON_PRIMARY) && !buttons && Android_Options_Tab_Hit(sx, sy)) Queue_Options();
        AndroidMouseButtons = buttons;
        return 1;
    }
    if ((changed & AMOTION_EVENT_BUTTON_PRIMARY) && Android_Chat_Hit(sx, sy)) {
        if (!(buttons & AMOTION_EVENT_BUTTON_PRIMARY)) SpecialDialog = SDLG_CHAT;
        AndroidMouseButtons = buttons;
        Keyboard->AndroidLeftMouseDown = false;
        return 1;
    }
    if (action == AMOTION_EVENT_ACTION_SCROLL) {
        float const wheel = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_VSCROLL, 0);
        if (wheel != 0.0f && ScenarioActive && !AndroidMenuActive.load()) {
            int const battlefieldX = Options.IsSidebarOnRight ? TacticalRect.X : SidebarRect.Width;
            if (Map.IsSidebarActive && sx >= SidebarRect.X && sx < SidebarRect.X + SidebarRect.Width &&
                sy >= SidebarRect.Y + SidebarClass::BUTTON_ONE_Y && sy < SidebarRect.Y + SidebarRect.Height) {
                int const column = sx < SidebarRect.X + SidebarClass::COLUMN_TWO_X ? 0 : 1;
                Map.Scroll(wheel > 0.0f, column);
            } else if (sx >= battlefieldX && sx < battlefieldX + TacticalRect.Width &&
                       sy >= TacticalRect.Y && sy < TacticalRect.Y + TacticalRect.Height) {
                Android_Video_Set_Zoom(Android_Video_Get_Zoom() + wheel * 0.15);
            }
        }
        return 1;
    }
    using touch_shortcuts::Phase;
    Phase shortcut_phase = Phase::Move;
    if (changed & AMOTION_EVENT_BUTTON_PRIMARY) shortcut_phase = (buttons & AMOTION_EVENT_BUTTON_PRIMARY) ? Phase::Down : Phase::Up;
    if (action == AMOTION_EVENT_ACTION_CANCEL) shortcut_phase = Phase::Cancel;
    if (buttons & (AMOTION_EVENT_BUTTON_SECONDARY | AMOTION_EVENT_BUTTON_TERTIARY)) shortcut_phase = Phase::Extra;
    bool const right = ((buttons | changed) & AMOTION_EVENT_BUTTON_SECONDARY) != 0;
    if (!right && Android_Shortcut_Touch(shortcut_phase, sx, sy, AMotionEvent_getEventTime(event))) {
        AndroidMouseButtons = buttons;
        return 1;
    }
    if (!AndroidMenuActive.load()) Map.Message_Handler(MainWindow, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
    int const masks[] = {AMOTION_EVENT_BUTTON_PRIMARY, AMOTION_EVENT_BUTTON_SECONDARY, AMOTION_EVENT_BUTTON_TERTIARY};
    int const keys[] = {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON};
    int const downs[] = {WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_MBUTTONDOWN};
    int const ups[] = {WM_LBUTTONUP, WM_RBUTTONUP, WM_MBUTTONUP};
    for (int i = 0; i < 3; ++i) {
        if (!(changed & masks[i])) continue;
        bool const release = (buttons & masks[i]) == 0;
        Keyboard->AndroidHardwareKeys[keys[i]] = !release;
        if (keys[i] == VK_RBUTTON)
            LOGI("Mouse right %s at %d,%d, action=%d, buttons=%d", release ? "up" : "down", x, y, action, buttons);
        if (!AndroidMenuActive.load()) {
            if (keys[i] == VK_RBUTTON) {
                Map.Android_Right_Mouse_Button(Point2D(sx, sy), !release, action == AMOTION_EVENT_ACTION_CANCEL);
            } else {
                Map.Message_Handler(MainWindow, release ? ups[i] : downs[i], 0, MAKELPARAM(x, y));
            }
        } else if (keys[i] == VK_RBUTTON && release) {
            Map.Android_Right_Mouse_Button(Point2D(), false, true);
        }
        Keyboard->Put_Mouse_Message(keys[i], x, y, release);
    }
    AndroidMouseButtons = buttons;
    return 1;
}

static int32_t Handle_Input(struct android_app * app, AInputEvent * event)
{
    if (Android_LAN_Return_Input_Blocked()) {
        android_controller::Reset();
        AndroidPendingTap = false;
        AndroidTouchActive = false;
        AndroidMouseButtons = 0;
        if (Keyboard) {
            Keyboard->AndroidLeftMouseDown = false;
            for (auto & key : Keyboard->AndroidHardwareKeys) key = false;
        }
        return 1;
    }
    if (android_controller::Handle(event)) return 1;
    int const type = AInputEvent_getType(event);
    if (type == AINPUT_EVENT_TYPE_KEY || (type == AINPUT_EVENT_TYPE_MOTION &&
        (AInputEvent_getSource(event) & AINPUT_SOURCE_MOUSE) == AINPUT_SOURCE_MOUSE))
        return Android_Hardware_Input(app, event);

    if (Keyboard == nullptr || AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION || app->window == nullptr) {
        return 0;
    }

    int const action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
    if (action == AMOTION_EVENT_ACTION_CANCEL || action == AMOTION_EVENT_ACTION_DOWN) {
        Android_End_Selection(false, AndroidTouchLastX, AndroidTouchLastY);
    }


    if (action == AMOTION_EVENT_ACTION_DOWN) {
        productionColumn = -1;
        productionHoldStart = 0;
        AndroidTouchActive = true;
        Keyboard->AndroidMousePresent = false;
    }
    if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL ||
        action == AMOTION_EVENT_ACTION_POINTER_DOWN) productionHoldStart = 0;
    if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL) AndroidTouchActive = false;
    if (action == AMOTION_EVENT_ACTION_CANCEL || action == AMOTION_EVENT_ACTION_POINTER_DOWN) AndroidPendingTap = false;

    if (Movie_Is_Playing() || AndroidMenuActive.load()) touch_shortcuts::panel.frame(false);
    if (Movie_Is_Playing()) {
        AndroidPendingTap = false;
        if (action == AMOTION_EVENT_ACTION_DOWN) {
            AndroidMovieTouchActive = true;
            Keyboard->AndroidLeftMouseDown = true;
        } else if (action == AMOTION_EVENT_ACTION_UP ||
                   action == AMOTION_EVENT_ACTION_CANCEL) {
            Keyboard->AndroidLeftMouseDown = false;
            AndroidMovieTouchActive = false;
        }
        return 1;
    }

    // A movie can finish immediately on ACTION_DOWN. Swallow the rest of
    // that same physical touch so it cannot leak into the next menu/game.
    if (AndroidMovieTouchActive) {
        if (action == AMOTION_EVENT_ACTION_UP ||
            action == AMOTION_EVENT_ACTION_CANCEL) {
            Keyboard->AndroidLeftMouseDown = false;
            AndroidMovieTouchActive = false;
        }
        return 1;
    }

    int const pointer_count = AMotionEvent_getPointerCount(event);
    if (action != AMOTION_EVENT_ACTION_DOWN && action != AMOTION_EVENT_ACTION_MOVE && action != AMOTION_EVENT_ACTION_POINTER_DOWN && action != AMOTION_EVENT_ACTION_POINTER_UP && action != AMOTION_EVENT_ACTION_UP && action != AMOTION_EVENT_ACTION_CANCEL) {
        return 0;
    }

    int const window_width = ANativeWindow_getWidth(app->window);
    int const window_height = ANativeWindow_getHeight(app->window);
    if (window_width <= 0 || window_height <= 0) {
        return 0;
    }

    int game_width, game_height, view_x, view_y;
    Android_Video_Get_Input_View(view_x, view_y, game_width, game_height);
    int const scaled_width = std::min(window_width, game_width * window_height / game_height);
    int const scaled_height = std::min(window_height, game_height * window_width / game_width);
    int const offset_x = (window_width - scaled_width) / 2;
    int const offset_y = (window_height - scaled_height) / 2;
    float const raw_x = AMotionEvent_getX(event, 0);
    float const raw_y = AMotionEvent_getY(event, 0);
    using namespace touch_shortcuts;
    Phase phase = Phase::Extra;
    switch (action) {
        case AMOTION_EVENT_ACTION_DOWN: phase = Phase::Down; break;
        case AMOTION_EVENT_ACTION_MOVE: phase = Phase::Move; break;
        case AMOTION_EVENT_ACTION_UP: phase = Phase::Up; break;
        case AMOTION_EVENT_ACTION_CANCEL: phase = Phase::Cancel; break;
    }
    if (scaled_width > 0 && scaled_height > 0 &&
        Android_Shortcut_Touch(phase, view_x + int((raw_x - offset_x) * game_width / scaled_width),
                    view_y + int((raw_y - offset_y) * game_height / scaled_height), AMotionEvent_getEventTime(event))) {
        AndroidLastTapTime = 0;
        AndroidPendingTap = false;
        return 1;
    }
    if (productionColumn < 0 && (raw_x < offset_x || raw_x >= offset_x + scaled_width || raw_y < offset_y || raw_y >= offset_y + scaled_height)) {
        if (phase == Phase::Up || phase == Phase::Cancel)
            Android_Adjust_Placement(Phase::Cancel, -1, -1, -1, -1);
        AndroidTwoFingerTap = false;
        AndroidPendingTap = false;
        if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL) {
            Android_End_Selection(action == AMOTION_EVENT_ACTION_UP, AndroidTouchLastX, AndroidTouchLastY);
            Keyboard->AndroidLeftMouseDown = false;
            AndroidPinching = false;
            AndroidPinchLastDistance = 0.0f;
        }
        return 0;
    }

    int x = view_x + std::clamp(static_cast<int>((raw_x - offset_x) * game_width / scaled_width), 0, game_width - 1);
    int y = view_y + std::clamp(static_cast<int>((raw_y - offset_y) * game_height / scaled_height), 0, game_height - 1);
    int const screen_x = x;
    int const screen_y = y;
    Android_Video_Map_Touch(screen_x, screen_y, x, y);

    bool const input_locked = !AndroidMenuActive.load() && ScenarioActive && Scen && Scen->IsInputLocked;
    if (action == AMOTION_EVENT_ACTION_DOWN && Android_Chat_Hit(screen_x, screen_y)) {
        SpecialDialog = SDLG_CHAT;
        AndroidBlockedTouchActive = true;
    }
    if (input_locked || AndroidBlockedTouchActive) {
        if (input_locked && !AndroidBlockedTouchActive && action == AMOTION_EVENT_ACTION_DOWN
            && Android_Options_Tab_Hit(screen_x, screen_y)) Queue_Options();
        Android_End_Selection(false, AndroidTouchLastX, AndroidTouchLastY);
        AndroidPendingTap = false;
        AndroidTwoFingerTap = false;
        AndroidPinching = false;
        AndroidRightTap = false;
        AndroidLastTapTime = 0;
        Keyboard->AndroidLeftMouseDown = false;
        AndroidBlockedTouchActive = action != AMOTION_EVENT_ACTION_UP && action != AMOTION_EVENT_ACTION_CANCEL;
        return 1;
    }

    if (Android_Adjust_Placement(phase, screen_x, screen_y, x, y)) {
        AndroidLastTapTime = 0;
        AndroidRightTap = false;
        return 1;
    }

    Keyboard->Set_Mouse_Position(x, y);
    Keyboard->AndroidTouchX = x;
    Keyboard->AndroidTouchY = y;

    bool const productionExtra = productionColumn >= 0 && action == AMOTION_EVENT_ACTION_POINTER_DOWN;
    if (Android_Production_Touch(event, action, screen_x, screen_y, raw_x, raw_y)) return 1;
    if (!productionExtra && !AndroidPinching && AndroidControls.ControlScheme.load() == ANDROID_CONTROL_ORIGINAL) {
        if (action == AMOTION_EVENT_ACTION_POINTER_DOWN ||
            action == AMOTION_EVENT_ACTION_POINTER_UP) {
            return 1;
        }

        if (action == AMOTION_EVENT_ACTION_DOWN) {
            int64_t const now = AMotionEvent_getEventTime(event);
            int const dx = x - AndroidLastTapX;
            int const dy = y - AndroidLastTapY;
            bool const close_enough = (dx * dx + dy * dy) <= (24 * 24);
            bool const quick_enough = AndroidLastTapTime > 0 &&
                (now - AndroidLastTapTime) <=
                    int64_t(AndroidControls.DoubleTapMilliseconds.load()) * 1000000LL;

            AndroidRightTap = !AndroidMenuActive.load() &&
                AndroidControls.DoubleTapRightClick.load() &&
                quick_enough && close_enough;

            if (AndroidRightTap) {
                Keyboard->AndroidLeftMouseDown = false;
                Map.Message_Handler(MainWindow, WM_RBUTTONDOWN, 0, MAKELPARAM(x, y));
                Keyboard->Put_Mouse_Message(VK_RBUTTON, x, y, false);

                AndroidLastTapTime = 0;
                AndroidLastTapX = -1000;
                AndroidLastTapY = -1000;
            } else {
                Keyboard->AndroidLeftMouseDown = true;
                Map.Message_Handler(MainWindow, WM_LBUTTONDOWN, 0, MAKELPARAM(x, y));
                Keyboard->Put_Mouse_Message(VK_LBUTTON, x, y, false);
            }
        }

        if (action == AMOTION_EVENT_ACTION_MOVE) {
            Map.Message_Handler(MainWindow, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
        }

        if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL) {
            Keyboard->AndroidLeftMouseDown = false;

            if (AndroidRightTap) {
                if (action == AMOTION_EVENT_ACTION_UP) {
                    Map.Message_Handler(MainWindow, WM_RBUTTONUP, 0, MAKELPARAM(x, y));
                    Keyboard->Put_Mouse_Message(VK_RBUTTON, x, y, true);
                }
                AndroidRightTap = false;
            } else if (action == AMOTION_EVENT_ACTION_UP) {
                Map.Message_Handler(MainWindow, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
                Keyboard->Put_Mouse_Message(VK_LBUTTON, x, y, true);

                AndroidLastTapTime = AMotionEvent_getEventTime(event);
                AndroidLastTapX = x;
                AndroidLastTapY = y;
            }
        }

        return 1;
    }
    if (AndroidTwoFingerTap) {
        for (int i = 0; i < pointer_count; ++i) {
            int const id = AMotionEvent_getPointerId(event, i);
            int const slot = id == AndroidTapPointerIds[0] ? 0 :
                id == AndroidTapPointerIds[1] ? 1 : -1;
            if (slot < 0) {
                AndroidTwoFingerTap = false;
                break;
            }
            float const dx = (AMotionEvent_getX(event, i) - AndroidTapPointerX[slot]) * game_width / scaled_width;
            float const dy = (AMotionEvent_getY(event, i) - AndroidTapPointerY[slot]) * game_height / scaled_height;
            if (dx * dx + dy * dy > AndroidTouchDragThreshold * AndroidTouchDragThreshold) {
                AndroidTwoFingerTap = false;
            }
        }
        if (AMotionEvent_getEventTime(event) - AndroidTouchDownTime >
            AndroidTwoFingerTapMilliseconds * 1000000LL) {
            AndroidTwoFingerTap = false;
        }
    }
    if (action == AMOTION_EVENT_ACTION_POINTER_DOWN && pointer_count >= 2) {
        AndroidTwoFingerTap = !AndroidPinching && pointer_count == 2 &&
            !AndroidMenuActive.load() && !AndroidTouchDragging && !AndroidSelectionDragging &&
            AMotionEvent_getEventTime(event) - AndroidTouchDownTime <=
                AndroidTwoFingerTapMilliseconds * 1000000LL;
        float const first_dx = (raw_x - AndroidTapPointerX[0]) * game_width / scaled_width;
        float const first_dy = (raw_y - AndroidTapPointerY[0]) * game_height / scaled_height;
        AndroidTwoFingerTap = AndroidTwoFingerTap &&
            first_dx * first_dx + first_dy * first_dy <= AndroidTouchDragThreshold * AndroidTouchDragThreshold;
        AndroidTapPointerIds[1] = AMotionEvent_getPointerId(event, 1);
        AndroidTapPointerX[1] = AMotionEvent_getX(event, 1);
        AndroidTapPointerY[1] = AMotionEvent_getY(event, 1);
        float const pinch_dx = AMotionEvent_getX(event, 1) - AMotionEvent_getX(event, 0);
        float const pinch_dy = AMotionEvent_getY(event, 1) - AMotionEvent_getY(event, 0);
        AndroidPinchLastDistance = std::sqrt(pinch_dx * pinch_dx + pinch_dy * pinch_dy);
        Android_End_Selection(false, AndroidTouchLastX, AndroidTouchLastY);
        AndroidPinching = true;
        AndroidTouchDragging = false;
        AndroidSelectionDragging = false;
        AndroidRightTap = false;
        AndroidLastTapTime = 0;
        AndroidLastTapX = -1000;
        AndroidLastTapY = -1000;
        Keyboard->AndroidLeftMouseDown = false;
        return 1;
    }
    if (action == AMOTION_EVENT_ACTION_DOWN) {
        AndroidSwapDragForTouch = AndroidControls.SwapDragGestures.load() &&
            !AndroidMenuActive.load() && ScenarioActive && TacticalMap != nullptr &&
            screen_x >= TacticalRect.X && screen_x < TacticalRect.X + TacticalRect.Width &&
            screen_y >= TacticalRect.Y && screen_y < TacticalRect.Y + TacticalRect.Height;
        AndroidTouchDragging = false;
        AndroidSelectionDragging = false;
        AndroidPinching = false;
        AndroidTwoFingerTap = false;
        AndroidTapPointerIds[0] = AMotionEvent_getPointerId(event, 0);
        AndroidTapPointerX[0] = raw_x;
        AndroidTapPointerY[0] = raw_y;
        AndroidTouchStartX = x;
        AndroidTouchStartY = y;
        AndroidTouchLastX = x;
        AndroidTouchLastY = y;
        AndroidTouchDownTime = AMotionEvent_getEventTime(event);
        Keyboard->AndroidLeftMouseDown = false;

        int64_t const now = AndroidTouchDownTime;
        int const dx = x - AndroidLastTapX;
        int const dy = y - AndroidLastTapY;
        bool const close_enough = (dx * dx + dy * dy) <= (24 * 24);
        bool const quick_enough = AndroidLastTapTime > 0 &&
            (now - AndroidLastTapTime) <= int64_t(AndroidControls.DoubleTapMilliseconds.load()) * 1000000LL;

        AndroidRightTap = !AndroidMenuActive.load() &&
            (AndroidControls.DoubleTapRightClick.load() || AndroidSwapDragForTouch) &&
            quick_enough && close_enough;
        if (!AndroidRightTap) {
            Android_Flush_Tap();
            Keyboard->Set_Mouse_Position(x, y);
        }
    }

    if (action == AMOTION_EVENT_ACTION_MOVE && AndroidPinching && pointer_count >= 2) {
        float const pinch_dx = AMotionEvent_getX(event, 1) - AMotionEvent_getX(event, 0);
        float const pinch_dy = AMotionEvent_getY(event, 1) - AMotionEvent_getY(event, 0);
        float const pinch_distance = std::sqrt(pinch_dx * pinch_dx + pinch_dy * pinch_dy);

        if (AndroidTwoFingerTap) return 1;
        if (AndroidPinchLastDistance > 0.0f && pinch_distance > 0.0f) {
            double const scale = static_cast<double>(pinch_distance / AndroidPinchLastDistance);
            Android_Video_Set_Zoom(Android_Video_Get_Zoom() * scale);
        }

        AndroidPinchLastDistance = pinch_distance;
        return 1;
    }

    if (action == AMOTION_EVENT_ACTION_MOVE && AndroidPinching) {
        return 1;
    }

    if (action == AMOTION_EVENT_ACTION_MOVE) {
        int const total_dx = x - AndroidTouchStartX;
        int const total_dy = y - AndroidTouchStartY;

        if (!AndroidTouchDragging && !AndroidSelectionDragging &&
            (total_dx * total_dx + total_dy * total_dy) >
                (AndroidTouchDragThreshold * AndroidTouchDragThreshold)) {
            AndroidPendingTap = false;
            if (AndroidRightTap != AndroidSwapDragForTouch) {
                AndroidTouchDragging = true;
                AndroidRightTap = false;
                AndroidLastTapTime = 0;
                AndroidLastTapX = -1000;
                AndroidLastTapY = -1000;
            } else {
                AndroidSelectionDragging = true;
                Keyboard->AndroidLeftMouseDown = true;
                Map.Message_Handler(MainWindow, WM_LBUTTONDOWN, 0, MAKELPARAM(AndroidTouchStartX, AndroidTouchStartY));
                Keyboard->Put_Mouse_Message(VK_LBUTTON, AndroidTouchStartX, AndroidTouchStartY, false);
            }
        }

        if (AndroidTouchDragging) {
            int const move_dx = x - AndroidTouchLastX;
            int const move_dy = y - AndroidTouchLastY;
            int const pan_speed = AndroidControls.PanSpeed.load();

            int distx = std::abs(move_dx) * pan_speed / 8;
            int disty = std::abs(move_dy) * pan_speed / 8;

            if (move_dx > 0 && distx > 0) {
                Map.Scroll_Map(FACING_W, distx, true);
            } else if (move_dx < 0 && distx > 0) {
                Map.Scroll_Map(FACING_E, distx, true);
            }

            if (move_dy > 0 && disty > 0) {
                Map.Scroll_Map(FACING_N, disty, true);
            } else if (move_dy < 0 && disty > 0) {
                Map.Scroll_Map(FACING_S, disty, true);
            }
        } else {
            Map.Message_Handler(MainWindow, WM_MOUSEMOVE, 0, MAKELPARAM(x, y));
        }

        AndroidTouchLastX = x;
        AndroidTouchLastY = y;
    }

    if (AndroidPinching &&
        (action == AMOTION_EVENT_ACTION_POINTER_UP ||
         action == AMOTION_EVENT_ACTION_UP ||
         action == AMOTION_EVENT_ACTION_CANCEL)) {
        Keyboard->AndroidLeftMouseDown = false;
        AndroidTouchDragging = false;
        AndroidRightTap = false;

        if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL) {
            if (action == AMOTION_EVENT_ACTION_UP && AndroidTwoFingerTap && !AndroidMenuActive.load()) {
                Android_Right_Click(AndroidTouchStartX, AndroidTouchStartY);
            }
            AndroidTwoFingerTap = false;
            AndroidPinching = false;
            AndroidPinchLastDistance = 0.0f;
        }
        return 1;
    }

    if (AndroidPinching) {
        return 1;
    }
    if (action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_CANCEL) {
        Keyboard->AndroidLeftMouseDown = false;

        if (action == AMOTION_EVENT_ACTION_UP && AndroidSelectionDragging) {
            Android_End_Selection(true, x, y);
            return 1;
        }

        if (action == AMOTION_EVENT_ACTION_UP && !AndroidTouchDragging) {
            bool const sidebar_long_press = !AndroidMenuActive.load() &&
                Map.IsSidebarActive && !AndroidSelectionDragging &&
                AMotionEvent_getEventTime(event) - AndroidTouchDownTime >=
                    AndroidLongPressMilliseconds * 1000000LL &&
                AndroidTouchStartX >= SidebarRect.X &&
                AndroidTouchStartX < SidebarRect.X + SidebarRect.Width &&
                AndroidTouchStartY >= SidebarRect.Y &&
                AndroidTouchStartY < SidebarRect.Y + SidebarRect.Height &&
                x >= SidebarRect.X && x < SidebarRect.X + SidebarRect.Width &&
                y >= SidebarRect.Y && y < SidebarRect.Y + SidebarRect.Height;

            if (sidebar_long_press) {
                // Holds outside production icons do nothing.
                AndroidLastTapTime = 0;
                AndroidLastTapX = -1000;
                AndroidLastTapY = -1000;
            } else if (AndroidRightTap && AndroidControls.DoubleTapRightClick.load()) {
                Android_Flush_Tap();
                Execute_Command("SelectType");

                AndroidLastTapTime = 0;
                AndroidLastTapX = -1000;
                AndroidLastTapY = -1000;
            } else {
                int64_t const held_milliseconds =
                    (AMotionEvent_getEventTime(event) - AndroidTouchDownTime) / 1000000LL;
                bool const long_press =
                    !AndroidMenuActive.load() &&
                    held_milliseconds >= AndroidLongPressMilliseconds &&
                    screen_x >= TacticalRect.X &&
                    screen_x < TacticalRect.X + TacticalRect.Width &&
                    screen_y >= TacticalRect.Y &&
                    screen_y < TacticalRect.Y + TacticalRect.Height;

                if (long_press) {
                    Cell const cell = TacticalMap->Pixel_To_Cell(Point2D(x, y));
                    Map.Active_Click(NULL, cell, ACTION_PATROL_WAYPOINT);

                    AndroidLastTapTime = 0;
                    AndroidLastTapX = -1000;
                    AndroidLastTapY = -1000;
                } else {
                    AndroidPendingTap = true;
                    AndroidPendingTapX = x;
                    AndroidPendingTapY = y;
                    AndroidPendingTapDeadline = Android_Now() +
                        int64_t(AndroidControls.DoubleTapMilliseconds.load()) * 1000000LL;
                    bool const battlefield = !AndroidMenuActive.load() && ScenarioActive && TacticalMap != nullptr &&
                        screen_x >= TacticalRect.X && screen_x < TacticalRect.X + TacticalRect.Width &&
                        screen_y >= TacticalRect.Y && screen_y < TacticalRect.Y + TacticalRect.Height;
                    if (!battlefield || Map.IsWaypointMode) Android_Flush_Tap();

                    AndroidLastTapTime = AMotionEvent_getEventTime(event);
                    AndroidLastTapX = x;
                    AndroidLastTapY = y;
                }
            }
        }

        AndroidRightTap = false;
        AndroidTouchDragging = false;
    }

    return 1;
}

void android_main(struct android_app* app) {
    AndroidApp = app;
    LOGI("OpenTS android_main started");
    app_dummy();
    ANativeActivity_setWindowFlags(app->activity, AWINDOW_FLAG_FULLSCREEN, 0);
	app->onInputEvent = Handle_Input;
    app->onAppCmd = Handle_App_Command;

    while (app->window == nullptr && !app->destroyRequested) {
        int events;
        android_poll_source * source;
        if (ALooper_pollOnce(-1, nullptr, &events, reinterpret_cast<void **>(&source)) >= 0 && source != nullptr) {
            source->process(app, source);
        }
    }
    if (app->destroyRequested) {
        return;
    }
    Android_Video_Set_Window(app->window);
    Android_Video_Init_Display(app->activity->externalDataPath);
    if (!Android_Initialize_Engine_Surfaces()) {
        LOGE("Unable to initialize engine drawing surfaces");
        return;
    }

#if defined(OPENTS_ANDROID_ASAN)
    // NativeActivity is created outside ASan instrumentation. Avoid dereferencing
    // its framework-owned fields while collecting an engine memory report.
    const char* dataPath = "/sdcard/Android/data/com.opents.game/files";
#else
    const char* dataPath = app->activity->externalDataPath;
#endif
    LOGI("externalDataPath = %s", dataPath);
    if (dataPath) {
        chdir(dataPath);
    } else {
        chdir("/sdcard/Android/data/com.opents.game/files");
    }

    Android_Init_Language(app->activity->assetManager);

    char cwd[512];
    getcwd(cwd, sizeof(cwd));
    LOGI("Current dir now: %s", cwd);

    if (!Keyboard) {
        Keyboard = new WWKeyboardClass();
        LOGI("Creating Keyboard stub");
    }
    if (!MouseCursor) {
        MouseCursor = new WWMouseClass(MainWindow);
        MouseCursor->Capture_Mouse();
        LOGI("Creating MouseCursor stub");
    }
    Android_Update_Focus(app);

#if !defined(OPENTS_ANDROID_ASAN)
    // --- NEW FILE LISTING THAT SHOWS IN LOGCAT ---
    DIR* d = opendir(".");
    if (d) {
        LOGI("--- Listing files in %s ---", cwd);
        struct dirent* ent;
        int count = 0;
        while ((ent = readdir(d))!= NULL && count < 60) {
            struct stat st;
            if (stat(ent->d_name, &st) == 0) {
                LOGI("FILE: %s (%lld bytes)", ent->d_name, (long long)st.st_size);
            } else {
                LOGI("FILE: %s", ent->d_name);
            }
            count++;
        }
        closedir(d);
        LOGI("--- End listing: %d files ---", count);
    } else {
        LOGE("opendir failed!");
    }
#endif

    FILE* f = fopen("SUN.INI", "r");
    LOGI(f? "FOUND SUN.INI" : "SUN.INI NOT FOUND");
    if (f) fclose(f);

    FILE* f2 = fopen("TIBSUN.MIX", "r");
    LOGI(f2? "FOUND TIBSUN.MIX" : "TIBSUN.MIX NOT FOUND");
    if (f2) fclose(f2);

    FILE* f3 = fopen("LANGUAGE.MIX", "r");
    LOGI(f3? "FOUND LANGUAGE.MIX" : "LANGUAGE.MIX NOT FOUND");
    if (f3) fclose(f3);

    char* argv[] = {(char*)"OpenTS"};
    LOGI("Initializing audio...");
    bool audio_ok = AudioEngine.Init();
    LOGI("Audio init result: %s", audio_ok ? "success" : "failed");
    Android_Update_Focus(app);
    LOGI("Calling Main_Game...");
    RegisterClasses();
    LOGI("Engine classes registered");
    std::thread([=]() mutable {
        Main_Game(1, argv);
        LOGI("Main_Game returned");
        ANativeActivity_finish(app->activity);
    }).detach();

    while (!app->destroyRequested) {
        if (AndroidBackRequested.exchange(false) && Keyboard && GameInFocus) {
            AndroidPendingTap = false;
            if (!AndroidMenuActive.load() && ScenarioActive && Scen && Scen->IsInputLocked) {
                Queue_Options();
            } else {
                Keyboard->Put(KN_ESC);
            }
        }
        if (!GameInFocus || Android_LAN_Return_Input_Blocked() || AndroidMenuActive.load() || !ScenarioActive || Movie_Is_Playing() || (Scen && Scen->IsInputLocked)) AndroidPendingTap = false;
        int timeout = -1;
        if (AndroidPendingTap && !AndroidTouchActive) {
            int64_t const remaining = AndroidPendingTapDeadline - Android_Now();
            if (remaining <= 0) Android_Flush_Tap();
            else timeout = int((remaining + 999999) / 1000000);
        }
        int events;
        android_poll_source * source;
        if (ALooper_pollOnce(timeout, nullptr, &events, reinterpret_cast<void **>(&source)) >= 0 && source != nullptr) {
            source->process(app, source);
        }
    }
}
#endif
