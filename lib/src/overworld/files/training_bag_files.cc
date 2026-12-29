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

#include "overworld/patch/files/training_bag_files.h"
#include "core/game.h"
#include "core/module.h"

#include "core/native/process_manager.h"
#include "core/text/table.h"
#include "core/memory.h"
#include "overworld/address.h"
#include "ui/log.h"

namespace overworld {

namespace {
/// A bag in the table of the game: 12 bytes.
struct Bag {
  u16 kind;
  u16 effect;
  f32 strength;
  u16 points;
  u16 message;
};

Bag bags[TrainingBagFiles::kCount + 1];
bool has_bag[TrainingBagFiles::kCount + 1];
bool is_read = false;

void ReadBags() {
  core::Table rows;
  if (!rows.Open(GEN6_STUDIO_FOLDER u"/tables.bin", "training/bags")) return;
  for (u32 row = 0; row < rows.GetRows(); row++) {
    // number, kind, effect, strength x 1000, points, message
    s32 v[6];
    if (!rows.GetRow(row, v, 6) || v[0] < 1 ||
        v[0] > static_cast<s32>(TrainingBagFiles::kCount) || v[1] < 0 ||
        v[1] > 7 || v[2] < 0 || v[2] > 13 || v[3] < 0 || v[4] < 0 ||
        v[4] > 0xFFFF || v[5] < 0 || v[5] > 13) {
      ui::Log::Print(u"training bags: row %u is not valid", row + 1);
      continue;
    }
    Bag& bag = bags[v[0]];
    bag.kind = static_cast<u16>(v[1]);
    bag.effect = static_cast<u16>(v[2]);
    bag.strength = static_cast<f32>(v[3]) / 1000.0f;
    bag.points = static_cast<u16>(v[4]);
    bag.message = static_cast<u16>(v[5]);
    has_bag[v[0]] = true;
  }
}
} // namespace

void TrainingBagFiles::Update() {
  if (is_read) return;
  is_read = true;
  ReadBags();
}

void TrainingBagFiles::Reload() {
  // The first read did not run yet: it reads the new file.
  if (!is_read) return;
  for (bool& has : has_bag) has = false;
  ReadBags();
  // A bag that has the values of the game again changes at the next load of
  // the overworld.
  if (core::ProcessManager::IsOverworldActive()) PatchLoad();
}

void TrainingBagFiles::PatchLoad() {
  // The table is in the data of the overworld, which exists only when the
  // overworld is loaded.
  MEMORY_SCOPE(core::Module::Field().Real(address::kTrainingBagTable), (kCount + 1) * sizeof(Bag));
  auto* table = reinterpret_cast<Bag*>(core::Module::Field().Real(address::kTrainingBagTable));
  for (u32 i = 1; i <= kCount; i++) {
    if (has_bag[i]) table[i] = bags[i];
  }
}

} // namespace overworld
