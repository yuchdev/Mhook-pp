// Copyright (c) 2007-2008, Marton Anka, 2018 Yurii Cherkasov
//
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sub-license,
// and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
// IN THE SOFTWARE.

#pragma once

// disasm-pp: a C++20 calling surface over the vendored disasm C
// library (milestone 0004). Every byte of decoding happens inside disasm's
// own C code (unmodified except two milestone 0004 assert fixes); this header exposes none of disasm's own types,
// macros or headers.

#include <cstddef>
#include <cstdint>

#include <optional>
#include <span>

#include <disasm-pp/expected.hpp>

namespace disasmpp
{

/// @brief Instruction-set width to decode as.
enum class Mode
{
    X86,  ///< 32-bit x86 (disasm's ARCH_X86).
    X64,  ///< AMD64 / Intel 64 (disasm's ARCH_X64).
};

/// @brief Every way Decode() can fail.
enum class DecodeError
{
    BufferTooShort,  ///< Empty input, or the instruction is longer than the bytes supplied.
    /// disasm rejected the byte sequence (INSTRUCTION::ErrorOccurred or NULL). Decode
    /// pads a short span with zero bytes before decoding, so a truncated sequence
    /// whose zero-padded form is invalid (for example a lone 0F 38 escape) reports
    /// InvalidInstruction rather than BufferTooShort.
    InvalidInstruction,
    UnsupportedMode,  ///< The Mode value is unknown, or disasm could not initialise for it.
};

/// @brief Coarse instruction category, mapped one-to-one from disasm's
///        INSTRUCTION::Type for the types mhook's hook placement inspects;
///        every other type maps to Other.
enum class Category
{
    Other,  ///< Any ITYPE_* not listed below.
    Ret,  ///< ITYPE_RET
    Branch,  ///< ITYPE_BRANCH (unconditional jump)
    ConditionalBranch,  ///< ITYPE_BRANCHCC
    Call,  ///< ITYPE_CALL
    ConditionalCall,  ///< ITYPE_CALLCC
    Mov,  ///< ITYPE_MOV
    Lea,  ///< ITYPE_LEA
    Nop,  ///< ITYPE_NOP
};

/**
 * @brief Summary of one decoded instruction. Every field is copied from a
 *        field disasm's INSTRUCTION (including its X86 member) and INSTRUCTION_OPERAND
 *        already populates; disasm-pp computes none of them itself.
 */
struct DecodedInstruction
{
    /// Total length in bytes, prefixes and operands included (INSTRUCTION::Length).
    std::size_t length = 0;
    /// Opcode bytes only, excluding prefixes and operands (INSTRUCTION::OpcodeLength).
    std::uint32_t opcode_length = 0;
    /// Category mapped from INSTRUCTION::Type.
    Category category = Category::Other;
    /// Number of operands (INSTRUCTION::OperandCount, at most 3).
    std::uint32_t operand_count = 0;
    /// Operand size in bytes (INSTRUCTION::X86.OperandSize).
    std::uint32_t operand_size = 0;
    /// INSTRUCTION::X86.Relative: the instruction addresses relative to the IP.
    bool is_relative = false;
    /// INSTRUCTION::X86.Displacement (0 when the instruction has none).
    std::int64_t displacement = 0;
    /// True when any operand carries disasm's OP_IPREL flag, i.e. it is
    /// addressed relative to the instruction pointer. disasm sets OP_IPREL both
    /// for x64 `[rip+disp32]` memory operands and for the target of every
    /// relative branch/call (`jmp rel32`, `call rel32`, `jz rel8`, ...) in x86
    /// and x64 mode alike. mhook's FixupIPRelativeAddressing acts on this flag
    /// only for non-branch instructions (category Other/Mov/Lea/Nop); it stops
    /// at branches, calls and returns before looking at it.
    bool is_rip_relative = false;
    /// Index of the first operand with OP_IPREL, if any.
    /// x86 encodes at most one ModRM memory operand per instruction, so at most
    /// one operand can be IP-relative.
    std::optional<std::uint32_t> rip_relative_operand;
    /// True when that operand's register is RIP
    /// (INSTRUCTION_OPERAND::Register == AMD64_REG_RIP). disasm reports RIP for
    /// 64-bit-operand `[rip+disp32]` forms and x64 `jmp rel32`, but not for
    /// every IP-relative operand (a 32-bit-operand `cmp dword [rip+8], 0`
    /// reports false), which is why mhook checks it only in its MOV/LEA path.
    bool rip_relative_operand_uses_rip = false;
};

/**
 * @brief Decodes exactly one instruction starting at code[0], using disasm's
 *        C decoder.
 *
 * Reads at most min(code.size(), 15) bytes of @p code (15 is the x86
 * architectural instruction-length limit) and never reads past the end of the
 * span: the bytes are copied into a zero-padded local buffer, which disasm then
 * decodes. An instruction that runs past the end of a span shorter than 15
 * bytes is reported as BufferTooShort; one that needs more than 15 bytes is
 * InvalidInstruction. The cap also keeps disasm away from an always-on
 * assert() that aborts the process on long prefix runs.
 *
 * Addresses disasm derives (branch targets) are computed relative to
 * code.data(), as if the bytes were executing in place.
 *
 * Reentrant and thread-safe: every call uses its own disasm state on the
 * stack, and disasm's opcode tables are read-only. Never throws and never
 * writes to stdout (DISASM_SUPPRESSERRORS).
 *
 * @param code Bytes to decode; only the first instruction is decoded.
 * @param mode Instruction-set width to decode as.
 * @return The decoded instruction, or the DecodeError explaining why there is none.
 */
[[nodiscard]] Expected<DecodedInstruction, DecodeError> Decode(std::span<const std::byte> code, Mode mode) noexcept;

}  // namespace disasmpp
