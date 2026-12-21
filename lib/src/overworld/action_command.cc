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
 * @file action_command.cc
 * @brief The numbers of the character movements in each game.
 */

#include "overworld/constant/action_command.h"
#include "common.h"

namespace overworld {

#ifdef GAME_XY
namespace {
// The movement numbers of Omega Ruby and Alpha Sapphire, then the number of
// the same movement in X and Y. A movement that is not in the table does not
// exist in X and Y. The table is in the order of the first number.
struct Entry {
  u16 oras;
  u16 xy;
};

constexpr Entry kTable[] = {
  {0, 0}, {1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}, {6, 6}, {7, 7}, {8, 8},
  {10, 9}, {11, 10}, {12, 11}, {13, 12}, {14, 13}, {15, 14}, {16, 15},
  {17, 16}, {18, 17}, {19, 18}, {20, 19}, {21, 20}, {22, 21}, {23, 22},
  {26, 23}, {27, 24}, {28, 25}, {29, 26}, {30, 27}, {31, 28}, {32, 29},
  {33, 30}, {34, 31}, {35, 32}, {36, 33}, {37, 34}, {38, 35}, {39, 36},
  {41, 37}, {42, 38}, {43, 39}, {44, 40}, {45, 41}, {46, 42}, {47, 43},
  {48, 44}, {49, 45}, {50, 46}, {51, 47}, {52, 48}, {53, 49}, {54, 50},
  {55, 51}, {56, 52}, {57, 53}, {58, 54}, {59, 55}, {60, 56}, {61, 57},
  {62, 58}, {63, 59}, {64, 60}, {65, 61}, {66, 62}, {67, 63}, {68, 64},
  {69, 65}, {70, 66}, {71, 67}, {72, 68}, {73, 69}, {74, 70}, {75, 71},
  {76, 72}, {77, 73}, {78, 74}, {79, 75}, {102, 79}, {103, 80}, {104, 81},
  {105, 82}, {106, 83}, {107, 84}, {108, 85}, {109, 86}, {110, 87}, {112, 88},
  {113, 89}, {114, 90}, {115, 91}, {116, 92}, {117, 93}, {118, 94}, {119, 95},
  {120, 96}, {121, 97}, {122, 98}, {123, 99}, {124, 100}, {125, 101},
  {126, 102}, {127, 103}, {128, 104}, {129, 105}, {130, 106}, {131, 107},
  {132, 108}, {133, 109}, {134, 113}, {135, 114}, {136, 115}, {137, 116},
  {138, 117}, {139, 118}, {140, 119}, {141, 120}, {142, 121}, {143, 122},
  {144, 123}, {145, 127}, {146, 128}, {147, 129}, {148, 130}, {149, 131},
  {150, 132}, {154, 133}, {155, 134}, {157, 143}, {160, 144}, {161, 145},
  {162, 146}, {163, 147}, {164, 148}, {166, 149}, {167, 150}, {168, 151},
  {169, 152}, {170, 153}, {171, 154}, {172, 155}, {174, 139}, {175, 140},
  {176, 141}, {177, 142}, {178, 179}, {179, 182}, {180, 159}, {181, 160},
  {182, 161}, {183, 162}, {184, 180}, {185, 183}, {198, 167}, {199, 168},
  {200, 169}, {201, 170}, {202, 185}, {203, 188}, {204, 171}, {205, 172},
  {206, 173}, {207, 174}, {208, 186}, {209, 189}, {229, 191}, {230, 192},
  {231, 193}, {232, 194}, {233, 195}, {239, 202}, {240, 203}, {241, 204},
  {243, 205}, {244, 206}, {245, 207}, {246, 208}, {247, 209}, {248, 210},
  {249, 211}, {65535, 65535},
};
} // namespace

u32 GameValue(ActionCommand command) {
  const u32 value = static_cast<u32>(command);
  if (value >= static_cast<u32>(ActionCommand::kEndList)) return value;
  u32 low = 0;
  u32 high = SIZE(kTable);
  while (low < high) {
    const u32 middle = (low + high) / 2;
    if (kTable[middle].oras < value) {
      low = middle + 1;
    } else {
      high = middle;
    }
  }
  if (low < SIZE(kTable) && kTable[low].oras == value) return kTable[low].xy;
  return kUnavailableAction;
}
#else
u32 GameValue(ActionCommand command) {
  return static_cast<u32>(command);
}
#endif

} // namespace overworld
