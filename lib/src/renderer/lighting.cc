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

/// Where the outline object of the game keeps its kind of outline.
constexpr u32 kOutlineKindOffset = 0x1D0;
/// The two kinds that use the depth of the picture. The overworld and its
/// event scenes use them. Another width than 1 erases these outlines.
constexpr u8 kInsideOutline = 4;
constexpr u8 kDoubleOutline = 5;
constexpr f32 kGameOutlineWidth = 1.0f;

/// True when the user chose a color for the outlines.
bool HasOutlineColor() {
  const Color& color = Lighting::GetInstance().outline_color;
  return color.r > 0.0f || color.g > 0.0f || color.b > 0.0f;
}

// The inside outline, alone or in the double outline, only darkens the picture:
// its two materials multiply their color by zero. With a color of the user,
// they give out this color and blend it in the usual way.
constexpr u32 kOutlineModelsOffset = 0x180;
constexpr u32 kOutlineKindCount = 6;
constexpr u32 kModelResourceVtableSlot = 9;
constexpr u32 kModelMaterialsOffset = 0x164;
constexpr u32 kMaterialResourceOffset = 0x3C;
/// "MTOB", the mark of the resource of a material.
constexpr u32 kMaterialMark = 0x424F544D;

/// The words of a resource of a material that change for one of the two passes.
struct OutlinePass {
  u32 blend;          ///< The blend of the game.
  u32 colored_blend;  ///< The blend that shows the color.
  u32 stage;          ///< Offset of the combiner stage that gives the color.
  u32 header;         ///< The command of this stage.
};

constexpr u32 kBlendOffset = 0x148;

constexpr OutlinePass kOutlinePasses[2] = {
    {0x01100000, 0x01760000, 0x558, 0x804F00F8},
    {0x08E00000, 0x08670000, 0x53C, 0x804F00F0},
};

/// Gives the words of the stage of `material` (source, header, operand,
/// combine, color, scale) the color as their output, or the values of the game.
void PatchOutlineMaterial(u32* material, u32 pass_index, bool is_colored) {
  const OutlinePass& pass = kOutlinePasses[pass_index];
  u32& blend = material[kBlendOffset / 4];
  u32* stage = &material[pass.stage / 4];
  if (material[1] != kMaterialMark || stage[1] != pass.header) return;
  if (blend != pass.blend && blend != pass.colored_blend) return;

  // The values of the game of each pass, kept at the first change.
  static u32 game_words[2][4];
  static bool has_words[2] = {};
  if (blend == pass.blend) {
    game_words[pass_index][0] = stage[0];
    game_words[pass_index][1] = stage[2];
    game_words[pass_index][2] = stage[3];
    game_words[pass_index][3] = stage[5];
    has_words[pass_index] = true;
  }
  if (!has_words[pass_index]) return;

  const u32* game = game_words[pass_index];
  // RGB only: replace with the constant color. The alpha stays.
  stage[0] = is_colored ? (game[0] & ~0xFu) | 0xEu : game[0];
  stage[2] = is_colored ? game[1] & ~0xFu : game[1];
  stage[3] = is_colored ? game[2] & ~0xFFFFu : game[2];
  stage[5] = is_colored ? game[3] & ~0x3u : game[3];
  blend = is_colored ? pass.colored_blend : pass.blend;
}

void PatchInsideOutlines(void* outline_manager, bool is_colored) {
  auto* manager = static_cast<u8*>(outline_manager);
  for (u32 kind = kInsideOutline; kind < kOutlineKindCount; kind++) {
    for (u32 pass = 0; pass < 2; pass++) {
      void* model = *reinterpret_cast<void**>(manager + kOutlineModelsOffset +
                                              (kind * 3 + pass) * 4);
      if (model == nullptr) continue;
      auto get_resource = (*static_cast<u8* (***)(void*)>(model))
          [kModelResourceVtableSlot];
      u8* resource = get_resource(model);
      if (resource == nullptr) continue;
      u32* list = *reinterpret_cast<u32**>(resource + kModelMaterialsOffset);
      if (list == nullptr || list[0] == 0) continue;
      u32* material = *reinterpret_cast<u32**>(list[0] +
                                              kMaterialResourceOffset);
      if (material != nullptr) {
        PatchOutlineMaterial(material, pass, is_colored);
      }
    }
  }
}
core::Hook<void(void*, Color*)> change_ambient_light_color_hook;
core::Hook<void(void*, Color*)> change_diffuse_light_color_hook;
// In a battle, each Pokemon and each trainer has a light of its own: the light
// of the scene does not reach them. The game gives the colors of these lights
// when it makes the model. A color is 4 bytes: red, green, blue, alpha.
core::Hook<void(void*, const u8*)> set_model_ambient_hook;
core::Hook<void(void*, const u8*)> set_model_diffuse_hook;

