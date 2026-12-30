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
 * @file page_gameplay.cc
 * @brief The menu pages Gameplay and Player, and the page of the wild Pokemon
 *        of the World page.
 */

#include "pokemon/patch/model/following_model.h"
#include "overworld/patch/player/auto_surf.h"
#include "overworld/patch/player/fishing_help.h"
#include "overworld/patch/player/field_move.h"
#include "overworld/patch/player/healer_follower.h"
#include "overworld/patch/player/player_cheats.h"
#include "overworld/patch/player/pokemon_flight.h"
#include "overworld/patch/player/run_animation.h"
#include "overworld/patch/friend_safari.h"
#include "overworld/patch/wild/tall_grass.h"
#include "overworld/patch/wild/wild_spawns.h"
#include "core/patch/game_speed.h"
#include "core/patch/script_skips.h"
#include "ui/patch/keyboard_patch.h"
#include "overworld/patch/wild/wild_encounter.h"
#ifdef GAME_ORAS
#include "net/remote_avatars.h"
#endif
#include "ui/main_application.h"
#include "ui/page/enum_names.h"
#include "ui/page/pages.h"

namespace ui {
static const c8* kEncounterModeNames[] = {"Normal", "Never", "Always"};

#ifdef GAME_XY
// The pattern of the save, then the patterns in the order of the game.
static const c8* kPatternNames[] = {
    "Pattern of the save", "Icy Snow", "Polar",     "Tundra",
    "Continental",         "Garden",   "Elegant",   "Meadow",
    "Modern",              "Marine",   "Archipelago", "High Plains",
    "Sandstorm",           "River",    "Monsoon",   "Savanna",
    "Sun",                 "Ocean",    "Jungle",    "Fancy",
    "Poke Ball"};
static_assert(SIZE(kPatternNames) ==
                  overworld::FriendSafari::kVivillonPatternCount + 1,
              "one name for each pattern, after the one of the save");
#endif

#ifdef GAME_ORAS
// The 3D tall grass around the player.
static void LoadTallGrassPage(MainApplication& app, void* args) {
  static const c8* kGrassNames[] = {"All", "Green", "Ferns", "Ash"};
  auto& grass = overworld::TallGrass::GetInstance();
  app.Add("3D Tall Grass", grass.is_enabled)
     .WithDescription("It needs the grass models on the SD card.")
     .Add("Kinds Of Grass", grass.mix)
     .WithArray(kGrassNames, SIZE(kGrassNames))
     .Add("Distance", grass.radius)
     .WithBounds(1, 100)
     .Add("Density (%)", grass.density)
     .WithBounds(0, 100)
     .Add("Wild Battles In The Grass", grass.starts_battles)
     .Add("Chance Of A Battle (%)", grass.battle_chance)
     .WithBounds(1, 100);
}
#endif

// The wild Pokemon: how often they appear, the helpers of the grass and of the
// fishing, and the encounters of the current map.
void LoadWorldEncountersPage(MainApplication& app, void* args) {
  app.Add("Encounter Mode", overworld::WildEncounter::GetInstance().mode)
     .WithArray(kEncounterModeNames, SIZE(kEncounterModeNames))
     .WithDescription("Normal: the game decides. Never: no wild Pokémon. "
         "Always: a wild Pokémon at each step in the grass.");
#ifdef GAME_ORAS
  app.Add("Tall Grass Everywhere",
          overworld::TallGrass::GetInstance().everywhere)
     .WithDescription("Plain grass on the free tiles around you (3 "
         "tiles). Battles use the grass table of the zone.")
     .Add("3D Tall Grass Settings", LoadTallGrassPage);
#endif
#ifdef GAME_XY
  app.Add("Vivillon Pattern",
          overworld::FriendSafari::GetInstance().wild_pattern)
     .WithArray(kPatternNames, SIZE(kPatternNames))
     .WithDescription("The pattern of the wild Scatterbug, Spewpa and "
                      "Vivillon. The save does not change.");
#endif
  app.AddSection("Wild Pokémon In The Zone")
     .Add("Pokémon In The Overworld",
          overworld::WildSpawns::GetInstance().is_enabled)
     .WithDescription("Shows Pokémon of the grass table of the zone near "
         "you. Touch one to start the battle. It goes away when you win or "
         "catch it, and stays when you run away. Needs a zone with wild "
         "Pokémon in the grass.")
     .Add("Number Of Pokémon", overworld::WildSpawns::GetInstance().count)
     .WithDescription("From 1 to 6 Pokémon at the same time.")
     .Add("Seconds Before A Pokémon Leaves",
          overworld::WildSpawns::GetInstance().stay_seconds)
     .WithDescription("A Pokémon leaves after about this time, and a new "
         "one comes.");
  app.AddSection("Fishing")
     .Add("Instant Bite", overworld::FishingHelp::GetInstance().instant_bite)
     .Add("Fish Never Escapes",
          overworld::FishingHelp::GetInstance().never_escapes);
  app.AddSection("Current Map");
  LoadOverworldEncounterPage(app, args);
}

// The switch of the Pokemon that follows: it turns the flight and the ride off.
static void ApplyFollower(void* arg) {
  if (FollowingPokemonSwitch()) {
    auto& flight = overworld::PokemonFlight::GetInstance();
    flight.is_enabled = false;
    flight.is_ride_enabled = false;
    overworld::PokemonFlight::Apply(nullptr);
  }
  ApplyFollowingPokemon(arg);
}

// The folder of the characters and the Pokemon that follow the player.
static void LoadFollowersPage(MainApplication& app, void* args) {
  auto& swarm = overworld::PlayerCheats::GetInstance();
  app.OnChange(ApplyFollower);
  app.Add("Following Pokémon", FollowingPokemonSwitch())
     .WithDescription("Your first Pokémon walks behind you. Off when "
         "Flight or Ride is on.");
  app.AddSection("Healer Follower")
     .Add("Is Enabled",
          overworld::HealerFollower::GetInstance().is_enabled)
     .WithDescription("A character follows you and heals the team.")
     .Add("Character", overworld::HealerFollower::GetInstance().model)
     .WithArray(kModelNames, SIZE(kModelNames));
  app.AddSection("Swarm")
      .Add("Mod", CheatCodeId::kSwarmMod)
     .Add("Radius", swarm.radius)
     .Add("Rotation Speed", swarm.theta_speed);
#ifdef GAME_ORAS
  app.AddSection("Other Players")
     .Add("Other Players On The Map",
          net::RemoteAvatars::GetInstance().is_enabled)
     .WithDescription("The players of the other consoles that play with you "
                      "through the plugin.");
#endif
}

// The folder of the flight on a Pokemon.
static void LoadFlightPage(MainApplication& app, void* args) {
  app.OnChange(overworld::PokemonFlight::ApplyFlight)
     .Add("Fly On A Pokémon",
          overworld::PokemonFlight::GetInstance().is_enabled)
     .WithDescription("L + R: take off or land. R up, L down.")
     .AddSpecies("Flying Pokémon",
                 overworld::PokemonFlight::GetInstance().species)
     .WithBounds(1, static_cast<u32>(SpeciesId::kCount) - 1)
     .Add("Flight Pokémon Size", overworld::PokemonFlight::GetInstance().scale)
     .WithFactor(0.1f)
     .Add("Flight Speed", overworld::PokemonFlight::GetInstance().speed)
     .WithFactor(0.25f)
     .Add("Climb Speed", overworld::PokemonFlight::GetInstance().climb_speed)
     .WithFactor(0.5f);
}

// The folder of the ride on a Pokemon.
static void LoadRidePage(MainApplication& app, void* args) {
  app.OnChange(overworld::PokemonFlight::ApplyRide)
     .Add("Ride A Pokémon",
          overworld::PokemonFlight::GetInstance().is_ride_enabled)
     .WithDescription("L + R: get on or off.")
     .AddSpecies("Riding Pokémon",
                 overworld::PokemonFlight::GetInstance().ride_species)
     .WithBounds(1, static_cast<u32>(SpeciesId::kCount) - 1)
     .Add("Ride Pokémon Size",
          overworld::PokemonFlight::GetInstance().ride_scale)
     .WithFactor(0.05f)
     .Add("Ride Speed", overworld::PokemonFlight::GetInstance().ride_speed)
     .WithFactor(0.25f)
     .Add("Ride Height", overworld::PokemonFlight::GetInstance().ride_height)
     .WithFactor(2.0f)
     .Add("Ride Leg Spread",
          overworld::PokemonFlight::GetInstance().ride_spread)
     .WithFactor(0.1f)
     .Add("Ride Back", overworld::PokemonFlight::GetInstance().ride_back)
     .WithFactor(2.0f);
}

// The speed of the game and what the player does not want to wait for.
static void LoadSpeedPage(MainApplication& app, void* args) {
  static const c8* kFrameRateNames[] = {"Default", "30 FPS", "60 FPS"};

  app.Add("Game Speed", core::GameSpeed::GetInstance().game_speed)
     .WithBounds(1, 6)
     .Add("Frame Rate", core::GameSpeed::GetInstance().frame_rate)
     .WithArray(kFrameRateNames, SIZE(kFrameRateNames))
     .Add("Skip Key Presses", core::ScriptSkips::GetInstance().no_key_press)
     .Add("Skip Cutscenes", core::ScriptSkips::GetInstance().no_cutscene)
     .Add("Free Keyboard", KeyboardPatch::GetInstance().is_enabled)
     .WithDescription("L and R turn the pages of all the characters in the "
                      "keyboard of the game, and it takes every word. It "
                      "applies the next time the keyboard opens.");
}

void LoadGameplayPage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Speed And Skips", LoadSpeedPage)
     .Add("Title Screen", LoadTitleScreenPage)
     .Add("New Game", LoadNewGamePage)
     .Add("Randomizer", LoadRandomizerPage);
}

void LoadPlayerMenuPage(MainApplication& app, void* args) {
  app.AsPie()
     .Add("Character", LoadPlayerPage)
     .Add("Flight", LoadFlightPage)
     .Add("Ride", LoadRidePage)
     .Add("Followers", LoadFollowersPage)
     .Add("Camera", LoadOverworldCameraPage);
}
} // namespace ui