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
 * @file module.h
 * @brief The place in memory of a module that the game loads when it needs it.
 */

#pragma once

#include "core/types.h"

namespace core {

/**
 * @brief A module of the game: code and data that the game loads on demand.
 *
 * The game puts a module in the first free place of the module memory, so the
 * place depends on the modules that are already loaded. The addresses of the
 * plugin are the addresses of the usual place. When the game loads the module
 * somewhere else, `shift()` is the distance between the real place and the
 * usual place, and Real() gives the real address.
 *
 * The plugin finds the module by the name of the class of its process: the
 * type information of the table of the process holds the name. The class name
 * is the same in all the versions of the game, but the address is not.
 */
class Module {
public:
  static Module& Battle();
  static Module& Field();
  /// The module of the PC box screen.
  static Module& Box();

  /// Looks for the modules in the process that the game just loaded. Call it
  /// at each load of a process, before the hooks of the processes.
  static void OnProcessLoad(uptr vtable);

  /// Returns the module whose process has this table at the usual place, or
  /// nullptr when no module of the plugin has it.
  static Module* FindByUsualVtable(uptr usual_vtable);

  /// Returns true when the type information of the vtable has this class name.
  /// `size` is the size of the name with its end character.
  static bool HasClassName(uptr vtable, const char* name, u32 size);

  /// Returns true when the process can read `size` bytes at `address` and the
  /// address is in the memory of the modules.
  static bool CanRead(uptr address, u32 size);

  /// Returns true when this vtable is the one of the process of the module,
  /// and records the real place of the module.
  bool Locate(uptr vtable);

  /// Returns the real address of an address of the usual place (0 stays 0: the
  /// address is not known for this game).
  uptr Real(uptr usual) const { return usual == 0 ? 0 : usual + shift_; }
  /// Returns the real place minus the usual place (0 at the usual place).
  u32 shift() const { return shift_; }
  /// Returns the table of the process at the usual place.
  uptr usual_vtable() const { return usual_vtable_; }
  /// Returns the table of the process at the real place (0 until it loads).
  uptr real_vtable() const { return real_vtable_; }
  /// Returns the table of the process where the module is now. Compare the
  /// table of the current process with this one, not with the usual place.
  uptr process_vtable() const { return Real(usual_vtable_); }

private:
  Module(const char* class_name, u32 class_name_size, uptr usual_vtable)
      : class_name_(class_name),
        class_name_size_(class_name_size),
        usual_vtable_(usual_vtable) {}

  const char* class_name_;
  u32 class_name_size_;
  uptr usual_vtable_;
  uptr real_vtable_ = 0;
  u32 shift_ = 0;
};

} // namespace core
