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

#include "overworld/patch/map/map_event_changes.h"
#include "core/game.h"

#include <cstring>

#include "overworld/native/map_manager.h"
#include "overworld/patch/map/placed_decorations.h"
#include "system/native/file.h"
#include "ui/log.h"

namespace overworld {

namespace {
const c16 kPath[] = GEN6_STUDIO_FOLDER u"/overworld/events.bin";
/// The first 4 bytes of the file: "MEVT".
constexpr u32 kSignature = 0x5456454D;
constexpr u16 kVersion = 1;
} // namespace

MapEventChanges::Record* MapEventChanges::NewRecord() {
  for (Record& record : records_) {
    if (!record.is_used) {
      record = Record();
      record.is_used = true;
      return &record;
    }
  }
  return nullptr;
}

void MapEventChanges::CopyCharacterFields(CharacterPlacement& to,
                                          const CharacterPlacement& from) {
  to.position.tile_x = from.position.tile_x;
  to.position.tile_z = from.position.tile_z;
  to.position.height = from.position.height;
  to.facing = from.facing;
  to.script_id = from.script_id;
  to.movement_id = from.movement_id;
  to.interaction_kind = from.interaction_kind;
  to.param0 = from.param0;
  to.param1 = from.param1;
  to.param2 = from.param2;
  to.hide_when_flag_set = from.hide_when_flag_set;
  to.model_id = from.model_id;
  to.trigger_x = from.trigger_x;
  to.trigger_z = from.trigger_z;
  to.trigger_width = from.trigger_width;
  to.trigger_depth = from.trigger_depth;
}

void MapEventChanges::LoadDecoration(const FileRecord& source) {
  const s32* f = source.fields;
  if (f[4] < 0 || f[4] >= static_cast<s32>(address::kDecorationCount)) return;
  DecorationRequest request;
  request.map_id = static_cast<MapId>(source.map);
  request.tile_x = static_cast<s16>(f[0]);
  request.tile_z = static_cast<s16>(f[1]);
  request.ground_height = static_cast<f32>(f[2]);
  request.facing = static_cast<Facing>(f[3]);
  request.decoration = static_cast<DecorationId>(f[4]);
  PlacedDecorations::Add(request);
}

void MapEventChanges::Load(const FileRecord& source) {
  if (source.kind == 'D') {
    LoadDecoration(source);
    return;
  }
  const u8 type = source.kind;
  if (type != 'S' && type != 'T' && type != 'W' && type != 'C') return;
  Record* record = GetInstance().NewRecord();
  if (record == nullptr) return;
  record->map = source.map;
  record->index = source.index;
  record->is_added = source.is_added != 0;
  const s32* f = source.fields;
  if (type == 'S') {
    record->kind = kSign;
    SignEvent& sign = record->sign;
    sign.tiles.tile_x = static_cast<s16>(f[0]);
    sign.tiles.tile_z = static_cast<s16>(f[1]);
    sign.tiles.width = static_cast<u16>(f[2]);
    sign.tiles.depth = static_cast<u16>(f[3]);
    sign.tiles.height = f[4];
    sign.id = static_cast<u16>(f[5]);
    sign.talk_facing = static_cast<Facing>(f[6]);
    sign.kind = static_cast<u16>(f[7]);
    sign.position_kind = 0;
  } else if (type == 'T') {
    record->kind = kTrigger;
    TriggerEvent& trigger = record->trigger;
    trigger.tiles.tile_x = static_cast<u16>(f[0]);
    trigger.tiles.tile_z = static_cast<u16>(f[1]);
    trigger.tiles.width = static_cast<u16>(f[2]);
    trigger.tiles.depth = static_cast<u16>(f[3]);
    trigger.tiles.height = static_cast<s16>(f[4]);
    trigger.id = static_cast<u16>(f[5]);
    trigger.work_id = static_cast<u16>(f[6]);
    trigger.param = static_cast<u16>(f[7]);
    trigger.check_kind = static_cast<u16>(f[8]);
    trigger.position_kind = 0;
  } else if (type == 'W') {
    record->kind = kWarp;
    WarpEvent& warp = record->warp;
    warp.world.x = static_cast<s16>(f[0]);
    warp.world.y = static_cast<s16>(f[1]);
    warp.world.z = static_cast<s16>(f[2]);
    warp.world.width = static_cast<u16>(f[3]);
    warp.world.depth = static_cast<u16>(f[4]);
    warp.map_id = static_cast<MapId>(f[5]);
    warp.exit_id = static_cast<u16>(f[6]);
    warp.exit_facing = static_cast<Facing>(f[7]);
    warp.exit_kind = static_cast<u8>(f[8]);
    warp.position_kind = 0;
  } else {
    record->kind = kCharacter;
    CharacterPlacement& c = record->character;
    if (record->is_added) {
      // A new character: the numbers that the file does not give. Its
      // local number comes when the map loads.
      c = CharacterPlacement{};
      c.displayed_on_map_id = static_cast<MapId>(source.map);
      c.owned_by_map_id = static_cast<MapId>(source.map);
      c.map_id = static_cast<MapId>(source.map);
      c.alias_id = 0xFFFF;
      c.position.kind = PositionKind::kTileGrid;
    }
    c.position.tile_x = static_cast<u16>(f[0]);
    c.position.tile_z = static_cast<u16>(f[1]);
    c.position.height = static_cast<f32>(f[2]);
    c.facing = static_cast<Facing>(f[3]);
    c.script_id = static_cast<script::ScriptId>(f[4]);
    c.movement_id = static_cast<u16>(f[5]);
    c.interaction_kind = static_cast<u16>(f[6]);
    c.param0 = static_cast<u16>(f[7]);
    c.param1 = static_cast<u16>(f[8]);
    c.param2 = static_cast<u16>(f[9]);
    c.hide_when_flag_set = static_cast<u16>(f[10]);
    c.model_id = static_cast<ModelId>(f[11]);
    c.trigger_x = static_cast<s16>(f[12]);
    c.trigger_z = static_cast<s16>(f[13]);
    c.trigger_width = static_cast<s16>(f[14]);
    c.trigger_depth = static_cast<s16>(f[15]);
  }
}

void MapEventChanges::Initialize() {
  sys::File file;
  if (!file.OpenForRead(kPath)) return;
  FileHeader header = {};
  if (file.Read(&header, sizeof(header)) != sizeof(header) ||
      header.signature != kSignature || header.version != kVersion) {
    return;
  }
  for (u32 i = 0; i < header.count; i++) {
    FileRecord record;
    if (file.Read(&record, sizeof(record)) != sizeof(record)) break;
    Load(record);
  }
  ui::Log::Print(u"map events file: %u records", static_cast<u32>(header.count));
}

void MapEventChanges::ApplyRecords() {
  added_character_count_ = 0;
  for (const Record& record : records_) {
    if (!record.is_used || record.map != map_) continue;
    switch (record.kind) {
      case kSign:
        if (record.is_added) {
          if (sign_count_ < kMaxSigns) signs_[sign_count_++] = record.sign;
        } else if (record.index < shipped_sign_count_) {
          signs_[record.index] = record.sign;
        }
        break;
      case kTrigger:
        if (record.is_added) {
          if (trigger_count_ < kMaxTriggers) {
            triggers_[trigger_count_++] = record.trigger;
          }
        } else if (record.index < shipped_trigger_count_) {
          triggers_[record.index] = record.trigger;
        }
        break;
      case kWarp:
        if (record.is_added) {
          if (warp_count_ < kMaxWarps) warps_[warp_count_++] = record.warp;
        } else if (record.index < shipped_warp_count_) {
          warps_[record.index] = record.warp;
        }
        break;
      case kCharacter:
        if (record.is_added) {
          if (added_character_count_ < kMaxCharactersPerMap) {
            added_characters_[added_character_count_++] = record.character;
          }
        } else if (events_ != nullptr && events_->characters != nullptr &&
                   record.index < character_count_) {
          CopyCharacterFields(events_->characters[record.index], record.character);
        }
        break;
    }
  }
}

void MapEventChanges::OnMapEventsLoaded(MapEventData* events) {
  auto& self = GetInstance();
  MapEventData* previous = self.events_;
  self.events_ = nullptr;
  if (events == nullptr) return;
  // The previous map is still loaded: it keeps a copy of its tables, because
  // the working tables now belong to the new map.
  if (previous != nullptr && previous != events &&
      previous->map_id != events->map_id && previous->signs == self.signs_ &&
      previous->triggers == self.triggers_ && previous->warps == self.warps_) {
    memcpy(self.frozen_signs_, self.signs_, sizeof(self.signs_));
    memcpy(self.frozen_triggers_, self.triggers_, sizeof(self.triggers_));
    memcpy(self.frozen_warps_, self.warps_, sizeof(self.warps_));
    previous->signs = self.frozen_signs_;
    previous->triggers = self.frozen_triggers_;
    previous->warps = self.frozen_warps_;
  }
  // A map with more events than the tables: the editor leaves it alone.
  if (events->sign_count > kMaxSigns || events->trigger_count > kMaxTriggers ||
      events->warp_count > kMaxWarps ||
      events->character_count > kMaxCharactersPerMap) {
    return;
  }
  if ((events->sign_count != 0 && events->signs == nullptr) ||
      (events->trigger_count != 0 && events->triggers == nullptr) ||
      (events->warp_count != 0 && events->warps == nullptr) ||
      (events->character_count != 0 && events->characters == nullptr)) {
    return;
  }
  memset(self.signs_, 0, sizeof(self.signs_));
  memset(self.triggers_, 0, sizeof(self.triggers_));
  memset(self.warps_, 0, sizeof(self.warps_));
  for (u32 i = 0; i < events->sign_count; i++) self.signs_[i] = events->signs[i];
  for (u32 i = 0; i < events->trigger_count; i++) {
    self.triggers_[i] = events->triggers[i];
  }
  for (u32 i = 0; i < events->warp_count; i++) self.warps_[i] = events->warps[i];
  self.sign_count_ = events->sign_count;
  self.trigger_count_ = events->trigger_count;
  self.warp_count_ = events->warp_count;
  self.character_count_ = events->character_count;
  self.events_ = events;
  self.map_ = static_cast<u16>(events->map_id);
  self.shipped_sign_count_ = self.sign_count_;
  self.shipped_trigger_count_ = self.trigger_count_;
  self.shipped_warp_count_ = self.warp_count_;
  self.ApplyRecords();
  {
    u32 lines = 0;
    for (const Record& record : self.records_) {
      if (record.is_used && record.map == self.map_) lines++;
    }
    if (lines != 0) {
      ui::Log::Print(u"events map %u: %u lines, %u new", static_cast<u32>(self.map_),
                     lines, static_cast<u32>(self.added_character_count_));
    }
  }
  // The new characters: the list of the map is copied, with them at the end.
  // The game builds the models of the characters from this list later.
  if (self.added_character_count_ != 0) {
    const u32 total = events->character_count;
    u32 room = kMaxCharactersPerMap > total ? kMaxCharactersPerMap - total : 0;
    u32 added = self.added_character_count_ < room ? self.added_character_count_ : room;
    u16 next_local_id = 0;
    for (u32 i = 0; i < total; i++) {
      self.merged_characters_[i] = events->characters[i];
      if (events->characters[i].local_id >= next_local_id) {
        next_local_id = events->characters[i].local_id + 1;
      }
    }
    for (u32 i = 0; i < added; i++) {
      self.merged_characters_[total + i] = self.added_characters_[i];
      self.merged_characters_[total + i].local_id = next_local_id++;
    }
    events->characters = self.merged_characters_;
    events->character_count = static_cast<u16>(total + added);
    events->character_capacity = static_cast<u16>(total + added);
  }
  events->signs = self.signs_;
  events->sign_count = self.sign_count_;
  events->triggers = self.triggers_;
  events->trigger_count = self.trigger_count_;
  events->warps = self.warps_;
  events->warp_count = self.warp_count_;
}

const MapEventData* MapEventChanges::GetEvents() {
  const auto& self = GetInstance();
  const bool is_current =
      self.events_ != nullptr &&
      static_cast<u16>(self.events_->map_id) ==
          static_cast<u16>(MapManager::GetInstance().GetMap());
  return is_current ? self.events_ : nullptr;
}

u32 MapEventChanges::GetSignCount() { return GetInstance().sign_count_; }
u32 MapEventChanges::GetTriggerCount() { return GetInstance().trigger_count_; }
u32 MapEventChanges::GetWarpCount() { return GetInstance().warp_count_; }

const SignEvent* MapEventChanges::GetSign(u32 index) {
  const auto& self = GetInstance();
  return index < self.sign_count_ ? &self.signs_[index] : nullptr;
}

const TriggerEvent* MapEventChanges::GetTrigger(u32 index) {
  const auto& self = GetInstance();
  return index < self.trigger_count_ ? &self.triggers_[index] : nullptr;
}

const WarpEvent* MapEventChanges::GetWarp(u32 index) {
  const auto& self = GetInstance();
  return index < self.warp_count_ ? &self.warps_[index] : nullptr;
}

} // namespace overworld
