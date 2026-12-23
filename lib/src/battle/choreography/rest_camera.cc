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
 * @file rest_camera.cc
 * @brief Changes the camera of a battle at rest.
 *
 * The declarations are in battle/patch/choreography/rest_camera.h.
 */

#include "battle/patch/choreography/rest_camera.h"
#include "core/game.h"

#include "core/text/line_reader.h"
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

constexpr const c16* kPath = GEN6_STUDIO_FOLDER u"/battle/rest_camera.csv";

f32 table[2][kClasses * kClasses][3];
bool is_known[kClasses * kClasses];
bool is_read = false;
bool has_any = false;

void SkipComma(const c8*& p) {
  while (*p == ' ') p++;
  if (*p == ',') p++;
}

bool ReadLine(const c8* line) {
  const c8* p = line;
  s32 near_size;
  s32 far_size;
  s32 number[6];
  if (!core::ParseInt(p, near_size, false)) return false;
  SkipComma(p);
  if (!core::ParseInt(p, far_size, false)) return false;
  for (s32& value : number) {
    SkipComma(p);
    if (!core::ParseInt(p, value)) return false;
  }
  if (near_size < 0 || near_size >= static_cast<s32>(kClasses) || far_size < 0 ||
      far_size >= static_cast<s32>(kClasses)) {
    return false;
  }
  const u32 place = static_cast<u32>(near_size) * kClasses + static_cast<u32>(far_size);
  for (u32 k = 0; k < 3; k++) {
    table[0][place][k] = static_cast<f32>(number[k]);
    table[1][place][k] = static_cast<f32>(number[3 + k]);
  }
  is_known[place] = true;
  return true;
}

void Read() {
  is_read = true;
  has_any = false;
  for (bool& known : is_known) known = false;
  core::LineReader reader;
  if (!reader.Open(kPath)) return;
  c8 line[96];
  while (reader.Next(line, sizeof(line))) {
    if (ReadLine(line)) {
      has_any = true;
    } else {
      ui::Log::Print(u"rest camera: line %u is not valid", reader.GetLineNumber());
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
  // The tables are variables of the battle module.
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
