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

#include "studio/types.h"
#include "core/game.h"

#include <cstring>

#include "battle/constant/type_multiplier.h"
#include "battle/patch/extension/game_extension.h"
#include "battle/patch/extension/type_chart.h"
#include "core/debug/problems.h"
#include "core/text/table.h"
#include "pokemon/constant/type.h"
#include "system/constant/language.h"
#include "system/native/core.h"
#include "system/native/file.h"

namespace battle {
namespace {

constexpr u32 kGameTypeCount = 18;
constexpr u32 kNoType = 18;
constexpr u32 kTypeCount = StudioTypes::kLastId - StudioTypes::kFirstId + 1;
constexpr u32 kPathSize = 56;
constexpr u32 kEnglishColumn = 1;
/// The chart file: 12 bytes, then 32 x 32 cells.
constexpr u32 kChartSide = 32;
constexpr u32 kChartHeader = 12;
constexpr u32 kChartSize = kChartHeader + kChartSide * kChartSide;

const c16 kFolder[] = GEN6_STUDIO_FOLDER u"/type/";

/// A new type of the studio: the name in the language of the game, and the
/// path of its icon.
struct Entry {
  bool used;
  u8 colour;
  c16 name[StudioTypes::kNameSize];
  c16 icon_path[kPathSize];
};

Entry entries[kTypeCount];
c16 game_icon_paths[kGameTypeCount][kPathSize];
bool is_game_icon_set[kGameTypeCount];

u8 chart_buffer[kChartSize];
sys::Language loaded_language = sys::Language::kNone;

u32 LanguageColumn(sys::Language language) {
  switch (language) {
  case sys::Language::kJapanese: return 3;
  case sys::Language::kFrench: return 5;
  case sys::Language::kItalian: return 6;
  case sys::Language::kGerman: return 7;
  case sys::Language::kSpanish: return 8;
  case sys::Language::kKorean: return 9;
  default: return kEnglishColumn;
  }
}

/// Writes GEN6_STUDIO_TEXT "/type/icon/<folder>/<id>.bclim", or without the
/// language folder when `folder` is null.
void MakeIconPath(u32 id, c16* out, const c16* folder = nullptr) {
  static const c16 kIcon[] = u"icon/";
  static const c16 kSuffix[] = u".bclim";
  u32 at = 0;
  for (const c16* c = kFolder; *c != 0; c++) out[at++] = *c;
  for (const c16* c = kIcon; *c != 0; c++) out[at++] = *c;
  if (folder != nullptr) {
    for (const c16* c = folder; *c != 0; c++) out[at++] = *c;
    out[at++] = u'/';
  }
  c16 digits[4];
  u32 count = 0;
  do {
    digits[count++] = static_cast<c16>(u'0' + id % 10);
    id /= 10;
  } while (id != 0);
  while (count > 0) out[at++] = digits[--count];
  for (const c16* c = kSuffix; *c != 0; c++) out[at++] = *c;
  out[at] = 0;
}

/// The folder of the icons of a language. Null for English and for a language
/// without folder.
const c16* LanguageFolder(sys::Language language) {
  switch (language) {
  case sys::Language::kJapanese: return u"ja";
  case sys::Language::kFrench: return u"fr";
  case sys::Language::kItalian: return u"it";
  case sys::Language::kGerman: return u"de";
  case sys::Language::kSpanish: return u"es";
  case sys::Language::kKorean: return u"ko";
  default: return nullptr;
  }
}

/// Writes the path of one of the files of the folder (for example "chart.bin").
void MakeFilePath(const c16* name, c16* out) {
  u32 at = 0;
  for (const c16* c = kFolder; *c != 0; c++) out[at++] = *c;
  for (const c16* c = name; *c != 0; c++) out[at++] = *c;
  out[at] = 0;
}

bool FileExists(const c16* path) {
  sys::File file;
  file.Open(path, sys::File::kRead);
  if (!file.IsOpen()) return false;
  file.Close();
  return true;
}

/// Converts a UTF-8 text of `length` bytes to 16-bit units. At most
/// `capacity - 1` units are written, then a zero.
void Utf8ToUnits(const c8* text, u32 length, c16* out, u32 capacity) {
  u32 written = 0;
  u32 at = 0;
  while (at < length && written + 2 < capacity) {
    const u8 first = static_cast<u8>(text[at]);
    u32 code = first;
    u32 extra = 0;
    if (first >= 0xF0) {
      code = first & 0x07;
      extra = 3;
    } else if (first >= 0xE0) {
      code = first & 0x0F;
      extra = 2;
    } else if (first >= 0xC0) {
      code = first & 0x1F;
      extra = 1;
    }
    at++;
    for (u32 i = 0; i < extra && at < length; i++, at++) {
      code = (code << 6) | (static_cast<u8>(text[at]) & 0x3F);
    }
    if (code >= 0x10000) {
      code -= 0x10000;
      out[written++] = static_cast<c16>(0xD800 + (code >> 10));
      out[written++] = static_cast<c16>(0xDC00 + (code & 0x3FF));
    } else {
      out[written++] = static_cast<c16>(code);
    }
  }
  out[written] = 0;
}

/// Puts a type of the list in the list of the game: the first time it adds the
/// type, then it updates it.
void Publish(u32 id, Entry* entry) {
  TypeSpec spec;
  spec.id = static_cast<TypeId>(id);
  spec.name = entry->name;
  spec.colour_type = static_cast<TypeId>(entry->colour);
  spec.icon_path = entry->icon_path;
  if (GameExtension::FindType(id) != nullptr) {
    GameExtension::UpdateType(spec);
  } else {
    GameExtension::AddType(spec);
  }
}

/// Reads a row of the list: id, name, colour_type, then the names of the other
/// languages.
void ReadType(const core::Table& rows, u32 row, u32 language_column) {
  const s32 id = rows.GetInt(row, 0, -1);
  const c8* name = rows.GetText(row, kEnglishColumn);
  const s32 colour = rows.GetInt(row, 2, -1);
  if (id < static_cast<s32>(StudioTypes::kFirstId) ||
      id > static_cast<s32>(StudioTypes::kLastId) || name[0] == 0 ||
      colour < 0 || colour >= static_cast<s32>(kGameTypeCount)) {
    core::Problems::Add(u"studio: a row of the types has a wrong value");
    return;
  }
  Entry& entry = entries[id - StudioTypes::kFirstId];
  entry.used = true;
  entry.colour = static_cast<u8>(colour);
  // The language column; the English name when it is empty.
  const c8* own = rows.GetText(row, language_column);
  if (own[0] != 0) name = own;
  Utf8ToUnits(name, std::strlen(name), entry.name, StudioTypes::kNameSize);
  MakeIconPath(id, entry.icon_path);
  Publish(id, &entry);
}

void LoadList() {
  core::Table rows;
  if (!rows.Open(GEN6_STUDIO_FOLDER u"/tables.bin", "type/types")) return;
  const u32 language_column =
      LanguageColumn(sys::Core::GetInstance().GetLanguage());
  for (u32 row = 0; row < rows.GetRows(); row++) {
    ReadType(rows, row, language_column);
  }
}

void LoadChart() {
  c16 path[kPathSize];
  MakeFilePath(u"chart.bin", path);
  const u32 size = sys::File::ReadAll(path, chart_buffer, kChartSize);
  if (size == 0) return;
  u32 version = 0;
  u32 side = 0;
  std::memcpy(&version, chart_buffer + 4, 4);
  std::memcpy(&side, chart_buffer + 8, 4);
  if (size < kChartSize || std::memcmp(chart_buffer, "TCHT", 4) != 0 ||
      version != 1 || side != kChartSide) {
    core::Problems::Add(u"studio: type chart file is not valid");
    return;
  }
  for (u32 attacking = 0; attacking < kChartSide; attacking++) {
    for (u32 defending = 0; defending < kChartSide; defending++) {
      if (attacking == kNoType || defending == kNoType) continue;
      const u8 value =
          chart_buffer[kChartHeader + attacking * kChartSide + defending];
      if (value != 0 && value != 2 && value != 4 && value != 8) continue;
      TypeChart::Set(static_cast<TypeId>(attacking),
                     static_cast<TypeId>(defending),
                     static_cast<TypeMultiplier>(value));
    }
  }
}

void LoadGameIcons() {
  for (u32 id = 0; id < kGameTypeCount; id++) {
    if (is_game_icon_set[id]) continue;
    MakeIconPath(id, game_icon_paths[id]);
    // A file for the language of the game is enough: the renderer picks the
    // file that fits the language.
    c16 language_path[kPathSize + 8];
    if (!FileExists(game_icon_paths[id]) &&
        !StudioTypes::GetLanguageIconPath(id, language_path,
                                          SIZE(language_path))) {
      continue;
    }
    is_game_icon_set[id] = true;
    TypeSpec spec;
    spec.id = static_cast<TypeId>(id);
    spec.name = nullptr;
    spec.colour_type = static_cast<TypeId>(id);
    spec.icon_path = game_icon_paths[id];
    GameExtension::AddType(spec);
  }
}

} // namespace

void StudioTypes::LoadAll() {
  loaded_language = sys::Core::GetInstance().GetLanguage();
  LoadList();
  LoadGameIcons();
  LoadChart();
}

void StudioTypes::Apply(const c8* path) {
  if (std::strcmp(path, "type/types.csv") == 0) {
    LoadList();
  } else if (std::strcmp(path, "type/chart.bin") == 0) {
    LoadChart();
  }
  // The icons are read by the game when it needs them (see renderer/
  // type_icon.cc): a changed icon shows after the game restarts.
}

bool StudioTypes::GetLanguageIconPath(u32 id, c16* path, u32 capacity) {
  const c16* folder = LanguageFolder(sys::Core::GetInstance().GetLanguage());
  if (folder == nullptr || capacity < kPathSize + 8) return false;
  MakeIconPath(id, path, folder);
  if (FileExists(path)) return true;
  // The Japanese icons can be in the folder of the kanji.
  if (sys::Core::GetInstance().GetLanguage() == sys::Language::kJapanese) {
    MakeIconPath(id, path, u"ja_kanji");
    if (FileExists(path)) return true;
  }
  return false;
}

bool StudioTypes::IsEnglish() {
  return LanguageFolder(sys::Core::GetInstance().GetLanguage()) == nullptr;
}

const c16* StudioTypes::GetLanguageFolder() {
  return LanguageFolder(sys::Core::GetInstance().GetLanguage());
}

void StudioTypes::RefreshLanguage() {
  const sys::Language language = sys::Core::GetInstance().GetLanguage();
  if (language == loaded_language) return;
  loaded_language = language;
  LoadList();
}

} // namespace battle
