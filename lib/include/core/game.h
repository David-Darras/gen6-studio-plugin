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
 * @file game.h
 * @brief Selects the addresses and the constants of the target game.
 *
 * The Makefile defines one game of GAME_X, GAME_Y, GAME_OMEGA_RUBY and
 * GAME_ALPHA_SAPPHIRE, and the family of the game: GAME_XY (X and Y) or
 * GAME_ORAS (Omega Ruby and Alpha Sapphire). Each address of the library has
 * one value for each of the four games, in the order X, Y, Omega Ruby, Alpha
 * Sapphire. The value 0 means that nobody found the address for this game yet.
 *
 * The addresses of the code are the addresses of version 1.5 of X and Y and
 * of version 1.4 of Omega Ruby and Alpha Sapphire. The addresses of a module
 * that the game loads when it needs it are the addresses of its usual place
 * (see core/module.h).
 *
 * @code
 * constexpr uptr kHealTeam =
 *     GAME_ADDRESS(0x0039F2E4, 0x0039F2E4, 0x003B5FC0, 0x003B5FC0);
 * //               X          Y          Omega Ruby Alpha Sapphire
 * @endcode
 */

#pragma once

#if defined(GAME_XY) && defined(GAME_ORAS)
#error "GAME_XY and GAME_ORAS are exclusive"
#endif

#if defined(GAME_XY)
#if defined(GAME_X) == defined(GAME_Y)
#error "Build with -DGAME_X or -DGAME_Y (and not both)"
#endif
/// Selects the address of the target game from its four values.
#if defined(GAME_X)
#define GAME_ADDRESS(x, y, omega_ruby, alpha_sapphire) (x)
#else
#define GAME_ADDRESS(x, y, omega_ruby, alpha_sapphire) (y)
#endif
/// Selects a constant of the target family: the first value for X and Y.
#define GAME_CONSTANT(xy, oras) (xy)
/// An address of a function or data that only the plugin of ORAS uses, because
/// X and Y do not have it or do this work in another way. It is 0 for X and Y.
#define ORAS_ADDRESS(omega_ruby, alpha_sapphire) (0)
#elif defined(GAME_ORAS)
#if defined(GAME_OMEGA_RUBY) == defined(GAME_ALPHA_SAPPHIRE)
#error "Build with -DGAME_OMEGA_RUBY or -DGAME_ALPHA_SAPPHIRE (and not both)"
#endif
#if defined(GAME_OMEGA_RUBY)
#define GAME_ADDRESS(x, y, omega_ruby, alpha_sapphire) (omega_ruby)
#define ORAS_ADDRESS(omega_ruby, alpha_sapphire) (omega_ruby)
#else
#define GAME_ADDRESS(x, y, omega_ruby, alpha_sapphire) (alpha_sapphire)
#define ORAS_ADDRESS(omega_ruby, alpha_sapphire) (alpha_sapphire)
#endif
/// Selects a constant of the target family: the second value for ORAS.
#define GAME_CONSTANT(xy, oras) (oras)
#else
#error "Build with -DGAME_XY or -DGAME_ORAS"
#endif

/// The title id of the target game, as a string for the folder of the plugin
/// on the SD card (sdmc:/luma/plugins/<title id>).
#if defined(GAME_X)
#define GAME_TITLE_ID u"0004000000055D00"
#define GAME_TITLE_ID_TEXT "0004000000055D00"
#elif defined(GAME_Y)
#define GAME_TITLE_ID u"0004000000055E00"
#define GAME_TITLE_ID_TEXT "0004000000055E00"
#elif defined(GAME_OMEGA_RUBY)
#define GAME_TITLE_ID u"000400000011C400"
#define GAME_TITLE_ID_TEXT "000400000011C400"
#else
#define GAME_TITLE_ID u"000400000011C500"
#define GAME_TITLE_ID_TEXT "000400000011C500"
#endif

/// The folder of Gen6 Studio for the target game on the SD card: each game has
/// its own files. Add the rest of the path as a literal:
/// GEN6_STUDIO_FOLDER u"/species/0.bin".
#define GEN6_STUDIO_FOLDER u"sdmc:/gen6-studio/" GAME_TITLE_ID
/// The same, as a text of the menu: GEN6_STUDIO_TEXT "/tables.bin".
#define GEN6_STUDIO_TEXT "sdmc:/gen6-studio/" GAME_TITLE_ID_TEXT
