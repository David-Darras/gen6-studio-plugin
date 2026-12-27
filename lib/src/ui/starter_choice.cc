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

#include "ui/patch/starter_choice.h"
#include "core/address.h"
#include "core/module.h"
#include "overworld/patch/wild/gift_pokemon.h"
#include "pokemon/native/gift_pokemon_data.h"
#include "pokemon/native/species_data.h"
#include "pokemon/patch/shiny.h"

namespace ui {

void StarterChoice::PatchLoad() {
  auto& feat = GetInstance();
  if (!feat.show_real_pokemon) return;
#ifdef GAME_XY
  // The professor of Kalos gives the gifts 0 to 2, then a Pokémon of Kanto: the gifts 3 to 5.
  static constexpr u32 kFirstKantoGift = 3;
  ApplyTable(core::address::kStarterTablePointer, SpeciesId::kChespin, 0);
  ApplyTable(core::address::kKantoStarterTablePointer, SpeciesId::kBulbasaur, kFirstKantoGift);
  feat.is_drawn_ = true;
#else
  for (u32 i = 0; i < kCount; i++) {
    // The gift of the same number gives the Pokémon, so the screen shows the gift. One draw for each
    // screen: the loading takes some frames, and the gift must stay the one of the screen.
    if (!feat.is_drawn_) overworld::GiftPokemon::PrepareStarter(i);
    const auto& gift = pokemon::GiftPokemonData::GetInstance(i);
    Apply((PokeInfo*)(core::address::kStarter + kViewStride * i), gift);
    Apply((PokeInfo*)(core::address::kStarterModel + kModelStride * i), gift);
  }
  feat.is_drawn_ = true;
#endif
}

void StarterChoice::OnShown() { GetInstance().is_drawn_ = false; }

#ifdef GAME_XY
void StarterChoice::ApplyTable(uptr table_pointer, SpeciesId first_species, u32 first_gift) {
  if (!core::Module::CanRead(table_pointer, sizeof(uptr))) return;
  const uptr table = READ32(table_pointer);
  if (!core::Module::CanRead(table, kViewStride * kCount)) return;
  const bool is_drawn = GetInstance().is_drawn_;
  // The first time, the table must have the Pokémon of the game: another value is not the table.
  if (!is_drawn && ((const PokeInfo*)table)->species != first_species) return;
  for (u32 i = 0; i < kCount; i++) {
    if (!is_drawn) overworld::GiftPokemon::PrepareStarter(first_gift + i);
    Apply((PokeInfo*)(table + kViewStride * i),
          pokemon::GiftPokemonData::GetInstance(first_gift + i));
  }
}
#endif

void StarterChoice::Apply(PokeInfo* info, const pokemon::GiftPokemonData& gift) {
  info->species = gift.species;
  info->form = gift.form;
  info->gender = gift.gender == GenderRoll::kFemale ? Gender::kFemale : Gender::kMale;
  if (gift.gender == GenderRoll::kRandom) {
    // A Pokémon without a gender.
    info->gender = pokemon::SpeciesData::GetInstance(gift.species, gift.form).gender_ratio == 255
                       ? Gender::kUnknown
                       : Gender::kMale;
  }
  info->is_shiny = gift.shiny == ShinyRoll::kShiny;
#ifdef GAME_XY
  info->is_egg = false;
#else
  info->is_egg = gift.egg_place != pokemon::GiftPokemonData::kNotAnEgg;
#endif
}

} // namespace ui
