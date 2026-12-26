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

#include "studio/abilities.h"
#include "core/game.h"

#include <cstring>

#include "battle/native/controller.h"
#include "battle/native/listener.h"
#include "battle/native/reaction_table.h"
#include "battle/patch/extension/game_extension.h"
#include "studio/rule_files.h"
#include "core/debug/problems.h"
#include "system/constant/language.h"
#include "system/native/core.h"
#include "system/native/file.h"

namespace battle {
namespace {

constexpr u32 kHeaderSize = 8;
constexpr u8 kVersion = 1;
/// The biggest file that the feature reads. A bigger file is refused.
constexpr u32 kMaxFileSize = 8 * 1024;

struct Entry {
  bool used;
  u8 id;
  u8 rule_count;
  c16 name[StudioAbilities::kNameSize];
  c16 description[StudioAbilities::kDescriptionSize];
  studio::Rule rules[StudioAbilities::kMaxRules];
  ReactionTable table[StudioAbilities::kMaxRules];
};

Entry entries[StudioAbilities::kMaxAbilities];
u8 file_buffer[kMaxFileSize];
sys::Language loaded_language = sys::Language::kNone;

Entry* FindEntry(u32 id) { return studio::FindById(entries, id); }

/// Puts the entry in the list of the abilities of the game: the first time it
/// registers the ability, then it updates it.
void Publish(Entry* entry) {
  const AbilitySpec spec = {static_cast<AbilityId>(entry->id), entry->name,
                            entry->description, entry->table,
                            entry->rule_count};
  if (GameExtension::FindAbility(spec.id) != nullptr) {
    GameExtension::UpdateAbility(spec);
  } else {
    GameExtension::AddAbility(spec);
  }
}

/// Puts the reactions of an ability of the game in place of its code. Without
/// reactions, the game runs its code again.
void PublishGame(Entry* entry) {
  const AbilitySpec spec = {static_cast<AbilityId>(entry->id), entry->name,
                            entry->description, entry->table,
                            entry->rule_count};
  GameExtension::ReplaceGameAbility(spec);
}

bool IsGameId(u32 id) {
  return id >= StudioAbilities::kFirstGameId &&
         id <= StudioAbilities::kLastGameId;
}

bool IsFileId(u32 id) {
  return IsGameId(id) ||
         (id >= StudioAbilities::kFirstId && id <= StudioAbilities::kLastId);
}

/// Reads the file of an ability. A missing file removes its reactions: an
/// ability of the game runs its code again.
void Load(u32 id) {
  static const c16 kFolder[] = GEN6_STUDIO_FOLDER u"/ability/";
  static const c16 kSuffix[] = u".bin";
  c16 path[96];
  studio::MakePath(kFolder, id, kSuffix, path);
  const u32 size = sys::File::ReadAll(path, file_buffer, kMaxFileSize);
  Entry* entry = FindEntry(id);
  if (size == 0) {
    if (entry != nullptr && entry->rule_count != 0) {
      entry->rule_count = 0;
      if (IsGameId(id)) {
        PublishGame(entry);
      } else {
        Publish(entry);
      }
    }
    return;
  }

  if (size < kHeaderSize || std::memcmp(file_buffer, "SABR", 4) != 0 ||
      file_buffer[4] != kVersion || file_buffer[5] != id ||
      file_buffer[6] > StudioAbilities::kMaxRules) {
    core::Problems::Add(u"ability %u: the file is not valid", id);
    return;
  }
  if (entry == nullptr) {
    entry = studio::FindFree(entries);
    if (entry == nullptr) {
      core::Problems::Add(u"ability %u: more than %u abilities of the studio",
                          id, StudioAbilities::kMaxAbilities);
      return;
    }
  }

  // Read into a copy: a wrong file must not break an ability that works.
  static Entry fresh;
  fresh = Entry();
  fresh.used = true;
  fresh.id = static_cast<u8>(id);
  fresh.rule_count = file_buffer[6];
  studio::Reader reader(file_buffer + kHeaderSize, size - kHeaderSize);
  c16* texts[2] = {fresh.name, fresh.description};
  const u32 capacities[2] = {StudioAbilities::kNameSize,
                             StudioAbilities::kDescriptionSize};
  if (!studio::ReadTexts(&reader, 2, texts, capacities) ||
      !studio::ReadRules(&reader, fresh.rule_count, fresh.rules)) {
    core::Problems::Add(u"ability %u: the file is cut or has a wrong value",
                        id);
    return;
  }
  studio::FillTable<Entry, FindEntry>(&fresh);
  *entry = fresh;
  if (IsGameId(id)) {
    PublishGame(entry);
  } else {
    Publish(entry);
  }
}

/// Reads `ability/game.bin`: the abilities of the game that have a file. The
/// layout: the text "SAGL", the version 1, 3 bytes 0, then one bit for each
/// ability (bit `id % 8` of the byte `id / 8`).
void LoadGameAbilities() {
  studio::LoadIdList(GEN6_STUDIO_FOLDER u"/ability/game.bin", "SAGL", 32,
                     StudioAbilities::kFirstGameId,
                     StudioAbilities::kLastGameId, Load);
}

} // namespace

bool StudioAbilities::LoadPart(u32 part) {
  if (part == 0) loaded_language = sys::Core::GetInstance().GetLanguage();
  if (studio::LoadIdPart(part, kFirstId, kLastId, Load)) return true;
  LoadGameAbilities();
  return false;
}

void StudioAbilities::Apply(const c8* path) {
  // The path is "ability/<id>.bin".
  const c8* name = path + 8;
  // The list of the abilities of the game ("game.bin") is here too.
  if (*name < '0' || *name > '9') return;
  u32 id = 0;
  if (!studio::ReadFileId(name, &id) || !IsFileId(id)) {
    core::Problems::Add(u"studio: an ability file has a wrong name");
    return;
  }
  Load(id);
}

void StudioAbilities::RefreshLanguage() {
  const sys::Language language = sys::Core::GetInstance().GetLanguage();
  if (language == loaded_language) return;
  loaded_language = language;
  for (u32 i = 0; i < kMaxAbilities; i++) {
    if (entries[i].used) Load(entries[i].id);
  }
}

} // namespace battle
