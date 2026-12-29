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

#include "renderer/patch/texture_pixels.h"

#include <algorithm>
#include <iterator>
#include <3ds.h>

#include "core/utils.h"
#include "renderer/address.h"
#include "renderer/constant/texture_format.h"

namespace renderer {

namespace {
// Returns the address of GPU memory for the CPU, or 0. The GPU reads the
// physical addresses: VRAM and the linear memory (FCRAM).
u8* ToCpuAddress(u32 physical) {
  if (physical >= 0x18000000 && physical < 0x18600000) {
    return reinterpret_cast<u8*>(physical + 0x07000000);
  }
  if (physical >= 0x20000000 && physical < 0x28000000) {
    return reinterpret_cast<u8*>(physical - 0x0C000000);
  }
  return nullptr;
}

bool IsPowerOfTwo(u32 value) { return value != 0 && (value & (value - 1)) == 0; }

// The position of a pixel: the bits of x and y alternate inside a tile of 8 x 8.
u32 GetPixelIndex(const TextureTarget& target, u32 x, u32 y) {
  // The rows start from the bottom of the image.
  const u32 row = target.height - 1 - y;
  const u32 in_tile = (x & 1) | ((row & 1) << 1) | ((x & 2) << 1) |
                      ((row & 2) << 2) | ((x & 4) << 2) | ((row & 4) << 3);
  const u32 tile = (row / 8) * (target.width / 8) + x / 8;
  return tile * 64 + in_tile;
}

u8 Expand(u32 value, u32 bits) {
  switch (bits) {
    case 4: return static_cast<u8>(value * 17);
    case 5: return static_cast<u8>((value << 3) | (value >> 2));
    default: return static_cast<u8>((value << 2) | (value >> 4)); // 6 bits.
  }
}
} // namespace

u32 TextureTarget::GetBytesPerPixel() const {
  switch (static_cast<TextureFormat>(format)) {
    case TextureFormat::kRgba8: return 4;
    case TextureFormat::kRgb8: return 3;
    case TextureFormat::kL8: return 1;
    default: return 2;
  }
}

bool TexturePixels::IsFormatSupported(u8 format) {
  switch (static_cast<TextureFormat>(format)) {
    case TextureFormat::kRgba8:
    case TextureFormat::kRgb8:
    case TextureFormat::kRgba5551:
    case TextureFormat::kRgb565:
    case TextureFormat::kRgba4:
    case TextureFormat::kL8:
      return true;
    default:
      return false;
  }
}

void TexturePixels::ReadPixel(const TextureTarget& target, u32 x, u32 y,
                              u8* rgba) {
  const u32 bytes = target.GetBytesPerPixel();
  const u8* data = target.pixels + GetPixelIndex(target, x, y) * bytes;
  rgba[3] = 255;
  switch (static_cast<TextureFormat>(target.format)) {
    case TextureFormat::kRgba8:
      rgba[3] = data[0];
      rgba[2] = data[1];
      rgba[1] = data[2];
      rgba[0] = data[3];
      break;
    case TextureFormat::kRgb8:
      rgba[2] = data[0];
      rgba[1] = data[1];
      rgba[0] = data[2];
      break;
    case TextureFormat::kRgba5551: {
      const u32 v = data[0] | (data[1] << 8);
      rgba[0] = Expand((v >> 11) & 31, 5);
      rgba[1] = Expand((v >> 6) & 31, 5);
      rgba[2] = Expand((v >> 1) & 31, 5);
      rgba[3] = (v & 1) ? 255 : 0;
      break;
    }
    case TextureFormat::kRgb565: {
      const u32 v = data[0] | (data[1] << 8);
      rgba[0] = Expand((v >> 11) & 31, 5);
      rgba[1] = Expand((v >> 5) & 63, 6);
      rgba[2] = Expand(v & 31, 5);
      break;
    }
    case TextureFormat::kRgba4: {
      const u32 v = data[0] | (data[1] << 8);
      rgba[0] = Expand((v >> 12) & 15, 4);
      rgba[1] = Expand((v >> 8) & 15, 4);
      rgba[2] = Expand((v >> 4) & 15, 4);
      rgba[3] = Expand(v & 15, 4);
      break;
    }
    default: // L8
      rgba[0] = rgba[1] = rgba[2] = data[0];
      break;
  }
}

void TexturePixels::WritePixel(const TextureTarget& target, u32 x, u32 y,
                               const u8* rgba) {
  const u32 bytes = target.GetBytesPerPixel();
  u8* data = target.pixels + GetPixelIndex(target, x, y) * bytes;
  const u32 r = rgba[0];
  const u32 g = rgba[1];
  const u32 b = rgba[2];
  const u32 a = rgba[3];
  switch (static_cast<TextureFormat>(target.format)) {
    case TextureFormat::kRgba8:
      data[0] = static_cast<u8>(a);
      data[1] = static_cast<u8>(b);
      data[2] = static_cast<u8>(g);
      data[3] = static_cast<u8>(r);
      break;
    case TextureFormat::kRgb8:
      data[0] = static_cast<u8>(b);
      data[1] = static_cast<u8>(g);
      data[2] = static_cast<u8>(r);
      break;
    case TextureFormat::kRgba5551: {
      const u32 v = ((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) |
                    (a >= 128 ? 1 : 0);
      data[0] = static_cast<u8>(v);
      data[1] = static_cast<u8>(v >> 8);
      break;
    }
    case TextureFormat::kRgb565: {
      const u32 v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
      data[0] = static_cast<u8>(v);
      data[1] = static_cast<u8>(v >> 8);
      break;
    }
    case TextureFormat::kRgba4: {
      const u32 v = ((r >> 4) << 12) | ((g >> 4) << 8) | ((b >> 4) << 4) |
                    (a >> 4);
      data[0] = static_cast<u8>(v);
      data[1] = static_cast<u8>(v >> 8);
      break;
    }
    default: // L8
      data[0] = static_cast<u8>((r * 77 + g * 150 + b * 29) >> 8);
      break;
  }
}

void TexturePixels::Flush(const TextureTarget& target) {
  svcFlushProcessDataCache(CUR_PROCESS_HANDLE,
                           reinterpret_cast<u32>(target.pixels),
                           target.GetSize());
}

} // namespace renderer
