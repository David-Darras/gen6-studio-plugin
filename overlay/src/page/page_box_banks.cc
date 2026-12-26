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

#include <cstdio>

#include "core/patch/files/box_banks.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"

namespace ui {
namespace {
constexpr u32 kLabelLength = 24;

c8 labels[core::BoxBanks::kBankCount][kLabelLength];

u32 chosen_bank = 1;

void UseBank(void*) {
  auto& app = MainApplication::GetInstance();
  const u32 bank = chosen_bank;
  if (bank == core::BoxBanks::GetCurrent()) {
    app.ShowToast("This bank is in the PC now.");
  } else if (core::BoxBanks::Use(bank)) {
    app.ShowToast("Close the menu, then save the game.");
  } else {
    app.ShowToast("Use the save file of the game.");
  }
}
void LoadBankPage(MainApplication& app, void* args) {
  if (args != nullptr) {
    chosen_bank = static_cast<u32>(reinterpret_cast<uptr>(args));
  }
  app.Add("Use", UseBank)
      .WithDescription("Puts the 31 boxes of this bank in the PC. The "
                       "change stays only when you save the game.");
}
} // namespace

void LoadBoxBanksPage(MainApplication& app, void* args) {
  const u32 current = core::BoxBanks::GetCurrent();
  for (u32 i = 0; i < core::BoxBanks::kBankCount; i++) {
    const u32 bank = i + 1;
    snprintf(labels[i], kLabelLength,
             bank == current ? "Bank %lu (in use)" : "Bank %lu",
             static_cast<unsigned long>(bank));
    app.Add(labels[i], LoadBankPage,
            reinterpret_cast<void*>(static_cast<uptr>(bank)))
        .WithDescription("Opens the bank.");
  }
}
} // namespace ui
