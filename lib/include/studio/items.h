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

#pragma once

#include "common.h"

namespace battle {

/// Reads the item files of Gen6 Studio and runs their rules.
class StudioItems {
public:
  static constexpr u32 kFirstId = 900;
  static constexpr u32 kLastId = 995;
  /// The most new items that the studio can add at the same time.
  static constexpr u32 kMaxItems = 96;
  static constexpr u32 kMaxChanges = 64;
  /// The most held items of the game whose code the rules of the studio
  /// replace.
  static constexpr u32 kMaxGameRules = 16;
  static constexpr u32 kMaxBagActions = 6;
  static constexpr u32 kNameSize = 28;
  static constexpr u32 kDescriptionSize = 160;
  static constexpr u32 kMessageSize = 64;

  /// Reads the files `item/custom/900.bin` to `item/custom/995.bin`. Call it
  /// one time after the SD card is ready.
  static void LoadAll();

  /// Reads one file again. `path` is the path in reload.bin, for example
  /// "item/custom/900.bin" or "item/data/30.bin".
  static void Apply(const c8* path);

  /// Takes the texts of the language of the game again when the player changes
  /// the language. Call it often: it is cheap.
  static void RefreshLanguage();
};

} // namespace battle
