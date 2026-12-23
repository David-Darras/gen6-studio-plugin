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

namespace ui {
/// A category of items: a tab of the grid of items.
enum class ItemCategory : u8 {
  kOther, ///< The Items pocket, without a held effect.
  kBall, ///< The Poké Balls.
  kMedicine,
  kHeld, ///< The Items pocket, with an effect when a Pokémon holds it.
  kBerry, ///< The Berries pocket.
  kMachine, ///< The TMs and HMs pocket.
  kKey,
  kCount,
};

/**
 * @brief The category of each item.
 *
 * The data of each item is a file of the game: the index reads a few items
 * in each frame (Step()), the first time that the menu needs it.
 */
class ItemCategories {
public:
  static constexpr u32 kItemCount = 776;

  /// Starts to read the items (one time only).
  static void Request();
  /// Reads the next items. Call it one time for each frame.
  static void Step();
  static bool IsReady();
  static u32 GetProgress();
  /// Returns the category of an item. Call it only when IsReady().
  static ItemCategory Get(u32 item);
  static const c8* GetName(ItemCategory category);
};
} // namespace ui
