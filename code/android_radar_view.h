// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>

namespace android_radar {

struct View {
	double CellX, CellY;
	int PixelWidth, PixelHeight;
};

struct Bounds {
	int X, Y, Width, Height;

	bool operator==(Bounds const & other) const
	{
		return X == other.X && Y == other.Y && Width == other.Width && Height == other.Height;
	}
};

// View data is expressed in map coordinates and visible world pixels. Each
// peer projects it using its own sidebar bounds and radar scale.
inline Bounds Project_View(View const & view, Bounds const & radar, int radarX, int radarY,
	float scaleX, float scaleY, int tileWidth, int tileHeight)
{
	if (scaleX <= 0 || scaleY <= 0 || tileWidth <= 0 || tileHeight <= 0 ||
		view.PixelWidth <= 0 || view.PixelHeight <= 0 || radar.Width <= 0 || radar.Height <= 0) return {};
	float const tileX = tileWidth / scaleX;
	float const tileY = tileHeight / scaleY;
	int const left = static_cast<int>((view.CellX - view.CellY + radarX) * scaleX + radar.X)
		- static_cast<int>(view.PixelWidth / tileX);
	int const top = static_cast<int>((view.CellX + view.CellY - radarY) * scaleY + radar.Y)
		- static_cast<int>((2 * view.PixelHeight) / tileY * 0.5f);
	int const width = static_cast<int>((2 * view.PixelWidth) / tileX + 1.0f);
	int const height = static_cast<int>((2 * view.PixelHeight) / tileY);
	int const x = std::max(left, radar.X);
	int const y = std::max(top, radar.Y);
	int const right = std::min(left + width, radar.X + radar.Width);
	int const bottom = std::min(top + height, radar.Y + radar.Height);
	if (right <= x || bottom <= y) return {};
	return {x, y, right - x, bottom - y};
}

} // namespace android_radar
