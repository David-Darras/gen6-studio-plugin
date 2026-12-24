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

#include "battle/patch/battle_evolution.h"

#include "battle/address.h"
#include "battle/native/controller.h"
#include "battle/native/manager.h"
#include "battle/native/mutation.h"
#include "battle/native/pokemon.h"
#include "battle/patch/battle.h"
#include "battle/patch/dynamax.h"
#include "core/game_function.h"
#include "core/memory.h"
#include "pokemon/address.h"
#include "pokemon/constant/evolution_method.h"
#include "pokemon/constant/item.h"
#include "pokemon/edit_pokemon.h"
#include "pokemon/native/ability_slot.h"
#include "pokemon/native/database.h"
#include "pokemon/native/evolution_table.h"
#include "pokemon/native/runtime_data.h"
#include "savedata/native/pokemon_param.h"
#include "ui/log.h"

namespace battle {

namespace {
constexpr uptr kModelTableOffset = 0x100;
constexpr u32 kModelCount = 6;
constexpr uptr kModelSpeciesOffset = GAME_CONSTANT(0x138, 0x170);
constexpr u32 kEvolutionPlaces = 8;

/// The frames of the glow: to white, white with the new model, and back.
constexpr u32 kFadeInFrames = 20;
constexpr u32 kHoldFrames = 20;
constexpr u32 kFadeOutFrames = 40;
/// The glow stops after this time when the new model never comes.
constexpr u32 kLongestWait = 600;

enum class Step : u8 { kNone, kWaitModel, kHold, kFadeOut };

Step step = Step::kNone;
u32 frames = 0;
u16 next_species = 0;
u16 old_species = 0;
uptr glow_model = 0;
f32 glow = 0.0f;

Pokemon* FindPokemon(bool is_server, u8 uid) {
  const Team& team = Manager::GetTeam(is_server, 0);
  for (u32 i = 0; i < team.count; i++) {
    if (team.pokemon[i] != nullptr && team.pokemon[i]->uid == uid) {
      return team.pokemon[i];
    }
  }
  return nullptr;
}

uptr FindModel(uptr view, u16 species) {
  for (u32 i = 0; i < kModelCount; i++) {
    const uptr model = READ32(view + kModelTableOffset + 4 * i);
    if (model != 0 && READ16(model + kModelSpeciesOffset) == species) {
      return model;
    }
  }
  return 0;
}

/// The place of the evolution that `pokemon` can do now, or kEvolutionPlaces.
u32 FindEvolution(const Pokemon& pokemon, const pokemon::CoreData& data,
                  u16* species) {
  if (static_cast<u16>(pokemon.species) == 810 && pokemon::Utils::GetLevelFromExperience(pokemon.species, pokemon.form, pokemon.experience) >= 40) { *species = 811; return 0; } // TEMPTEST
  core::GameFunction<void(u32, u32, u32, u32)>::Call(
      pokemon::address::kLoadEvolutionTable,
      static_cast<u32>(pokemon.species), static_cast<u32>(pokemon.form), 0, 0);
  const pokemon::EvolutionTable* table =
      pokemon::Database::GetInstance().evolution;
  if (table == nullptr || table->data == nullptr) return kEvolutionPlaces;
  // The two sides of Silcoon and Cascoon.
  const bool is_first_half = (data.id >> 16) % 10 < 5;
  for (u32 i = 0; i < kEvolutionPlaces; i++) {
    const auto& way = table->data->data[i];
    bool can = false;
    switch (way.method) {
      case pokemon::EvolutionMethod::kLevelUp:
      case pokemon::EvolutionMethod::kNinjask: can = true; break;
      case pokemon::EvolutionMethod::kStatAtkGtDef:
        can = pokemon.attack > pokemon.defense;
        break;
      case pokemon::EvolutionMethod::kStatAtkEqDef:
        can = pokemon.attack == pokemon.defense;
        break;
      case pokemon::EvolutionMethod::kStatAtkLtDef:
        can = pokemon.attack < pokemon.defense;
        break;
      case pokemon::EvolutionMethod::kPersonalityEven: can = is_first_half; break;
      case pokemon::EvolutionMethod::kPersonalityOdd: can = !is_first_half; break;
      case pokemon::EvolutionMethod::kMaleOnly:
        can = data.gender == pokemon::Gender::kMale;
        break;
      case pokemon::EvolutionMethod::kFemaleOnly:
        can = data.gender == pokemon::Gender::kFemale;
        break;
      default: break;
    }
    if (can && way.level != 0 && pokemon.level >= way.level) {
      *species = static_cast<u16>(way.species);
      return i;
    }
  }
  return kEvolutionPlaces;
}

} // namespace

/// At the start of an action: the Pokémon that is in front evolves when it can.
void BattleEvolution::React(Controller* controller, UID owner) {
  if (step != Step::kNone || !Battle::GetInstance().evolve_in_battle) return;
  if (controller->GetFrontPosition(owner) == Controller::kPositionCount) return;
  if (Dynamax::IsActive()) return;
  Pokemon* server = FindPokemon(true, owner.value);
  if (server == nullptr || server->hp == 0 || server->core_data == nullptr ||
      server->item == ItemId::kEverstone) {
    return;
  }
  auto* param = reinterpret_cast<savedata::PokemonParam*>(server->core_data);
  if (param->core == nullptr || param->runtime == nullptr) return;
  pokemon::CoreData data = pokemon::ReadPokemon(*param->core);
  // A Pokémon that was changed by a move is not the one of the party.
  if (data.species != server->species) return;
  u16 species = 0;
  const u32 place = FindEvolution(*server, data, &species);
  if (place == kEvolutionPlaces || species == 0) return;

  const u16 before = static_cast<u16>(server->species);
  const u16 old_max = server->max_hp;
  // The server and the screen each have their own copy of the party: both
  // change. The function of the game that makes a Pokémon evolve never returns
  // during a battle, so the data change directly.
  Pokemon* copies[2] = {server, FindPokemon(false, owner.value)};
  for (Pokemon* copy : copies) {
    if (copy == nullptr || copy->core_data == nullptr) continue;
    auto* own = reinterpret_cast<savedata::PokemonParam*>(copy->core_data);
    if (own->core == nullptr || own->runtime == nullptr) continue;
    if (static_cast<u16>(pokemon::ReadPokemon(*own->core).species) == before) {
      pokemon::EditPokemon edit(*own);
      edit->species = static_cast<SpeciesId>(species);
      if (!edit->use_nickname) edit->ResetNickname();
      pokemon::AdjustAbilityToSpecies(*edit);
    }
    // The two copies can be the same battle Pokémon: once is enough.
    if (static_cast<u16>(copy->species) != before) continue;
    const pokemon::CoreData after = pokemon::ReadPokemon(*own->core);
    u16 new_max = old_max;
    {
      // The game encrypts the calculated stats with the data.
      pokemon::EditPokemon read(*own, false);
      new_max = read.GetRuntimeData()->max_hp;
    }
    // The HP that are lost stay lost.
    const s32 hp = static_cast<s32>(copy->hp) + new_max - old_max;
    copy->species = after.species;
    copy->max_hp = new_max;
    copy->hp = static_cast<u16>(hp < 1 ? 1 : hp);
    copy->base_ability = static_cast<u16>(after.ability);
  }
  // The change of form of the game reads the Pokémon again: types, stats, model.
  auto* mutation = static_cast<ChangeFormMutation*>(
      controller->Create(MutationKind::kChangeForm, owner));
  mutation->target_id = owner;
  mutation->form = server->form;
  mutation->message.id = MutationMessageId::kNone;
  // The server does nothing when the form does not change: it must see another
  // one now, so that it rebuilds the Pokémon and tells the screen.
  server->form = static_cast<pokemon::FormId>(static_cast<u8>(server->form) ^ 1);
  controller->Apply(mutation);

  old_species = before;
  next_species = species;
  glow_model = 0;
  glow = 0.0f;
  frames = 0;
  step = Step::kWaitModel;
  ui::Log::Print(u"evolution: %u becomes %u", before, next_species);
}

void BattleEvolution::OnBattleStart() {
  step = Step::kNone;
  glow_model = 0;
  glow = 0.0f;
}

void BattleEvolution::Update(uptr view) {
  if (view == 0 || step == Step::kNone) return;
  frames++;
  switch (step) {
    case Step::kWaitModel: {
      glow = frames < kFadeInFrames
                 ? static_cast<f32>(frames) / kFadeInFrames
                 : 1.0f;
      const uptr next = FindModel(view, next_species);
      if (next != 0) {
        glow_model = next;
        glow = 1.0f;
        frames = 0;
        step = Step::kHold;
      } else {
        glow_model = FindModel(view, old_species);
        if (frames > kLongestWait) OnBattleStart();
      }
      break;
    }
    case Step::kHold:
      glow_model = FindModel(view, next_species);
      if (frames >= kHoldFrames) {
        frames = 0;
        step = Step::kFadeOut;
      }
      break;
    case Step::kFadeOut:
      glow_model = FindModel(view, next_species);
      glow = 1.0f - static_cast<f32>(frames) / kFadeOutFrames;
      if (frames >= kFadeOutFrames) OnBattleStart();
      break;
    default: break;
  }
}

uptr BattleEvolution::GetGlowModel() { return step == Step::kNone ? 0 : glow_model; }

f32 BattleEvolution::GetGlow() { return glow; }

} // namespace battle
