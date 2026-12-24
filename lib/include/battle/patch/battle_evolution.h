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

#include "battle/native/uid.h"
#include "common.h"

namespace battle {
class Controller;

/**
 * @brief Makes a Pokémon of the player evolve during the battle.
 *
 * At the start of its turn, a Pokémon that reached the level of an evolution
 * evolves at once. It glows white, its model changes, and its colors come back.
 * It keeps its HP loss. An Everstone stops it.
 *
 * Only the evolutions that the level decides are done: not the ones of an item,
 * a trade, friendship, a place, a time or a move. The Pokédex does not register
 * the new species.
 */
class BattleEvolution {
public:
  /// At the start of an action of a Pokémon of the player: it evolves when it
  /// can. The listener of Dynamax calls this.
  static void React(Controller* controller, UID owner);

  /// Forgets everything. Call it when a battle starts.
  static void OnBattleStart();

  /// Called at each frame of a battle with the view of the battle: it moves the
  /// white glow.
  static void Update(uptr view);

  /// The model that glows now, or 0.
  static uptr GetGlowModel();

  /// The strength of the glow, from 0 to 1.
  static f32 GetGlow();
};
} // namespace battle
