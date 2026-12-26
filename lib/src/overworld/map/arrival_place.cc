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

#include "overworld/patch/map/arrival_place.h"

#include <cstring>

#include "core/files/game_file.h"
#include "overworld/address.h"
#include "overworld/native/map_settings.h"
#include "overworld/native/warp_event.h"
#include "overworld/patch/map/map_graft.h"

namespace overworld {

#ifndef GAME_XY
namespace {
constexpr s32 kUnitsPerTile = 18;

// The start of the events in the file of a map. The signs, the characters and
// the warps come after it, in this order.
struct EventHeader {
  u32 size;
  u8 sign_count;
  u8 character_count;
  u8 warp_count;
  u8 trigger_count;
  u32 _0;
};
constexpr u32 kSignSize = 20;
constexpr u32 kCharacterSize = 48;
// The place of the offset of the events in the file of a map.
constexpr u32 kEventsOffsetPlace = 8;

// The kind of place of a warp that has world units (the other kind is a place
// on a path).
constexpr u16 kWorldPosition = 0;

// The two places that the game writes in the settings of a map that has no
// real place (many rooms and caves).
bool IsEmptyPlace(const MapSettings& settings) {
  const s16 x = settings.start_x;
  const s16 z = settings.start_z;
  return (x == 63 && z == 63) || (x == 459 && z == 1035);
}
} // namespace
#endif

bool ArrivalPlace::Find(u32 map, Vec3* out) {
  const MapSettings* table = MapGraft::GetSettingsTable();
  if (table == nullptr) return false;
  const MapSettings& settings = table[map];
#ifdef GAME_XY
  if (settings.IsOnPath()) return false;
#else
  // The start place and not the Fly place: they are the same on a map where
  // Fly lands, and the Fly place of some other maps is on a different map.
  if (IsEmptyPlace(settings) && FindFirstWarp(map, out)) return true;
#endif
  if (settings.start_x == 0 && settings.start_z == 0) return false;
  *out = Vec3(settings.start_x, settings.start_y, settings.start_z);
  return true;
}

#ifndef GAME_XY
bool ArrivalPlace::FindFirstWarp(u32 map, Vec3* out) {
  if (map >= address::kMapSettingsTableCount) return false;
  u32 size = 0;
  u8* file = core::GameFile::Read(ArchiveId::kZoneData, map, true, &size);
  if (file == nullptr) return false;

  bool is_found = false;
  u32 offset = 0;
  if (size >= kEventsOffsetPlace + sizeof(offset)) {
    std::memcpy(&offset, file + kEventsOffsetPlace, sizeof(offset));
  }
  EventHeader header;
  if (offset != 0 && offset < size && size - offset >= sizeof(header)) {
    std::memcpy(&header, file + offset, sizeof(header));
    u32 at = offset + sizeof(header) + header.sign_count * kSignSize +
             header.character_count * kCharacterSize;
    for (u32 i = 0; i < header.warp_count && !is_found; i++) {
      WarpEvent warp;
      if (at + sizeof(warp) > size) break;
      std::memcpy(&warp, file + at, sizeof(warp));
      at += sizeof(warp);
      if (warp.position_kind != kWorldPosition) continue;
      // The place of a warp is its first tile. The player arrives one tile in
      // front of its middle, and not on it: the warp would start again.
      s32 x = warp.world.x + (warp.world.width - 1) / 2 * kUnitsPerTile;
      s32 z = warp.world.z + (warp.world.depth - 1) / 2 * kUnitsPerTile;
      switch (warp.exit_facing) {
        case Facing::kUp: z -= kUnitsPerTile; break;
        case Facing::kLeft: x -= kUnitsPerTile; break;
        case Facing::kRight: x += kUnitsPerTile; break;
        default: z += kUnitsPerTile; break;
      }
      // Some warps are out of the map.
      if (x < 0 || z < 0) continue;
      *out = Vec3(x, warp.world.y, z);
      is_found = true;
    }
  }
  delete[] file;
  return is_found;
}
#endif

} // namespace overworld
