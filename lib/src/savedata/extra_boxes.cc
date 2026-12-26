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
 * @file extra_boxes.cc
 * @brief The implementation of savedata/patch/extra_boxes.h.
 */

#include "savedata/patch/extra_boxes.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "core/debug/problems.h"
#include "core/hook.h"
#include "core/native/process_manager.h"
#include "core/patch/files/save_slots.h"
#include "plugin.h"
#include "savedata/address.h"
#include "savedata/native/box_manager.h"
#include "savedata/native/pokemon_box.h"
#include "savedata/native/savedata.h"
#include "system/native/file.h"

namespace savedata {

namespace {
/// The number of boxes of the save, and of each file.
constexpr u32 kPageBoxes = PokemonBox::kMaxBoxes;
constexpr u32 kPlaces = PokemonBox::kMaxSlotsPerBox;
constexpr u32 kRowPlaces = 6;
/// The page 0 is the save. The other pages are the files.
constexpr u32 kPageCount = ExtraBoxes::kBoxCount / kPageBoxes;
constexpr u32 kExtraCount = ExtraBoxes::kBoxCount - kPageBoxes;
constexpr u32 kPokemonSize = 232;
constexpr u32 kBoxSize = kPokemonSize * kPlaces;
constexpr u32 kNameSize = sizeof(BoxManager) - sizeof(void*);
constexpr u32 kNameLength = BoxManager::kMaxTitleLength;
/// The number that the game uses for the battle box.
constexpr u32 kBattleBox = 0xFF;
/// The boxes without a change that stay in memory.
constexpr u32 kCacheLimit = 2 * kPageBoxes;
constexpr u32 kNameBlock = 12;
/// The blocks of the save where a Pokémon or its item can go: the Bag, the
/// battle box, the team and the boxes.
constexpr u32 kMarkBlocks[] = {1, 13, 18, SaveData::kPokemonBoxIndex};

constexpr u32 kSignature = 0x4B4E4247; // "GBNK"
constexpr u32 kChangesSignature = 0x48434247; // "GBCH"
constexpr u32 kVersion = 1;
constexpr u32 kPathLength = 96;

static_assert(sizeof(PokemonBox::boxes[0]) == kBoxSize, "size of a box");
static_assert(kNameSize == 0x440, "size of the names");

struct Header {
  u32 signature;
  u32 version;
  u32 box_size;
  u32 name_size;
};

/// The start of the file of the changes. Then, for each box, its number and
/// its Pokémon, and for each page of names, its number and its block.
struct ChangesHeader {
  u32 signature;
  u32 version;
  u32 mark;
  u32 box_count;
  u32 page_count;
};

struct Box {
  u8* data;
  u32 last_use;
  bool is_changed;
};

struct Page {
  /// An object of the game: only its names and its wallpapers have a meaning.
  alignas(BoxManager) u8 object[sizeof(BoxManager)];
  bool is_read;
  bool is_good;
  bool is_changed;

