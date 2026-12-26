#include <cstddef>
#include <cstdint>
#include <cstring>

#include <array>
#include <initializer_list>
#include <optional>
#include <span>

#include <gtest/gtest.h>

#include "mhook_internal.h"

// Unit tests for milestone 0005 story 02.0: the hook placement logic
// (skipJumps, disassembleAndSkip, fixupIpRelativeAddressing), fed synthetic
// byte buffers built in-test. No VirtualAlloc, VirtualQuery, Toolhelp or
// thread call is made here.
//
// Encodings: where a byte sequence also appears in the milestone 0004 decode
// battery (tests/unit/disasm-pp/decode_battery_test.cpp), the dumpbin-verified line
// there is cited as "battery (x)". Other encodings are standard one-byte and
// ModRM forms from the Intel SDM Vol. 2 opcode tables, spelled out per case.
//
// Not covered here (status.md ruling D14): 02.0/03's "codeUntouched is
// preserved" test. The copy into codeUntouched is inline in Mhook_SetHook,
// not in fixupIpRelativeAddressing, so it cannot be exercised without an
// end-to-end hook, which is out of scope for this milestone.

namespace mhook::detail
{
namespace
{

/// int3: fills unused bytes so a stray read never matches a jump pattern.
constexpr std::byte cFiller {0xCC};

/**
 * @brief A 64-byte writable code buffer for building synthetic instruction
 *        sequences at known offsets, with helpers that compute relative and
 *        absolute operands from the buffer's real addresses.
 */
class CodeBuffer
{
public:
    static constexpr std::size_t cSize = 64;

    CodeBuffer() noexcept { _bytes.fill(cFiller); }

    /// @brief Address of byte @p offset.
    [[nodiscard]] std::byte* at(std::size_t offset) noexcept { return _bytes.data() + offset; }

    /// @brief Writes @p values starting at @p offset.
    void put(std::size_t offset, std::initializer_list<std::uint8_t> values) noexcept
    {
        for (const std::uint8_t value : values) {
            _bytes.at(offset++) = std::byte {value};
        }
    }

    /// @brief Writes a little-endian int32 at @p offset.
    void putInt32(std::size_t offset, std::int32_t value) noexcept { std::memcpy(at(offset), &value, sizeof(value)); }

    /// @brief Writes the rel32 that makes an instruction ending at @p next_ip reach @p destination.
    void putRel32(std::size_t offset, const std::byte* next_ip, const std::byte* destination) noexcept
    {
        // Integer arithmetic: the two addresses may be in different objects.
        const auto distance = static_cast<std::intptr_t>(reinterpret_cast<std::uintptr_t>(destination)
                                                         - reinterpret_cast<std::uintptr_t>(next_ip));
        putInt32(offset, static_cast<std::int32_t>(distance));
    }

    /// @brief Writes the native-width pointer @p pointer at @p offset (a jump-table slot).
    void putPointer(std::size_t offset, const void* pointer) noexcept
    {
        std::memcpy(at(offset), &pointer, sizeof(pointer));
    }

    /// @brief The first @p size bytes, as disassembleAndSkip's input.
    [[nodiscard]] std::span<const std::byte> span(std::size_t size) const noexcept
    {
        return std::span<const std::byte> {_bytes}.first(size);
    }

    /// @brief All bytes, for before/after comparisons.
    [[nodiscard]] const std::array<std::byte, cSize>& bytes() const noexcept { return _bytes; }

