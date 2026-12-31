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
 * - MEMORY_SCOPE() makes a read-only zone (the code of a CRO) writable.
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

/// A zone of memory with one permission, as the system gives it.
struct MemoryZone {
  u32 base;
  u32 size;
  u32 permission;
};

class MemoryManager {
  MAKE_SINGLETON(MemoryManager);

public:
  /**
   * @brief Makes the zone of an address writable.
   *
   * The program of the game, below the first module, is writable already: the
   * plugin loader does this when the game starts. But the system continues to
   * show it as read-only. If the plugin changes its permission and restores
   * what the system shows, the program becomes read-only for real. Thus this
   * function never changes it.
   *
   * @param address An address in the zone.
   * @param before Receives the zone as it was before the change.
   * @return true when the zone changed. false when it was writable already, or
   *         when the system refuses the change.
   */
  static bool Unprotect(u32 address, MemoryZone* before) {
    if (address < kFirstModuleAddress) return false;
    MemInfo info;
    PageInfo page;
    if (R_FAILED(svcQueryMemory(&info, &page, address))) return false;
    if ((info.perm & MEMPERM_WRITE) != 0) return false;
    *before = {info.base_addr, info.size, info.perm};
    return SetPermission(*before,
                         MEMPERM_READ | MEMPERM_EXECUTE | MEMPERM_WRITE);
  }

  /**
   * @brief Gives a zone the permission that it had before Unprotect().
   *
   * The zone stays executable, also when the system did not show this
   * permission. The code of a module must run after the change. A console
   * stops the game if it cannot, but the emulator does not examine this.
   */
  static void Restore(const MemoryZone& before) {
    SetPermission(before, before.permission | MEMPERM_EXECUTE);
  }

private:
  static bool SetPermission(const MemoryZone& zone, u32 permission) {
    u32 process_id;
    if (R_FAILED(svcGetProcessId(&process_id, CUR_PROCESS_HANDLE))) {
      return false;
    }

    Handle process;
    if (R_FAILED(svcOpenProcess(&process, process_id))) return false;

    const Result result =
        svcControlProcessMemory(process, zone.base, 0, zone.size,
                                MemOp(MEMOP_PROT), MemPerm(permission));

    svcCloseHandle(process);
    return R_SUCCEEDED(result);
  }
};

/**
 * @brief Makes a memory zone writable until the object is destroyed.
 *
 * The object restores only what it changed: the same pages, with the same
 * permission. Thus one object can be in the block of another one. The system
 * joins the zones that are side by side and have the same permission. For this
 * reason, do not read the size of the zone again to restore it.
 *
 * Use the macro MEMORY_SCOPE() instead of this class.
 */
class MemoryRange {
public:
  /// `size` is not used: the system changes the full zone of `address`.
  MemoryRange(u32 address, u32 size)
      : before_(), is_changed_(MemoryManager::Unprotect(address, &before_)) {}

  ~MemoryRange() {
    if (is_changed_) MemoryManager::Restore(before_);
  }

  MemoryRange(const MemoryRange&) = delete;
  MemoryRange& operator=(const MemoryRange&) = delete;

private:
  MemoryZone before_;
  bool is_changed_;
};

template <typename T>
INLINE T Read(u32 address) {
  return *reinterpret_cast<volatile T*>(address);
}

template <typename T>
INLINE void Write(u32 address, T value) {
  *reinterpret_cast<volatile T*>(address) = value;
}

/// Writes a value in a zone that can be read-only.
template <typename T>
INLINE void SafeWrite(u32 address, T value) {
  const MemoryRange writable(address, sizeof(T));
  *reinterpret_cast<volatile T*>(address) = value;
}

/// Reads a value in a protected zone.
template <typename T>
INLINE T SafeRead(u32 address) {
  const MemoryRange readable(address, sizeof(T));
  return *reinterpret_cast<volatile T*>(address);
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

using MemoryManager = core::MemoryManager;
using MemoryRange = core::MemoryRange;

#define CONCAT_IMPL(x, y) x##y
#define CONCAT(x, y) CONCAT_IMPL(x, y)
/**
 * @brief Makes a memory zone writable until the end of the current block.
 *
 * @code
 * void PatchLoad() {
 *   MEMORY_SCOPE(sys::address::kMemoryRegionCro, 0xF1000);
 *   ARM_NOP(address::kSomeInstruction);
 * } // The zone is read-only again here.
 * @endcode
 */
#define MEMORY_SCOPE(addr, size) ::core::MemoryRange CONCAT(mem_scope_, __COUNTER__)(addr, size)

/// @name Write a value at an address
/// @{
#define WRITE64(address, value) *(vu64*)(address) = (value)
#define WRITE32(address, value) *(vu32*)(address) = (value)
#define WRITE16(address, value) *(vu16*)(address) = (value)
#define WRITE8(address, value)  *(vu8*)(address)  = (value)
#define WRITEF(address, value)  *(vf32*)(address) = (value)
#define WRITEB(address, value)  *(volatile bool*)(address) = (value)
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

/// @name Write a value in a read-only zone
/// @{
#define SAFE_WRITE64(address, value) ::core::SafeWrite<u64>(address, value)
#define SAFE_WRITE32(address, value) ::core::SafeWrite<u32>(address, value)
#define SAFE_WRITE16(address, value) ::core::SafeWrite<u16>(address, value)
#define SAFE_WRITE8(address, value)  ::core::SafeWrite<u8>(address, value)
#define SAFE_WRITEF(address, value)  ::core::SafeWrite<f32>(address, value)
#define SAFE_WRITEB(address, value)  ::core::SafeWrite<bool>(address, value)
/// @}

/// @name Read a value in a protected zone
/// @{
#define SAFE_READ64(address, result) do { (result) = ::core::SafeRead<u64>(address); } while(0)
#define SAFE_READ32(address, result) do { (result) = ::core::SafeRead<u32>(address); } while(0)
#define SAFE_READ16(address, result) do { (result) = ::core::SafeRead<u16>(address); } while(0)
#define SAFE_READ8(address, result)  do { (result) = ::core::SafeRead<u8>(address); } while(0)
#define SAFE_READF(address, result)  do { (result) = ::core::SafeRead<f32>(address); } while(0)
#define SAFE_READB(address, result)  do { (result) = ::core::SafeRead<bool>(address); } while(0)
/// @}

/// @name Replace instructions of the game code
/// @{
#define ARM_NOP(address)         ::core::ArmNop(address)
#define ARM_RETURN_TRUE(address) ::core::ArmReturnTrue(address)
#define SAFE_ARM_NOP(address)    ::core::SafeWrite<u32>(address, ::core::arm::kNop)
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
