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

#include <cmath>

#include "core/native/data_manager.h"
#include "core/module.h"
#include "core/native/process_manager.h"
#include "overworld/native/encounter_state.h"
#include "overworld/native/map_manager.h"
#include "overworld/native/model_manager.h"
#include "overworld/native/prop_model_manager.h"
#include "studio/map.h"
#include "overworld/native/weather_manager.h"
#include "overworld/native/world_layout.h"
#include "overworld/patch/files/day_care.h"
#include "overworld/patch/friend_safari.h"
#include "overworld/patch/overworld.h"
#include "overworld/patch/wild/wild_encounter.h"
#include "overworld/patch/player/healer_follower.h"
#include "overworld/patch/map/arrival_place.h"
#include "overworld/patch/map/map_character.h"
#include "overworld/patch/map/map_data_loader.h"
#include "overworld/constant/decoration.h"
#include "overworld/patch/map/placed_decorations.h"
#include "overworld/patch/map/tile_grid.h"
#include "overworld/patch/weather/weather_override.h"
#include "overworld/patch/weather/weather_states.h"
#include "overworld/patch/map/world_overlay.h"
#include "pokemon/patch/model/model_loader.h"
#include "core/patch/time_override.h"
#include "overworld/native/hidden_item.h"
#include "renderer/native/h3d_shader_model.h"
#include "system/native/sound.h"
#include "ui/log.h"
#include "core/patch/audio/music_lock.h"
#include "ui/main_application.h"
#include "ui/page/enum_names.h"
#include "ui/page/page_common.h"
#include "ui/page/pages.h"
#include "overworld/address.h"

