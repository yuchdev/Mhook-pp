#include <cstddef>
#include <cstdint>

#include <algorithm>
#include <array>
#include <random>
#include <span>

#include <disasm-pp/disasm.hpp>
#include <gtest/gtest.h>

// Decode-correctness battery for disasmpp::Decode (milestone 0004, story
// 03.0). disasm itself has no test target, so this is the roadmap's only
// regression gate for its decoder, exercised end to end through the wrapper.
//
// Provenance: each expected length and the instruction it names was
// hand-verified with an independent disassembler. The bytes were emitted with
// MASM (ml.exe for x86, ml64.exe for x64; MSVC 14.44.35207) as `db` data in a
// .code section and disassembled with `dumpbin /disasm` from the same
// toolset. The dumpbin line is quoted above each case as "dumpbin:"; the
// length is the distance to the next instruction's offset in that listing.
// dumpbin prints RIP-relative operands as absolute addresses (next
// instruction + disp32), which is how they are recognised below.
//
// Expectations about disasm's own flags (OP_IPREL, the operand index, the RIP
// register) come from disasm's documented INSTRUCTION fields and were checked
// against disasm's output with mhook.cpp's flag set (status.md, story 02.0).

namespace disasmpp
{
namespace
{

template<std::size_t N>
std::span<const std::byte> asBytes(const std::array<std::uint8_t, N>& raw)
{
    return std::as_bytes(std::span<const std::uint8_t>(raw));
}

// (a) Single-byte x86 NOP.
// dumpbin (ml, x86): "00000000: 90  nop" -> next instruction at 00000001, 1 byte.
TEST(DecodeBattery, X86Nop)
{
    static constexpr std::array<std::uint8_t, 1> kBytes = {0x90};
    const auto result = Decode(asBytes(kBytes), Mode::X86);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 1u);
    EXPECT_EQ(result->category, Category::Nop);
    EXPECT_FALSE(result->is_rip_relative);
}

// (b) Short, unambiguous x86 instruction.
// dumpbin (ml, x86): "00000001: B8 01 00 00 00  mov eax,1" -> next at 00000006, 5 bytes
// (opcode B8 + imm32).
TEST(DecodeBattery, X86MovEaxImmediate)
{
    static constexpr std::array<std::uint8_t, 5> kBytes = {0xB8, 0x01, 0x00, 0x00, 0x00};
    const auto result = Decode(asBytes(kBytes), Mode::X86);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 5u);
    EXPECT_EQ(result->opcode_length, 1u);
    EXPECT_EQ(result->category, Category::Mov);
    EXPECT_EQ(result->operand_count, 2u);
    EXPECT_EQ(result->operand_size, 4u);
    EXPECT_FALSE(result->is_rip_relative);
}

// (c) x64 RIP-relative load, the case mhook's fixupIpRelativeAddressing (milestone 0005)
// depends on.
// dumpbin (ml64): "0000000000000000: 48 8B 05 00 00 00 00  mov rax,qword ptr
// [0000000000000007h]" -> next at ...07, 7 bytes; the absolute operand equals the
// next instruction's address + disp32 (0), i.e. [rip+0].
TEST(DecodeBattery, X64MovRaxRipRelative)
{
    static constexpr std::array<std::uint8_t, 7> kBytes = {0x48, 0x8B, 0x05, 0x00, 0x00, 0x00, 0x00};
    const auto result = Decode(asBytes(kBytes), Mode::X64);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 7u);
    EXPECT_EQ(result->category, Category::Mov);
    EXPECT_EQ(result->operand_size, 8u);
    EXPECT_TRUE(result->is_relative);
    EXPECT_TRUE(result->is_rip_relative);
    ASSERT_TRUE(result->rip_relative_operand.has_value());
    EXPECT_EQ(*result->rip_relative_operand, 1u);  // the memory source operand
    EXPECT_TRUE(result->rip_relative_operand_uses_rip);
    EXPECT_EQ(result->displacement, 0);
}

// (d) Prefixed instruction: operand-size override shortens the immediate.
// dumpbin (ml, x86): "00000006: 66 B8 01 00  mov ax,1" -> next at 0000000A, 4 bytes
// (prefix 66 + opcode B8 + imm16).
TEST(DecodeBattery, X86MovAxImmediateWithOperandSizePrefix)
{
    static constexpr std::array<std::uint8_t, 4> kBytes = {0x66, 0xB8, 0x01, 0x00};
    const auto result = Decode(asBytes(kBytes), Mode::X86);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 4u);
    EXPECT_EQ(result->opcode_length, 1u);
    EXPECT_EQ(result->operand_size, 2u);
    EXPECT_FALSE(result->is_rip_relative);
}

