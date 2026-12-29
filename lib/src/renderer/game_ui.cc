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
#include "renderer/patch/game_ui.h"

#include "core/hook.h"
#include "renderer/address.h"
#include "system/native/graphics.h"

namespace renderer {

namespace {
core::Hook<void(Pane*, const void*)> update_matrix_hook;

// The flag byte of a pane: the bit 0 is the visibility.
constexpr u8 kVisibleBit = 0x01;

// The layouts of the bottom screen are this wide: they stay.
constexpr f32 kBottomScreenWidth = 320.0f;

// A pane that the game destroyed can leave a wrong pointer: it must be aligned,
// in the heap or in the linear memory, and it must still have a pane vtable.
bool IsPane(const Pane* pane) {
  const uptr address = reinterpret_cast<uptr>(pane);
  if ((address & 3) != 0 || !sys::Graphics::IsDataAddress(address)) return false;
  const uptr vtable = reinterpret_cast<uptr>(pane->vtable);
  const uptr known[] = {address::kPaneVtable, address::kTextBoxVtable,
                        address::kPictureVtable, address::kWindowVtable,
                        address::kBoundingVtable};
  for (const uptr entry : known) {
    if (entry != 0 && (vtable == entry + 8 || vtable == entry)) return true;
  }
  return false;
}
} // namespace

void GameUi::Initialize() {
  update_matrix_hook.Install(address::kPaneUpdateMatrix, UpdateMatrixHook);
}

void GameUi::Update() {
  auto& self = GetInstance();
  if (self.is_hidden_) return;
  for (Pane*& pane : self.hidden_) {
    if (pane != nullptr && IsPane(pane)) pane->flags |= kVisibleBit;
    pane = nullptr;
  }
}

void GameUi::SetHidden(bool is_hidden) { GetInstance().is_hidden_ = is_hidden; }

void GameUi::UpdateMatrixHook(Pane* pane, const void* draw_info) {
  auto& self = GetInstance();
  if (self.is_hidden_ && pane != nullptr && pane->parent == nullptr &&
      pane->size.x != kBottomScreenWidth && (pane->flags & kVisibleBit) != 0) {
    // Only a layout that can be shown again is hidden.
    for (Pane*& slot : self.hidden_) {
      if (slot != nullptr && slot != pane) continue;
      slot = pane;
      pane->flags &= ~kVisibleBit;
      break;
    }
  }
  update_matrix_hook(pane, draw_info);
}

} // namespace renderer
