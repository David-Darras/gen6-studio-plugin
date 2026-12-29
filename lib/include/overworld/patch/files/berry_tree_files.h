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

/// Reads the table `berry_tree/trees` of tables.bin and writes its rows in the
/// tables of the Berry trees of the game. A row is
/// "number,item,count,map,tile_x,height,tile_z" with a number from 1 to 90.
/// The item and the count are the Berry that grows on the tree when a new game
/// starts. The map, the tile and the height are the place of the tree. A tree
/// without a row keeps the values of the game. Only for ORAS.
struct BerryTreeFiles {
  /// The number of trees that the game puts on the maps.
  static constexpr u32 kCount = 90;

  /// Reads the file one time, at the first call. plugin::DrawFrame() calls it
  /// for each frame.
  static void Update();

  /// Reads the file again, after a change of Gen6 Studio.
  static void Reload();

  /// Writes the places in the table of the overworld. Overworld::PatchLoad()
  /// calls it when the overworld loads: the table does not exist before.
  static void PatchLoad();
};
} // namespace overworld
