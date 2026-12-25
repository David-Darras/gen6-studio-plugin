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

namespace battle {
struct Pokemon;

/**
 * @brief Lets the first Pokémon of the player grow for three turns.
 *
 * The move choice of a battle of one against one has a Dynamax button. Gen6
 * Studio puts it in the layout of the screen when the setting is on (see the
 * file `layout/5/1.bin`). The game does not know the button: this class
 * shows or hides it, and reads the touch on its area.
 *
 * When the player touches the button (once in a battle), Dynamax starts at
 * the start of the next turn, like an ability would:
 * - The HP and the maximum HP of the Pokémon become 1.5 times bigger.
 * - A Pokémon whose Gigantamax form is in an installed pack takes that form.
 * - The model grows, the camera moves back, and a red light shows around it. A
 *   Pokémon that flies comes down to the ground (see battle::Ground).
 * - After three turns, or when the Pokémon faints, or when the opponent has
 *   no Pokémon left, everything comes back. The HP stay in the same
 *   proportion.
 *
 * What is not done: the Max Moves, the dark red rain, and the end of Dynamax
 * when the player runs away or catches the Pokémon.
 */
class Dynamax {
public:
  static void Initialize();

  /// Draws the L and R marks on the two sides of the button of the move choice,
  /// when L and R can change the button. Call it once in each frame.
  static void DrawBottom();

  /// Gives the reactions of Dynamax to a Pokémon of the player: the game calls
  /// this when it registers the ability listener of the Pokémon. Dynamax starts
  /// at the start of the turn after the player touched the button, and the
  /// turns are counted at the end of each turn.
  static void RegisterFor(Pokemon* pokemon);

  /// Gives their form back to the Pokémon of the party that still have a
  /// Gigantamax form. Call it when the overworld loads.
  static void RevertParty();

  /// Forgets everything. Call it when a battle starts.
  static void OnBattleStart();

  /// The model of the Pokémon that is big now, or 0.
  static uptr GetBigModel();

  /// Called at each frame of a battle with the view of the battle: it makes
  /// the model grow, moves the camera, and counts the turns.
  static void Update(uptr view);

  /// The lights of the game change: if this is outside a battle, Dynamax is
  /// forgotten (a battle that ended during Dynamax).
  static void OnLightChange();

  /// Writes the color of the sky of a battle for this frame.
  static void SetSkyColor(f32 r, f32 g, f32 b);

  /// True while the Pokémon is big. The camera does not move then (no zoom).
  static bool IsActive();

  /// Changes the camera of the battle (the last step before the game makes
  /// its matrix): while the Pokémon is big, it stops where it was and goes
  /// back and around its target to the right.
  static void ModifyCamera(Vec3* position, Vec3* up, Vec3* target);

  /// Called after the game updated the view: it writes the scale of the
  /// model again, because the game sets it while it updates the view.
  static void AfterUpdate(uptr view);
};
} // namespace battle
