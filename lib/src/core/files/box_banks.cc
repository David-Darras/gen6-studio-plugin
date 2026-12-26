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
 * @file box_banks.cc
 * @brief The implementation of core/patch/files/box_banks.h.
 */

#include "core/patch/files/box_banks.h"

#include <cstdio>
#include <cstring>

#include "core/debug/problems.h"
#include "core/game.h"
#include "core/patch/files/save_slots.h"
#include "plugin.h"
#include "savedata/native/savedata.h"
#include "studio/save.h"
#include "system/native/file.h"

namespace core {

namespace {
/// The blocks of the save that a bank holds: the boxes, then their names.
constexpr u32 kBoxBlock = savedata::SaveData::kPokemonBoxIndex;
constexpr u32 kNameBlock = 12;
constexpr u32 kSignature = 0x4B4E4247; // "GBNK"
constexpr u32 kVersion = 1;
constexpr u32 kChunk = 0x1000;
constexpr u32 kPathLength = 96;
/// The bytes of one Pokémon of a box.
constexpr u32 kPokemonSize = 232;

struct Header {
  u32 signature;
  u32 version;
  u32 box_size;
  u32 name_size;
};

u8 chunk[kChunk];
c16 path_text[kPathLength];

/// The path of a file of the banks: a number and its extension, or
/// "current" for the number 0.
const c16* PathOf(u32 bank, const char* extension) {
  const c16* folder = GEN6_STUDIO_FOLDER u"/save/banks/";
  u32 length = 0;
  while (folder[length] != 0) {
    path_text[length] = folder[length];
    length++;
  }
  char name[16];
  if (bank == 0) {
    snprintf(name, sizeof(name), "current");
  } else {
    snprintf(name, sizeof(name), "%lu.%s", static_cast<unsigned long>(bank),
             extension);
  }
  for (u32 i = 0; name[i] != 0; i++) path_text[length++] = name[i];
  path_text[length] = 0;
  return path_text;
}

bool OpenForRead(sys::File* file, const c16* path) {
  static bool mounted = false;
  file->Open(path, sys::File::kRead);
  if (file->IsOpen()) return true;
  if (!mounted) {
    mounted = true;
    sys::File::MountSdmc();
    file->Open(path, sys::File::kRead);
  }
  return file->IsOpen();
}

bool Exists(const c16* path) {
  sys::File file;
  return OpenForRead(&file, path);
}

void Remove(const c16* path) {
  if (Exists(path)) sys::File::Delete(path);
}

/// The two blocks of a bank in the save in memory.
struct Blocks {
  u8* boxes;
  u8* names;
  u32 box_size;
  u32 name_size;
};

bool GetBlocks(Blocks* out) {
  auto& save = savedata::SaveData::GetInstance();
  out->boxes = save.GetSegmentData(kBoxBlock, &out->box_size);
  out->names = save.GetSegmentData(kNameBlock, &out->name_size);
  return out->boxes != nullptr && out->names != nullptr;
}

/// True when the file is a bank of this game with all its bytes.
bool IsBank(const c16* path, const Blocks& blocks) {
  sys::File file;
  if (!OpenForRead(&file, path)) return false;
  Header header = {};
  if (file.Read(&header, sizeof(header)) != sizeof(header)) return false;
  if (header.signature != kSignature || header.version != kVersion ||
      header.box_size != blocks.box_size ||
      header.name_size != blocks.name_size) {
    return false;
  }
  u8 last = 0;
  return file.Read(&last, 1, blocks.box_size + blocks.name_size - 1) == 1;
}

/// Writes the boxes of the game in a bank file.
bool WriteBank(const c16* path, const Blocks& blocks) {
  Remove(path);
  {
    sys::File file;
    file.Open(path);
    if (!file.IsOpen()) return false;
    const Header header = {kSignature, kVersion, blocks.box_size,
                           blocks.name_size};
    file.Write(&header, sizeof(header), 0, false);
    file.Write(blocks.boxes, blocks.box_size, 0, false);
    file.Write(blocks.names, blocks.name_size, 0, true);
  }
  return IsBank(path, blocks);
}

/// Copies a file of a bank that is not in use yet over its `.bin` file.
bool Keep(u32 bank) {
  sys::File from;
  if (!OpenForRead(&from, PathOf(bank, "new"))) return false;
  Remove(PathOf(bank, "bin"));
  sys::File to;
  to.Open(PathOf(bank, "bin"));
  if (!to.IsOpen()) return false;
  for (;;) {
    const s32 read = from.Read(chunk, kChunk);
    if (read <= 0) break;
    to.Write(chunk, read, 0, static_cast<u32>(read) < kChunk);
    if (static_cast<u32>(read) < kChunk) break;
  }
  return true;
}

/// Empties all the boxes in memory: each place gets the encrypted form of a
/// Pokémon with only zeros.
void EmptyBoxes(u8* boxes, u32 size) {
  for (u32 at = 0; at + kPokemonSize <= size; at += kPokemonSize) {
    std::memset(boxes + at, 0, kPokemonSize);
    u32 seed = 0;
    for (u32 i = 8; i < kPokemonSize; i += 2) {
      seed = seed * 0x41C64E6D + 0x6073;
      boxes[at + i] = static_cast<u8>(seed >> 16);
      boxes[at + i + 1] = static_cast<u8>(seed >> 24);
    }
  }
}
} // namespace

void BoxBanks::Initialize() { plugin::AddFrameListener(Update); }

void BoxBanks::ReadCurrent() {
  auto& self = GetInstance();
  self.current_ = 1;
  sys::File file;
  if (!OpenForRead(&file, PathOf(0, ""))) return;
  c8 digit = 0;
  if (file.Read(&digit, 1) == 1 && digit >= '1' &&
      digit <= static_cast<c8>('0' + kBankCount)) {
    self.current_ = digit - '0';
  }
}

u32 BoxBanks::GetCurrent() {
  auto& self = GetInstance();
  if (self.current_ == 0) ReadCurrent();
  return self.current_;
}

bool BoxBanks::IsChanged() { return GetInstance().is_changed_; }

bool BoxBanks::Use(u32 bank) {
  if (bank == 0 || bank > kBankCount || bank == GetCurrent()) return false;
  if (SaveSlots::GetInstance().GetActive() != 0) return false;
  GetInstance().pending_ = bank;
  return true;
}

bool BoxBanks::Change(u32 bank) {
  auto& self = GetInstance();
  Blocks blocks;
  if (!GetBlocks(&blocks)) return false;
  sys::File::CreateDirectory(GEN6_STUDIO_FOLDER u"/save");
  sys::File::CreateDirectory(GEN6_STUDIO_FOLDER u"/save/banks");
  const u32 used = GetCurrent();
  // The files of changes that the game did not save are dropped.
  if (!self.is_changed_) {
    for (u32 i = 1; i <= kBankCount; i++) Remove(PathOf(i, "new"));
  }
  // A change that the game did not save yet comes before the file.
  const bool is_new = Exists(PathOf(bank, "new"));
  const char* extension = is_new ? "new" : "bin";
  const bool has_file = Exists(PathOf(bank, extension));
  if (has_file && !IsBank(PathOf(bank, extension), blocks)) return false;
  // Nothing changes before the boxes of now are on the SD card.
  if (!WriteBank(PathOf(used, "new"), blocks)) return false;
  if (has_file) {
    sys::File file;
    if (!OpenForRead(&file, PathOf(bank, extension))) return false;
    if (file.Read(blocks.boxes, blocks.box_size, sizeof(Header)) !=
            static_cast<s32>(blocks.box_size) ||
        file.Read(blocks.names, blocks.name_size) !=
            static_cast<s32>(blocks.name_size)) {
      return false;
    }
  } else {
    // A new bank has empty boxes and keeps the names of the boxes.
    EmptyBoxes(blocks.boxes, blocks.box_size);
  }
  self.current_ = bank;
  self.is_changed_ = true;
  return true;
}

void BoxBanks::Update() {
  auto& self = GetInstance();
  if (self.pending_ == 0 || !StudioSave::CanTakeChanges()) return;
  const u32 bank = self.pending_;
  self.pending_ = 0;
  if (!Change(bank)) Problems::Add(u"box banks: the bank was not read");
}

void BoxBanks::Commit() {
  auto& self = GetInstance();
  if (!self.is_changed_) return;
  for (u32 bank = 1; bank <= kBankCount; bank++) {
    if (!Exists(PathOf(bank, "new"))) continue;
    // The file stays when the copy fails: nothing is lost.
    if (Keep(bank)) {
      Remove(PathOf(bank, "new"));
    } else {
      Problems::Add(u"box banks: a bank was not written");
    }
  }
  Remove(PathOf(0, ""));
  sys::File file;
  file.Open(PathOf(0, ""));
  if (file.IsOpen()) {
    const c8 digit = static_cast<c8>('0' + self.current_);
    file.Write(&digit, 1);
  }
  // The changes of Studio that wait are older than this save.
  Remove(GEN6_STUDIO_FOLDER u"/save/blocks.bin");
  self.is_changed_ = false;
}

void BoxBanks::Reset() {
  // No access to the SD card here: the game calls this while it reads its
  // save. The `.new` files that stay are removed at the next change.
  auto& self = GetInstance();
  self.pending_ = 0;
  self.is_changed_ = false;
  self.current_ = 0;
}

} // namespace core
