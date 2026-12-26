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

#include "studio/character_colors.h"

#ifdef GAME_XY

#include <cstring>

#include "core/memory.h"
#include "system/native/file.h"

namespace core {

namespace {

constexpr const c16* kPath = GEN6_STUDIO_FOLDER u"/player/colors.bin";
constexpr u32 kColors = 83; ///< The colors of the girl (39) and of the boy (44).
constexpr u32 kSize = kColors * 3;

// The first colors of the girl: the skin and the hair. The game has two copies of the colors (the maps
// and the battles). Their place changes with the version, so the plugin looks for them in the code.
constexpr u8 kSignature[] = {
    255, 255, 255, 252, 231, 230, 247, 220, 209, 206, 164, 144, 63, 73,
    75,  107, 81,  64,  203, 168, 114, 222, 146, 95,  249, 240, 194};
constexpr u32 kCodeStart = 0x00100000;
constexpr u32 kCodeEnd = 0x005AA000;
constexpr u32 kCopies = 2;

} // namespace

void StudioCharacterColors::Load() {
  static u8 colors[kSize];
  if (sys::File::ReadAll(kPath, colors, kSize) != kSize) return;

  u32 found = 0;
  for (u32 address = kCodeStart; address + kSize <= kCodeEnd && found < kCopies;
       ++address) {
    const u8* code = reinterpret_cast<const u8*>(address);
    if (code[0] != kSignature[0] ||
        std::memcmp(code, kSignature, sizeof(kSignature)) != 0) {
      continue;
    }
    MEMORY_SCOPE(address, kSize);
    std::memcpy(reinterpret_cast<void*>(address), colors, kSize);
    ++found;
    address += kSize - 1;
  }
}

} // namespace core

#else

namespace core {

void StudioCharacterColors::Load() {}

} // namespace core

#endif
