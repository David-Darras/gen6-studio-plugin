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
struct GiftPokemonData;
} // namespace pokemon

namespace overworld {

class GiftPokemon {
  MAKE_SINGLETON(GiftPokemon)

public:
  bool randomize_species = false; ///< true: each gift Pokémon gets a random species.

  static void Initialize();

  /// Runs the script function that gives a Pokémon, without the randomizer.
  static s32 AddPokemonWithoutRandomizer(u32* a1, u32* a2);

  /**
   * @brief Draws the random parts of a starter, once, and keeps the result for its gift.
   *
   * The species (when `randomize_species` is on), the shininess and the gender are
   * drawn here. UpdateStarters() puts them in the gift data when the overworld loads. The starter selection screen shows this
   * result and the gift gives the same Pokémon: the screen and the battle never differ.
   * Call it one time for each screen: it draws again.
   * @param idx The gift of the starter (0 to 2, and 3 to 5 for the Kanto starters of X and Y).
   * @return false when the overworld was never loaded: the gifts are not known.
   */
  static bool PrepareStarter(u32 idx);

  /// Returns the result of the last draw. Call PrepareStarter() before.
  static const pokemon::GiftPokemonData& GetStarter(u32 idx);

  /// The overworld loads and its table of gifts has the values of the game again: keeps a copy of
  /// the starters and puts the result of the last draw back. `is_enabled` false: forgets the draw.
  static void UpdateStarters(bool is_enabled);

private:
  static void RandomizeSpecies(u32 idx);
  static bool IsStarterPrepared(u32 idx);
  static s32 ScriptAddPokemonToTeamHook(u32* a1, u32* a2);
};

} // namespace overworld
