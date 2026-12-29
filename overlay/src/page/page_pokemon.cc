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

#include "overworld/patch/wild/gift_pokemon.h"
#include <cstring>
#include "ui/log.h"
#include "overworld/patch/wild/static_randomizer.h"
#include "overworld/patch/wild/trade.h"
#include "pokemon/patch/shiny.h"
#include "pokemon/patch/item_customizer.h"
#include "core/game.h"
#include "core/memory.h"
#include "overworld/patch/files/day_care.h"
#include "randomizer/randomizer.h"
#include "savedata/patch/box_cursor.h"
#include "savedata/patch/extra_boxes.h"
#include "ui/main_application.h"
#include "ui/page/pages.h"
#include "ui/patch/app_status.h"
#include "ui/patch/starter_choice.h"

namespace ui {
namespace {
// The Move Reminder skips the moves above the level of the Pokémon: this is the
// branch that skips them.
constexpr uptr kReminderLevelCheck =
    GAME_ADDRESS(0x0043E2A4, 0x0043E2A4, 0x0046B930, 0x0046B928);

void RemindAllMoves(void*) { ARM_NOP(kReminderLevelCheck); }
} // namespace

void LoadShinyPage(MainApplication& app, void* args) {
  auto& shiny = pokemon::Shiny::GetInstance();

  app.Add("Change Shiny Chance", shiny.is_enabled)
     .WithDescription("Off: the chance of the game (1 out of 4096).")
     .Add("Shiny Chance (%)", shiny.percent)
     .WithFactor(0.001f)
     .WithBounds(0, 100)
     .WithDescription("100 is always shiny. 0.002 is 2 out of 100000.");
}

// The Pokemon of the player: the party and the boxes of the save file, then
// the tools that change them.
void LoadTeamPage(MainApplication& app, void* args) {
  app.AddSection("Party And Boxes")
     .Add("Party", LoadSaveDataTeamPage)
     .Add("PC", LoadSaveDataPokemonBoxPage)
     .Add("Battle Box", LoadSaveDataBattleBoxPage)
     .Add("Day Care", LoadSaveDataDayCarePage)
     .AddSection("Tools")
     .Add("Rules", LoadRulesPage)
     .WithDescription("The shiny chance, the EV limit, the Summary editor "
                      "and the Eggs.")
     .Add("Whole Party", LoadSaveDataWholeTeamPage)
     .WithDescription("The count, the heal, the HP and the changes of all "
                      "the team.")
     .Add("Remind All Moves", RemindAllMoves)
     .WithDescription("The Move Reminder also gives the moves above the level "
                      "of the Pokémon, until the game restarts.")
     .AddSection("Other Places");
  AddSavePokemonExtras(app);
}

// The choices of a setting of the randomizer (randomizer::Mode).
static const c8* kRandomModeNames[] = {"Off", "Fixed Seed", "New At Each Start"};

// Adds a setting of the randomizer with its three choices.
static void AddRandomMode(MainApplication& app, const c8* name,
                          randomizer::Mode& mode) {
  app.Add(name, mode).WithArray(kRandomModeNames, SIZE(kRandomModeNames));
}

// The gift Pokemon, the static encounters, the trades and the starters.
static void LoadRandomGiftsPage(MainApplication& app, void* args) {
  app.Add("Randomize Gift Pokémon",
          overworld::GiftPokemon::GetInstance().randomize_species)
     .Add("Randomize Static Encounters",
          overworld::StaticRandomizer::GetInstance().randomize_species)
     .Add("Randomize Trades",
          overworld::Trade::GetInstance().randomize_species)
     .Add("Show Real Starters",
          ui::StarterChoice::GetInstance().show_real_pokemon);
}

static void LoadRandomSpeciesPage(MainApplication& app, void* args) {
  static const c8* kStatsMethodNames[] = {"Another Order", "Same Total",
                                          "New Total"};
  auto& random = randomizer::Randomizer::GetInstance();
  AddRandomMode(app, "Base Stats", random.stats);
  app.Add("How The Stats Change", random.stats_method)
     .WithArray(kStatsMethodNames, SIZE(kStatsMethodNames));
  AddRandomMode(app, "Types", random.types);
  AddRandomMode(app, "Abilities", random.abilities);
  AddRandomMode(app, "Leveling Rate", random.growth);
  AddRandomMode(app, "Catch Rate", random.catch_rate);
  AddRandomMode(app, "Evolutions", random.evolutions);
}

static void LoadRandomMovesPage(MainApplication& app, void* args) {
  auto& random = randomizer::Randomizer::GetInstance();
  AddRandomMode(app, "Moves", random.moves);
  app.Add("Keep The Type", random.keep_move_types)
     .Add("Keep The Power", random.keep_move_power)
     .Add("Keep The Accuracy", random.keep_move_accuracy)
     .Add("Keep The PP", random.keep_move_pp);
  AddRandomMode(app, "Learnsets", random.learnsets);
  AddRandomMode(app, "TM Moves", random.machines);
  app.Add("HM Moves Too", random.machine_hms)
     .WithDescription("The story can need the HMs: a new move can block the "
                      "game.");
}

static void LoadRandomTrainersPage(MainApplication& app, void* args) {
  auto& random = randomizer::Randomizer::GetInstance();
  AddRandomMode(app, "Trainer Pokémon", random.trainers);
  app.Add("Any Strength", random.any_trainer_strength)
     .Add("New Moves", random.trainer_moves)
     .Add("New Held Items", random.trainer_items);
}

static void LoadRandomWorldPage(MainApplication& app, void* args) {
  static const c8* kWildStyleNames[] = {"For Each Place", "For Each Species"};
  auto& random = randomizer::Randomizer::GetInstance();
  AddRandomMode(app, "Wild Pokémon", random.wild);
  app.Add("How The Species Change", random.wild_style)
     .WithArray(kWildStyleNames, SIZE(kWildStyleNames))
     .Add("Legendary Pokémon", random.wild_legendaries);
  AddRandomMode(app, "Weather", random.weather);
  AddRandomMode(app, "Shops", random.shops);
  AddRandomMode(app, "Type Chart", random.type_chart);
}

// The randomizers: a folder for each subject, and the seed of the fixed values.
void LoadRandomizerPage(MainApplication& app, void* args) {
  app.Add("Seed", randomizer::Randomizer::GetInstance().seed)
     .WithBounds(0, 999999999)
     .WithDescription("Used by every setting on Fixed Seed.")
     .Add("Gifts And Trades", LoadRandomGiftsPage)
     .Add("Species", LoadRandomSpeciesPage)
     .Add("Moves", LoadRandomMovesPage)
     .Add("Trainers", LoadRandomTrainersPage)
     .Add("World", LoadRandomWorldPage);
}

void LoadRulesPage(MainApplication& app, void* args) {
  app.OnChange(AppStatus::Apply)
     .Add("No EV Limit", pokemon::ItemCustomizer::GetInstance().remove_limit)
     .Add("Summary Editor", AppStatus::GetInstance().is_enabled)
     .WithDescription("On: the summary screen of the party has the Pokémon "
                      "editor ({Y} starts it). Off: the summary screen is the "
                      "one of the game.")
     .Add("Summary Editor Changes All", AppStatus::GetInstance().is_unrestricted)
     .WithDescription("Off: the summary editor changes only the nature, the "
                      "ability, the form, the IVs, the EVs and the contest "
                      "values. On: it changes all the values.")
     .Add("Instant Egg Hatch",
          overworld::DayCare::GetInstance().instant_egg_hatch);
  app.AddSection("PC")
     .Add("More PC Boxes", savedata::ExtraBoxes::GetInstance().is_enabled)
     .WithDescription("248 boxes. The new ones are on the SD card.")
     .Add("L And R Show The Next Pokémon",
          savedata::BoxCursor::GetInstance().is_enabled);
  app.AddSection("Shiny");
  LoadShinyPage(app, nullptr);
}
} // namespace ui
