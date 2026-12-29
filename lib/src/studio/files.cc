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

#include "studio/files.h"
#include "core/game.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "studio/abilities.h"
#include "studio/events.h"
#include "studio/status.h"
#include "studio/items.h"
#include "studio/moves.h"
#include "studio/types.h"
#include "core/patch/files/archive.h"
#include "studio/features.h"
#include "studio/fonts.h"
#include "core/debug/problems.h"
#include "studio/map.h"
#include "pokemon/edit_pokemon.h"
#include "pokemon/native/loaded_tables.h"
#include "pokemon/native/move_data.h"
#include "pokemon/native/movepool.h"
#include "pokemon/native/species_data.h"
#include "studio/formulas.h"
#include "studio/character_colors.h"
#include "overworld/patch/files/berry_tree_files.h"
#include "overworld/patch/files/hidden_item_files.h"
#include "overworld/patch/files/training_bag_files.h"
#include "pokemon/patch/dna_splicers.h"
#include "pokemon/patch/egg_design.h"
#include "pokemon/patch/machine_moves.h"
#include "pokemon/patch/model/smooth_icons.h"
#include "pokemon/patch/species_editor.h"
#include "pokemon/patch/species_packs.h"
#include "pokemon/patch/model/model_loader.h"
#include "pokemon/patch/species_table.h"
#include "plugin.h"
#include "randomizer/randomizer.h"
#include "savedata/native/pokemon_team.h"
#include "system/native/file.h"
#include "system/native/graphics.h"
#include "ui/menu_state.h"

