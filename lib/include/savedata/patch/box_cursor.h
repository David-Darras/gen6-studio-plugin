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
 * @file box_cursor.h
 * @brief L and R show the Pokémon of the PC boxes one after the other.
 */

#pragma once

#include "common.h"

namespace savedata {

/**
 * @brief Changes L and R in the PC box screen: they move the cursor to the
 * next place or the place before, not to another box.
 *
 * After the last place of a row comes the first place of the next row. After
 * the last place of a box comes the first place of the next box. When the
 * cursor is not on a place of the box, R goes to the first place of the box.
 *
 * While the player holds a Pokémon or an item, L and R change the box as in
 * the game. The arrows of the touch screen always change the box, and Left and
 * Right too when the cursor is on the name of the box.
 */
class BoxCursor {
  MAKE_SINGLETON(BoxCursor)

public:
  /// The setting: L and R move the cursor.
  bool is_enabled = false;

  static void Initialize();
};

} // namespace savedata
