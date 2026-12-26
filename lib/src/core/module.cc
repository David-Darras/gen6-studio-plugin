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

#include "core/module.h"

#include <3ds.h>
#include <cstring>

#include "battle/address.h"
#include "overworld/address.h"
#include "savedata/address.h"
#include "ui/log.h"

namespace core {
namespace {

constexpr char kBattleClassName[] = "N3btl14BattleMainProcE";
constexpr char kFieldClassName[] = "N5field12FieldmapProcE";
constexpr char kBoxClassName[] = "N3app3box4ProcE";

/// The modules of the game are in this part of the memory.
constexpr uptr kModuleMemoryStart = 0x00600000;
constexpr uptr kModuleMemoryEnd = 0x00900000;

} // namespace

Module& Module::Battle() {
  static Module module(kBattleClassName, sizeof(kBattleClassName),
                       battle::address::kVtable);
  return module;
}

Module& Module::Field() {
  static Module module(kFieldClassName, sizeof(kFieldClassName),
                       overworld::address::kVtable);
  return module;
}

Module& Module::Box() {
  static Module module(kBoxClassName, sizeof(kBoxClassName),
                       savedata::address::kBoxScreenVtable);
  return module;
}

void Module::OnProcessLoad(uptr vtable) {
  if (vtable == 0) return;
  if (Battle().Locate(vtable)) return;
  if (Field().Locate(vtable)) return;
  Box().Locate(vtable);
}

Module* Module::FindByUsualVtable(uptr usual_vtable) {
  if (usual_vtable == 0) return nullptr;
  if (Battle().usual_vtable_ == usual_vtable) return &Battle();
  if (Field().usual_vtable_ == usual_vtable) return &Field();
  if (Box().usual_vtable_ == usual_vtable) return &Box();
  return nullptr;
}

bool Module::CanRead(uptr address, u32 size) {
  if (address < kModuleMemoryStart || address + size > kModuleMemoryEnd) {
    return false;
  }
  MemInfo info;
  PageInfo page;
  if (R_FAILED(svcQueryMemory(&info, &page, address))) return false;
  if ((info.perm & MEMPERM_READ) == 0) return false;
  return address + size <= info.base_addr + info.size;
}

bool Module::HasClassName(uptr vtable, const char* name, u32 size) {
  // The type information is just before the first function of the vtable.
  if ((vtable & 3) != 0 || !CanRead(vtable - 4, 4)) return false;
  const uptr type_info = *reinterpret_cast<const u32*>(vtable - 4);
  if ((type_info & 3) != 0 || !CanRead(type_info, 8)) return false;
  const uptr text = *reinterpret_cast<const u32*>(type_info + 4);
  if (!CanRead(text, size)) return false;
  return memcmp(reinterpret_cast<const char*>(text), name, size) == 0;
}

bool Module::Locate(uptr vtable) {
  if (vtable == 0) return false;

  bool is_module = HasClassName(vtable, class_name_, class_name_size_);
  if (!is_module && vtable == usual_vtable_) {
    // The type information is not readable: trust the usual place.
    is_module = !CanRead(vtable - 4, 4);
  }
  if (!is_module) return false;

  const u32 shift = vtable - usual_vtable_;
  if (shift != shift_) {
    ui::Log::Print(u"module: process table at %08X (usual %08X)", vtable,
                   usual_vtable_);
  }
  shift_ = shift;
  real_vtable_ = vtable;
  return true;
}

} // namespace core
