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


#include "overworld/patch/files/hidden_item_files.h"
#include "core/game.h"

#include "core/table_copy.h"
#include "core/text/line_reader.h"
#include "overworld/native/hidden_item.h"
#include "ui/log.h"

namespace overworld {

namespace {
core::TableCopy item_copy;
bool is_read = false;

void ReadItems() {
  core::LineReader reader;
  if (!reader.Open(GEN6_STUDIO_FOLDER u"/hidden_item/items.csv")) return;
  item_copy.Keep(&HiddenItem::GetInstance(0),
                 HiddenItem::kCount * sizeof(HiddenItem));
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    s32 n[8];
    if (core::ParseList(line, n, 8) != 8 || n[0] < 1 ||
        n[0] > static_cast<s32>(HiddenItem::kCount) || n[1] < 0 ||
        n[1] > 0xFFFF || n[2] < 0 || n[2] > 0xFFFF || n[6] < 0 || n[6] > 127) {
      ui::Log::Print(u"hidden items: line %u is not valid",
                     reader.GetLineNumber());
      continue;
    }
    HiddenItem& e = HiddenItem::GetInstance(static_cast<u32>(n[0] - 1));
#ifndef GAME_XY
    // X and Y: the item is in a script file, that the studio writes.
    e.item_id = static_cast<ItemId>(n[1]);
#endif
    e.map_id = static_cast<MapId>(n[2]);
    e.tile_x = static_cast<s16>(n[3]);
    e.height = static_cast<s16>(n[4]);
    e.tile_z = static_cast<s16>(n[5]);
    e.respawn_rate = static_cast<u8>(n[6]) & 0x7F;
    e.is_initially_placed = n[7] != 0 ? 1 : 0;
  }
}

#ifdef GAME_ORAS
core::TableCopy random_copy;

void ReadRandom() {
  core::LineReader reader;
  if (!reader.Open(GEN6_STUDIO_FOLDER u"/hidden_item/random.csv")) return;
  random_copy.Keep(&RandomHiddenItem::GetInstance(0),
                   RandomHiddenItem::kCount * sizeof(RandomHiddenItem));
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    s32 n[12];
    if (core::ParseList(line, n, 12) != 12 || n[0] < 1 ||
        n[0] > static_cast<s32>(RandomHiddenItem::kCount) || n[1] < 0 ||
        n[1] > 0xFFFF) {
      ui::Log::Print(u"random hidden items: line %u is not valid",
                     reader.GetLineNumber());
      continue;
    }
    RandomHiddenItem& e =
        RandomHiddenItem::GetInstance(static_cast<u32>(n[0] - 1));
    e.map_id = static_cast<MapId>(n[1]);
    e.tile_x = static_cast<s16>(n[2]);
    e.height = static_cast<s16>(n[3]);
    e.tile_z = static_cast<s16>(n[4]);
    e.is_mirage_spot = n[5] != 0 ? 1 : 0;
    for (u32 i = 0; i < 6; i++) {
      e.item_id[i] = static_cast<ItemId>(n[6 + i] & 0xFFFF);
    }
  }
}
#endif
} // namespace

void HiddenItemFiles::Update() {
  if (is_read) return;
  is_read = true;
  ReadItems();
#ifdef GAME_ORAS
  ReadRandom();
#endif
}

void HiddenItemFiles::Reload() {
  // The first read did not run yet: it reads the new files.
  if (!is_read) return;
  item_copy.PutBack(&HiddenItem::GetInstance(0));
#ifdef GAME_ORAS
  random_copy.PutBack(&RandomHiddenItem::GetInstance(0));
#endif
  is_read = false;
  Update();
}

} // namespace overworld