void SetModelColor(core::Hook<void(void*, const u8*)>& hook, void* light,
                   const u8* game, bool is_frozen, const Color& color) {
  if (!is_frozen) {
    hook(light, game);
    return;
  }
  const auto to_byte = [](f32 value) {
    if (value <= 0.0f) return static_cast<u8>(0);
    if (value >= 1.0f) return static_cast<u8>(255);
    return static_cast<u8>(value * 255.0f + 0.5f);
  };
  const u8 user[4] = {to_byte(color.r), to_byte(color.g), to_byte(color.b),
                      game[3]};
  hook(light, user);
}
/// The last light of the game and the object that the game gave with it: they
/// give the light back at once when a setting stops.
void* ambient_manager = nullptr;
void* diffuse_manager = nullptr;
Color game_ambient = Color(1, 1, 1, 1);
Color game_diffuse = Color(1, 1, 1, 1);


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

namespace {
bool was_ambient_frozen = false;
bool was_diffuse_frozen = false;

void ChangeLight(bool& is_frozen, bool was_frozen, Color& color,
                 const Color& game) {
  if (is_frozen) return;
  if (was_frozen) {
    color = game;
  } else if (color.r != game.r || color.g != game.g || color.b != game.b) {
    is_frozen = true;
  }
}
} // namespace

void Lighting::RememberFrozen() {
  was_ambient_frozen = use_ambient_light;
  was_diffuse_frozen = use_diffuse_light;
}

void Lighting::OnMenuChange() {
  // Without a light of the game, there is no color to compare with.
  if (ambient_manager != nullptr) {
    ChangeLight(use_ambient_light, was_ambient_frozen, ambient_color,
                game_ambient);
  }
  if (diffuse_manager != nullptr) {
    ChangeLight(use_diffuse_light, was_diffuse_frozen, diffuse_color,
                game_diffuse);
  }
  RememberFrozen();
  Apply();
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
          a = 0.0f;
        }
        change_outline_color_hook(outline_manager, r, g, b, a);
      });
  change_ambient_light_color_hook.Install(address::kChangeAmbientLightColor,
                                          ChangeAmbientLightColorHook);
  change_diffuse_light_color_hook.Install(address::kChangeDiffuseLightColor,
                                          ChangeDiffuseLightColorHook);
  set_model_ambient_hook.Install(
      address::kLightSetAmbient, [](void* light, const u8* game) {
        auto& ctx = GetInstance();
        SetModelColor(set_model_ambient_hook, light, game,
                      ctx.use_ambient_light, ctx.ambient_color);
      });
  set_model_diffuse_hook.Install(
      address::kLightSetDiffuse, [](void* light, const u8* game) {
        auto& ctx = GetInstance();
        SetModelColor(set_model_diffuse_hook, light, game,
                      ctx.use_diffuse_light, ctx.diffuse_color);
      });
}

void Lighting::ChangeOutlineScaleHook(void* outline_manager, f32 screen_width,
                                  f32 screen_height, f32 scale) {
  auto& ctx = GetInstance();
  static bool had_color = false;

  const bool has_color = HasOutlineColor();
  PatchInsideOutlines(outline_manager, has_color);
  if (has_color) {
    change_outline_color_hook(outline_manager, ctx.outline_color.r,
                              ctx.outline_color.g, ctx.outline_color.b,
                              0.0f);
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