namespace ui {
#include "overworld/data/tile.inc"
#include "overworld/data/decoration_names.inc"

#ifdef GAME_XY
static u8 forced_weather = 0;

static void ApplyForcedWeather(void*) {
  overworld::WeatherManager::GetInstance().ForceWeather(
      static_cast<overworld::Weather>(forced_weather),
      core::DataManager::GetInstance().GetSeason());
}

#endif

void LoadWeatherPage(MainApplication& app, void* args) {
#ifdef GAME_XY
  static const c8* WEATHERS[] = {
      "Sunny", "Sunny 2", "Sunny 3", "Sunny 4",
      "Sunny 5", "Sunny 6", "Sunny 7",
      "Sunny 8", "Sunny 9", "Sunny 10",
      "Sunny 11", "Sunny 12", "Sunny 13",
      "Cloudy", "Light Rain", "Rain", "Heavy Rain", "Light Snow", "Snow",
      "Heavy Snow", "Snowstorm", "Diamond Dust", "Sunny Wind", "None"
  };
#else
  static const c8* WEATHERS[] = {
      "Sunny", "Rainy", "Thunderstorm", "Misty", "Ash", "Sandstorm",
      "Cloudy", "Stormy", "Dry", "None"
  };
#endif

  auto& ctx = overworld::WeatherOverride::GetInstance();

  if (core::ProcessManager::IsOverworldActive()) {
    auto& manager = overworld::WeatherManager::GetInstance();
#ifdef GAME_XY
    forced_weather = static_cast<u8>(manager.GetCurrentWeather());
    app.OnChange(ApplyForcedWeather)
       .Add("Weather", forced_weather)
       .WithArray(WEATHERS, SIZE(WEATHERS))
       .WithBounds(0, SIZE(WEATHERS) - 1);
#else
    app.Add("Current Weather", manager.GetRequestedWeather())
       .WithArray(WEATHERS, SIZE(WEATHERS))
       .WithBounds(0, SIZE(WEATHERS) - 1);
#endif
  }

  app.AddSection("Options")
     .Add("Keep Weather Indoors", ctx.keep_weather_indoors)
     .Add("Ignore Zone Weather", ctx.ignore_zone_weather)
     .Add("Changing Weather", overworld::WeatherStates::GetInstance().is_enabled);
}

static void SetTimeOfDay(u8 hour) {
  auto& ctx = core::TimeOverride::GetInstance();
  ctx.is_enabled = true;
  ctx.hour = hour;
  ctx.minute = 0;
}

void LoadTimeOfDayPage(MainApplication& app, void* args) {
  auto& ctx = core::TimeOverride::GetInstance();

  app.AddSection("Time")
     .Add("Override Time", ctx.is_enabled)
     .Add("Hour", ctx.hour)
     .WithBounds(0, 23)
     .Add("Minute", ctx.minute)
     .WithBounds(0, 59)
     .AddSection("Quick Times")
     .Add("Morning (7:00)", [](void*) { SetTimeOfDay(7); })
     .Add("Day (12:00)", [](void*) { SetTimeOfDay(12); })
     .Add("Evening (18:00)", [](void*) { SetTimeOfDay(18); })
     .Add("Night (22:00)", [](void*) { SetTimeOfDay(22); })
     .Add("Midnight (0:00)", [](void*) { SetTimeOfDay(0); });
}

void LoadOverworldEncounterPage(MainApplication& app, void* args) {
  if (app.CheckProcess(core::Module::Field().process_vtable())) return;

  auto& state = overworld::EncounterState::GetInstance();

  app.Add("No Contact Encounters",
          overworld::MapDataLoader::GetInstance().no_contact)
     .AddSection("Current State")
     .Add("Walk Count", state.walk_count)
     .Add("Encounter Rate", state.encounter_rate)
     .Add("Fishing Chain", state.fishing_chain_count);
}

static void LoadWorldOverlayPage(MainApplication& app, void* args) {
  app.Folded();
  static const c8* PIVOTS[] = {"Turned (3DS)", "Not Turned"};
  auto& overlay = overworld::WorldOverlay::GetInstance();

  app.Add("Enabled", overlay.is_enabled)
     .WithDescription("Shows marks on the map when the menu is closed. Turn "
         "on the Legend to see the colors.")
     .AddSection("Tiles")
     .Add("Hide Walls, Water, Wild Pokémon", overlay.hide_tiles)
     .WithDescription("Red: wall. Blue: water. Green: wild Pokémon.")
     .Add("Blocks Trainers", overlay.show_trainer_blockers)
     .WithDescription("Orange: the tile blocks the trainers.")
     .Add("Decoration Spots", overlay.show_decoration_spots)
     .WithDescription("Purple: a decoration can stand on the tile.")
     .Add("Hide Plain Tiles", overlay.hide_plain_tiles)
     .Add("Outlines Only", overlay.no_fill)
     .Add("Radius (tiles)", overlay.radius)
     .WithBounds(1, overworld::WorldOverlay::kMaxRadius)
     .Add("Opacity (%)", overlay.opacity)
     .WithBounds(10, 100)
     .AddSection("Events")
     .Add("Hide Signs", overlay.hide_signs)
     .WithDescription("Cyan: the zone where {A} starts a script.")
     .Add("Hide Triggers", overlay.hide_triggers)
     .WithDescription("Magenta: a script starts when you walk in. Pink: when "
         "you push against the zone.")
     .Add("Hide Warps", overlay.hide_warps)
     .WithDescription("Lime: the zones that change the map.")
     .Add("Hide Hidden Items", overlay.hide_hidden_items)
     .WithDescription("A yellow mark on each hidden item of the map.")
     .Add("Hide Script Numbers", overlay.hide_script_numbers)
     .AddSection("Characters")
     .Add("Hide Characters", overlay.hide_characters)
     .WithDescription("A square on each character. Orange: a trainer. Blue: "
         "another character.")
     .Add("Hide Trainer Sight", overlay.hide_trainer_sight)
     .WithDescription("Orange tiles: where the trainer sees the player. The "
         "line stops at the first wall.")
     .AddSection("Display")
     .Add("Hide Player", overlay.hide_player)
     .WithDescription("Off: a white mark on the player. If it is not on the "
         "player, change Screen Pivot.")
     .Add("Legend", overlay.show_legend)
     .AddSection("Advanced")
     .Add("Screen Pivot", overlay.pivot)
     .WithArray(PIVOTS, SIZE(PIVOTS));
}

namespace {
u32 target_map = 0;
// The destination in tiles, like the place of the player (Tile X, Tile Z,
// Height).
Vec3 target_tile = Vec3(20.0f, 0.0f, 20.0f);
// A tile is 18 x 18 units in the world; the step of the height is 9 units.
constexpr f32 kUnitsPerTile = 18.0f;
constexpr f32 kUnitsPerHeight = 9.0f;
bool is_target_set = false;
// The map that the destination is for: the place changes with the map.
u32 placed_map = 0;

// Takes the map and the place of the player as the destination.
void TakeCurrentPlace() {
  target_map = static_cast<u32>(overworld::MapManager::GetInstance().GetMap());
  target_tile =
      overworld::ModelManager::GetInstance().GetPlayer().map_pos.coords;
  placed_map = target_map;
}

// Runs after each change on the page. A new map gives its own place: the one
// where Fly lands, or the entrance of the map.
void UpdateTargetPlace(void*) {
  if (target_map == placed_map) return;
  placed_map = target_map;
  Vec3 place;
  if (!overworld::ArrivalPlace::Find(target_map, &place)) {
    ui::Log::Print(u"map %u has no place to land: set Tile X and Tile Z",
                   target_map);
    return;
  }
  target_tile = Vec3(place.x / kUnitsPerTile - 0.5f, place.y / kUnitsPerHeight,
                     place.z / kUnitsPerTile - 0.5f);
}

// The entry "Use My Place": the page builds itself again with the new values.
void UseCurrentPlace(void*) {
  TakeCurrentPlace();
  MainApplication::GetInstance().Refresh();
}

// Sends the player to a place of a map. The position is in world units.
// Keeps the other fields of the position of the player (scale, rotation) and
// changes only the coordinates.
void GoTo(u32 map, f32 x, f32 y, f32 z) {
  auto& main_app = MainApplication::GetInstance();
  if (main_app.CheckProcess(core::Module::Field().process_vtable())) return;

  overworld::Position position =
      overworld::ModelManager::GetInstance().GetPlayer().world_pos;
  position.coords.x = x;
  position.coords.y = y;
  position.coords.z = z;
  overworld::MapManager::ChangeMap(static_cast<overworld::MapId>(map),
                                   position, overworld::Facing::kUp, false,
                                   false);
  main_app.ForceClose();
}

// Sends the player to the destination. The game wants the world: the center
// of the tile, in units.
void Teleport(void*) {
  GoTo(target_map, (target_tile.x + 0.5f) * kUnitsPerTile,
       target_tile.y * kUnitsPerHeight, (target_tile.z + 0.5f) * kUnitsPerTile);
}

#ifndef GAME_XY
// Sends the player to the place where Fly lands on a map.
void GoToMap(u32 map) {
  Vec3 place;
  if (overworld::ArrivalPlace::Find(map, &place)) {
    GoTo(map, place.x, place.y, place.z);
  } else {
    ui::Log::Print(u"map %u has no place to land: use Map, Tile X and Tile Z",
                   map);
  }
}

// The towns and the cities where Fly lands: the maps of the game that are
// numbered 6 to 22, and the Battle Resort. The place is the one that the game
// uses for Fly: it is in the settings of the map.
constexpr u16 kFlySpotMaps[] = {6,  7,  8,  9,  10, 11, 12, 13, 14,
                                15, 16, 17, 18, 19, 20, 21, 22, 210};
const c8* fly_spot_names[SIZE(kFlySpotMaps)];
u32 fly_spot = 0;

void GoToFlySpot(void*) {
  GoToMap(kFlySpotMaps[fly_spot]);
}

// The routes: the maps of the game that are numbered 23 to 63 (Route 101 to
// Route 134, some routes have two or three maps).
constexpr u16 kRouteFirstMap = 23;
constexpr u16 kRouteMapCount = 41;
const c8* route_names[kRouteMapCount];
u32 route_spot = 0;

void GoToRoute(void*) {
  GoToMap(kRouteFirstMap + route_spot);
}
#endif
} // namespace

void LoadLocationPage(MainApplication& app, void* args) {
  if (app.CheckProcess(core::Module::Field().process_vtable())) return;

  // The first time, the destination is the place of the player.
  if (!is_target_set) {
    is_target_set = true;
    // Not UseCurrentPlace(): a Refresh() inside the loading of the page would
    // load the page a second time, and the page would have all its entries
    // twice.
    TakeCurrentPlace();
  }

  auto& map_manager = overworld::MapManager::GetInstance();
  auto& player = overworld::ModelManager::GetInstance().GetPlayer();

  app.OnChange(UpdateTargetPlace);
  // Teleport and Map are together at the top: to go to many maps, the player
  // goes from one to the other in one press.
  app.AddSection("Teleport To")
     .Add("Teleport", Teleport)
     .WithDescription("Goes to the map and to the tile below.")
     .Add("Map", target_map)
     .WithArray(kMapNames, GetMapNameCount())
     .WithDescription("A new map sets Tile X, Tile Z and Height: the place "
         "where Fly lands, or the entrance of the map.")
     .Add("Tile X", target_tile.x)
     .Add("Tile Z", target_tile.z)
     .Add("Height", target_tile.y)
     .Add("Use My Place", UseCurrentPlace);
#ifndef GAME_XY
  app.AddSection("Fly Spots And Routes");
  for (u32 i = 0; i < SIZE(kFlySpotMaps); i++) {
    fly_spot_names[i] = kMapNames[kFlySpotMaps[i]];
  }
  app.Add("Fly Spot", fly_spot)
     .WithArray(fly_spot_names, SIZE(fly_spot_names))
     .Add("Go To Fly Spot", GoToFlySpot)
     .WithDescription("Goes to the place where Fly lands in the town.");
  for (u32 i = 0; i < kRouteMapCount; i++) {
    route_names[i] = kMapNames[kRouteFirstMap + i];
  }
  app.Add("Route", route_spot)
     .WithArray(route_names, SIZE(route_names))
     .Add("Go To Route", GoToRoute)
     .WithDescription("Goes to the start place of the route.");
#endif
  app.AddSection("Current Place")
     .Add("Reload Map", RefreshMap)
     .Add("Map", map_manager.GetMapId())
     .WithArray(kMapNames, GetMapNameCount())
     .WithReadOnly()
     .Add("Map ID", map_manager.GetMapId())
     .WithReadOnly()
     .Add("Tile X", player.map_pos.coords.x)
     .WithReadOnly()
     .Add("Tile Z", player.map_pos.coords.z)
     .WithReadOnly()
     .Add("Height", player.map_pos.coords.y)
     .WithReadOnly()
     .Add("World X", player.world_pos.coords.x)
     .WithReadOnly()
     .Add("World Z", player.world_pos.coords.z)
     .WithReadOnly()
     .Add("World Height", player.world_pos.coords.y)
     .WithReadOnly()
     .WithDescription("The position of the player in world units. A block "
         "has 720 x 720 units.");
}

// The first circle follows the drawing of the screens: the top, then
// clockwise.
#ifdef GAME_XY
// The value of the Vivillon entry: the page writes it in the save.
static u32 vivillon_pattern = 0;

static void ApplyVivillonPattern(void*) {
  overworld::FriendSafari::SetVivillonPattern(vivillon_pattern);
}

static void LoadFriendSafariPage(MainApplication& app, void* args) {
  // The names of the patterns, in the order of the game.
  static const c8* kPatternNames[] = {
      "Icy Snow", "Polar",     "Tundra",      "Continental", "Garden",
      "Elegant",  "Meadow",    "Modern",      "Marine",      "Archipelago",
      "High Plains", "Sandstorm", "River",    "Monsoon",     "Savanna",
      "Sun",      "Ocean",     "Jungle",      "Fancy",       "Poke Ball"};
  static_assert(SIZE(kPatternNames) ==
                    overworld::FriendSafari::kVivillonPatternCount,
                "one name for each pattern");
  vivillon_pattern = overworld::FriendSafari::GetVivillonPattern();
  auto& safari = overworld::FriendSafari::GetInstance();
  app.OnChange(ApplyVivillonPattern)
     .Add("Vivillon Pattern", vivillon_pattern)
     .WithArray(kPatternNames, SIZE(kPatternNames))
     .WithDescription("The pattern of the wild Scatterbug, Spewpa and "
                      "Vivillon. The game keeps it in the save. The Poke Ball "
                      "pattern comes from events only.")
     .AddSection("Test Friend")
     .Add("Add Test Friend", safari.is_enabled)
     .WithDescription("On: the safari list has one made-up friend. Open the "
                      "list again after a change.")
     .AddType("Safari Type", safari.type)
     .AddSpecies("Pokemon 1", safari.species[0])
     .AddSpecies("Pokemon 2", safari.species[1])
     .AddSpecies("Pokemon 3", safari.species[2])
     .WithDescription("None: the Pokemon that the game selects.");
}
#endif

void LoadOverworldPage(MainApplication& app, void* args) {
  if (app.CheckProcess(core::Module::Field().process_vtable())) return;

  app.AsPie()
     .Add("Location", LoadLocationPage)
     .Add("Weather", LoadWeatherPage)
     .Add("Time of Day", LoadTimeOfDayPage)
     .Add("Encounters", LoadWorldEncountersPage)
     .Add("Map Marks", LoadWorldOverlayPage)
     .Add("Field Moves", LoadOverworldFieldMovePage)
     .Add("Berry Trees", LoadSaveDataBerryTreePage)
     .Add("Applications", LoadAppPage);
#ifdef GAME_XY
  app.Add("Friend Safari", LoadFriendSafariPage);
#endif
}

} // namespace ui