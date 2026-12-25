// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

namespace CyrillicFont
{
	struct Glyph {
		int Width;
		std::array<std::uint8_t, 8> Rows;
	};

	Glyph const * Find(char32_t code);
	bool Looks_Like_CP1251(std::span<unsigned char const> font);

	inline int Scaled_Width(Glyph const & glyph, int height)
	{
		return std::max(1, (glyph.Width * height + 4) / 8);
	}

	template<typename DrawPixel>
	void Draw(Glyph const & glyph, int width, int height, DrawPixel draw_pixel)
	{
		for (int y = 0; y < height; ++y) {
			// Cover every source row when reducing size so accents stay visible.
			int begin = y * 8 / height;
			int end = std::max(begin + 1, (y + 1) * 8 / height);
			std::uint8_t row = 0;
			for (int source = begin; source < end; ++source) {
				row |= glyph.Rows[source];
			}
			for (int x = 0; x < width; ++x) {
				int bit = glyph.Width - 1 - x * glyph.Width / width;
				if ((row & (1u << bit)) != 0) draw_pixel(x, y);
			}
		}
	}
}
