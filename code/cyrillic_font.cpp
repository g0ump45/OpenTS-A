// SPDX-License-Identifier: GPL-3.0-or-later

#include "cyrillic_font.h"

namespace CyrillicFont
{
	namespace {
		// Original pixel glyphs for Cyrillic characters missing from a game's font.
		constexpr Glyph Upper[] = {
			{5, {0, 0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0}}, // U+0410
			{5, {0, 0x1f, 0x10, 0x1e, 0x11, 0x11, 0x1e, 0}},
			{5, {0, 0x1e, 0x11, 0x1e, 0x11, 0x11, 0x1e, 0}},
			{5, {0, 0x1f, 0x10, 0x10, 0x10, 0x10, 0x10, 0}},
			{6, {0, 0x0e, 0x0a, 0x0a, 0x12, 0x12, 0x3f, 0x21}},
			{5, {0, 0x1f, 0x10, 0x1e, 0x10, 0x10, 0x1f, 0}},
			{7, {0, 0x49, 0x2a, 0x1c, 0x2a, 0x49, 0x49, 0}},
			{5, {0, 0x0e, 0x11, 0x06, 0x01, 0x11, 0x0e, 0}},
			{5, {0, 0x11, 0x13, 0x15, 0x15, 0x19, 0x11, 0}},
			{5, {0x0a, 0x04, 0x11, 0x13, 0x15, 0x19, 0x11, 0}},
			{5, {0, 0x11, 0x12, 0x1c, 0x14, 0x12, 0x11, 0}},
			{5, {0, 0x07, 0x05, 0x05, 0x09, 0x09, 0x11, 0}},
			{5, {0, 0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0}},
			{5, {0, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11, 0}},
			{5, {0, 0x0e, 0x11, 0x11, 0x11, 0x11, 0x0e, 0}},
			{5, {0, 0x1f, 0x11, 0x11, 0x11, 0x11, 0x11, 0}},
			{5, {0, 0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0}},
			{5, {0, 0x0e, 0x11, 0x10, 0x10, 0x11, 0x0e, 0}},
			{5, {0, 0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0}},
			{5, {0, 0x11, 0x11, 0x0f, 0x01, 0x11, 0x0e, 0}},
			{7, {0, 0x08, 0x3e, 0x49, 0x49, 0x3e, 0x08, 0}},
			{5, {0, 0x11, 0x0a, 0x04, 0x04, 0x0a, 0x11, 0}},
			{6, {0, 0x22, 0x22, 0x22, 0x22, 0x22, 0x3f, 0x01}},
			{5, {0, 0x11, 0x11, 0x11, 0x0f, 0x01, 0x01, 0}},
			{7, {0, 0x49, 0x49, 0x49, 0x49, 0x49, 0x7f, 0}},
			{8, {0, 0x92, 0x92, 0x92, 0x92, 0x92, 0xff, 0x01}},
			{6, {0, 0x30, 0x10, 0x1e, 0x11, 0x11, 0x1e, 0}},
			{7, {0, 0x41, 0x41, 0x79, 0x45, 0x45, 0x79, 0}},
			{5, {0, 0x10, 0x10, 0x1e, 0x11, 0x11, 0x1e, 0}},
			{5, {0, 0x0e, 0x11, 0x07, 0x01, 0x11, 0x0e, 0}},
			{7, {0, 0x4e, 0x51, 0x71, 0x51, 0x51, 0x4e, 0}},
			{5, {0, 0x0f, 0x11, 0x11, 0x0f, 0x09, 0x11, 0}}, // U+042F
		};
		constexpr Glyph Lower[] = {
			{5, {0, 0, 0x0e, 0x01, 0x0f, 0x11, 0x0f, 0}}, // U+0430
			{5, {0x03, 0x0c, 0x10, 0x1e, 0x11, 0x11, 0x0e, 0}},
			{5, {0, 0, 0x1e, 0x11, 0x1e, 0x11, 0x1e, 0}},
			{4, {0, 0, 0x0f, 0x08, 0x08, 0x08, 0x08, 0}},
			{6, {0, 0, 0x0e, 0x0a, 0x12, 0x12, 0x3f, 0x21}},
			{5, {0, 0, 0x0e, 0x11, 0x1f, 0x10, 0x0e, 0}},
			{7, {0, 0, 0x49, 0x2a, 0x1c, 0x2a, 0x49, 0}},
			{5, {0, 0, 0x0e, 0x11, 0x06, 0x11, 0x0e, 0}},
			{5, {0, 0, 0x11, 0x13, 0x15, 0x19, 0x11, 0}},
			{5, {0x0a, 0x04, 0x11, 0x13, 0x15, 0x19, 0x11, 0}},
			{5, {0, 0, 0x11, 0x12, 0x1c, 0x12, 0x11, 0}},
			{5, {0, 0, 0x07, 0x05, 0x05, 0x09, 0x11, 0}},
			{5, {0, 0, 0x11, 0x1b, 0x15, 0x11, 0x11, 0}},
			{5, {0, 0, 0x11, 0x11, 0x1f, 0x11, 0x11, 0}},
			{5, {0, 0, 0x0e, 0x11, 0x11, 0x11, 0x0e, 0}},
			{5, {0, 0, 0x1f, 0x11, 0x11, 0x11, 0x11, 0}},
			{5, {0, 0, 0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10}},
			{5, {0, 0, 0x0e, 0x11, 0x10, 0x11, 0x0e, 0}},
			{5, {0, 0, 0x1f, 0x04, 0x04, 0x04, 0x04, 0}},
			{5, {0, 0, 0x11, 0x11, 0x0f, 0x01, 0x11, 0x0e}},
			{7, {0, 0x08, 0x3e, 0x49, 0x49, 0x3e, 0x08, 0x08}},
			{5, {0, 0, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0}},
			{6, {0, 0, 0x22, 0x22, 0x22, 0x22, 0x3f, 0x01}},
			{5, {0, 0, 0x11, 0x11, 0x0f, 0x01, 0x01, 0}},
			{7, {0, 0, 0x49, 0x49, 0x49, 0x49, 0x7f, 0}},
			{8, {0, 0, 0x92, 0x92, 0x92, 0x92, 0xff, 0x01}},
			{6, {0, 0, 0x30, 0x10, 0x1e, 0x11, 0x1e, 0}},
			{7, {0, 0, 0x41, 0x41, 0x79, 0x45, 0x79, 0}},
			{5, {0, 0, 0x10, 0x10, 0x1e, 0x11, 0x1e, 0}},
			{5, {0, 0, 0x0e, 0x11, 0x07, 0x11, 0x0e, 0}},
			{7, {0, 0, 0x4e, 0x51, 0x71, 0x51, 0x4e, 0}},
			{5, {0, 0, 0x0f, 0x11, 0x0f, 0x09, 0x11, 0}}, // U+044F
		};
		constexpr Glyph Upper_Yo{5, {0x0a, 0, 0x1f, 0x10, 0x1e, 0x10, 0x1f, 0}};
		constexpr Glyph Lower_Yo{5, {0x0a, 0, 0x0e, 0x11, 0x1f, 0x10, 0x0e, 0}};
		constexpr Glyph Numero{8, {0, 0x67, 0x55, 0x4d, 0x47, 0x40, 0x47, 0}};
		static_assert(std::size(Upper) == 32 && std::size(Lower) == 32);

