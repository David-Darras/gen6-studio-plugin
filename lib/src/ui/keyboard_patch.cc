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
 * @file keyboard_patch.cc
 * @brief More characters on the name keyboard of the game.
 *
 * The declarations are in ui/patch/keyboard_patch.h.
 */

#include "ui/patch/keyboard_patch.h"
#include <cstring>
#include "ui/log.h"
#include "core/hook.h"
#include "core/text/text_tags.h"
#include "core/utils.h"
#include "system/native/controller.h"
#include "system/native/font_manager.h"
#include "system/native/graphics.h"
#include "core/address.h"
#include "system/address.h"
#include "ui/address.h"

namespace ui {

namespace {
core::Hook<void(uptr, u32, bool, u32)> update_keys_hook;

/// The name of the class of the keyboard process, in the type information of
/// the module.
constexpr char kKeyboardClassName[] = "N3app8strinput4ProcE";

/// The modules of the game are in this part of the memory.
constexpr uptr kModuleMemoryStart = 0x00600000;
constexpr uptr kModuleMemoryEnd = 0x00900000;

// Returns true when the process can read `size` bytes at `address`.
bool CanRead(uptr address, u32 size) {
  if (address < kModuleMemoryStart || address + size > kModuleMemoryEnd) {
    return false;
  }
  MemInfo info;
  PageInfo page;
  if (R_FAILED(svcQueryMemory(&info, &page, address))) return false;
  if ((info.perm & MEMPERM_READ) == 0) return false;
  return address + size <= info.base_addr + info.size;
}

// Returns true when the vtable belongs to the class of the keyboard. The type
// information is just before the first function of the vtable.
bool HasKeyboardClassName(uptr vtable) {
  if ((vtable & 3) != 0 || !CanRead(vtable - 4, 4)) return false;
  const uptr type_info = *reinterpret_cast<const u32*>(vtable - 4);
  if ((type_info & 3) != 0 || !CanRead(type_info, 8)) return false;
  const uptr name = *reinterpret_cast<const u32*>(type_info + 4);
  if (!CanRead(name, sizeof(kKeyboardClassName))) return false;
  return memcmp(reinterpret_cast<const char*>(name), kKeyboardClassName,
                sizeof(kKeyboardClassName)) == 0;
}

// Returns true when the keyboard offers the character: a letter of the font
// or an effect of the plugin (a color, a size, a repeat).
bool IsKeyCharacter(u16 c) {
  return sys::FontManager::IsPrintable(c) || core::text_tags::IsOffered(c);
}

// Gives the number of pages for a number of keys on a page.
u32 CountPages(u32 key_count) {
  static u32 cached_key_count = 0;
  static u32 cached_pages = 0;
  if (key_count == 0) return 1;
  if (key_count != cached_key_count) {
    u32 characters = 0;
    for (u32 c = 0; c <= 0xFFFF; c++) {
      if (IsKeyCharacter(static_cast<u16>(c))) characters++;
    }
    cached_pages = (characters + key_count - 1) / key_count;
    cached_key_count = key_count;
  }
  return cached_pages;
}
} // namespace

u32 KeyboardPatch::module_shift_ = 0;

void KeyboardPatch::Initialize() {
  // The process is 0: no vtable of the usual place enables this hook. Locate()
  // does it, with the real address of the module.
  update_keys_hook.Install(core::address::kKeyboardUpdateKeys, UpdateKeys, 0);
}

bool KeyboardPatch::Locate(uptr vtable) {
  if (vtable == 0) return false;

  bool is_keyboard = HasKeyboardClassName(vtable);
  if (!is_keyboard && vtable == address::kKeyboardVtable) {
    // The type information is not readable: trust the usual place.
    is_keyboard = !CanRead(vtable - 4, 4);
  }
  if (!is_keyboard) return false;

  const u32 shift = vtable - address::kKeyboardVtable;
  if (shift != module_shift_) {
    ui::Log::Print(u"keyboard: module at %08X (usual %08X)",
                   sys::address::kMemoryRegionKeyboard + shift,
                   sys::address::kMemoryRegionKeyboard);
  }
  module_shift_ = shift;
  // The keyboard opens on its first page, as the game draws it.
  auto& self = GetInstance();
  self.page = 0;
  self.first_character = 0;
  update_keys_hook.Relocate(core::address::kKeyboardUpdateKeys + shift);
  update_keys_hook.Enable(true);
  return true;
}

void KeyboardPatch::PatchLoad() {
  if (!GetInstance().is_enabled) return;

  // Disable the word filter of the keyboard. The player can then type all
  // the words and the phone numbers.
  svcInvalidateEntireInstructionCache();
  ARM_MOV(address::kKeyboardWordFilter, 0, 0);
  ARM_RET(address::kKeyboardWordFilterReturn);
  svcFlushProcessDataCache(CUR_PROCESS_HANDLE, address::kKeyboardWordFilter, 4);
  svcFlushProcessDataCache(CUR_PROCESS_HANDLE,
                           address::kKeyboardWordFilterReturn, 4);

  MEMORY_SCOPE(Real(sys::address::kMemoryRegionKeyboard), 0x7000);
  // L refreshes the keyboard.
  ARM_NOP(Real(address::kKeyboardRefreshOnL));
  // R does the same thing as L.
  WRITE32(Real(address::kKeyboardKeyHandlerTable) + 6 * 4,
          READ32(Real(address::kKeyboardKeyHandlerTable) + 4 * 4));
  // The keyboard stays in the same mode.
  ARM_NOP(Real(address::kKeyboardModeSwitch));

  ARM_NOP(Real(address::kKeyboardAnimation1));
  ARM_NOP(Real(address::kKeyboardAnimation2));
  ARM_NOP(Real(address::kKeyboardAnimation3));
  ARM_NOP(Real(address::kKeyboardAnimation4));

  auto& self = GetInstance();
  self.is_opened = true;
  self.page = 0;
  self.first_character = 0;
}

void KeyboardPatch::DrawTop() {
  auto& self = GetInstance();
  if (!self.is_opened) return;

  Color color(0, 0, 0, 1);
  sys::Graphics::SetTextScale(0.6, 0.6);
  sys::Graphics::DrawText(10, 10,
                     core::Utils::FormatString(u"Page: %03d/%d", self.page + 1,
                                         self.max_pages)->GetBuffer(),
                     color);
}

u16 KeyboardPatch::AdvancePrintable(u16 current, u32 count) {
  for (u32 i = 0; i < count; i++) {
    do { current++; } while (!IsKeyCharacter(current));
  }
  return current;
}

u16 KeyboardPatch::RewindPrintable(u16 current, u32 count) {
  for (u32 i = 0; i < count; i++) {
    if (current == 0) break;
    do { current--; } while (current > 0 && !IsKeyCharacter(current));
  }
  return current;
}

void KeyboardPatch::UpdateKeys(uptr self, u32 layout_id, bool is_qwerty,
                          u32 key_count) {
  auto& controller = sys::Controller::GetInstance();
  auto& kb = GetInstance();
  if (!kb.is_enabled) {
    update_keys_hook(self, layout_id, is_qwerty, key_count);
    return;
  }
  kb.max_pages = static_cast<u8>(CountPages(key_count));
  u16& offset = kb.first_character;

  if (controller.IsKeyPressed(Key::kR)) {
    kb.page++;
    if (kb.page >= kb.max_pages) {
      kb.page = 0;
      offset = 0;
    } else {
      offset = AdvancePrintable(offset, key_count);
    }
  } else if (controller.IsKeyPressed(Key::kL)) {
    if (kb.page == 0) {
      kb.page = kb.max_pages - 1;
      offset = AdvancePrintable(0, kb.page * key_count);
    } else {
      kb.page--;
      offset = RewindPrintable(offset, key_count);
    }
  }

  u32* a = (u32*)self;
  u32* b = *(u32**)(self + 100);

  u32 d = a[20];
  if (is_qwerty) {
    d = (a[24] ? 6 : 4) + a[21];
  }

  u32 base_e = *(u32*)(*(u32*)(a[25] + 8) + 4 * d);
  u32 key_index_arg = *(u32*)(b[1] + 24);
  auto calculate_c = reinterpret_cast<u32(*)(u32, u32)>(address::kKeyboardCalculateKeyIndex);

  u32 current_char = offset;
  for (u32 i = 0; i < key_count; i++) {
    while (!IsKeyCharacter(current_char)) {
      current_char++;
    }

    u32 c = calculate_c(key_index_arg, i);
    u32 e = base_e + 2 * c;

    *(u16*)(e + 4) = (u16)current_char;
    current_char++;
  }

  return update_keys_hook(self, layout_id, is_qwerty, key_count);
}

} // namespace ui
