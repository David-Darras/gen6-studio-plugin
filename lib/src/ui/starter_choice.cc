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
#include "ui/log.h"

namespace ui {

#ifdef GAME_XY
namespace {
// The table is in the data of the module: the game puts it in its own memory, not next to the code.
bool IsWritable(uptr address, u32 size) {
  if (address == 0 || (address & 3) != 0) return false;
  MemInfo info;
  PageInfo page;
  if (R_FAILED(svcQueryMemory(&info, &page, address))) return false;
  return (info.perm & MEMPERM_WRITE) != 0 && address + size <= info.base_addr + info.size;
}
} // namespace
#endif

void StarterChoice::PatchLoad() {
  auto& feat = GetInstance();
  if (!feat.show_real_pokemon) return;
#ifdef GAME_XY
  // The professor of Kalos gives the gifts 0 to 2, then a Pokémon of Kanto: the gifts 3 to 5.
  static constexpr u32 kFirstKantoGift = 3;
  const bool is_kalos_ready =
      ApplyTable(core::address::kStarterTablePointer, SpeciesId::kChespin, 0);
  const bool is_kanto_ready = ApplyTable(core::address::kKantoStarterTablePointer,
                                         SpeciesId::kBulbasaur, kFirstKantoGift);
  if (is_kalos_ready && is_kanto_ready) feat.is_drawn_ = true;
#else
  for (u32 i = 0; i < kCount; i++) {
    // The gift of the same number gives the Pokémon, so the screen shows the gift. One draw for each
    // screen: the loading takes some frames, and the gift must stay the one of the screen.
    if (!feat.is_drawn_ && !overworld::GiftPokemon::PrepareStarter(i)) return;
    const auto& gift = overworld::GiftPokemon::GetStarter(i);
    Apply((PokeInfo*)(core::address::kStarter + kViewStride * i), gift);
    Apply((PokeInfo*)(core::address::kStarterModel + kModelStride * i), gift);
  }
  feat.is_drawn_ = true;
#endif
}

void StarterChoice::OnShown() { GetInstance().is_drawn_ = false; }

#ifdef GAME_XY
bool StarterChoice::ApplyTable(uptr table_pointer, SpeciesId first_species, u32 first_gift) {
  if (!core::Module::CanRead(table_pointer, sizeof(uptr))) return false;
  const uptr table = READ32(table_pointer);
  if (!IsWritable(table, kViewStride * kCount)) {
    Log::Print(u"starters: the table %08X is not there", table);
    return false;
  }
  const bool is_drawn = GetInstance().is_drawn_;
  // The first time, the table must have the Pokémon of the game: another value is not the table.
  const SpeciesId species = ((const PokeInfo*)table)->species;
  if (!is_drawn && species != first_species) {
    Log::Print(u"starters: the table %08X starts with %u", table, static_cast<u32>(species));
    return false;
  }
  for (u32 i = 0; i < kCount; i++) {
    if (!is_drawn && !overworld::GiftPokemon::PrepareStarter(first_gift + i)) {
      Log::Print(u"starters: the gifts are not known");
      return false;
    }
    const auto& gift = overworld::GiftPokemon::GetStarter(first_gift + i);
    Apply((PokeInfo*)(table + kViewStride * i), gift);
    if (!is_drawn) {
      Log::Print(u"starters: gift %u species %u shiny %u", first_gift + i,
                 static_cast<u32>(gift.species), static_cast<u32>(gift.shiny));
    }
  }
  return true;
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
