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

#include "battle/patch/choreography/idle_effect.h"
#include "battle/patch/terastallize.h"
#include "battle/native/base_model.h"
#include "renderer/native/h3d_model.h"
#include "renderer/patch/skeleton_editor.h"
#include "core/game.h"
#include "core/module.h"

#include "battle/address.h"
#include "core/data_folder.h"
#include "core/game_function.h"
#include "core/hook.h"
#include "core/text/line_reader.h"
#include "core/memory.h"
#include "ui/log.h"

namespace battle {

namespace {
// The places in the battle view. The models of the Pokémon are in a
// table of six pointers. The effect list and the archive of the effects are
// two other fields.
constexpr u32 kModelTableOffset = 0x100;
constexpr u32 kEffectListOffset = GAME_CONSTANT(0x2D0, 0x2D4);
constexpr u32 kEffectArchiveOffset = 0xD4;

// The model of a Pokémon: two flags of the object (the model is ready, the
// model is shown), the species and the form.
constexpr u32 kModelReadyOffset = 77;
constexpr u32 kModelShownOffset = 78;
constexpr u32 kModelSpeciesOffset = GAME_CONSTANT(0x138, 0x170);
constexpr u32 kModelFormOffset = GAME_CONSTANT(0x13A, 0x172);
// The functions of the model in its table of functions: the place of a point
// of the Pokémon (the model, the number of the point, the place), and the size
// that the effects of this Pokémon get (the model, returns three numbers).
#ifdef GAME_ORAS
constexpr u32 kModelPointFunction = 0xF4;
#endif
constexpr u32 kModelSizeFunction = 0x3C;
constexpr s32 kMiddlePoint = 15;

// An effect: the place, the flag that tells the view to draw it again, the
// frames that are left (-1 is for ever, 0 removes it), and the function that
// sets its size (the effect, three numbers, true).
constexpr u32 kEffectPlaceOffset = 4;
constexpr u32 kEffectChangedOffset = 76;
constexpr u32 kEffectLifeOffset = GAME_CONSTANT(0x94, 0xBC);
constexpr u32 kEffectSizeFunction = 0x44;

/// What the game needs to make an effect from a file of its archive.
struct EffectDescription {
  uptr archive;
  u32 file;
  u8 use_temporary_memory;
  u8 padding1[3];
  uptr loaded_data;
  u8 is_compressed;
  u8 padding2[3];
};
static_assert(sizeof(EffectDescription) == 20, "layout of the game");

struct Entry {
  u16 species;
  s16 form; ///< -1 for all the forms.
  u16 effect;
  u16 frames; ///< The effect starts again after this time. 0: never.
  u16 size;   ///< The size of the effect, in percent.
  s16 x;      ///< The place from the middle of the Pokémon, in percent of its height.
  s16 y;
  s16 z;
};

/// The effect that shows now on the Pokémon of a place.
struct Slot {
  uptr model;
  uptr effect; ///< The effect, or 0.
  u16 file;
  u16 frames;  ///< The time after which the effect starts again, or 0.
  u32 age;     ///< The frames since the effect started.
  const Entry* entry; ///< The line of the list that made the effect.
};

typedef void (*PointFunction)(uptr model, s32 point, f32* place);
typedef const f32* (*SizeFunction)(uptr model);
typedef void (*SetSizeFunction)(uptr effect, const f32* size, bool adjust);

/// The frames after which the effects come back, if the game never says that
/// the choreography is finished.
constexpr u32 kMaxPause = 1500;

/// The list of the effects: Gen6 Studio writes it.
constexpr const c16* kListPath = GEN6_STUDIO_FOLDER u"/species/idle_effects.csv";

Entry entries[IdleEffects::kMaxEntries];
u32 entry_count = 0;
Slot slots[IdleEffects::kSlotCount];
uptr last_view = 0;
bool is_paused = false;
bool is_list_read = false;
u32 pause_frames = 0;

core::Hook<bool(uptr, bool)> is_finished_hook;

/// The small white stars of a Terastallized Pokémon: an effect that Gen6
/// Studio adds after the last effect of the game. It never stops: it does not
/// start again. 0: the game has no such file yet (Alpha Sapphire, Omega Ruby).
constexpr u16 kTeraStars = GAME_CONSTANT(1750, 0);
Entry tera_entry = {0, -1, kTeraStars, 0xFFFF, 250, 0, 0, 0};

bool IsFinishedHook(uptr view, bool keep_resources) {
  const bool result = is_finished_hook(view, keep_resources);
  if (result) is_paused = false;
  return result;
}

/// Goes over the space and the comma between two numbers.
void SkipComma(const c8*& p) {
  while (*p == ' ') p++;
  if (*p == ',') p++;
}

/// Reads the line `species,form,effect`.
bool ReadLine(const c8* line, Entry* entry) {
  const c8* p = line;
  s32 species;
  s32 form;
  s32 effect;
  s32 frames = 0;
  s32 size = 100;
  s32 place[3] = {0, 0, 0};
  if (!core::ParseInt(p, species, false)) return false;
  SkipComma(p);
  if (!core::ParseInt(p, form)) return false;
  SkipComma(p);
  if (!core::ParseInt(p, effect, false)) return false;
  SkipComma(p);
  // The frames are not needed: a line without them never starts again.
  if (!core::ParseInt(p, frames, false)) frames = 0;
  SkipComma(p);
  if (!core::ParseInt(p, size, false) || size <= 0) size = 100;
  for (s32& value : place) {
    SkipComma(p);
    if (!core::ParseInt(p, value)) value = 0;
  }
  if (species <= 0 || species > 0xFFFF || form < -1 || form > 0x7FFF ||
      effect > 0xFFFF || frames > 0xFFFF) {
    return false;
  }
  entry->species = static_cast<u16>(species);
  entry->form = static_cast<s16>(form);
  entry->effect = static_cast<u16>(effect);
  entry->frames = static_cast<u16>(frames);
  entry->size = static_cast<u16>(size > 0xFFFF ? 0xFFFF : size);
  entry->x = static_cast<s16>(place[0]);
  entry->y = static_cast<s16>(place[1]);
  entry->z = static_cast<s16>(place[2]);
  return true;
}

/// Reads the list of the effects, at the first frame of each battle.
void ReadList() {
  is_list_read = true;
  entry_count = 0;
  core::LineReader reader;
  if (!reader.Open(kListPath)) return;
  c8 line[96];
  while (entry_count < IdleEffects::kMaxEntries &&
         reader.Next(line, sizeof(line))) {
    if (ReadLine(line, &entries[entry_count])) {
      entry_count++;
    } else {
      ui::Log::Print(u"idle effects: line %u is not valid",
                     reader.GetLineNumber());
    }
  }
}

/// The entry of a species and a form: the one of the form first, then the one
/// for all the forms. Returns 0 when there is none.
const Entry* FindEntry(u32 species, u32 form) {
  const Entry* any = nullptr;
  for (u32 i = 0; i < entry_count; i++) {
    if (entries[i].species != species) continue;
    if (entries[i].form == static_cast<s16>(form)) return &entries[i];
    if (entries[i].form == -1 && any == nullptr) any = &entries[i];
  }
  return any;
}

/// Gives the effect the place of the middle of the Pokémon, and the place that
/// the list asks from this point. The height of the Pokémon in the units of the
/// battle is 100 times its size.
void Follow(uptr model, uptr effect, const Entry& entry) {
  f32 place[3] = {0.0f, 0.0f, 0.0f};
#ifdef GAME_ORAS
  const PointFunction point = reinterpret_cast<PointFunction>(
      READ32(READ32(model) + kModelPointFunction));
#else
  const PointFunction point = reinterpret_cast<PointFunction>(
      core::Module::Battle().Real(address::kModelPoint));
#endif
  point(model, kMiddlePoint, place);
  const SizeFunction get_size = reinterpret_cast<SizeFunction>(
      READ32(READ32(model) + kModelSizeFunction));
  const f32 unit = get_size(model)[0];
  f32* target = reinterpret_cast<f32*>(effect + kEffectPlaceOffset);
  target[0] = place[0] + entry.x * unit;
  target[1] = place[1] + entry.y * unit;
  target[2] = place[2] + entry.z * unit;
  WRITE8(effect + kEffectChangedOffset, 1);
}

/// The radius of the stars of the effect file at the size 1.
constexpr f32 kTeraStarRadius = 22.0f;
/// The stars go a little outside of the body: the radius from the largest side of
/// the skeleton, which is inside the body.
constexpr f32 kTeraBodyPart = 0.65f;
/// A bone farther than this from the ground is not a part of the body.
constexpr f32 kFarthestBone = 4000.0f;

/// The middle and the radius of the body of a Pokémon, from the places of its
/// bones in the world. The size that the game gives to the effects does not grow
/// enough for the large Pokémon.
bool MeasureBody(uptr model, f32* middle, f32* radius) {
  const renderer::H3dModel* h3d = reinterpret_cast<const BaseModel*>(model)->h3d_model;
  if (h3d == nullptr) return false;
  u32 count = 0;
  const renderer::BoneParent* parents = nullptr;
  const f32* worlds = renderer::SkeletonEditor::GetWorldMatrices(h3d, &count, &parents);
  if (worlds == nullptr) return false;
  f32 low[3] = {0.0f, 0.0f, 0.0f};
  f32 high[3] = {0.0f, 0.0f, 0.0f};
  bool is_first = true;
  for (u32 i = 0; i < count; i++) {
    const f32 place[3] = {worlds[i * 12 + 3], worlds[i * 12 + 7], worlds[i * 12 + 11]};
    // Some bones stay at the origin of the world.
    if (place[1] > kFarthestBone || (place[0] == 0.0f && place[1] == 0.0f && place[2] == 0.0f)) continue;
    for (u32 k = 0; k < 3; k++) {
      if (is_first || place[k] < low[k]) low[k] = place[k];
      if (is_first || place[k] > high[k]) high[k] = place[k];
    }
    is_first = false;
  }
  if (is_first) return false;
  f32 side = 0.0f;
  for (u32 k = 0; k < 3; k++) {
    middle[k] = (low[k] + high[k]) * 0.5f;
    if (high[k] - low[k] > side) side = high[k] - low[k];
  }
  *radius = side * kTeraBodyPart;
  return true;
}

/// Puts the stars around the body, once: they do not move with the Pokémon.
void PlaceTeraStars(uptr model, uptr effect) {
  const SizeFunction get_size = reinterpret_cast<SizeFunction>(
      READ32(READ32(model) + kModelSizeFunction));
  const SetSizeFunction set_size = reinterpret_cast<SetSizeFunction>(
      READ32(READ32(effect) + kEffectSizeFunction));
  const f32 least = get_size(model)[0] * tera_entry.size / 100.0f;
  f32 middle[3];
  f32 radius;
  if (!MeasureBody(model, middle, &radius)) {
    Follow(model, effect, tera_entry);
    return;
  }
  const f32 wanted = radius / kTeraStarRadius;
  const f32 scale = wanted > least ? wanted : least;
  const f32 size[3] = {scale, scale, scale};
  set_size(effect, size, true);
  f32* target = reinterpret_cast<f32*>(effect + kEffectPlaceOffset);
  for (u32 k = 0; k < 3; k++) target[k] = middle[k];
  WRITE8(effect + kEffectChangedOffset, 1);
}

uptr Make(uptr view, uptr model, const Entry& entry) {
  EffectDescription description = {};
  description.archive = READ32(view + kEffectArchiveOffset);
  description.file = entry.effect;
  description.use_temporary_memory = 0;
  description.loaded_data = 0;
  description.is_compressed = 1;
  if (description.archive == 0) return 0;
  const uptr list = READ32(view + kEffectListOffset);
  if (list == 0) return 0;
  const uptr effect = core::GameFunction<uptr(uptr, const void*, bool)>::Call(
      core::Module::Battle().Real(address::kCreateEffect), list, &description, false);
  if (effect == 0) return 0;
  const SizeFunction get_size = reinterpret_cast<SizeFunction>(
      READ32(READ32(model) + kModelSizeFunction));
  const SetSizeFunction set_size = reinterpret_cast<SetSizeFunction>(
      READ32(READ32(effect) + kEffectSizeFunction));
  const f32* base = get_size(model);
  const f32 factor = entry.size / 100.0f;
  const f32 size[3] = {base[0] * factor, base[1] * factor, base[2] * factor};
  set_size(effect, size, true);
  if (&entry == &tera_entry) {
    PlaceTeraStars(model, effect);
  } else {
    Follow(model, effect, entry);
  }
  return effect;
}

/// Removes an effect: the list of the game deletes it at its next frame.
void Remove(Slot& slot) {
  if (slot.effect != 0) WRITE32(slot.effect + kEffectLifeOffset, 0);
  slot.effect = 0;
  slot.model = 0;
}
} // namespace

void IdleEffects::Initialize() {
  is_finished_hook.Install(address::kIsSequenceFinished, IsFinishedHook,
                           address::kVtable);
}

void IdleEffects::OnBattleStart() {
  entry_count = 0;
  for (Slot& slot : slots) slot = Slot();
  last_view = 0;
  is_paused = false;
  is_list_read = false;
}

void IdleEffects::OnChoreographyStart() {
  is_paused = true;
  pause_frames = 0;
}

bool IdleEffects::IsChoreographyRunning() {
  return is_paused;
}

void IdleEffects::Update(uptr view) {
  if (view == 0) return;
  // The end of a choreography that the game does not tell about.
  if (is_paused && ++pause_frames > kMaxPause) is_paused = false;
  if (!is_list_read) ReadList();
  const uptr tera_model = kTeraStars != 0 && Terastallize::IsCrystal() ? Terastallize::GetModel() : 0;
  bool has_effect = false;
  for (const Slot& slot : slots) has_effect = has_effect || slot.effect != 0;
  if (entry_count == 0 && tera_model == 0 && !has_effect) return;
  // A new battle has a new view: the effects of the old one are gone.
  if (view != last_view) {
    for (Slot& slot : slots) slot = Slot();
    last_view = view;
  }
  for (u32 i = 0; i < kSlotCount; i++) {
    Slot& slot = slots[i];
    const uptr model = READ32(view + kModelTableOffset + 4 * i);
    s32 file = -1;
    const Entry* chosen = nullptr;
    if (model != 0 && READ8(model + kModelReadyOffset) != 0 &&
        READ8(model + kModelShownOffset) != 0 && !is_paused) {
      const Entry* entry = model == tera_model
                               ? &tera_entry
                               : FindEntry(READ16(model + kModelSpeciesOffset),
                                           READ16(model + kModelFormOffset));
      if (entry != nullptr) {
        file = entry->effect;
        chosen = entry;
      }
    }
    if (slot.effect != 0) {
      slot.age++;
      // An effect that ends alone leaves a dead object, so it never lives longer
      // than the time of the list (90 frames when the list gives none).
      const bool is_over = slot.age >= (slot.frames != 0 ? slot.frames : 90u);
      if (file < 0 || slot.model != model || slot.file != file || is_over) {
        Remove(slot);
      }
    }
    if (slot.effect == 0 && file >= 0) {
      slot.effect = Make(view, model, *chosen);
      slot.model = model;
      slot.file = static_cast<u16>(file);
      slot.frames = chosen->frames;
      slot.entry = chosen;
      slot.age = 0;
      continue;
    }
    if (slot.effect != 0 && slot.entry != &tera_entry) Follow(model, slot.effect, *slot.entry);
  }
}

} // namespace battle