namespace core {
namespace {

constexpr const c16* kReloadPath = GEN6_STUDIO_FOLDER u"/reload.bin";
constexpr const c16* kPokedexPath =
    GEN6_STUDIO_FOLDER u"/species/pokedex_data.bin";
const c16 kFolderPrefix[] = GEN6_STUDIO_FOLDER u"/";
const c8 kSpeciesFolder[] = "species/data/";
const c8 kPokedexFile[] = "species/pokedex_data.bin";
const c8 kAbilityFolder[] = "ability/";
const c8 kTypeFolder[] = "type/";
const c8 kMoveFolder[] = "move/";
const c8 kItemFolder[] = "item/";

/// The header of reload.bin: "SREL", the counter, the number of paths.
constexpr u32 kSignature = 0x4C455253;
constexpr u32 kHeaderSize = 12;

/// The part of reload.bin with the last changes: "SLST", their number, then
/// 64 bytes for each one (16 at most).
constexpr u32 kRecentSignature = 0x54534C53;
constexpr u32 kRecentSize = 64;
constexpr u32 kMaxRecent = 16;

/// The whole reload.bin at the last load.
u8 reload_bytes[kHeaderSize + 256 * 64 + 8 + kMaxRecent * kRecentSize];

u32 frame = 0;

u32 StudioFileSize(const c16* path) {
  sys::File file;
  if (!file.OpenForRead(path)) return 0;
  static u8 chunk[4096];
  u32 size = 0;
  while (true) {
    const s32 read = file.Read(chunk, sizeof(chunk));
    if (read <= 0) break;
    size += static_cast<u32>(read);
    if (static_cast<u32>(read) < sizeof(chunk)) break;
  }
  file.Close();
  return size;
}

/// Reads the number at the start of `text` and moves `text` after it.
bool ReadNumber(const c8** text, u32* value) {
  const c8* at = *text;
  u32 out = 0;
  if (*at < '0' || *at > '9') return false;
  while (*at >= '0' && *at <= '9') {
    out = out * 10 + static_cast<u32>(*at - '0');
    if (out > 100000) return false;
    at++;
  }
  *text = at;
  *value = out;
  return true;
}

/// Writes the full path of a file of the folder of the studio.
/// The paths of reload.bin have ASCII characters only.
void FullPath(const c8* relative, c16* out, u32 capacity) {
  u32 at = 0;
  while (kFolderPrefix[at] != 0 && at + 1 < capacity) {
    out[at] = kFolderPrefix[at];
    at++;
  }
  for (u32 i = 0; relative[i] != 0 && at + 1 < capacity; i++) {
    out[at++] = static_cast<c16>(static_cast<u8>(relative[i]));
  }
  out[at] = 0;
}

/// The party keeps the calculated data (the stats and the HP) of each Pokémon: after a change of the
/// base stats, the Pokémon of this species and form calculate them again. The boxes have no calculated
/// data, the game calculates it when a Pokémon leaves the box.
void RefreshParty(SpeciesId species, FormId form) {
  auto& party = savedata::PokemonTeam::GetInstance();
  for (u32 i = 0; i < party.count && i < savedata::PokemonTeam::kMaxSlots; i++) {
    savedata::PokemonParam* pokemon = party.pokemons[i];
    if (pokemon == nullptr) continue;
    bool is_match = false;
    {
      pokemon::EditPokemon edit(*pokemon, false);
      is_match = edit->species == species && edit->form == form;
    }
    if (is_match) pokemon->UpdateRuntimeData();
  }
}

/// The party calculates its statistics again: a nature or a formula of the
/// statistics can have changed.
void RefreshWholeParty() {
  auto& party = savedata::PokemonTeam::GetInstance();
  for (u32 i = 0; i < party.count && i < savedata::PokemonTeam::kMaxSlots; i++) {
    if (party.pokemons[i] != nullptr) party.pokemons[i]->UpdateRuntimeData();
  }
}

/// The data of the game for a species that a file changes: when the file is
/// gone, the species has this data again.
struct GameSpecies {
  GameSpecies* next;
  u16 species;
  u8 form;
  u8 data[sizeof(pokemon::SpeciesData)];
};
GameSpecies* game_species = nullptr;

GameSpecies* FindGameSpecies(u32 species, u32 form) {
  for (GameSpecies* at = game_species; at != nullptr; at = at->next) {
    if (at->species == species && at->form == form) return at;
  }
  return nullptr;
}

void KeepGameSpecies(u32 species, u32 form, const pokemon::SpeciesData& data) {
  if (FindGameSpecies(species, form) != nullptr) return;
  auto* kept = static_cast<GameSpecies*>(std::malloc(sizeof(GameSpecies)));
  if (kept == nullptr) return;
  kept->next = game_species;
  kept->species = static_cast<u16>(species);
  kept->form = static_cast<u8>(form);
  std::memcpy(kept->data, &data, sizeof(kept->data));
  game_species = kept;
}

/// Writes the data of a species. The places of the forms (and of their models)
/// belong to the table of the plugin: the plugin can move the forms (for
/// example for the forms that it adds).
void WriteSpecies(u32 species, u32 form, const void* bytes) {
  using pokemon::SpeciesData;
  auto& entry = SpeciesData::GetInstance(static_cast<SpeciesId>(species),
                                         static_cast<FormId>(form));
  const u16 form_index = entry.form_index;
  const u16 form_model_index = entry.form_model_index;
  const u8 total_form_count = entry.total_form_count;
  std::memcpy(&entry, bytes, sizeof(SpeciesData));
  entry.form_index = form_index;
  entry.form_model_index = form_model_index;
  entry.total_form_count = total_form_count;
}

/// The files that a frame of the first load reads.
constexpr u32 kFilesPerFrame = 8;

/// Reads the next files of a folder of data, from the list of the folder: the
/// number of files, then the number and the size of each one. The number of a
/// species has its form in the high 16 bits. False when nothing is left.
bool LoadDataFolder(const c8* folder, bool has_forms, u32 part,
                    void (*apply)(const c8* path)) {
  c8 path[64];
  std::snprintf(path, sizeof(path), "%sindex.bin", folder);
  c16 full[96];
  FullPath(path, full, 96);
  sys::File file;
  if (!file.OpenForRead(full)) return false;
  u32 count = 0;
  u32 entries[kFilesPerFrame * 2];
  const u32 first = part * kFilesPerFrame;
  s32 read = 0;
  if (file.Read(&count, 4) == 4 && first < count) {
    read = file.Read(entries, sizeof(entries), first * 8);
  }
  file.Close();
  for (u32 i = 0; read >= 8 && i < static_cast<u32>(read) / 8 &&
                  first + i < count; i++) {
    const u32 number = entries[i * 2];
    if (has_forms) {
      std::snprintf(path, sizeof(path), "%s%lu_%lu.bin", folder,
                    number & 0xFFFF, number >> 16);
    } else {
      std::snprintf(path, sizeof(path), "%s%lu.bin", folder, number);
    }
    apply(path);
  }
  return read > 0 && first + kFilesPerFrame < count;
}

} // namespace

void StudioFiles::Load() {
  RefreshPokedexData();
  plugin::AddFrameListener(Update);
}

bool StudioFiles::ReadCounter(u32* counter) {
  sys::File file;
  if (!file.OpenForRead(kReloadPath)) return false;
  u8 header[kHeaderSize];
  const s32 read = file.Read(header, kHeaderSize);
  file.Close();
  if (read < static_cast<s32>(kHeaderSize)) return false;
  u32 signature = 0;
  std::memcpy(&signature, header, 4);
  std::memcpy(counter, header + 4, 4);
  return signature == kSignature;
}

void StudioFiles::Update() {
  overworld::StudioMap::Update();
  auto& self = GetInstance();
  if (self.first_part_ != kNoPart) {
    self.LoadAll();
    return;
  }
  if (++frame % PollFrames() != 0) return;
  u32 counter = 0;
  const bool listed = ReadCounter(&counter);
  // The lists of the replaced files, at any time: a list with an old size makes
  // the game read a changed file badly.
  if (listed && counter != self.list_counter_) {
    // The first look is the start of the game: nothing changed.
    if (self.has_looked_) {
      self.TellChanges(self.list_counter_);
      ReloadTables(self.list_counter_);
    }
    self.list_counter_ = counter;
    Archive::ReloadSdLists();
    pokemon::ModelLoader::ForgetFiles();
    // After the lists: the map reads its new file.
    overworld::StudioMap::OnStudioChange();
    // The game keeps some files in memory: it must read them again.
    pokemon::Movepool::ForgetLoaded();
    pokemon::LoadedTables::Forget();
    pokemon::SpeciesPacks::ReloadIcons();
    ui::MenuState::ForgetNames();
    pokemon::SpeciesTable::ForgetNames();
    StudioFeatures::Apply();
  }
  self.has_looked_ = true;
  // The data of the species is ready in the overworld or in a battle.
  if (!pokemon::SpeciesChanges::IsReady()) return;
  battle::StudioAbilities::RefreshLanguage();
  battle::StudioTypes::RefreshLanguage();
  battle::StudioMoves::RefreshLanguage();
  battle::StudioItems::RefreshLanguage();
  pokemon::StudioFormulas::RefreshLanguage();
  if (!listed) return;
  if (self.loaded_ && counter == self.counter_) return;
  const u32 since = self.counter_;
  self.counter_ = counter;
  if (!self.loaded_) {
    self.loaded_ = true;
    self.first_part_ = 0;
    return;
  }
  self.LoadChanges(since);
}

void StudioFiles::ReloadTables(u32 counter) {
  // Only the tables whose file changed: the other tables can have a change that
  // the player made in the menu.
  using Reload = void (*)();
  struct Table {
    const c8* path;
    Reload reload;
  };
  static const Table kTables[] = {
      {"machine/",
       [] {
         pokemon::MachineMoves::Reload();
         randomizer::Randomizer::ForgetMachines();
       }},
      {"hidden_item/", overworld::HiddenItemFiles::Reload},
      {"berry_tree/", overworld::BerryTreeFiles::Reload},
      {"training/", overworld::TrainingBagFiles::Reload},
      {"species/egg_designs", pokemon::EggDesign::Reload},
      {"species/fusions", pokemon::DnaSplicers::Reload},
      {"player/colors", core::StudioCharacterColors::Reload},
      {"species/icon/", pokemon::SmoothIcons::Load},
  };
  for (const Table& table : kTables) {
    if (HasChanged(table.path, counter)) table.reload();
  }
}

bool StudioFiles::HasChanged(const c8* start, u32 counter) {
  // TellChanges() read the file in `reload_bytes` just before.
  u32 now = 0;
  u32 paths = 0;
  std::memcpy(&now, reload_bytes + 4, 4);
  std::memcpy(&paths, reload_bytes + 8, 4);
  // The file keeps the last changes only: with more changes, or with a new
  // file, any path can have changed.
  if (now < counter || now - counter > kMaxRecent || paths > kMaxPaths) {
    return true;
  }
  u32 at = kHeaderSize + paths * kPathSize;
  u32 signature = 0;
  u32 count = 0;
  std::memcpy(&signature, reload_bytes + at, 4);
  std::memcpy(&count, reload_bytes + at + 4, 4);
  if (signature != kRecentSignature || count > kMaxRecent) return true;
  at += 8;
  for (u32 i = 0; i < count; i++, at += kRecentSize) {
    u32 change = 0;
    std::memcpy(&change, reload_bytes + at, 4);
    if (change <= counter) continue;
    const c8* path = reinterpret_cast<const c8*>(reload_bytes + at + 4);
    if (std::strncmp(path, start, std::strlen(start)) == 0) return true;
  }
  return false;
}

void StudioFiles::LoadAll() {
  // The changes write in the tables of the game: they wait until these tables
  // are ready.
  if (!pokemon::SpeciesChanges::IsReady()) return;
  if (loading_shown_frames_ < kLoadingShownFrames &&
      loading_frames_ < kLoadingWaitFrames) {
    loading_frames_++;
    return;
  }
  while (first_part_ != kNoPart) LoadFirstPart();
  loading_frames_ = 0;
  loading_shown_frames_ = 0;
}

void StudioFiles::LoadFirstPart() {
  // The loads in their order. Each one gives false when nothing is left.
  using Load = bool (*)(u32 part);
  static const Load kLoads[] = {
      [](u32) -> bool {
        // The files of the species come after, over the data of the game and
        // of the packs. The data to keep can change with the packs.
        while (game_species != nullptr) {
          GameSpecies* kept = game_species;
          game_species = kept->next;
          WriteSpecies(kept->species, kept->form, kept->data);
          std::free(kept);
        }
        pokemon::SpeciesTable::ReloadPackData();
        battle::StudioMoves::ForgetChanges();
        battle::StudioItems::ForgetChanges();
        battle::StudioTypes::LoadAll();
        return false;
      },
      LoadListedPart,
      [](u32 part) -> bool {
        return LoadDataFolder(kSpeciesFolder, true, part, Apply);
      },
      [](u32 part) -> bool {
        return LoadDataFolder("move/data/", false, part, Apply);
      },
      [](u32 part) -> bool {
        return LoadDataFolder("item/data/", false, part, Apply);
      },
      battle::StudioAbilities::LoadPart,
      [](u32) -> bool {
        battle::StudioStatus::LoadAll();
        return false;
      },
      battle::StudioMoves::LoadPart,
      battle::StudioItems::LoadPart,
      [](u32) -> bool {
        pokemon::StudioFormulas::LoadAll();
        core::StudioFonts::LoadAll();
        return false;
      },
  };
  if (first_load_ < SIZE(kLoads)) {
    if (kLoads[first_load_](first_part_)) {
      first_part_++;
    } else {
      first_load_++;
      first_part_ = 0;
    }
    return;
  }
  first_load_ = 0;
  first_part_ = kNoPart;
  Finish();
}

void StudioFiles::LoadChanges(u32 since) {
  const u32 size =
      sys::File::ReadAll(kReloadPath, reload_bytes, sizeof(reload_bytes));
  if (size < kHeaderSize) return;
  u32 now = 0;
  std::memcpy(&now, reload_bytes + 4, 4);
  // The file tells the last changes only. After more changes, or a change of the
  // packs, everything is read again (see LoadAll()).
  if (now < since || now - since > kMaxRecent ||
      HasChanged("species/table.bin", since) ||
      HasChanged("species/form_moves.bin", since) ||
      HasChanged("species/gigantamax.bin", since)) {
    first_load_ = 0;
    first_part_ = 0;
    return;
  }
  const u32 paths = ReadCount();
  u32 at = kHeaderSize + paths * kPathSize;
  u32 count = 0;
  std::memcpy(&count, reload_bytes + at + 4, 4);
  at += 8;
  for (u32 i = 0; i < count && at + kRecentSize <= size; i++, at += kRecentSize) {
    u32 change = 0;
    std::memcpy(&change, reload_bytes + at, 4);
    if (change <= since) continue;
    c8 path[kRecentSize - 4 + 1];
    std::memcpy(path, reload_bytes + at + 4, kRecentSize - 4);
    path[kRecentSize - 4] = 0;
    Apply(path);
  }
  Finish();
}

void StudioFiles::Finish() {
  // After the files: the game takes the new data at its next request of a move.
  pokemon::MoveData::ForgetLoaded();
  // After the files: the natures and the formulas are the new ones.
  RefreshWholeParty();
}

u32 StudioFiles::PollFrames() {
  // The emulators answer this request, the console gives an error. Gen6 Studio
  // changes the files of a running game only next to an emulator: a console has
  // no need of a quick answer, and its SD card is slow.
  constexpr u32 kEmulatorInformation = 0x20000;
  static u32 frames = 0;
  if (frames == 0) {
    s64 is_emulator = 0;
    const bool has_answer =
        R_SUCCEEDED(svcGetSystemInfo(&is_emulator, kEmulatorInformation, 0));
    frames = has_answer && is_emulator != 0 ? kEmulatorPollFrames
                                            : kConsolePollFrames;
  }
  return frames;
}

void StudioFiles::TellChanges(u32 counter) {
  // Without the old bytes: HasChanged() must not use them when the file does
  // not open.
  std::memset(reload_bytes, 0, kHeaderSize);
  const u32 size =
      sys::File::ReadAll(kReloadPath, reload_bytes, sizeof(reload_bytes));
  if (size < kHeaderSize) return;
  u32 now = 0;
  u32 paths = 0;
  std::memcpy(&now, reload_bytes + 4, 4);
  std::memcpy(&paths, reload_bytes + 8, 4);
  // A new file starts its counter again.
  if (now < counter) counter = 0;
  if (paths > kMaxPaths) return;
  u32 at = kHeaderSize + paths * kPathSize;
  u32 signature = 0;
  u32 count = 0;
  if (at + 8 > size) return;
  std::memcpy(&signature, reload_bytes + at, 4);
  std::memcpy(&count, reload_bytes + at + 4, 4);
  if (signature != kRecentSignature || count > kMaxRecent) return;
  at += 8;
  // The first folder of each changed path, once.
  c8 names[kMessageSize] = {};
  u32 length = 0;
  for (u32 i = 0; i < count && at + kRecentSize <= size; i++, at += kRecentSize) {
    u32 change = 0;
    std::memcpy(&change, reload_bytes + at, 4);
    if (change <= counter) continue;
    const c8* path = reinterpret_cast<const c8*>(reload_bytes + at + 4);
    c8 name[32] = {};
    for (u32 k = 0; k + 1 < sizeof(name) && path[k] != 0 && path[k] != '/' &&
                    path[k] != '.';
         k++) {
      name[k] = path[k] == '_' ? ' ' : path[k];
    }
    if (name[0] == 0 || std::strstr(names, name) != nullptr) continue;
    const u32 more = std::strlen(name) + (length != 0 ? 2 : 0);
    if (length + more >= sizeof(names)) break;
    if (length != 0) std::strcat(names, ", ");
    std::strcat(names, name);
    length += more;
  }
  if (length == 0) return;
  static const c16 kStart[] = u"Gen6 Studio: ";
  u32 out = 0;
  while (kStart[out] != 0) {
    message_[out] = kStart[out];
    out++;
  }
  for (u32 i = 0; i < length && out + 1 < kMessageSize; i++) {
    message_[out++] = static_cast<c16>(static_cast<u8>(names[i]));
  }
  message_[out] = 0;
  message_frames_ = kMessageFrames;
}

void StudioFiles::DrawTop() {
  auto& self = GetInstance();
  if (self.loading_frames_ != 0) {
    // A dark box at the center of the top screen. It stays on the screen while
    // the game reads the files.
    static const c16 kLoading[] = u"Loading, please wait...";
    sys::Graphics::DrawRect(80, 105, 240, 30, Color(0, 0, 0, 0.8f));
    sys::Graphics::SetTextScale(0.6f, 0.6f);
    const s32 x = (512 - sys::Graphics::GetTextWidth(kLoading)) / 2;
    sys::Graphics::DrawText(x, 120, kLoading, Color(1, 1, 1, 1));
    self.loading_shown_frames_++;
    return;
  }
  if (!self.show_change_message || self.message_frames_ == 0) return;
  self.message_frames_--;
  // A dark box at the top-left corner. The texts of the top screen use a space
  // of 512 x 256.
  sys::Graphics::DrawRect(0, 0, 300, 18, Color(0, 0, 0, 0.6f));
  sys::Graphics::SetTextScale(0.45f, 0.45f);
  sys::Graphics::DrawText(4, 3, self.message_, Color(1, 1, 1, 1));
}

u32 StudioFiles::ReadCount() {
  u32 count = 0;
  std::memcpy(&count, reload_bytes + 8, 4);
  return count > kMaxPaths ? kMaxPaths : count;
}

bool StudioFiles::LoadListedPart(u32 part) {
  if (part == 0) {
    std::memset(reload_bytes, 0, kHeaderSize);
    sys::File::ReadAll(kReloadPath, reload_bytes, sizeof(reload_bytes));
  }
  const u32 count = ReadCount();
  const u32 first = part * kFilesPerFrame;
  for (u32 i = first; i < first + kFilesPerFrame && i < count; i++) {
    c8 path[kPathSize + 1];
    std::memcpy(path, reload_bytes + kHeaderSize + i * kPathSize, kPathSize);
    path[kPathSize] = 0;
    Apply(path);
  }
  return first + kFilesPerFrame < count;
}

void StudioFiles::Apply(const c8* path) {
  // The lists of the folders are for the first load.
  const c8* name = std::strrchr(path, '/');
  if (name != nullptr && std::strcmp(name, "/index.bin") == 0) return;
  const u32 folder_length = sizeof(kSpeciesFolder) - 1;
  if (std::memcmp(path, kSpeciesFolder, folder_length) == 0) {
    ApplySpeciesData(path);
    return;
  }
  if (std::strcmp(path, kPokedexFile) == 0) {
    RefreshPokedexData();
    return;
  }
  if (std::strcmp(path, "event/attached.bin") == 0) {
    script::StudioEvents::LoadAttached();
    return;
  }
  if (core::StudioFonts::Owns(path)) {
    core::StudioFonts::Apply(path);
    return;
  }
  if (pokemon::StudioFormulas::Owns(path)) {
    pokemon::StudioFormulas::Apply(path);
    return;
  }
  if (std::memcmp(path, kTypeFolder, sizeof(kTypeFolder) - 1) == 0) {
    battle::StudioTypes::Apply(path);
    return;
  }
  if (std::memcmp(path, kMoveFolder, sizeof(kMoveFolder) - 1) == 0) {
    battle::StudioMoves::Apply(path);
    return;
  }
  if (std::memcmp(path, kItemFolder, sizeof(kItemFolder) - 1) == 0) {
    battle::StudioItems::Apply(path);
    return;
  }
  if (std::memcmp(path, kAbilityFolder, sizeof(kAbilityFolder) - 1) == 0) {
    battle::StudioAbilities::Apply(path);
    return;
  }
  if (battle::StudioStatus::Owns(path)) {
    battle::StudioStatus::Apply(path);
    return;
  }
  // A file of a later version of the studio: this plugin does not read it.
}

void StudioFiles::ApplySpeciesData(const c8* path) {
  using pokemon::SpeciesData;
  u32 species = 0;
  u32 form = 0;
  const c8* at = path + sizeof(kSpeciesFolder) - 1;
  const bool parsed = ReadNumber(&at, &species) && *at == '_' &&
                      (at++, ReadNumber(&at, &form)) &&
                      std::strcmp(at, ".bin") == 0;
  if (!parsed) {
    Problems::Add(u"studio: a species file has a wrong name");
    return;
  }
  const SpeciesData* table = SpeciesData::GetTable();
  if (table == nullptr) return;
  if (species == 0 || species >= pokemon::SpeciesTable::kFirstNewSpecies) {
    Problems::Add(u"studio: the species %u does not exist", species);
    return;
  }
  // A form that the table does not have would write over the base entry.
  if (form != 0) {
    const SpeciesData& base = table[species];
    if (base.form_index == 0 || form >= base.total_form_count) {
      Problems::Add(u"studio: the species %u has no form %u", species, form);
      return;
    }
  }
  c16 full[96];
  FullPath(path, full, 96);
  u8 bytes[sizeof(SpeciesData) + 4];
  const u32 size = sys::File::ReadAll(full, bytes, sizeof(bytes));
  // A file that is gone: the species has the data of the game again.
  if (size == 0) {
    const GameSpecies* kept = FindGameSpecies(species, form);
    if (kept == nullptr) return;
    WriteSpecies(species, form, kept->data);
    RefreshParty(static_cast<SpeciesId>(species), static_cast<FormId>(form));
    return;
  }
  if (size != sizeof(SpeciesData)) {
    Problems::Add(u"studio: the file of the species %u has %u bytes", species,
                  size);
    return;
  }
  KeepGameSpecies(species, form,
                  SpeciesData::GetInstance(static_cast<SpeciesId>(species),
                                           static_cast<FormId>(form)));
  WriteSpecies(species, form, bytes);
  RefreshParty(static_cast<SpeciesId>(species), static_cast<FormId>(form));
}

void StudioFiles::RefreshPokedexData() {
  Archive::SetPokedexDataFile(StudioFileSize(kPokedexPath));
}

} // namespace core
