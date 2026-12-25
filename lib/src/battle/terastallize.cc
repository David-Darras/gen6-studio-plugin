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

#include "battle/patch/terastallize.h"

#include "battle/native/base_model.h"
#include "battle/native/controller.h"
#include "battle/native/manager.h"
#include "battle/native/mutation.h"
#include "battle/patch/battle.h"
#include "battle/patch/dynamax.h"
#include "core/memory.h"
#include "core/native/process_manager.h"
#include "pokemon/native/data_accessor.h"
#include "pokemon/edit_pokemon.h"
#include "pokemon/tera_type.h"
#include "renderer/native/h3d_model.h"
#include "renderer/patch/crystal_texture.h"
#include "renderer/patch/lighting.h"
#include "savedata/native/pokemon_param.h"

namespace battle {

namespace {
constexpr uptr kModelTableOffset = 0x100;
constexpr u32 kModelCount = 6;
constexpr uptr kModelSpeciesOffset = GAME_CONSTANT(0x138, 0x170);

bool is_requested = false;
bool is_active = false;
bool is_used = false;
/// The frames of the change of shape: the glow comes, stays, then goes and
/// shows the crystal.
constexpr u32 kRise = 24;
constexpr u32 kTop = 34;
constexpr u32 kEnd = 70;
u32 frames = 0;
u32 waited = 0;
u8 active_uid = 0;
TypeId type = TypeId::kNormal;
uptr model = 0;

Pokemon* FindPokemon(bool is_server, u8 uid) {
  const Team& team = Manager::GetTeam(is_server, 0);
  for (u32 i = 0; i < team.count; i++) {
    if (team.pokemon[i] != nullptr && team.pokemon[i]->uid == uid) return team.pokemon[i];
  }
  return nullptr;
}

bool HasTeraType(const Pokemon& pokemon) {
  return pokemon.type_1 == type && pokemon.type_2 == type;
}

/// The reaction that gives the type. The message of the game shows it.
void ChangeType(Controller* controller, UID owner, bool is_silent) {
  auto* mutation = static_cast<ChangeTypeMutation*>(
      controller->Create(MutationKind::kChangeType, owner));
  mutation->next_types = ToSingleTypeValue(type);
  mutation->target_id = owner;
  mutation->suppress_default_message = is_silent ? 1 : 0;
  mutation->show_failure_message_if_unchanged = 0;
  controller->Apply(mutation);
}
} // namespace

void Terastallize::OnBattleStart() {
  is_requested = false;
  is_active = false;
  is_used = false;
  model = 0;
  renderer::CrystalTexture::Reset();
}

void Terastallize::React(Controller* controller, UID owner) {
  if (!Battle::GetInstance().terastallize) return;
  if (is_active) {
    // A switch or a change of form gives the old types back.
    if (owner.value != active_uid) return;
    const Pokemon* server = FindPokemon(true, owner.value);
    if (server != nullptr && server->hp != 0 && !HasTeraType(*server)) {
      ChangeType(controller, owner, true);
    }
    return;
  }
  if (!is_requested || is_used || Dynamax::IsActive()) return;
  if (controller->GetFrontPosition(owner) == Controller::kPositionCount) return;
  Pokemon* server = FindPokemon(true, owner.value);
  if (server == nullptr || server->hp == 0 || server->core_data == nullptr) return;
  const auto* param = reinterpret_cast<const savedata::PokemonParam*>(server->core_data);
  if (param->core == nullptr) return;
  type = pokemon::GetTeraType(pokemon::ReadPokemon(*param->core));
  is_requested = false;
  is_active = true;
  is_used = true;
  frames = 0;
  waited = 0;
  active_uid = owner.value;
  ChangeType(controller, owner, false);
}

void Terastallize::Update(uptr view) {
  const uptr before = model;
  model = 0;
  if (is_active && view != 0) {
    // The copy of the screen: its HP change when the screen shows them.
    const Pokemon* server = FindPokemon(false, active_uid);
    // A Pokémon that faints loses its Tera Type for the rest of the battle.
    if (server != nullptr && server->hp == 0) is_active = false;
    // The places 0, 2 and 4 are the ones of the side of the player.
    for (u32 i = 0; server != nullptr && server->hp != 0 && i < kModelCount; i += 2) {
      const uptr next = READ32(view + kModelTableOffset + 4 * i);
      if (next != 0 && READ16(next + kModelSpeciesOffset) == static_cast<u16>(server->species)) {
        model = next;
        break;
      }
    }
  }
  if (model != 0) {
    Dynamax::SetSkyColor(0.03f, 0.03f, 0.10f);
    const renderer::H3dModel* h3d = reinterpret_cast<const BaseModel*>(model)->h3d_model;
    // The change of shape starts when the screen shows the new type, with its
    // message. kLate: the screen never showed it.
    constexpr u32 kLate = 300;
    const Pokemon* shown = FindPokemon(false, active_uid);
    if (frames == 0 && waited < kLate && shown != nullptr && !HasTeraType(*shown)) {
      waited++;
      model = 0;
      return;
    }
    if (frames < kEnd) {
      frames++;
    }
    if (h3d != nullptr && IsCrystal()) renderer::CrystalTexture::Apply(h3d, GetColor());
  }
  // The lights of the scene change with it.
  if ((model != 0) != (before != 0)) renderer::Lighting::GetInstance().Apply();
}

f32 Terastallize::GetGlow() {
  if (frames < kRise) return static_cast<f32>(frames) / kRise;
  if (frames < kTop) return 1.0f;
  if (frames < kEnd) return static_cast<f32>(kEnd - frames) / (kEnd - kTop);
  return 0.0f;
}

bool Terastallize::IsCrystal() { return frames >= kRise + 4; }

uptr Terastallize::GetModel() {
  if (model == 0 || !core::ProcessManager::GetInstance().IsCurrentProcess(
                        core::Module::Battle().process_vtable())) {
    return 0;
  }
  return model;
}

Color Terastallize::GetColor() {
  static const f32 kColors[][3] = {
      {0.80f, 0.80f, 0.72f}, {1.00f, 0.30f, 0.20f}, {0.55f, 0.70f, 1.00f},
      {0.75f, 0.30f, 0.90f}, {0.90f, 0.68f, 0.30f}, {0.80f, 0.68f, 0.35f},
      {0.65f, 0.85f, 0.15f}, {0.55f, 0.35f, 0.85f}, {0.65f, 0.75f, 0.85f},
      {1.00f, 0.45f, 0.10f}, {0.20f, 0.55f, 1.00f}, {0.30f, 0.90f, 0.30f},
      {1.00f, 0.90f, 0.15f}, {1.00f, 0.35f, 0.65f}, {0.45f, 0.95f, 1.00f},
      {0.40f, 0.30f, 1.00f}, {0.45f, 0.30f, 0.35f}, {1.00f, 0.60f, 0.85f}};
  const u32 i = static_cast<u32>(type);
  if (i >= sizeof(kColors) / sizeof(kColors[0])) return Color{1.0f, 1.0f, 1.0f, 1.0f};
  return Color{kColors[i][0], kColors[i][1], kColors[i][2], 1.0f};
}

bool Terastallize::CanChoose() {
  return Battle::GetInstance().terastallize && !is_used && !Dynamax::IsActive();
}

bool Terastallize::IsRequested() { return is_requested; }

void Terastallize::SetRequested(bool value) { is_requested = value; }

} // namespace battle
