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

namespace battle {

/**
 * @brief Shows the battle backgrounds of Omega Ruby and Alpha Sapphire on the
 * maps that X and Y take from them (X and Y only).
 *
 * Gen6 Studio writes the files when it imports a map, in the folder
 * battle/oras_background: the new pieces of the archive of the backgrounds,
 * pairs.bin (the piece of the game and its new piece) and maps.bin (the maps
 * that use them). While the player is on one of these maps, the game reads the
 * new pieces in place of its own. With no files, nothing changes.
 */
class OrasBackground {
  MAKE_SINGLETON(OrasBackground)

public:
  /// Follows the map of the player. Call it each frame.
  static void Update();

private:
  static constexpr u32 kMaxPieces = 128;

  u32 zone_ = 0xFFFFFFFF;
  u32 count_ = 0;
  u16 pieces_[kMaxPieces] = {};

  void Apply();
  void Remove();
};
} // namespace battle
