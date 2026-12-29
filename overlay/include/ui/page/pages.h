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
 * @file pages.h
 * @brief The menu pages of the library.
 *
 * The overlay adds all the pages under LoadTopPage. A product adds the pages
 * that it needs to its own pages: app.Add("Battle", ui::LoadBattlePage).
 */

#pragma once
#include "common.h"

namespace overworld {
struct Model;
}

namespace ui {
class MainApplication;

// The top page: one entry for each family below, then the quick access.
void LoadTopPage(MainApplication& app, void* args);
/// The helpers of the game: the favorites at the top, then one folder for
/// the player, the encounters, the followers, the flight and the ride.
void LoadGameplayPage(MainApplication& app, void* args);
/// The folders of the player: the character, the flight, the ride, the
/// followers and the camera.
void LoadPlayerMenuPage(MainApplication& app, void* args);
/// The wild Pokemon, the fishing and the encounters of the current map.
void LoadWorldEncountersPage(MainApplication& app, void* args);
/// The party, the boxes, the shiny rate and the tools for the team.
void LoadTeamPage(MainApplication& app, void* args);
/// The bag, the money and the Berry trees.
/// The plugin: the menu, the save slots, the diagnostics and the rules.
void LoadToolsPage(MainApplication& app, void* args);

// The pages of the save data that the roots Team and Bag open too.
void LoadSaveDataTeamPage(MainApplication& app, void* args);
/// Adds the places of the Pokemon of the save that the page Pokemon does not
/// have: the box names, the Hall of Fame and the fused Kyurem.
void AddSavePokemonExtras(MainApplication& app);
void LoadSaveDataWholeTeamPage(MainApplication& app, void* args);
void LoadSaveDataPokemonBoxPage(MainApplication& app, void* args);
void LoadSaveDataBattleBoxPage(MainApplication& app, void* args);
void LoadSaveDataDayCarePage(MainApplication& app, void* args);
void LoadSaveDataBagItemsPage(MainApplication& app, void* args);
void LoadSaveDataBagPocketOrderPage(MainApplication& app, void* args);
void LoadSaveDataBagRegisteredItemsPage(MainApplication& app, void* args);
void LoadSaveDataBagLastItemsPage(MainApplication& app, void* args);
void LoadSaveDataRepelPage(MainApplication& app, void* args);
void LoadSaveDataBerryTreePage(MainApplication& app, void* args);
void LoadSaveDataTrainerPage(MainApplication& app, void* args);

void LoadPlayerPage(MainApplication& app, void* args);

void LoadOverworldCameraPage(MainApplication& app, void* args);

// The actions of the Overworld page: the applications (PC, Move Reminder...),
// the field moves and the location (with the teleport).
void LoadAppPage(MainApplication& app, void* args);
void LoadOverworldFieldMovePage(MainApplication& app, void* args);
void LoadLocationPage(MainApplication& app, void* args);

// Battles: the battle options of the plugin, then the current battle.
void LoadBattlePage(MainApplication& app, void* args);
void LoadBattleSettingsPage(MainApplication& app, void* args);
// ORAS only: starts a battle against any trainer.
void LoadTrainerBattlePage(MainApplication& app, void* args);
// ORAS only: the table of the static encounters (legendary Pokémon...).
void LoadStaticEncounterPage(MainApplication& app, void* args);
void LoadBattleLivePage(MainApplication& app, void* args);

// The overworld: the current map and its data.
void LoadOverworldPage(MainApplication& app, void* args);
void LoadWeatherPage(MainApplication& app, void* args);
void LoadTimeOfDayPage(MainApplication& app, void* args);
void LoadOverworldEncounterPage(MainApplication& app, void* args);

// Pokémon: shiny Pokémon, the randomizers and the rules for the Pokémon.
void LoadRulesPage(MainApplication& app, void* args);
void LoadRandomizerPage(MainApplication& app, void* args);
void LoadShinyPage(MainApplication& app, void* args);
/// Changes the HP, the stats and the status condition of the team.
void LoadTeamRuntimePage(MainApplication& app, void* args);
/// Adds the tools of the battle values of the whole team.
void AddTeamRuntimeTools(MainApplication& app);

// The save data, one page for each part.
void LoadSaveSlotsPage(MainApplication& app, void* args);
/// The save file and the slots.
void LoadSavePage(MainApplication& app, void* args);

// The graphics (lighting and filters), the
// scripts, the title screen and the system.
void LoadGraphicsPage(MainApplication& app, void* args);
void LoadOutlinesPage(MainApplication& app, void* args);
void LoadFiltersPage(MainApplication& app, void* args);
void LoadAmbientLightPage(MainApplication& app, void* args);
void LoadDiffuseLightPage(MainApplication& app, void* args);
// Hides the menu, the overlays and the 2D menus for a screenshot.
void LoadScreenshotPage(MainApplication& app, void* args);
// The music, the weather and the time of the current map.
void LoadSignEventPage(MainApplication& app, void* args);
void LoadTriggerEventPage(MainApplication& app, void* args);
void LoadTitleScreenPage(MainApplication& app, void* args);
void LoadNewGamePage(MainApplication& app, void* args);
/// Adds the folders of the plugin to its page: the info on the screen, the
/// diagnostics, the game time, the log and the utils.
void AddPluginFolders(MainApplication& app);
void LoadLogPage(MainApplication& app, void* args);
/// The problems that the library found at the start (core::Problems).
void LoadProblemsPage(MainApplication& app, void* args);
void LoadSoundPage(MainApplication& app, void* args);
void LoadGameTimePage(MainApplication& app, void* args);

void LoadThemePage(MainApplication& app, void* args);
} // namespace ui
