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
 * @file
 * @brief Takes the pointer of the objects that the game creates once.
 *
 * The declarations are in core/game_roots.h.
 */

#include "core/game_roots.h"

#include "core/hook.h"
#include "system/address.h"

namespace core {

namespace {
uptr game_manager = 0;

Hook<uptr(uptr, uptr, uptr)> create_game_manager_hook;

// The constructor of the GameManager.
uptr CreateGameManagerHook(uptr manager, uptr p0, uptr p1) {
  game_manager = manager;
  return create_game_manager_hook(manager, p0, p1);
}
} // namespace

void InstallRootHooks() {
  create_game_manager_hook.Install(sys::address::kCreateGameManager,
                                   CreateGameManagerHook);
}

uptr GetGameManagerAddress() { return game_manager; }

} // namespace core
