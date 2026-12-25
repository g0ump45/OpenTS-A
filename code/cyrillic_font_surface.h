// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "cyrillic_font.h"
#include "surface.h"

namespace CyrillicFont
{
	inline void Draw_To_Surface(Glyph const & glyph, Surface & surface, Rect const & clip, Point2D const & point, int height, int color)
	{
		int width = Scaled_Width(glyph, height);
		Rect visible = Intersect(Intersect(Rect(point, width, height), clip), surface.Get_Rect());
		if (!visible.Is_Valid()) return;

		int pixel_size = surface.Bytes_Per_Pixel();
		if (pixel_size != 1 && pixel_size != 2) return;

		auto * pixels = static_cast<unsigned char *>(surface.Lock());
		if (!pixels) return;
		auto stride = surface.Stride();
		Draw(glyph, width, height, [&](int x, int y) {
			x += point.X;
			y += point.Y;
			if (!visible.Is_Point_Within(Point2D(x, y))) return;
			auto * pixel = pixels + y * stride + x * pixel_size;
			if (pixel_size == 2) {
				*reinterpret_cast<unsigned short *>(pixel) = static_cast<unsigned short>(color);
			} else {
				*pixel = static_cast<unsigned char>(color);
			}
		});
		surface.Unlock();
	}
}
