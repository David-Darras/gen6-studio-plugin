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

namespace pokemon {
struct GiftPokemonData;
struct PokeInfo;
} // namespace pokemon

namespace ui {

class StarterChoice {
  MAKE_SINGLETON(StarterChoice)

public:
  static constexpr u32 kCount = 3;
  SpeciesId candidates[kCount] = {SpeciesId::kNone, SpeciesId::kNone,
                                SpeciesId::kNone};
  bool is_egg[kCount] = {false, false, false};
  /// true: the screen shows the Pokémon that the game will give (shiny, form, gender and the random
  /// choices are drawn when the screen opens). false: the screen of the game.
  bool show_real_pokemon = false;

  /// Puts the real Pokémon on the screen. The game calls it for each frame of the loading.
  static void PatchLoad();
  /// The screen is loaded: the next loading draws the random choices again.
  static void OnShown();

private:
  bool is_drawn_ = false; ///< true: the random choices of this screen are drawn.

  static constexpr u32 kViewStride = 0x54;
  static constexpr u32 kModelStride = 0x170;

#ifdef GAME_XY
  /// Changes one table of the screen: `table_pointer` holds its place, `first_species` is the first
  /// Pokémon of the game in it and `first_gift` is the gift of this Pokémon. Returns false when the table is not there yet.
  static bool ApplyTable(uptr table_pointer, SpeciesId first_species, u32 first_gift);
#endif
  static void Apply(PokeInfo* info, const pokemon::GiftPokemonData& gift);
};

} // namespace ui