  BoxManager& names() { return *reinterpret_cast<BoxManager*>(object); }
};

/// The parts of the PC box screen that hold the number of a box.
struct Screen {
  static constexpr u32 kSettings = 0x04;
  static constexpr u32 kSettingsMode = 0x24;
  static constexpr u32 kBox = 0x24;
  static constexpr u32 kOpacity = 0x08;
  // In the work data of the screen.
  static constexpr u32 kIcons = 0x008;
  static constexpr u32 kHeldBox = 0x4FD;
  static constexpr u32 kItemBox = 0x530;
  static constexpr u32 kPutBox = 0x532;
  /// The two modes that choose a Pokémon for a trade.
  static constexpr u32 kFirstTradeMode = 4;
  static constexpr u32 kLastTradeMode = 5;
};

core::Hook<void(PokemonBox*, u32, u32, void*)> swap_boxes_hook;
core::Hook<u32(PokemonBox*, void*, u32, u32)> read_hook;
core::Hook<void*(PokemonBox*, u32, u32, void*)> read_new_hook;
core::Hook<u32(PokemonBox*, void*, u32, u32, void*)> put_hook;
core::Hook<u32(PokemonBox*, u32*, u32*, void*)> find_empty_hook;
core::Hook<void(PokemonBox*, u32, u32, u32, u32, u32, u32, void*, void*)>
    move_hook;
core::Hook<u32(PokemonBox*, u32, u32, void*, u32)> has_pokemon_hook;
core::Hook<void(PokemonBox*, u32, u32, void*)> clear_with_heap_hook;
core::Hook<void(PokemonBox*, u32, u32, void*)> clear_hook;
core::Hook<void(PokemonBox*, u32, u32, u32, u32, void*)> swap_hook;
core::Hook<u32(PokemonBox*, u32, void*)> count_hook;
core::Hook<void(PokemonBox*, void*, u32, u32)> write_hook;
core::Hook<u32(PokemonBox*, void*)> open_more_hook;
core::Hook<u32(PokemonBox*, void*, u32, void*)> put_in_box_hook;

core::Hook<void(BoxManager*, u32, u32, void*)> swap_names_hook;
core::Hook<void(BoxManager*, const c16*, u32)> set_name_hook;
core::Hook<void(BoxManager*, u32, u32)> set_wallpaper_hook;
core::Hook<void(BoxManager*, u32)> set_current_hook;
core::Hook<u32(BoxManager*)> get_open_count_hook;
core::Hook<c16*(BoxManager*, u32)> get_name_hook;
core::Hook<u32(BoxManager*, u32)> get_wallpaper_hook;
core::Hook<u32(BoxManager*)> get_current_hook;

core::Hook<void(uptr, s32)> scroll_hook;
core::Hook<void(uptr, uptr, uptr, uptr, u32, uptr, uptr, u32, u32)>
    open_list_hook;
core::Hook<void(uptr, uptr, u32, u32)> close_list_hook;

Box boxes[kExtraCount];
Page pages[kPageCount];
u32 cached_count = 0;
u32 use_clock = 0;
/// The number of the file whose boxes are in the save (0: not read yet).
u32 save_bank = 0;

/// The PC box screen that is open has the extra boxes.
bool is_active = false;
/// The function of the game that runs has the real numbers of the boxes.
bool has_real_numbers = false;
/// While the list of the boxes is open: the page that it shows. The list has
/// 31 icons, so the numbers 0 to 30 of the screen are the boxes of this page,
/// and the numbers of this page are the boxes of the save.
u32 list_page = 0;
uptr list_screen = 0;
/// The number of boxes for the next question of the scroll (0: the real one).
u32 scroll_count = 0;
/// The extra box that the screen shows first (0: the one of the save).
u32 first_box = 0;
/// Look for the file of the changes at the next frame.
bool looks_for_changes = false;

u8 empty_pokemon[kPokemonSize];
u8 work_box[kBoxSize];

/// Runs a function of the game with the real numbers of the boxes: the hooks
/// inside this function change nothing.
class RealNumbers {
public:
  RealNumbers() : before_(has_real_numbers) { has_real_numbers = true; }
  ~RealNumbers() { has_real_numbers = before_; }

private:
  bool before_;
};

bool IsExtra(u32 box) {
  return box >= kPageBoxes && box < ExtraBoxes::kBoxCount;
}

/// Gives the box of a number of the screen, and the number of a box.
u32 Convert(u32 box) {
  if (list_page == 0 || box >= ExtraBoxes::kBoxCount) return box;
  if (box < kPageBoxes) return box + list_page * kPageBoxes;
  if (box / kPageBoxes == list_page) return box % kPageBoxes;
  return box;
}

bool HasExtra(const PokemonBox* box) {
  return is_active && !has_real_numbers && box == &PokemonBox::GetInstance();
}

bool HasExtra(const BoxManager* box) {
  return is_active && !has_real_numbers && box == &BoxManager::GetInstance();
}

/// The bytes of a box as an object of the game that has one box.
PokemonBox* AsObject(u8* data) {
  return reinterpret_cast<PokemonBox*>(data - sizeof(void*));
}

// ---------------------------------------------------------------- The files

/// The path of a file of the folder of the boxes.
const c16* PathOf(const char* name) {
  static c16 path[kPathLength];
  const c16* folder = GEN6_STUDIO_FOLDER u"/save/banks/";
  u32 length = 0;
  while (folder[length] != 0) {
    path[length] = folder[length];
    length++;
  }
  for (u32 i = 0; name[i] != 0 && length + 1 < kPathLength; i++) {
    path[length++] = name[i];
  }
  path[length] = 0;
  return path;
}

const c16* PathOfPage(u32 page) {
  if (save_bank == 0) {
    save_bank = 1;
    sys::File file;
    c8 digit = 0;
    if (file.OpenForRead(PathOf("current")) && file.Read(&digit, 1) == 1 &&
        digit >= '1' && digit <= static_cast<c8>('0' + kPageCount)) {
      save_bank = digit - '0';
    }
  }
  // The save is the page 0, and its file is not a page.
  const u32 bank = page < save_bank ? page : page + 1;
  char name[8];
  snprintf(name, sizeof(name), "%lu.bin", static_cast<unsigned long>(bank));
  return PathOf(name);
}

void Remove(const c16* path) {
  {
    sys::File file;
    if (!file.OpenForRead(path)) return;
  }
  sys::File::Delete(path);
}

void MakeFolder() {
  sys::File::CreateDirectory(GEN6_STUDIO_FOLDER u"/save");
  sys::File::CreateDirectory(GEN6_STUDIO_FOLDER u"/save/banks");
}

/// Reads the start of an open file of boxes. Returns true when the file is good
/// for this game.
bool ReadHeader(sys::File* file) {
  Header header = {};
  return file->Read(&header, sizeof(header)) ==
             static_cast<s32>(sizeof(header)) &&
         header.signature == kSignature && header.version == kVersion &&
         header.box_size == kBoxSize * kPageBoxes &&
         header.name_size == kNameSize;
}

void MakeEmptyPokemon() {
  // The encrypted form of a Pokémon with only zeros.
  std::memset(empty_pokemon, 0, 8);
  u32 seed = 0;
  for (u32 i = 8; i < kPokemonSize; i += 2) {
    seed = seed * 0x41C64E6D + 0x6073;
    empty_pokemon[i] = static_cast<u8>(seed >> 16);
    empty_pokemon[i + 1] = static_cast<u8>(seed >> 24);
  }
}

void MakeEmptyBox(u8* data) {
  for (u32 i = 0; i < kPlaces; i++) {
    std::memcpy(data + i * kPokemonSize, empty_pokemon, kPokemonSize);
  }
}

// ---------------------------------------------------------------- The names

/// Returns the length of a name before its number when the name ends with
/// `number`, else kNameLength.
u32 FindNumber(const c16* name, u32 number) {
  u32 length = 0;
  while (length < kNameLength && name[length] != 0) length++;
  u32 start = length;
  while (start > 0 && name[start - 1] >= '0' && name[start - 1] <= '9') start--;
  if (start == length || length - start > 3) return kNameLength;
  u32 value = 0;
  for (u32 i = start; i < length; i++) value = value * 10 + (name[i] - '0');
  return value == number ? start : kNameLength;
}

/// Writes a number after the first `length` characters of a name.
void WriteNumber(c16* name, u32 length, u32 number) {
  char digits[8];
  snprintf(digits, sizeof(digits), "%lu", static_cast<unsigned long>(number));
  for (u32 i = 0; digits[i] != 0 && length + 1 < kNameLength; i++) {
    name[length++] = digits[i];
  }
  while (length < kNameLength) name[length++] = 0;
}

/// Names a page that has no file: the word of the game and the number.
void MakeNames(u32 page) {
  const BoxManager& save = BoxManager::GetInstance();
  static const c16 kWord[] = u"Box ";
  const c16* word = kWord;
  u32 length = 4;
  for (u32 i = 0; i < kPageBoxes; i++) {
    const u32 at = FindNumber(save.titles[i], i + 1);
    if (at == kNameLength || at == 0) continue;
    word = save.titles[i];
    length = at;
    break;
  }
  BoxManager& names = pages[page].names();
  std::memset(static_cast<void*>(&names), 0, sizeof(names));
  for (u32 i = 0; i < kPageBoxes; i++) {
    std::memcpy(names.titles[i], word, length * sizeof(c16));
    WriteNumber(names.titles[i], length, page * kPageBoxes + i + 1);
    names.wallpapers[i] = i % 16;
  }
}

/// Reads the names of a page. Returns false when its file is not good: the
/// page cannot open, so that its file does not change.
bool PreparePage(u32 page) {
  if (page == 0) return true;
  if (page >= kPageCount) return false;
  Page& self = pages[page];
  if (self.is_read) return self.is_good;
  self.is_read = true;
  self.is_good = false;
  sys::File file;
  if (!file.OpenForRead(PathOfPage(page))) {
    MakeNames(page);
    self.is_good = true;
    return true;
  }
  if (!ReadHeader(&file) ||
      file.Read(self.names().titles, kNameSize, kBoxSize * kPageBoxes) !=
          static_cast<s32>(kNameSize)) {
    core::Problems::Add(u"extra boxes: a file of boxes is wrong");
    return false;
  }
  // The file counts its boxes from 1, and the PC counts them after the save.
  for (u32 i = 0; i < kPageBoxes; i++) {
    c16* name = self.names().titles[i];
    name[kNameLength - 1] = 0;
    const u32 length = FindNumber(name, i + 1);
    if (length < kNameLength) {
      WriteNumber(name, length, page * kPageBoxes + i + 1);
    }
  }
  self.is_good = true;
  return true;
}

// ---------------------------------------------------------------- The boxes

/// Gives back the memory of the oldest box without a change.
bool DropOldest() {
  Box* oldest = nullptr;
  for (Box& box : boxes) {
    if (box.data == nullptr || box.is_changed) continue;
    if (oldest == nullptr || box.last_use < oldest->last_use) oldest = &box;
  }
  if (oldest == nullptr) return false;
  std::free(oldest->data);
  oldest->data = nullptr;
  cached_count--;
  return true;
}

/// Reads the boxes of a page from `first` that are not in memory yet, with one
/// open of the file.
bool ReadBoxes(u32 first, u32 count) {
  const u32 page = first / kPageBoxes;
  if (!PreparePage(page)) return false;
  sys::File file;
  bool is_open = false;
  bool has_file = true;
  // The place in the file after the last read, from the first box.
  u32 at = 0;
  for (u32 i = first; i < first + count; i++) {
    Box& box = boxes[i - kPageBoxes];
    box.last_use = ++use_clock;
    if (box.data != nullptr) continue;
    while (cached_count >= kCacheLimit && DropOldest()) {
    }
    u8* data = static_cast<u8*>(std::malloc(kBoxSize));
    if (data == nullptr && DropOldest()) {
      data = static_cast<u8*>(std::malloc(kBoxSize));
    }
    if (data == nullptr) {
      core::Problems::Add(u"extra boxes: no memory for a box");
      return false;
    }
    if (!is_open && has_file) {
      has_file = file.OpenForRead(PathOfPage(page));
      is_open = has_file;
      if (is_open && !ReadHeader(&file)) {
        std::free(data);
        return false;
      }
    }
    if (is_open) {
      const u32 place = (i % kPageBoxes) * kBoxSize;
      if (file.Read(data, kBoxSize, place - at) !=
          static_cast<s32>(kBoxSize)) {
        std::free(data);
        core::Problems::Add(u"extra boxes: a box was not read");
        return false;
      }
      at = place + kBoxSize;
    } else {
      MakeEmptyBox(data);
    }
    box.data = data;
    box.is_changed = false;
    cached_count++;
  }
  return true;
}

/// Returns the Pokémon of an extra box, or null.
u8* GetBox(u32 box) {
  Box& self = boxes[box - kPageBoxes];
  if (self.data == nullptr && !ReadBoxes(box, 1)) return nullptr;
  self.last_use = ++use_clock;
  return self.data;
}

/// Returns the Pokémon of a box of the save or of an extra box, or null.
u8* GetAnyBox(PokemonBox* object, u32 box) {
  if (IsExtra(box)) return GetBox(box);
  if (box >= kPageBoxes) return nullptr;
  return reinterpret_cast<u8*>(object->boxes) + box * kBoxSize;
}

void MarkBox(u32 box) {
  if (IsExtra(box)) boxes[box - kPageBoxes].is_changed = true;
}

/// Gives the Pokémon of two boxes that both change. Returns false when one of
/// them cannot open.
bool GetTwoBoxes(PokemonBox* object, u32 box_a, u32 box_b, u8** a, u8** b) {
  *a = GetAnyBox(object, box_a);
  if (*a == nullptr) return false;
  // A box with a change stays in memory while the second one is read.
  MarkBox(box_a);
  *b = GetAnyBox(object, box_b);
  if (*b == nullptr) return false;
  MarkBox(box_b);
  return true;
}

void DropAll(bool drops_changes) {
  for (Box& box : boxes) {
    if (box.data == nullptr || (box.is_changed && !drops_changes)) continue;
    std::free(box.data);
    box.data = nullptr;
    box.is_changed = false;
    cached_count--;
  }
  for (Page& page : pages) {
    if (page.is_changed && !drops_changes) continue;
    page.is_read = false;
    page.is_changed = false;
  }
}

bool HasChanges() {
  for (const Box& box : boxes) {
    if (box.is_changed) return true;
  }
  for (const Page& page : pages) {
    if (page.is_changed) return true;
  }
  return false;
}

// ----------------------------------------------------------- The save of all

/// Makes the file of a page with empty boxes.
bool MakePageFile(u32 page) {
  MakeEmptyBox(work_box);
  sys::File file;
  file.Open(PathOfPage(page));
  if (!file.IsOpen()) return false;
  const Header header = {kSignature, kVersion, kBoxSize * kPageBoxes,
                         kNameSize};
  file.Write(&header, sizeof(header), 0, false);
  for (u32 i = 0; i < kPageBoxes; i++) {
    file.Write(work_box, kBoxSize, 0, false);
  }
  file.Write(pages[page].names().titles, kNameSize, 0, true);
  return true;
}

/// Writes the changes of a page in its file.
bool WritePage(u32 page) {
  if (!PreparePage(page)) return false;
  bool has_file = false;
  {
    sys::File file;
    has_file = file.OpenForRead(PathOfPage(page));
  }
  if (!has_file && !MakePageFile(page)) return false;
  {
    sys::File file;
    file.Open(PathOfPage(page), sys::File::kRead | sys::File::kWrite);
    if (!file.IsOpen()) return false;
    s64 jump = sizeof(Header);
    for (u32 i = 0; i < kPageBoxes; i++) {
      const Box& box = boxes[(page - 1) * kPageBoxes + i];
      if (!box.is_changed) {
        jump += kBoxSize;
        continue;
      }
      file.Write(box.data, kBoxSize, jump, false);
      jump = 0;
    }
    file.Write(pages[page].names().titles, kNameSize, jump, true);
  }
  // The file has what is in memory before the changes are forgotten.
  sys::File file;
  if (!file.OpenForRead(PathOfPage(page)) || !ReadHeader(&file)) return false;
  s64 jump = 0;
  for (u32 i = 0; i < kPageBoxes; i++) {
    const Box& box = boxes[(page - 1) * kPageBoxes + i];
    if (!box.is_changed) {
      jump += kBoxSize;
      continue;
    }
    if (file.Read(work_box, kBoxSize, jump) != static_cast<s32>(kBoxSize) ||
        std::memcmp(work_box, box.data, kBoxSize) != 0) {
      return false;
    }
    jump = 0;
  }
  return file.Read(work_box, kNameSize, jump) == static_cast<s32>(kNameSize) &&
         std::memcmp(work_box, pages[page].names().titles, kNameSize) == 0;
}

/// Writes all the changes in the files of the boxes.
bool WriteChanges() {
  MakeFolder();
  bool is_good = true;
  for (u32 page = 1; page < kPageCount; page++) {
    Box* first = &boxes[(page - 1) * kPageBoxes];
    bool is_changed = pages[page].is_changed;
    for (u32 i = 0; i < kPageBoxes; i++) is_changed |= first[i].is_changed;
    if (!is_changed) continue;
    if (!WritePage(page)) {
      is_good = false;
      continue;
    }
    pages[page].is_changed = false;
    for (u32 i = 0; i < kPageBoxes; i++) first[i].is_changed = false;
  }
  if (!is_good) core::Problems::Add(u"extra boxes: the boxes were not written");
  return is_good;
}

bool KeepChanges(u32 mark) {
  MakeFolder();
  ChangesHeader header = {kChangesSignature, kVersion, mark, 0, 0};
  for (const Box& box : boxes) header.box_count += box.is_changed ? 1 : 0;
  for (const Page& page : pages) header.page_count += page.is_changed ? 1 : 0;
  sys::File file;
  Remove(PathOf("changes.bin"));
  file.Open(PathOf("changes.bin"));
  if (!file.IsOpen()) return false;
  file.Write(&header, sizeof(header), 0, false);
  for (u32 i = 0; i < kExtraCount; i++) {
    if (!boxes[i].is_changed) continue;
    file.Write(&i, sizeof(i), 0, false);
    file.Write(boxes[i].data, kBoxSize, 0, false);
  }
  for (u32 i = 0; i < kPageCount; i++) {
    if (!pages[i].is_changed) continue;
    file.Write(&i, sizeof(i), 0, false);
    file.Write(pages[i].names().titles, kNameSize, 0, false);
  }
  // The signature again: the file has all its bytes.
  file.Write(&kChangesSignature, sizeof(kChangesSignature), 0, true);
  return true;
}

/// Takes the changes of the file in memory when its mark is `mark`.
bool ReadChanges(u32 mark) {
  sys::File file;
  if (!file.OpenForRead(PathOf("changes.bin"))) return false;
  ChangesHeader header = {};
  if (file.Read(&header, sizeof(header)) != static_cast<s32>(sizeof(header)) ||
      header.signature != kChangesSignature || header.version != kVersion ||
      header.mark != mark || header.box_count > kExtraCount ||
      header.page_count > kPageCount) {
    return false;
  }
  const u32 size = header.box_count * (sizeof(u32) + kBoxSize) +
                   header.page_count * (sizeof(u32) + kNameSize);
  u32 end = 0;
  if (file.Read(&end, sizeof(end), size) != static_cast<s32>(sizeof(end)) ||
      end != kChangesSignature) {
    return false;
  }
  s64 jump = -static_cast<s64>(size + sizeof(end));
  for (u32 i = 0; i < header.box_count; i++) {
    u32 box = 0;
    if (file.Read(&box, sizeof(box), jump) != static_cast<s32>(sizeof(box)) ||
        box >= kExtraCount) {
      return false;
    }
    jump = 0;
    u8* data = GetBox(box + kPageBoxes);
    if (data == nullptr ||
        file.Read(data, kBoxSize) != static_cast<s32>(kBoxSize)) {
      return false;
    }
    boxes[box].is_changed = true;
  }
  for (u32 i = 0; i < header.page_count; i++) {
    u32 page = 0;
    if (file.Read(&page, sizeof(page), jump) !=
            static_cast<s32>(sizeof(page)) ||
        page == 0 || page >= kPageCount || !PreparePage(page) ||
        file.Read(pages[page].names().titles, kNameSize) !=
            static_cast<s32>(kNameSize)) {
      return false;
    }
    jump = 0;
    pages[page].is_changed = true;
  }
  return true;
}

// ------------------------------------------- The functions of the Pokémon

u32 ReadHook(PokemonBox* object, void* pokemon, u32 box, u32 place) {
  if (!HasExtra(object)) return read_hook(object, pokemon, box, place);
  box = Convert(box);
  if (IsExtra(box)) {
    u8* data = GetBox(box);
    if (data == nullptr) {
      MakeEmptyBox(work_box);
      data = work_box;
    }
    return read_hook(AsObject(data), pokemon, 0, place);
  }
  RealNumbers real;
  return read_hook(object, pokemon, box, place);
}

void* ReadNewHook(PokemonBox* object, u32 box, u32 place, void* heap) {
  if (!HasExtra(object)) return read_new_hook(object, box, place, heap);
  box = Convert(box);
  if (IsExtra(box)) {
    u8* data = GetBox(box);
    if (data == nullptr) {
      MakeEmptyBox(work_box);
      data = work_box;
    }
    return read_new_hook(AsObject(data), 0, place, heap);
  }
  RealNumbers real;
  return read_new_hook(object, box, place, heap);
}

u32 PutHook(PokemonBox* object, void* pokemon, u32 box, u32 place,
            void* work) {
  if (!HasExtra(object)) return put_hook(object, pokemon, box, place, work);
  box = Convert(box);
  if (IsExtra(box)) {
    u8* data = GetBox(box);
    if (data == nullptr) return 0;
    MarkBox(box);
    return put_hook(AsObject(data), pokemon, 0, place, work);
  }
  RealNumbers real;
  return put_hook(object, pokemon, box, place, work);
}

u32 PutInBoxHook(PokemonBox* object, void* pokemon, u32 box, void* work) {
  if (!HasExtra(object)) return put_in_box_hook(object, pokemon, box, work);
  box = Convert(box);
  if (IsExtra(box)) {
    u8* data = GetBox(box);
    if (data == nullptr) return 0;
    MarkBox(box);
    return put_in_box_hook(AsObject(data), pokemon, 0, work);
  }
  RealNumbers real;
  return put_in_box_hook(object, pokemon, box, work);
}

u32 HasPokemonHook(PokemonBox* object, u32 box, u32 place, void* work,
                   u32 with_eggs) {
  if (!HasExtra(object)) {
    return has_pokemon_hook(object, box, place, work, with_eggs);
  }
  box = Convert(box);
  if (IsExtra(box)) {
    u8* data = GetBox(box);
    // A box that cannot open has no free place.
    if (data == nullptr) return 1;
    return has_pokemon_hook(AsObject(data), 0, place, work, with_eggs);
  }
  RealNumbers real;
  return has_pokemon_hook(object, box, place, work, with_eggs);
}

u32 FindEmptyHook(PokemonBox* object, u32* box, u32* place, void* work) {
  if (!HasExtra(object)) return find_empty_hook(object, box, place, work);
  const u32 first = Convert(*box);
  if (IsExtra(first)) {
    u8* data = GetBox(first);
    if (data == nullptr) return 0;
    const u32 start = *place < kPlaces ? *place : 0;
    for (u32 i = 0; i < kPlaces; i++) {
      const u32 at = (start + i) % kPlaces;
      if (has_pokemon_hook(AsObject(data), 0, at, work, 1) != 0) continue;
      *place = at;
      return 1;
    }
    return 0;
  }
  RealNumbers real;
  *box = first;
  const u32 result = find_empty_hook(object, box, place, work);
  *box = Convert(*box);
  return result;
}

void ClearWithHeapHook(PokemonBox* object, u32 box, u32 place, void* heap) {
  if (!HasExtra(object)) return clear_with_heap_hook(object, box, place, heap);
  box = Convert(box);
  if (IsExtra(box)) {
    u8* data = GetBox(box);
    if (data == nullptr) return;
    MarkBox(box);
    return clear_with_heap_hook(AsObject(data), 0, place, heap);
  }
  RealNumbers real;
  clear_with_heap_hook(object, box, place, heap);
}

void ClearHook(PokemonBox* object, u32 box, u32 place, void* work) {
  if (!HasExtra(object)) return clear_hook(object, box, place, work);
  box = Convert(box);
  if (IsExtra(box)) {
    u8* data = GetBox(box);
    if (data == nullptr) return;
    MarkBox(box);
    return clear_hook(AsObject(data), 0, place, work);
  }
  RealNumbers real;
  clear_hook(object, box, place, work);
}

u32 CountHook(PokemonBox* object, u32 box, void* work) {
  if (!HasExtra(object)) return count_hook(object, box, work);
  box = Convert(box);
  if (IsExtra(box)) {
    u8* data = GetBox(box);
    if (data == nullptr) return kPlaces;
    return count_hook(AsObject(data), 0, work);
  }
  RealNumbers real;
  return count_hook(object, box, work);
}

void WriteHook(PokemonBox* object, void* pokemon, u32 box, u32 place) {
  if (!HasExtra(object)) return write_hook(object, pokemon, box, place);
  box = Convert(box);
  RealNumbers real;
  if (!IsExtra(box)) return write_hook(object, pokemon, box, place);
  u8* data = GetBox(box);
  if (data == nullptr || place >= kPlaces) return;
  // The function reads the number of open boxes next to the boxes of the save,
  // so it writes in the first place of the save, and the place comes back.
  u8* save = GetAnyBox(object, 0);
  u8 before[kPokemonSize];
  std::memcpy(before, save, kPokemonSize);
  write_hook(object, pokemon, 0, 0);
  std::memcpy(data + place * kPokemonSize, save, kPokemonSize);
  std::memcpy(save, before, kPokemonSize);
  MarkBox(box);
}

void SwapBytes(u8* a, u8* b, u32 size) {
  for (u32 i = 0; i < size; i++) {
    const u8 byte = a[i];
    a[i] = b[i];
    b[i] = byte;
  }
}

// This function replaces the one of the game for all the boxes: the first
// instructions of the game cannot move.
void SwapHook(PokemonBox* object, u32 box_a, u32 place_a, u32 box_b,
              u32 place_b, void*) {
  u32 open_count = BoxManager::GetInstance().unlocked_count;
  if (HasExtra(object)) {
    box_a = Convert(box_a);
    box_b = Convert(box_b);
    open_count = ExtraBoxes::kBoxCount;
  }
  if (box_a >= open_count || box_b >= open_count || place_a >= kPlaces ||
      place_b >= kPlaces) {
    return;
  }
  u8* a = nullptr;
  u8* b = nullptr;
  if (!GetTwoBoxes(object, box_a, box_b, &a, &b)) return;
  a += place_a * kPokemonSize;
  b += place_b * kPokemonSize;
  if (a != b) SwapBytes(a, b, kPokemonSize);
}

// This function replaces the one of the game for all the boxes: the first
// instructions of the game cannot move.
void SwapBoxesHook(PokemonBox* object, u32 box_a, u32 box_b, void*) {
  if (HasExtra(object)) {
    box_a = Convert(box_a);
    box_b = Convert(box_b);
  }
  u8* a = nullptr;
  u8* b = nullptr;
  if (box_a == box_b || !GetTwoBoxes(object, box_a, box_b, &a, &b)) return;
  SwapBytes(a, b, kBoxSize);
}

void MoveHook(PokemonBox* object, u32 from, u32 from_place, u32 to,
              u32 to_place, u32 width, u32 height, void* work, void* heap) {
  if (!HasExtra(object)) {
    return move_hook(object, from, from_place, to, to_place, width, height,
                     work, heap);
  }
  from = Convert(from);
  to = Convert(to);
  if (!IsExtra(from) && !IsExtra(to)) {
    RealNumbers real;
    return move_hook(object, from, from_place, to, to_place, width, height,
                     work, heap);
  }
  u8* source = nullptr;
  u8* target = nullptr;
  if (width * height > kPlaces ||
      !GetTwoBoxes(object, from, to, &source, &target)) {
    return;
  }
  // The Pokémon leave their places first: the two rectangles can overlap.
  for (u32 i = 0; i < width * height; i++) {
    const u32 place = from_place + i / width * kRowPlaces + i % width;
    u8* held = work_box + i * kPokemonSize;
    std::memcpy(held, empty_pokemon, kPokemonSize);
    if (place < kPlaces) {
      SwapBytes(held, source + place * kPokemonSize, kPokemonSize);
    }
  }
  for (u32 i = 0; i < width * height; i++) {
    if (has_pokemon_hook(AsObject(work_box), 0, i, work, 1) == 0) continue;
    const u32 place = to_place + i / width * kRowPlaces + i % width;
    if (place >= kPlaces) continue;
    std::memcpy(target + place * kPokemonSize, work_box + i * kPokemonSize,
                kPokemonSize);
  }
}

// ---------------------------------------------- The functions of the names

/// The names of the page of an extra box.
BoxManager* NamesOf(u32 box) {
  const u32 page = box / kPageBoxes;
  PreparePage(page);
  return &pages[page].names();
}

c16* GetNameHook(BoxManager* object, u32 box) {
  if (!HasExtra(object)) return get_name_hook(object, box);
  box = Convert(box);
  if (IsExtra(box)) return get_name_hook(NamesOf(box), box % kPageBoxes);
  return get_name_hook(object, box);
}

void SetNameHook(BoxManager* object, const c16* name, u32 box) {
  if (!HasExtra(object)) return set_name_hook(object, name, box);
  box = Convert(box);
  if (!IsExtra(box)) return set_name_hook(object, name, box);
  set_name_hook(NamesOf(box), name, box % kPageBoxes);
  pages[box / kPageBoxes].is_changed = true;
}

u32 GetWallpaperHook(BoxManager* object, u32 box) {
  if (!HasExtra(object)) return get_wallpaper_hook(object, box);
  box = Convert(box);
  if (!IsExtra(box)) return get_wallpaper_hook(object, box);
  return get_wallpaper_hook(NamesOf(box), box % kPageBoxes);
}

void SetWallpaperHook(BoxManager* object, u32 box, u32 wallpaper) {
  if (!HasExtra(object)) return set_wallpaper_hook(object, box, wallpaper);
  box = Convert(box);
  if (!IsExtra(box)) return set_wallpaper_hook(object, box, wallpaper);
  set_wallpaper_hook(NamesOf(box), box % kPageBoxes, wallpaper);
  pages[box / kPageBoxes].is_changed = true;
}

void SwapNamesHook(BoxManager* object, u32 box_a, u32 box_b, void* heap) {
  if (!HasExtra(object)) return swap_names_hook(object, box_a, box_b, heap);
  box_a = Convert(box_a);
  box_b = Convert(box_b);
  if (!IsExtra(box_a) && !IsExtra(box_b)) {
    return swap_names_hook(object, box_a, box_b, heap);
  }
  BoxManager* a = IsExtra(box_a) ? NamesOf(box_a) : object;
  BoxManager* b = IsExtra(box_b) ? NamesOf(box_b) : object;
  const u32 at_a = box_a % kPageBoxes;
  const u32 at_b = box_b % kPageBoxes;
  SwapBytes(reinterpret_cast<u8*>(a->titles[at_a]),
            reinterpret_cast<u8*>(b->titles[at_b]), sizeof(a->titles[0]));
  SwapBytes(&a->wallpapers[at_a], &b->wallpapers[at_b], 1);
  if (IsExtra(box_a)) pages[box_a / kPageBoxes].is_changed = true;
  if (IsExtra(box_b)) pages[box_b / kPageBoxes].is_changed = true;
}

u32 GetOpenCountHook(BoxManager* object) {
  if (scroll_count != 0 && object == &BoxManager::GetInstance()) {
    const u32 count = scroll_count;
    scroll_count = 0;
    return count;
  }
  return get_open_count_hook(object);
}

// The save never has the number of an extra box: without the plugin, the game
// opens the last box of the save that was on the screen.
void SetCurrentHook(BoxManager* object, u32 box) {
  if (HasExtra(object)) {
    box = Convert(box);
    first_box = IsExtra(box) ? box : 0;
    if (first_box != 0) return;
  }
  set_current_hook(object, box);
}

/// Returns true when the PC box screen asks for its first box. The other parts
/// of the game (the place of a new Pokémon) keep the box of the save.
bool IsScreenCall(uptr return_address) {
  // sxth r0, r0 / cmp r0, #0xff
  if ((return_address & 3) != 0 ||
      !core::Module::CanRead(return_address, 2 * sizeof(u32))) {
    return false;
  }
  const u32* code = reinterpret_cast<const u32*>(return_address);
  return code[0] == 0xE6BF0070 && code[1] == 0xE35000FF;
}

u32 GetCurrentHook(BoxManager* object) {
  const uptr caller = reinterpret_cast<uptr>(__builtin_return_address(0));
  if (first_box != 0 && HasExtra(object) && IsScreenCall(caller) &&
      GetBox(first_box) != nullptr) {
    return first_box;
  }
  return get_current_hook(object);
}

// ----------------------------------------------------------- The screen

/// The game makes the PC box screen.
u32 OpenMoreHook(PokemonBox* object, void* heap) {
  const u32 count = open_more_hook(object, heap);
  list_page = 0;
  list_screen = 0;
  scroll_count = 0;
  is_active = ExtraBoxes::GetInstance().is_enabled &&
              core::SaveSlots::GetInstance().GetActive() == 0;
  if (!is_active) return count;
  // Gen6 Studio can change the files while the screen is closed.
  DropAll(false);
  // The box 32 comes after the box 31: all the boxes of the save are open.
  BoxManager::GetInstance().unlocked_count = kPageBoxes;
  return kPageBoxes;
}

template <class T>
T& At(uptr object, u32 offset) {
  return *reinterpret_cast<T*>(object + offset);
}

bool IsTrade(uptr screen) {
  const u32 mode =
      At<u32>(At<uptr>(screen, Screen::kSettings), Screen::kSettingsMode);
  return mode >= Screen::kFirstTradeMode && mode <= Screen::kLastTradeMode;
}

void ScrollHook(uptr screen, s32 step) {
  if (is_active && !IsTrade(screen)) {
    const s32 box = At<s16>(screen, Screen::kBox);
    if (box == static_cast<s32>(kBattleBox)) {
      // The box before the battle box is the last box that opens.
      scroll_count = kPageBoxes;
      for (u32 page = kPageCount - 1; step < 0 && page > 0; page--) {
        const u32 count = (page + 1) * kPageBoxes;
        if (GetBox(count - 1) == nullptr) continue;
        scroll_count = count;
        break;
      }
    } else {
      const s32 next = box + step;
      const bool opens = next < static_cast<s32>(kPageBoxes) ||
                         (IsExtra(next) && GetBox(next) != nullptr);
      scroll_count = opens ? ExtraBoxes::kBoxCount : next;
    }
  }
  scroll_hook(screen, step);
  scroll_count = 0;
}

/// Changes the numbers that the screen holds between the numbers of the boxes
/// and the numbers of the list.
void ConvertScreen(uptr screen, uptr work) {
  s16& box = At<s16>(screen, Screen::kBox);
  box = static_cast<s16>(Convert(static_cast<u16>(box)));
  for (const u32 offset :
       {Screen::kHeldBox, Screen::kItemBox, Screen::kPutBox}) {
    u8& number = At<u8>(work, offset);
    number = static_cast<u8>(Convert(number));
  }
}

void OpenListHook(uptr graphics, uptr pokemon, uptr work_pokemon, uptr icons,
                  u32 count, uptr opacity, uptr search, u32 search_mode,
                  u32 has_all) {
  if (is_active) {
    const uptr screen = opacity - Screen::kOpacity;
    const uptr work = icons - Screen::kIcons;
    // The list stays open while another screen shows a Pokémon: the numbers
    // are already the ones of the list.
    if (list_page == 0 || list_screen != screen) {
      list_page = 0;
      // The icon of the box of the Pokémon that the player holds must be in
      // the list: the Pokémon can go back to it.
      const u32 held = At<u8>(work, Screen::kHeldBox);
      const u32 shown = static_cast<u16>(At<s16>(screen, Screen::kBox));
      const u32 box = held < ExtraBoxes::kBoxCount ? held : shown;
      if (IsExtra(box)) {
        const u32 page = box / kPageBoxes;
        if (ReadBoxes(page * kPageBoxes, kPageBoxes)) {
          list_page = page;
          ConvertScreen(screen, work);
        }
      }
      list_screen = screen;
    }
  }
  open_list_hook(graphics, pokemon, work_pokemon, icons, count, opacity,
                 search, search_mode, has_all);
}

void CloseListHook(uptr graphics, uptr icons, u32 count, u32 mode) {
  close_list_hook(graphics, icons, count, mode);
  if (list_page == 0) return;
  ConvertScreen(list_screen, icons - Screen::kIcons);
  list_page = 0;
}
} // namespace

void ExtraBoxes::Initialize() {
  MakeEmptyPokemon();
  swap_boxes_hook.Install(address::kBoxSwapBoxes, SwapBoxesHook);
  read_hook.Install(address::kBoxRead, ReadHook);
  read_new_hook.Install(address::kBoxReadNew, ReadNewHook);
  put_hook.Install(address::kBoxPut, PutHook);
  find_empty_hook.Install(address::kBoxFindEmpty, FindEmptyHook);
  move_hook.Install(address::kBoxMove, MoveHook);
  has_pokemon_hook.Install(address::kBoxHasPokemon, HasPokemonHook);
  clear_with_heap_hook.Install(address::kBoxClearWithHeap, ClearWithHeapHook);
  clear_hook.Install(address::kBoxClear, ClearHook);
  swap_hook.Install(address::kBoxSwap, SwapHook);
  count_hook.Install(address::kBoxCount, CountHook);
  write_hook.Install(address::kBoxWrite, WriteHook);
  open_more_hook.Install(address::kBoxOpenMore, OpenMoreHook);
  put_in_box_hook.Install(address::kBoxPutInBox, PutInBoxHook);

  swap_names_hook.Install(address::kBoxNamesSwap, SwapNamesHook);
  set_name_hook.Install(address::kBoxSetName, SetNameHook);
  set_wallpaper_hook.Install(address::kBoxSetWallpaper, SetWallpaperHook);
  set_current_hook.Install(address::kBoxSetCurrent, SetCurrentHook);
  get_open_count_hook.Install(address::kBoxGetOpenCount, GetOpenCountHook);
  get_name_hook.Install(address::kBoxGetName, GetNameHook);
  get_wallpaper_hook.Install(address::kBoxGetWallpaper, GetWallpaperHook);
  get_current_hook.Install(address::kBoxGetCurrent, GetCurrentHook);

  scroll_hook.Install(address::kBoxScreenScroll, ScrollHook,
                      address::kBoxScreenVtable);
  open_list_hook.Install(address::kBoxScreenOpenList, OpenListHook,
                         address::kBoxScreenVtable);
  close_list_hook.Install(address::kBoxScreenCloseList, CloseListHook,
                          address::kBoxScreenVtable);
  plugin::AddFrameListener(Update);
}

void ExtraBoxes::OnScreenLoad() {
  if (!is_active) return;
  const core::BaseProcess* process =
      core::ProcessManager::GetInstance().GetCurrentProcess();
  if (process == nullptr) return;
  constexpr u32 kProcessScreen = 0x24;
  const uptr screen =
      At<uptr>(reinterpret_cast<uptr>(process), kProcessScreen);
  if (screen == 0 || !IsTrade(screen)) return;
  s16& box = At<s16>(screen, Screen::kBox);
  if (IsExtra(static_cast<u16>(box))) {
    box = BoxManager::GetInstance().active_box_index;
    if (box >= static_cast<s16>(kPageBoxes)) box = 0;
  }
}

u32 ExtraBoxes::GetSaveMark() {
  u32 mark = 0x811C9DC5;
  for (const u32 block : kMarkBlocks) {
    u32 size = 0;
    const u8* data = SaveData::GetInstance().GetSegmentData(block, &size);
    if (data == nullptr) continue;
    for (u32 i = 0; i + sizeof(u32) <= size; i += sizeof(u32)) {
      u32 word;
      std::memcpy(&word, data + i, sizeof(word));
      mark = (mark ^ word) * 0x01000193;
      mark ^= mark >> 15;
    }
  }
  return mark;
}

bool ExtraBoxes::IsBoxSave(uptr save_object) {
  u32 size = 0;
  const u8* data = SaveData::GetInstance().GetSegmentData(
      SaveData::kPokemonBoxIndex, &size);
  if (data == nullptr || save_object == 0) return false;
  // The object gives the number of its blocks and each block. A block gives
  // the address of its data.
  const uptr* functions = At<const uptr*>(save_object, 0);
  const u32 count = reinterpret_cast<u32 (*)(uptr)>(functions[2])(save_object);
  for (u32 i = 0; i < count; i++) {
    const uptr block =
        reinterpret_cast<uptr (*)(uptr, u32)>(functions[3])(save_object, i);
    if (block == 0) continue;
    const uptr* block_functions = At<const uptr*>(block, 0);
    if (reinterpret_cast<const u8* (*)(uptr)>(block_functions[3])(block) ==
        data) {
      return true;
    }
  }
  return false;
}

void ExtraBoxes::BeforeSave() {
  if (!HasChanges()) return;
  if (!KeepChanges(GetSaveMark())) {
    core::Problems::Add(u"extra boxes: the changes were not written");
  }
}

void ExtraBoxes::AfterSave(bool is_saved) {
  if (!HasChanges()) return;
  // The file of the changes stays when a box is not written: the next start
  // uses it.
  if (is_saved && !WriteChanges()) return;
  Remove(PathOf("changes.bin"));
}

void ExtraBoxes::AfterLoad(bool is_changed) {
  // No access to the SD card here: the game reads its save.
  if (is_changed) Reset();
  looks_for_changes = true;
}

void ExtraBoxes::Reset() {
  DropAll(true);
  first_box = 0;
  is_active = false;
  list_page = 0;
  save_bank = 0;
}

void ExtraBoxes::Update() {
  if (!looks_for_changes) return;
  looks_for_changes = false;
  if (HasChanges()) return;
  {
    sys::File file;
    if (!file.OpenForRead(PathOf("changes.bin"))) return;
  }
  if (ReadChanges(GetSaveMark())) {
    if (!WriteChanges()) return;
  } else {
    DropAll(true);
  }
  Remove(PathOf("changes.bin"));
}

} // namespace savedata
