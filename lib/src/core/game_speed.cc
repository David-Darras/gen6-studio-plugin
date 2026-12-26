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

#include "core/patch/game_speed.h"
#include "core/hook.h"
#include "core/module.h"
#include "core/native/event_manager.h"
#include "core/native/game_manager.h"
#include "core/native/process_manager.h"
#include "ui/menu_state.h"
#include "ui/screenshot_mode.h"
#include "core/address.h"

namespace core {

namespace {
core::Hook<s32(uptr)> update_frame_hook;
core::Hook<void(uptr, u32, u32, u32, u32)> start_backup_thread_hook;
} // namespace

void GameSpeed::Initialize() {
  update_frame_hook.Install(address::kUpdateFrame, UpdateFrameHook);
  start_backup_thread_hook.Install(address::kStartBackupThread,
                                   StartBackupThread);
}

void GameSpeed::StartBackupThread(uptr self, u32 a, u32 b, u32 c, u32 d) {
  GetInstance().game_speed = 1;
  start_backup_thread_hook(self, a, b, c, d);
}

// The mode of the frame rate in the game manager (ORAS): the byte 12 is the
// mode that the game asked for (0: 60 frames, 1: 30 frames, 2: nothing), the
// game applies it at the start of the next frame.
static void ForceFrameRate(u8 frame_rate) {
#ifdef GAME_ORAS
  if (frame_rate == 0) return;
  *(u8*)((uptr)&GameManager::GetInstance() + 12) = frame_rate == 2 ? 0 : 1;
#endif
}

// The game looks for the events of the overworld (a trigger on the ground, a
// warp, a trainer, a wild Pokémon) one time for each real frame, before it
// updates the process. It must see the exact frame where a step ends: without
// this check before each extra update, it does not see all the steps.
// Returns true when an event waits for its start.
static bool CheckEvents(ProcessManager& processes) {
  // The place of the function that looks for the events in the table of the
  // functions of a process.
  static constexpr u32 kCheckEventsFunction = 8;
  if (EventManager::GetInstance().GetGameEvent() != nullptr) return false;
  BaseProcess* process = processes.GetCurrentProcess();
  if (process == nullptr ||
      processes.GetMainHandle().state_ != ProcessState::kRunning ||
      !processes.IsCurrentProcess(Module::Field().process_vtable())) {
    return false;
  }
  const uptr* functions = reinterpret_cast<const uptr*>(process->vtable);
  reinterpret_cast<void (*)(BaseProcess*, GameManager*)>(
      functions[kCheckEventsFunction])(process, processes.game_manager_);
  return EventManager::GetInstance().GetGameEvent() != nullptr;
}

s32 GameSpeed::UpdateFrameHook(uptr addr) {
  auto& ctx = GetInstance();
  ctx.frame_count++;

  // The screenshot mode can stop the game.
  if (ui::ScreenshotMode::IsFrozen()) return 1;

  // The game waits while the menu is open (not in walk mode).
  if (ctx.freeze_in_menu) {
    if (ui::MenuState::IsOpened() && !ui::MenuState::IsWalking()) return 1;
  }
  ForceFrameRate(ctx.frame_rate);

  if (ctx.game_speed >= 1) {
    auto& processes = ProcessManager::GetInstance();
    const bool is_main = addr == reinterpret_cast<uptr>(&processes);
    s32 res = update_frame_hook(addr);
    for (s32 i = 1; i < ctx.game_speed; i++) {
      // A new event starts at the next real frame: the player must not walk
      // more before it.
      if (is_main && CheckEvents(processes)) break;
      res = update_frame_hook(addr);
    }
    return res;
  }

  return update_frame_hook(addr);
}

} // namespace core
