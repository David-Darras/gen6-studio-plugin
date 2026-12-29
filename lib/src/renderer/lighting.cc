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

#include "renderer/patch/lighting.h"

#include "battle/patch/dynamax.h"
#include "battle/patch/terastallize.h"
#include "core/hook.h"
#include "renderer/address.h"

namespace renderer {

namespace {
core::Hook<void(void*, f32, f32, f32)> change_outline_scale_hook;
core::Hook<void(void*, f32, f32, f32, f32)> change_outline_color_hook;
/// The last color of the outlines that the game asked for.
f32 game_outline_color[4] = {0.0f, 0.0f, 0.0f, 1.0f};

/// True when the user chose a color for the outlines.
bool HasOutlineColor() {
  const Color& color = Lighting::GetInstance().outline_color;
  return color.r > 0.0f || color.g > 0.0f || color.b > 0.0f;
}
core::Hook<void(void*, Color*)> change_ambient_light_color_hook;
core::Hook<void(void*, Color*)> change_diffuse_light_color_hook;
/// The last light of the game and the object that the game gave with it: they
/// give the light back at once when a setting stops.
void* ambient_manager = nullptr;
void* diffuse_manager = nullptr;
Color game_ambient = Color(1, 1, 1, 1);
Color game_diffuse = Color(1, 1, 1, 1);

/// Where the outline object of the game keeps its kind of outline.
constexpr u32 kOutlineKindOffset = 0x1D0;
/// The two kinds that use the depth of the picture. The overworld and its
/// event scenes use them. Another width than 1 erases these outlines.
constexpr u8 kInsideOutline = 4;
constexpr u8 kDoubleOutline = 5;
constexpr f32 kGameOutlineWidth = 1.0f;

/// The light that the scene gets: a little purple while a Pokémon is big, but
/// not dark.
/// The settings of the player do not change.
Color SceneColor(const Color& color) {
  if (battle::Terastallize::GetModel() != 0) {
    return Color(color.r * 0.70f, color.g * 0.70f, color.b * 0.85f, color.a);
  }
  if (battle::Dynamax::GetBigModel() == 0) return color;
  return Color(color.r, color.g * 0.82f, color.b, color.a);
}
} // namespace

void Lighting::ResetAmbient() {
  use_ambient_light = false;
  if (ambient_manager != nullptr) {
    ambient_color = game_ambient;
    change_ambient_light_color_hook(ambient_manager, &ambient_color);
  }
}

void Lighting::ResetDiffuse() {
  use_diffuse_light = false;
  if (diffuse_manager != nullptr) {
    diffuse_color = game_diffuse;
    change_diffuse_light_color_hook(diffuse_manager, &diffuse_color);
  }
}

void Lighting::Apply() {
  auto& ctx = GetInstance();
  if (ambient_manager != nullptr) {
    Color color = SceneColor(ctx.use_ambient_light ? ctx.ambient_color : game_ambient);
    change_ambient_light_color_hook(ambient_manager, &color);
  }
  if (diffuse_manager != nullptr) {
    Color color = SceneColor(ctx.use_diffuse_light ? ctx.diffuse_color : game_diffuse);
    change_diffuse_light_color_hook(diffuse_manager, &color);
  }
}

void Lighting::Initialize() {
  change_outline_scale_hook.Install(address::kChangeOutlineScale,
                                    ChangeOutlineScaleHook);
  // The overworld sets its own color again after a change of the outlines.
  change_outline_color_hook.Install(
      address::kChangeOutlineColor,
      [](void* outline_manager, f32 r, f32 g, f32 b, f32 a) {
        game_outline_color[0] = r;
        game_outline_color[1] = g;
        game_outline_color[2] = b;
        game_outline_color[3] = a;
        auto& ctx = GetInstance();
        if (HasOutlineColor()) {
          r = ctx.outline_color.r;
          g = ctx.outline_color.g;
          b = ctx.outline_color.b;
        }
        change_outline_color_hook(outline_manager, r, g, b, a);
      });
  change_ambient_light_color_hook.Install(address::kChangeAmbientLightColor,
                                          ChangeAmbientLightColorHook);
  change_diffuse_light_color_hook.Install(address::kChangeDiffuseLightColor,
                                          ChangeDiffuseLightColorHook);
}

void Lighting::ChangeOutlineScaleHook(void* outline_manager, f32 screen_width,
                                  f32 screen_height, f32 scale) {
  auto& ctx = GetInstance();
  static bool had_color = false;

  const bool has_color = HasOutlineColor();
  if (has_color) {
    change_outline_color_hook(outline_manager, ctx.outline_color.r,
                              ctx.outline_color.g, ctx.outline_color.b,
                              game_outline_color[3]);
  } else if (had_color) {
    // The color of the game again.
    change_outline_color_hook(outline_manager, game_outline_color[0],
                              game_outline_color[1], game_outline_color[2],
                              game_outline_color[3]);
  }
  had_color = has_color;

  f32 width = ctx.outline_scale;
  const u8 kind = static_cast<const u8*>(outline_manager)[kOutlineKindOffset];
  bool keeps_game_width = kind == kInsideOutline || kind == kDoubleOutline;
#ifdef GAME_XY
  // The overworld and the battles of X and Y use these outlines: the width of
  // the user goes to them too.
  keeps_game_width = false;
#endif
  // Not `scale`: the game can give back a width that this hook changed.
  if (keeps_game_width && width > 0.0f) width = kGameOutlineWidth;
  change_outline_scale_hook(outline_manager, screen_width, screen_height,
                            width);
}

void Lighting::ChangeAmbientLightColorHook(void* light_manager, Color* color) {
  battle::Dynamax::OnLightChange();
  auto& ctx = GetInstance();
  ambient_manager = light_manager;
  game_ambient = *color;

  if (!ctx.use_ambient_light) {
    ctx.ambient_color = *color;
  }

  Color shown = SceneColor(ctx.ambient_color);
  change_ambient_light_color_hook(light_manager, &shown);
}

void Lighting::ChangeDiffuseLightColorHook(void* light_manager, Color* color) {
  battle::Dynamax::OnLightChange();
  auto& ctx = GetInstance();
  diffuse_manager = light_manager;
  game_diffuse = *color;

  if (!ctx.use_diffuse_light) {
    ctx.diffuse_color = *color;
  }

  Color shown = SceneColor(ctx.diffuse_color);
  change_diffuse_light_color_hook(light_manager, &shown);
}

} // namespace renderer
