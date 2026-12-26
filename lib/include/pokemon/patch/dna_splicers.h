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

/**
 * @brief Lets the DNA Splicers fuse other Pokémon than Kyurem.
 *
 * The file `species/fusions.csv` of Gen6 Studio on the SD card has one line
 * `body,parts,fusion` (three species numbers) for each fusion:
 * - the player uses the item on the Pokémon `body`, then selects the Pokémon
 *   `parts`: `body` becomes the species `fusion`, and `parts` goes in the place
 *   of the save that Kyurem uses,
 * - the player uses the item on the Pokémon `fusion`: it becomes `body` again,
 *   and `parts` comes back in the party.
 * A line that starts with `#` is a comment. Only the normal forms of `body` and
 * `parts` fuse. The save has one place: one fusion exists at a time, with the
 * one of Kyurem.
 *
 * There is no setting: Gen6 Studio writes a line for each fusion that the user
 * adds. Without a line, the item works as in the game.
 */
class DnaSplicers {
public:
  /// The most lines of the file.
  static constexpr u32 kMaxFusions = 384;

  static void Initialize();

  /// Reads the file again. Call it after a change of the file.
  static void Reload();
};

} // namespace pokemon
