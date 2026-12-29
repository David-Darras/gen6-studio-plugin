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

namespace core {
/**
 * @brief Reads and writes a small list of `section`, `key` and `value`, kept
 * in one section of a table file (see core::Table).
 *
 * The other sections of the file stay as they are. The keys do not use the
 * case of the letters.
 *
 * @code
 * static core::Ini ini;  // 14 KB: do not put it on the stack.
 * const c16* path = u"sdmc:/gen6-studio/<title id>/plugin/settings.bin";
 * if (ini.Load(path, "menu")) {
 *   bool sounds = ini.GetBool("menu", "sounds", true);
 * }
 * ini.Clear();
 * ini.AddSection("menu");
 * ini.SetInt("sounds", 1);
 * ini.Save(path, "menu");
 * @endcode
 */
class Ini {
public:
  /// The maximum size of the texts, in bytes.
  static constexpr u32 kMaxSize = 8192;
  static constexpr u32 kMaxValues = 256;

  Ini() : section_(""), size_(0), count_(0), is_full_(false) {}

  /// Reads the section `name` of a file. Returns false when it does not exist
  /// or has no value.
  bool Load(const c16* path, const c8* name);

  const c8* Get(const c8* section, const c8* key,
                const c8* fallback = nullptr) const;
  /// Returns the value of a key as an integer (decimal, or hexadecimal with
  /// 0x).
  s32 GetInt(const c8* section, const c8* key, s32 fallback) const;
  /// Returns the value of a key as On / Off: 1, on, true or yes are true.
  bool GetBool(const c8* section, const c8* key, bool fallback) const;
  /// Returns the value of a key as a hexadecimal number without 0x.
  u32 GetHex(const c8* section, const c8* key, u32 fallback) const;

  u32 GetCount() const { return count_; }
  /// Gives the section, the key and the value of a value that Load() read
  /// (`index` below GetCount()).
  void GetEntry(u32 index, const c8** section, const c8** key,
                const c8** value) const {
    *section = values_[index].section;
    *key = values_[index].key;
    *value = values_[index].value;
  }

  /// Removes all the values. Use it before you write a new file.
  void Clear();
  void AddSection(const c8* name);
  void Set(const c8* key, const c8* value);
  /// Adds a `key = value` line with an integer.
  void SetInt(const c8* key, s32 value);
  /// Adds a `key = value` line with a hexadecimal number (8 digits).
  void SetHex(const c8* key, u32 value);
  /// Writes the values in the section `name` of the file, and keeps the other
  /// sections. No value removes the section. Returns false when there are too
  /// many values or texts.
  bool Save(const c16* path, const c8* name) const;
  /// Returns a number that changes with the values.
  u32 GetChecksum() const;

private:
  struct Value {
    const c8* section;
    const c8* key;
    const c8* value;
  };

  const c8* Keep(const c8* text);

  c8 text_[kMaxSize];
  const c8* section_;
  u32 size_;
  Value values_[kMaxValues];
  u32 count_;
  bool is_full_;
};
} // namespace core