		unsigned Word(std::span<unsigned char const> bytes, std::size_t offset)
		{
			return bytes[offset] | (unsigned(bytes[offset + 1]) << 8);
		}

		struct Mask {
			int Width;
			int Height;
			std::array<std::uint32_t, 32> Rows{};
		};

		struct Bitmap {
			unsigned Width = 0;
			unsigned Top = 0;
			unsigned Height = 0;
			unsigned Stride = 0;
			bool Packed = false;
			std::span<unsigned char const> Pixels;

			unsigned Pixel(unsigned x, unsigned y) const
			{
				unsigned value = Pixels[y * Stride + (Packed ? x / 2 : x)];
				return Packed ? (value >> (4 * (x % 2))) & 0x0f : value;
			}
		};

		Bitmap Read_Bitmap(std::span<unsigned char const> font, unsigned glyph)
		{
			if (font.size() < 14 || glyph >= 256) return {};
			auto offsets = Word(font, 6);
			auto widths = Word(font, 8);
			auto heights = Word(font, 12);
			if (offsets + 2 * glyph + 2 > widths || widths + glyph >= font.size()
				|| heights + 2 * glyph + 2 > font.size()) return {};
			unsigned width = font[widths + glyph];
			unsigned top = font[heights + 2 * glyph];
			unsigned height = font[heights + 2 * glyph + 1];
			unsigned offset = Word(font, offsets + 2 * glyph);
			bool packed = font[2] != 2;
			if (packed && !offset) return {};
			if (!packed) offset += Word(font, 10);
			unsigned stride = packed ? (width + 1) / 2 : width;
			if (!width || !height || width > 32 || height > 32
				|| offset > font.size() || stride * height > font.size() - offset) return {};
			return {width, top, height, stride, packed, font.subspan(offset, stride * height)};
		}

		Mask Font_Mask(std::span<unsigned char const> font, unsigned glyph)
		{
			auto bitmap = Read_Bitmap(font, glyph);
			Mask mask{int(bitmap.Width), int(bitmap.Height)};
			for (unsigned y = 0; y < bitmap.Height; ++y) {
				for (unsigned x = 0; x < bitmap.Width; ++x) {
					if (bitmap.Pixel(x, y)) mask.Rows[y] |= 1u << x;
				}
			}
			return mask;
		}

