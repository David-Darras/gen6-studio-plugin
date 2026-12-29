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

/// Reads the tables `hidden_item/items` and `hidden_item/random` of tables.bin,
/// and writes their rows in the tables of the hidden items. A row of items is
/// "number,item,map,tile_x,height,tile_z,respawn_rate,placed" with a number from
/// 1 to 171. A row of random is
/// "number,map,tile_x,height,tile_z,mirage,item1,...,item6" with a number from
/// 1 to 33. An item without a row keeps the values of the game. Only for ORAS.
struct HiddenItemFiles {
  /// Reads the files one time, at the first call. plugin::DrawFrame() calls it
  /// for each frame.
  static void Update();

  /// Reads the files again, after a change of Gen6 Studio.
  static void Reload();
};
} // namespace overworld
