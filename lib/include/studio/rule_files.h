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

/**
 * @file rule_files.h
 * @brief The code that the files of the new abilities, moves and items share.
 *
 * Each feature keeps its entries in an array. An entry has at least the members
 * `used`, `id`, `rule_count`, `rules` and `table`.
 */

#pragma once

#include "battle/native/controller.h"
#include "battle/native/listener.h"
#include "battle/native/reaction_table.h"
#include "common.h"
#include "studio/rules.h"

namespace battle {
namespace studio {

/// The numbers of files that one call of a LoadPart() tries.
constexpr u32 kFilesPerPart = 8;

/// Returns the entry with this id, or null.
template <typename Entry, u32 kCount>
Entry* FindById(Entry (&entries)[kCount], u32 id) {
  for (Entry& entry : entries) {
    if (entry.used && entry.id == id) return &entry;
  }
  return nullptr;
}

/// Returns the first entry that is free, or null.
template <typename Entry, u32 kCount>
Entry* FindFree(Entry (&entries)[kCount]) {
  for (Entry& entry : entries) {
    if (!entry.used) return &entry;
  }
  return nullptr;
}

/// The reaction of the rule number `kRule` of an entry. The listener keeps the
/// id of the entry. `kFind` returns the entry of an id, or null.
template <typename Entry, Entry* (*kFind)(u32), u32 kRule>
void RunRule(Listener* self, Controller* controller, UID owner,
             s32* local_state) {
  const Entry* entry = kFind(self->source_id);
  if (entry == nullptr || kRule >= entry->rule_count) return;
  Execute(entry->rules, kRule, controller, owner, local_state);
}

/// Gives each rule of an entry its moment and its reaction.
template <typename Entry, Entry* (*kFind)(u32)>
void FillTable(Entry* entry) {
  static_assert(kMaxRules == 8, "One reaction for each rule");
  static const Reaction kReactions[kMaxRules] = {
      RunRule<Entry, kFind, 0>, RunRule<Entry, kFind, 1>,
      RunRule<Entry, kFind, 2>, RunRule<Entry, kFind, 3>,
      RunRule<Entry, kFind, 4>, RunRule<Entry, kFind, 5>,
      RunRule<Entry, kFind, 6>, RunRule<Entry, kFind, 7>,
  };
  for (u32 i = 0; i < entry->rule_count; i++) {
    entry->table[i].moment = static_cast<MomentKind>(entry->rules[i].moment);
    entry->table[i].reaction = kReactions[i];
  }
}

/// Loads the files of one part of the ids `first` to `last`. Returns false when
/// the part is after the last id.
bool LoadIdPart(u32 part, u32 first, u32 last, void (*load)(u32 id));

/// Reads the number of a file name: "<id>.bin". Returns false for another name.
bool ReadFileId(const c8* name, u32* id);

/// Reads the list of the ids of the game that have a file, and calls `load` for
/// each one from `first` to `last`. The layout: the text `signature` (4
/// characters), the version 1, 3 bytes 0, then one bit for each id (bit
/// `id % 8` of the byte `id / 8`), in `bit_size` bytes (128 at most).
void LoadIdList(const c16* path, const c8* signature, u32 bit_size, u32 first,
                u32 last, void (*load)(u32 id));

} // namespace studio
} // namespace battle
