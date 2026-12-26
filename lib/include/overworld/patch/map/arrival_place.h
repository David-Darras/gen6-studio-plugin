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

#include "core/types.h"
#include "core/math.h"

namespace overworld {

/// Finds the place where the player arrives on a map.
class ArrivalPlace {
public:
  /**
   * @brief Finds the place of a map, in world units.
   *
   * The place is the one that the game uses for Fly. Some maps of ORAS have
   * no real place in their settings: the place is then in front of the first
   * warp of the map.
   * @param map The number of the map.
   * @param out Receives the place. It does not change when there is no place.
   * @return false when the map has no place in the world.
   */
  static bool Find(u32 map, Vec3* out);

#ifndef GAME_XY
private:
  static bool FindFirstWarp(u32 map, Vec3* out);
#endif
};

} // namespace overworld
