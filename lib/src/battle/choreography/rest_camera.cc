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

#include "battle/patch/choreography/rest_camera.h"
#include "core/game.h"

#include "core/text/table.h"
#include "core/memory.h"
#include "ui/log.h"
#include "core/module.h"
#include "battle/address.h"

namespace battle {

namespace {
// The two tables of the game for a battle of one against one: the places of the
// camera and the points that it looks at. Each one has nine places of three
// numbers (the size class of the near Pokémon, then of the far one). The game
// fills them the first time it needs them, so the numbers are written at each
// frame.
constexpr u32 kClasses = 3;

constexpr const c16* kPath = GEN6_STUDIO_FOLDER u"/tables.bin";

f32 table[2][kClasses * kClasses][3];
bool is_known[kClasses * kClasses];
bool is_read = false;
bool has_any = false;

bool ReadRow(const core::Table& rows, u32 row) {
  // near, far, then the camera and the point that it looks at
  s32 v[8];
  if (!rows.GetRow(row, v, 8) || v[0] < 0 ||
      v[0] >= static_cast<s32>(kClasses) || v[1] < 0 ||
      v[1] >= static_cast<s32>(kClasses)) {
    return false;
  }
  const u32 place = static_cast<u32>(v[0]) * kClasses + static_cast<u32>(v[1]);
  for (u32 k = 0; k < 3; k++) {
    table[0][place][k] = static_cast<f32>(v[2 + k]);
    table[1][place][k] = static_cast<f32>(v[5 + k]);
  }
  is_known[place] = true;
  return true;
}

void Read() {
  is_read = true;
  has_any = false;
  for (bool& known : is_known) known = false;
  core::Table rows;
  if (!rows.Open(kPath, "battle/rest_camera")) return;
  for (u32 row = 0; row < rows.GetRows(); row++) {
    if (ReadRow(rows, row)) {
      has_any = true;
    } else {
      ui::Log::Print(u"rest camera: row %u is not valid", row + 1);
    }
  }
}
} // namespace

void RestCamera::OnBattleStart() {
  is_read = false;
}

void RestCamera::Update() {
  if (!is_read) Read();
  if (!has_any) return;
  const core::Module& module = core::Module::Battle();
  const uptr place_table = READ32(module.Real(address::kRestCameraPlaceLiteral));
  const uptr target_table = READ32(module.Real(address::kRestCameraTargetLiteral));
  for (u32 place = 0; place < kClasses * kClasses; place++) {
    if (!is_known[place]) continue;
    for (u32 which = 0; which < 2; which++) {
      const uptr base = (which == 0 ? place_table : target_table) + 12 * place;
      for (u32 k = 0; k < 3; k++) {
        u32 bits;
        __builtin_memcpy(&bits, &table[which][place][k], sizeof(bits));
        WRITE32(base + 4 * k, bits);
      }
    }
  }
}

} // namespace battle
