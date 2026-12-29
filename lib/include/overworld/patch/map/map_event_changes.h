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
#include "overworld/native/map_event_data.h"

namespace overworld {

/**
 * @brief The changes of the signs, the triggers, the warps and the characters
 * of the maps.
 *
 * Gen6 Studio writes the changes of all the maps in the file
 * `overworld/events.bin` of the folder of the game. The plugin reads this file
 * at start-up. When a map loads, it copies the tables of the game into its own
 * tables (a table of the game cannot grow), then applies the changes.
 *
 * The file has a header of 8 bytes: the signature "MEVT", the version (1) and
 * the number of records. Each record has 72 bytes: see FileRecord.
 *
 * Warning: a script number that the game does not know can freeze the game
 * when the event starts. 65535 means no script: the event does nothing.
 */
class MapEventChanges {
  MAKE_LAZY_SINGLETON(MapEventChanges)
public:
  static constexpr u32 kMaxSigns = 40;
  static constexpr u32 kMaxTriggers = 40;
  static constexpr u32 kMaxWarps = 24;
  /// The changes that the plugin keeps, for all the maps.
  static constexpr u32 kMaxRecords = 64;
  /// The script number of an event that does nothing.
  static constexpr u16 kNoScript = 0xFFFF;

  /// Reads the changes of the SD card.
  static void Initialize();

  /// Called when the game loads the events of a map: takes the tables.
  static void OnMapEventsLoaded(MapEventData* events);

  /// Returns the events of the current map, with the changes, or null.
  static const MapEventData* GetEvents();

  static u32 GetSignCount();
  static const SignEvent* GetSign(u32 index);
  static u32 GetTriggerCount();
  static const TriggerEvent* GetTrigger(u32 index);
  static u32 GetWarpCount();
  static const WarpEvent* GetWarp(u32 index);

private:
  /// The header of the file.
  struct FileHeader {
    u32 signature;
    u16 version;
    u16 count;
  };

  /// One change in the file. The meaning of `fields` depends on `kind`:
  /// - 'S' (sign): x, z, width, depth, height, script, talk side, kind.
  /// - 'T' (trigger): x, z, width, depth, height, script, work, value, when.
  /// - 'W' (warp): x, y, z, width, depth, map, exit, facing, kind.
  /// - 'C' (character): x, z, height, facing, script, movement, kind,
  ///   3 parameters, hide flag, model, trigger x, z, width, depth.
  /// - 'D' (decoration): x, z, height, facing, decoration.
  struct FileRecord {
    u16 map;
    u8 kind;
    u8 is_added;  ///< 1: a new event. 0: a change of the event `index`.
    u16 index;
    u16 unused;
    s32 fields[16];
  };

  enum RecordKind : u8 { kSign, kTrigger, kWarp, kCharacter };

  struct Record {
    bool is_used = false;
    bool is_added = false;
    RecordKind kind = kSign;
    u16 map = 0;
    u16 index = 0;
    SignEvent sign = {};
    TriggerEvent trigger = {};
    WarpEvent warp = {};
    CharacterPlacement character = {};
  };

  static void Load(const FileRecord& source);
  static void LoadDecoration(const FileRecord& source);
  static void CopyCharacterFields(CharacterPlacement& to,
                                  const CharacterPlacement& from);
  void ApplyRecords();
  Record* NewRecord();

  MapEventData* events_ = nullptr;
  u16 map_ = 0;
  u16 sign_count_ = 0;
  u16 trigger_count_ = 0;
  u16 warp_count_ = 0;
  u16 character_count_ = 0;
  u16 shipped_sign_count_ = 0;
  u16 shipped_trigger_count_ = 0;
  u16 shipped_warp_count_ = 0;
  SignEvent signs_[kMaxSigns] = {};
  TriggerEvent triggers_[kMaxTriggers] = {};
  WarpEvent warps_[kMaxWarps] = {};
  // The new characters of the file, and the list of the map with them: the
  // characters of the game, then the new ones.
  CharacterPlacement added_characters_[kMaxCharactersPerMap] = {};
  CharacterPlacement merged_characters_[kMaxCharactersPerMap] = {};
  u16 added_character_count_ = 0;
  // The tables of the previous map: the game still uses them when the player
  // walks to the next map without a loading screen.
  SignEvent frozen_signs_[kMaxSigns] = {};
  TriggerEvent frozen_triggers_[kMaxTriggers] = {};
  WarpEvent frozen_warps_[kMaxWarps] = {};
  Record records_[kMaxRecords];
};

} // namespace overworld
