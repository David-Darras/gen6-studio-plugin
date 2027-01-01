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
 * @file address.h
 * @brief The addresses of the pokemon domain: Pokémon data, items, moves, evolutions.
 */

#pragma once

#include "core/game_variable.h"
#include "core/game.h"
#include "core/types.h"

namespace pokemon {
namespace address {

constexpr uptr kDataAccessorEncrypt =
    GAME_ADDRESS(0x00168814, 0x00168814, 0x00168DCC, 0x00168DCC);
constexpr uptr kDataAccessorDecrypt =
    GAME_ADDRESS(0x00168884, 0x00168884, 0x00168E3C, 0x00168E3C);
constexpr uptr kDataAccessorInitialize =
    GAME_ADDRESS(0x0013AA9C, 0x0013AA9C, 0x0012C2BC, 0x0012C2BC);
constexpr uptr kUtilsLoadPokemonExperienceTable =
    GAME_ADDRESS(0x00167FD4, 0x00167FD4, 0x0016886C, 0x0016886C);
constexpr uptr kUtilsGetPokemonMinimumExperience =
    GAME_ADDRESS(0x001681BC, 0x001681BC, 0x00168A28, 0x00168A28);
constexpr uptr kUtilsGetPokemonLevelFromExperience =
    GAME_ADDRESS(0x00168D60, 0x00168D60, 0x0014FDAC, 0x0014FDAC);
constexpr uptr kUtilsIsShiny =
    GAME_ADDRESS(0x00168AC8, 0x00168AC8, 0x00168F48, 0x00168F48);
/// The calculation of the six statistics and the effect of the nature.
constexpr uptr kCalcMaxHp =
    GAME_ADDRESS(0x00168DA8, 0x00168DA8, 0x001690C8, 0x001690C8);
constexpr uptr kCalcAttack =
    GAME_ADDRESS(0x00150280, 0x00150280, 0x0014FCF4, 0x0014FCF4);
constexpr uptr kCalcDefense =
    GAME_ADDRESS(0x001502B0, 0x001502B0, 0x0014FD24, 0x0014FD24);
constexpr uptr kCalcSpecialAttack =
    GAME_ADDRESS(0x001502E0, 0x001502E0, 0x0014FDF4, 0x0014FDF4);
constexpr uptr kCalcSpecialDefense =
    GAME_ADDRESS(0x00150310, 0x00150310, 0x0014FE24, 0x0014FE24);
constexpr uptr kCalcSpeed =
    GAME_ADDRESS(0x00150250, 0x00150250, 0x0014FCC4, 0x0014FCC4);
constexpr uptr kCalcNatureCorrection =
    GAME_ADDRESS(0x00168C20, 0x00168C20, 0x00169024, 0x00169024);
/// Tells if a nature raises or lowers a statistic. The screens use it to color the statistics.
constexpr uptr kNaturePowerTransform =
    GAME_ADDRESS(0x0039D2C4, 0x0039D2C4, 0x003B41B0, 0x003B41B0);
constexpr uptr kUtilsToShiny =
    GAME_ADDRESS(0x00168B68, 0x00168B68, 0x00168F6C, 0x00168F6C);
constexpr uptr kUtilsToNormal =
    GAME_ADDRESS(0x00168BC8, 0x00168BC8, 0x00168FCC, 0x00168FCC);
/// The function that turns the starting settings of a new Pokémon into exact values. It draws the
/// shiny value, and it repeats the draw more times when the player has the Shiny Charm.
constexpr uptr kResolveStartSettings =
    GAME_ADDRESS(0x0014F600, 0x0014F600, 0x0014EC00, 0x0014EC00);
constexpr uptr kGetSpeciesName =
    GAME_ADDRESS(0x00399BB8, 0x00399BB8, 0x003B08F8, 0x003B08F8);
/// The function of the Pokémon icons that gives the file of the archive 91 for
/// a species, a form, a sex and an egg flag (archive 93 on X and Y).
constexpr uptr kGetIconFile = GAME_ADDRESS(0x003FBCC0, 0x003FBCC0, 0x0041ECA0, 0x0041EC98);
/// The function of the Pokédex pictures that gives the file of the archive 263
/// for a Pokémon: it reads the species (u16), the form (u8), the sex (u8) and
/// the other-colors flag (u8) of a structure, and returns 0 for a species that
/// it does not know. XY: not known.
constexpr uptr kGetPictureFile = GAME_ADDRESS(0, 0, 0x004583E8, 0x004583E0);
/// The function that changes an icon with a palette into pixels, with a work
/// buffer: the image, the buffer and its size. XY: not known.
constexpr uptr kExpandIcon = GAME_ADDRESS(0x00339BBC, 0x00339BBC, 0x0034FC18, 0x0034FC18);
/// The function that makes a texture from an image file in memory: the texture,
/// the file, its size and the flags.
constexpr uptr kCreateTexture = GAME_ADDRESS(0x00135594, 0x00135594, 0x00134AD8, 0x00134AD8);
/// The same as kExpandIcon, with darker colors: the Pokédex. XY: not known.
constexpr uptr kExpandDarkIcon = GAME_ADDRESS(0, 0, 0x0034FDA8, 0x0034FDA8);
/// The same, with a work buffer of a heap, for the screens that draw an icon
/// on a 3D model: the image and the heap. XY: not known.
constexpr uptr kExpandModelIcon = GAME_ADDRESS(0x0013A7C4, 0x0013A7C4, 0x00139D60, 0x00139D60);
constexpr uptr kGetDefaultNickname =
    GAME_ADDRESS(0x0014F500, 0x0014F500, 0x00139E40, 0x00139E40);
constexpr uptr kSetAbilityName =
    GAME_ADDRESS(0x004287C8, 0x004287C8, 0x00451094, 0x0045108C);
constexpr uptr kSetMoveName =
    GAME_ADDRESS(0x0042820C, 0x0042820C, 0x004509FC, 0x004509F4);
constexpr uptr kGetAbilityName =
    GAME_ADDRESS(0x00399E50, 0x00399E50, 0x003B0D1C, 0x003B0D1C);
constexpr uptr kGetAbilityDescription =
    GAME_ADDRESS(0x00399E24, 0x00399E24, 0x003B0CF0, 0x003B0CF0);
constexpr uptr kGetMoveName =
    GAME_ADDRESS(0x0039EF68, 0x0039EF68, 0x003B5C54, 0x003B5C54);
constexpr uptr kLoadMoveData =
    GAME_ADDRESS(0x00175130, 0x00175130, 0x00175FB4, 0x00175FB4);
/// The description function is at 0x003B79D8.
constexpr uptr kItemDataGetName =
    GAME_ADDRESS(0x003A0CAC, 0x003A0CAC, 0x003B7A64, 0x003B7A64);
constexpr uptr kMoveDataTableWord =
    GAME_ADDRESS(0x0011F1F8, 0x0011F1F8, 0x0011F9CC, 0x0011F9CC);
INLINE uptr MoveDataTable() { return core::GameVariable(kMoveDataTableWord); }
/// The move data that the game keeps: a pointer to the buffer of the last move
/// (offset 4) and a pointer to the cache (offset 8). XY: not known.
constexpr uptr kMoveDataCacheWord =
    GAME_ADDRESS(0x00112B24, 0x00112B24, 0x001129F8, 0x001129F8);
INLINE uptr MoveDataCache() { return core::GameVariable(kMoveDataCacheWord); }
constexpr uptr kAppStatusUpdatePokemon =
    GAME_ADDRESS(0x006C64F8, 0x006C64F8, 0x007122B4, 0x007122B4);
constexpr uptr kPokedexFormTable =
    GAME_ADDRESS(0x0054BB34, 0x0054BB34, 0x0058C4A4, 0x0058C4A4);
/// The training friendship of a Pokémon (the steps that an egg has left before it hatches). The check of the eggs reads it: an egg
/// hatches when it is 0.
constexpr uptr kGetTrainingFriendship =
    GAME_ADDRESS(0x004A22C8, 0x004A22C8, 0x004D2254, 0x004D224C);
/// True for an egg (the second parameter 0: only a legal egg). XY: not found yet.
constexpr uptr kIsEgg = GAME_ADDRESS(0x004A30DC, 0x004A30DC, 0x004D302C, 0x004D3024);
/// XY: not verified (4 branches).
constexpr uptr kReplacePokemonModel =
    GAME_ADDRESS(0x00443818, 0x00443818, 0x00471404, 0x004713FC);
constexpr uptr kPokemonModelSettings =
    GAME_ADDRESS(0x00442000, 0x00442000, 0x0046F958, 0x0046F950);
/// Gives the box of a model to the screens that fit it in a frame (Boxes,
/// Summary, Pokédex...).
constexpr uptr kPokemonModelFrameBox =
    GAME_ADDRESS(0x00450778, 0x00450778, 0x0048007C, 0x00480074);
constexpr uptr kEncounterSetPokemon =
    GAME_ADDRESS(0x0071E034, 0x0071E038, 0x0078DB30, 0x0078DB30);
constexpr uptr kItemDataInitialize =
    GAME_ADDRESS(0x003A0DE8, 0x003A0DE8, 0x003B7B9C, 0x003B7B9C);
/// The two functions that the Bag calls to use a medicine on a Pokémon: the
/// check (a Pokémon, an item, a move, the heap) and the effect (a Pokémon, an
/// item, a move, the place, the helper of the Poké Assist power, the heap).
/// ORAS only.
constexpr uptr kItemRecoverCheck = GAME_ADDRESS(0x004404DC, 0x004404DC, 0x0046DCA0, 0x0046DC98);
constexpr uptr kItemRecover = GAME_ADDRESS(0x0043F778, 0x0043F778, 0x0046CE74, 0x0046CE6C);
/// The function of the Bag (a CRO) that makes the HP bar count up after a
/// medicine: the Bag object, the counter, the new HP, the maximum HP and the
/// place of the Pokémon.
constexpr uptr kBagHpBarStep = GAME_ADDRESS(0x006BA154, 0x006BA154, 0x00704AD8, 0x00704AD8);
/// The table of the item icons: one 32-bit number for each item. It gives the
/// file of the icon in the archive of the item icons.
constexpr uptr kItemIconTable = GAME_ADDRESS(0x00540B78, 0x00540B78, 0x0057C648, 0x0057C648);
/// The three places in the game code that hold the address of the table of the
/// item icons. ORAS only.
constexpr uptr kItemIconTableUser1 = GAME_ADDRESS(0x003FB54C, 0x003FB54C, 0x0041E520, 0x0041E518);
constexpr uptr kItemIconTableUser2 = GAME_ADDRESS(0x003FB5D4, 0x003FB5D4, 0x0041E5A8, 0x0041E5A0);
constexpr uptr kItemIconTableUser3 = GAME_ADDRESS(0x003FB770, 0x003FB770, 0x0041E744, 0x0041E73C);
constexpr uptr kItemDataGetParam =
    GAME_ADDRESS(0x004A3D3C, 0x004A3D3C, 0x004D3C8C, 0x004D3C84);
constexpr uptr kLoadEvolutionTable =
    GAME_ADDRESS(0x0039A23C, 0x0039A23C, 0x003B1108, 0x003B1108);
/// Makes a Pokémon evolve (the Pokémon, the next species, the place of the
/// evolution in the table). The form stays the same.
constexpr uptr kCoreEvolve =
    GAME_ADDRESS(0x0039E830, 0x0039E830, 0x003B5588, 0x003B5588);
/// Changes the form of a Pokémon (the Pokémon, the form): the ability, the
/// gender and the stats follow.
constexpr uptr kCoreChangeForm =
    GAME_ADDRESS(0x0039D56C, 0x0039D56C, 0x003B4458, 0x003B4458);
/// Changes the species of a Pokémon (the Pokémon, the species, the form): the
/// ability, the gender, the name and the stats follow.
constexpr uptr kCoreChangeSpecies =
    GAME_ADDRESS(0x0039D730, 0x0039D730, 0x0011F5FC, 0x0011F5FC);
/// The species and the form of the data of a Pokémon (the data is at +12 of
/// the Pokémon).
constexpr uptr kAccessorGetSpecies =
    GAME_ADDRESS(0x001532BC, 0x001532BC, 0x00153318, 0x00153318);
constexpr uptr kAccessorGetForm =
    GAME_ADDRESS(0x00153284, 0x00153284, 0x001532E0, 0x001532E0);
constexpr uptr kLoadMegaEvolutionTable =
    GAME_ADDRESS(0x00168108, 0x00168108, 0x00168974, 0x00168974);
constexpr uptr kGetMegaEvolvedFormNo =
    GAME_ADDRESS(0x004A0A14, 0x004A0A14, 0x004D09F0, 0x004D09E8);
/// Returns the first block of the data of a Pokémon (the data, 0). The
/// byte at +21 has the gender in the bits 1 and 2 and the form in the 5 high bits.
constexpr uptr kAccessorGetBlock = GAME_ADDRESS(0x0016B57C, 0x0016B57C, 0x0016BC00, 0x0016BC00);
constexpr uptr kCoreDataGetSpecies = GAME_ADDRESS(0x001532B4, 0x001532B4, 0x00153310, 0x00153310);
constexpr uptr kCoreDataGetForm = GAME_ADDRESS(0x0015327C, 0x0015327C, 0x001532D8, 0x001532D8);
constexpr uptr kCoreDataGetItem = GAME_ADDRESS(0x004A314C, 0x004A314C, 0x004D309C, 0x004D3094);
/// Returns true when the Pokémon knows a move (the Pokémon, the move).
constexpr uptr kCoreDataHasMove = GAME_ADDRESS(0x004A3534, 0x004A3534, 0x004D3484, 0x004D347C);
/// Returns the ability of the data of a Pokémon (the data is at +12 of the
/// Pokémon).
constexpr uptr kPokemonDataGetAbility =
    GAME_ADDRESS(0x004A1978, 0x004A1978, 0x004D193C, 0x004D1934);
/// Loads the data of a species: the object that keeps it, then the number of
/// the file in its archive.
constexpr uptr kLoadSpeciesData =
    GAME_ADDRESS(0x00174F28, 0x00174F28, 0x00175DAC, 0x00175DAC);
constexpr uptr kSpeciesBound[] = {
    GAME_ADDRESS(0x00174EA8, 0x00174EA8, 0x00168868, 0x00168868),
    GAME_ADDRESS(0x00167EC0, 0x00167EC0, 0x003B0ACC, 0x003B0ACC),
    GAME_ADDRESS(0x00167FCC, 0x00167FCC, 0x00139FB4, 0x00139FB4)};
constexpr uptr kResetMegaEvolution =
    GAME_ADDRESS(0x00441778, 0x00441778, 0x0046F204, 0x0046F1FC);
constexpr uptr kScriptAddPokemonToTeam =
    GAME_ADDRESS(0x007024A4, 0x007024A4, 0x0073F474, 0x0073F474);
constexpr uptr kGiftPokemonTable =
    GAME_ADDRESS(0x007A105C, 0x007A105C, 0x007EC06C, 0x007EC06C);
constexpr uptr kTradePokemonTable =
    GAME_ADDRESS(0x0054807C, 0x0054807C, 0x00586AE8, 0x00586AE8);
constexpr uptr kStaticEncounterTable =
    GAME_ADDRESS(0x0079746C, 0x0079746C, 0x007E4B20, 0x007E4B20);
constexpr uptr kHealTeam =
    GAME_ADDRESS(0x0039F2E4, 0x0039F2E4, 0x003B5FC0, 0x003B5FC0);
constexpr uptr kRemovePokemonFromTeam =
    GAME_ADDRESS(0x0039F3BC, 0x0039F3BC, 0x003B6098, 0x003B6098);
constexpr uptr kResetNickname =
    GAME_ADDRESS(0x0039E468, 0x0039E468, 0x003B51C0, 0x003B51C0);
constexpr uptr kUpdateRuntimeData =
    GAME_ADDRESS(0x0039C730, 0x0039C730, 0x003B360C, 0x003B360C);
constexpr uptr kCreateCoreDataFromDescriptor =
    GAME_ADDRESS(0x0014F994, 0x0014F994, 0x0014EF94, 0x0014EF94);
constexpr uptr kBattleCheckPokemonCaptured =
    GAME_ADDRESS(0x006DA3E4, 0x006DA3E4, 0x007247C8, 0x007247C8);
constexpr uptr kTechnicalMachineMoveTable =
    GAME_ADDRESS(0x00567A02, 0x00567A02, 0x005A69E2, 0x005A69E2);
constexpr uptr kDatabaseWord =
    GAME_ADDRESS(0x0011EC98, 0x0011EC98, 0x0011F16C, 0x0011F16C);
INLINE uptr Database() { return core::GameVariable(kDatabaseWord, 4); }
constexpr uptr kLoadMovepool =
    GAME_ADDRESS(0x0014F594, 0x0014F594, 0x0014EB80, 0x0014EB80);
/// The function of the game that reads the learnset of a species and a form
/// into a buffer that the caller owns. The Move Reminder calls it directly.
constexpr uptr kLoadMovepoolData =
    GAME_ADDRESS(0x00167EC8, 0x00167EC8, 0x00139EB0, 0x00139EB0);
/// The instructions of the game that have the size of a learnset: the memory
/// that one takes, the part that is emptied, the part that is copied, and the
/// count of its moves. The last one is for the load in the background, which
/// X and Y do not have.
constexpr uptr kMovepoolAllocSize =
    GAME_ADDRESS(0x0012B83C, 0x0012B83C, 0x0012BFD4, 0x0012BFD4);
constexpr uptr kMovepoolClearSize =
    GAME_ADDRESS(0x0012B848, 0x0012B848, 0x0012BFE0, 0x0012BFE0);
constexpr uptr kMovepoolCopySize =
    GAME_ADDRESS(0x001761C8, 0x001761C8, 0x0016BA6C, 0x0016BA6C);
constexpr uptr kMovepoolCountLimit =
    GAME_ADDRESS(0x00167FAC, 0x00167FAC, 0x00139F94, 0x00139F94);
constexpr uptr kMovepoolAsyncCountLimit =
    GAME_ADDRESS(0, 0, 0x003B0B38, 0x003B0B38);
constexpr uptr kMovepoolPointerWord =
    GAME_ADDRESS(0x001128BC, 0x001128BC, 0x00112790, 0x00112790);
INLINE uptr MovepoolPointer() { return core::GameVariable(kMovepoolPointerWord, 36); }
/// The pointer to the learnsets that the game keeps after a load.
constexpr uptr kMovepoolCachePointerWord =
    GAME_ADDRESS(0x001128BC, 0x001128BC, 0x00112790, 0x00112790);
INLINE uptr MovepoolCachePointer() { return core::GameVariable(kMovepoolCachePointerWord, GAME_CONSTANT(40, 48)); }
/// The tables that the game loaded and the ones that it keeps after a load.
/// Their pointers are after the word of kDatabaseWord, in this order:
/// experience, experience cache, evolution, evolution cache, Mega Evolution.
/// Checked in the disassembly of Alpha Sapphire and of X. A wrong offset makes
/// LoadedTables::Forget() write in another object.
INLINE uptr ExperienceTablePointer() { return core::GameVariable(kDatabaseWord, GAME_CONSTANT(52, 36)); }
INLINE uptr ExperienceTableCachePointer() { return core::GameVariable(kDatabaseWord, GAME_CONSTANT(56, 40)); }
INLINE uptr EvolutionTablePointer() { return core::GameVariable(kDatabaseWord, GAME_CONSTANT(68, 60)); }
INLINE uptr EvolutionTableCachePointer() { return core::GameVariable(kDatabaseWord, GAME_CONSTANT(72, 64)); }
INLINE uptr MegaEvolutionTablePointer() { return core::GameVariable(kDatabaseWord, GAME_CONSTANT(80, 72)); }
constexpr uptr kItemEvTotalLimitCheck =
    GAME_ADDRESS(0x0044A600, 0x0044A600, 0x00478894, 0x0047888C);
constexpr uptr kItemEvTotalLimitCheck2 =
    GAME_ADDRESS(0x0044A664, 0x0044A664, 0x004788F8, 0x004788F0);
constexpr uptr kItemEvTotalLimitClamp =
    GAME_ADDRESS(0x0044A670, 0x0044A670, 0x00478904, 0x004788FC);
constexpr uptr kItemEvStatLimitCheck1 =
    GAME_ADDRESS(0x00440948, 0x00440948, 0x0046E10C, 0x0046E104);
constexpr uptr kItemEvStatLimitCheck2 =
    GAME_ADDRESS(0x004409E8, 0x004409E8, 0x0046E1AC, 0x0046E1A4);
constexpr uptr kItemEvStatLimitCheck3 =
    GAME_ADDRESS(0x00440A88, 0x00440A88, 0x0046E24C, 0x0046E244);
constexpr uptr kItemEvStatLimitCheck4 =
    GAME_ADDRESS(0x00440B24, 0x00440B24, 0x0046E2E8, 0x0046E2E0);
constexpr uptr kItemEvStatLimitCheck5 =
    GAME_ADDRESS(0x00440BC0, 0x00440BC0, 0x0046E384, 0x0046E37C);
constexpr uptr kItemEvStatLimitCheck6 =
    GAME_ADDRESS(0x00440C60, 0x00440C60, 0x0046E424, 0x0046E41C);

constexpr uptr kUtilsFromBallIdToItemId =
    GAME_ADDRESS(0x003A0610, 0x003A0610, 0x003B7300, 0x003B7300);

/// The skeleton motion of a Pokémon model (the animations of the pack section
/// 5). ORAS only. The vtable is the one of the motion object that the game
/// makes for each Pokémon model. The functions are: set up the motion with its
/// data, the model and the heap; move the motion forward one frame; copy the
/// bones of the motion to a model; make a block of memory in a game heap.
constexpr uptr kMotionVtable = GAME_ADDRESS(0x0059C39C, 0x0059C39C, 0x005DED60, 0x005DED60);
constexpr uptr kMotionInitialize = GAME_ADDRESS(0x003A9E84, 0x003A9E84, 0x003C0CB4, 0x003C0CB4);
constexpr uptr kMotionUpdate = GAME_ADDRESS(0x003A8E18, 0x003A8E18, 0x003BFCBC, 0x003BFCBC);
constexpr uptr kMotionApplyToModel = GAME_ADDRESS(0x003A7F50, 0x003A7F50, 0x003BED24, 0x003BED24);
constexpr uptr kMotionIsAvailable = GAME_ADDRESS(0x00396D08, 0x00396D08, 0x003ADDB0, 0x003ADDB0);
constexpr uptr kHeapNew = GAME_ADDRESS(0x00122C60, 0x00122C60, 0x001235A8, 0x001235A8);
/// Plays the cry of a Pokémon. Arguments: the voice (0), the species, the form,
/// the kind of cry (0), and true for a cry in 3D. ORAS only.
constexpr uptr kPlayCry = GAME_ADDRESS(0x00427988, 0x00427988, 0x004500C8, 0x004500C0);
/// Reads the two files of a cry for a voice player: the player, the file of
/// the sequence, the file of the wave archive and a heap. kPlayCry calls it.
/// ORAS only.
constexpr uptr kLoadCryFiles = GAME_ADDRESS(0x00424794, 0x00424794, 0x0044CC80, 0x0044CC78);
/// The voice players of the game: the number of players is at +12 of the first
/// address, and the second address is the array of players. ORAS only.
constexpr uptr kVoiceManagerWord =
    GAME_ADDRESS(0x00107C44, 0x00107C44, 0x00107BC0, 0x00107BC0);
INLINE uptr VoiceManager() { return core::GameVariable(kVoiceManagerWord); }
constexpr uptr kVoicePlayersWord =
    ORAS_ADDRESS(0x00107BD0, 0x00107BD0);
INLINE uptr VoicePlayers() { return core::GameVariable(kVoicePlayersWord); }

} // namespace address
} // namespace pokemon