// (e) x64 RIP-relative LEA with a non-zero displacement.
// dumpbin (ml64): "0000000000000007: 48 8D 0D 10 00 00 00  lea rcx,[000000000000001Eh]"
// -> next at ...0E, 7 bytes; 0x1E = 0x0E + disp32 0x10.
TEST(DecodeBattery, X64LeaRcxRipRelativeDisplacement)
{
    static constexpr std::array<std::uint8_t, 7> kBytes = {0x48, 0x8D, 0x0D, 0x10, 0x00, 0x00, 0x00};
    const auto result = Decode(asBytes(kBytes), Mode::X64);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 7u);
    EXPECT_EQ(result->category, Category::Lea);
    EXPECT_TRUE(result->is_rip_relative);
    ASSERT_TRUE(result->rip_relative_operand.has_value());
    EXPECT_EQ(*result->rip_relative_operand, 1u);
    EXPECT_EQ(result->displacement, 0x10);
}

// (f) x64 RIP-relative destination operand with a 32-bit operand size.
// dumpbin (ml64): "000000000000000E: 83 3D 08 00 00 00 00  cmp dword ptr
// [000000000000001Dh],0" -> next at ...15, 7 bytes; 0x1D = 0x15 + disp32 8.
// disasm flags operand 0 OP_IPREL but does not report AMD64_REG_RIP as its
// register for this 32-bit-operand form (see disasm.hpp).
TEST(DecodeBattery, X64CmpRipRelativeDestination)
{
    static constexpr std::array<std::uint8_t, 7> kBytes = {0x83, 0x3D, 0x08, 0x00, 0x00, 0x00, 0x00};
    const auto result = Decode(asBytes(kBytes), Mode::X64);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 7u);
    EXPECT_EQ(result->category, Category::Other);
    EXPECT_TRUE(result->is_rip_relative);
    ASSERT_TRUE(result->rip_relative_operand.has_value());
    EXPECT_EQ(*result->rip_relative_operand, 0u);
    EXPECT_FALSE(result->rip_relative_operand_uses_rip);
    EXPECT_EQ(result->displacement, 8);
}

// (g) Branch, call and return categories (mhook's early-exit set). disasm
// marks relative branch/call targets OP_IPREL in both modes.
// dumpbin (ml64): "0000000000000015: E9 10 00 00 00  jmp 000000000000002A" -> 5 bytes.
// dumpbin (ml, x86): "0000000A: E8 00 00 00 00  call 0000000F" -> 5 bytes.
// dumpbin (ml, x86): "0000000F: 74 05  je 00000016" -> 2 bytes (je == jz).
// dumpbin (ml64): "000000000000001A: C3  ret" -> 1 byte.
TEST(DecodeBattery, ControlFlowCategories)
{
    static constexpr std::array<std::uint8_t, 5> kJmp = {0xE9, 0x10, 0x00, 0x00, 0x00};
    static constexpr std::array<std::uint8_t, 5> kCall = {0xE8, 0x00, 0x00, 0x00, 0x00};
    static constexpr std::array<std::uint8_t, 2> kJz = {0x74, 0x05};
    static constexpr std::array<std::uint8_t, 1> kRet = {0xC3};

    const auto jmp = Decode(asBytes(kJmp), Mode::X64);
    ASSERT_TRUE(jmp.has_value());
    EXPECT_EQ(jmp->length, 5u);
    EXPECT_EQ(jmp->category, Category::Branch);
    EXPECT_TRUE(jmp->is_rip_relative);

    const auto call = Decode(asBytes(kCall), Mode::X86);
    ASSERT_TRUE(call.has_value());
    EXPECT_EQ(call->length, 5u);
    EXPECT_EQ(call->category, Category::Call);
    EXPECT_TRUE(call->is_rip_relative);

    const auto jz = Decode(asBytes(kJz), Mode::X86);
    ASSERT_TRUE(jz.has_value());
    EXPECT_EQ(jz->length, 2u);
    EXPECT_EQ(jz->category, Category::ConditionalBranch);
    EXPECT_EQ(jz->displacement, 5);

    const auto ret = Decode(asBytes(kRet), Mode::X64);
    ASSERT_TRUE(ret.has_value());
    EXPECT_EQ(ret->length, 1u);
    EXPECT_EQ(ret->category, Category::Ret);
    EXPECT_FALSE(ret->is_rip_relative);
}

