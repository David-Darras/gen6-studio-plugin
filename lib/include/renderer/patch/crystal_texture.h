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

namespace renderer {
struct H3dModel;

/**
 * @brief Draws crystal facets in the textures of a model: each small triangle
 * takes its own shade of a color.
 *
 * The textures of the model in memory change. There is no way back: use it on a
 * model that the game loads again later, as the model of a battle.
 */
class CrystalTexture {
public:
  /// Changes the textures of the model that are not changed yet. Call it at
  /// each frame: the game can load them again.
  static void Apply(const H3dModel* model, const Color& color);

  /// Forgets the models. Call at the start of a battle.
  static void Reset();
};

} // namespace renderer
