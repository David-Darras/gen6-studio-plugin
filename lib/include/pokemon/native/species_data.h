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
#include "pokemon/constant/ability.h"
#include "pokemon/constant/pokedex_color.h"
#include "pokemon/constant/egg_group.h"
#include "pokemon/constant/form.h"
#include "pokemon/constant/item.h"
#include "pokemon/constant/leveling_rate.h"
#include "pokemon/constant/type.h"
#include "pokemon/constant/species.h"
#include "pokemon/native/database.h"

namespace pokemon {
/// The data of one species or of one form: base stats, types, abilities, gender ratio...
struct SpeciesData {
  STATIC_INLINE SpeciesData* GetTable() {
    return Database::GetInstance().species;
  }

  STATIC_INLINE SpeciesData& GetInstance(const SpeciesId species,
                                         const FormId form = FormId::kNormal) {
    SpeciesData* table = GetTable();

    const u32 species_index = static_cast<u16>(species);
    const u32 form_index = static_cast<u8>(form);
    u32 index = species_index;
    if (form_index != 0 && table[species_index].form_index != 0
        && form_index < table[species_index].total_form_count) {
      index = table[species_index].form_index + form_index - 1;
    }

    return table[index];
  }

  u8 base_hp;
  u8 base_attack;
  u8 base_defense;
  u8 base_speed;
  u8 base_special_attack;
  u8 base_special_defense;
  TypeId type_1;
  TypeId type_2;
  u8 catch_rate;
  u8 unused_0;
  u16 ev_yield;
  ItemId held_item_50;
  ItemId held_item_5;
  ItemId unused_1;
  u8 gender_ratio;
  u8 hatch_time;
  u8 base_friendship;
  LevelingRate leveling_rate;
  EggGroup egg_group_1;
  EggGroup egg_group_2;
  AbilityId ability[3];
  u8 unused_2;
  u16 form_index;
  u16 form_model_index;
  u8 total_form_count;
  PokedexColor color;
  u16 base_experience;
  /// The height in centimeters.
  u16 height;
  /// The weight in hectograms.
  u16 weight;
  u32 technical_moves[5];
  ///< The TMs and HMs that the species can learn (one bit each).
  u16 unused_4; ///< fake height
  u16 _4;
#ifndef GAME_XY
  u32 _5[4];
#endif
};

static_assert(sizeof(SpeciesData) == GAME_CONSTANT(0x40, 0x50),
              "SpeciesData must match the game's personal data layout");
} // namespace pokemon