		bool Has_Two_Dots(Bitmap const & accent)
		{
			int groups = 0;
			bool previous = false;
			for (unsigned x = 0; x < accent.Width; ++x) {
				bool ink = false;
				for (unsigned y = 0; y < accent.Height; ++y) ink |= accent.Pixel(x, y) != 0;
				if (ink && !previous) ++groups;
				previous = ink;
			}
			return groups == 2;
		}

		unsigned Period_Ink(Bitmap const & period)
		{
			for (unsigned y = 0; y < period.Height; ++y) {
				for (unsigned x = 0; x < period.Width; ++x) {
					unsigned ink = period.Pixel(x, y);
				if (ink != 0 && ink != 2 && ink != 3 && ink <= 0x0f) return ink;
				}
			}
			return 1;
		}

		int Similarity(Mask const & first, Mask const & second)
		{
			if (!first.Width || !second.Width) return 0;
			int both = 0;
			int either = 0;
			for (int y = 0; y < 16; ++y) {
				auto row_a = first.Rows[y * first.Height / 16];
				auto row_b = second.Rows[y * second.Height / 16];
				for (int x = 0; x < 16; ++x) {
					bool a = row_a & (1u << (x * first.Width / 16));
					bool b = row_b & (1u << (x * second.Width / 16));
					both += a && b;
					either += a || b;
				}
			}
			return either ? 100 * both / either : 0;
		}
	}

	Glyph const * Find(char32_t code)
	{
		if (code >= 0x0410 && code <= 0x042f) return &Upper[code - 0x0410];
		if (code >= 0x0430 && code <= 0x044f) return &Lower[code - 0x0430];
		if (code == 0x0401) return &Upper_Yo;
		if (code == 0x0451) return &Lower_Yo;
		if (code == 0x2116) return &Numero;
		return nullptr;
	}

	std::vector<unsigned char> Compose_Yo(std::span<unsigned char const> font, char32_t code)
	{
		if (code != U'\u0401' && code != U'\u0451') return {};
		auto body = Read_Bitmap(font, code == U'\u0401' ? 0xc5 : 0xe5);
		if (body.Width < 3 || !body.Height || (!body.Top && body.Height < 2)) return {};
		std::vector<unsigned char> pixels(body.Stride * (body.Top + body.Height));
		auto draw = [&](unsigned x, unsigned y, unsigned color) {
			if (!color || color > 0x0f) return;
			auto & dest = pixels[y * body.Stride + (body.Packed ? x / 2 : x)];
			unsigned shift = body.Packed ? 4 * (x % 2) : 0;
			unsigned mask = (body.Packed ? 0x0f : 0xff) << shift;
			dest = static_cast<unsigned char>((dest & ~mask) | (color << shift));
		};

		// Some localized fonts retain the separate diaeresis from slot A8.
		auto accent = Read_Bitmap(font, 0xa8);
		if (accent.Width <= body.Width && accent.Height <= 3
			&& accent.Top + accent.Height <= body.Top + 1 && Has_Two_Dots(accent)) {
			unsigned left = (body.Width - accent.Width) / 2;
			for (unsigned y = 0; y < accent.Height; ++y) {
				for (unsigned x = 0; x < accent.Width; ++x) draw(left + x, accent.Top + y, accent.Pixel(x, y));
			}
		} else {
			unsigned ink = Period_Ink(Read_Bitmap(font, '.'));
			unsigned x = (body.Width - 1) / 4;
			unsigned row = body.Top >= 2 ? body.Top - 2 : 0;
			draw(x, row, ink);
			draw(body.Width - 1 - x, row, ink);
		}
		for (unsigned y = 0; y < body.Height; ++y) {
			// In tight cells share the first two body rows without moving the baseline.
			unsigned row = std::max(1u, body.Top + y);
			for (unsigned x = 0; x < body.Width; ++x) draw(x, row, body.Pixel(x, y));
		}
		return pixels;
	}

	bool Looks_Like_CP1251(std::span<unsigned char const> font)
	{
		if (font.size() < 14) return false;
		unsigned offsets = Word(font, 6);
		unsigned widths = Word(font, 8);
		unsigned heights = Word(font, 12);
		constexpr unsigned slots = 256;
		if (offsets < 14 || widths != offsets + 2 * slots
			|| widths + slots > font.size() || heights + 2 * slots > font.size()) return false;

		// Similar Latin/Cyrillic letters distinguish the localized 256-slot FNT
		// from a Western 256-slot FNT. Width/count alone cannot identify its layout.
		constexpr std::array<unsigned char, 11> latin{'A','B','E','K','M','H','O','P','C','T','X'};
		constexpr std::array<unsigned char, 11> cyrillic{0xc0,0xc2,0xc5,0xca,0xcc,0xcd,0xce,0xd0,0xd1,0xd2,0xd5};
		int score = 0;
		for (std::size_t index = 0; index < latin.size(); ++index) {
			score += Similarity(Font_Mask(font, latin[index]), Font_Mask(font, cyrillic[index]));
		}
		return score >= 65 * int(latin.size());
	}
}
