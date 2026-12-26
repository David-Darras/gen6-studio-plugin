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

namespace pokemon {

/// Reads sdmc:/gen6-studio/machine/moves.csv and writes its moves in the table
/// of the TMs and HMs. A line is "number,move": the number is 1 to 100 for TM01
/// to TM100, then 101 to 107 for HM01 to HM07. A machine without a line keeps
/// the move of the game. The numbers 108 to 170 are the moves of the four Battle
/// Point tutors, one after the other. Only for ORAS.
struct MachineMoves {
  /// Reads the file one time, at the first call. plugin::DrawFrame() calls it
  /// for each frame.
  static void Update();
  /// Reads the file again, after a change of Gen6 Studio.
  static void Reload();
  static bool IsLoaded();
};
} // namespace pokemon
