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
  /// The most items of the game that the studio can change: all of them.
  static constexpr u32 kMaxChanges = 776;
  /// The most held items of the game whose code the rules of the studio
  /// replace.
  static constexpr u32 kMaxGameRules = 16;
  static constexpr u32 kMaxBagActions = 6;
  static constexpr u32 kNameSize = 28;
  static constexpr u32 kDescriptionSize = 160;
  static constexpr u32 kMessageSize = 64;

  /// Reads the files `item/custom/900.bin` to `item/custom/995.bin`. Each call
  /// reads some of them, so that the game does not stop: call it with the parts
  /// 0, 1, 2... until it returns false.
  static bool LoadPart(u32 part);

  /// Gives the data of the game back to the changed items of the game.
  static void ForgetChanges();

  /// Reads one file again. `path` is the path in reload.bin, for example
  /// "item/custom/900.bin" or "item/data/30.bin".
  static void Apply(const c8* path);

  /// Takes the texts of the language of the game again when the player changes
  /// the language. Call it often: it is cheap.
  static void RefreshLanguage();
};

} // namespace battle
