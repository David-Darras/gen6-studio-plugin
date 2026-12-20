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
 * @file text_tags.cc
 * @brief Adds colors, sizes and repeats to the texts of the game.
 *
 * A tag of a text is `0x0010`, the number of the next values, the code of
 * the tag, then its parameters. The code of the game skips a tag of the
 * group 0xBD that it does not know, so a text with these tags shows
 * correctly without the plugin (without the effect). Sango Studio writes
 * them (`[color #FF8000]`, `[size 150]`).
 *
 * | Code   | Parameters                         | Effect on the next letters  |
 * | ------ | ---------------------------------- | --------------------------- |
 * | 0xBD10 | red, green, blue (0 to 255)        | This color.                |
 * | 0xBD12 | the size in percent                | This size.                  |
 * | 0xBD13 |                                    | The normal size again.      |
 *
 * The tag of the game 0xBD01 (`[/color]`) also ends 0xBD10.
 *
 * A tag is long: a color takes 6 characters. A name of a trainer or of a
 * Pokémon has only 16 characters. So the plugin also knows the effects of
 * one character (see core/text/text_tags.h), in the block 0xDD00 that the
 * font does not use:
 * - the colors: the color of the text box again, 14 named colors and 4096
 *   colors (4 bits of red, of green and of blue);
 * - the sizes: the normal size and 15 other sizes;
 * - the repeats: the letter before the character, 1 to 31 more times.
 *
 * How it works. The game reads a text with one function that gives the next
 * character, and that moves the position. The text is drawn and measured
 * with it. The plugin hooks this function:
 * - A color or a size becomes a control character (a number under 0x20). The
 *   game then calls the function of the tags, which the plugin hooks too. It
 *   looks at the real character in the text and changes the color or the
 *   size of the text writer.
 * - A repeat gives the letter before it several times: the position does not
 *   move until the last one. So the letters take their room in the width of
 *   the line and in the line breaks.
 *
 * The plugin changes the colors with the same fields as the color tags of the
 * game, so that the game puts the color back at 0xBD01.
 *
 * The plugin also hooks the function of the game that measures a text, so
 * that a color or a size takes no room.
 *
 * Not tested in the game yet. The width that the game calculates for a line
 * (to put it in the middle or on the right) does not count the size. A line
 * break in the middle of a repeat gives fewer letters.
 */

#include "core/text/text_tags.h"
#include "common.h"
#include "core/hook.h"
#include "system/address.h"
#include "system/native/font_manager.h"

