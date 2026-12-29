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

namespace renderer {
struct H3dModel;

struct TextureTarget {
  const H3dModel* model = nullptr;
  u32 material = 0;
  u32 unit = 0;
  uptr object = 0; ///< The texture object of the game: it tells when the game changes it.
  u8* pixels = nullptr;
  u32 width = 0;
  u32 height = 0;
  u8 format = 0; ///< A value of TextureFormat.
  u8 mipmap_count = 1;

  u32 GetBytesPerPixel() const;
  u32 GetSize() const { return width * height * GetBytesPerPixel(); }
};

/**
 * @brief Reads and writes the pixels of the textures of the 3D models.
 *
 * The game makes the textures of the Pokémon while it runs, in the memory of
 * the GPU. The editor reads the address, the size and the format of such a
 * texture from the model, and it reads and writes the pixels in place. The
 * pixels have the native format of the GPU: tiles of 8 x 8 pixels, the pixels
 * of a tile in Morton order, and the rows from the bottom of the image. The
 * functions of this class hide it: the pixel (0, 0) is the top-left pixel.
 *
 * Only the first level of the texture changes. The formats with a fixed
 * color count (the ETC1 formats) are not supported. ORAS only.
 *
 * The editor can keep a changed texture on the SD card, in the folder
 * sdmc:/gen6-studio/<title id>/plugin/textures. A file is named after the original pixels of the
 * texture (a hash of them), so that any model with the same texture gets the
 * change again when the game makes it.
 */
class TexturePixels {
public:
  static constexpr u32 kMaxSide = 256;

  static bool IsFormatSupported(u8 format);

  /// Reads a pixel. `rgba` receives four bytes. y = 0 is the top row.
  static void ReadPixel(const TextureTarget& target, u32 x, u32 y, u8* rgba);

  /// Writes a pixel. The format keeps less bits than 8 for some formats.
  static void WritePixel(const TextureTarget& target, u32 x, u32 y,
                         const u8* rgba);

  /// Writes the cache of the CPU to the memory: the GPU reads the memory.
  static void Flush(const TextureTarget& target);

};

} // namespace renderer
