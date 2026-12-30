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

#pragma once

#include "common.h"
#include "core/constant/archive_id.h"

namespace core {
/**
 * @brief Reads the files of the archives of the game, and gives memory of
 *        the heaps that exist for all the game.
 *
 * The heaps of the overworld do not exist in all the parts of the game (for
 * example in a battle). This class uses the resident heaps of the game,
 * and keeps a part of their memory free for the game: a failed allocation
 * of the game stops the game.
 *
 * @code
 * u32 size = 0;
 * u8* file = core::GameFile::Read(ArchiveId::kItemIcon, 4, true, &size);
 * // Use the file, then:
 * delete[] file;
 * @endcode
 */
class GameFile {
public:
  /**
   * @brief Reads a file of an archive into the memory of the plugin.
   * @param archive The archive.
   * @param file_id The file in the archive (the language of the game for an
   *        archive with languages).
   * @param compressed true for a file with LZ compression: the function
   *        gives the file after decompression.
   * @param out_size Receives the size of the file, or null.
   * @return The file (release it with delete[]), or null.
   */
  static u8* Read(ArchiveId archive, u32 file_id, bool compressed,
                  u32* out_size = nullptr);

  /**
   * @brief Reads a compressed file into linear memory that the game does not
   *        use, and gives it after decompression. The GPU can read it.
   *
   * The memory is not part of a heap of the game. The plugin keeps it and
   * uses it again after ReleaseLinear().
   *
   * @param archive The archive.
   * @param file_id The file in the archive.
   * @param out_size Receives the size of the file, or null.
   * @return The file, or null when the console has not enough free memory.
   */
  static u8* ReadLinear(ArchiveId archive, u32 file_id,
                        u32* out_size = nullptr);

  /**
   * @brief Copies bytes into linear memory of the same kind as ReadLinear().
   *        The GPU can read the copy.
   * @param bytes The bytes.
   * @param size The number of bytes.
   * @return The copy (release it with ReleaseLinear()), or null.
   */
  static u8* CopyLinear(const void* bytes, u32 size);

  /**
   * @brief Releases a file that ReadLinear() gave.
   * @param file The file, or another address.
   * @return true when the address was a file of ReadLinear().
   */
  static bool ReleaseLinear(const void* file);

  /**
   * @brief Gives memory for the GPU: new linear memory of the system, else
   *        a resident heap of the game. The memory stays: the plugin does
   *        not release it.
   * @param size The size in bytes.
   * @param alignment The alignment of the address.
   * @return The memory (an address in the linear memory), or null when no
   *         heap has enough free memory.
   */
  static void* AllocateDevice(u32 size, u32 alignment);

  /**
   * @brief Returns the size of the largest free block of a heap of the game.
   * @param heap_id The id of the heap: 0 for the system heap, 1 for the
   *        device heap.
   * @return The size in bytes, or 0 when the heap does not exist.
   */
  static u32 GetFreeHeapMemory(s32 heap_id);

  /// Returns the size of the largest free block of a heap of the game, in
  /// bytes (0 for a null heap).
  static u32 GetFreeMemory(void* heap);
};
} // namespace core