namespace core {
namespace {

/// The character that starts a tag.
constexpr u16 kTagStart = 0x0010;
/// The group of the general tags.
constexpr u16 kGeneralGroup = 0xBD;
constexpr u16 kRgb = 0x10;
constexpr u16 kSize = 0x12;
constexpr u16 kSizeEnd = 0x13;

/// The control character that the plugin gives to the game for a color or a
/// size. The game calls the function of the tags for it.
constexpr u16 kControl = 0x0011;

/// A color of a writer: red, green, blue, alpha.
constexpr u32 Rgb(u32 red, u32 green, u32 blue) {
  return red | green << 8 | blue << 16 | 0xFF000000u;
}

/// The 14 named colors, from the character kNamedColorFirst. The first nine
/// are the colors of the tag of the game. Sango Studio has the same list.
constexpr u32 kPalette[] = {
    Rgb(255, 0, 0),     Rgb(0, 192, 0),     Rgb(0, 140, 255),
    Rgb(255, 128, 0),   Rgb(255, 128, 255), Rgb(140, 0, 255),
    Rgb(80, 200, 228),  Rgb(255, 230, 80),  Rgb(100, 180, 255),
    Rgb(255, 255, 255), Rgb(0, 0, 0),       Rgb(128, 128, 128),
    Rgb(150, 90, 40),   Rgb(0, 150, 136),
};

/// The sizes, in percent, from the character kNormalSize.
constexpr u16 kSizes[text_tags::kSizeCount] = {
    100, 50, 60, 70, 80, 90, 110, 120, 130, 140, 150, 175, 200, 250, 300, 400};

/// The color of a character of the 4096 colors: 4 bits for each of red,
/// green, blue. A value of 4 bits n gives n × 17 (0 to 255).
constexpr u32 RgbColor(u32 index) {
  return Rgb(((index >> 8) & 15) * 17, ((index >> 4) & 15) * 17,
             (index & 15) * 17);
}

/// The longest text that is measured without its colors.
constexpr u32 kMeasuredText = 512;

/// The value that the function returns for a tag that takes no space.
constexpr u32 kNoSpace = 1;
/// The value that the function returns for a character that changes nothing
/// to the space between the letters.
constexpr u32 kDefault = 0;

// The characters that the keyboard shows in place of an effect.
constexpr u16 kMarkSquare = 0xE080; ///< A black square, in the color.
constexpr u16 kMarkLetter = 'A';    ///< A letter, in the size.
constexpr u16 kMarkCross = 0x00D7;  ///< A cross, before the number.
/// A white square: the color of the text box again.
constexpr u16 kMarkReset = 0x25A1;
/// The numbers 1 to 20 in a circle, then 21 to 31 in a circle: the repeats.
constexpr u16 kMarkRepeatFirst = 0x2460;
constexpr u16 kMarkRepeatSecond = 0x3251;

// The fields of a text writer.
constexpr u32 kWriterTopColor = 0x18;    ///< u32: red, green, blue, alpha.
constexpr u32 kWriterBottomColor = 0x1C; ///< u32: red, green, blue, alpha.
constexpr u32 kWriterScaleX = 0x24;      ///< f32.
constexpr u32 kWriterScaleY = 0x28;      ///< f32.

// The fields of the object of a text box that the color tags of the game use.
constexpr u32 kBoxSavedTop = 0x04;     ///< u32: the color before the tag.
constexpr u32 kBoxSavedBottom = 0x08;  ///< u32: the color before the tag.
constexpr u32 kBoxTop = 0x0C;          ///< u32: the color of the tag.
constexpr u32 kBoxBottom = 0x10;       ///< u32: the color of the tag.
constexpr u32 kBoxColorChanged = 0x1C; ///< u8: 1 when a tag changed the color.
constexpr u32 kBoxLastText = 0x24;     ///< The furthest character that was done.

/// The state of the drawing of a text: the first field is the text writer,
/// the second the next character.
struct DrawState {
  u8* writer;
  const u16* text;
};

/// What the plugin changed in a text writer, to put it back.
struct WriterChange {
  u8* writer = nullptr;
  float scale_x = 1.0f;
  float scale_y = 1.0f;
  bool has_scale = false;
};

WriterChange change;

template <typename T> T& Field(u8* object, u32 offset) {
  return *reinterpret_cast<T*>(object + offset);
}

/// A color of the writer from the parameters red, green, blue.
u32 Color(const u16* values) {
  return (values[0] & 0xFF) | (values[1] & 0xFF) << 8 |
         (values[2] & 0xFF) << 16 | 0xFF000000u;
}

void UpdateColors(u8* writer) {
  reinterpret_cast<void (*)(u8*)>(sys::address::kTextWriterUpdateColors)(
      writer);
}

/// Gives a color to the writer, like the color tags of the game do.
void SetColor(u8* box, u8* writer, u32 color) {
  if (Field<u8>(box, kBoxColorChanged) == 0) {
    Field<u32>(box, kBoxSavedTop) = Field<u32>(writer, kWriterTopColor);
    Field<u32>(box, kBoxSavedBottom) = Field<u32>(writer, kWriterBottomColor);
  }
  Field<u32>(box, kBoxTop) = color;
  Field<u32>(box, kBoxBottom) = color;
  Field<u32>(writer, kWriterTopColor) = color;
  Field<u32>(writer, kWriterBottomColor) = color;
  UpdateColors(writer);
  Field<u8>(box, kBoxColorChanged) = 1;
}

/// Puts back the color that the text had before the first color.
void ResetColor(u8* box, u8* writer) {
  if (Field<u8>(box, kBoxColorChanged) == 0) return;
  Field<u32>(writer, kWriterTopColor) = Field<u32>(box, kBoxSavedTop);
  Field<u32>(writer, kWriterBottomColor) = Field<u32>(box, kBoxSavedBottom);
  UpdateColors(writer);
  Field<u8>(box, kBoxColorChanged) = 0;
}

/// Changes the size of the next letters, in percent of the size before the
/// first size tag.
void SetSize(u8* writer, u16 percent) {
  if (!change.has_scale || change.writer != writer) {
    change.writer = writer;
    change.scale_x = Field<float>(writer, kWriterScaleX);
    change.scale_y = Field<float>(writer, kWriterScaleY);
    change.has_scale = true;
  }
  float ratio = static_cast<float>(percent) / 100.0f;
  Field<float>(writer, kWriterScaleX) = change.scale_x * ratio;
  Field<float>(writer, kWriterScaleY) = change.scale_y * ratio;
}

void EndSize(u8* writer) {
  if (!change.has_scale || change.writer != writer) return;
  Field<float>(writer, kWriterScaleX) = change.scale_x;
  Field<float>(writer, kWriterScaleY) = change.scale_y;
  change.has_scale = false;
}

/// Does the effect of a color or a size character.
void ApplyLook(u8* box, u8* writer, u16 character) {
  if (character == text_tags::kNormalColor) {
    ResetColor(box, writer);
  } else if (character < text_tags::kNamedColorFirst + text_tags::kNamedColorCount) {
    SetColor(box, writer, kPalette[character - text_tags::kNamedColorFirst]);
  } else if (character >= text_tags::kRgbFirst) {
    SetColor(box, writer, RgbColor(character - text_tags::kRgbFirst));
  } else if (character == text_tags::kNormalSize) {
    EndSize(writer);
  } else {
    SetSize(writer, kSizes[character - text_tags::kNormalSize]);
  }
}

// ---- The next character of a text ----

bool show_marks = false;

/// The repeat that is running: where its character is, how many letters
/// remain.
const u16* repeat_at = nullptr;
u32 repeat_left = 0;

/// Characters that the next calls give, before the game goes on with the
/// text. They are for the marks of the keyboard.
u16 queue[3];
u32 queue_size = 0;
u32 queue_next = 0;
const u16* queue_at = nullptr; ///< The position of the text for the queue.

/// Puts the characters that the next calls give. `at` is the position of the
/// text after the character that started them.
void Enqueue(const u16* at, u16 first, u16 second = 0, u16 third = 0) {
  queue[0] = first;
  queue[1] = second;
  queue[2] = third;
  queue_size = third != 0 ? 3 : (second != 0 ? 2 : 1);
  queue_next = 0;
  queue_at = at;
}

/// The marks of a repeat of `count` letters: a cross, then the number.
void EnqueueRepeat(const u16* at, u32 count) {
  if (count >= 10) {
    Enqueue(at, static_cast<u16>('0' + count / 10),
            static_cast<u16>('0' + count % 10));
  } else {
    Enqueue(at, static_cast<u16>('0' + count));
  }
}

/// Returns true when a letter can be repeated.
bool CanRepeat(u16 letter) {
  return letter >= 0x20 && !text_tags::IsDefined(letter) &&
         (letter & 0xFF00) != text_tags::kBlock;
}

} // namespace

namespace text_tags {

void ShowMarks(bool show) {
  show_marks = show;
  queue_size = 0;
  repeat_at = nullptr;
}

} // namespace text_tags

namespace {

/// The position of the text is the first field of the reader.
const u16*& Position(u32* reader) {
  return *reinterpret_cast<const u16**>(reader);
}

} // namespace

/// Gives the next character of a text and moves the position. The game uses
/// it to draw and to measure all its texts.
HOOK(u16, ReadNextCharacter, (u32* reader), sys::address::kReadNextCharacter) {
  const u16* before = Position(reader);
  if (queue_size != 0) {
    // The marks of the keyboard, after an effect. A text that the game read
    // again from another place cancels them.
    if (before == queue_at && queue_next < queue_size) {
      return queue[queue_next++];
    }
    queue_size = 0;
  }

  const u16 character = original(reader);
  if (!text_tags::IsDefined(character)) return character;
  const u16* after = Position(reader);

  if (text_tags::IsLook(character)) {
    if (show_marks) {
      u16 mark = text_tags::IsColor(character) ? kMarkSquare : kMarkLetter;
      if (character == text_tags::kNormalColor &&
          sys::FontManager::IsPrintable(kMarkReset)) {
        mark = kMarkReset; // Not the same square as a white color.
      }
      Enqueue(after, mark);
    }
    return kControl;
  }

  if (text_tags::IsRepeat(character)) {
    const u32 count = character - text_tags::kRepeatFirst + 1;
    if (show_marks) {
      // One letter: the number in a circle. If the font has not got it, a
      // cross and the digits.
      const u16 circled = count <= 20 ? kMarkRepeatFirst + count - 1
                                      : kMarkRepeatSecond + count - 21;
      if (sys::FontManager::IsPrintable(circled)) return circled;
      EnqueueRepeat(after, count);
      return kMarkCross;
    }
    const u16 letter = before[-1];
    if (!CanRepeat(letter)) return kControl;
    if (repeat_at != before) {
      repeat_at = before;
      repeat_left = count;
    }
    repeat_left--;
    if (repeat_left > 0) {
      Position(reader) = before; // The same character comes again.
    } else {
      repeat_at = nullptr;
    }
    return letter;
  }
  return character;
}

HOOK(u32, DoTextTag, (u8* box, u16 code, DrawState* state),
     sys::address::kDoTextTag) {
  const u16* tag = state->text - 1;
  if (text_tags::IsLook(*tag)) {
    ApplyLook(box, state->writer, *tag);
    return kDefault;
  }
  if (*tag != kTagStart) return original(box, code, state);
  u16 count = tag[1];
  u16 tag_code = tag[2];
  if ((tag_code >> 8) != kGeneralGroup) return original(box, code, state);
  u16 index = tag_code & 0xFF;
  const u16* params = tag + 3;
  u16 param_count = count > 0 ? count - 1 : 0;
  u8* writer = state->writer;

  if (index != kRgb && index != kSize && index != kSizeEnd) {
    return original(box, code, state);
  }

  if (index == kRgb && param_count >= 3) {
    SetColor(box, writer, Color(params));
  } else if (index == kSize && param_count >= 1) {
    SetSize(writer, params[0]);
  } else if (index == kSizeEnd) {
    EndSize(writer);
  }

  // Like the game: keep the furthest character, then go after the tag.
  const u16*& last = Field<const u16*>(box, kBoxLastText);
  if (last < state->text) last = state->text;
  state->text = reinterpret_cast<const u16* (*)(const u16*)>(
      sys::address::kTextSkipTag)(tag);
  return kNoSpace;
}

/// The width of a text, which the game measures to place it or to squeeze it:
/// the colors and the sizes are taken out first, and the repeats are done.
HOOK(int, GetTextWidth,
     (const u16* text, void* font, int* lines, float font_width),
     sys::address::kGetTextWidth) {
  static u16 plain[kMeasuredText];
  u32 length = 0;
  bool has_effect = false;
  const u16* at = text;
  while (*at != 0) {
    // A tag is copied whole: its values can be any number.
    u32 size = *at == kTagStart ? at[1] + 2u : 1u;
    if (text_tags::IsLook(*at)) {
      has_effect = true;
    } else if (text_tags::IsRepeat(*at)) {
      has_effect = true;
      const u32 count = *at - text_tags::kRepeatFirst + 1;
      if (length == 0 || !CanRepeat(plain[length - 1])) {
        // Nothing to repeat.
      } else if (length + count < kMeasuredText) {
        const u16 letter = plain[length - 1];
        for (u32 i = 0; i < count; i++) plain[length++] = letter;
      } else {
        return original(text, font, lines, font_width);
      }
    } else if (length + size < kMeasuredText) {
      for (u32 i = 0; i < size; i++) plain[length++] = at[i];
    } else {
      return original(text, font, lines, font_width);
    }
    at += size;
  }
  if (!has_effect) return original(text, font, lines, font_width);
  plain[length] = 0;
  return original(plain, font, lines, font_width);
}

} // namespace core
