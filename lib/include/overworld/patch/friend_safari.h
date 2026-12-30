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
#include "pokemon/constant/species.h"
#include "pokemon/constant/type.h"

namespace overworld {
/**
 * @brief A made-up friend for the Friend Safari of X and Y, to get a safari
 * with the type and the Pokémon of your choice without a real friend.
 *
 * The game reads the friend list of the console when it opens the safari
 * list. The plugin adds one friend to this list. Its friend code gives the
 * type, and the plugin gives its three Pokémon.
 */
struct FriendSafari {
  MAKE_SINGLETON(FriendSafari)

  /// Adds the made-up friend to the safari list.
  bool is_enabled = false;
  /// The type of the safari of the made-up friend.
  TypeId type = TypeId::kNormal;
  /// Its Pokémon. SpeciesId::kNone keeps the Pokémon that the game selects.
  SpeciesId species[3] = {};

  /// The number of the Vivillon patterns.
  static constexpr u32 kVivillonPatternCount = 20;

  /// Returns the Vivillon pattern of the save: the game selected it from the
  /// place of the console when it made the save. 0 when there is no save.
  static u32 GetVivillonPattern();

  /// The pattern of the wild ones that the user chose. 0: the pattern of the
  /// save. 1 to kVivillonPatternCount: a pattern, the save keeps its own.
  u32 wild_pattern = 0;

  /// Returns the pattern of the wild Scatterbug, Spewpa and Vivillon.
  static u32 GetWildVivillonPattern();
};
} // namespace overworld
