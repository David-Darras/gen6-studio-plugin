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
 * @file extra_boxes.h
 * @brief The PC boxes 32 to 248, on the SD card.
 */

#pragma once

#include "common.h"

namespace savedata {

/**
 * @brief Adds boxes after the box 31 of the PC.
 *
 * The screen of the game shows them as its own boxes: L and R go from the box
 * 31 to the box 32, and the list of the boxes shows the 31 boxes around the box
 * on the screen. The save keeps its 31 boxes. The other boxes are in the files
 * `save/banks/<number>.bin` of the folder of Gen6 Studio, 31 boxes in each
 * file. The page Save of Gen6 Studio reads and writes the same files.
 *
 * `save/banks/current` is the number of the file whose boxes are in the save (1
 * without this file). The boxes 32 to 62 are the first file that is not this
 * one, and so on.
 *
 * A change of an extra box stays in memory until the game saves. A player who
 * quits without a save keeps the save and the extra boxes as they were. Before
 * the save, the changes go to `save/banks/changes.bin` with a mark of the save.
 * If the console stops during the save, the next start uses this file when its
 * mark is the one of the save.
 *
 * A file of boxes: the signature "GBNK", the version 1, the size of the boxes,
 * the size of the names (4 bytes each), then the block of the boxes and the
 * block of their names, as in the save.
 */
class ExtraBoxes {
  MAKE_SINGLETON(ExtraBoxes)

public:
  /// The number of boxes with the 31 boxes of the save.
  static constexpr u32 kBoxCount = 248;

  /// The setting: the boxes 32 to 248 are in the PC.
  bool is_enabled = false;

  static void Initialize();

  /// The game loads the PC box screen. The screens of the trades show only the
  /// boxes of the save.
  static void OnScreenLoad();

  /// Returns a mark of the Pokémon and the items of the save in memory.
  static u32 GetSaveMark();
  /// Returns true when `save_object`, a parameter of the functions that read
  /// and write a save file, is the save with the boxes.
  static bool IsBoxSave(uptr save_object);

  /// The game writes its save: keep the changes in a file first.
  static void BeforeSave();
  /// The game wrote its save.
  static void AfterSave(bool is_saved);
  /// The game read its save. `is_changed`: the save in memory is not the same
  /// as before, so the changes of the extra boxes are dropped.
  static void AfterLoad(bool is_changed);
  /// Drops the changes that the game did not save.
  static void Reset();

private:
  static void Update();
};

} // namespace savedata
