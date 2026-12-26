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

#include "studio/rule_files.h"

#include <cstring>

#include "system/native/file.h"

namespace battle {
namespace studio {

bool LoadIdPart(u32 part, u32 first, u32 last, void (*load)(u32 id)) {
  const u32 start = first + part * kFilesPerPart;
  for (u32 id = start; id < start + kFilesPerPart && id <= last; id++) load(id);
  return start <= last;
}

bool ReadFileId(const c8* name, u32* id) {
  u32 out = 0;
  if (*name < '0' || *name > '9') return false;
  while (*name >= '0' && *name <= '9') {
    out = out * 10 + static_cast<u32>(*name - '0');
    if (out > 10000) return false;
    name++;
  }
  if (std::strcmp(name, ".bin") != 0) return false;
  *id = out;
  return true;
}

void LoadIdList(const c16* path, const c8* signature, u32 bit_size, u32 first,
                u32 last, void (*load)(u32 id)) {
  constexpr u32 kListHeader = 8;
  constexpr u32 kMaxBitSize = 128;
  constexpr u8 kListVersion = 1;
  u8 list[kListHeader + kMaxBitSize] = {};
  if (bit_size > kMaxBitSize) return;
  const u32 list_size = kListHeader + bit_size;
  const u32 size = sys::File::ReadAll(path, list, list_size);
  if (size < list_size || std::memcmp(list, signature, 4) != 0 ||
      list[4] != kListVersion) {
    return;
  }
  for (u32 id = first; id <= last && id < bit_size * 8; id++) {
    if ((list[kListHeader + id / 8] >> (id % 8)) & 1) load(id);
  }
}

} // namespace studio
} // namespace battle
