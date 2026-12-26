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

#include "studio/map.h"
#include "core/game.h"

#include "core/native/process_manager.h"
#include "core/utils.h"
#include "core/memory.h"
#include "overworld/address.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include "system/native/file.h"

#include <cstdlib>
#include <cstring>

namespace overworld {

u32 StudioMap::Hash(u32 map) {
  c16 path[64];
  core::Utils::Format(path, GEN6_STUDIO_FOLDER u"/overworld/zone/%lu.bin", map);
  sys::File file;
  file.Open(path, sys::File::kRead);
  if (!file.IsOpen()) return 0;
  // The FNV-1a hash of the bytes of the file.
  u32 hash = 2166136261u;
  static u8 part[4096];
  while (true) {
    const s32 read = file.Read(part, sizeof(part));
    if (read <= 0) break;
    for (s32 i = 0; i < read; i++) hash = (hash ^ part[i]) * 16777619u;
    if (static_cast<u32>(read) < sizeof(part)) break;
  }
  file.Close();
  return hash;
}

namespace {

/// The table of the maps is a file of the archive of the maps (536, or 360 in X
/// and Y), after the files of the maps: one entry of 56 bytes for each map of the game, or for StudioMap::kMaxMaps maps.
constexpr u32 kTableFile = GAME_CONSTANT(360, 536);
constexpr const c16* kTablePath =
    GAME_CONSTANT(GEN6_STUDIO_FOLDER u"/overworld/zone/360.bin",
                  GEN6_STUDIO_FOLDER u"/overworld/zone/536.bin");
/// A map of the game that has the script of most maps.
constexpr u32 kUsualScriptMap = GAME_CONSTANT(1, 0);
/// "cmp r0, #n": the number of files that the game asks of a map block.
constexpr u32 kBlockFileCompare = GAME_CONSTANT(0xE3500006, 0xE3500007);
constexpr u32 kEntrySize = 56;
constexpr u32 kGameTableSize = kTableFile * kEntrySize;
constexpr u32 kLargeTableSize = StudioMap::kMaxMaps * kEntrySize;

} // namespace

u32 StudioMap::TableSize() {
  sys::File file;
  file.Open(GEN6_STUDIO_FOLDER u"/overworld/zone/index.bin", sys::File::kRead);
  if (!file.IsOpen()) return 0;
  u32 count = 0;
  u32 size = 0;
  // File::Read() jumps from the end of the last read: the entries follow the number.
  if (file.Read(&count, sizeof(count)) == sizeof(count) && count <= 4096) {
    // Many entries in one read: the SD card is slow for each read.
    static u32 entries[256][2];
    for (u32 left = count; left > 0;) {
      const u32 wanted = left < SIZE(entries) ? left : SIZE(entries);
      const s32 read = file.Read(entries, wanted * sizeof(entries[0]));
      const u32 complete =
          read > 0 ? static_cast<u32>(read) / sizeof(entries[0]) : 0;
      for (u32 i = 0; i < complete; i++) {
        if (entries[i][0] == kTableFile) size = entries[i][1];
      }
      if (complete < wanted) break;
      left -= wanted;
    }
  }
  file.Close();
  return size == kGameTableSize || size == kLargeTableSize ? size : 0;
}

void StudioMap::PatchMapCount() {
  if (TableSize() != kLargeTableSize) return;
  // The code of the game is read-only: it is writable until the end of the
  // block.
  MEMORY_SCOPE(address::kZoneTableSize, 4);
  WRITE32(address::kZoneTableSize, kLargeTableSize);
  ARM_CMP(address::kZoneNumberCheck1, 5, kMaxMaps);
  ARM_CMP(address::kZoneNumberCheck2, 6, kMaxMaps);
  PatchMapScripts();
}

void StudioMap::PatchMapScripts() {
  static u32 scripts[kMaxMaps];
  const uptr uses[] = {address::kZoneScriptTableRef1,
                       address::kZoneScriptTableRef2};
  const u32* game = reinterpret_cast<const u32*>(address::kZoneScriptTable);
  // A new map gets the script that most maps of the game have.
  for (u32 i = 0; i < kMaxMaps; i++) {
    scripts[i] = game[i < kTableFile ? i : kUsualScriptMap];
  }
  for (const uptr use : uses) {
    if (READ32(use) != address::kZoneScriptTable) continue;
    MEMORY_SCOPE(use, 4);
    WRITE32(use, reinterpret_cast<u32>(scripts));
  }
}

bool StudioMap::LoadMapTable() {
  u8* table = reinterpret_cast<u8*>(READ32(address::ZoneTablePointer()));
  if (table == nullptr) return false;
  const u32 size = TableSize();
  if (size == 0) return true;
  sys::File file;
  file.Open(kTablePath, sys::File::kRead);
  if (!file.IsOpen()) return true;
  u8* buffer = static_cast<u8*>(std::malloc(size));
  if (buffer == nullptr) return true;
  if (file.Read(buffer, size) != static_cast<s32>(size)) {
    std::free(buffer);
  } else if (size == kGameTableSize) {
    std::memcpy(table, buffer, size);
    std::free(buffer);
  } else {
    // The buffer of the game holds the maps of the game only: a larger table
    // stays in its own buffer until the game ends.
    WRITE32(address::ZoneTablePointer(), reinterpret_cast<u32>(buffer));
  }
  return true;
}

u32 StudioMap::ApplyNames(const c8** names, u32 capacity, u32 game_count) {
  static constexpr u32 kMaxNames = 64;
  static constexpr u32 kFileSize = 4096;
  /// The text of the file: the list points into it.
  static c8 text[kFileSize];
  static u32 maps[kMaxNames];
  static const c8* originals[kMaxNames];
  static u32 changed = 0;
  static const c8 kUnused[] = "Unused map";
  // The names of the last read go away first: the file can have changed.
  for (u32 i = 0; i < changed; i++) names[maps[i]] = originals[i];
  for (u32 i = game_count; i < capacity; i++) names[i] = nullptr;
  changed = 0;
  u32 shown = game_count;

  sys::File file;
  file.Open(GEN6_STUDIO_FOLDER u"/overworld/zone/names.csv", sys::File::kRead);
  if (file.IsOpen()) {
    const s32 read = file.Read(text, kFileSize - 1);
    file.Close();
    if (read > 0) {
      text[read] = '\0';
      c8* line = text;
      while (*line != '\0' && changed < kMaxNames) {
        u32 map = 0;
        c8* at = line;
        while (*at >= '0' && *at <= '9') map = map * 10 + (*at++ - '0');
        const bool has_name = at != line && *at == ',';
        c8* name = at + 1;
        while (*at != '\0' && *at != '\n' && *at != '\r') at++;
        while (*at == '\n' || *at == '\r') *at++ = '\0';
        if (has_name && map < capacity && *name != '\0') {
          maps[changed] = map;
          originals[changed] = names[map];
          names[map] = name;
          changed++;
          if (map >= shown) shown = map + 1;
        }
        line = at;
      }
    }
  }
  for (u32 i = game_count; i < shown; i++) {
    if (names[i] == nullptr) names[i] = kUnused;
  }
  return shown;
}

bool StudioMap::HasStudioBlocks() {
  sys::File file;
  file.Open(GEN6_STUDIO_FOLDER u"/overworld/land/index.bin", sys::File::kRead);
  const bool found = file.IsOpen();
  file.Close();
  return found;
}

void StudioMap::PatchBlockCheck() {
  // The comparison, then 5 words later the call. The module can be loaded again,
  // with its check, so the test runs at each frame.
  const uptr check = address::kMapBlockFileCountCheck;
  if (READ32(check - 20) != kBlockFileCompare || (READ32(check) >> 24) != 0xEB) return;
  MEMORY_SCOPE(check, 4);
  ARM_NOP(check);
}

void StudioMap::Update() {
  StudioMap& self = GetInstance();
  // The first frame, not the start of the plugin: the files of the SD card are
  // read here.
  static bool is_patched = false;
  if (!is_patched) {
    is_patched = true;
    PatchMapCount();
    self.has_blocks_ = HasStudioBlocks();
  }
  if (!self.has_table_) self.has_table_ = LoadMapTable();
  // In a battle or a menu, a change waits.
  if (!core::ProcessManager::IsOverworldActive()) return;
  if (self.has_blocks_) PatchBlockCheck();
  MapManager* manager = MapManager::GetInstanceOrNull();
  if (manager == nullptr || manager->GetNextMapId() != MapManager::kNoMap) {
    return;
  }
  const u32 map = manager->GetMapId();
  if (map != self.map_) {
    // The game just loaded this map: it has the file of now.
    self.map_ = map;
    self.hash_ = Hash(map);
    self.is_waiting_ = false;
    return;
  }
  if (!self.is_waiting_) return;
  const Position& position = ModelManager::GetInstance().GetPlayer().world_pos;
  if (!self.has_place_) {
    self.place_x_ = position.coords.x;
    self.place_z_ = position.coords.z;
    self.has_place_ = true;
    return;
  }
  if (position.coords.x == self.place_x_ &&
      position.coords.z == self.place_z_) {
    return;
  }
  self.is_waiting_ = false;
  MapManager::ChangeMap(manager->GetMap(), position, Facing::kUp, true, false);
}

void StudioMap::OnStudioChange() {
  StudioMap& self = GetInstance();
  self.has_blocks_ = HasStudioBlocks();
  if (self.map_ == kNone) return;
  const u32 hash = Hash(self.map_);
  if (hash == self.hash_) return;
  self.hash_ = hash;
  self.is_waiting_ = true;
  self.has_place_ = false;
}

} // namespace overworld
