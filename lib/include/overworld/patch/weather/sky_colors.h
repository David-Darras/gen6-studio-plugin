/*
 * Copyright (C) 2026  David Darras
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include "common.h"

namespace overworld {
/// The colors of the sky of X and Y. The game takes them from its code; the file
/// sky/colors.bin of the SD card replaces them: for the night, the morning, the
/// day and the evening, the color of the sky then the color of the horizon (24
/// bytes, red green blue). With no file, and when the weather is cloudy, the sky
/// is the one of the game.
class SkyColors {
public:
  /// Reads the file and installs the hooks. Does nothing on ORAS.
  static void Initialize();
};
} // namespace overworld
