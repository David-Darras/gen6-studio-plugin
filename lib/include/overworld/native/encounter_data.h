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

/**
 * @file encounter_data.h
 * @brief The encounter table of a map.
 */

#pragma once

#include "core/game.h"
#include "core/types.h"
#include "overworld/constant/encounter_method.h"
#include "overworld/native/poke_info_on_action.h"

namespace overworld {

/// The wild Pokémon of a map: the rates and the tables of each method.
///
/// X and Y have four tables for the grass (one for each kind of grass), one
/// table for the same Pokémon as the "sp" table of the other games, and no
/// table of the third kind (kYYY). Their structure has 392 bytes. On X and Y,
/// kWalk is the table of the first kind of grass.
struct EncounterData {
#ifdef GAME_XY
  u8 rate[16];

  union {
    PokeInfoOnAction poke_info[94];

    struct {
      PokeInfoOnAction on_walk[12];
      PokeInfoOnAction on_walk_2[12];
      PokeInfoOnAction on_walk_3[12];
      PokeInfoOnAction on_walk_4[12];
      PokeInfoOnAction on_xxx[12];
      PokeInfoOnAction on_surf[5];
      PokeInfoOnAction on_rock_smash[5];
      PokeInfoOnAction on_old_rod[3];
      PokeInfoOnAction on_good_rod[3];
      PokeInfoOnAction on_super_rod[3];
      PokeInfoOnAction on_horde[3 * 5];
    };
  };

  /// Returns the encounter rate of a method. kYYY has no rate in X and Y: it
  /// is a byte of padding that the game never reads.
  INLINE u8& GetRate(EncounterMethod action) {
    return rate[RateIndex(action)];
  }
  INLINE u8 GetRate(EncounterMethod action) const {
    return rate[RateIndex(action)];
  }

 private:
  static INLINE u32 RateIndex(EncounterMethod action) {
    // The place of the rate of each method (the order of the tables is not
    // the order of the methods).
    switch (action) {
      case EncounterMethod::kWalk: return 0;
      case EncounterMethod::kXXX: return 4;
      case EncounterMethod::kSurf: return 5;
      case EncounterMethod::kRockSmash: return 6;
      case EncounterMethod::kOldRod: return 7;
      case EncounterMethod::kGoodRod: return 8;
      case EncounterMethod::kSuperRod: return 9;
      case EncounterMethod::kHorde: return 10;
      default: return 15;
    }
  }

 public:
#else
  u8 rate[14];

  union {
    PokeInfoOnAction poke_info[61];

    struct {
      PokeInfoOnAction on_walk[12];
      PokeInfoOnAction on_xxx[12];
      PokeInfoOnAction on_yyy[3];
      PokeInfoOnAction on_surf[5];
      PokeInfoOnAction on_rock_smash[5];
      PokeInfoOnAction on_old_rod[3];
      PokeInfoOnAction on_good_rod[3];
      PokeInfoOnAction on_super_rod[3];
      PokeInfoOnAction on_horde[3 * 5];
    };
  };

  /// Returns the encounter rate of a method.
  INLINE u8& GetRate(EncounterMethod action) {
    return rate[static_cast<u8>(action)];
  }
  INLINE u8 GetRate(EncounterMethod action) const {
    return rate[static_cast<u8>(action)];
  }
#endif

  INLINE PokeInfoOnAction*
  /// Returns the table of a method and its size. Only kWalk is supported.
  GetPokeInfoTable(EncounterMethod action, u32& count) {
    PokeInfoOnAction* output = nullptr;
    count = 0;
    switch (action) {
      case EncounterMethod::kWalk:
        if (GetRate(EncounterMethod::kWalk) > 0) {
          output = on_walk;
          count = 12;
        }
        break;
    }
    return output;
  }
};

#ifdef GAME_XY
static_assert(sizeof(EncounterData) == 392,
              "EncounterData must match the structure of X and Y");
#endif

} // namespace overworld
