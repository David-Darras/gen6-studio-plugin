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

#include "renderer/patch/crystal_texture.h"

#include <3ds.h>

#include "renderer/constant/texture_format.h"
#include "renderer/native/h3d_model.h"
#include "renderer/patch/texture_pixels.h"
#include "system/native/graphics.h"

namespace renderer {

namespace {
/// The textures that already have facets: their pixels and a number made from them.
struct Done {
  const u8* pixels;
  u32 hash;
};
constexpr u32 kMaxDone = 24;
Done done[kMaxDone];
u32 next_done = 0;
const H3dModel* reported = nullptr;

/// The game draws the textures of a battle model again (at a hit, for example):
/// the facets go away. A look at each frame costs too much.
constexpr u32 kWait = 30;
u32 wait = 0; ///< The frames before the next look at the textures.

u32 table_offset = 0; ///< The place of the table of the textures in a model.

bool IsSide(u32 side) { return side >= 8 && side <= 512 && (side & (side - 1)) == 0; }

bool IsData(uptr address) {
  return (address & 3) == 0 && sys::Graphics::IsDataAddress(address);
}

u8* ToCpuAddress(u32 physical);

/// The words of the texture of the first unit of a material, or false.
bool ReadTexture(const H3dModel* model, u32 offset, u32 material, u32* words) {
  const uptr table = *reinterpret_cast<const uptr*>(reinterpret_cast<uptr>(model) + offset);
  if (!IsData(table) || !IsData(table + material * 16 + 12)) return false;
  const uptr object = *reinterpret_cast<const uptr*>(table + material * 16 + 4);
  if (!IsData(object) || !IsData(object + 12)) return false;
  for (u32 i = 0; i < 4; i++) words[i] = reinterpret_cast<const u32*>(object)[i];
  return ToCpuAddress(words[1]) != nullptr && IsSide(words[2] >> 16) &&
         IsSide(words[2] & 0xFFFF) && (words[3] & 0xFF) <= 13;
}

/// The table is not at the same place in every game: it is the place where the
/// most materials have a texture that makes sense.
u32 FindTable(const H3dModel* model, u32 materials) {
  u32 best = 0;
  u32 best_count = 0;
  for (u32 offset = 0x40; offset <= 0xE0; offset += 4) {
    u32 count = 0;
    for (u32 material = 0; material < materials; material++) {
      u32 words[4];
      if (ReadTexture(model, offset, material, words)) count++;
    }
    if (count > best_count) {
      best = offset;
      best_count = count;
    }
  }
  return best;
}

u8* ToCpuAddress(u32 physical) {
  if (physical >= 0x18000000 && physical < 0x18600000) {
    return reinterpret_cast<u8*>(physical + 0x07000000);
  }
  if (physical >= 0x20000000 && physical < 0x28000000) {
    return reinterpret_cast<u8*>(physical - 0x0C000000);
  }
  return nullptr;
}

u32 Hash(const u8* data, u32 size) {
  u32 hash = 2166136261u;
  for (u32 i = 0; i < size; i += 61) hash = (hash ^ data[i]) * 16777619u;
  return hash;
}

/// The shade of the facet of a place (in blocks of 4 x 4 pixels): from -1 to 1.
f32 Facet(u32 x, u32 y, u32 size) {
  const u32 cell_x = x / size;
  const u32 cell_y = y / size;
  // Each square is cut in two triangles, one way or the other.
  const u32 turn = (cell_x + cell_y) & 1;
  const u32 local_x = turn != 0 ? size - 1 - x % size : x % size;
  const u32 half = local_x + y % size >= size ? 1 : 0;
  const u32 mix = (cell_x * 73856093u ^ cell_y * 19349663u ^ half * 83492791u) * 2654435761u;
  static const f32 kShades[8] = {-0.9f, 0.55f, -0.35f, 1.0f, 0.1f, -0.6f, 0.75f, -0.1f};
  return kShades[mix >> 29];
}

/// A channel from 0 to 1 with the color and the shade of its facet.
f32 Shade(f32 value, f32 color, f32 shade) {
  // Toward the color, lighter, then the facet: dark ones and near white ones.
  f32 next = value * 0.62f + color * 0.30f + 0.08f + shade * 0.20f;
  if (shade > 0.7f) next += 0.18f;
  return next < 0.0f ? 0.0f : (next > 1.0f ? 1.0f : next);
}

/// The two base colors of a block of ETC1 (the 3DS keeps its 8 bytes backwards).
void ShadeEtc1(u8* block, const Color& color, f32 shade) {
  const bool is_difference = (block[4] & 2) != 0;
  const f32 channels[3] = {color.r, color.g, color.b};
  for (u32 c = 0; c < 3; c++) {
    u8& byte = block[7 - c];
    if (is_difference) {
      const s32 base = byte >> 3;
      s32 delta = byte & 7;
      if (delta >= 4) delta -= 8;
      const s32 next = static_cast<s32>(Shade(base / 31.0f, channels[c], shade) * 31.0f + 0.5f);
      if (next + delta < 0 || next + delta > 31) delta = 0;
      byte = static_cast<u8>((next << 3) | (delta & 7));
    } else {
      const s32 high = static_cast<s32>(Shade((byte >> 4) / 15.0f, channels[c], shade) * 15.0f + 0.5f);
      const s32 low = static_cast<s32>(Shade((byte & 15) / 15.0f, channels[c], shade) * 15.0f + 0.5f);
      byte = static_cast<u8>((high << 4) | low);
    }
  }
}

void ShadeEtc1Levels(u8* pixels, u32 width, u32 height, u32 levels, bool has_alpha,
                     const Color& color) {
  const u32 block_size = has_alpha ? 16 : 8;
  const u32 cell = width / 40 > 2 ? width / 40 : 2;
  u8* data = pixels;
  for (u32 level = 0; level < levels && (width >> level) >= 8 && (height >> level) >= 8; level++) {
    const u32 tiles_x = (width >> level) / 8;
    const u32 count = tiles_x * ((height >> level) / 8) * 4;
    for (u32 i = 0; i < count; i++) {
      const u32 tile = i / 4;
      const u32 x = (tile % tiles_x) * 2 + (i & 1);
      const u32 y = (tile / tiles_x) * 2 + ((i >> 1) & 1);
      // The color part is the second half of a block with alpha.
      ShadeEtc1(data + i * block_size + (has_alpha ? 8 : 0), color, Facet(x << level, y << level, cell));
    }
    data += count * block_size;
  }
  svcFlushProcessDataCache(CUR_PROCESS_HANDLE, reinterpret_cast<u32>(pixels),
                           static_cast<u32>(data - pixels));
}

void ShadePixels(const TextureTarget& target, const Color& color) {
  const u32 cell = target.width / 40 > 2 ? target.width / 40 : 2;
  for (u32 y = 0; y < target.height; y++) {
    for (u32 x = 0; x < target.width; x++) {
      u8 rgba[4];
      TexturePixels::ReadPixel(target, x, y, rgba);
      const f32 shade = Facet(x / 4, y / 4, cell);
      const f32 channels[3] = {color.r, color.g, color.b};
      for (u32 c = 0; c < 3; c++) {
        rgba[c] = static_cast<u8>(Shade(rgba[c] / 255.0f, channels[c], shade) * 255.0f);
      }
      TexturePixels::WritePixel(target, x, y, rgba);
    }
  }
  TexturePixels::Flush(target);
}
u32 GetMaterialCount(const H3dModel* model) {
  const s32 count = const_cast<H3dModel*>(model)->GetMaterialCount();
  return count > 0 && count < 512 ? static_cast<u32>(count) : 0;
}

} // namespace

void CrystalTexture::Reset() {
  reported = nullptr;
  wait = 0;
  for (Done& one : done) one = {nullptr, 0};
}

void CrystalTexture::Apply(const H3dModel* model, const Color& color) {
  if (model == reported && wait != 0) {
    wait--;
    return;
  }
  wait = kWait;
  const u32 materials = GetMaterialCount(model);
  if (model != reported) {
    reported = model;
    table_offset = FindTable(model, materials);
  }
  if (table_offset == 0) return;
  for (u32 material = 0; material < materials; material++) {
    u32 words[4];
    if (!ReadTexture(model, table_offset, material, words)) continue;
    const u32 width = words[2] >> 16;
    const u32 height = words[2] & 0xFFFF;
    const u8 format = static_cast<u8>(words[3] & 0xFF);
    u32 levels = (words[3] >> 8) & 0xFF;
    if (levels == 0 || levels > 8) levels = 1;
    u8* pixels = ToCpuAddress(words[1]);
    const bool is_etc = format >= static_cast<u8>(TextureFormat::kEtc1);
    if (!is_etc && !TexturePixels::IsFormatSupported(format)) continue;
    TextureTarget target;
    target.width = width;
    target.height = height;
    target.format = format;
    target.pixels = pixels;
    const u32 size = is_etc ? width * height / (format == static_cast<u8>(TextureFormat::kEtc1) ? 2 : 1)
                            : target.GetSize();
    const u32 hash = Hash(pixels, size);
    bool is_done = false;
    for (const Done& one : done) {
      if (one.pixels == pixels && one.hash == hash) is_done = true;
    }
    if (is_done) continue;
    if (is_etc) {
      ShadeEtc1Levels(pixels, width, height, levels,
                      format == static_cast<u8>(TextureFormat::kEtc1a4), color);
    } else {
      ShadePixels(target, color);
    }
    // One place for each texture: the list does not fill with old drawings.
    Done* slot = nullptr;
    for (Done& one : done) {
      if (one.pixels == pixels) slot = &one;
    }
    if (slot == nullptr) {
      slot = &done[next_done];
      next_done = (next_done + 1) % kMaxDone;
    }
    *slot = {pixels, Hash(pixels, size)};
  }
}

} // namespace renderer
