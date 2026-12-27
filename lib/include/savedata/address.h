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
 * @brief The addresses of the functions of the PC boxes.
 */

#pragma once

#include "common.h"
#include "core/game.h"

namespace savedata {
namespace address {

// The functions of the object of the Pokémon of the boxes. The first parameter
// is always the object.

/// Swaps all the Pokémon of two boxes (box, box, heap).
constexpr uptr kBoxSwapBoxes = GAME_ADDRESS(0x0042DF5C, 0x0042DF5C, 0x00458EB4, 0x00458EAC);
/// Reads a Pokémon in an object that exists (Pokémon, box, place).
constexpr uptr kBoxRead = GAME_ADDRESS(0x0042DFE8, 0x0042DFE8, 0x00458F40, 0x00458F38);
/// Makes an object with a Pokémon (box, place, heap).
constexpr uptr kBoxReadNew = GAME_ADDRESS(0x0042E060, 0x0042E060, 0x00458FB8, 0x00458FB0);
/// Puts a Pokémon in an empty place (Pokémon, box, place, work object).
/// Returns 0 when the place is not empty.
constexpr uptr kBoxPut = GAME_ADDRESS(0x0042E17C, 0x0042E17C, 0x004590D4, 0x004590CC);
/// Looks for an empty place from a box and a place, and writes them (pointer
/// of the box, pointer of the place, work object). Returns 0 when all is full.
constexpr uptr kBoxFindEmpty = GAME_ADDRESS(0x0042E2C4, 0x0042E2C4, 0x0045921C, 0x00459214);
/// Moves a rectangle of Pokémon (box, place, box, place, width, height, work
/// object, heap).
constexpr uptr kBoxMove = GAME_ADDRESS(0x0042E55C, 0x0042E55C, 0x004594BC, 0x004594B4);
/// Returns 1 when a place has a Pokémon (box, place, work object, eggs too).
constexpr uptr kBoxHasPokemon = GAME_ADDRESS(0x0042E77C, 0x0042E77C, 0x004596DC, 0x004596D4);
/// Empties a place (box, place, heap).
constexpr uptr kBoxClearWithHeap = GAME_ADDRESS(0x0042E838, 0x0042E838, 0x00459798, 0x00459790);
/// Empties a place (box, place, work object).
constexpr uptr kBoxClear = GAME_ADDRESS(0x0042E8EC, 0x0042E8EC, 0x0045984C, 0x00459844);
/// Swaps two places (box, place, box, place, heap).
constexpr uptr kBoxSwap = GAME_ADDRESS(0x0042E954, 0x0042E954, 0x004598B4, 0x004598AC);
/// Returns the number of Pokémon in a box (box, work object).
constexpr uptr kBoxCount = GAME_ADDRESS(0x0042EA34, 0x0042EA34, 0x00459994, 0x0045998C);
/// Writes a Pokémon over a place (Pokémon, box, place).
constexpr uptr kBoxWrite = GAME_ADDRESS(0x0042EA48, 0x0042EA48, 0x004599A8, 0x004599A0);
/// Opens more boxes when the first ones have Pokémon (heap). The game calls it
/// before it makes the PC box screen.
constexpr uptr kBoxOpenMore = GAME_ADDRESS(0x0042EAC0, 0x0042EAC0, 0x00459A20, 0x00459A18);
/// Puts a Pokémon in the first empty place of a box (Pokémon, box, work
/// object).
constexpr uptr kBoxPutInBox = GAME_ADDRESS(0x0042EFD0, 0x0042EFD0, 0x00459F30, 0x00459F28);

// The functions of the object of the names of the boxes. The first parameter
// is always the object.

/// Swaps the names and the wallpapers of two boxes (box, box, heap).
constexpr uptr kBoxNamesSwap = GAME_ADDRESS(0x004350F8, 0x004350F8, 0x00462398, 0x00462390);
/// Changes a name (text, box).
constexpr uptr kBoxSetName = GAME_ADDRESS(0x00435304, 0x00435304, 0x004625A4, 0x0046259C);
/// Changes a wallpaper (box, wallpaper).
constexpr uptr kBoxSetWallpaper = GAME_ADDRESS(0x00435318, 0x00435318, 0x004625B8, 0x004625B0);
/// Keeps the box that the screen shows first (box).
constexpr uptr kBoxSetCurrent = GAME_ADDRESS(0x00435324, 0x00435324, 0x004625C4, 0x004625BC);
/// Returns the number of open boxes.
constexpr uptr kBoxGetOpenCount = GAME_ADDRESS(0x004B0E14, 0x004B0E14, 0x004E9EB4, 0x004E9EAC);
/// Returns the text of a name (box).
constexpr uptr kBoxGetName = GAME_ADDRESS(0x004B0E1C, 0x004B0E1C, 0x004E9EBC, 0x004E9EB4);
/// Returns a wallpaper (box).
constexpr uptr kBoxGetWallpaper = GAME_ADDRESS(0x004B0E2C, 0x004B0E2C, 0x004E9ECC, 0x004E9EC4);
/// Returns the box that the screen shows first.
constexpr uptr kBoxGetCurrent = GAME_ADDRESS(0x004B0E38, 0x004B0E38, 0x004E9ED8, 0x004E9ED0);

// The module of the PC box screen, at its usual place.

/// The table of the process of the screen.
constexpr uptr kBoxScreenVtable = GAME_ADDRESS(0x00856378, 0x00856378, 0x008AF37C, 0x008AF37C);
/// Goes to the next box or the box before (screen, 1 or -1).
constexpr uptr kBoxScreenScroll = GAME_ADDRESS(0x0083FC1C, 0x0083FC1C, 0x00898E38, 0x00898E38);
/// Opens the list of all the boxes.
constexpr uptr kBoxScreenOpenList = GAME_ADDRESS(0x008406A0, 0x008406A0, 0x008997D4, 0x008997D4);
/// Closes the list of all the boxes.
constexpr uptr kBoxScreenCloseList = GAME_ADDRESS(0x00849DC4, 0x00849DC4, 0x008A2EC4, 0x008A2EC4);
/// Reads the buttons and the touch screen in the three modes with L and R:
/// organize the boxes, take a Pokémon and move the items. Each function returns
/// the number of the action of the player.
constexpr uptr kBoxScreenReadOrganize = GAME_ADDRESS(0x0084C99C, 0x0084C99C, 0x008A5A9C, 0x008A5A9C);
constexpr uptr kBoxScreenReadWithdraw = GAME_ADDRESS(0x0084D0CC, 0x0084D0CC, 0x008A61CC, 0x008A61CC);
constexpr uptr kBoxScreenReadItems = GAME_ADDRESS(0x0084D590, 0x0084D590, 0x008A6690, 0x008A6690);
/// Where these functions return when the player holds nothing.
constexpr uptr kBoxScreenOrganizeReturn = GAME_ADDRESS(0x00834FA8, 0x00834FA8, 0x0088E11C, 0x0088E11C);
constexpr uptr kBoxScreenWithdrawReturn = GAME_ADDRESS(0x0083A7D8, 0x0083A7D8, 0x008939A8, 0x008939A8);
constexpr uptr kBoxScreenItemsReturn = GAME_ADDRESS(0x0083BC78, 0x0083BC78, 0x00894E50, 0x00894E50);

} // namespace address
} // namespace savedata