// (h) A typical x64 prologue, which is what mhook decodes in practice.
// dumpbin (ml64): "000000000000001B: 55  push rbp" -> 1 byte;
// "000000000000001C: 48 83 EC 28  sub rsp,28h" -> 4 bytes (end of .text at 0x20).
TEST(DecodeBattery, X64Prologue)
{
    static constexpr std::array<std::uint8_t, 5> kBytes = {0x55, 0x48, 0x83, 0xEC, 0x28};
    const auto push = Decode(asBytes(kBytes), Mode::X64);
    ASSERT_TRUE(push.has_value());
    EXPECT_EQ(push->length, 1u);

    const auto sub = Decode(asBytes(kBytes).subspan(push->length), Mode::X64);
    ASSERT_TRUE(sub.has_value());
    EXPECT_EQ(sub->length, 4u);
    EXPECT_EQ(sub->operand_size, 8u);
    EXPECT_FALSE(sub->is_rip_relative);
}

// (i) x86 UD2 is a valid, defined instruction.
// dumpbin (ml, x86): "00000011: 0F 0B  ud2" -> 2 bytes (two-byte opcode).
TEST(DecodeBattery, X86Ud2)
{
    static constexpr std::array<std::uint8_t, 2> kBytes = {0x0F, 0x0B};
    const auto result = Decode(asBytes(kBytes), Mode::X86);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 2u);
    EXPECT_EQ(result->opcode_length, 2u);
}

// ---- Error paths (no reference disassembler needed: wrapper contract) ----

TEST(DecodeBattery, EmptyInputIsBufferTooShort)
{
    const auto result = Decode({}, Mode::X86);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DecodeError::BufferTooShort);
}

// The first two bytes of case (b): dumpbin shows that instruction needs 5.
TEST(DecodeBattery, TruncatedInstructionIsBufferTooShort)
{
    static constexpr std::array<std::uint8_t, 2> kBytes = {0xB8, 0x01};
    const auto result = Decode(asBytes(kBytes), Mode::X86);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DecodeError::BufferTooShort);
}

// The first four bytes of case (c): dumpbin shows that instruction needs 7.
TEST(DecodeBattery, TruncatedRipRelativeIsBufferTooShort)
{
    static constexpr std::array<std::uint8_t, 4> kBytes = {0x48, 0x8B, 0x05, 0x00};
    const auto result = Decode(asBytes(kBytes), Mode::X64);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DecodeError::BufferTooShort);
}

// 06 is `push es`, valid in x86 but undefined in 64-bit mode (Intel SDM Vol. 2,
// opcode map: "i64" - invalid in 64-bit mode). MASM rejects it in ml64, so the
// SDM is the reference here.
TEST(DecodeBattery, X64InvalidOpcodeIsInvalidInstruction)
{
    static constexpr std::array<std::uint8_t, 1> kBytes = {0x06};
    const auto result = Decode(asBytes(kBytes), Mode::X64);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DecodeError::InvalidInstruction);
}

TEST(DecodeBattery, UnknownModeIsUnsupportedMode)
{
    static constexpr std::array<std::uint8_t, 1> kBytes = {0x90};
    const auto result = Decode(asBytes(kBytes), static_cast<Mode>(99));
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DecodeError::UnsupportedMode);
}

// Decode must never read past the span: a 1-byte span over a buffer whose
// next bytes would extend the instruction still decodes only that byte's
// instruction or reports BufferTooShort (here: B8 alone needs 4 more bytes).
TEST(DecodeBattery, NeverReadsPastTheSpan)
{
    static constexpr std::array<std::uint8_t, 5> kBytes = {0xB8, 0x01, 0x00, 0x00, 0x00};
    const auto result = Decode(asBytes(kBytes).first(1), Mode::X86);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), DecodeError::BufferTooShort);
}

// Robustness sweep (no reference values): every one-byte opcode and every
// 0F-escaped two-byte opcode, followed by ModRM 05 (RIP/disp32 form) and zero
// bytes, in both modes. Decode must return (value or error) without crashing
// and without tripping one of disasm's always-on asserts. A success must report
// a length within the 15-byte x86 limit.
TEST(DecodeBattery, OpcodeSweepNeverCrashes)
{
    for (const Mode mode : {Mode::X86, Mode::X64}) {
        for (int escape = 0; escape < 2; ++escape) {
            for (int opcode = 0; opcode < 256; ++opcode) {
                std::array<std::uint8_t, 16> bytes {};
                std::size_t at = 0;
                if (escape != 0) {
                    bytes[at++] = 0x0F;
                }
                bytes[at++] = static_cast<std::uint8_t>(opcode);
                bytes[at] = 0x05;
                const auto result = Decode(asBytes(bytes), mode);
                if (result.has_value()) {
                    EXPECT_GE(result->length, 1u);
                    EXPECT_LE(result->length, 15u)
                        << "mode " << static_cast<int>(mode) << " escape " << escape << " opcode " << opcode;
                }
            }
        }
    }
}