    /// @brief Mutable view of all bytes, as fixupIpRelativeAddressing's input.
    [[nodiscard]] std::span<std::byte> mutableSpan() noexcept { return _bytes; }

private:
    alignas(16) std::array<std::byte, cSize> _bytes {};
};

// =========================================================================
// skipJumps
// =========================================================================

TEST(SkipJumpsTests, FollowsE9Rel32ToFinalTarget)
{
    CodeBuffer stub;
    CodeBuffer body;
    body.put(0, {0xC3});  // ret: not a jump, so the walk ends here
    // E9 rel32: jmp body
    stub.put(0, {0xE9});
    stub.putRel32(1, stub.at(5), body.at(0));
    EXPECT_EQ(skipJumps(stub.at(0)), body.at(0));
}

TEST(SkipJumpsTests, FollowsE9WithNegativeRel32Backward)
{
    CodeBuffer buffer;
    buffer.put(0, {0xC3});  // ret at the start: the destination
    // E9 rel32 at offset 40, jumping back 45 bytes (rel32 = 0 - 45 = -45)
    buffer.put(40, {0xE9});
    buffer.putRel32(41, buffer.at(45), buffer.at(0));
    EXPECT_EQ(skipJumps(buffer.at(40)), buffer.at(0));
}

TEST(SkipJumpsTests, FollowsEbRel8Forward)
{
    CodeBuffer buffer;
    buffer.put(0, {0xEB, 0x10});  // EB 10: jmp short +16 -> offset 2 + 16 = 18
    buffer.put(18, {0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(18));
}

TEST(SkipJumpsTests, FollowsEbRel8BackwardAsSigned)
{
    CodeBuffer buffer;
    buffer.put(4, {0xC3});
    // EB E4: jmp short -28 (0xE4 sign-extended) from offset 30 -> 30 + 2 - 28 = 4.
    // Read as unsigned (228) it would land past the buffer instead.
    buffer.put(30, {0xEB, 0xE4});
    EXPECT_EQ(skipJumps(buffer.at(30)), buffer.at(4));
}

TEST(SkipJumpsTests, FollowsChainedEbThenE9ToFinalTarget)
{
    CodeBuffer buffer;
    buffer.put(0, {0xEB, 0x08});  // EB 08: offset 0 + 2 + 8 = 10
    buffer.put(10, {0xE9});  // E9 rel32 at 10 -> offset 40
    buffer.putRel32(11, buffer.at(15), buffer.at(40));
    buffer.put(40, {0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(40));
}

TEST(SkipJumpsTests, ReturnsInputForNonJumpCode)
{
    CodeBuffer buffer;
    // 55 48 89 E5 = push rbp; mov rbp,rsp on x64 (push ebp; dec eax; ... on
    // x86). Neither starts with a recognised jump or pad pattern.
    buffer.put(0, {0x55, 0x48, 0x89, 0xE5, 0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(0));
}

#if defined(_M_X64)

TEST(SkipJumpsTests, FollowsRipRelativeFf25ThroughPointerSlot)
{
    CodeBuffer stub;
    CodeBuffer body;
    body.put(0, {0xC3});
    // FF 25 disp32: jmp qword ptr [rip+disp32]; next rip = offset 6, slot at
    // offset 16, so disp32 = 10.
    stub.put(0, {0xFF, 0x25});
    stub.putInt32(2, 10);
    stub.putPointer(16, body.at(0));
    EXPECT_EQ(skipJumps(stub.at(0)), body.at(0));
}

TEST(SkipJumpsTests, FollowsRipRelativeFf25WithNegativeDisplacement)
{
    CodeBuffer stub;
    CodeBuffer body;
    body.put(0, {0xC3});
    // Slot at offset 0, FF 25 at offset 32: next rip = 38, disp32 = 0 - 38 = -38.
    stub.putPointer(0, body.at(0));
    stub.put(32, {0xFF, 0x25});
    stub.putInt32(34, -38);
    EXPECT_EQ(skipJumps(stub.at(32)), body.at(0));
}

TEST(SkipJumpsTests, FollowsRexWFf25ThroughPointerSlot)
{
    CodeBuffer stub;
    CodeBuffer body;
    body.put(0, {0xC3});
    // 48 FF 25 disp32: REX.W jmp qword ptr [rip+disp32]; next rip = offset 7,
    // slot at offset 16, so disp32 = 9.
    stub.put(0, {0x48, 0xFF, 0x25});
    stub.putInt32(3, 9);
    stub.putPointer(16, body.at(0));
    EXPECT_EQ(skipJumps(stub.at(0)), body.at(0));
}

TEST(SkipJumpsTests, FollowsFf25SlotIntoFurtherE9)
{
    CodeBuffer stub;
    CodeBuffer body;
    // The slot points at an E9 thunk in body, which jumps to body+40.
    body.put(0, {0xE9});
    body.putRel32(1, body.at(5), body.at(40));
    body.put(40, {0xC3});
    stub.put(0, {0xFF, 0x25});
    stub.putInt32(2, 10);
    stub.putPointer(16, body.at(0));
    EXPECT_EQ(skipJumps(stub.at(0)), body.at(40));
}

TEST(SkipJumpsTests, DoesNotFollowRexBFf25)
{
    CodeBuffer stub;
    CodeBuffer body;
    body.put(0, {0xC3});
    // 49 FF 25: only the 48 (REX.W) prefix is recognised; 49 (REX.W+B) is not,
    // even though the slot it would reference is valid.
    stub.put(0, {0x49, 0xFF, 0x25});
    stub.putInt32(3, 9);
    stub.putPointer(16, body.at(0));
    EXPECT_EQ(skipJumps(stub.at(0)), stub.at(0));
}

TEST(SkipJumpsTests, IgnoresHotPatchPadOnX64)
{
    CodeBuffer buffer;
    // 8B FF followed by E9: the pad skip is x86-only, so on x64 the bytes at
    // the input are not a jump and the input is returned.
    buffer.put(0, {0x8B, 0xFF, 0xE9});
    buffer.putRel32(3, buffer.at(7), buffer.at(40));
    buffer.put(40, {0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(0));
}

#endif  // _M_X64

#if defined(_M_IX86)

TEST(SkipJumpsTests, FollowsAbsoluteFf25DoubleDereference)
{
    CodeBuffer stub;
    CodeBuffer body;
    body.put(0, {0xC3});
    // FF 25 abs32: jmp dword ptr [abs32]. abs32 is the address of the slot at
    // stub+16; the slot holds the destination.
    stub.put(0, {0xFF, 0x25});
    stub.putPointer(2, stub.at(16));
    stub.putPointer(16, body.at(0));
    EXPECT_EQ(skipJumps(stub.at(0)), body.at(0));
}

TEST(SkipJumpsTests, FollowsHotPatchPadThenFrameCollapse)
{
    CodeBuffer buffer;
    // 8B FF (mov edi,edi) + 55 8B EC 5D (push ebp; mov ebp,esp; pop ebp) are
    // both skipped, then the E9 at offset 6 is followed to offset 40.
    buffer.put(0, {0x8B, 0xFF, 0x55, 0x8B, 0xEC, 0x5D, 0xE9});
    buffer.putRel32(7, buffer.at(11), buffer.at(40));
    buffer.put(40, {0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(40));
}

TEST(SkipJumpsTests, HotPatchPadAndFrameCollapseWithoutJumpReturnInput)
{
    CodeBuffer buffer;
    // Pad + collapsed frame followed by ret: no jump, so the ORIGINAL address
    // comes back, not the address after the pad (offset 6).
    buffer.put(0, {0x8B, 0xFF, 0x55, 0x8B, 0xEC, 0x5D, 0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(0));
}

TEST(SkipJumpsTests, HotPatchPadAloneThenJumpIsFollowed)
{
    CodeBuffer buffer;
    buffer.put(0, {0x8B, 0xFF, 0xEB, 0x10});  // mov edi,edi; jmp short -> 2 + 2 + 16 = 20
    buffer.put(20, {0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(20));
}

TEST(SkipJumpsTests, HotPatchPadAloneWithoutJumpReturnsInput)
{
    CodeBuffer buffer;
    buffer.put(0, {0x8B, 0xFF, 0x55, 0x8B, 0xEC});  // mov edi,edi; push ebp; mov ebp,esp (no pop)
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(0));
}

TEST(SkipJumpsTests, FrameCollapseAloneThenJumpIsFollowed)
{
    CodeBuffer buffer;
    buffer.put(0, {0x55, 0x8B, 0xEC, 0x5D, 0xE9});  // collapsed frame, then E9 at offset 4
    buffer.putRel32(5, buffer.at(9), buffer.at(40));
    buffer.put(40, {0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(40));
}

TEST(SkipJumpsTests, HotPatchPadThenFf25IsFollowed)
{
    CodeBuffer stub;
    CodeBuffer body;
    body.put(0, {0xC3});
    stub.put(0, {0x8B, 0xFF, 0xFF, 0x25});  // mov edi,edi; jmp dword ptr [abs32]
    stub.putPointer(4, stub.at(16));
    stub.putPointer(16, body.at(0));
    EXPECT_EQ(skipJumps(stub.at(0)), body.at(0));
}

TEST(SkipJumpsTests, PadIsNotRecheckedAfterFrameCollapse)
{
    CodeBuffer buffer;
    // Collapsed frame first, then the pad: the two skips run once each in
    // fixed order (pad, then frame), so the 8B FF at offset 4 is not skipped
    // and the E9 behind it is never reached.
    buffer.put(0, {0x55, 0x8B, 0xEC, 0x5D, 0x8B, 0xFF, 0xE9});
    buffer.putRel32(7, buffer.at(11), buffer.at(40));
    buffer.put(40, {0xC3});
    EXPECT_EQ(skipJumps(buffer.at(0)), buffer.at(0));
}

#endif  // _M_IX86

// =========================================================================
// disassembleAndSkip
// =========================================================================

/// The jump size Mhook_SetHook passes as min_bytes (MHOOK_JMPSIZE).
constexpr std::size_t cJmpSize = 5;

/// Runs disassembleAndSkip over the first @p size bytes of @p buffer with min_bytes = 5.
[[nodiscard]] std::optional<std::size_t> skip5(const CodeBuffer& buffer, std::size_t size, PatchData& patch_data)
{
    return disassembleAndSkip(buffer.span(size), cJmpSize, patch_data);
}

TEST(DisassembleAndSkipTests, CoversAtLeastFiveBytesForSimpleInstructions)
{
    CodeBuffer buffer;
    buffer.put(0, {0x90, 0x90, 0x90, 0x90, 0x90, 0x90});  // six 1-byte nops
    PatchData patch_data;
    const auto covered = skip5(buffer, 6, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 5u);  // stops as soon as 5 bytes are covered
    EXPECT_EQ(patch_data.rip_count, 0u);
}

TEST(DisassembleAndSkipTests, EndsOnInstructionBoundaryPastMinBytes)
{
    CodeBuffer buffer;
    // nop (1) + mov eax,1 (5, battery (b)) = 6: the mov straddles byte 5, so
    // it is covered whole.
    buffer.put(0, {0x90, 0xB8, 0x01, 0x00, 0x00, 0x00});
    PatchData patch_data;
    const auto covered = skip5(buffer, 6, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 6u);
}

TEST(DisassembleAndSkipTests, ResetsPatchDataBeforeDecoding)
{
    CodeBuffer buffer;
    buffer.put(0, {0xB8, 0x01, 0x00, 0x00, 0x00});  // mov eax,1 (battery (b))
    PatchData patch_data;
    patch_data.limit_up = 123;
    patch_data.limit_down = -456;
    patch_data.rip_count = 3;
    patch_data.rips[0] = RipInfo {7, 99};
    const auto covered = skip5(buffer, 5, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 5u);
    EXPECT_EQ(patch_data.limit_up, 0);
    EXPECT_EQ(patch_data.limit_down, 0);
    EXPECT_EQ(patch_data.rip_count, 0u);
    EXPECT_EQ(patch_data.rips[0].offset, 0u);
    EXPECT_EQ(patch_data.rips[0].displacement, 0);
}

TEST(DisassembleAndSkipTests, StopsEarlyOnRetBeforeFiveBytes)
{
    CodeBuffer buffer;
    buffer.put(0, {0xC3, 0x90, 0x90, 0x90, 0x90, 0x90});  // ret (battery (g)) first
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, StopsEarlyOnRetAfterSomeBytes)
{
    CodeBuffer buffer;
    buffer.put(0, {0x90, 0x90, 0xC3, 0x90, 0x90, 0x90});  // 2 nops, then ret at offset 2
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, StopsEarlyOnJmpRel32)
{
    CodeBuffer buffer;
    buffer.put(0, {0x90, 0xE9, 0x10, 0x00, 0x00, 0x00});  // nop; jmp rel32 (battery (g), Branch)
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, StopsEarlyOnJmpRel8)
{
    CodeBuffer buffer;
    buffer.put(0, {0xEB, 0x05, 0x90, 0x90, 0x90, 0x90});  // jmp short +5 (Branch)
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, StopsEarlyOnJzRel8)
{
    CodeBuffer buffer;
    buffer.put(0, {0x90, 0x74, 0x05, 0x90, 0x90, 0x90});  // nop; jz short (battery (g), ConditionalBranch)
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, StopsEarlyOnJzRel32)
{
    CodeBuffer buffer;
    buffer.put(0, {0x90, 0x0F, 0x84, 0x10, 0x00, 0x00, 0x00});  // nop; jz rel32 (0F 84, ConditionalBranch)
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 7, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, StopsEarlyOnCallRel32)
{
    CodeBuffer buffer;
    buffer.put(0, {0x90, 0xE8, 0x00, 0x00, 0x00, 0x00});  // nop; call rel32 (battery (g), Call)
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, StopsEarlyOnIndirectCallAndJmpThroughRegister)
{
    PatchData patch_data;
    CodeBuffer call;
    call.put(0, {0x90, 0xFF, 0xD0, 0x90, 0x90, 0x90});  // nop; call eax / call rax (FF /2, mod=11)
    EXPECT_EQ(skip5(call, 6, patch_data), std::nullopt);
    CodeBuffer jmp;
    jmp.put(0, {0x90, 0xFF, 0xE0, 0x90, 0x90, 0x90});  // nop; jmp eax / jmp rax (FF /4, mod=11)
    EXPECT_EQ(skip5(jmp, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, SucceedsWhenBranchFollowsFiveCoveredBytes)
{
    PatchData patch_data;
    // mov eax,1 (5 bytes, battery (b)) covers the jump; the ret/jmp/call after
    // it is never decoded.
    for (const std::uint8_t terminator : std::initializer_list<std::uint8_t> {0xC3, 0xE9, 0xE8, 0x74}) {
        CodeBuffer buffer;
        buffer.put(0, {0xB8, 0x01, 0x00, 0x00, 0x00, terminator, 0x00, 0x00, 0x00, 0x00});
        const auto covered = skip5(buffer, 10, patch_data);
        ASSERT_TRUE(covered.has_value()) << "terminator 0x" << std::hex << static_cast<int>(terminator);
        EXPECT_EQ(*covered, 5u);
    }
}

TEST(DisassembleAndSkipTests, FailsOnEmptySpan)
{
    CodeBuffer buffer;
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 0, patch_data), std::nullopt);  // Decode: BufferTooShort
}

TEST(DisassembleAndSkipTests, ZeroMinBytesCoversNothing)
{
    CodeBuffer buffer;
    PatchData patch_data;
    // Boundary: nothing needs covering, so nothing is decoded and 0 is a success.
    const auto covered = disassembleAndSkip(buffer.span(0), 0, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 0u);
}

TEST(DisassembleAndSkipTests, FailsWhenSpanEndsInsideInstruction)
{
    CodeBuffer buffer;
    buffer.put(0, {0xB8, 0x01, 0x00, 0x00, 0x00});  // mov eax,1 needs 5 bytes (battery (b))
    PatchData patch_data;
    // Only 4 of its bytes are in the span; disassembleAndSkip must not read the 5th.
    EXPECT_EQ(skip5(buffer, 4, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, FailsWhenSpanEndsBeforeFiveBytesAfterValidCode)
{
    CodeBuffer buffer;
    buffer.put(0, {0x90, 0x90, 0x90, 0xB8, 0x01, 0x00, 0x00, 0x00});
    PatchData patch_data;
    // Three nops decode, then the mov at offset 3 is cut off by the 5-byte span.
    EXPECT_EQ(skip5(buffer, 5, patch_data), std::nullopt);
}

#if defined(_M_X64)

TEST(DisassembleAndSkipTests, FailsOnInvalidOpcode)
{
    CodeBuffer buffer;
    // nop; 06 (push es), invalid in 64-bit mode (battery: X64InvalidOpcodeIsInvalidInstruction).
    buffer.put(0, {0x90, 0x06, 0x90, 0x90, 0x90, 0x90});
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, SumsPrologueInstructionLengths)
{
    CodeBuffer buffer;
    // push rbp (1); mov rbp,rsp = 48 89 E5 (3); sub rsp,10h = 48 83 EC 10 (4,
    // battery (h) form) -> 8; the 5-byte threshold is crossed inside the sub.
    buffer.put(0, {0x55, 0x48, 0x89, 0xE5, 0x48, 0x83, 0xEC, 0x10});
    PatchData patch_data;
    const auto covered = skip5(buffer, 8, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 8u);
    EXPECT_EQ(patch_data.rip_count, 0u);
}

TEST(DisassembleAndSkipTests, RecordsRipRelativeMovLoad)
{
    CodeBuffer buffer;
    // 48 8B 05 disp32: mov rax,[rip+disp32] (battery (c) form), disp32 = -0x100.
    buffer.put(0, {0x48, 0x8B, 0x05, 0x00, 0xFF, 0xFF, 0xFF});
    PatchData patch_data;
    const auto covered = skip5(buffer, 7, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 7u);
    ASSERT_EQ(patch_data.rip_count, 1u);
    EXPECT_EQ(patch_data.rips[0].offset, 3u);  // 0 + REX/opcode/ModRM
    EXPECT_EQ(patch_data.rips[0].displacement, -0x100);
    EXPECT_EQ(patch_data.limit_down, -0x100);  // -0x100 + offset 0
    EXPECT_EQ(patch_data.limit_up, 0);  // limits start at 0
}

TEST(DisassembleAndSkipTests, RecordsRipRelativeMovStore)
{
    CodeBuffer buffer;
    // 48 89 05 disp32: mov [rip+disp32],rax (operand 0 is the RIP operand), disp32 = 0x200.
    buffer.put(0, {0x48, 0x89, 0x05, 0x00, 0x02, 0x00, 0x00});
    PatchData patch_data;
    const auto covered = skip5(buffer, 7, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 7u);
    ASSERT_EQ(patch_data.rip_count, 1u);
    EXPECT_EQ(patch_data.rips[0].offset, 3u);
    EXPECT_EQ(patch_data.rips[0].displacement, 0x200);
    EXPECT_EQ(patch_data.limit_up, 0x200);
    EXPECT_EQ(patch_data.limit_down, 0);
}

TEST(DisassembleAndSkipTests, RecordsRipRelativeLeaAfterPushAtOffsetFour)
{
    CodeBuffer buffer;
    // push rbp (1); 48 8D 0D 10 00 00 00 = lea rcx,[rip+10h] (battery (e)).
    buffer.put(0, {0x55, 0x48, 0x8D, 0x0D, 0x10, 0x00, 0x00, 0x00});
    PatchData patch_data;
    const auto covered = skip5(buffer, 8, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 8u);
    ASSERT_EQ(patch_data.rip_count, 1u);
    EXPECT_EQ(patch_data.rips[0].offset, 4u);  // 1 + 3
    EXPECT_EQ(patch_data.rips[0].displacement, 0x10);
    EXPECT_EQ(patch_data.limit_up, 0x11);  // 0x10 + covered_before 1
    EXPECT_EQ(patch_data.limit_down, 0);
}

TEST(DisassembleAndSkipTests, TracksLimitsAcrossNegativeAndPositiveDisplacements)
{
    CodeBuffer buffer;
    // mov rax,[rip-0x100] at 0 (7 bytes), then mov [rip+0x200],rax at 7.
    buffer.put(0, {0x48, 0x8B, 0x05, 0x00, 0xFF, 0xFF, 0xFF});
    buffer.put(7, {0x48, 0x89, 0x05, 0x00, 0x02, 0x00, 0x00});
    PatchData patch_data;
    // min_bytes 14 so both are decoded (with 5 only the first would be).
    const auto covered = disassembleAndSkip(buffer.span(14), 14, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 14u);
    ASSERT_EQ(patch_data.rip_count, 2u);
    EXPECT_EQ(patch_data.rips[0].offset, 3u);
    EXPECT_EQ(patch_data.rips[0].displacement, -0x100);
    EXPECT_EQ(patch_data.rips[1].offset, 10u);  // 7 + 3
    EXPECT_EQ(patch_data.rips[1].displacement, 0x200);
    EXPECT_EQ(patch_data.limit_down, -0x100);  // -0x100 + 0
    EXPECT_EQ(patch_data.limit_up, 0x207);  // 0x200 + 7
    EXPECT_LT(patch_data.limit_down, 0);
    EXPECT_GT(patch_data.limit_up, 0);
}

TEST(DisassembleAndSkipTests, FailsOnUnsupportedRipRelativeCmp)
{
    CodeBuffer buffer;
    // 83 3D 08 00 00 00 00: cmp dword ptr [rip+8],0 (battery (f)); RIP-relative
    // but not a 64-bit mov/lea, so it cannot be relocated.
    buffer.put(0, {0x83, 0x3D, 0x08, 0x00, 0x00, 0x00, 0x00});
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 7, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, FailsOnThirtyTwoBitRipRelativeMov)
{
    CodeBuffer buffer;
    // 8B 05 disp32: mov eax,[rip+disp32]; a mov, but with a 4-byte operand size.
    buffer.put(0, {0x8B, 0x05, 0x10, 0x00, 0x00, 0x00});
    PatchData patch_data;
    EXPECT_EQ(skip5(buffer, 6, patch_data), std::nullopt);
}

TEST(DisassembleAndSkipTests, UnsupportedRipRelativeAfterFiveBytesIsNotDecoded)
{
    CodeBuffer buffer;
    // mov eax,1 (5) then cmp [rip+8],0: the threshold is met first.
    buffer.put(0, {0xB8, 0x01, 0x00, 0x00, 0x00, 0x83, 0x3D, 0x08, 0x00, 0x00, 0x00, 0x00});
    PatchData patch_data;
    const auto covered = skip5(buffer, 12, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 5u);
}

TEST(DisassembleAndSkipTests, RecordsRipRelativeMovAndRespectsMaxRipsLimit)
{
    // 48 8B 05 00 00 00 00 (battery (c)): 7 bytes each. With min_bytes 5 only
    // one could ever be decoded, so min_bytes 32 forces a longer walk.
    constexpr std::size_t cMinBytes = 32;
    const auto putRipMovs = [](CodeBuffer& buffer, std::size_t count) {
        for (std::size_t i = 0; i < count; ++i) {
            buffer.put(i * 7, {0x48, 0x8B, 0x05});
            buffer.putInt32(i * 7 + 3, static_cast<std::int32_t>(0x10 * (i + 1)));
        }
    };

    // Exactly cMaxRips (4, 28 bytes), then mov eax,1 (5) -> 33 bytes covered.
    CodeBuffer four;
    putRipMovs(four, cMaxRips);
    four.put(28, {0xB8, 0x01, 0x00, 0x00, 0x00});
    PatchData patch_data;
    const auto covered = disassembleAndSkip(four.span(CodeBuffer::cSize), cMinBytes, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 33u);
    ASSERT_EQ(patch_data.rip_count, cMaxRips);
    for (std::size_t i = 0; i < cMaxRips; ++i) {
        EXPECT_EQ(patch_data.rips[i].offset, i * 7 + 3) << "rip " << i;
        EXPECT_EQ(patch_data.rips[i].displacement, static_cast<std::int64_t>(0x10 * (i + 1))) << "rip " << i;
    }
    EXPECT_EQ(patch_data.limit_up, 0x40 + 21);  // last: disp 0x40 at offset 21
    EXPECT_EQ(patch_data.limit_down, 0);

    // A 5th RIP-relative mov (35 bytes) before 32 are covered: no room, so the hook fails.
    CodeBuffer five;
    putRipMovs(five, cMaxRips + 1);
    EXPECT_EQ(disassembleAndSkip(five.span(CodeBuffer::cSize), cMinBytes, patch_data), std::nullopt);
}

#endif  // _M_X64

#if defined(_M_IX86)

TEST(DisassembleAndSkipTests, SumsPrologueInstructionLengths)
{
    CodeBuffer buffer;
    // push ebp (1); mov ebp,esp = 8B EC (2); sub esp,10h = 83 EC 10 (3) -> 6.
    buffer.put(0, {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x10});
    PatchData patch_data;
    const auto covered = skip5(buffer, 6, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 6u);
    EXPECT_EQ(patch_data.rip_count, 0u);
}

TEST(DisassembleAndSkipTests, AbsoluteModRm05IsNotRecordedOnX86)
{
    CodeBuffer buffer;
    // 8B 05 abs32: on x86 ModRM 05 is mov eax,[abs32], not RIP-relative, so it
    // is covered (6 bytes) and nothing is recorded.
    buffer.put(0, {0x8B, 0x05, 0x10, 0x00, 0x00, 0x00});
    PatchData patch_data;
    const auto covered = skip5(buffer, 6, patch_data);
    ASSERT_TRUE(covered.has_value());
    EXPECT_EQ(*covered, 6u);
    EXPECT_EQ(patch_data.rip_count, 0u);
    EXPECT_EQ(patch_data.limit_up, 0);
    EXPECT_EQ(patch_data.limit_down, 0);
}

#endif  // _M_IX86

// =========================================================================
// fixupIpRelativeAddressing
// =========================================================================

/// A buffer of distinct, non-filler bytes, so any stray write is visible.
[[nodiscard]] CodeBuffer patternedBuffer() noexcept
{
    CodeBuffer buffer;
    for (std::size_t i = 0; i < CodeBuffer::cSize; ++i) {
        buffer.put(i, {static_cast<std::uint8_t>(0x40 + i)});
    }
    return buffer;
}

#if defined(_M_X64)

/// Reference: the original's `(DWORD)(S64 displacement - S64 diff)`, valid for
/// inputs whose int64 difference does not overflow (all inputs below).
[[nodiscard]] std::uint32_t referenceDisplacement(std::int64_t displacement, std::int64_t offset) noexcept
{
    return static_cast<std::uint32_t>(displacement - offset);
}

/// Reads the little-endian uint32 at @p offset.
[[nodiscard]] std::uint32_t readUint32(const CodeBuffer& buffer, std::size_t offset) noexcept
{
    std::uint32_t value = 0;
    std::memcpy(&value, buffer.bytes().data() + offset, sizeof(value));
    return value;
}

/// Asserts every byte outside [offset, offset + 4) of each listed offset equals @p before.
void expectOnlyDisplacementsChanged(const CodeBuffer& after,
                                    const CodeBuffer& before,
                                    std::initializer_list<std::size_t> offsets)
{
    for (std::size_t i = 0; i < CodeBuffer::cSize; ++i) {
        bool written = false;
        for (const std::size_t offset : offsets) {
            written = written || (i >= offset && i < offset + 4);
        }
        if (!written) {
            EXPECT_EQ(after.bytes()[i], before.bytes()[i]) << "byte " << i;
        }
    }
}

[[nodiscard]] PatchData oneRip(std::size_t offset, std::int64_t displacement) noexcept
{
    PatchData patch_data;
    patch_data.rip_count = 1;
    patch_data.rips[0] = RipInfo {offset, displacement};
    return patch_data;
}

TEST(FixupIPRelativeAddressingTests, RewritesDisplacementUsingTrampolineOffsetFormula)
{
    const CodeBuffer before = patternedBuffer();
    CodeBuffer code = before;
    // Hand-computed: displacement 0x100, trampoline 0x40 bytes above the target
    // -> 0x100 - 0x40 = 0xC0.
    fixupIpRelativeAddressing(code.mutableSpan(), 0x40, oneRip(3, 0x100));
    EXPECT_EQ(readUint32(code, 3), 0xC0u);
    EXPECT_EQ(readUint32(code, 3), referenceDisplacement(0x100, 0x40));
    // Little-endian byte order.
    EXPECT_EQ(code.bytes()[3], std::byte {0xC0});
    EXPECT_EQ(code.bytes()[4], std::byte {0x00});
    EXPECT_EQ(code.bytes()[5], std::byte {0x00});
    EXPECT_EQ(code.bytes()[6], std::byte {0x00});
    expectOnlyDisplacementsChanged(code, before, {3});
}

TEST(FixupIPRelativeAddressingTests, MatchesOriginalFormulaAcrossOffsetsAndWrapAround)
{
    struct Case
    {
        std::int64_t displacement;
        std::int64_t offset;
        std::uint32_t expected;  // hand-computed low 32 bits of displacement - offset
    };
    const Case cases[] = {
        {0x100, -0x1000, 0x1100u},  // trampoline below the target
        {-0x100, 0x40, 0xFFFFFEC0u},  // negative result
        {0x10, 0x7FFF0000, 0x80010010u},  // large negative result: -0x7FFE'FFF0
        {0x7FFFFFF0, -0x20, 0x80000010u},  // positive result past INT32_MAX: truncated
        {-0x20, 0x1'0000'0040, 0xFFFFFFA0u},  // offset wider than 32 bits: wraps
        {0x7FFFFFFF, -0x1'2345'6789'0000, 0xE788FFFFu},  // large negative offset: 0x...6789'0000 + 0x7FFF'FFFF
        {0, 0, 0u},  // trampoline at the target: unchanged displacement
    };
    for (const Case& c : cases) {
        const CodeBuffer before = patternedBuffer();
        CodeBuffer code = before;
        fixupIpRelativeAddressing(code.mutableSpan(), c.offset, oneRip(10, c.displacement));
        EXPECT_EQ(readUint32(code, 10), c.expected) << "disp " << c.displacement << " offset " << c.offset;
        EXPECT_EQ(readUint32(code, 10), referenceDisplacement(c.displacement, c.offset))
            << "disp " << c.displacement << " offset " << c.offset;
        expectOnlyDisplacementsChanged(code, before, {10});
    }
}

TEST(FixupIPRelativeAddressingTests, RewritesEveryRecordedRip)
{
    const CodeBuffer before = patternedBuffer();
    CodeBuffer code = before;
    PatchData patch_data;
    patch_data.rip_count = cMaxRips;
    patch_data.rips = {RipInfo {3, 0x10}, RipInfo {10, -0x2000}, RipInfo {17, 0x7FFFFFFF}, RipInfo {28, 0}};
    constexpr std::int64_t cOffset = -0x12345;
    fixupIpRelativeAddressing(code.mutableSpan(), cOffset, patch_data);
    EXPECT_EQ(readUint32(code, 3), referenceDisplacement(0x10, cOffset));
    EXPECT_EQ(readUint32(code, 10), referenceDisplacement(-0x2000, cOffset));
    EXPECT_EQ(readUint32(code, 17), referenceDisplacement(0x7FFFFFFF, cOffset));
    EXPECT_EQ(readUint32(code, 28), referenceDisplacement(0, cOffset));  // 28..31: last bytes of a 32-byte copy
    expectOnlyDisplacementsChanged(code, before, {3, 10, 17, 28});
}

TEST(FixupIPRelativeAddressingTests, ZeroRipCountLeavesBufferUnchanged)
{
    const CodeBuffer before = patternedBuffer();
    CodeBuffer code = before;
    PatchData patch_data;
    patch_data.rips[0] = RipInfo {3, 0x100};  // stale entry beyond rip_count: ignored
    fixupIpRelativeAddressing(code.mutableSpan(), 0x40, patch_data);
    EXPECT_EQ(code.bytes(), before.bytes());
}

TEST(FixupIPRelativeAddressingTests, RelocatedCopyStillAddressesOriginalTarget)
{
    // End-to-end over the two functions: decode a RIP-relative mov in
    // "target", copy it to "trampoline", fix it up, and check the copy's
    // effective address (next ip + disp32) equals the original's.
    CodeBuffer target;
    target.put(0, {0x48, 0x8B, 0x05});  // mov rax,[rip+0x1234]
    target.putInt32(3, 0x1234);
    PatchData patch_data;
    const auto covered = skip5(target, 7, patch_data);
    ASSERT_TRUE(covered.has_value());
    ASSERT_EQ(*covered, 7u);

    CodeBuffer trampoline;
    std::memcpy(trampoline.at(0), target.at(0), *covered);
    // Integer arithmetic: the two buffers are different objects.
    const auto address = [](const std::byte* p) {
        return static_cast<std::int64_t>(reinterpret_cast<std::uintptr_t>(p));
    };
    const std::int64_t offset = address(trampoline.at(0)) - address(target.at(0));
    fixupIpRelativeAddressing(trampoline.mutableSpan().first(cMaxCodeBytes), offset, patch_data);

    const auto newDisp = static_cast<std::int32_t>(readUint32(trampoline, 3));
    const std::int64_t original_ea = address(target.at(7)) + 0x1234;
    const std::int64_t relocated_ea = address(trampoline.at(7)) + newDisp;
    EXPECT_EQ(relocated_ea, original_ea);
}

#endif  // _M_X64

#if defined(_M_IX86)

TEST(FixupIPRelativeAddressingTests, IsNoOpOnX86Build)
{
    const CodeBuffer before = patternedBuffer();
    CodeBuffer code = before;
    // Even a fully populated PatchData must not be applied: x86 has no RIP.
    PatchData patch_data;
    patch_data.rip_count = cMaxRips;
    patch_data.rips = {RipInfo {3, 0x100}, RipInfo {10, -0x100}, RipInfo {17, 0x7FFFFFFF}, RipInfo {28, 1}};
    fixupIpRelativeAddressing(code.mutableSpan(), 0x40, patch_data);
    EXPECT_EQ(code.bytes(), before.bytes());
}

#endif  // _M_IX86

}  // namespace
}  // namespace mhook::detail
