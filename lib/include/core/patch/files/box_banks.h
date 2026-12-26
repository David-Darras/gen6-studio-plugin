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
 * @file box_banks.h
 * @brief Banks of PC boxes: eight sets of 31 boxes, one of them in the save.
 */

#pragma once

#include "common.h"

namespace core {

/**
 * @brief Keeps more PC boxes than the save holds, as files of the SD card.
 *
 * The save holds the bank in use. The other banks are the files
 * `save/banks/<number>.bin` of the folder of Gen6 Studio, and
 * `save/banks/current` holds the number of the bank in use. The page Save of
 * Gen6 Studio reads and writes the same files.
 *
 * A change of bank puts the boxes that the game holds in `<number>.new` and
 * reads the other bank in the save in memory. The `.bin` files and `current`
 * change only when the game saves: a player who quits without a save keeps
 * the save and the banks as they were.
 *
 * A file: the signature "GBNK", the version 1, the size of the boxes, the
 * size of the names (4 bytes each), then the block of the boxes and the block
 * of their names, as in the save.
 */
class BoxBanks {
  MAKE_SINGLETON(BoxBanks)

public:
  /// The number of banks, with the bank in use.
  static constexpr u32 kBankCount = 8;

  static void Initialize();

  /// Returns the number of the bank in use, from 1.
  static u32 GetCurrent();

  /// Asks to use a bank. The game takes it as soon as the player walks freely
  /// in the world. Returns false when the game uses a save slot, or when the
  /// number is the bank in use.
  static bool Use(u32 bank);

  /// True from a change of bank to the next save of the game.
  static bool IsChanged();

  /// The game saved: the files take the changes.
  static void Commit();

  /// The game read its save: the changes that it did not save are dropped.
  static void Reset();

private:
  static void Update();
  /// Puts the boxes of the game aside and reads a bank in their place.
  static bool Change(u32 bank);
  static void ReadCurrent();

  u32 current_ = 0;
  u32 pending_ = 0;
  bool is_changed_ = false;
};

} // namespace core
