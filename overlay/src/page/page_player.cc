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

#include "overworld/address.h"
#include "core/module.h"
#include "overworld/constant/action_command.h"
#include "overworld/native/model_manager.h"
#include "core/cheat_code_manager.h"
#include "overworld/patch/player/auto_surf.h"
#include "overworld/patch/player/player_cheats.h"
#include "overworld/patch/player/player_show.h"
#include "overworld/patch/player/run_animation.h"
#include "savedata/native/trainer_status.h"
#include "ui/main_application.h"
#include "ui/page/enum_names.h"
#include "ui/page/page_common.h"
#include "ui/page/pages.h"

namespace ui {
namespace {
const c8* kStepFrames[] = {"1", "2", "3", "4", "5", "6", "7", "8", "12"};
} // namespace

namespace {

using overworld::ActionCommand;
using overworld::PlayerEffect;

struct Motion {
  const c8* name;
  ActionCommand command;
};

// The movements that end by themselves and leave the player free.
constexpr Motion kMotions[] = {
    {"Bow", ActionCommand::kBow},
    {"Hold Out Hands", ActionCommand::kHoldOutHands},
    {"Pull Toward Oneself", ActionCommand::kPullTowardOneself},
    {"Put In Bag", ActionCommand::kPutInBag},
    {"Take Out Of Bag", ActionCommand::kTakeOutBag},
    {"Talk Gesture", ActionCommand::kTalkGesture},
    {"Get Item", ActionCommand::kGetItem},
    {"Angry", ActionCommand::kAngry},
    {"Happy", ActionCommand::kHappy},
    {"Sad", ActionCommand::kSad},
    {"Surprised", ActionCommand::kSurprised},
    {"Pose", ActionCommand::kPose},
    {"Jump In Place", ActionCommand::kJumpInPlace16Frames},
    {"Walk In Place", ActionCommand::kWalkInPlace16Frames},
    {"Harvest Berries", ActionCommand::kHarvestBerries},
    {"Put On Devon Scope", ActionCommand::kPutOnDevonScope},
};

// The names follow the order of PlayerEffect.
const c8* kEffectNames[] = {
    "Exclamation Mark",
    "Exclamation Mark With Sound",
    "Question Mark",
    "Question Mark With Sound",
    "Red Orb",
    "Blue Orb",
    "Mega Bangle",
    "Cut",
    "Rock Smash",
    "Wall Smash",
    "Dig",
    "Escape Rope",
    "Teleport",
    "Flash",
    "Waterfall",
};
static_assert(SIZE(kEffectNames) ==
                  static_cast<u32>(PlayerEffect::kCount),
              "one name for each effect");

const c8* motion_names[SIZE(kMotions)];
ActionCommand motion_commands[SIZE(kMotions)];
u32 motion_count = 0;
const c8* effect_names[SIZE(kEffectNames)];
PlayerEffect effects[SIZE(kEffectNames)];
u32 effect_count = 0;

// X and Y do not have the orbs and the Mega Bangle.
bool HasEffect(PlayerEffect effect) {
#ifdef GAME_XY
  return effect != PlayerEffect::kRedOrb && effect != PlayerEffect::kBlueOrb &&
         effect != PlayerEffect::kMegaBangle;
#else
  (void)effect;
  return true;
#endif
}

void BuildShowLists() {
  motion_count = 0;
  for (u32 i = 0; i < SIZE(kMotions); i++) {
    if (overworld::GameValue(kMotions[i].command) ==
        static_cast<u32>(overworld::kUnavailableAction)) {
      continue;
    }
    motion_names[motion_count] = kMotions[i].name;
    motion_commands[motion_count++] = kMotions[i].command;
  }
  effect_count = 0;
  for (u32 i = 0; i < SIZE(kEffectNames); i++) {
    const auto effect = static_cast<PlayerEffect>(i);
    if (!HasEffect(effect)) continue;
    effect_names[effect_count] = kEffectNames[i];
    effects[effect_count++] = effect;
  }
}
u32 selected_motion = 0;
u32 selected_effect = 0;

void PlaySelectedMotion(void*) {
  overworld::PlayerShow::PlayMotion(motion_commands[selected_motion]);
}

void PlaySelectedEffect(void*) {
  overworld::PlayerShow::PlayEffect(effects[selected_effect]);
}

#ifdef GAME_XY
// Takes off the hat and its accessory: a field with 0 has no piece of clothing.
// The two characters do not use the same bits.
void TakeOffHat(void*) {
  auto& status = savedata::TrainerStatus::GetInstance();
  auto* style = reinterpret_cast<u32*>(status.style);
  if (status.gender == pokemon::Gender::kFemale) {
    style[0] &= ~(0x3Fu << 11); // The hat.
    style[2] &= ~(0x1Fu << 5);  // The accessory of the hat.
  } else {
    style[0] &= ~(0x1Fu << 11);
    style[1] &= ~(0xFu << 23);
  }
}
#endif
} // namespace

namespace {
using overworld::Model;
using overworld::ModelManager;

// Returns the entry of the list of the models that describes the model of a
// character, or kMaxModels. Two characters with the same code share it.
u32 FindResource(Model& model) {
  auto& manager = ModelManager::GetInstance();
  const u16 code = model.GetModelResource().code;
  for (u32 i = 0; i < ModelManager::kMaxModels; i++) {
    if (manager.GetResource(i).code == code) return i;
  }
  return ModelManager::kMaxModels;
}

#ifdef GAME_XY
Model* skin_model = nullptr; ///< The character that AddModelEntries() shows.

// The draw code reads the copy of the model resource of the character, not the
// list. Copy the change into the list too, then load the map again.
void ApplyModel(void*) {
  auto& manager = ModelManager::GetInstance();
  Model& model = *skin_model;
  auto& own = model.GetModelResource();
  // Only Serena and Calem have the parts of the clothes: another model with the
  // outfit is drawn wrong.
  own.uses_outfit = own.model_id == overworld::ModelId::kSerena ||
                    own.model_id == overworld::ModelId::kCalem;
  const u32 resource_index = FindResource(model);
  if (resource_index < ModelManager::kMaxModels) {
    auto& resource = manager.GetResource(resource_index);
    resource.model_id = own.model_id;
    resource.uses_outfit = own.uses_outfit;
  }
  RefreshMap(nullptr);
}
#endif
} // namespace

/// Adds the model entries of a character.
static void AddModelEntries(MainApplication& app, overworld::Model& model) {
#ifdef GAME_XY
  skin_model = &model;
  auto& own_resource = model.GetModelResource();
  app.Add("Model", own_resource.model_id)
     .WithArray(kModelNames, SIZE(kModelNames))
     .Add("Apply Model", ApplyModel)
     .WithDescription("Loads the map again. Every character with the same "
                      "model code changes.");
#else
  auto& manager = ModelManager::GetInstance();
  const u32 resource_index = FindResource(model);
  if (resource_index < ModelManager::kMaxModels) {
    app.Add("Model", manager.GetResource(resource_index).model_id)
       .WithArray(kModelNames, SIZE(kModelNames))
       .Add("Apply Model", RefreshMap)
       .WithDescription("Loads the map again. Every character with the same "
                        "model code changes.");
  }
#endif
}

void LoadPlayerPage(MainApplication& app, void* args) {
  if (app.CheckProcess(core::Module::Field().process_vtable())) return;

  app.AddSection("Skin");
  AddModelEntries(app, overworld::ModelManager::GetInstance().GetPlayer());

  auto& cheats = overworld::PlayerCheats::GetInstance();
  (void)cheats;
  app.AddSection("Movement")
     .Add("Noclip", CheatCodeId::kNoclip)
     .WithDescription("Fly through walls. D-pad moves, R up, L down, "
                      "L + R let go: back to the ground.")
     .Add("No Collision", cheats.no_collision)
     .Add("Walk Frames Per Tile", cheats.walk_frames)
     .WithArray(kStepFrames, SIZE(kStepFrames))
     .Add("Run Frames Per Tile", cheats.run_frames)
     .WithArray(kStepFrames, SIZE(kStepFrames))
     .Add("Auto Surf", overworld::AutoSurf::GetInstance().is_enabled)
     .WithDescription("Surf starts when you walk into water.");
#ifdef GAME_ORAS
  app.Add("Run Animation For Everyone",
          overworld::RunAnimation::GetInstance().enabled)
     .WithDescription("A character without a run animation walks faster.");
#endif

#ifdef GAME_XY
  app.AddSection("Outfit")
     .Add("Take Off Hat", TakeOffHat)
     .WithDescription("Enter a building or change the map to see it. "
                      "Save the game to keep it.");
#endif

  BuildShowLists();
  app.AddSection("Motion")
     .Add("Motion", selected_motion)
     .WithArray(motion_names, motion_count)
     .Add("Play Motion", PlaySelectedMotion)
     .WithDescription("Closes the menu and plays the motion on the player.")
     .AddSection("Effect")
     .Add("Effect", selected_effect)
     .WithArray(effect_names, effect_count)
     .Add("Play Effect", PlaySelectedEffect)
     .WithDescription("Closes the menu and plays the effect on the player. "
                      "The effects of the moves last about 1.5 seconds.");
}
} // namespace ui