// Longest legal form: three CS overrides on `mov qword [rsp+disp32], imm32`.
// dumpbin (ml64): "0000000000000000: 2E 2E 2E 48 C7 84 24 11 22 33 44 55 66 77
// 88  mov qword ptr cs:[rsp+0000000044332211h],0FFFFFFFF88776655h" -> next
// instruction at 0x0F, 15 bytes: exactly the input cap. Decoding it from a longer
// span (followed by a NOP) must give the same 15 bytes.
TEST(DecodeBattery, X64FifteenByteInstruction)
{
    static constexpr std::array<std::uint8_t, 16> kBytes = {
        0x2E, 0x2E, 0x2E, 0x48, 0xC7, 0x84, 0x24, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x90};
    const auto exact = Decode(asBytes(kBytes).first(15), Mode::X64);
    ASSERT_TRUE(exact.has_value());
    EXPECT_EQ(exact->length, 15u);
    EXPECT_EQ(exact->displacement, 0x44332211);

    const auto longer = Decode(asBytes(kBytes), Mode::X64);
    ASSERT_TRUE(longer.has_value());
    EXPECT_EQ(longer->length, 15u);

    const auto short_by_one = Decode(asBytes(kBytes).first(14), Mode::X64);
    ASSERT_FALSE(short_by_one.has_value());
    EXPECT_EQ(short_by_one.error(), DecodeError::BufferTooShort);
}

// A lone three-byte-opcode escape (0F 38) with nothing after it. Decode pads with
// zeros, so the result depends on how disasm treats 0F 38 00 ...; either error is
// acceptable (see DecodeError::InvalidInstruction), but never a value.
TEST(DecodeBattery, LoneEscapeIsAnError)
{
    static constexpr std::array<std::uint8_t, 2> kBytes = {0x0F, 0x38};
    for (const Mode mode : {Mode::X86, Mode::X64}) {
        const auto result = Decode(asBytes(kBytes), mode);
        if (result.has_value()) {
            ADD_FAILURE() << "0F 38 alone decoded as a " << result->length << "-byte instruction";
        }
    }
}

// Regression (milestone 0004 security re-review): an indirect call through an
// index-only SIB with scale 1. disasm's always-on assert(Scale > 1) aborted the
// process; it is removed in disasm_x86.c (status.md, Notes).
// dumpbin (ml, x86): "00000000: FF 14 05 44 33 22 11  call dword ptr [eax+11223344h]"
// and (ml64): "0000000000000000: FF 14 05 44 33 22 11  call qword ptr
// [rax+0000000011223344h]" -> 7 bytes in both modes (dumpbin wraps the 7th byte).
TEST(DecodeBattery, IndirectCallScaleOneIndexDecodes)
{
    static constexpr std::array<std::uint8_t, 7> kBytes = {0xFF, 0x14, 0x05, 0x44, 0x33, 0x22, 0x11};
    for (const Mode mode : {Mode::X86, Mode::X64}) {
        const auto result = Decode(asBytes(kBytes), mode);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->length, 7u);
        EXPECT_EQ(result->category, Category::Call);
        EXPECT_EQ(result->displacement, 0x11223344);
    }
}

// Regression (milestone 0004 fuzzing): x87/SSE state save forms with a single
// base register. disasm's data-reference analysis used to hit an always-on
// assert (tmpScale <= 16) for these >16-byte memory operands and abort the
// process; disasm_x86.c now skips that bookkeeping (status.md, Notes).
// dumpbin (ml64): "0000000000000000: 0F AE 44 24 20  fxsave [rsp+20h]" -> 5 bytes;
// "0000000000000005: D9 B5 00 01 00 00  fnstenv [rbp+0000000000000100h]" -> 6
// bytes (in x86 mode the same bytes are fnstenv [ebp+100h], also 6 bytes).
TEST(DecodeBattery, LargeMemoryOperandStateSavesDecode)
{
    static constexpr std::array<std::uint8_t, 5> kFxsave = {0x0F, 0xAE, 0x44, 0x24, 0x20};
    static constexpr std::array<std::uint8_t, 6> kFnstenv = {0xD9, 0xB5, 0x00, 0x01, 0x00, 0x00};
    for (const Mode mode : {Mode::X86, Mode::X64}) {
        const auto fxsave = Decode(asBytes(kFxsave), mode);
        ASSERT_TRUE(fxsave.has_value());
        EXPECT_EQ(fxsave->length, 5u);
        EXPECT_EQ(fxsave->displacement, 0x20);
        const auto fnstenv = Decode(asBytes(kFnstenv), mode);
        ASSERT_TRUE(fnstenv.has_value());
        EXPECT_EQ(fnstenv->length, 6u);
        EXPECT_EQ(fnstenv->displacement, 0x100);
    }
}

