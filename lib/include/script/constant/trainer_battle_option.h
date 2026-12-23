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

#include <types.h>

#include "core/bitmask.h"

namespace script {

enum class TrainerBattleOption : u32 {
  kNone = 0,
  kSkyBattle = 1 << 0,
  kInverse = 1 << 1,
  kCannotLose = 1 << 2,
  kMoreMoney = 1 << 3,
  kLevelUp5 = 1 << 4,
  kLevelUp10 = 1 << 5,
  kLevelUp20 = 1 << 6,
  kLevelDown10 = 1 << 7,
};
ENABLE_BITMASK_OPERATORS(TrainerBattleOption)

} // namespace script
