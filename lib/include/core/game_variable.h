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
 * @file
 * @brief Gets a variable of the game without its address in the plugin.
 *
 * The code of the game holds the address of each variable that it uses. The
 * plugin reads this word of the code, so the game itself gives the address.
 */

#pragma once

#include "core/memory.h"
#include "core/types.h"

namespace core {

/// Returns the address of a variable: the content of a word of the code of the
/// game, plus a place inside the object. Returns 0 when the word is not known.
INLINE uptr GameVariable(uptr word, u32 offset = 0) {
  return word == 0 ? 0 : READ32(word) + offset;
}

} // namespace core
