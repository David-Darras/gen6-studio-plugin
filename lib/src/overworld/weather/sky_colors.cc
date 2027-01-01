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

#include "overworld/patch/weather/sky_colors.h"

#ifdef GAME_XY
#include "core/hook.h"
#include "overworld/address.h"
#include "system/native/file.h"
#endif

namespace overworld {

#ifdef GAME_XY
namespace {
/// The moments of the day of the game: night, morning, day, evening, then the
/// change from each one to the next one.
constexpr u32 kMoments = 4;
constexpr u32 kSky = 0;
constexpr u32 kHorizon = 1;

u8 sky_colors[kMoments][2][3];

core::Hook<void(void*, f32*, const u8*, const u8*)> get_sky_color_hook;
core::Hook<void(void*, f32*, const u8*)> get_horizon_color_hook;

/// Gives the color of a moment of the game. `period` has the moment in its first
/// byte, then the rate of a change (a float at +4).
void Pick(f32* color, const u8* period, u32 part) {
  const u32 moment = period[0];
  if (moment >= kMoments * 2) return;
  const u32 from = moment % kMoments;
  const u32 to = moment < kMoments ? from : (from + 1) % kMoments;
  const f32 rate =
      moment < kMoments ? 0.0f : *reinterpret_cast<const f32*>(period + 4);
  for (u32 i = 0; i < 3; i++) {
    const f32 a = sky_colors[from][part][i];
    const f32 b = sky_colors[to][part][i];
    color[i] = (a + (b - a) * rate) / 255.0f;
  }
  color[3] = 1.0f;
}

/// True for the weathers that make the sky of the game gray.
bool IsCloudy(u8 weather) { return weather >= 13 && weather <= 20; }

void GetSkyColorHook(void* sky, f32* color, const u8* period,
                     const u8* weather) {
  get_sky_color_hook(sky, color, period, weather);
  // The weather: the type, then the type before it.
  if (!IsCloudy(weather[0]) && !IsCloudy(weather[1])) {
    Pick(color, period, kSky);
  }
}

void GetHorizonColorHook(void* sky, f32* color, const u8* period) {
  get_horizon_color_hook(sky, color, period);
  Pick(color, period, kHorizon);
}
} // namespace
#endif

void SkyColors::Initialize() {
#ifdef GAME_XY
  if (sys::File::ReadAll(GEN6_STUDIO_FOLDER u"/sky/colors.bin", sky_colors,
                         sizeof(sky_colors)) != sizeof(sky_colors)) {
    return;
  }
  get_sky_color_hook.Install(address::kGetSkyColor, GetSkyColorHook);
  get_horizon_color_hook.Install(address::kGetHorizonColor,
                                 GetHorizonColorHook);
#endif
}

} // namespace overworld
