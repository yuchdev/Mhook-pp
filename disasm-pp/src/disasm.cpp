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

#include <disasm-pp/disasm.hpp>

// C4324: vendored disasm.h pads an aligned struct; disasm is frozen, so the
// warning is silenced at this include site only (same as mhook.cpp).
#ifdef _MSC_VER
#    pragma warning(push)
#    pragma warning(disable : 4324)
#endif
#include <disasm/disasm.h>
#ifdef _MSC_VER
#    pragma warning(pop)
#endif

#include <cstring>

// windows.h (via disasm.h) defines min/max macros; calls below are written
// (std::min)(...) so the macro cannot expand.

#include <algorithm>
#include <array>

namespace disasmpp
{

namespace
{

static_assert(MAX_INSTRUCTION_LENGTH == 25, "disasm's maximum instruction length changed");
static_assert(MAX_OPERAND_COUNT == 3, "disasm's maximum operand count changed");

/// Scope guard pairing InitDisassembler with CloseDisassembler. This is the one
/// place disasm-pp uses RAII: disasm's public API is a C init/close lifecycle,
/// and the guard makes CloseDisassembler run on every return path of Decode,
/// including the early error returns. It is not a policy of wrapping disasm in
/// RAII generally.
class DisassemblerCloseGuard
{
public:
    explicit DisassemblerCloseGuard(DISASSEMBLER& disassembler) noexcept
        : _disassembler(disassembler)
    {
    }
    ~DisassemblerCloseGuard() { CloseDisassembler(&_disassembler); }

    DisassemblerCloseGuard(const DisassemblerCloseGuard&) = delete;
    DisassemblerCloseGuard& operator=(const DisassemblerCloseGuard&) = delete;

private:
    DISASSEMBLER& _disassembler;
};

/// Maps a disasm-pp Mode to disasm's ARCHITECTURE_TYPE; false for an unknown Mode.
bool toArchitecture(Mode mode, ARCHITECTURE_TYPE& architecture) noexcept
{
    switch (mode) {
        case Mode::X86:
            architecture = ARCH_X86;
            return true;
        case Mode::X64:
            architecture = ARCH_X64;
            return true;
    }
    return false;
}

/// Maps disasm's INSTRUCTION_TYPE to the categories disasm-pp surfaces.
Category toCategory(INSTRUCTION_TYPE type) noexcept
{
    switch (type) {
        case ITYPE_RET:
            return Category::Ret;
        case ITYPE_BRANCH:
            return Category::Branch;
        case ITYPE_BRANCHCC:
            return Category::ConditionalBranch;
        case ITYPE_CALL:
            return Category::Call;
        case ITYPE_CALLCC:
            return Category::ConditionalCall;
        case ITYPE_MOV:
            return Category::Mov;
        case ITYPE_LEA:
            return Category::Lea;
        case ITYPE_NOP:
            return Category::Nop;
        default:
            return Category::Other;
    }
}

}  // namespace

Expected<DecodedInstruction, DecodeError> Decode(std::span<const std::byte> code, Mode mode) noexcept
{
    if (code.empty()) {
        return Unexpected(DecodeError::BufferTooShort);
    }

    ARCHITECTURE_TYPE architecture = ARCH_UNKNOWN;
    if (!toArchitecture(mode, architecture)) {
        return Unexpected(DecodeError::UnsupportedMode);
    }

    // disasm takes no buffer length and may read up to MAX_INSTRUCTION_LENGTH
    // bytes, so decode from a zero-padded copy; never read past the span.
    std::array<U8, MAX_INSTRUCTION_LENGTH> buffer {};
    const std::size_t copied = (std::min)(code.size(), buffer.size());
    std::memcpy(buffer.data(), code.data(), copied);

    DISASSEMBLER disassembler;
    if (!InitDisassembler(&disassembler, architecture)) {
        return Unexpected(DecodeError::UnsupportedMode);
    }
    const DisassemblerCloseGuard close_guard(disassembler);

    // Same public entry point as mhook.cpp's DisassembleAndSkip. DISASM_DECODE
    // fills the operand data (OP_IPREL); DISASM_SUPPRESSERRORS keeps disasm
    // from printing anomalies to stdout; no text disassembly is requested.
    const auto virtual_address = static_cast<U64>(reinterpret_cast<std::uintptr_t>(code.data()));
    const INSTRUCTION* instruction =
        GetInstruction(&disassembler, virtual_address, buffer.data(), DISASM_DECODE | DISASM_SUPPRESSERRORS);
    if (!VALID_INSTRUCTION(instruction) || instruction->Length == 0) {
        return Unexpected(DecodeError::InvalidInstruction);
    }
    if (instruction->Length > code.size()) {
        return Unexpected(DecodeError::BufferTooShort);
    }

    DecodedInstruction result;
    result.length = instruction->Length;
    result.opcode_length = instruction->OpcodeLength;
    result.category = toCategory(instruction->Type);
    result.operand_count = instruction->OperandCount;
    result.operand_size = instruction->X86.OperandSize;
    result.is_relative = instruction->X86.Relative != 0;
    result.displacement = instruction->X86.Displacement;
    const U32 operand_count = (std::min<U32>)(instruction->OperandCount, MAX_OPERAND_COUNT);
    for (U32 i = 0; i < operand_count; ++i) {
        const INSTRUCTION_OPERAND& operand = instruction->Operands[i];
        if ((operand.Flags & OP_IPREL) != 0) {
            result.is_rip_relative = true;
            result.rip_relative_operand = i;
            result.rip_relative_operand_uses_rip = operand.Register == AMD64_REG_RIP;
            break;
        }
    }
    return result;
}

}  // namespace disasmpp
