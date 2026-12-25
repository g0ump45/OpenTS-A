// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace CyrillicFont
{
	struct Glyph {
		int Width;
		std::array<std::uint8_t, 8> Rows;
	};

	Glyph const * Find(char32_t code);
	bool Looks_Like_CP1251(std::span<unsigned char const> font);
	std::vector<unsigned char> Compose_Yo(std::span<unsigned char const> font, char32_t code);

	inline int Scaled_Width(Glyph const & glyph, int height)
	{
		return std::max(1, (glyph.Width * height + 4) / 8);
	}

	template<typename DrawPixel>
	void Draw(Glyph const & glyph, int width, int height, DrawPixel draw_pixel)
	{
		// Keep an inked bottom row distinct at small sizes for descenders such as Щ.
		bool keep_descender = height > 1 && height < 8 && glyph.Rows.back() != 0;
		int source_body = keep_descender ? 7 : 8;
		int target_body = keep_descender ? height - 1 : height;
		for (int y = 0; y < height; ++y) {
			// Cover every source pixel when shrinking so thin strokes are retained.
			int begin = y * source_body / target_body;
			int end = y == target_body ? 8 : std::max(begin + 1, (y + 1) * source_body / target_body);
			std::uint8_t row = 0;
			for (int source = begin; source < end; ++source) {
				row |= glyph.Rows[source];
			}
			for (int x = 0; x < width; ++x) {
				int left = x * glyph.Width / width;
				int right = std::max(left + 1, (x + 1) * glyph.Width / width);
				unsigned mask = ((1u << (right - left)) - 1) << (glyph.Width - right);
				if ((row & mask) != 0) draw_pixel(x, y);
			}
		}
	}
}
