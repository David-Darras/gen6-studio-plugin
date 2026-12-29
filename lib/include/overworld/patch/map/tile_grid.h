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
#include "core/game.h"
#include "overworld/native/tile.h"

namespace overworld {
struct WorldLayout;
}

namespace overworld {

/// Reads the tiles of the map blocks that are loaded.
class TileGrid {
  MAKE_LAZY_SINGLETON(TileGrid)

public:
  static constexpr u32 kMaxBlocks = 16;
  static constexpr u32 kMaxCaptured = 16;
  static constexpr u32 kCapturedLifetime = 300;

  struct Block {
    u32 id;
    s32 x;
    s32 z;
    const u16* header;
    u32* attrs;
    u32 width;
    u32 height;
  };

  struct Report {
    u32 slots;
    u32 blocks;
    u32 captured;
    u32 slots_offset;
    u32 translate_offset;
    u32 id_offset;
    u32 pack_offset;
    const c8* slot_class;
  };

  struct Captured {
    s32 x;
    s32 z;
    const u16* header;
    u32 frame;
  };

  static void Update();
  static void OnAttrQuery(void* data, const Vec3* local);
  static u32 CollectBlocks(Block* out, u32 max);
  static const Block* Find(const Block* blocks, u32 count, s32 tile_x, s32 tile_z);
  static u32* Slot(const Block* blocks, u32 count, s32 tile_x, s32 tile_z);
  static bool Read(const Block* blocks, u32 count, s32 tile_x, s32 tile_z, Tile* tile);

private:

  static bool IsHeapPointer(uptr address);
  static bool IsMapBlock(uptr object);
  static bool IsPack(const Bundle* pack);
  static bool IsBlockCenter(f32 value);

  u32 CollectMapperBlocks(Block* out, u32 max, WorldLayout& layout);
  const Captured* FindCaptured(s32 x, s32 z) const;
  bool FindSlots(uptr mapper);
  bool FindFields(uptr block, WorldLayout& layout);

  Report report_ = {};
  Captured captured_[kMaxCaptured] = {};
  u32 frame_ = 0;
};

} // namespace overworld
