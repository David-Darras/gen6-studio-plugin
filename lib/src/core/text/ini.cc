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

#include "core/text/ini.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "core/text/table.h"

namespace core {
namespace {
c8 ToLower(c8 c) { return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c; }

bool IsSame(const c8* a, const c8* b) {
  if (a == nullptr || b == nullptr) return a == b;
  while (*a != '\0' && ToLower(*a) == ToLower(*b)) {
    a++;
    b++;
  }
  return ToLower(*a) == ToLower(*b);
}
} // namespace

bool Ini::Load(const c16* path, const c8* name) {
  Clear();
  Table table;
  if (!table.Open(path, name)) return false;
  for (u32 row = 0; row < table.GetRows(); row++) {
    AddSection(table.GetText(row, 0));
    Set(table.GetText(row, 1), table.GetText(row, 2));
  }
  return count_ > 0;
}

const c8* Ini::Get(const c8* section, const c8* key,
                   const c8* fallback) const {
  for (u32 i = 0; i < count_; i++) {
    if (IsSame(values_[i].section, section) && IsSame(values_[i].key, key)) {
      return values_[i].value;
    }
  }
  return fallback;
}

s32 Ini::GetInt(const c8* section, const c8* key, s32 fallback) const {
  const c8* value = Get(section, key);
  if (value == nullptr || *value == '\0') return fallback;
  return (s32)strtol(value, nullptr, 0);
}

bool Ini::GetBool(const c8* section, const c8* key, bool fallback) const {
  const c8* value = Get(section, key);
  if (value == nullptr || *value == '\0') return fallback;
  return IsSame(value, "1") || IsSame(value, "on") || IsSame(value, "true") ||
         IsSame(value, "yes");
}

u32 Ini::GetHex(const c8* section, const c8* key, u32 fallback) const {
  const c8* value = Get(section, key);
  if (value == nullptr || *value == '\0') return fallback;
  return (u32)strtoul(value, nullptr, 16);
}

void Ini::Clear() {
  section_ = "";
  size_ = 0;
  count_ = 0;
  is_full_ = false;
}

const c8* Ini::Keep(const c8* text) {
  const u32 length = strlen(text) + 1;
  if (size_ + length > kMaxSize) {
    is_full_ = true;
    return "";
  }
  c8* kept = text_ + size_;
  memcpy(kept, text, length);
  size_ += length;
  return kept;
}

void Ini::AddSection(const c8* name) {
  if (strcmp(section_, name) != 0) section_ = Keep(name);
}

void Ini::Set(const c8* key, const c8* value) {
  if (count_ >= kMaxValues) {
    is_full_ = true;
    return;
  }
  values_[count_].section = section_;
  values_[count_].key = Keep(key);
  values_[count_].value = Keep(value);
  count_++;
}

void Ini::SetInt(const c8* key, s32 value) {
  c8 text[16];
  snprintf(text, sizeof(text), "%ld", (long)value);
  Set(key, text);
}

void Ini::SetHex(const c8* key, u32 value) {
  c8 text[16];
  snprintf(text, sizeof(text), "%08lX", (unsigned long)value);
  Set(key, text);
}

u32 Ini::GetChecksum() const {
  u32 hash = 2166136261u;
  const auto add = [&hash](const c8* text) {
    do {
      hash = (hash ^ static_cast<u8>(*text)) * 16777619u;
    } while (*text++ != '\0');
  };
  for (u32 i = 0; i < count_; i++) {
    add(values_[i].section);
    add(values_[i].key);
    add(values_[i].value);
  }
  return hash;
}

bool Ini::Save(const c16* path, const c8* name) const {
  if (is_full_) return false;
  TableWriter writer;
  Table old;
  if (old.Load(path)) {
    for (u32 index = 0; index < old.GetSectionCount(); index++) {
      if (strcmp(old.GetSectionName(index), name) == 0 || !old.Select(index)) {
        continue;
      }
      writer.BeginSection(old.GetSectionName(index), 3);
      for (u32 row = 0; row < old.GetRows(); row++) {
        for (u32 column = 0; column < 3; column++) {
          writer.AddText(old.GetText(row, column));
        }
      }
    }
  }
  if (count_ > 0) {
    writer.BeginSection(name, 3);
    for (u32 i = 0; i < count_; i++) {
      writer.AddText(values_[i].section);
      writer.AddText(values_[i].key);
      writer.AddText(values_[i].value);
    }
  }
  return writer.Save(path);
}
} // namespace core
