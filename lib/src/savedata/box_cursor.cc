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
 * @file box_cursor.cc
 * @brief The implementation of savedata/patch/box_cursor.h.
 */

#include "savedata/patch/box_cursor.h"

#include "core/hook.h"
#include "core/module.h"
#include "savedata/address.h"
#include "system/address.h"

namespace savedata {

namespace {
constexpr u32 kKeyL = 0x100;
constexpr u32 kKeyR = 0x200;
/// The places of a box have the numbers 0 to 29.
constexpr u32 kBoxPlaces = 30;

/// One position of the cursor.
struct Position {
  u32 id;
  u8 neighbours[4];
};

/// The cursor of the screen.
struct Cursor {
  u32 unknown[2];
  const Position* positions;
  u32 unknown2[2];
  u8 at;
  u8 before;
};

/// What the screen shows: its buttons and the positions of its cursor.
struct Layout {
  const void* buttons;
  u32 button_count;
  const Position* positions;
  u32 position_count;
};

/// The part of the screen that reads the buttons.
struct Input {
  u32 unknown[4];
  void* buttons;
  u32 unknown2[2];
  Cursor* cursor;
  u32 unknown3;
  const Layout* layout;
};

static_assert(offsetof(Cursor, at) == 0x14, "position of the cursor");
static_assert(offsetof(Input, buttons) == 0x10, "buttons of the screen");
static_assert(offsetof(Input, cursor) == 0x1C, "cursor of the screen");
static_assert(offsetof(Input, layout) == 0x24, "layout of the screen");

/// The answers of a function that reads the buttons.
struct Answers {
  uptr caller;
  u32 previous_box;
  u32 next_box;
  u32 cursor_moved;
};

constexpr Answers kOrganize = {address::kBoxScreenOrganizeReturn, 11, 13, 15};
constexpr Answers kWithdraw = {address::kBoxScreenWithdrawReturn, 5, 7, 11};
constexpr Answers kItems = {address::kBoxScreenItemsReturn, 9, 11, 13};

core::Hook<u32(Input*)> organize_hook;
core::Hook<u32(Input*)> withdraw_hook;
core::Hook<u32(Input*)> items_hook;

/// L went to the box before: the cursor goes to its last place. The game puts
/// it on the first place when one of the two boxes is the battle box.
bool goes_to_last = false;

/// Puts the cursor on a number. Returns false when the screen does not have it.
bool MoveTo(Input* input, u32 id) {
  const Layout& layout = *input->layout;
  for (u32 i = 0; i < layout.position_count; i++) {
    if (layout.positions[i].id != id) continue;
    input->cursor->before = input->cursor->at;
    input->cursor->at = static_cast<u8>(i);
    return true;
  }
  return false;
}

/// Returns the number of places of the box: 30, or 6 for the battle box.
u32 CountPlaces(const Input* input) {
  u32 count = 0;
  for (u32 i = 0; i < input->layout->position_count; i++) {
    if (input->layout->positions[i].id < kBoxPlaces) count++;
  }
  return count;
}

u32 GetId(const Input* input) {
  return input->cursor->positions[input->cursor->at].id;
}

bool IsRepeated(const Input* input, u32 key) {
  typedef u32 (*Function)(void*, u32, u32);
  return reinterpret_cast<Function>(sys::address::kControllerIsKeyRepeated)(
             input->buttons, key, 0) != 0;
}

/// `caller` is the return address of the hook. The game also calls these
/// functions while the player holds something: L and R stay as in the game.
u32 Read(const core::Hook<u32(Input*)>& hook, Input* input,
         const Answers& answers, uptr caller) {
  if (!BoxCursor::GetInstance().is_enabled ||
      caller != core::Module::Box().Real(answers.caller)) {
    goes_to_last = false;
    return hook(input);
  }
  const u32 count = CountPlaces(input);
  if (goes_to_last) {
    goes_to_last = false;
    if (count != 0 && GetId(input) != count - 1 && MoveTo(input, count - 1)) {
      return answers.cursor_moved;
    }
  }
  const u32 id = GetId(input);
  const u32 answer = hook(input);
  if (count == 0) return answer;
  // Left and Right on the name of the box give the same answers as L and R.
  if (answer == answers.next_box && IsRepeated(input, kKeyR)) {
    const u32 next = id < count ? id + 1 : 0;
    if (next < count && MoveTo(input, next)) return answers.cursor_moved;
    // The game keeps the place of the cursor in the next box.
    MoveTo(input, 0);
  } else if (answer == answers.previous_box && IsRepeated(input, kKeyL)) {
    if (id > 0 && id < count && MoveTo(input, id - 1)) {
      return answers.cursor_moved;
    }
    MoveTo(input, count - 1);
    goes_to_last = true;
  }
  return answer;
}

uptr GetCaller(void* return_address) {
  return reinterpret_cast<uptr>(return_address);
}

u32 OrganizeHook(Input* input) {
  return Read(organize_hook, input, kOrganize,
              GetCaller(__builtin_return_address(0)));
}

u32 WithdrawHook(Input* input) {
  return Read(withdraw_hook, input, kWithdraw,
              GetCaller(__builtin_return_address(0)));
}

u32 ItemsHook(Input* input) {
  return Read(items_hook, input, kItems,
              GetCaller(__builtin_return_address(0)));
}
} // namespace

void BoxCursor::Initialize() {
  organize_hook.Install(address::kBoxScreenReadOrganize, OrganizeHook,
                        address::kBoxScreenVtable);
  withdraw_hook.Install(address::kBoxScreenReadWithdraw, WithdrawHook,
                        address::kBoxScreenVtable);
  items_hook.Install(address::kBoxScreenReadItems, ItemsHook,
                     address::kBoxScreenVtable);
}

} // namespace savedata
