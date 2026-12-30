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
 * @file friend_safari.cc
 * @brief The made-up friend of the Friend Safari, and the Vivillon pattern.
 */

#include "overworld/patch/friend_safari.h"

#include "core/hook.h"
#include "overworld/address.h"
#include "savedata/native/savedata.h"

namespace overworld {
namespace {
/// The block of the save with the data of the player, and the place of the
/// Vivillon pattern in it.
constexpr u32 kMiscSegment = 11;
constexpr u32 kPatternOffset = GAME_CONSTANT(0x50, 0x44);

u32* GetPatternWord() {
  u32 size = 0;
  u8* data =
      savedata::SaveData::GetInstance().GetSegmentData(kMiscSegment, &size);
  if (data == nullptr || size < kPatternOffset + 4) return nullptr;
  return reinterpret_cast<u32*>(data + kPatternOffset);
}
} // namespace

u32 FriendSafari::GetVivillonPattern() {
  const u32* word = GetPatternWord();
  if (word == nullptr || *word >= kVivillonPatternCount) return 0;
  return *word;
}

u32 FriendSafari::GetWildVivillonPattern() {
  const u32 chosen = GetInstance().wild_pattern;
  if (chosen >= 1 && chosen <= kVivillonPatternCount) return chosen - 1;
  return GetVivillonPattern();
}

#ifdef GAME_XY
namespace {
/// The block of the save with the friends of the safari: 100 entries.
constexpr u32 kSafariSegment = 45;
constexpr u32 kFriendCount = 100;
constexpr u32 kEntrySize = 21;
constexpr u32 kEntryPrincipalOffset = 16;
constexpr u32 kEntryFlagsOffset = 20;
constexpr u8 kEntryUsed = 1 << 0;
constexpr u8 kEntryGameClear = 1 << 5; ///< Without it, no third Pokemon.

/// The id that marks the made-up friend.
constexpr u32 kPrincipalId = 0x5AFA5AFA;
constexpr u32 kAttributeEstablished = 1 << 0;

struct FriendKey {
  u32 principal_id;
  u32 padding;
  u64 local_friend_code;
};

/// One Pokemon of a safari.
struct SafariEntry {
  u16 species : 11;
  u16 form : 5;
  u8 min_level;
  u8 max_level;
};

/// The form that means: the Vivillon pattern of the save.
constexpr u16 kRegionForm = 0x1E;

/// The type of a safari for each value of 5 bits of the friend code.
constexpr TypeId kSafariTypes[] = {
    TypeId::kNormal,   TypeId::kFire,   TypeId::kWater,  TypeId::kGrass,
    TypeId::kElectric, TypeId::kIce,    TypeId::kFighting, TypeId::kPoison,
    TypeId::kGround,   TypeId::kFlying, TypeId::kPsychic, TypeId::kBug,
    TypeId::kRock,     TypeId::kGhost,  TypeId::kDragon, TypeId::kDark,
    TypeId::kSteel,    TypeId::kFairy};

/// The first number of the random generator of the game (MT19937) with a
/// 64-bit seed. It is all that the safari uses.
u32 FirstRandom(u64 seed) {
  static u32 state[624];
  const u32 key[2] = {static_cast<u32>(seed), static_cast<u32>(seed >> 32)};
  state[0] = 19650218;
  for (u32 i = 1; i < 624; i++) {
    state[i] = 1812433253 * (state[i - 1] ^ (state[i - 1] >> 30)) + i;
  }
  u32 i = 1, j = 0;
  for (u32 k = 624; k > 0; k--) {
    state[i] = (state[i] ^ ((state[i - 1] ^ (state[i - 1] >> 30)) * 1664525)) +
               key[j] + j;
    if (++i >= 624) {
      state[0] = state[623];
      i = 1;
    }
    j ^= 1;
  }
  for (u32 k = 623; k > 0; k--) {
    state[i] =
        (state[i] ^ ((state[i - 1] ^ (state[i - 1] >> 30)) * 1566083941)) - i;
    if (++i >= 624) {
      state[0] = state[623];
      i = 1;
    }
  }
  state[0] = 0x80000000;

  u32 y = (state[0] & 0x80000000) | (state[1] & 0x7FFFFFFF);
  y = state[397] ^ (y >> 1) ^ ((y & 1) ? 0x9908B0DF : 0);
  y ^= y >> 11;
  y ^= (y << 7) & 0x9D2C5680;
  y ^= (y << 15) & 0xEFC60000;
  return y ^ (y >> 18);
}

TypeId GetTypeOfCode(u64 code) {
  // The game hides some bits of the code, then takes 5 bits of the number.
  const u32 random = FirstRandom(code | 0x0081000008000801ULL);
  const u32 value = ((random >> 2) & 1) | (((random >> 5) & 1) << 1) |
                    (((random >> 8) & 1) << 2) | (((random >> 11) & 1) << 3) |
                    (((random >> 15) & 1) << 4);
  return kSafariTypes[value % SIZE(kSafariTypes)];
}

/// Returns a friend code that gives a safari of this type.
u64 GetCodeForType(TypeId type) {
  static TypeId cached_type = TypeId::kNormal;
  static u64 cached_code = 0;
  if (cached_code != 0 && cached_type == type) return cached_code;
  for (u64 code = 1; code < 5000; code++) {
    if (GetTypeOfCode(code) != type) continue;
    cached_type = type;
    cached_code = code;
    return code;
  }
  return 1;
}

u8* GetFriendEntries() {
  u32 size = 0;
  u8* data =
      savedata::SaveData::GetInstance().GetSegmentData(kSafariSegment, &size);
  return size == kFriendCount * kEntrySize ? data : nullptr;
}

u32 GetPrincipal(const u8* entry) {
  u32 value = 0;
  for (u32 i = 0; i < 4; i++) {
    value |= static_cast<u32>(entry[kEntryPrincipalOffset + i]) << (8 * i);
  }
  return value;
}

/// Writes the entry of the made-up friend in the save, before the game reads
/// its friends: the game then keeps it, with its third Pokemon.
void WriteFriendEntry(u64 code) {
  u8* entries = GetFriendEntries();
  if (entries == nullptr) return;
  u8* found = nullptr;
  for (u32 i = 0; i < kFriendCount; i++) {
    u8* entry = entries + i * kEntrySize;
    if (GetPrincipal(entry) == kPrincipalId) {
      found = entry;
      break;
    }
    if (found == nullptr && (entry[kEntryFlagsOffset] & kEntryUsed) == 0) {
      found = entry;
    }
  }
  if (found == nullptr) return;
  for (u32 i = 0; i < 8; i++) {
    found[i] = static_cast<u8>(code >> (8 * i));
    found[8 + i] = 0;
  }
  for (u32 i = 0; i < 4; i++) {
    found[kEntryPrincipalOffset + i] = static_cast<u8>(kPrincipalId >> (8 * i));
  }
  found[kEntryFlagsOffset] = kEntryUsed | kEntryGameClear;
}
} // namespace

HOOK(u32, GetFriendKeyList,
     (FriendKey * keys, u32* count, u32 offset, u32 size),
     address::kGetFriendKeyList) {
  u32 result = original(keys, count, offset, size);
  auto& safari = FriendSafari::GetInstance();
  if (!safari.is_enabled || offset != 0) return result;
  if (keys == nullptr || count == nullptr) return result;
  // Without the friend service, the list is empty.
  if (static_cast<s32>(result) < 0) *count = 0;
  if (*count >= size) return result;
  const u64 code = GetCodeForType(safari.type);
  keys[*count] = FriendKey{kPrincipalId, 0, code};
  (*count)++;
  WriteFriendEntry(code);
  return 0;
}

HOOK(u32, GetFriendAttributeFlags,
     (u32 * flags, const FriendKey* keys, u32 size),
     address::kGetFriendAttributeFlags) {
  u32 result = original(flags, keys, size);
  if (!FriendSafari::GetInstance().is_enabled) return result;
  if (flags == nullptr || keys == nullptr) return result;
  for (u32 i = 0; i < size; i++) {
    if (keys[i].principal_id != kPrincipalId) continue;
    if (static_cast<s32>(result) < 0) {
      for (u32 j = 0; j < size; j++) flags[j] = 0;
      result = 0;
    }
    flags[i] = kAttributeEstablished;
  }
  return result;
}

HOOK(void, GetSafariPokemon,
     (void* save, u32 index, SafariEntry* out, u32 count),
     address::kGetSafariPokemon, address::kVtable) {
  original(save, index, out, count);
  const auto& safari = FriendSafari::GetInstance();
  const u8* entries = GetFriendEntries();
  if (!safari.is_enabled || entries == nullptr || out == nullptr) return;
  if (index >= kFriendCount ||
      GetPrincipal(entries + index * kEntrySize) != kPrincipalId) {
    return;
  }
  for (u32 i = 0; i < count && i < SIZE(safari.species); i++) {
    const SpeciesId species = safari.species[i];
    if (species == SpeciesId::kNone) continue;
    out[i].species = static_cast<u16>(species);
    out[i].form = species == SpeciesId::kVivillon ? kRegionForm : 0;
  }
}
#endif // GAME_XY
} // namespace overworld
