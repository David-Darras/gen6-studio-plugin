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

#include "overworld/patch/wild/gift_pokemon.h"
#include "core/module.h"
#include "core/memory.h"
#include "core/hook.h"
#include "pokemon/native/gift_pokemon_data.h"
#include "pokemon/native/species_data.h"
#include "pokemon/patch/shiny.h"
#include "core/utils.h"
#include "overworld/address.h"
#include "pokemon/address.h"
#include <cstring>

namespace overworld {

namespace {
core::Hook<s32(u32*, u32*)> script_add_pokemon_to_team_hook;
} // namespace

void GiftPokemon::Initialize() {
  script_add_pokemon_to_team_hook.Install(
      pokemon::address::kScriptAddPokemonToTeam, ScriptAddPokemonToTeamHook,
      address::kVtable);
}

s32 GiftPokemon::AddPokemonWithoutRandomizer(u32* a1, u32* a2) {
  if (script_add_pokemon_to_team_hook.IsInitialized()) {
    return script_add_pokemon_to_team_hook(a1, a2);
  }
  return core::GameFunction<s32(u32*, u32*)>::Call(
      core::Module::Field().Real(pokemon::address::kScriptAddPokemonToTeam), a1, a2);
}

void GiftPokemon::RandomizeSpecies(u32 idx) {
  auto& entry = pokemon::GiftPokemonData::GetInstance(idx);
  entry.species = core::Utils::GetRandomEnum<SpeciesId>();
  entry.form = FormId::kNormal;
}

namespace {
// The gifts that a choice screen shows. X and Y have two screens: Kalos, then Kanto.
constexpr u32 kStarterCount = GAME_CONSTANT(6, 3);
// The table of the gifts is in the module of the overworld. The game can remove this module while
// the choice screen is open, so the plugin works on copies.
bool is_saved = false;
pokemon::GiftPokemonData saved[kStarterCount]; // What the table says before a draw.
bool is_prepared[kStarterCount] = {};
pokemon::GiftPokemonData prepared[kStarterCount]; // What the last draw gives.

bool IsSame(const pokemon::GiftPokemonData& a, const pokemon::GiftPokemonData& b) {
  return memcmp(&a, &b, sizeof(a)) == 0;
}
} // namespace

bool GiftPokemon::IsStarterPrepared(u32 idx) {
  return idx < kStarterCount && is_prepared[idx];
}

const pokemon::GiftPokemonData& GiftPokemon::GetStarter(u32 idx) { return prepared[idx]; }

void GiftPokemon::UpdateStarters(bool is_enabled) {
  const uptr table = core::Module::Field().Real(pokemon::address::kGiftPokemonTable);
  const u32 size = sizeof(pokemon::GiftPokemonData) * kStarterCount;
  if (!core::Module::CanRead(table, size)) return;
  MEMORY_SCOPE(table, size);
  auto* entries = reinterpret_cast<pokemon::GiftPokemonData*>(table);
  for (u32 i = 0; i < kStarterCount; i++) {
    // The loading takes some frames: the table can have the result of the draw already.
    if (!is_prepared[i] || !IsSame(entries[i], prepared[i])) saved[i] = entries[i];
    if (!is_enabled) is_prepared[i] = false;
    if (is_prepared[i]) entries[i] = prepared[i];
  }
  is_saved = true;
}

bool GiftPokemon::PrepareStarter(u32 idx) {
  if (idx >= kStarterCount || !is_saved) return false;
  pokemon::GiftPokemonData entry = saved[idx];
  if (GetInstance().randomize_species) {
    entry.species = core::Utils::GetRandomEnum<SpeciesId>();
    entry.form = FormId::kNormal;
  }
  if (entry.shiny == ShinyRoll::kRandom) {
    entry.shiny = pokemon::Shiny::Roll() ? ShinyRoll::kShiny : ShinyRoll::kNotShiny;
  }
  if (entry.gender == GenderRoll::kRandom) {
    const u8 ratio = pokemon::SpeciesData::GetInstance(entry.species, entry.form).gender_ratio;
    if (ratio == 0) {
      entry.gender = GenderRoll::kMale;
    } else if (ratio == 254) {
      entry.gender = GenderRoll::kFemale;
    } else if (ratio != 255) {
      entry.gender = core::Utils::GetRandomValue(256) < ratio ? GenderRoll::kFemale
                                                              : GenderRoll::kMale;
    }
  }

  // When the overworld is still loaded, its table must change now: it does not load again. The
  // comparison makes sure that the table is really there.
  const uptr address = core::Module::Field().Real(pokemon::address::kGiftPokemonTable) +
                       sizeof(entry) * idx;
  if (core::Module::CanRead(address, sizeof(entry))) {
    auto& in_table = *reinterpret_cast<pokemon::GiftPokemonData*>(address);
    if (IsSame(in_table, saved[idx]) || (is_prepared[idx] && IsSame(in_table, prepared[idx]))) {
      MEMORY_SCOPE(address, sizeof(entry));
      in_table = entry;
    }
  }
  prepared[idx] = entry;
  is_prepared[idx] = true;
  return true;
}

s32 GiftPokemon::ScriptAddPokemonToTeamHook(u32* a1, u32* a2) {
  // A starter that the screen showed keeps its species.
  if (GetInstance().randomize_species && !IsStarterPrepared(a2[1])) RandomizeSpecies(a2[1]);
  return script_add_pokemon_to_team_hook(a1, a2);
}

} // namespace overworld
