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
 * @file page_field_actions.cc
 * @brief The menu pages of the actions of the overworld: the field moves and
 *        the apps.
 */

#include <utility>

#include "pokemon/edit_pokemon.h"
#include "core/module.h"
#include "savedata/native/pokemon_team.h"

#include "core/patch/app_launcher.h"
#include "overworld/patch/player/field_move.h"
#include "overworld/patch/player/game_apps.h"
#include "ui/page/page_common.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"
#include "overworld/address.h"

namespace ui {
void LoadOverworldFieldMovePage(MainApplication& app, void* args) {
  if (app.CheckProcess(core::Module::Field().process_vtable())) return;

  static const std::pair<const c8*, FieldMoveId> kMoves[] = {
      {"Cut", FieldMoveId::kCut},
      {"Rock Smash", FieldMoveId::kRockSmash},
      {"Strength", FieldMoveId::kStrength},
      {"Surf", FieldMoveId::kSurf},
#ifndef GAME_XY
      {"Dive", FieldMoveId::kDive},
#endif
      {"Waterfall", FieldMoveId::kWaterfall},
      {"Flash", FieldMoveId::kFlash},
      {"Teleport", FieldMoveId::kTeleport},
      {"Dig", FieldMoveId::kDig},
      {"Sweet Scent", FieldMoveId::kSweetScent},
#ifndef GAME_XY
      {"Secret Power", FieldMoveId::kSecretPower},
#endif
  };

  // Fly opens the Town Map. It does not use the field move menu.
  app.Add("Fly", [](void*) { core::AppLauncher::DoFly(); });
  for (const auto& move : kMoves) {
    app.Add(move.first, [move](void*) {
      overworld::FieldMove::Execute(move.second);
    });
  }
}

static void WonderTrade(void*) {
  static u32 input[] = {0, /*index*/0, /*team*/0xFE, /*team_index*/0};
  core::GameFunction<void(uptr, u32*)>::Call(
      overworld::address::kTradePokemon, 0, input);

  MainApplication::GetInstance().ForceClose();
}

namespace {
u32 team_slot = 0; ///< The place in the team of the entries of the Team section.

// The Poke Marts of the game, in the order of their number (the Shop page of
// Gen6 Studio has the same list).
#ifdef GAME_XY
const c8* kShopNames[] = {
    "Poké Mart, no badge",
    "Poké Mart, 1 badge",
    "Poké Mart, 2 badges",
    "Poké Mart, 3 badges",
    "Poké Mart, 4 badges",
    "Poké Mart, 5 badges",
    "Poké Mart, 6 badges",
    "Poké Mart, 7 badges",
    "Poké Mart, 8 badges",
    "Test shop (not used)",
    "Herbal medicine shop (Lumiose City)",
    "Ball shop (Lumiose City)",
    "Stone and accessory shop (Lumiose City)",
    "Incense shop",
    "Ball shop (Aquacorde Town)",
    "Medicine shop (Aquacorde Town)",
    "Special shop 1",
    "Special shop 2",
    "Special shop 3",
    "Special shop 4",
    "Special shop 5",
    "Special shop 6",
    "Special shop 7",
    "Special shop 8",
    "Special shop 9",
    "Special shop 10",
};
#else
const c8* kShopNames[] = {
    "Poke Mart, no badge",
    "Poke Mart, 1 badge",
    "Poke Mart, 2 badges",
    "Poke Mart, 3 badges",
    "Poke Mart, 4 badges",
    "Poke Mart, 5 badges",
    "Poke Mart, 6 badges",
    "Poke Mart, 7 badges",
    "Poke Mart, 8 badges",
    "Poke Mart without Poke Balls (Oldale Town)",
    "Incense shop (Rustboro City)",
    "Effort item shop (Rustboro City)",
    "TM shop (Rustboro City)",
    "Poke Mart (Rustboro City)",
    "Poke Mart (Slateport City)",
    "Poke Mart (Mauville City)",
    "Poke Mart (Verdanturf Town)",
    "Poke Mart (Fallarbor Town)",
    "Herb shop (Lavaridge Town)",
    "Department store, floor 1",
    "Department store, floor 2",
    "Department store, floor 3",
    "Department store, floor 4",
    "Department store, floor 5",
};
#endif
u32 shop_id = 0;

// Opens a screen of the game: the menu closes, the game shows the screen.
template <overworld::GameApp kApp>
void OpenGameApp(void*) {
  overworld::GameApps::Open(kApp, kApp == overworld::GameApp::kShopBuy
                                      ? shop_id
                                      : team_slot);
  MainApplication::GetInstance().ForceClose();
}
} // namespace

void LoadAppPage(MainApplication& app, void* args) {
  if (app.CheckProcess(core::Module::Field().process_vtable())) return;

  auto& launcher = core::AppLauncher::GetInstance();

  // The icons of the Pokemon of the team, for the list of the places.
  static u16 species[6];
  auto& team = savedata::PokemonTeam::GetInstance();
  for (u32 i = 0; i < 6; i++) {
    species[i] = i < team.count && team.pokemons[i] != nullptr
                     ? static_cast<u16>(
                           pokemon::ReadPokemon(*team.pokemons[i]->core).species)
                     : 0;
  }

  app.Add("PC", [&launcher](void*) { launcher.TriggerApp(AppId::kBox); })
     .AddSection("Team")
     .Add("Team Place", team_slot)
     .WithArray(GetNumberedNames("Slot %u", 6), 6)
     .WithIcons(IconKind::kPokemon, species)
     .WithDescription("The Pokémon of the team that the entries below use.")
     // The list does not have the move tutor. It teaches only one move.
     .Add("Move Reminder", [&launcher](void*) {
       launcher.TriggerApp(AppId::kMoveReminder, team_slot);
     })
     .Add("Move Deleter", [&launcher](void*) {
       launcher.TriggerApp(AppId::kMoveDeleter, team_slot);
     })
     .Add("Rename Pokémon", OpenGameApp<overworld::GameApp::kRenamePokemon>)
     .WithDescription("Opens the nickname screen of the Pokémon.")
     .Add("Egg Hatching", OpenGameApp<overworld::GameApp::kEggDemo>)
     .WithDescription("The Pokémon must be an Egg.")
     .Add("Wonder Trade", WonderTrade);
  app.AddSection("Shops")
     .Add("Shop", shop_id)
     .WithArray(kShopNames, SIZE(kShopNames))
     .Add("Buy", OpenGameApp<overworld::GameApp::kShopBuy>)
     .Add("Sell", OpenGameApp<overworld::GameApp::kShopSell>)
     .AddSection("Cutscenes")
     .Add("Pokémon Catch", OpenGameApp<overworld::GameApp::kCaptureDemo>)
#ifdef GAME_ORAS
     // X and Y have no script function for this scene.
     .Add("Hall Of Fame", OpenGameApp<overworld::GameApp::kHallOfFameDemo>)
#endif
     ;
}
} // namespace ui
