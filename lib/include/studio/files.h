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
 * @file files.h
 * @brief Loads the files that Gen6 Studio writes on the SD card.
 *
 * Gen6 Studio is the desktop editor of the game data. It writes each file
 * that the user changes in sdmc:/gen6-studio, and it lists the file in
 * reload.bin. The plugin loads the files after the start, and loads them
 * again while the game runs when reload.bin changes.
 *
 * reload.bin has the signature "SREL" (4 bytes), a counter (4 bytes), the
 * number of paths (4 bytes), then one path of 64 bytes for each written
 * file, filled with zeros. The studio raises the counter after each write.
 * Then come the last changes: the signature "SLST", their number, and for
 * each one the counter at the change (4 bytes) and the changed path (60
 * bytes).
 *
 * The files:
 * - species/data/[species]_[form].bin: the data of one species or of one
 *   form (80 bytes, the layout of pokemon::SpeciesData). The plugin writes
 *   the data over the entry of the table of the species.
 * - species/pokedex_data.bin: the Pokédex data file (the shapes and the
 *   chain of the forms). The game reads it in place of the file of the
 *   archive (see core::Archive::SetPokedexDataFile).
 * - ability/[id].bin: a new ability that the user made in the studio (an id
 *   from 192 to 255). The plugin reads all these files at the first load, then
 *   each file that reload.bin lists. See battle::StudioAbilities.
 * - the table type/types, type/icon/[id].bclim and type/chart.bin: the new types,
 *   the icons and the type chart that the user made. See battle::StudioTypes.
 * - move/data/[id].bin and move/custom/[id].bin: the changed moves of the game
 *   and the new moves. See battle::StudioMoves.
 * - item/data/[id].bin, item/custom/[id].bin and item/custom/[id].bclim: the
 *   changed items and the new items. See battle::StudioItems.
 * - event/[number].bin: an event that the user made on the page Events of the
 *   studio (script number 32100 plus the number). The plugin reads the file
 *   each time that the event starts. See script::StudioEvents.
 * - species/icon/[file].bin, item/icon/[file].bin, species/cry/[file].bin,
 *   species/level_up_moves/[file].bin, species/egg_moves/[file].bin,
 *   species/evolution/[file].bin, species/mega_evolution/[file].bin,
 *   leveling_rate/[file].bin and game_text/[language]/[file].bin: the files
 *   of the game that the user replaced, named by their number in the archive
 *   (the icons 91, the item icons 92, the cries 100, the level-up moves 191,
 *   the egg moves 190, the evolutions 192, the mega evolutions 193, the
 *   experience tables 194, the texts 71 to 78). A folder also has index.bin,
 *   the list of its files (the number of files, then the number and the size
 *   of each). The files have the bytes of the files of the archive. The game
 *   reads them in place of the files of the archive (see core::Archive, the
 *   sets of the small archives). When the counter of reload.bin changes, the
 *   plugin reads the lists again at the next read of each archive (see
 *   core::Archive::ReloadSdLists). The game then takes a changed file the next
 *   time that it loads it. A file that the game keeps in memory changes only
 *   when the game loads it again.
 */

#pragma once

#include "common.h"

namespace core {

/// Loads the files of Gen6 Studio from the SD card, and loads them again
/// when the studio changes them while the game runs.
class StudioFiles {
  MAKE_SINGLETON(StudioFiles)

public:
  /// Watches the folder of Gen6 Studio. Call it once at the start.
  /// Alpha Sapphire only: the other games do nothing.
  static void Load();

  /// true: after a change, a message on the top screen tells what the plugin
  /// read again.
  bool show_change_message = false;

  /// Draws the message of a load or of a change on the top screen.
  /// plugin::DrawFrame() calls it.
  static void DrawTop();

  /// The frames between two looks at the files that Gen6 Studio writes while
  /// the game runs.
  static u32 PollFrames();

private:
  /// The frames that the message of a change stays on the screen.
  static constexpr u32 kMessageFrames = 180;
  /// The most characters of the message.
  static constexpr u32 kMessageSize = 96;

  /// Makes the message: the folders that changed after `counter`.
  void TellChanges(u32 counter);
  /// Reads again the files that the plugin keeps in a table, when they changed
  /// after `counter`.
  static void ReloadTables(u32 counter);
  /// True when a path that begins with `start` changed after `counter`.
  static bool HasChanged(const c8* start, u32 counter);

  /// true after the first look at reload.bin.
  bool has_looked_ = false;
  c16 message_[kMessageSize] = {};
  u32 message_frames_ = 0;
  /// The size of one path in reload.bin.
  static constexpr u32 kPathSize = 64;
  /// The most paths in reload.bin.
  static constexpr u32 kMaxPaths = 256;
  /// See PollFrames().
  static constexpr u32 kEmulatorPollFrames = 30;
  static constexpr u32 kConsolePollFrames = 240;
  /// The value of `first_part_` when the first load does not run.
  static constexpr u32 kNoPart = 0xFFFFFFFF;

  /// Reads the counter of reload.bin. False when there is no right file.
  static bool ReadCounter(u32* counter);
  /// Looks at reload.bin, and loads the files when the counter changed.
  static void Update();
  /// The frames that show the message of the load before the game stops.
  static constexpr u32 kLoadingShownFrames = 2;
  /// The most frames that the load waits for its message: some parts of the
  /// game do not draw.
  static constexpr u32 kLoadingWaitFrames = 30;

  /// Shows the message of the load, then reads all the files in one frame: the
  /// game stops until the end.
  void LoadAll();
  /// Reads the next files of the first load. LoadAll() calls it until all the
  /// files are read.
  void LoadFirstPart();
  /// Loads the files that changed after the counter `since`.
  void LoadChanges(u32 since);
  /// Loads some of the files whose path is in reload.bin. False when nothing is
  /// left.
  static bool LoadListedPart(u32 part);
  /// The number of paths in the reload.bin that was read last.
  static u32 ReadCount();
  /// Tells the game to take the new data.
  static void Finish();
  /// Loads one file from its path in reload.bin.
  static void Apply(const c8* path);
  /// Loads the data of one species or form
  /// ("species/data/[species]_[form].bin").
  static void ApplySpeciesData(const c8* path);
  /// Tells core::Archive the size of the Pokédex data file of the studio.
  static void RefreshPokedexData();

  /// True after the start of the first load.
  bool loaded_ = false;
  /// The load that runs in the first load, and its part.
  u32 first_load_ = 0;
  u32 first_part_ = kNoPart;
  /// The frames that the load waits, and the ones that showed its message.
  u32 loading_frames_ = 0;
  u32 loading_shown_frames_ = 0;
  /// The counter of reload.bin at the last load.
  u32 counter_ = 0;
  /// The counter of reload.bin when the lists of the replaced files were last
  /// forgotten.
  u32 list_counter_ = 0;
};

} // namespace core
