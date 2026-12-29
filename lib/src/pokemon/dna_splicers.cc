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

#include "pokemon/patch/dna_splicers.h"

#include "core/game.h"
#include "core/hook.h"
#include "core/memory.h"
#include "core/text/table.h"
#include "core/utils.h"
#include "pokemon/address.h"
#include "pokemon/constant/species.h"
#include "pokemon/edit_pokemon.h"
#include "savedata/native/fusion.h"
#include "savedata/native/pokemon_param.h"
#include "system/native/file.h"
#include "ui/log.h"

namespace pokemon {

namespace {
using savedata::PokemonParam;

struct FusionEntry {
  u16 body;
  u16 parts;
  u16 fusion;
};

FusionEntry entries[DnaSplicers::kMaxFusions];
u32 entry_count = 0;

// The Bag asks for the species and the form of a Pokémon, then compares them
// with Kyurem, Zekrom and Reshiram. The plugin answers with the species of the
// role that the Pokémon has in a fusion. Only some calls of the Bag get this
// answer: the plugin knows them by the place that they return to.
enum class Call : u8 {
  kOther,
  kCanUse, ///< The Bag tells if the item works on a Pokémon of the list.
  kUse, ///< The player uses the item on a Pokémon.
  kSelectParts, ///< The player selected the second Pokémon.
  kEffect, ///< The Bag selects the visual effect.
  kFuse, ///< The first Pokémon changes: the species of the second one, then
         ///< the new form of the first one.
  kSeparate, ///< The fusion changes: its new form.
};

// The Bag is a module that the game loads at the start of a page of memory. The
// place in the page and the next two instructions tell a call.
struct CallSite {
  Call call;
  u16 page_place;
  u32 next[2];
};

constexpr uptr kModulesStart = 0x00600000;
constexpr uptr kModulesEnd = 0x00900000;
constexpr u32 kPageMask = 0xFFF;

const CallSite kSpeciesCalls[] = {
    {Call::kUse, GAME_CONSTANT(0x6B4, 0x4E8),
     {GAME_CONSTANT(0xE1A08000, 0xE1A09000), 0xE5940058}},
    {Call::kFuse, GAME_CONSTANT(0x588, 0xAD4), {0xE3500FA1, 0xE5960000}},
    {Call::kSelectParts, GAME_CONSTANT(0x120, 0xADC), {0xE3500FA1, 0xE320F000}},
    {Call::kCanUse, GAME_CONSTANT(0x248, 0xC04), {0xE1A04000, 0xE5950058}},
    {Call::kEffect, GAME_CONSTANT(0xF18, 0x808), {0xE1A05000, 0xE1A0000A}},
};

const CallSite kFormCalls[] = {
    {Call::kUse, GAME_CONSTANT(0x6C0, 0x4F4), {0xE1D414BC, 0xE3A0A000}},
    {Call::kCanUse, GAME_CONSTANT(0x254, 0xC10), {0xE2461C01, 0xE25110D2}},
    {Call::kEffect, GAME_CONSTANT(0xF24, 0x814), {0xE2451C01, 0xE25110E7}},
};

const CallSite kChangeFormCalls[] = {
    {Call::kSeparate, GAME_CONSTANT(0x4DC, 0xA8C), {0xE1D610F6, 0xE3A02000}},
    {Call::kFuse, GAME_CONSTANT(0x59C, 0xAE8), {0xE597010C, 0xE5974058}},
};

core::Hook<u32(PokemonParam*)> get_species_hook;
core::Hook<u32(PokemonParam*)> get_form_hook;
core::Hook<void(PokemonParam*, u32)> change_form_hook;

/// The form of Kyurem that a fusion plays: the one with Zekrom.
constexpr u32 kFusedForm = 2;

/// The first Pokémon of the use of the item, and its species.
const PokemonParam* used_pokemon = nullptr;
u16 used_species = 0;
/// What the first Pokémon becomes when it separates (0: it is not a fusion).
u16 separated_species = 0;
/// The species of the second Pokémon.
u16 parts_species = 0;

template <u32 kCount>
Call FindCall(const CallSite (&sites)[kCount], uptr place) {
  if (entry_count == 0 || place < kModulesStart || place >= kModulesEnd) {
    return Call::kOther;
  }
  for (const CallSite& site : sites) {
    if ((place & kPageMask) == site.page_place &&
        READ32(place) == site.next[0] && READ32(place + 4) == site.next[1]) {
      return site.call;
    }
  }
  return Call::kOther;
}

// The species and the form that the data have. The Bag keeps the data of the
// party decrypted: the accessor of the Pokémon knows it.
void ReadStored(PokemonParam* pokemon, u16* species, u8* form) {
  const EditPokemon data(*pokemon, false);
  *species = static_cast<u16>(data->species);
  *form = static_cast<u8>(data->form);
}

// Shaymin and the three genies use other items on the same page: they keep
// their species, or these items would not work.
bool HasOwnItem(u16 species) {
  switch (static_cast<SpeciesId>(species)) {
    case SpeciesId::kShaymin:
    case SpeciesId::kTornadus:
    case SpeciesId::kThundurus:
    case SpeciesId::kLandorus: return true;
    default: return false;
  }
}

bool IsBody(u16 species, u8 form) {
  if (form != 0 || HasOwnItem(species)) return false;
  for (u32 i = 0; i < entry_count; i++) {
    if (entries[i].body == species) return true;
  }
  return false;
}

const FusionEntry* FindFusion(u16 body, u16 parts) {
  for (u32 i = 0; i < entry_count; i++) {
    if (entries[i].body == body && entries[i].parts == parts) {
      return &entries[i];
    }
  }
  return nullptr;
}

// The line of a Pokémon that can separate: the save must have its second
// Pokémon. A Pokémon of the same species that the player caught has none.
const FusionEntry* FindSeparation(u16 species) {
  for (u32 i = 0; i < entry_count; i++) {
    if (entries[i].fusion != species) continue;
    const CoreData stored =
        ReadPokemon(savedata::Fusion::GetInstance().pokemon);
    const u16 parts = static_cast<u16>(stored.species);
    for (; i < entry_count; i++) {
      if (entries[i].fusion == species && entries[i].parts == parts) {
        return &entries[i];
      }
    }
    return nullptr;
  }
  return nullptr;
}

u32 GetSpeciesHook(PokemonParam* pokemon) {
  const Call call =
      FindCall(kSpeciesCalls,
               reinterpret_cast<uptr>(__builtin_return_address(0)));
  if (call == Call::kOther) return get_species_hook(pokemon);
  u16 species = 0;
  u8 form = 0;
  ReadStored(pokemon, &species, &form);
  switch (call) {
    case Call::kUse: {
      const FusionEntry* entry = FindSeparation(species);
      used_pokemon = pokemon;
      used_species = species;
      separated_species = entry != nullptr ? entry->body : 0;
    }
      // fallthrough
    case Call::kCanUse:
    case Call::kEffect:
      if (IsBody(species, form) || FindSeparation(species) != nullptr) {
        return static_cast<u32>(SpeciesId::kKyurem);
      }
      return species;
    case Call::kSelectParts:
      if (pokemon != used_pokemon && form == 0 &&
          FindFusion(used_species, species) != nullptr) {
        return static_cast<u32>(SpeciesId::kZekrom);
      }
      // Zekrom and Reshiram fuse with the real Kyurem only.
      return used_species == static_cast<u16>(SpeciesId::kKyurem) ? species : 0;
    case Call::kFuse:
      parts_species = species;
      return species;
    default: return species;
  }
}

u32 GetFormHook(PokemonParam* pokemon) {
  if (FindCall(kFormCalls,
               reinterpret_cast<uptr>(__builtin_return_address(0))) !=
      Call::kOther) {
    u16 species = 0;
    u8 form = 0;
    ReadStored(pokemon, &species, &form);
    if (FindSeparation(species) != nullptr) return kFusedForm;
    if (IsBody(species, form)) return 0;
  }
  return get_form_hook(pokemon);
}

void ChangeFormHook(PokemonParam* pokemon, u32 form) {
  const Call call =
      FindCall(kChangeFormCalls,
               reinterpret_cast<uptr>(__builtin_return_address(0)));
  if (call != Call::kOther) {
    u16 species = 0;
    u8 stored_form = 0;
    ReadStored(pokemon, &species, &stored_form);
    u16 next = 0;
    if (call == Call::kFuse) {
      const FusionEntry* entry = FindFusion(species, parts_species);
      if (entry != nullptr) next = entry->fusion;
    } else if (pokemon == used_pokemon && species == used_species) {
      // The place of the save is already empty: the use of the item kept the
      // line of the fusion.
      next = separated_species;
    }
    if (next != 0) {
      // The game changes the ability, the name and the stats too.
      core::GameFunction<void(PokemonParam*, u32, u32)>::Call(
          address::kCoreChangeSpecies, pokemon, next, 0);
      return;
    }
  }
  change_form_hook(pokemon, form);
}

} // namespace

void DnaSplicers::Initialize() {
  Reload();
  get_species_hook.Install(address::kCoreDataGetSpecies, GetSpeciesHook);
  get_form_hook.Install(address::kCoreDataGetForm, GetFormHook);
  change_form_hook.Install(address::kCoreChangeForm, ChangeFormHook);
}

void DnaSplicers::Reload() {
  entry_count = 0;
  core::Table rows;
  if (!rows.Open(GEN6_STUDIO_FOLDER u"/tables.bin", "species/fusions")) return;
  for (u32 row = 0; row < rows.GetRows() && entry_count < kMaxFusions; row++) {
    s32 v[3];
    if (!rows.GetRow(row, v, 3) || v[0] < 1 || v[0] > 0xFFFF || v[1] < 1 ||
        v[1] > 0xFFFF || v[2] < 1 || v[2] > 0xFFFF) {
      ui::Log::Print(u"fusions: row %u is not valid", row + 1);
      continue;
    }
    const FusionEntry entry = {static_cast<u16>(v[0]), static_cast<u16>(v[1]),
                               static_cast<u16>(v[2])};
    entries[entry_count++] = entry;
  }
}

} // namespace pokemon
