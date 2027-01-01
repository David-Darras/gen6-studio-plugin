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
 * @file memory.h
 * @brief Reads and writes the memory of the game.
 *
 * - READ32(), WRITE32()... read and write a value at an address.
 * - ARM_NOP(), ARM_RET()... replace an instruction of the game code.
 * - core::Store() and core::CopyToGame() change a table of a module.
 *
 * The code and the read-only data of a module (CRO) are written through a
 * second view of their memory. The permissions of the module never change: a
 * console stops the game when it unloads a module whose permissions changed.
 *
 * @see docs/concepts/hooks-and-addresses.md
 */

#pragma once

#include <3ds.h>
#include "core/arm.h"
#include "core/types.h"
#include "core/singleton.h"
#include "core/game.h"

extern "C" s32 svcInvalidateEntireInstructionCache();

namespace core {

/// The first address of the modules (CRO) that the game loads when it needs
/// them. The program of the game is below it.
constexpr uptr kFirstModuleAddress =
    GAME_ADDRESS(0x006A9000, 0x006A9000, 0x006F3000, 0x006F3000);

/// The end of the area of the modules.
constexpr uptr kModuleAreaEnd = 0x01000000;

/**
 * @brief Copies bytes in the memory of the game.
 *
 * Use it for all the memory that can be in a module: a page that is not
 * writable is written through a second view of it.
 */
void CopyToGame(uptr address, const void* data, u32 size);

/// Changes a value of the game, also in the read-only data of a module.
template <typename T>
INLINE void Store(T& destination, const T& value) {
  CopyToGame(reinterpret_cast<uptr>(&destination), &value, sizeof(T));
}

template <typename T>
INLINE T Read(u32 address) {
  return *reinterpret_cast<volatile T*>(address);
}

template <typename T>
INLINE void Write(u32 address, T value) {
  if (address >= kFirstModuleAddress && address < kModuleAreaEnd) {
    CopyToGame(address, &value, sizeof(T));
  } else {
    *reinterpret_cast<volatile T*>(address) = value;
  }
}

INLINE void ArmNop(u32 address) {
  Write<u32>(address, arm::kNop);
}

/// Replaces the ARM instruction at `address` with "return" (bx lr).
INLINE void ArmReturn(u32 address) {
  Write<u32>(address, arm::kReturn);
}

/// Replaces two ARM instructions with "return true".
INLINE void ArmReturnTrue(u32 address) {
  Write<u32>(address, arm::Mov(0, 1));
  Write<u32>(address + 4, arm::kReturn);
}

/// Removes the condition of the ARM instruction at `address`: the
/// instruction always runs.
INLINE void ArmNoCond(u32 address) {
  Write<u32>(address, (Read<u32>(address) & 0x0FFFFFFF) | 0xE0000000);
}

} // namespace core

/// @name Write a value at an address
/// @{
#define WRITE64(address, value) ::core::Write<u64>((u32)(address), value)
#define WRITE32(address, value) ::core::Write<u32>((u32)(address), value)
#define WRITE16(address, value) ::core::Write<u16>((u32)(address), value)
#define WRITE8(address, value)  ::core::Write<u8>((u32)(address), value)
#define WRITEF(address, value)  ::core::Write<f32>((u32)(address), value)
#define WRITEB(address, value)  ::core::Write<bool>((u32)(address), value)
/// @}

/// @name Read a value at an address
/// @{
#define READ(type, address)     *(type*)(address)
#define READ64(address)         *(vu64*)(address)
#define READ32(address)         *(vu32*)(address)
#define READ16(address)         *(vu16*)(address)
#define READ8(address)          *(vu8*)(address)
#define READF(address)          *(vf32*)(address)
#define READB(address)          *(volatile bool*)(address)
/// @}

/// @name Replace instructions of the game code
/// @{
#define ARM_NOP(address)         ::core::ArmNop(address)
#define ARM_RETURN_TRUE(address) ::core::ArmReturnTrue(address)
#define ARM_RET(address)         ::core::ArmReturn(address)
#define ARM_NO_COND(address)     ::core::ArmNoCond(address)
#define ARM_MOV(address, rd, value) \
  ::core::Write<u32>(address, ::core::arm::Mov(rd, value))
#define ARM_CMP(address, rn, value) \
  ::core::Write<u32>(address, ::core::arm::Cmp(rn, value))
#define ARM_CMP_REG(address, rn, rm) \
  ::core::Write<u32>(address, ::core::arm::CmpRegister(rn, rm))
#define ARM_CMN(address, rn, value) \
  ::core::Write<u32>(address, ::core::arm::Cmn(rn, value))
/// "beq": see core::arm::B() for `words`.
#define ARM_BEQ(address, words)                                     \
  ::core::Write<u32>(address, ::core::arm::WithCondition(           \
                                  ::core::arm::kEqual,              \
                                  ::core::arm::B(words)))
/// @}
