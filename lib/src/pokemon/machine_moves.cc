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

#include "pokemon/patch/machine_moves.h"
#include "core/game.h"

#include "core/text/line_reader.h"
#include "core/memory.h"
#include "core/table_copy.h"
#include "pokemon/native/technical_machine_table.h"
#include "ui/log.h"

namespace pokemon {

namespace {
/// The TMs and the HMs of the game: TM01 to TM100 and HM01 to HM07 in ORAS.
/// X and Y have 100 TMs and 5 HMs, and the HMs are between TM92 and TM93.
constexpr s32 kMachineCount = GAME_CONSTANT(105, 107);
/// The four tables of the moves of the Battle Point tutors. Each one ends with
/// the number 622. The numbers 108 to 170 of the file are their moves, one
/// table after the other.
constexpr u32 kTutorTableCount = 4;
constexpr uptr kTutorTables[kTutorTableCount] = {0x5961E0, 0x596200, 0x596224, 0x596246};
constexpr u32 kTutorLengths[kTutorTableCount] = {15, 17, 16, 15};
/// X and Y have no tutor of Battle Points.
constexpr s32 kTutorCount = GAME_CONSTANT(0, 63);

void SetTutorMove(s32 index, u16 move) {
  for (u32 table = 0; table < kTutorTableCount; table++) {
    if (index < static_cast<s32>(kTutorLengths[table])) {
      WRITE16(kTutorTables[table] + 2 * static_cast<u32>(index), move);
      return;
    }
    index -= static_cast<s32>(kTutorLengths[table]);
  }
}
} // namespace

namespace {
bool is_loaded = false;

core::TableCopy machine_copy;
core::TableCopy tutor_copies[kTutorTableCount];

void ReadFile() {
  core::LineReader reader;
  if (!reader.Open(GEN6_STUDIO_FOLDER u"/machine/moves.csv")) return;
  MoveId* table = TechnicalMachineTable::GetTable();
  machine_copy.Keep(table, kMachineCount * sizeof(MoveId));
  if (kTutorCount != 0) {
    for (u32 i = 0; i < kTutorTableCount; i++) {
      tutor_copies[i].Keep(reinterpret_cast<const void*>(kTutorTables[i]),
                           kTutorLengths[i] * sizeof(u16));
    }
  }
  c8 line[48];
  while (reader.Next(line, sizeof(line))) {
    const c8* p = line;
    s32 number;
    s32 move;
    if (!core::ParseInt(p, number, false)) {
      ui::Log::Print(u"machine moves: line %u is not valid", reader.GetLineNumber());
      continue;
    }
    while (*p == ' ') p++;
    if (*p == ',') p++;
    if (!core::ParseInt(p, move, false) || number < 1 ||
        number > kMachineCount + kTutorCount || move < 1 || move > 0xFFFF) {
      ui::Log::Print(u"machine moves: line %u is not valid", reader.GetLineNumber());
      continue;
    }
    if (number <= kMachineCount) {
      table[number - 1] = static_cast<MoveId>(move);
    } else {
      SetTutorMove(number - kMachineCount - 1, static_cast<u16>(move));
    }
  }
}
} // namespace

bool MachineMoves::IsLoaded() { return is_loaded; }

void MachineMoves::Update() {
  static bool is_done = false;
  if (is_done) return;
  is_done = true;
  is_loaded = true;
  ReadFile();
}

void MachineMoves::Reload() {
  // The first read did not run yet: it reads the new file.
  if (!is_loaded) return;
  machine_copy.PutBack(TechnicalMachineTable::GetTable());
  for (u32 i = 0; i < kTutorTableCount; i++) {
    tutor_copies[i].PutBack(reinterpret_cast<void*>(kTutorTables[i]));
  }
  ReadFile();
}

} // namespace pokemon
