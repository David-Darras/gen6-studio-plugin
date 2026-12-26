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

#include "pokemon/patch/model/smooth_icons.h"
#include "core/game.h"

#include "core/hook.h"
#include "core/utils.h"
#include "pokemon/address.h"
#include "system/native/file.h"

namespace pokemon {
namespace {

constexpr const c16* kIconList = GEN6_STUDIO_FOLDER u"/species/icon/index.bin";

/// The footer of an image: its signature "CLIM", the offset of the number of
/// its format and the offset of the size of its pixels.
constexpr u32 kFooterSignature = 0x4D494C43;
constexpr u32 kFooterFormat = 32;
constexpr u32 kFooterSize = 36;
constexpr u32 kFooterLength = 40;
constexpr u32 kFooterWidth = 28;
constexpr u32 kFormatRgba5551 = 7;
constexpr u32 kFormatRgba4 = 8;

/// An icon before the game expands it: the kind (2: a palette of 16-bit
/// colors), the number of colors, then the colors.
constexpr u16 kPaletteKind = 2;
constexpr u32 kMaxColors = 256;
/// The size of the pixels after the expansion: 64 x 32, 16 bits each.
constexpr u32 kPixelsSize = 64 * 32 * sizeof(u16);
/// The width and the height of an icon: 40 x 30.
constexpr u32 kIconDimensions = 40 | (30 << 16);

/// Changes a color from RGBA4 to RGBA5551. A color that is at least half
/// opaque stays.
u16 ToRgba5551(u16 color) {
  const u16 r = (color >> 12) & 0xF;
  const u16 g = (color >> 8) & 0xF;
  const u16 b = (color >> 4) & 0xF;
  const u16 a = (color >> 3) & 1;
  return ((r << 1 | r >> 3) << 11) | ((g << 1 | g >> 3) << 6) |
         ((b << 1 | b >> 3) << 1) | a;
}

/// The function of the game that makes a texture from a file in memory: the
/// texture, the file, its size and the flags.
core::Hook<void*(void*, u8*, u32, u32)> texture_hook;

/// Changes a color from RGBA5551 to RGBA4.
u16 ToRgba4(u16 color) {
  const auto scale = [](u32 value) { return (value * 15 + 15) / 31; };
  const u16 r = scale((color >> 11) & 0x1F);
  const u16 g = scale((color >> 6) & 0x1F);
  const u16 b = scale((color >> 1) & 0x1F);
  return (r << 12) | (g << 8) | (b << 4) | ((color & 1) != 0 ? 0xF : 0);
}

/// The game puts a new icon in the memory of the old one, and it sends a
/// texture again only when its address changes: it does not look at the
/// format. When an icon of the game (RGBA5551) and one of the studio (RGBA4)
/// are in the same place one after the other, the picture is wrong. So the
/// icons of the game take the format of the icons of the studio.
void* TextureHook(void* texture, u8* data, u32 size, u32 flags) {
  if (data != nullptr && size == kPixelsSize + kFooterLength) {
    u8* footer = data + size - kFooterLength;
    u32* format = reinterpret_cast<u32*>(footer + kFooterFormat);
    u16* words = reinterpret_cast<u16*>(data);
    if (*reinterpret_cast<const u32*>(footer) == kFooterSignature &&
        *reinterpret_cast<const u32*>(footer + kFooterWidth) ==
            kIconDimensions &&
        *format == kFormatRgba5551 && words[0] == kPaletteKind &&
        words[1] <= kMaxColors) {
      for (u32 i = 0; i < words[1]; i++) {
        words[2 + i] = ToRgba4(words[2 + i]);
      }
      *format = kFormatRgba4;
    }
  }
  return texture_hook(texture, data, size, flags);
}

/// An image that the game reads: its pixels, and the place of their size in
/// the footer of the file.
struct Image {
  u16* pixels;
  u32 unknown;
  const u32* size;
};

#ifdef GAME_ORAS
/// The function of the game for the dark icon: the image, a work buffer and
/// the size of the buffer.
core::Hook<void(const Image*, u16*, u32)> dark_hook;
#endif
/// The function of the game for the icons of the 3D screens: the image and the
/// heap of the work buffer.
core::Hook<void(const Image*, void*)> model_hook;

/// True when the file of the image has the format RGBA4.
bool IsSmooth(const Image* image) {
  const u8* footer =
      reinterpret_cast<const u8*>(image->size) - kFooterSize;
  return *reinterpret_cast<const u32*>(footer) == kFooterSignature &&
         *reinterpret_cast<const u32*>(footer + kFooterFormat) == kFormatRgba4;
}

#ifdef GAME_ORAS
/// The game darkens the colors as RGBA5551. For an RGBA4 icon, this one
/// halves the red, the green and the blue, and keeps the transparency.
void DarkHook(const Image* image, u16* work, u32 work_size) {
  if (!IsSmooth(image)) {
    dark_hook(image, work, work_size);
    return;
  }
  core::GameFunction<void(const Image*, u16*, u32)>::Call(
      address::kExpandIcon, image, work, work_size);
  const u32 count = *image->size / sizeof(u16);
  for (u32 i = 0; i < count; i++) {
    const u16 pixel = image->pixels[i];
    image->pixels[i] = ((pixel >> 1) & 0x7770) | (pixel & 0x000F);
  }
}
#endif

/// These screens read the texture as RGBA5551: an RGBA4 icon changes to this
/// format. A pixel that is at least half opaque stays.
void ModelHook(const Image* image, void* heap) {
  const bool is_smooth = IsSmooth(image);
  model_hook(image, heap);
  if (!is_smooth) return;
  const u32 count = *image->size / sizeof(u16);
  for (u32 i = 0; i < count; i++) {
    image->pixels[i] = ToRgba5551(image->pixels[i]);
  }
}

} // namespace

void SmoothIcons::Load() {
  static bool is_installed = false;
  if (is_installed) return;
  // Without icons of the studio, the game stays as it is.
  // plugin::InitializeEngine() mounted the SD card.
  sys::File file;
  file.Open(kIconList, sys::File::kRead);
  if (!file.IsOpen()) return;
  file.Close();
  is_installed = true;
  texture_hook.Install(address::kCreateTexture, TextureHook);
  model_hook.Install(address::kExpandModelIcon, ModelHook);
#ifdef GAME_ORAS
  dark_hook.Install(address::kExpandDarkIcon, DarkHook);
#endif
}

} // namespace pokemon
