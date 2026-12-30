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

#include "battle/patch/files/oras_background.h"

#include "core/constant/archive_id.h"
#include "core/native/data_manager.h"
#include "core/native/process_manager.h"
#include "core/patch/files/archive.h"
#include "system/native/file.h"

namespace battle {

#ifdef GAME_XY
namespace {
// A list file is a count, then the numbers (16 bits each). Returns the number
// of values that follow the count.
u32 ReadList(const c16* path, u16* values, u32 capacity) {
  sys::File file;
  if (!file.OpenForRead(path)) return 0;
  const s32 size = file.Read(values, capacity * sizeof(u16));
  file.Close();
  return size < 2 ? 0 : static_cast<u32>(size) / sizeof(u16) - 1;
}
}  // namespace
#endif

void OrasBackground::Update() {
#ifdef GAME_XY
  if (!core::ProcessManager::IsOverworldActive()) return;
  auto& self = GetInstance();
  const u32 zone = static_cast<u32>(
      core::DataManager::GetInstance().GetPlayerZone());
  if (zone == self.zone_) return;
  self.zone_ = zone;

  static u16 maps[1 + kMaxPieces];
  const u32 count = ReadList(
      GEN6_STUDIO_FOLDER u"/battle/oras_background/maps.bin", maps,
      1 + kMaxPieces);
  bool wanted = false;
  for (u32 i = 0; i < count && !wanted; i++) wanted = maps[1 + i] == zone;
  if (wanted && self.count_ == 0) self.Apply();
  if (!wanted && self.count_ != 0) self.Remove();
#endif
}

void OrasBackground::Apply() {
#ifdef GAME_XY
  // The pairs: the piece of the game, then the new piece.
  static u16 pairs[1 + 2 * kMaxPieces];
  const u32 values = ReadList(
      GEN6_STUDIO_FOLDER u"/battle/oras_background/pairs.bin", pairs,
      1 + 2 * kMaxPieces);
  for (u32 i = 0; i + 1 < values; i += 2) {
    const u16 from = pairs[1 + i];
    const u16 to = pairs[2 + i];
    // A new file that is not on the SD card makes the game wait for ever.
    if (!core::Archive::HasSdFile(core::ArchiveId::kBattleBackground, to)) {
      continue;
    }
    if (core::Archive::ReplaceFile(core::ArchiveId::kBattleBackground,
                                   static_cast<u32>(from),
                                   static_cast<u32>(to))) {
      pieces_[count_++] = from;
    }
  }
#endif
}

void OrasBackground::Remove() {
#ifdef GAME_XY
  for (u32 i = 0; i < count_; i++) {
    core::Archive::RemoveReplacement(core::ArchiveId::kBattleBackground,
                                     pieces_[i]);
  }
  count_ = 0;
#endif
}
} // namespace battle
