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
 * @file data_folder.h
 * @brief The folder of the files of the product on the SD card.
 *
 * Each game has its own folder, sdmc:/gen6-studio/<title id>, and nothing is
 * shared between the games. The files of the plugin are in its folder `plugin`,
 * which Gen6 Studio does not write:
 * - The overlay: sdmc:/gen6-studio/<title id>/plugin
 * - The other products: sdmc:/gen6-studio/<title id>/plugin/<name of the product>
 *
 * The data folder holds the maps, the icons of the new types and items, the
 * textures, the layouts, the skeletons and the settings of the menu. The logs,
 * the names of the menus and the pack of the grass are in
 * sdmc:/gen6-studio/<title id>/plugin: all the products of a game share them.
 *
 * The Makefile gives the folder of the product (PRODUCT_SUBFOLDER).
 */

#pragma once

#include "common.h"
#include "core/game.h"
#include "system/native/file.h"

#ifndef PRODUCT_SUBFOLDER
/// The folder of the product in `plugin`: "" for the overlay, "/<name>" for
/// another product. The Makefile sets it.
#define PRODUCT_SUBFOLDER ""
#endif

/// A file that all the products of the game share:
/// GEN6_PLUGIN_PATH(u"logs/file.txt").
#define GEN6_PLUGIN_FOLDER GEN6_STUDIO_FOLDER u"/plugin"
#define GEN6_PLUGIN_PATH(name) GEN6_PLUGIN_FOLDER u"/" name
/// The data folder of the product.
#define GEN6_DATA_FOLDER GEN6_PLUGIN_FOLDER PRODUCT_SUBFOLDER
/// A file of the data folder: GEN6_DATA_PATH(u"file.bin").
#define GEN6_DATA_PATH(name) GEN6_DATA_FOLDER u"/" name
/// A file of the data folder, as a text of the menu:
/// GEN6_DATA_TEXT("file.bin").
#define GEN6_DATA_TEXT(name) GEN6_STUDIO_TEXT "/plugin" PRODUCT_SUBFOLDER "/" name

namespace core {

INLINE void MakeDataFolder() {
  sys::File::CreateDirectory(u"sdmc:/gen6-studio");
  sys::File::CreateDirectory(GEN6_STUDIO_FOLDER);
  sys::File::CreateDirectory(GEN6_PLUGIN_FOLDER);
  sys::File::CreateDirectory(GEN6_PLUGIN_PATH(u"logs"));
  sys::File::CreateDirectory(GEN6_DATA_FOLDER);
}

} // namespace core
