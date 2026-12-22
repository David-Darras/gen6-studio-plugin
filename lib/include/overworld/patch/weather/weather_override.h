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
 * @file weather_override.h
 * @brief Changes the weather of the overworld.
 */

#pragma once

#include <type_traits>

#include "common.h"
#include "overworld/constant/weather.h"

namespace overworld {
class WeatherManager;

/// The settings of overworld::WeatherOverride.
struct WeatherOverrideSettings {
  bool keep_weather_indoors = false; ///< true: the weather continues in the buildings.
  bool ignore_zone_weather = false; ///< true: the maps do not change the weather.
};
static_assert(std::is_standard_layout<WeatherOverrideSettings>::value,
              "WeatherOverrideSettings must have standard layout");

/// Changes the weather of the overworld.
struct WeatherOverride : public WeatherOverrideSettings {
  MAKE_SINGLETON(WeatherOverride)

  static void Initialize();

#ifdef GAME_XY
  /// Keeps a weather until Release(). A weather that the game keeps itself
  /// (the story does this) stays.
  void Force(WeatherManager& manager, Weather weather);

  /// Gives the weather back to the maps, when Force() keeps it.
  void Release(WeatherManager& manager);

  /// Returns true in a place that has no weather (a building).
  bool IsIndoors() const { return is_indoors_; }
#endif

private:
  static Weather PickWeather(WeatherManager* manager, u16 zone_id,
                             Weather weather);
  static void UpdateZoneWeatherHook(WeatherManager* self, u16 zone_id,
                                    Weather weather);
  static void UpdateAreaWeatherHook(WeatherManager* self, u16 zone_id,
                                    Weather weather);
#ifdef GAME_XY
  static void SetZoneHook(WeatherManager* self, u16 zone_id, u32 list_idx,
                          u32 wind_id, u32 arg4);

  /// Returns true when the weather that the game keeps is the one of Force().
  bool IsOurWeather(WeatherManager& manager) const;

  Weather forced_ = Weather::kNone;
  bool owns_force_ = false;
  bool is_indoors_ = false;
#endif
};
} // namespace overworld
