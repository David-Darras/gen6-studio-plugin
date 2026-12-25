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

#include "pokemon/constant/type.h"
#include "pokemon/native/core_data.h"

namespace pokemon {

/// Returns the Tera Type of a Pokémon. A Pokémon without a chosen one has a
/// type that comes from its encryption key: it is random when the Pokémon is
/// made, and it never changes.
inline TypeId GetTeraType(const CoreData& core) {
  constexpr u32 kTypes = static_cast<u32>(TypeId::kCount);
  if (core.tera_type != 0 && core.tera_type <= kTypes) {
    return static_cast<TypeId>(core.tera_type - 1);
  }
  return static_cast<TypeId>(((core.encryption_key * 2654435761u) >> 16) % kTypes);
}

} // namespace pokemon
