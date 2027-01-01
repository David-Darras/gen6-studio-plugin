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
 * @brief The addresses of the overworld domain. Most of them are in the overworld CRO.
 */

#pragma once

#include "core/game_variable.h"
#include "core/game.h"
#include "core/types.h"

namespace overworld {
namespace address {
constexpr uptr kChangeMap =
    GAME_ADDRESS(0x003B9F14, 0x003B9F14, 0x003D625C, 0x003D6258);
constexpr uptr kSetDefaultPosition =
    GAME_ADDRESS(0x003E2B00, 0x003E2B00, 0x004040EC, 0x004040E4);
constexpr uptr kMapBlockVtable =
    GAME_ADDRESS(0x007B17F4, 0x007B17F4, 0x007FD7DC, 0x007FD7DC);
// XY: not verified (found near another vtable).
constexpr uptr kGetMapTile =
    GAME_ADDRESS(0x003E28D8, 0x003E28D8, 0x00403DB4, 0x00403DAC);
constexpr uptr kGetPlayerMovement =
    GAME_ADDRESS(0x007338E4, 0x007338EC, 0x00782A8C, 0x00782A8C);
/// Checks if the player can walk to the next tile with the D-pad.
/// Returns the hit bits: the map limit, the tile attribute, an object, the
/// height, or the end of the map.
constexpr uptr kPlayerHitCheckGrid = GAME_ADDRESS(0x00709F68, 0x00709F6C, 0x00757698, 0x00757698);
/// The same check for the walk with the Circle Pad (ORAS only).
constexpr uptr kPlayerHitCheckAnalog =
    GAME_ADDRESS(0x007088B4, 0x007088B8, 0x00755C58, 0x00755C58);
/// Starts the command of an action of the player (a walk, a run...), by its
/// number (ORAS only). Parameters: the player, the command, the direction.
constexpr uptr kPlayerSetCommand = GAME_ADDRESS(0x0071AAFC, 0x0071AB00, 0x0076A6F4, 0x0076A6F4);
/// Gives a model of the resident resources of the field (the grass, the
/// shadows, the particles...) by its number in the pack of the field. The
/// first parameter is the object that keeps these resources (ORAS only).
constexpr uptr kGetResidentModel = GAME_ADDRESS(0x0070D080, 0x0070D084, 0x0075B450, 0x0075B450);
constexpr uptr kLoadMapData =
    GAME_ADDRESS(0x003BCFA0, 0x003BCFA0, 0x003D9BD8, 0x003D9BD4);
/// The size of the table of the settings of all the maps, in bytes: a number in
/// the code that the game reads. It is the size of the memory that
/// the table gets, and the size that the table must have when the game has read
/// it.
constexpr uptr kZoneTableSize = GAME_ADDRESS(0x00112D50, 0x00112D50, 0x00112C04, 0x00112C04);
/// The pointer to the table of the settings of all the maps: the game reads the
/// table once, when it starts.
constexpr uptr kZoneTablePointerWord =
    GAME_ADDRESS(0x00112D4C, 0x00112D4C, 0x00112C00, 0x00112C00);
INLINE uptr ZoneTablePointer() { return core::GameVariable(kZoneTablePointerWord); }
/// The two checks that a map number is below the number of maps of the game:
/// "cmp rn, #536" (#360 in X and Y). The game stops when the number is not below.
constexpr uptr kZoneNumberCheck1 = GAME_ADDRESS(0x003BCDFC, 0x003BCDFC, 0x003D9A34, 0x003D9A30);
constexpr uptr kZoneNumberCheck2 = GAME_ADDRESS(0x003BD080, 0x003BD080, 0x003D9CB8, 0x003D9CB4);
/// The table of the script that each map loads when the player comes in: one
/// number for each map of the game, 536 of them (360 in X and Y).
constexpr uptr kZoneScriptTable = GAME_ADDRESS(0x00548CE8, 0x00548CE8, 0x00587D74, 0x00587D74);
/// The two words of the code that hold the address of kZoneScriptTable.
constexpr uptr kZoneScriptTableRef1 =
    GAME_ADDRESS(0x003DB580, 0x003DB580, 0x003FB6EC, 0x003FB6E4);
constexpr uptr kZoneScriptTableRef2 =
    GAME_ADDRESS(0x003DF9CC, 0x003DF9CC, 0x003FFA58, 0x003FFA50);
/// In the code of the field module: the call that stops the game when a map
/// block has less than 7 files (6 in X and Y) at the time the game starts to build it.
constexpr uptr kMapBlockFileCountCheck =
    GAME_ADDRESS(0x006D11D4, 0x006D11D4, 0x00711964, 0x00711964);
constexpr uptr kGetDexNavTable = ORAS_ADDRESS(0x004013AC, 0x004013A4);
constexpr uptr kGetOverworldBackgroundMusic =
    GAME_ADDRESS(0x003B0B10, 0x003B0B10, 0x003C79F8, 0x003C79F8);
constexpr uptr kVtable =
    GAME_ADDRESS(0x007AE4BC, 0x007AE4BC, 0x007FA2DC, 0x007FA2DC);
constexpr uptr kCallScriptVtable =
    GAME_ADDRESS(0x0059C630, 0x0059C630, 0x005DF018, 0x005DF018);
// XY: not verified (found near other vtables).
constexpr uptr kUpdateZoneWeather = ORAS_ADDRESS(0x00491A64, 0x00491A5C);
constexpr uptr kUpdateAreaWeather = ORAS_ADDRESS(0x00491A7C, 0x00491A74);
constexpr uptr kWeatherSetZone = GAME_ADDRESS(0x00462AA4, 0x00462AA4, 0, 0);
/// The functions of XY that give the color of the sky and of the horizon (Sky,
/// color, moment of the day, and for the sky the weather).
constexpr uptr kGetSkyColor = GAME_ADDRESS(0x0045D6FC, 0x0045D6FC, 0, 0);
constexpr uptr kGetHorizonColor = GAME_ADDRESS(0x0045DE7C, 0x0045DE7C, 0, 0);
constexpr uptr kLoadWorldLayout =
    GAME_ADDRESS(0x003E4E2C, 0x003E4E2C, 0x004072AC, 0x004072A4);
constexpr uptr kMapSettingsTableWord =
    GAME_ADDRESS(0x00112D4C, 0x00112D4C, 0x00112C00, 0x00112C00);
INLINE uptr MapSettingsTable() { return core::GameVariable(kMapSettingsTableWord); }
constexpr u32 kMapSettingsTableCount = GAME_CONSTANT(360, 536);

constexpr uptr kLoadMapCharacters =
    GAME_ADDRESS(0x003BE640, 0x003BE640, 0x003DBB50, 0x003DBB4C);
constexpr uptr kCompleteRegionModelList =
    GAME_ADDRESS(0x003D7654, 0x003D7654, 0x003F7648, 0x003F7640);
constexpr uptr kGetModelArchiveIndex =
    GAME_ADDRESS(0x0019B02C, 0x0019B02C, 0x0019C678, 0x0019C678);

constexpr uptr kGetDrawModel =
    GAME_ADDRESS(0x004ACAC8, 0x004ACAC8, 0x004E3F98, 0x004E3F90);
#ifdef GAME_XY
/// Starts a motion of a character. Arguments: draw model, number of the motion,
/// start it again when it plays already, repeat, frames of the mix with the
/// motion before. It is in the code of the overworld.
constexpr uptr kSetMotion = GAME_ADDRESS(0x007247A4, 0x007247A8, 0, 0);
/// Sets the speed of the motion of a draw model (1 is 30 frames per second).
constexpr uptr kSetMotionSpeed = 0x003AAA98;
#endif
/// Returns the chance (in percent) of a wild encounter at each step.
constexpr uptr kGetEncounterChance = GAME_ADDRESS(0x006ACC40, 0x006ACC40, 0x006F7620, 0x006F7620);
constexpr uptr kCallStaticEncounter =
    GAME_ADDRESS(0x0074A810, 0x0074A818, 0x0077D0C4, 0x0077D0C4);
/// Starts a trainer battle (game manager, parameter). The parameter has 16
/// bytes: see page_battle.cc.
constexpr uptr kStartTrainerBattle = GAME_ADDRESS(0x003BD404, 0x003BD404, 0x003DA0A0, 0x003DA09C);
/// Starts a script of the game as an event (game manager, script id, the
/// character that talks or null, then four parameters). ORAS only.
constexpr uptr kStartScript = GAME_ADDRESS(0x003BEBBC, 0x003BEBBC, 0x003DC118, 0x003DC114);
constexpr uptr kTradePokemon =
    GAME_ADDRESS(0x0073D180, 0x0073D188, 0x0074AC64, 0x0074AC64);
constexpr uptr kFlyCheck = GAME_ADDRESS(0, 0, 0x003EF8CC, 0x003EF8C4);
constexpr uptr kSimulateButtonPress =
    GAME_ADDRESS(0x006D7A74, 0x006D7A74, 0x00715C48, 0x00715C48);

constexpr uptr kPlayerCheckPushEvent =
    GAME_ADDRESS(0x006C64C4, 0x006C64C4, 0x0070B80C, 0x0070B80C);
constexpr uptr kPlayerCallSwimOnEvent =
    GAME_ADDRESS(0x006C6644, 0x006C6644, 0x0070B9E0, 0x0070B9E0);
constexpr uptr kPlayerIsSwimOn =
    GAME_ADDRESS(0x00733E94, 0x00733E9C, 0x00783008, 0x00783008);
constexpr uptr kMoveModelGetFacing =
    GAME_ADDRESS(0x006AA0A0, 0x006AA0A0, 0x006F3C30, 0x006F3C30);
constexpr uptr kPartyGetMember =
    GAME_ADDRESS(0x006AA8C0, 0x006AA8C0, 0x006F3B30, 0x006F3B30);

constexpr uptr kBerryTreeLocationTable =
    ORAS_ADDRESS(0x007E4458, 0x007E4458);
constexpr uptr kBerryIdTable = GAME_ADDRESS(0x0056797C, 0x0056797C, 0x005A695C, 0x005A695C);
constexpr uptr kBerryDefaultTable = ORAS_ADDRESS(0x0058C84C, 0x0058C84C);
/// The training bags of Super Training: 27 records of 12 bytes (the first one is empty).
constexpr uptr kTrainingBagTable = GAME_ADDRESS(0x007A1BD8, 0x007A1BD8, 0x007ED088, 0x007ED088);

constexpr uptr kHiddenItemPointer =
    GAME_ADDRESS(0x0011363C, 0x0011363C, 0x001135E0, 0x001135E0);
constexpr uptr kRandomHiddenItemPointer =
    ORAS_ADDRESS(0x003E85E8, 0x003E85E4);

/// The friend list and the friend flags that the system gives to the game.
/// X and Y only: the Friend Safari.
constexpr uptr kGetFriendKeyList = GAME_ADDRESS(0x0011B814, 0x0011B814, 0, 0);
constexpr uptr kGetFriendAttributeFlags =
    GAME_ADDRESS(0x0011B8BC, 0x0011B8BC, 0, 0);
/// Gives the three Pokémon of a safari (in the Field module). Not known in Y.
constexpr uptr kGetSafariPokemon = GAME_ADDRESS(0x007389CC, 0, 0, 0);

constexpr uptr kDecorationTable = ORAS_ADDRESS(0x005837DC, 0x005837DC);
constexpr u32 kDecorationCount = 174;
constexpr u32 kDecorationEntrySize = 40;
} // namespace address
} // namespace overworld