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

#include "common.h"
#include "core/math.h"
#include "battle/native/uid.h"

namespace battle {
class Controller;

/**
 * @brief Lets one Pokémon of the player take its Tera Type, once in a battle.
 *
 * The move choice has a Tera button (see Dynamax, which reads the buttons).
 * After a touch, the Pokémon takes its Tera Type at the start of its turn. It
 * keeps this type until the battle ends, it shines with the color of the type,
 * and the place around it is dark.
 */
class Terastallize {
public:
  /// Forgets everything. Call it when a battle starts.
  static void OnBattleStart();

  /// The reaction at the start of an action of a Pokémon of the player.
  static void React(Controller* controller, UID owner);

  /// Called at each frame of a battle with the view of the battle.
  static void Update(uptr view);

  /// The model of the Pokémon that shines now, or 0.
  static uptr GetModel();

  /// The white glow of the change of shape, from 0 to 1.
  static f32 GetGlow();

  /// True when the crystal shows: the change of shape is past its top.
  static bool IsCrystal();

  /// The color of the Tera Type of this Pokémon.
  static Color GetColor();

  /// True when the player can ask for it, or take the request back.
  static bool CanChoose();
  static bool IsRequested();
  static void SetRequested(bool is_requested);
};

} // namespace battle
