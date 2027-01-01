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

#include "core/memory.h"

#include <cstring>

#include "../boot/csvc.h"

namespace core {

namespace {
constexpr u32 kPageSize = 0x1000;
/// A free address of the process: the second view of a page is there.
constexpr u32 kViewAddress = 0x01E80000;
/// One view at a time: the threads of the game and of the plugin write.
LightLock view_lock = 1;

bool IsWritable(uptr address) {
  MemInfo info;
  PageInfo page;
  return R_SUCCEEDED(svcQueryMemory(&info, &page, address)) &&
         (info.perm & MEMPERM_WRITE) != 0;
}

/// Writes in one page through a second view of it. Returns false when the
/// system does not give the view.
bool CopyThroughView(uptr address, const void* data, u32 size) {
  const u32 offset = address & (kPageSize - 1);
  LightLock_Lock(&view_lock);
  const bool is_mapped = R_SUCCEEDED(svcMapProcessMemoryEx(
      CUR_PROCESS_HANDLE, kViewAddress, CUR_PROCESS_HANDLE, address - offset,
      kPageSize, 0));
  if (is_mapped) {
    std::memcpy(reinterpret_cast<void*>(kViewAddress + offset), data, size);
    svcFlushProcessDataCache(CUR_PROCESS_HANDLE, kViewAddress + offset, size);
    svcUnmapProcessMemoryEx(CUR_PROCESS_HANDLE, kViewAddress, kPageSize);
    svcInvalidateEntireInstructionCache();
  }
  LightLock_Unlock(&view_lock);
  return is_mapped;
}
} // namespace

void CopyToGame(uptr address, const void* data, u32 size) {
  const u8* source = static_cast<const u8*>(data);
  while (size > 0) {
    const u32 rest = kPageSize - (address & (kPageSize - 1));
    const u32 part = size < rest ? size : rest;
    const bool is_module =
        address >= kFirstModuleAddress && address < kModuleAreaEnd;
    // The program of the game is writable, but the system shows it read-only.
    // An emulator without the view ignores the permissions.
    if (!is_module || IsWritable(address) ||
        !CopyThroughView(address, source, part)) {
      std::memcpy(reinterpret_cast<void*>(address), source, part);
    }
    address += part;
    source += part;
    size -= part;
  }
}

} // namespace core
