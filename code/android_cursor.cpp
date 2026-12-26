#include "always.h"
#ifdef __ANDROID__
#include "android_cursor.h"
#include "android_pointer_layout.h"
#include "win.h"
#include "_convert.h"
#include "_keyboar.h"
#include "_xmouse.h"
#include "convert.h"
#include "globals.h"
#include "keyboard.h"
#include "mouse.h"
#include "movies.h"
#include "shapeset.h"
#include <algorithm>
#include <chrono>
#include <mutex>
#include <vector>

namespace {
std::mutex cursor_mutex;
ShapeSet const * selected_shape = nullptr;
int selected_frame = 0, selected_hotx = 0, selected_hoty = 0;
ShapeSet const * cached_shape = nullptr;
ConvertClass const * cached_drawer = nullptr;
int cached_frame = -1, cursor_width = 0, cursor_height = 0;
std::vector<unsigned char> cursor_indices;
}

void Android_Cursor_Set(ShapeSet const * shape, int frame, int hotx, int hoty)
{
    std::lock_guard<std::mutex> lock(cursor_mutex);
    selected_shape = shape; selected_frame = frame;
    selected_hotx = hotx; selected_hoty = hoty;
}

void Android_Cursor_Draw(std::uint16_t * pixels, int stride, int width, int height,
    int game_width, int game_height, int scaled_width, int scaled_height, int offset_x, int offset_y, bool battlefield)
{
    std::lock_guard<std::mutex> lock(cursor_mutex);
    bool const custom = battlefield && selected_shape && selected_frame >= 0 && selected_frame < selected_shape->Get_Count();
    ShapeSet const * shape = custom ? selected_shape : MouseClass::MouseShapes;
    int const frame = custom ? selected_frame : 0;
    bool const ready = Keyboard && Keyboard->AndroidMousePresent.load() && GameInFocus &&
        shape && MouseDrawer && frame >= 0 && frame < shape->Get_Count();
    if (!ready || Movie_Is_Playing()) return;
    if (shape != cached_shape || frame != cached_frame || MouseDrawer != cached_drawer) {
        cursor_width = shape->Get_Width(); cursor_height = shape->Get_Height();
        if (cursor_width <= 0 || cursor_height <= 0 || cursor_width > 512 || cursor_height > 512) return;
        Rect const rect = shape->Get_Rect(frame);
        auto const * data = static_cast<unsigned char const *>(shape->Get_Data(frame));
        if (!data || !rect.Is_Valid()) return;
        cursor_indices.assign(cursor_width * cursor_height, 0);
        for (int y = 0; y < rect.Height; ++y) for (int x = 0; x < rect.Width; ++x) {
            int const dx = rect.X + x, dy = rect.Y + y;
            if (dx >= 0 && dx < cursor_width && dy >= 0 && dy < cursor_height)
                cursor_indices[dy * cursor_width + dx] = data[y * rect.Width + x];
        }
        cached_shape = shape; cached_frame = frame; cached_drawer = MouseDrawer;
    }
    int const hotx = custom ? selected_hotx : 0, hoty = custom ? selected_hoty : 0;
    int const left = Keyboard->AndroidPointerWindowX.load() - hotx * scaled_width / game_width;
    int const top = Keyboard->AndroidPointerWindowY.load() - hoty * scaled_height / game_height;
    int const draw_width = std::max(1, cursor_width * scaled_width / game_width);
    int const draw_height = std::max(1, cursor_height * scaled_height / game_height);
    auto const * palette = static_cast<unsigned short const *>(MouseDrawer->Get_Translate_Table());
    if (!palette) return;
    if (custom && AndroidRouteHover.load()) {
        using namespace std::chrono;
        const int tick = int(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count() % 900);
        const int scale = std::clamp(scaled_height * 2 / game_height, 2, 8);
        const int radius = scale * (30 + std::abs(tick - 450) / 50) / 2;
        const int cx = Keyboard->AndroidPointerWindowX.load(), cy = Keyboard->AndroidPointerWindowY.load();
        for (int sx : {-1,1}) for (int sy : {-1,1}) {
            for (int border = 1; border >= 0; --border) {
                for (int i = -border; i < scale*5+border; ++i)
                    for (int j = -border; j < scale+border; ++j)
                        for (bool vertical : {false,true}) {
                            int x = cx + sx*(radius-(vertical?j:i));
                            int y = cy + sy*(radius-(vertical?i:j));
                            if (x>=0 && x<width && y>=0 && y<height)
                                pixels[y*stride+x] = border ? 0x0020 : 0x57eb;
                        }
            }
        }
    }
    android_pointer::draw_cursor(pixels, stride, width, height, cursor_indices.data(),
        cursor_width, cursor_height, palette, left, top, draw_width, draw_height);
}
#endif
