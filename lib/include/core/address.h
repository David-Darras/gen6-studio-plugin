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

#pragma once

#include "core/game_variable.h"
#include "core/game.h"
#include "core/types.h"
#include "system/address.h"

namespace core {
namespace address {

constexpr uptr kTitleScreenVtable =
    GAME_ADDRESS(0x006C7354, 0x006C7354, 0x00747320, 0x00747320);
constexpr uptr kIntroductionVtable =
    GAME_ADDRESS(0x006B49F8, 0x006B49F8, 0x007203C8, 0x007203C8);
constexpr uptr kSelectStarterVtable =
    GAME_ADDRESS(0x006AF8C4, 0x006AF8C4, 0x006FA8DC, 0x006FA8DC);
constexpr uptr kStarter = GAME_ADDRESS(0, 0, 0x0804F3F0, 0x0804F3F0);
constexpr uptr kStarterModel = GAME_ADDRESS(0, 0, 0x08249898, 0x08249898);
/// X and Y: the two words of the code of the starter screen that hold the places of its
/// tables, the one of Kalos and the one of Kanto. The game fills them when it loads the code.
constexpr uptr kStarterTablePointer = GAME_ADDRESS(0x006AB464, 0x006AB464, 0, 0);
constexpr uptr kKantoStarterTablePointer = GAME_ADDRESS(0x006AB468, 0x006AB468, 0, 0);

/// The state function of the title event (the event, the manager). It
/// returns 0 while the event goes on.
constexpr uptr kTitleEventUpdate = GAME_ADDRESS(0x003F83C0, 0x003F83C0, 0x0041AC84, 0x0041AC7C);
/// Returns true when the main save data is loaded (the save manager).
constexpr uptr kIsSaveLoaded =
    GAME_ADDRESS(0x004785E4, 0x004785E4, 0x004A7328, 0x004A7320);
/// The instruction that sets the "back to the title screen" flag of the
/// title event: it stores r9 (the flag that the game gives). X and Y store 1
/// with r1, in the function that makes the event with the flag.
constexpr uptr kTitleEventBackFlag =
    GAME_ADDRESS(0x003F8328, 0x003F8328, 0x0033B588, 0x0033B588);

constexpr uptr kTitleScreenTopVideoId =
    ORAS_ADDRESS(0x00740378, 0x00740378);
constexpr uptr kTitleScreenBottomVideoId =
    ORAS_ADDRESS(0x0074039C, 0x0074039C);
constexpr uptr kTitleScreenDelay = ORAS_ADDRESS(0x00740390, 0x00740390);
constexpr uptr kTitleScreenShadow = ORAS_ADDRESS(0x00740104, 0x00740104);
constexpr uptr kTitleScreenSequenceSync =
    ORAS_ADDRESS(0x00739778, 0x00739778);
constexpr uptr kTitleScreenPokemonCrySpecies =
    ORAS_ADDRESS(0x00740498, 0x00740498);
constexpr uptr kTitleScreenPokemonCryVolume =
    ORAS_ADDRESS(0x0074049C, 0x0074049C);

// The engine, the scripts and the shops.
constexpr uptr kCoreWord =
    GAME_ADDRESS(0x00106A90, 0x00106A90, 0x00106ACC, 0x00106ACC);
INLINE uptr Core() { return core::GameVariable(kCoreWord); }
constexpr uptr kUpdateFrame =
    GAME_ADDRESS(0x0011E9D0, 0x0011E9D0, 0x0011EEA4, 0x0011EEA4);
constexpr uptr kEventTableCheckFlag =
    GAME_ADDRESS(0x00140474, 0x00140474, 0x0012FE90, 0x0012FE90);
constexpr uptr kEventTableResetFlag =
    GAME_ADDRESS(0x0011F370, 0x0011F370, 0x0011FB38, 0x0011FB38);
constexpr uptr kEventTableSetFlag =
    GAME_ADDRESS(0x003E4A1C, 0x003E4A1C, 0x00406E9C, 0x00406E94);
constexpr uptr kDoFieldMove =
    GAME_ADDRESS(0x003B7A8C, 0x003B7A8C, 0x003D40F0, 0x003D40EC);
/// XY: not verified (found by its content).
constexpr uptr kTrainerModelTable =
    GAME_ADDRESS(0x005481C0, 0x005481C0, 0x00586B8A, 0x00586B8A);
constexpr uptr kStartBackupThread =
    GAME_ADDRESS(0x00431A68, 0x00431A68, 0x0045D6C4, 0x0045D6BC);
constexpr uptr kKeyboardUpdateKeys =
    GAME_ADDRESS(sys::address::kMemoryRegionKeyboard + 0x22E8, sys::address::kMemoryRegionKeyboard + 0x22E8, 0x00744540, 0x00744540);

constexpr uptr kScriptEngineInstanceWord =
    GAME_ADDRESS(0x0010B280, 0x0010B280, 0x0010B37C, 0x0010B37C);
INLINE uptr ScriptEngineInstance() { return core::GameVariable(kScriptEngineInstanceWord); }
constexpr uptr kScriptDescriptorSetup =
    GAME_ADDRESS(0x003DB430, 0x003DB430, 0x003FB59C, 0x003FB594);
constexpr uptr kScriptPawnBaseLoad =
    GAME_ADDRESS(0x00394924, 0x00394924, 0x003AB0C8, 0x003AB0C8);
constexpr uptr kScriptRaiseError =
    GAME_ADDRESS(0x004D073C, 0x004D073C, 0x00506314, 0x0050630C);
constexpr uptr kScriptNativesCommon =
    GAME_ADDRESS(0x0079F2A0, 0x0079F2A0, 0x007EA58C, 0x007EA58C);
constexpr uptr kScriptNativesState =
    GAME_ADDRESS(0x0079FC9C, 0x0079FC9C, 0x007EB234, 0x007EB234);
constexpr uptr kScriptNativesInteractive =
    GAME_ADDRESS(0x007A0304, 0x007A0304, 0x007EB99C, 0x007EB99C);
constexpr uptr kScriptNativesPokemonCenter =
    GAME_ADDRESS(0x007A0364, 0x007A0364, 0x007EB9FC, 0x007EB9FC);
constexpr uptr kScriptNativesMapEffects =
    GAME_ADDRESS(0x007A0774, 0x007A0774, 0x007EBAAC, 0x007EBAAC);
constexpr uptr kScriptNativesBattleFacility =
    GAME_ADDRESS(0x007A0D64, 0x007A0D64, 0x007EBB44, 0x007EBB44);
constexpr uptr kScriptNativesOverworldServices =
    GAME_ADDRESS(0x007A0EFC, 0x007A0EFC, 0x007EBCDC, 0x007EBCDC);
constexpr uptr kScriptNativesNpcAi =
    GAME_ADDRESS(0x007A0FAC, 0x007A0FAC, 0x007EBFBC, 0x007EBFBC);
constexpr uptr kScriptNativesProgram =
    GAME_ADDRESS(0x0054929C, 0x0054929C, 0x005885E8, 0x005885E8);
// The natives that every script has: random numbers, sounds and fades.
constexpr uptr kScriptNativesBase =
    GAME_ADDRESS(0x0053F730, 0x0053F730, 0x0057A860, 0x0057A860);
// The four places where an overworld script waits for a key press, and
// the cutscene player. Each one returns "done" when it is patched.
constexpr uptr kScriptWaitKeyPress0 =
    GAME_ADDRESS(0x0070189C, 0x0070189C, 0x0073E86C, 0x0073E86C);
constexpr uptr kScriptWaitKeyPress1 =
    GAME_ADDRESS(0x007076DC, 0x007076E0, 0x007449E0, 0x007449E0);
constexpr uptr kScriptWaitKeyPress2 =
    GAME_ADDRESS(0x003F6F0C, 0x003F6F0C, 0x0041998C, 0x00419984);
constexpr uptr kScriptWaitKeyPress3 =
    GAME_ADDRESS(0x003F6E28, 0x003F6E28, 0x004198A0, 0x00419898);
constexpr uptr kScriptPlayCutscene =
    GAME_ADDRESS(0x0073E3C8, 0x0073E3D0, 0x0074BE5C, 0x0074BE5C);

/// XY: the function has four parameters, the fifth of the hook is not read.
constexpr uptr kLoadShopItems =
    GAME_ADDRESS(0x003310CC, 0x003310CC, 0x00346554, 0x00346554);
constexpr uptr kUnloadShopItems =
    GAME_ADDRESS(0x003313A4, 0x003313A4, 0x00346AE0, 0x00346AE0);
constexpr uptr kShopGetItemName =
    GAME_ADDRESS(0x00331348, 0x00331348, 0x00346A44, 0x00346A44);
constexpr uptr kShopGetItemInfo =
    GAME_ADDRESS(0x00331324, 0x00331324, 0x003469E0, 0x003469E0);
constexpr uptr kShopDisplayItemInfo =
    GAME_ADDRESS(0x003C68AC, 0x003C68AC, 0x003E6554, 0x003E6550);
constexpr uptr kShopPurchaseItem =
    GAME_ADDRESS(0x003C69BC, 0x003C69BC, 0x003E6768, 0x003E6764);
constexpr uptr kBagAddItem =
    GAME_ADDRESS(0x004362FC, 0x004362FC, 0x00463758, 0x00463750);

constexpr uptr kOverworldMenuAppAllocSize =
    GAME_ADDRESS(0x003BA6F4, 0x003BA6F4, 0x003D6D1C, 0x003D6D18);
/// XY: not verified (31 of 40 words match).
constexpr uptr kTopMenuAppAllocSize =
    GAME_ADDRESS(0x003BB9C4, 0x003BB9C4, 0x003D81D8, 0x003D81D4);
constexpr uptr kTownMapCallback =
    GAME_ADDRESS(0x003CF0B0, 0x003CF0B0, 0x003EF8A0, 0x003EF898);

} // namespace address
} // namespace core
