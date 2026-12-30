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

#include "battle/patch/files/map_background.h"

#include "core/constant/archive_id.h"
#include "core/native/data_manager.h"
#include "core/native/process_manager.h"
#include "core/patch/files/archive.h"
#include "core/utils.h"
#include "system/native/file.h"

namespace battle {

void MapBackground::Update() {
  if (!core::ProcessManager::IsOverworldActive()) return;
  auto& self = GetInstance();
  const u32 zone = static_cast<u32>(
      core::DataManager::GetInstance().GetPlayerZone());
  if (zone == self.zone_) return;
  self.zone_ = zone;
  self.Remove();
  self.Apply(zone);
}

void MapBackground::Apply(u32 zone) {
  c16 path[96];
  core::Utils::Format(path, GEN6_STUDIO_FOLDER u"/battle/map_background/map_%u.bin",
                zone);
  sys::File file;
  if (!file.OpenForRead(path)) return;
  // The number of pairs, then the piece of the game and the new piece.
  static u16 values[1 + 2 * kMaxPieces];
  const s32 size = file.Read(values, sizeof(values));
  file.Close();
  if (size < 2) return;
  const u32 numbers = static_cast<u32>(size) / sizeof(u16) - 1;
  for (u32 i = 0; i + 1 < numbers; i += 2) {
    const u16 from = values[1 + i];
    const u16 to = values[2 + i];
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
}

void MapBackground::Remove() {
  for (u32 i = 0; i < count_; i++) {
    core::Archive::RemoveReplacement(core::ArchiveId::kBattleBackground,
                                     pieces_[i]);
  }
  count_ = 0;
}
} // namespace battle
