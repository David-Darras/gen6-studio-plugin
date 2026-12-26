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
 * @file character_colors.h
 * @brief The colors of the character of X and Y that the Player page of Gen6 Studio changes.
 *
 * The game keeps in its code the colors of the skin, of the hair, of the eyes and of the make-up that
 * an outfit can have. Gen6 Studio writes `player/colors.bin`: the same colors, three bytes (red,
 * green, blue) for each, first the girl then the boy. The plugin puts them over the colors of the game.
 */

#pragma once

namespace core {

class StudioCharacterColors {
 public:
  /// Reads the file and changes the colors. Without the file, the game keeps its colors. X and Y only.
  static void Load();
  /// Reads the file again, after a change of Gen6 Studio. Without the file, the
  /// colors of the game come back.
  static void Reload();
};

} // namespace core
