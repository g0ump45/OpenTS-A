// SPDX-License-Identifier: GPL-3.0-or-later

#include "../../code/cyrillic_font.h"

#include <cassert>
#include <vector>

namespace {
	std::vector<unsigned char> Make_Font(bool cyrillic)
	{
		constexpr unsigned slots = 256;
		constexpr unsigned offsets = 20;
		constexpr unsigned widths = offsets + 2 * slots;
		constexpr unsigned heights = widths + slots;
		constexpr unsigned pixels = heights + 2 * slots;
		std::vector<unsigned char> font(pixels, 0);

		auto put_word = [&](unsigned offset, unsigned value) {
			font[offset] = static_cast<unsigned char>(value);
			font[offset + 1] = static_cast<unsigned char>(value >> 8);
		};
		put_word(6, offsets);
		put_word(8, widths);
		put_word(12, heights);

		auto add = [&](unsigned index, std::array<unsigned char, 8> const & bitmap) {
			put_word(offsets + 2 * index, static_cast<unsigned>(font.size()));
			font[widths + index] = 4;
			font[heights + 2 * index + 1] = 4;
			font.insert(font.end(), bitmap.begin(), bitmap.end());
		};

		constexpr std::array<unsigned char, 11> latin{'A','B','E','K','M','H','O','P','C','T','X'};
		constexpr std::array<unsigned char, 11> russian{0xc0,0xc2,0xc5,0xca,0xcc,0xcd,0xce,0xd0,0xd1,0xd2,0xd5};
		constexpr std::array<unsigned char, 8> a{1,1,1,0,1,0,1,1};
		constexpr std::array<unsigned char, 8> b{16,16,16,16,16,16,16,16};
		for (std::size_t i = 0; i < latin.size(); ++i) {
			add(latin[i], a);
			add(russian[i], cyrillic ? a : b);
		}
		return font;
	}
}

int main()
{
	auto localized = Make_Font(true);
	assert(CyrillicFont::Looks_Like_CP1251(localized));
	assert(!CyrillicFont::Looks_Like_CP1251(Make_Font(false)));
	assert(!CyrillicFont::Looks_Like_CP1251({localized.data(), 30}));
	assert(!CyrillicFont::Looks_Like_CP1251({}));

	for (char32_t code = 0x0410; code <= 0x044f; ++code) {
		auto * glyph = CyrillicFont::Find(code);
		assert(glyph);
		int ink = 0;
		int width = CyrillicFont::Scaled_Width(*glyph, 8);
		CyrillicFont::Draw(*glyph, width, 8, [&](int x, int y) {
			assert(x >= 0 && x < width && y >= 0 && y < 8);
			++ink;
		});
		assert(ink > 0);
	}
	for (char32_t code : {0x0401, 0x0451}) {
		auto * glyph = CyrillicFont::Find(code);
		assert(glyph);
		int accent_pixels = 0;
		CyrillicFont::Draw(*glyph, CyrillicFont::Scaled_Width(*glyph, 6), 6, [&](int, int y) {
			if (y == 0) ++accent_pixels;
		});
		assert(accent_pixels > 0);
	}
	assert(CyrillicFont::Find(0x2116));
	assert(!CyrillicFont::Find(U'A'));

	constexpr CyrillicFont::Glyph corners{8, {0x80, 0, 0, 0, 0, 0, 0, 0x01}};
	std::array<bool, 9> reduced{};
	CyrillicFont::Draw(corners, 3, 3, [&](int x, int y) { reduced[3 * y + x] = true; });
	assert((reduced == std::array<bool, 9>{true, false, false, false, false, false, false, false, true}));

	auto * descender = CyrillicFont::Find(0x0429);
	assert(descender);
	std::array<bool, 6> bottom{};
	CyrillicFont::Draw(*descender, 6, 6, [&](int x, int y) {
		if (y == 5) bottom[x] = true;
	});
	assert((bottom == std::array<bool, 6>{false, false, false, false, false, true}));
}
