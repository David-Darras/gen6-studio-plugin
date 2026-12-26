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

#include <cstdlib>
#include <cstring>

#include "common.h"

namespace core {

/// The first values of a table of the game that a file of Gen6 Studio changes.
///
/// A file can change while the game runs. A line that is not in the new file
/// must have the value of the game again: the loader takes a copy before its
/// first change, and puts it back before it reads the file again.
class TableCopy {
public:
  /// Copies the table, at the first call only.
  void Keep(const void* table, u32 size) {
    if (bytes_ != nullptr) return;
    bytes_ = std::malloc(size);
    if (bytes_ == nullptr) return;
    size_ = size;
    std::memcpy(bytes_, table, size);
  }

  /// Writes the copy in the table. Without a copy, the table did not change.
  /// The caller makes the memory of the table writable.
  void PutBack(void* table) const {
    if (bytes_ != nullptr) std::memcpy(table, bytes_, size_);
  }

private:
  void* bytes_ = nullptr;
  u32 size_ = 0;
};

} // namespace core
