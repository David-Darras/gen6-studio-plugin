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

#include "renderer/patch/skeleton_pose.h"
#include "pokemon/patch/model/model_loader.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "core/hook.h"
#include "renderer/address.h"
#include "renderer/native/h3d_model.h"
#include "system/native/graphics.h"

namespace renderer {

namespace {
core::Hook<void(void*, void*, void*, void*)> mesh_draw_hook;

constexpr u32 kMaxBones = 512;

// The state of the skeleton starts at the byte 0x38 of the model. The matrices
// of the bones in the world are an array of 48 bytes (12 floats) for each bone.
// The parents of the bones (BoneParent) are at the byte 0x3C of the model,
// the number of bones is at 0x40, and the matrices at 0x4C.
constexpr u32 kStateOffset = 0x38;
constexpr u32 kParentsOffset = 0x3C;
constexpr u32 kBoneCountOffset = 0x40;
constexpr u32 kWorldMatricesOffset = 0x4C;

bool IsReadable(uptr address) {
  return (address & 3) == 0 && sys::Graphics::IsDataAddress(address);
}

u32 HashText(const c8* text, u32 hash) {
  for (; *text != '\0'; text++) {
    hash = (hash ^ static_cast<u8>(*text)) * 16777619u;
  }
  return (hash ^ 0xFF) * 16777619u;
}

// Returns the inverse of a matrix of 3 rows and 4 columns, or false when the
// matrix has no inverse (a scale of 0).
bool Invert(const f32* m, f32* out) {
  const f32 a = m[0], b = m[1], c = m[2];
  const f32 d = m[4], e = m[5], f = m[6];
  const f32 g = m[8], h = m[9], i = m[10];
  const f32 cof_a = e * i - f * h;
  const f32 cof_b = f * g - d * i;
  const f32 cof_c = d * h - e * g;
  const f32 det = a * cof_a + b * cof_b + c * cof_c;
  if (fabsf(det) < 1e-18f) return false;
  const f32 inv = 1.0f / det;
  const f32 r[9] = {cof_a * inv,
                    (c * h - b * i) * inv,
                    (b * f - c * e) * inv,
                    cof_b * inv,
                    (a * i - c * g) * inv,
                    (c * d - a * f) * inv,
                    cof_c * inv,
                    (b * g - a * h) * inv,
                    (a * e - b * d) * inv};
  for (u32 row = 0; row < 3; row++) {
    for (u32 col = 0; col < 3; col++) out[row * 4 + col] = r[row * 3 + col];
    out[row * 4 + 3] = -(r[row * 3 + 0] * m[3] + r[row * 3 + 1] * m[7] +
                         r[row * 3 + 2] * m[11]);
  }
  return true;
}

// out = a * b, for matrices of 3 rows and 4 columns (the 4th row is 0 0 0 1).
void Multiply(const f32* a, const f32* b, f32* out) {
  f32 result[12];
  for (u32 i = 0; i < 3; i++) {
    for (u32 j = 0; j < 4; j++) {
      f32 sum = a[i * 4 + 0] * b[0 * 4 + j] + a[i * 4 + 1] * b[1 * 4 + j] +
                a[i * 4 + 2] * b[2 * 4 + j];
      if (j == 3) sum += a[i * 4 + 3];
      result[i * 4 + j] = sum;
    }
  }
  memcpy(out, result, sizeof(result));
}

struct Vector {
  f32 x, y, z;
};

Vector Subtract(const Vector& a, const Vector& b) {
  return {a.x - b.x, a.y - b.y, a.z - b.z};
}

f32 Length(const Vector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

Vector Normalize(const Vector& v) {
  const f32 length = Length(v);
  if (length < 1e-9f) return {0.0f, -1.0f, 0.0f};
  return {v.x / length, v.y / length, v.z / length};
}

Vector BonePosition(const f32* worlds, u32 bone) {
  return {worlds[bone * 12 + 3], worlds[bone * 12 + 7], worlds[bone * 12 + 11]};
}

// The turn (3 rows and 3 columns) that takes the direction @a from to the
// direction @a to. Both are unit vectors.
void MakeTurn(const Vector& from, const Vector& to, f32 out[9]) {
  const f32 dot = from.x * to.x + from.y * to.y + from.z * to.z;
  Vector axis = {from.y * to.z - from.z * to.y, from.z * to.x - from.x * to.z,
                 from.x * to.y - from.y * to.x};
  f32 sine = Length(axis);
  f32 cosine = dot;
  if (sine < 1e-6f) {
    if (dot > 0.0f) {
      const f32 identity[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
      memcpy(out, identity, sizeof(identity));
      return;
    }
    // The opposite direction: a half turn around any direction that is
    // perpendicular.
    axis = fabsf(from.x) < 0.9f ? Vector{0, -from.z, from.y}
                                : Vector{-from.z, 0, from.x};
    axis = Normalize(axis);
    sine = 0.0f;
    cosine = -1.0f;
  } else {
    axis = {axis.x / sine, axis.y / sine, axis.z / sine};
  }
  const f32 t = 1.0f - cosine;
  out[0] = cosine + axis.x * axis.x * t;
  out[1] = axis.x * axis.y * t - axis.z * sine;
  out[2] = axis.x * axis.z * t + axis.y * sine;
  out[3] = axis.y * axis.x * t + axis.z * sine;
  out[4] = cosine + axis.y * axis.y * t;
  out[5] = axis.y * axis.z * t - axis.x * sine;
  out[6] = axis.z * axis.x * t - axis.y * sine;
  out[7] = axis.z * axis.y * t + axis.x * sine;
  out[8] = cosine + axis.z * axis.z * t;
}

void TurnBranch(f32* worlds, const BoneParent* parents, u32 count, u32 bone,
                const f32 turn[9]) {
  bool is_in_tree[128] = {};
  if (count > 128) return;
  is_in_tree[bone] = true;
  for (u32 pass = 0; pass < 16; pass++) {
    bool is_changed = false;
    for (u32 i = 0; i < count; i++) {
      const u32 parent = parents[i];
      if (!is_in_tree[i] && parent < count && parent != i && is_in_tree[parent]) {
        is_in_tree[i] = true;
        is_changed = true;
      }
    }
    if (!is_changed) break;
  }
  const Vector pivot = BonePosition(worlds, bone);
  for (u32 i = 0; i < count; i++) {
    if (!is_in_tree[i]) continue;
    f32* m = worlds + i * 12;
    f32 result[12];
    const f32 px = m[3] - pivot.x;
    const f32 py = m[7] - pivot.y;
    const f32 pz = m[11] - pivot.z;
    const f32 center[3] = {pivot.x, pivot.y, pivot.z};
    for (u32 row = 0; row < 3; row++) {
      for (u32 col = 0; col < 3; col++) {
        result[row * 4 + col] = turn[row * 3 + 0] * m[0 * 4 + col] +
                                turn[row * 3 + 1] * m[1 * 4 + col] +
                                turn[row * 3 + 2] * m[2 * 4 + col];
      }
      result[row * 4 + 3] = turn[row * 3 + 0] * px + turn[row * 3 + 1] * py +
                            turn[row * 3 + 2] * pz + center[row];
    }
    memcpy(m, result, sizeof(result));
  }
}

// The bones from @a bone up to the root: the length of the path.
u32 GetPath(const BoneParent* parents, u32 count, u32 bone, u16* path) {
  u32 length = 0;
  while (bone < count && length < count) {
    path[length++] = static_cast<u16>(bone);
    const u32 parent = parents[bone];
    if (parent == bone || parent >= count) break;
    bone = parent;
  }
  return length;
}
} // namespace

// A pointer of the character objects to the model, one or two levels deep.
bool SkeletonPose::IsSeatModel(const H3dModel* model, u32 count) {
  if (!has_seat_pose_ || model == seat_excluded_ || count < 20) return false;
  if (model == seat_model_) return true;
  for (u32 i = 0; i < seat_checked_count_; i++) {
    if (seat_checked_[i] == model) return false;
  }
  const uptr wanted = reinterpret_cast<uptr>(model);
  bool is_found = false;
  for (u32 owner = 0; owner < 2 && !is_found; owner++) {
    const uptr* words = static_cast<const uptr*>(seat_owner_[owner]);
    if (words == nullptr) continue;
    const u32 word_count = seat_owner_size_[owner] / sizeof(uptr);
    for (u32 i = 0; i < word_count && !is_found; i++) {
      if (words[i] == wanted) {
        is_found = true;
        break;
      }
      const uptr inner = words[i];
      if ((inner & 3) != 0 || !sys::Graphics::IsDataAddress(inner) ||
          !sys::Graphics::IsDataAddress(inner + 0x100)) {
        continue;
      }
      const uptr* deep = reinterpret_cast<const uptr*>(inner);
      for (u32 j = 0; j < 64; j++) {
        if (deep[j] == wanted) {
          is_found = true;
          break;
        }
      }
    }
  }
  if (is_found) {
    seat_model_ = model;
  } else if (seat_checked_count_ < 8) {
    seat_checked_[seat_checked_count_++] = model;
  }
  return is_found;
}

bool SkeletonPose::ApplySeatPose(const H3dModel* model, f32* worlds,
                                   const BoneParent* parents, u32 count) {
  if (count < 8 || count > 128) return false;

  // The legs of the character: a thigh, a lower leg, a foot and the toes, on
  // each side. The names are the ones of the skeleton of the characters.
  static const c8* const kLegNames[2][4] = {
      {"LThigh", "LLeg", "LFoot", "LToe"}, {"RThigh", "RLeg", "RFoot", "RToe"}};
  u32 legs[2][4];
  for (u32 side = 0; side < 2; side++) {
    for (u32 part = 0; part < 4; part++) {
      legs[side][part] = count;
      for (u32 bone = 0; bone < count; bone++) {
        if (strcmp(GetBoneName(model, bone), kLegNames[side][part]) == 0) {
          legs[side][part] = bone;
          break;
        }
      }
      if (legs[side][part] == count) {
        return false;
      }
    }
  }

  // The character turns as the Pokémon does: the game turns the player at
  // once, the Pokémon turns slowly. The direction of the character is the line
  // across the thighs (left to right) turned by a quarter.
  {
    const Vector left_thigh = BonePosition(worlds, legs[0][0]);
    const Vector right_thigh = BonePosition(worlds, legs[1][0]);
    const f32 across_x = left_thigh.x - right_thigh.x;
    const f32 across_z = left_thigh.z - right_thigh.z;
    if (across_x * across_x + across_z * across_z > 1e-6f) {
      const f32 actual = atan2f(-across_z, across_x);
      const f32 wanted = atan2f(seat_forward_[0], seat_forward_[1]);
      f32 turn = wanted - actual;
      if (turn > -100.0f && turn < 100.0f) {
        while (turn > 3.14159265f) turn -= 6.2831853f;
        while (turn < -3.14159265f) turn += 6.2831853f;
        const f32 c = cosf(turn);
        const f32 s = sinf(turn);
        const f32 pivot_x = (left_thigh.x + right_thigh.x) * 0.5f;
        const f32 pivot_z = (left_thigh.z + right_thigh.z) * 0.5f;
        for (u32 i = 0; i < count; i++) {
          f32* m = worlds + i * 12;
          f32 result[12];
          for (u32 col = 0; col < 3; col++) {
            result[0 * 4 + col] = c * m[0 * 4 + col] + s * m[2 * 4 + col];
            result[1 * 4 + col] = m[1 * 4 + col];
            result[2 * 4 + col] = -s * m[0 * 4 + col] + c * m[2 * 4 + col];
          }
          const f32 dx = m[3] - pivot_x;
          const f32 dz = m[11] - pivot_z;
          result[3] = c * dx + s * dz + pivot_x;
          result[7] = m[7];
          result[11] = -s * dx + c * dz + pivot_z;
          memcpy(m, result, sizeof(result));
        }
      }
    }
  }

  // The hips stay at the height of the sit pose: the walk animation makes the
  // body go up and down, and the character would hop on the Pokémon.
  u32 hips = count;
  for (u32 bone = 0; bone < count; bone++) {
    if (strcmp(GetBoneName(model, bone), "Hips") == 0) {
      hips = bone;
      break;
    }
  }
  if (hips < count) {
    const f32 current = worlds[hips * 12 + 7] - seat_ground_y_;
    // Only a height that is near the known one teaches the pose: a matrix
    // that still holds the lift of the last frame is far from it, and must
    // not become the rest height.
    const f32 known = seat_rest_height_ >= 0.0f ? seat_rest_height_
                                                : seat_walk_height_;
    const bool is_plausible = known < 0.0f || fabsf(current - known) < 8.0f;
    if (is_plausible) {
      if (!seat_moving_) {
        seat_rest_height_ = seat_rest_height_ < 0.0f
                                ? current
                                : seat_rest_height_ + (current - seat_rest_height_) * 0.1f;
      } else {
        seat_walk_height_ = seat_walk_height_ < 0.0f
                                ? current
                                : seat_walk_height_ + (current - seat_walk_height_) * 0.1f;
      }
    }
    const f32 wanted = seat_rest_height_ >= 0.0f ? seat_rest_height_
                                                 : seat_walk_height_;
    // The hips always go to the same height, so the lift cannot add up.
    if (wanted >= 0.0f) {
      for (u32 i = 0; i < count; i++) worlds[i * 12 + 7] += wanted - current;
    }
  }

  // The front of the character: the direction of the ride.
  const f32 length = sqrtf(seat_forward_[0] * seat_forward_[0] +
                           seat_forward_[1] * seat_forward_[1]);
  if (length < 1e-6f) return false;
  const Vector forward = {seat_forward_[0] / length, 0.0f,
                          seat_forward_[1] / length};
  const Vector left = BonePosition(worlds, legs[0][0]);
  const Vector right = BonePosition(worlds, legs[1][0]);
  const Vector side_direction =
      Normalize({left.x - right.x, 0.0f, left.z - right.z});

  // The arms: forward, bent, the hands in front of the chest.
  static const c8* const kArmNames[2][3] = {{"LArmA", "LForeArm", "LHand"},
                                            {"RArmA", "RForeArm", "RHand"}};
  for (u32 side = 0; side < 2; side++) {
    u32 arm[3] = {count, count, count};
    for (u32 part = 0; part < 3; part++) {
      for (u32 bone = 0; bone < count; bone++) {
        if (strcmp(GetBoneName(model, bone), kArmNames[side][part]) == 0) {
          arm[part] = bone;
          break;
        }
      }
    }
    if (arm[0] == count || arm[1] == count || arm[2] == count) continue;
    const f32 inward = side == 0 ? -0.12f : 0.12f;
    // The upper arm: forward and down.
    const Vector upper = Normalize(Subtract(BonePosition(worlds, arm[1]),
                                            BonePosition(worlds, arm[0])));
    const Vector upper_wanted = Normalize(
        {forward.x * 0.7f + side_direction.x * inward, -0.55f,
         forward.z * 0.7f + side_direction.z * inward});
    f32 turn[9];
    MakeTurn(upper, upper_wanted, turn);
    TurnBranch(worlds, parents, count, arm[0], turn);
    // The forearm: forward, a little down, the elbow is bent.
    const Vector fore = Normalize(Subtract(BonePosition(worlds, arm[2]),
                                           BonePosition(worlds, arm[1])));
    const Vector fore_wanted = Normalize(
        {forward.x * 0.95f + side_direction.x * inward * 1.5f, -0.2f,
         forward.z * 0.95f + side_direction.z * inward * 1.5f});
    MakeTurn(fore, fore_wanted, turn);
    TurnBranch(worlds, parents, count, arm[1], turn);
  }

  for (u32 side = 0; side < 2; side++) {
    const u32 thigh = legs[side][0];
    const u32 lower = legs[side][1];
    const u32 foot = legs[side][2];
    const f32 splay = side == 0 ? seat_spread_ : -seat_spread_;

    // The thigh goes forward, a little down and a little to the side.
    const Vector now = Normalize(Subtract(BonePosition(worlds, lower),
                                          BonePosition(worlds, thigh)));
    const Vector wanted = Normalize(
        {forward.x * 0.9f + side_direction.x * splay, -0.35f,
         forward.z * 0.9f + side_direction.z * splay});
    f32 turn[9];
    MakeTurn(now, wanted, turn);
    TurnBranch(worlds, parents, count, thigh, turn);

    // The lower leg goes down, a little back.
    const Vector shin = Normalize(Subtract(BonePosition(worlds, foot),
                                           BonePosition(worlds, lower)));
    const Vector down = Normalize({-forward.x * 0.2f, -1.0f, -forward.z * 0.2f});
    MakeTurn(shin, down, turn);
    TurnBranch(worlds, parents, count, lower, turn);
  }
  // The drawn character goes up: the game keeps it on the ground.
  for (u32 i = 0; i < count; i++) worlds[i * 12 + 7] += seat_raise_;
  return true;
}

void SkeletonPose::SetSeatPose(const void* draw_model, u32 draw_model_size,
                                 const void* character, u32 character_size,
                                 const H3dModel* excluded, f32 forward_x,
                                 f32 forward_z, bool is_moving, f32 raise,
                                 f32 leg_spread, f32 ground_y) {
  auto& self = GetInstance();
  self.seat_ground_y_ = ground_y;
  if (fabsf(leg_spread - self.seat_spread_) > 0.001f) self.version_++;
  self.seat_spread_ = leg_spread;
  if (fabsf(raise - self.seat_raise_) > 0.01f) self.version_++;
  self.seat_raise_ = raise;
  if (fabsf(forward_x - self.seat_forward_[0]) > 0.001f ||
      fabsf(forward_z - self.seat_forward_[1]) > 0.001f ||
      is_moving != self.seat_moving_) {
    self.version_++;
  }
  self.seat_forward_[0] = forward_x;
  self.seat_forward_[1] = forward_z;
  self.seat_moving_ = is_moving;
  if (!self.has_seat_pose_) {
    self.has_seat_pose_ = true;
    self.seat_model_ = nullptr;
    self.seat_checked_count_ = 0;
    self.version_++;
  }
  self.seat_owner_[0] = draw_model;
  self.seat_owner_size_[0] = draw_model_size;
  self.seat_owner_[1] = character;
  self.seat_owner_size_[1] = character_size;
  self.seat_excluded_ = excluded;
}

void SkeletonPose::ClearSeatPose() {
  auto& self = GetInstance();
  if (!self.has_seat_pose_) return;
  self.has_seat_pose_ = false;
  self.seat_model_ = nullptr;
  self.seat_rest_height_ = -1.0f;
  self.seat_walk_height_ = -1.0f;
  self.version_++;
}

void SkeletonPose::Initialize() {
  // The hook also plays the animations of the Pokémon models of the overworld.
  mesh_draw_hook.Install(address::kMeshDrawCommand, MeshDrawHook);
}

// The game calls this function to write the draw commands of a mesh. Its third
// argument is the state of the skeleton of the model.
void SkeletonPose::MeshDrawHook(void* mesh, void* helper, void* state,
                                  void* extra) {
  auto& self = GetInstance();
  // The animation of a Pokémon model goes first: the changes of the editor come after.
  pokemon::ModelLoader::ApplyMotion(
      reinterpret_cast<const void*>(reinterpret_cast<uptr>(state) - kStateOffset));
  if (self.has_runtime_ || self.has_seat_pose_) {
    self.ApplyToModel(reinterpret_cast<const H3dModel*>(
        reinterpret_cast<uptr>(state) - kStateOffset));
  }
  mesh_draw_hook(mesh, helper, state, extra);
}

f32* SkeletonPose::GetWorldMatrices(const H3dModel* model, u32* count,
                                      const BoneParent** parents) {
  const u32 bones = GetBoneCount(model);
  if (bones == 0) return nullptr;
  const uptr base = reinterpret_cast<uptr>(model);
  const uptr parents_address =
      *reinterpret_cast<const uptr*>(base + kParentsOffset);
  const uptr worlds_address =
      *reinterpret_cast<const uptr*>(base + kWorldMatricesOffset);
  const u32 state_count = *reinterpret_cast<const u32*>(base + kBoneCountOffset);
  if (!IsReadable(worlds_address) || (parents_address & 1) != 0 ||
      !sys::Graphics::IsDataAddress(parents_address) || state_count < bones) {
    return nullptr;
  }
  *count = bones;
  *parents = reinterpret_cast<const BoneParent*>(parents_address);
  return reinterpret_cast<f32*>(worlds_address);
}

u32 SkeletonPose::GetBoneCount(const H3dModel* model) {
  const s32 count = core::GameFunction<s32(const H3dModel*)>::Call(
      address::kH3dModelGetBonesCount, model);
  return count > 0 && count <= static_cast<s32>(kMaxBones)
             ? static_cast<u32>(count)
             : 0;
}

const c8* SkeletonPose::GetBoneName(const H3dModel* model, u32 bone) {
  if (bone >= GetBoneCount(model)) return "";
  const c8* name = core::GameFunction<const c8*(const H3dModel*, s32)>::Call(
      address::kH3dModelGetBonesName, model, bone);
  if (name != nullptr &&
      sys::Graphics::IsDataAddress(reinterpret_cast<uptr>(name))) {
    return name;
  }
  return "";
}

// The hash of the names of all the bones: it tells the skeletons apart. The
// editor keeps it for each model that it saw. 0: the names are not readable.
u32 SkeletonPose::GetSkeleton(const H3dModel* model) {
  const u32 count = GetBoneCount(model);
  for (ModelInfo& info : models_) {
    if (info.model == model && info.bone_count == count) return info.skeleton;
  }
  u32 hash = 2166136261u;
  u32 readable_names = 0;
  for (u32 bone = 0; bone < count; bone++) {
    const c8* name = GetBoneName(model, bone);
    if (name[0] != '\0') readable_names++;
    hash = HashText(name, hash);
  }
  if (readable_names == 0) hash = 0;
  ModelInfo& slot = models_[next_model_];
  next_model_ = (next_model_ + 1) % kMaxModels;
  slot.model = model;
  slot.skeleton = hash;
  slot.bone_count = count;
  return hash;
}

void SkeletonPose::OnModelRemoved(const H3dModel* model) {
  auto& self = GetInstance();
  for (ModelInfo& info : self.models_) {
    if (info.model == model) info.model = nullptr;
  }
  for (Runtime& runtime : self.runtimes_) {
    if (runtime.model == model) runtime.Release();
  }
}

bool SkeletonPose::Runtime::Reserve(u32 bones) {
  if (capacity >= bones && original != nullptr) return true;
  std::free(original);
  std::free(edited);
  original = static_cast<f32*>(std::malloc(bones * 12 * sizeof(f32)));
  edited = static_cast<f32*>(std::malloc(bones * 12 * sizeof(f32)));
  if (original == nullptr || edited == nullptr) {
    std::free(original);
    std::free(edited);
    original = nullptr;
    edited = nullptr;
    capacity = 0;
    is_valid = false;
    return false;
  }
  capacity = bones;
  is_valid = false;
  return true;
}

void SkeletonPose::Runtime::Release() {
  std::free(original);
  std::free(edited);
  original = nullptr;
  edited = nullptr;
  capacity = 0;
  model = nullptr;
  is_valid = false;
}

// Gives the changes to the matrices of a model. The game draws a model many
// times in a frame (each mesh, each eye): the editor changes the matrices only
// when the game wrote new ones, or when the changes changed.
void SkeletonPose::ApplyToModel(const H3dModel* model) {
  const u32 count = GetBoneCount(model);
  if (count == 0 || count > kMaxRuntimeBones) return;
  const uptr base = reinterpret_cast<uptr>(model);
  const uptr parents_address =
      *reinterpret_cast<const uptr*>(base + kParentsOffset);
  const uptr worlds_address =
      *reinterpret_cast<const uptr*>(base + kWorldMatricesOffset);
  const u32 state_count = *reinterpret_cast<const u32*>(base + kBoneCountOffset);
  if (!IsReadable(worlds_address) || (parents_address & 1) != 0 ||
      !sys::Graphics::IsDataAddress(parents_address) || state_count < count) {
    return;
  }
  const BoneParent* parents = reinterpret_cast<const BoneParent*>(parents_address);
  f32* worlds = reinterpret_cast<f32*>(worlds_address);
  const u32 bytes = count * 12 * sizeof(f32);
  const bool is_seat_model = IsSeatModel(model, count);
  // The names of the bones can be unreadable: the pose does not need them.
  const u32 skeleton = GetSkeleton(model);
  if (skeleton == 0 && !is_seat_model) return;
  // A model that has no sit pose stays as the game made it.
  if (!is_seat_model && !has_runtime_) return;

  Runtime* runtime = nullptr;
  for (Runtime& entry : runtimes_) {
    if (entry.model == model) runtime = &entry;
  }
  if (runtime == nullptr) {
    runtime = &runtimes_[next_runtime_];
    next_runtime_ = (next_runtime_ + 1) % kMaxRuntimes;
    // The slot may still hold another model: its buffers are reused or replaced.
    runtime->Release();
    runtime->model = model;
  }
  if (!runtime->Reserve(count)) return;

  const bool is_unchanged =
      runtime->is_valid && runtime->bone_count == count &&
      runtime->skeleton == skeleton &&
      memcmp(worlds, runtime->edited, bytes) == 0;
  if (is_unchanged) {
    // The game wrote nothing new: the changes are on the matrices already.
    if (runtime->version == version_) return;
    // The changes changed: start again from the matrices of the game.
    memcpy(worlds, runtime->original, bytes);
  } else if (runtime->is_valid && runtime->bone_count == count &&
             runtime->skeleton == skeleton) {
    // The game wrote some bones only (a bone that does not move is not
    // written again): those bones are new, the others still hold the changes
    // of the editor and go back to the matrices of the game. Without this,
    // the lift of the sit pose adds up on them at each frame.
    // A bone that the game wrote again was computed from its parent as the
    // parent is now: from the changed parent. Its matrix in the game's own
    // terms is the matrix with the change of the parent taken out:
    // original = original(parent) * inverse(edited(parent)) * now.
    bool rewritten[kMaxRuntimeBones];
    for (u32 bone = 0; bone < count; bone++) {
      rewritten[bone] = memcmp(worlds + bone * 12, runtime->edited + bone * 12,
                               12 * sizeof(f32)) != 0;
    }
    for (u32 bone = 0; bone < count; bone++) {
      if (!rewritten[bone]) continue;
      f32* now = worlds + bone * 12;
      f32* original = runtime->original + bone * 12;
      const u32 parent = parents[bone];
      if (parent >= count || parent == bone || rewritten[parent]) {
        memcpy(original, now, 12 * sizeof(f32));
        continue;
      }
      f32 inverse[12];
      if (!Invert(runtime->edited + parent * 12, inverse)) {
        memcpy(original, now, 12 * sizeof(f32));
        continue;
      }
      f32 correction[12];
      Multiply(runtime->original + parent * 12, inverse, correction);
      Multiply(correction, now, original);
    }
    memcpy(worlds, runtime->original, bytes);
  } else {
    memcpy(runtime->original, worlds, bytes);
  }

  if (is_seat_model) ApplySeatPose(model, worlds, parents, count);

  memcpy(runtime->edited, worlds, bytes);
  runtime->is_valid = true;
  runtime->bone_count = count;
  runtime->skeleton = skeleton;
  runtime->version = version_;
  has_runtime_ = true;
}

} // namespace renderer
