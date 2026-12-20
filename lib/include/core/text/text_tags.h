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
 * @file text_tags.h
 * @brief The one-character effects of the texts: colors, sizes, repeats.
 *
 * Each effect is one character that the font does not have, so the game
 * never uses it. The plugin gives each character its effect while a text is
 * drawn or measured:
 *
 * | Characters        | Effect on the next letters                           |
 * | ----------------- | ---------------------------------------------------- |
 * | 0xDD00            | The color of the text box again.                     |
 * | 0xDD01 to 0xDD0E  | One of the 14 named colors.                          |
 * | 0xE800 to 0xF7FF  | A color: 4 bits of red, 4 of green, 4 of blue.       |
 * | 0xDD50            | The normal size.                                     |
 * | 0xDD51 to 0xDD5F  | One of 15 sizes, from 50% to 400%.                   |
 * | 0xDD81 to 0xDD9F  | The letter before it again, 1 to 31 times.           |
 *
 * The character of a color is 0xE800 + red × 256 + green × 16 + blue, each
 * from 0 to 15. The game shows a value n of a color as n × 17 (0 to 255).
 * The block 0xC000 to 0xCFFF is not free: it holds the Korean syllables.
 *
 * The details of the sizes are in the source file.
 */

#pragma once

#include "common.h"

namespace core {
namespace text_tags {

constexpr u16 kBlock = 0xDD00;
constexpr u16 kNormalColor = 0xDD00;
constexpr u16 kNamedColorFirst = 0xDD01;
constexpr u16 kNamedColorCount = 14;
constexpr u16 kRgbFirst = 0xE800;
constexpr u16 kRgbCount = 0x1000;
constexpr u16 kNormalSize = 0xDD50;
constexpr u16 kSizeCount = 16; ///< The normal size, then 15 other sizes.
constexpr u16 kRepeatFirst = 0xDD81;
constexpr u16 kRepeatLast = 0xDD9F;

/// Returns true when the character is a color.
constexpr bool IsColor(u16 c) {
  return (c >= kNormalColor && c < kNamedColorFirst + kNamedColorCount) ||
         (c >= kRgbFirst && c < kRgbFirst + kRgbCount);
}

/// Returns true when the character is a color or a size.
constexpr bool IsLook(u16 c) {
  return IsColor(c) || (c >= kNormalSize && c < kNormalSize + kSizeCount);
}

/// Returns true when the character is a repeat of the letter before it.
constexpr bool IsRepeat(u16 c) {
  return c >= kRepeatFirst && c <= kRepeatLast;
}

/// Returns true when the character is one of the effects.
constexpr bool IsDefined(u16 c) { return IsLook(c) || IsRepeat(c); }

/// Returns true when the keyboard of the game offers the character. It offers
/// the effects, but only 64 of the 4096 colors: each of red, green and blue
/// is 0, 5, 10 or 15. Sango Studio gives the others.
constexpr bool IsOffered(u16 c) {
  return IsDefined(c) &&
         (c < kRgbFirst || (((c - kRgbFirst) >> 8) % 5 == 0 &&
                            (((c - kRgbFirst) >> 4) & 15) % 5 == 0 &&
                            (c & 15) % 5 == 0));
}

/// With true, each effect shows a small mark in the text: a square in the
/// color, the letter A in the size, a cross and the number of a repeat. The
/// keyboard uses it to show the player what a key does.
void ShowMarks(bool show);

} // namespace text_tags
} // namespace core
