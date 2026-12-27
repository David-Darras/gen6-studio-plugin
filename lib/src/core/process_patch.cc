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

#include "core/patch/process_patch.h"
#include "battle/patch/battle.h"
#include "core/hook.h"
#include "core/module.h"
#include "core/text/text_tags.h"
#include "overworld/patch/overworld.h"
#include "ui/patch/app_status.h"
#include "ui/patch/keyboard_patch.h"
#include "ui/patch/new_game.h"
#include "ui/patch/starter_choice.h"
#include "ui/patch/title_screen.h"
#include "core/native/process_manager.h"
#include "pokemon/patch/species_table.h"
#include "randomizer/randomizer.h"
#include "savedata/patch/extra_boxes.h"
#include "battle/address.h"
#include "core/address.h"
#include "overworld/address.h"
#include "system/address.h"
#include "ui/address.h"

namespace core {

namespace {
core::Hook<u32(ProcessManager*)> main_process_loop_hook;
} // namespace

void ProcessPatch::Initialize() {
  main_process_loop_hook.Install(sys::address::kMainProcessLoop,
                                 MainProcessLoopHook);
}

u32 ProcessPatch::MainProcessLoopHook(ProcessManager* manager) {
  pokemon::SpeciesTable::Update();
  randomizer::Randomizer::Update();
  manager->Patch(OnLoad, OnUpdate);
  return main_process_loop_hook(manager);
}

void ProcessPatch::OnUpdate(uptr vtable) {
  ui::NewGame::OnProcessUpdate(vtable);
  // An unknown vtable reads 0. A process with an unknown vtable must never
  // match, so the code does not use a switch.
  if (vtable == 0) return;
  if (vtable == ui::address::kAppStatusVtable) {
    ui::AppStatus::PatchUpdate();
  } else if (vtable == core::Module::Battle().process_vtable()) {
    battle::Battle::PatchUpdate();
  } else if (vtable == address::kSelectStarterVtable) {
    ui::StarterChoice::OnShown();
  }
}

void ProcessPatch::OnLoad(uptr vtable) {
  auto& feat = GetInstance();
  feat.on_process_load.Emit(vtable);
  ui::NewGame::OnProcessLoad(vtable);

  // Find the battle, overworld and box modules before the hooks of their processes.
  core::Module::OnProcessLoad(vtable);

  // The keyboard module is not always at the same address: the game loads it
  // where there is room. The keyboard is found by the name of its class.
  const bool is_keyboard = ui::KeyboardPatch::Locate(vtable);
  // The effects of the texts (colors, sizes, repeats) show a mark in the
  // keyboard, so that the player sees what a key does.
  core::text_tags::ShowMarks(is_keyboard);
  if (!is_keyboard) {
    ui::KeyboardPatch::GetInstance().is_opened = false;
  }

  if (vtable == 0) return;
  // The game loaded the code of the process again: write the hooks again.
  HookBase::OnProcessLoad(vtable);
  if (is_keyboard) {
    ui::KeyboardPatch::PatchLoad();
  } else if (vtable == address::kTitleScreenVtable) {
    ui::TitleScreen::PatchLoad();
  } else if (vtable == core::Module::Battle().process_vtable()) {
    battle::Battle::PatchLoad();
  } else if (vtable == core::Module::Field().process_vtable()) {
    overworld::Overworld::PatchLoad();
  } else if (vtable == core::Module::Box().process_vtable()) {
    savedata::ExtraBoxes::OnScreenLoad();
  } else if (vtable == ui::address::kAppStatusVtable) {
    ui::AppStatus::PatchLoad();
  } else if (vtable == address::kSelectStarterVtable) {
    ui::StarterChoice::PatchLoad();
  }
}

} // namespace core
