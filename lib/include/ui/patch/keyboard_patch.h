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
 * @file keyboard_patch.h
 * @brief More characters on the name keyboard of the game.
 */

#pragma once

#include "common.h"

namespace ui {

/// Adds pages of characters to the name keyboard of the game.
class KeyboardPatch {
  MAKE_SINGLETON(KeyboardPatch)

public:
  /// true: L and R turn the pages of all the characters, and the keyboard takes
  /// every word. Off by default: the keyboard is the one of the game.
  bool is_enabled = true;
  bool is_opened = false;
  u8 page = 0;
  /// The first character of the current page. It goes back to 0 each time
  /// that the keyboard opens, like the page.
  u16 first_character = 0;

  /// The number of pages: all the letters of the font, then the effects of
  /// the texts (colors, sizes, repeats). The keyboard calculates it when it
  /// knows the number of keys on a page.
  u8 max_pages = 154;

  static void Initialize();

  /**
   * @brief Finds the keyboard module and where the game loaded it.
   *
   * The game loads the keyboard module at an address that depends on the
   * modules already in memory. The name of the character, of a Pokémon or a
   * message does not give the same address. The process is the keyboard when
   * the name of its class is the one of the keyboard. The module address is
   * the vtable address minus the usual offset.
   *
   * When the process is the keyboard, the function moves the hook and the
   * addresses of PatchLoad() to the real address of the module.
   *
   * @param vtable The vtable of the process that starts.
   * @return true when the process is the keyboard.
   */
  static bool Locate(uptr vtable);

  static void PatchLoad();
  static void DrawTop();

  static void UpdateKeys(uptr self, u32 layout_id, bool is_qwerty,
                         u32 key_count);

private:
  /// The real address of a keyboard module address: the usual address plus the
  /// distance between the usual and the real place of the module.
  static uptr Real(uptr usual) { return usual + module_shift_; }

  static u32 module_shift_; ///< Real place of the module minus the usual place.

  static u16 AdvancePrintable(u16 current, u32 count);
  static u16 RewindPrintable(u16 current, u32 count);
};

} // namespace ui