// Regression (security review, milestone 0004): 15 DS-override prefixes
// followed by a long-form `add dword [esp+disp32], imm32` (81 84 24 ...), 26
// bytes in all. Before Decode capped its input at 15 bytes, disasm reached its
// failure path with Length >= 25 and its always-on assert aborted the process.
// Such an instruction exceeds the 15-byte x86 limit, so it must be rejected.
TEST(DecodeBattery, LongPrefixRunIsRejectedNotAborted)
{
    std::array<std::uint8_t, 26> bytes {};
    for (std::size_t i = 0; i < 15; ++i) {
        bytes[i] = 0x3E;
    }
    const std::array<std::uint8_t, 11> tail = {0x81, 0x84, 0x24, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00};
    for (std::size_t i = 0; i < tail.size(); ++i) {
        bytes[15 + i] = tail[i];
    }
    for (const Mode mode : {Mode::X86, Mode::X64}) {
        const auto result = Decode(asBytes(bytes), mode);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), DecodeError::InvalidInstruction);
    }
}

// Regression (security review, milestone 0004): REX prefixes interleaved with
// operand-size prefixes (40 66 x12, then 40; 25 bytes). disasm's misplaced-REX
// check peeks one byte ahead without counting it, which used to read past the
// end of Decode's 25-byte local buffer (ASan stack-buffer-overflow). The input
// is now capped at 15 bytes inside a 64-byte padded buffer. The test asserts
// only on success; the over-read itself is detected by running under ASan.
TEST(DecodeBattery, InterleavedRexPrefixesStayInBounds)
{
    std::array<std::uint8_t, 25> bytes {};
    for (std::size_t i = 0; i + 1 < bytes.size(); i += 2) {
        bytes[i] = 0x40;
        bytes[i + 1] = 0x66;
    }
    bytes[24] = 0x40;
    for (const Mode mode : {Mode::X86, Mode::X64}) {
        const auto result = Decode(asBytes(bytes), mode);
        if (result.has_value()) {
            EXPECT_LE(result->length, 15u);
        }
    }
}

// Seeded fuzz: prefix-heavy random byte strings of 1..32 bytes in both modes.
// Decode must always return (never abort, assert or read out of bounds; run
// this under MHOOK_ENABLE_ASAN to check the last), and any success must lie
// within the span and the 15-byte x86 limit. The seed is fixed so a failure
// reproduces; the failing iteration number is printed.
TEST(DecodeBattery, SeededFuzzNeverAbortsOrOverreads)
{
    static constexpr std::array<std::uint8_t, 27> kPrefixes = {0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65, 0x66, 0x67, 0xF0,
                                                               0xF2, 0xF3, 0x40, 0x41, 0x44, 0x45, 0x48, 0x49, 0x4C,
                                                               0x4D, 0x4F, 0x0F, 0x0F, 0x38, 0x3A, 0x81, 0x84, 0x24};
    std::mt19937 rng(0x4D484F4Bu);
    std::uniform_int_distribution<int> length_dist(1, 32);
    std::uniform_int_distribution<int> byte_dist(0, 255);
    std::uniform_int_distribution<int> coin(0, 1);
    std::uniform_int_distribution<std::size_t> prefix_dist(0, kPrefixes.size() - 1);

    for (int iteration = 0; iteration < 20000; ++iteration) {
        std::array<std::uint8_t, 32> bytes {};
        const auto length = static_cast<std::size_t>(length_dist(rng));
        for (std::size_t i = 0; i < length; ++i) {
            bytes[i] = coin(rng) != 0 ? kPrefixes[prefix_dist(rng)] : static_cast<std::uint8_t>(byte_dist(rng));
        }
        const Mode mode = (iteration % 2) == 0 ? Mode::X86 : Mode::X64;
        const auto input = asBytes(bytes).first(length);
        const auto result = Decode(input, mode);
        if (result.has_value()) {
            ASSERT_GE(result->length, 1u) << "iteration " << iteration;
            ASSERT_LE(result->length, (std::min)(length, std::size_t {15})) << "iteration " << iteration;
        }
    }
}

}  // namespace
}  // namespace disasmpp
