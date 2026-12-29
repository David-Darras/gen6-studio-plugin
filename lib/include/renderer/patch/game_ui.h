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
 * @file game_ui.h
 * @brief Hides the 2D menus of the game, for a screenshot.
 */

#pragma once

#include "common.h"
#include "renderer/native/pane.h"

namespace renderer {

/// Hides the 2D layouts of the top screen.
class GameUi {
  MAKE_LAZY_SINGLETON(GameUi)

public:
  static constexpr u32 kMaxRoots = 12;

  static void Initialize();

  /// Shows the hidden layouts again. Call it at each frame.
  static void Update();

  static void SetHidden(bool is_hidden);

private:
  static void UpdateMatrixHook(Pane* pane, const void* draw_info);

  /// The layouts that this class hid.
  Pane* hidden_[kMaxRoots] = {};
  bool is_hidden_ = false;
};

} // namespace renderer
