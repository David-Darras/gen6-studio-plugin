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
 * @file archive_id.h
 * @brief The ids of the archives (GARC files) of the game.
 *
 * An archive is a file of the game that contains many files: models,
 * texts, data. The id is the number of the archive in the game.
 */

#pragma once

#include <types.h>
#include "core/game.h"


namespace core {

/// The number of archives of the game, and the place of the archives that
/// the game does not have: X and Y have no archive for these (the number is
/// kAbsent + the number of Omega Ruby and Alpha Sapphire). It is never a
/// number of a real archive.
#ifdef GAME_XY
constexpr u32 kArchiveCount = 271;
#else
constexpr u32 kArchiveCount = 299;
#endif
constexpr u32 kAbsent = 0x10000;

/// The id of an archive of the game: its number in the game. X and Y number the
/// archives in a different way from Omega Ruby and Alpha Sapphire. See
/// core::Archive.
#ifdef GAME_XY
enum class ArchiveId : u32 {
  kSummary = 0, ///< The layouts of the summary screen.
  kSummaryModel = 1, ///< The cameras of the summary screen.
  kPartyMenu = 2, ///< The layouts of the party screen.
  kBattle3d = 3, ///< The camera animations of the battles.
  kBattleLayout = 4,
  kBattleApp = 5, ///< The bottom screen of the battles.
  kMoveMotionTable = 6,
  kBattleAi = kAbsent + 7, ///< The AI scripts of the trainers (Pawn).
  kPokemonModel = 7,
  kFade = 8, ///< The fade between two maps.
  kSkybox = 9, ///< The sky and the weather.
  kMenuAppWindow = 10,
  kMenuPokemonAmieWindow = 11,
  kZoneData = 12,
  kOverworldArea = 13,
  kConfig = 14, ///< The layout of the Options menu.
  kPokemonAmieBerryPicker = 15,
  kPokemonAmieHeadIt = 16,
  kPokemonAmieTilePuzzle = 17,
  kNameInput = 19, ///< The layouts of the name input screen.
  kNameInputData = 20, ///< The labels of the keyboard buttons.
  kOverworldModel = 21,
  kOverworldModelParam = 22, ///< The descriptions of the character models.
  kPropModel = 24,
  /// The title panels of the bottom screen in the overworld.
  kOverworldMenu = 26,
  kOverworldMenuPss = 27,
  kOverworldMenuPokemonAmie = 28,
  /// The Super Training panel of the bottom screen.
  kOverworldMenuSuperTraining = 29,
  kTrainingCommon = 30, ///< The training selection of Super Training.
  kOverworldScript = 31, ///< The shared scripts (AMX files).
  kMoveLearn = 32,
  kMoveEffectParticle = 33,
  kMoveEffectModel = 34,
  kMoveEffectLayout = 35, ///< The layouts of the battle intros.
  kBattleMoveChoreography = 36,
  kPokemonAmieEffect = 37, ///< The emotions of the Pokémon in Pokémon-Amie.
  kTrainerData = 38,
  kTrainerTypeData = 39, ///< The trainer classes.
  kTrainerPokemonData = 40,
  kMapLandData = 41, ///< The graphics of the overworld blocks.
  kMapMatrix = 42,
  kPokemonAmieMenu = 43,
  kPokemonAmieIcon = 44,
  kPssBattleReceive = 45, ///< The connection layouts of the PSS.
  kPssProfile = 46,
  kPssInviteWindow = 47,
  kPssInterfereWindow = 48, ///< The PSS layout over the overworld.
  kPssUserNotify = 49,
  kPssMessageWindow = 50,
  kPssIconSelect = 51,
  kPssPlaySelect = 52, ///< The selection of the battle or trade connection.
  kPssFavorite = 53,
  kPssPlayerSelect = 54,
  kPssYesNoDialog = 55,
  kPssMainMenu = 56,
  kPssConfig = 57,
  /// The layout to view a player and to interact with the player.
  kPssCharacterMenu = 58,
  kPssMatching = 59, ///< The layout of the battle settings.
  kPssInterfereInfo = 60,
  /// The sky and the textures of the overworld areas.
  kOverworldAreaEnvironment = 61,
  kWeather = 62, ///< The weather effects of the overworld.
  kBag = 63,
  kOverworldCameraAnimation = 64,
  kBattleShaders = 65, ///< The culling shaders.
  kOverworldEffect = 66, ///< The effect pack of the overworld.
  kBattleSpot = 67, ///< The Battle Spot layouts of the PSS.
  kTownMapInfo = 68, ///< The places of the Town Map.
  kTownMapLayout = 69,
  kTownMapNavLayout = kAbsent + 68,
  /// The menus of the title screen (Mystery Gift, Live Competition...).
  kTitleMenuLayout = 70,
  kSaveDataLayout = 71,
  kGameTextJapanese = 72,
  kGameTextKanji = 73,
  kGameTextEnglish = 74,
  kGameTextFrench = 75,
  kGameTextItalian = 76,
  kGameTextGerman = 77,
  kGameTextSpanish = 78,
  kGameTextKorean = 79,
  /// The texts of the story and of the characters.
  kScriptMessageJapanese = 80,
  kScriptMessageJapaneseKanji = 81,
  kScriptMessageEnglish = 82,
  kScriptMessageFrench = 83,
  kScriptMessageItalian = 84,
  kScriptMessageGerman = 85,
  kScriptMessageSpanish = 86,
  kScriptMessageKorean = 87,
  /// The overworld outfit models. Alpha Sapphire does not use them.
  kOverworldCustomizationData = 88,
  kBattleCustomizationData = 89, ///< The battle outfit models.
  kPokemonAmieScript = 90,
  kBoutique = 91, ///< The layouts of the Boutique (the clothing shop).
  kPokemonIcon = 93,
  kItemIcon = 94,
  /// The icons of the move categories (physical, special, status).
  kMoveCategoryIcon = 95,
  kMessageWindow = 96, ///< The layouts of the message windows.
  kPartyMenuCommon = 97, ///< The Exp. bar, the HP bar and the held item icon.
  kSummaryCommon = 98, ///< The small icons of the summary screen (markings...).
  kTimeIcon = 99, ///< The layout of the loading wheel.
  kMenuCursor = 100, ///< The layout of the red cursor frame.
  kPoffinIcon = kAbsent + 99,
  kPokemonVoice = 101, ///< The cries and the sound of the promotion videos.
  kPokemonAmieModel = 102, ///< The Poké Puff models.
  kBoutiqueData = 103, ///< The lights and the environment of the Boutique.
  kBox = 104,
  kPokeballModel = 105, ///< The Poké Ball models of the overworld (low detail).
  /// The Poké Ball models of the battles (high detail).
  kPokeballModelBattle = 106,
  kStarterSelect = 109,
  kShop = 111, ///< The layouts of the Poké Mart.
  kPlayerIcon = 112,
  kTrainerCard = 113, ///< The Trainer Card and its 3D camera.
  kTouchBarCommon = 114, ///< The touch bar of the Pokédex and of the PC boxes.
  kPcMenu = 117, ///< The layouts of the first PC screen.
  kTradeList = 118, ///< The layouts of the trade screen.
  kLinkBattleMenu = 119,
  kSuperTraining = 120,
  kSuperTrainingActorData = 121,
  kSuperTrainingAnimationData = 122,
  kSuperTrainingStageData = 123,
  kSuperTrainingBossData = 124,
  kSuperTrainingMookData = 125,
  kSuperTrainingBossAction = 126,
  kSuperTrainingMookAction = 127,
  kSuperTrainingBossAi = 128,
  kSuperTrainingMookAi = 129,
  kSuperTrainingMissileData = 130,
  kSuperTrainingFireData = 131,
  kSuperTrainingBulletData = 132,
  kSuperTrainingGoodsData = 133,
  kSuperTrainingItemData = 134,
  kSuperTrainingParticle = 135,
  kSuperTrainingParam = 136,
  kEvolutionDemo = 137,
  kPokedexData = 139,
  kTrainerModel = 140, ///< The trainer models of the battles (high detail).
  /// The menu with two choices (for example, to learn a move).
  kCommonDisplay = 141,
  kTrainerMessageData = 142,
  kBattleBackground = 146,
  kAreaObjectList = 149, ///< The lists of the characters of the areas.
  kGts = 150,
  kHoloCasterMailData = 151,
  kHoloCasterMail = 152, ///< The layouts and the models of the Holo Caster.
  kOPower = 153, ///< The layouts of the O-Powers.
  kBoxSearch = 154,
  kGymGimmickSequence = 155,
  kPokemonAmieApp = 158, ///< The scripts of the Pokémon-Amie room.
  kPokemonAmieBackground = 159,
  kPokemonAmiePokePuff = 160,
  kItemShortcutButton = 161,
  kMoveRelearner = 162, ///< The layouts of the Move Reminder.
  kPoffinCase = kAbsent + 149,
  kCaptureDemo = 163, ///< The cursor graphics of the capture tutorial.
  kPokemonRide = 164, ///< The animations of the Pokémon that the player rides.
  kCutsceneData = 165,
  kDialogueListMenu = 166, ///< The layout of the list of answers.
  kFormChangeEffect = 169,
  kMysteryGiftLayout = 170,
  kMysteryGiftEffect = 171, ///< The particle effect when a gift opens.
  kGameSyncLayout = 172,
  kHoloCasterShader = 173, ///< The static noise of the Holo Caster.
  kDialogCommon = 176, ///< The layout of the message box.
  kTrainerTexture = 178, ///< The pictures of the trainers.
  kBattleMatch = 179, ///< The layout of the online battle search.
  kCutsceneSequence = 180,
  kHmCutEffect = 181,
  kHmRockSmashEffect = 182,
  /// The Rock Smash effect on the walls of Victory Road.
  kHmRockSmashWallEffect = 183,
  kHmDigEffect = 184,
  kFont = 185,
  kFriendEntry = 186, ///< One friend of the Friend Safari list.
  kOverworldSpecialMotion = 188, ///< The motions that characters play in some scenes.
  kRegulation = 189,
  kBattleVideoSave = 190, ///< The graphics of the Battle Video recorder.
  kGrammar = 192, ///< The tables of the articles of each language.
  kTrialDownloadLayout = 193,
  kSortString = 194, ///< The sort tables of the clothes, the items...
  kH3dCommonShader = 196,
  kOverworldResident = 197,
  kCommunicationWait = 198,
  kScrollBar = 199,
  kFriendSafariSelect = 200,
  kGameResidentGraphics = 201,
  kPokedexDistribution = 202,
  /// The Pokémon of the Battle Maison (normal level).
  kBattleMaisonMovesets = 203,
  /// The trainers of the Battle Maison (normal level).
  kBattleMaisonTrainerData = 204,
  /// The Pokémon of the Battle Maison (super level).
  kSuperMaisonMovesets = 205,
  /// The trainers of the Battle Maison (super level).
  kSuperMaisonTrainerData = 206,
  kInverseBattleMovesets = 207,
  kHallOfFamePc = 208, ///< The Hall of Fame on the PC.
  kHomeButtonLock = 209,
  kMoveTable = 212, ///< The data of the moves.
  kEggMove = 213,
  kLevelUpMove = 214,
  kEvolutionTable = 215,
  kMegaEvolutionTable = 216,
  kGrowthTable = 217, ///< The experience tables of the levels.
  kSpeciesData = 218,
  kEggSpeciesTable = 219, ///< The species of the Eggs.
  kItemData = 220,
  kItemBattlePocket = 221,
  kBattleVideoPlayer = 222,
  kCommendation = 223, ///< The certificate of the full Pokédex.
  kLanguageSelect = 225,
  kNumberInput = 226,
  kPhotoViewer = 227,
  kEshop = 228, ///< The layouts of the gift downloads.
  kTrialHouseResult = 229,
  kWonderTrade = 231, ///< The layouts of Wonder Trade.
  kVsDemo = 232, ///< The layout before and after a link battle.
  /// The selection of a partner at the Battle Maison.
  kBattleMaisonSelect = 234,
  kPokemonCenter = 236, ///< The model of the inside of the Pokémon Center.
  kOverworldSubMotion = 237,
  kHmWaterfallSplash = 238,
  /// The icons of the types and of the status conditions.
  kGraphicFontCommon = 239,
  kGraphicFontBattle = 240, ///< The buttons and the Exp. bar of the battles.
  /// The "VS <name>" texts of the battle intros.
  kGraphicFontBattleEffect = 241,
  kGraphicFontMisc = 242,
  kGraphicFontPokemonAmie = 243,
  kGraphicFontSuperTraining = 244,
  kOverworldCommonSequence = 245,
  kLiveCup = 246,
  kBoutiqueEffect = 247, ///< The effect when the player tries an outfit.
  kFishingEffect = 248, ///< The water splash of the fishing rods.
  kPokemonAmieGoodsData = 250,
  kPokemonAmieCakeData = 251,
  kLowerScreenTutorial = 252, ///< Not used.
  /// The tutorials of Pokémon-Amie and of Super Training.
  kGraphicFontTutorial = 253,
  kBattlePartySelect = 254,
  kSystemIcon = 256, ///< The StreetPass and extra save data icons.
  kBattleVideoPlay = 257, ///< The bottom screen of the Battle Video player.
  kStaffRoll = 258, ///< The layout of the credits.
  kStaffRollData = 259,
  kStereoFrame = 260, ///< The black frame of the 3D effect.
  kGameOver = 261,
  kEncounterEffect = 262,
  kGraphicFontGameSync = 263,
  kGraphicFontPokedex = 264,
  kGraphicFontTheEnd = 265, ///< The "The End" text of the credits.
  /// The layout and the models of the Hall of Fame scene.
  kHallOfFameDemo = 266,
  kFatalError = 267,
  kGraphicFontNameInput = 268,
  kGraphicFontHallOfFameDemo = 269,
  kGameClearFade = 270, ///< The white fade at the end of the game.
  kContestData = kAbsent + 242,
  kPokeNavPlus = kAbsent + 243, ///< The PokéNav Plus app on the bottom screen.
  kGraphicFontPokeNavPlus = kAbsent + 244,
  kPokeNavPlusCommon = kAbsent + 245,
  kBuzzNav = kAbsent + 246,
  kAreaNav = kAbsent + 247,
  kDexNav = kAbsent + 248,
  kPlayNav = kAbsent + 249,
  /// The appeal screen of the second round of a contest.
  kContestAppealUi = kAbsent + 250,
  kSoaringOverworld = kAbsent + 251, ///< Soaring with Latias or Latios.
  kSoaringOther = kAbsent + 252,
  kSoaringEffect = kAbsent + 253,
  kSoaringCharacter = kAbsent + 254, ///< The models of the player on Latias or Latios.
  kSoaringLayout = kAbsent + 255,
  kPokedexUi = kAbsent + 256,
  kSecretBase = kAbsent + 257, ///< The models of the inside of the Secret Bases.
  kSecretBaseLayout = kAbsent + 258, ///< The bottom screen of the Secret Bases.
  kSecretBasePhoto = kAbsent + 259,
  kGymElectric = kAbsent + 260,
  kGymPsychic = kAbsent + 261, ///< The model of the Mossdeep Gym.
  kDexNavData = kAbsent + 262,
  kPokemonPicture = kAbsent + 263, ///< The pictures of the Pokémon (120 x 120): the Pokédex shows them.
  kContestEffect = kAbsent + 264,
  kContestPhoto = kAbsent + 265,
  kGymFlying = kAbsent + 266,
  /// The overworld models of the Pokémon that the player touches.
  kContactEncounter = kAbsent + 267,
  kContactEncounterData = kAbsent + 268,
  kIntroMovie = kAbsent + 269,
  kAreaRoute102 = kAbsent + 270,
  kGymFighting = kAbsent + 271,
  kGymFire = kAbsent + 272,
  kGymWater = kAbsent + 273,
  kEliteFour = kAbsent + 274, ///< The models of the Elite Four rooms.
  kHallOfFameRoom = kAbsent + 275,
  kGraphicFontTouchBar = kAbsent + 276,
  /// The Pokédex sprites of Ruby and Sapphire (Game Boy Advance).
  kPokemonSpriteRs = kAbsent + 277,
  kGraphicFontContestDebut = kAbsent + 278,
  kGraphicFontContestAppeal = kAbsent + 279,
  kGraphicFontContestResult = kAbsent + 280,
  kAreaRoute120 = kAbsent + 281, ///< The water reflections of Route 120.
  kOverworldScreenEffect = kAbsent + 282, ///< The Flash effect.
  kContestCamera = kAbsent + 283,
  /// The resources of the Pokémon that the player touches on Routes 104 and
  /// 105.
  kAreaWorld03 = kAbsent + 284,
  /// The resources of the Pokémon that the player touches on Routes 104 and
  /// 105.
  kAreaWorld05 = kAbsent + 285,
  kAreaRoute114 = kAbsent + 286,
  kAreaRoute124 = kAbsent + 287,
  kAreaUnderwater01 = kAbsent + 288,
  kAreaUnderwater02 = kAbsent + 289,
  kAreaUnderwater03 = kAbsent + 290,
  kHmFlyModel = kAbsent + 291, ///< The bird model of Fly and its animations.
  kAreaFortreeCity = kAbsent + 292,
  kChampionPassage = kAbsent + 293,
  kSecretBaseQr = kAbsent + 294,
  kAreaPacifidlogTown = kAbsent + 295,
  kAreaSootopolisCity = kAbsent + 296, ///< The water reflections of Sootopolis City.
  kAreaCaveOfOrigin = kAbsent + 297,
  kMotionBlur = kAbsent + 298,
};
#else
enum class ArchiveId : u32 {
  kSummary = 0, ///< The layouts of the summary screen.
  kSummaryModel = 1, ///< The cameras of the summary screen.
  kPartyMenu = 2, ///< The layouts of the party screen.
  kBattle3d = 3, ///< The camera animations of the battles.
  kBattleLayout = 4,
  kBattleApp = 5, ///< The bottom screen of the battles.
  kMoveMotionTable = 6,
  kBattleAi = 7, ///< The AI scripts of the trainers (Pawn).
  kPokemonModel = 8,
  kFade = 9, ///< The fade between two maps.
  kSkybox = 10, ///< The sky and the weather.
  kMenuAppWindow = 11,
  kMenuPokemonAmieWindow = 12,
  kZoneData = 13,
  kOverworldArea = 14,
  kConfig = 15, ///< The layout of the Options menu.
  kPokemonAmieBerryPicker = 16,
  kPokemonAmieHeadIt = 17,
  kPokemonAmieTilePuzzle = 18,
  kNameInput = 19, ///< The layouts of the name input screen.
  kNameInputData = 20, ///< The labels of the keyboard buttons.
  kOverworldModel = 21,
  kOverworldModelParam = 22, ///< The descriptions of the character models.
  kPropModel = 23,
  /// The title panels of the bottom screen in the overworld.
  kOverworldMenu = 24,
  kOverworldMenuPss = 25,
  kOverworldMenuPokemonAmie = 26,
  /// The Super Training panel of the bottom screen.
  kOverworldMenuSuperTraining = 27,
  kTrainingCommon = 28, ///< The training selection of Super Training.
  kOverworldScript = 29, ///< The shared scripts (AMX files).
  kMoveLearn = 30,
  kMoveEffectParticle = 31,
  kMoveEffectModel = 32,
  kMoveEffectLayout = 33, ///< The layouts of the battle intros.
  kBattleMoveChoreography = 34,
  kPokemonAmieEffect = 35, ///< The emotions of the Pokémon in Pokémon-Amie.
  kTrainerData = 36,
  kTrainerTypeData = 37, ///< The trainer classes.
  kTrainerPokemonData = 38,
  kMapLandData = 39, ///< The graphics of the overworld blocks.
  kMapMatrix = 40,
  kPokemonAmieMenu = 41,
  kPokemonAmieIcon = 42,
  kPssBattleReceive = 43, ///< The connection layouts of the PSS.
  kPssProfile = 44,
  kPssInviteWindow = 45,
  kPssInterfereWindow = 46, ///< The PSS layout over the overworld.
  kPssUserNotify = 47,
  kPssMessageWindow = 48,
  kPssIconSelect = 49,
  kPssPlaySelect = 50, ///< The selection of the battle or trade connection.
  kPssFavorite = 51,
  kPssPlayerSelect = 52,
  kPssYesNoDialog = 53,
  kPssMainMenu = 54,
  kPssConfig = 55,
  /// The layout to view a player and to interact with the player.
  kPssCharacterMenu = 56,
  kPssMatching = 57, ///< The layout of the battle settings.
  kPssInterfereInfo = 58,
  /// The sky and the textures of the overworld areas.
  kOverworldAreaEnvironment = 59,
  kWeather = 60, ///< The weather effects of the overworld.
  kBag = 61,
  kOverworldCameraAnimation = 62,
  kBattleShaders = 63, ///< The culling shaders.
  kOverworldEffect = 64, ///< The effect pack of the overworld.
  kBattleSpot = 65, ///< The Battle Spot layouts of the PSS.
  kTownMapInfo = 66, ///< The places of the Town Map.
  kTownMapLayout = 67,
  kTownMapNavLayout = 68,
  /// The menus of the title screen (Mystery Gift, Live Competition...).
  kTitleMenuLayout = 69,
  kSaveDataLayout = 70,
  kGameTextJapanese = 71,
  kGameTextKanji = 72,
  kGameTextEnglish = 73,
  kGameTextFrench = 74,
  kGameTextItalian = 75,
  kGameTextGerman = 76,
  kGameTextSpanish = 77,
  kGameTextKorean = 78,
  /// The texts of the story and of the characters.
  kScriptMessageJapanese = 79,
  kScriptMessageJapaneseKanji = 80,
  kScriptMessageEnglish = 81,
  kScriptMessageFrench = 82,
  kScriptMessageItalian = 83,
  kScriptMessageGerman = 84,
  kScriptMessageSpanish = 85,
  kScriptMessageKorean = 86,
  /// The overworld outfit models. Alpha Sapphire does not use them.
  kOverworldCustomizationData = 87,
  kBattleCustomizationData = 88, ///< The battle outfit models.
  kPokemonAmieScript = 89,
  kBoutique = 90, ///< The layouts of the Boutique (the clothing shop).
  kPokemonIcon = 91,
  kItemIcon = 92,
  /// The icons of the move categories (physical, special, status).
  kMoveCategoryIcon = 93,
  kMessageWindow = 94, ///< The layouts of the message windows.
  kPartyMenuCommon = 95, ///< The Exp. bar, the HP bar and the held item icon.
  kSummaryCommon = 96, ///< The small icons of the summary screen (markings...).
  kTimeIcon = 97, ///< The layout of the loading wheel.
  kMenuCursor = 98, ///< The layout of the red cursor frame.
  kPoffinIcon = 99,
  kPokemonVoice = 100, ///< The cries and the sound of the promotion videos.
  kPokemonAmieModel = 101, ///< The Poké Puff models.
  kBoutiqueData = 102, ///< The lights and the environment of the Boutique.
  kBox = 103,
  kPokeballModel = 104, ///< The Poké Ball models of the overworld (low detail).
  /// The Poké Ball models of the battles (high detail).
  kPokeballModelBattle = 105,
  kStarterSelect = 106,
  kShop = 107, ///< The layouts of the Poké Mart.
  kPlayerIcon = 108,
  kTrainerCard = 109, ///< The Trainer Card and its 3D camera.
  kTouchBarCommon = 110, ///< The touch bar of the Pokédex and of the PC boxes.
  kPcMenu = 111, ///< The layouts of the first PC screen.
  kTradeList = 112, ///< The layouts of the trade screen.
  kLinkBattleMenu = 113,
  kSuperTraining = 114,
  kSuperTrainingActorData = 115,
  kSuperTrainingAnimationData = 116,
  kSuperTrainingStageData = 117,
  kSuperTrainingBossData = 118,
  kSuperTrainingMookData = 119,
  kSuperTrainingBossAction = 120,
  kSuperTrainingMookAction = 121,
  kSuperTrainingBossAi = 122,
  kSuperTrainingMookAi = 123,
  kSuperTrainingMissileData = 124,
  kSuperTrainingFireData = 125,
  kSuperTrainingBulletData = 126,
  kSuperTrainingGoodsData = 127,
  kSuperTrainingItemData = 128,
  kSuperTrainingParticle = 129,
  kSuperTrainingParam = 130,
  kEvolutionDemo = 131,
  kPokedexData = 132,
  kTrainerModel = 133, ///< The trainer models of the battles (high detail).
  /// The menu with two choices (for example, to learn a move).
  kCommonDisplay = 134,
  kTrainerMessageData = 135,
  kBattleBackground = 136,
  kAreaObjectList = 137, ///< The lists of the characters of the areas.
  kGts = 138,
  kHoloCasterMailData = 139,
  kHoloCasterMail = 140, ///< The layouts and the models of the Holo Caster.
  kOPower = 141, ///< The layouts of the O-Powers.
  kBoxSearch = 142,
  kGymGimmickSequence = 143,
  kPokemonAmieApp = 144, ///< The scripts of the Pokémon-Amie room.
  kPokemonAmieBackground = 145,
  kPokemonAmiePokePuff = 146,
  kItemShortcutButton = 147,
  kMoveRelearner = 148, ///< The layouts of the Move Reminder.
  kPoffinCase = 149,
  kCaptureDemo = 150, ///< The cursor graphics of the capture tutorial.
  kPokemonRide = 151, ///< The animations of the Pokémon that the player rides.
  kCutsceneData = 152,
  kDialogueListMenu = 153, ///< The layout of the list of answers.
  kFormChangeEffect = 154,
  kMysteryGiftLayout = 155,
  kMysteryGiftEffect = 156, ///< The particle effect when a gift opens.
  kGameSyncLayout = 157,
  kHoloCasterShader = 158, ///< The static noise of the Holo Caster.
  kDialogCommon = 159, ///< The layout of the message box.
  kTrainerTexture = 160, ///< The pictures of the trainers.
  kBattleMatch = 161, ///< The layout of the online battle search.
  kCutsceneSequence = 162,
  kHmCutEffect = 163,
  kHmRockSmashEffect = 164,
  /// The Rock Smash effect on the walls of Victory Road.
  kHmRockSmashWallEffect = 165,
  kHmDigEffect = 166,
  kFont = 167,
  kFriendEntry = 168, ///< One friend of the Friend Safari list.
  kOverworldSpecialMotion = 169, ///< The motions that characters play in some scenes.
  kRegulation = 170,
  kBattleVideoSave = 171, ///< The graphics of the Battle Video recorder.
  kGrammar = 172, ///< The tables of the articles of each language.
  kTrialDownloadLayout = 173,
  kSortString = 174, ///< The sort tables of the clothes, the items...
  kH3dCommonShader = 175,
  kOverworldResident = 176,
  kCommunicationWait = 177,
  kScrollBar = 178,
  kFriendSafariSelect = 179,
  kGameResidentGraphics = 180,
  kPokedexDistribution = 181,
  /// The Pokémon of the Battle Maison (normal level).
  kBattleMaisonMovesets = 182,
  /// The trainers of the Battle Maison (normal level).
  kBattleMaisonTrainerData = 183,
  /// The Pokémon of the Battle Maison (super level).
  kSuperMaisonMovesets = 184,
  /// The trainers of the Battle Maison (super level).
  kSuperMaisonTrainerData = 185,
  kInverseBattleMovesets = 186,
  kHallOfFamePc = 187, ///< The Hall of Fame on the PC.
  kHomeButtonLock = 188,
  kMoveTable = 189, ///< The data of the moves.
  kEggMove = 190,
  kLevelUpMove = 191,
  kEvolutionTable = 192,
  kMegaEvolutionTable = 193,
  kGrowthTable = 194, ///< The experience tables of the levels.
  kSpeciesData = 195,
  kEggSpeciesTable = 196, ///< The species of the Eggs.
  kItemData = 197,
  kItemBattlePocket = 198,
  kBattleVideoPlayer = 199,
  kCommendation = 200, ///< The certificate of the full Pokédex.
  kLanguageSelect = 201,
  kNumberInput = 202,
  kPhotoViewer = 203,
  kEshop = 204, ///< The layouts of the gift downloads.
  kTrialHouseResult = 205,
  kWonderTrade = 206, ///< The layouts of Wonder Trade.
  kVsDemo = 207, ///< The layout before and after a link battle.
  /// The selection of a partner at the Battle Maison.
  kBattleMaisonSelect = 208,
  kPokemonCenter = 209, ///< The model of the inside of the Pokémon Center.
  kOverworldSubMotion = 210,
  kHmWaterfallSplash = 211,
  /// The icons of the types and of the status conditions.
  kGraphicFontCommon = 212,
  kGraphicFontBattle = 213, ///< The buttons and the Exp. bar of the battles.
  /// The "VS <name>" texts of the battle intros.
  kGraphicFontBattleEffect = 214,
  kGraphicFontMisc = 215,
  kGraphicFontPokemonAmie = 216,
  kGraphicFontSuperTraining = 217,
  kOverworldCommonSequence = 218,
  kLiveCup = 219,
  kBoutiqueEffect = 220, ///< The effect when the player tries an outfit.
  kFishingEffect = 221, ///< The water splash of the fishing rods.
  kPokemonAmieGoodsData = 222,
  kPokemonAmieCakeData = 223,
  kLowerScreenTutorial = 224, ///< Not used.
  /// The tutorials of Pokémon-Amie and of Super Training.
  kGraphicFontTutorial = 225,
  kBattlePartySelect = 226,
  kSystemIcon = 227, ///< The StreetPass and extra save data icons.
  kBattleVideoPlay = 228, ///< The bottom screen of the Battle Video player.
  kStaffRoll = 229, ///< The layout of the credits.
  kStaffRollData = 230,
  kStereoFrame = 231, ///< The black frame of the 3D effect.
  kGameOver = 232,
  kEncounterEffect = 233,
  kGraphicFontGameSync = 234,
  kGraphicFontPokedex = 235,
  kGraphicFontTheEnd = 236, ///< The "The End" text of the credits.
  /// The layout and the models of the Hall of Fame scene.
  kHallOfFameDemo = 237,
  kFatalError = 238,
  kGraphicFontNameInput = 239,
  kGraphicFontHallOfFameDemo = 240,
  kGameClearFade = 241, ///< The white fade at the end of the game.
  kContestData = 242,
  kPokeNavPlus = 243, ///< The PokéNav Plus app on the bottom screen.
  kGraphicFontPokeNavPlus = 244,
  kPokeNavPlusCommon = 245,
  kBuzzNav = 246,
  kAreaNav = 247,
  kDexNav = 248,
  kPlayNav = 249,
  /// The appeal screen of the second round of a contest.
  kContestAppealUi = 250,
  kSoaringOverworld = 251, ///< Soaring with Latias or Latios.
  kSoaringOther = 252,
  kSoaringEffect = 253,
  kSoaringCharacter = 254, ///< The models of the player on Latias or Latios.
  kSoaringLayout = 255,
  kPokedexUi = 256,
  kSecretBase = 257, ///< The models of the inside of the Secret Bases.
  kSecretBaseLayout = 258, ///< The bottom screen of the Secret Bases.
  kSecretBasePhoto = 259,
  kGymElectric = 260,
  kGymPsychic = 261, ///< The model of the Mossdeep Gym.
  kDexNavData = 262,
  kPokemonPicture = 263, ///< The pictures of the Pokémon (120 x 120): the Pokédex shows them.
  kContestEffect = 264,
  kContestPhoto = 265,
  kGymFlying = 266,
  /// The overworld models of the Pokémon that the player touches.
  kContactEncounter = 267,
  kContactEncounterData = 268,
  kIntroMovie = 269,
  kAreaRoute102 = 270,
  kGymFighting = 271,
  kGymFire = 272,
  kGymWater = 273,
  kEliteFour = 274, ///< The models of the Elite Four rooms.
  kHallOfFameRoom = 275,
  kGraphicFontTouchBar = 276,
  /// The Pokédex sprites of Ruby and Sapphire (Game Boy Advance).
  kPokemonSpriteRs = 277,
  kGraphicFontContestDebut = 278,
  kGraphicFontContestAppeal = 279,
  kGraphicFontContestResult = 280,
  kAreaRoute120 = 281, ///< The water reflections of Route 120.
  kOverworldScreenEffect = 282, ///< The Flash effect.
  kContestCamera = 283,
  /// The resources of the Pokémon that the player touches on Routes 104 and
  /// 105.
  kAreaWorld03 = 284,
  /// The resources of the Pokémon that the player touches on Routes 104 and
  /// 105.
  kAreaWorld05 = 285,
  kAreaRoute114 = 286,
  kAreaRoute124 = 287,
  kAreaUnderwater01 = 288,
  kAreaUnderwater02 = 289,
  kAreaUnderwater03 = 290,
  kHmFlyModel = 291, ///< The bird model of Fly and its animations.
  kAreaFortreeCity = 292,
  kChampionPassage = 293,
  kSecretBaseQr = 294,
  kAreaPacifidlogTown = 295,
  kAreaSootopolisCity = 296, ///< The water reflections of Sootopolis City.
  kAreaCaveOfOrigin = 297,
  kMotionBlur = 298,
};
#endif

} // namespace core

using core::ArchiveId;
