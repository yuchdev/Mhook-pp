#include <cstddef>
#include <cstdint>

#include <initializer_list>
#include <limits>
#include <optional>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "fake_win32_api.h"
#include "mhook_internal.h"

// Mock tests for milestone 0005 story 03.0 (trampoline memory management):
// blockAlloc, findTrampolineInRange, trampolineAlloc, trampolineGet,
// trampolineFree, plus decodableCodeSize (deferred here from story 02.0
// because it needs a scriptable virtualQuery).
//
// No real VirtualAlloc or VirtualQuery is made: every call goes through
// mhook::test::FakeWin32Api's scripted memory model. Candidate addresses passed
// to the fake are fabricated integers that are never dereferenced; the memory
// blockAlloc carves is a test-owned TrampolineArena that the fake hands out
// from virtualAlloc, wherever the requested address was.
//
// Tests that touch gHooks / gFreeList use TrampolineListTest, which empties
// both lists in SetUp and restores the engine's real heads in TearDown, so no
// pointer into a test's (dead) arena survives the test.

namespace mhook::detail
{
namespace
{

using mhook::test::FakeWin32Api;
using AddressLog = std::vector<std::uintptr_t>;
using EntryList = std::vector<Trampoline*>;

/// trampolineAlloc's window, from its documentation in mhook_internal.h:
/// (target + limit_up - cWindowBelow, target + limit_down + cWindowAbove).
constexpr std::uintptr_t cWindowBelow = 0x7fff0000;
constexpr std::uintptr_t cWindowAbove = 0x7ff80000;

/// Block size used where the test does not need a specific one: one page.
constexpr std::size_t cBlock = 0x1000;
/// Entries blockAlloc carves from a cBlock block.
constexpr std::size_t cEntriesPerBlock = cBlock / sizeof(Trampoline);

/// A fabricated base for address-space scripts; fits in 32 bits.
constexpr std::uintptr_t cFakeBase = 0x20000000;

[[nodiscard]] std::uintptr_t addressOf(const void* pointer) noexcept
{
    return reinterpret_cast<std::uintptr_t>(pointer);
}

/// A fabricated address, only ever passed to the fake or compared.
[[nodiscard]] const std::byte* fabricated(std::uintptr_t address) noexcept
{
    return reinterpret_cast<const std::byte*>(address);
}

/// Number of Trampoline slots needed to cover @p bytes.
[[nodiscard]] constexpr std::size_t entriesFor(std::size_t bytes) noexcept
{
    return (bytes + sizeof(Trampoline) - 1) / sizeof(Trampoline);
}

/**
 * @brief Test-owned, Trampoline-aligned storage standing in for VirtualAlloc'd
 *        blocks and for pre-existing list entries.
 *
 * Entries are contiguous, so arena[i] < arena[i + 1] by sizeof(Trampoline);
 * tests use that to place entries on either side of a window bound.
 */
class TrampolineArena
{
public:
    explicit TrampolineArena(std::size_t count)
        : _entries(count)
    {
    }

    [[nodiscard]] Trampoline& operator[](std::size_t index) { return _entries.at(index); }

    /// @brief @p size bytes starting at entry @p first, for FakeWin32Api::queueAllocation().
    ///        Empty (a failing allocation) if they would not fit in the arena.
    [[nodiscard]] std::span<std::byte> bytesFrom(std::size_t first, std::size_t size)
    {
        const std::span<std::byte> all = std::as_writable_bytes(std::span<Trampoline> {_entries});
        const std::size_t offset = first * sizeof(Trampoline);
        if (offset > all.size() || all.size() - offset < size) {
            ADD_FAILURE() << "arena too small for " << size << " bytes from entry " << first;
            return {};
        }
        return all.subspan(offset, size);
    }

    /// @brief Pointers to entries [first, first + count), in address order.
    [[nodiscard]] EntryList range(std::size_t first, std::size_t count)
    {
        EntryList entries;
        for (std::size_t i = first; i < first + count; ++i) {
            entries.push_back(&_entries.at(i));
        }
        return entries;
    }

private:
    std::vector<Trampoline> _entries;
};

/**
 * @brief The entries of the list headed by @p head, in order, checking every
 *        back-link on the way (the head's prev must be null).
 */
[[nodiscard]] EntryList walk(Trampoline* head)
{
    constexpr std::size_t cWalkLimit = 100000;  // a cycle fails the test instead of hanging it
    EntryList entries;
    const Trampoline* previous = nullptr;
    for (Trampoline* node = head; node != nullptr; node = node->pNextTrampoline) {
        if (entries.size() == cWalkLimit) {
            ADD_FAILURE() << "list longer than " << cWalkLimit << " entries; probably a cycle";
            break;
        }
        EXPECT_EQ(node->pPrevTrampoline, previous) << "broken back-link at position " << entries.size();
        entries.push_back(node);
        previous = node;
    }
    return entries;
}

/// @brief Concatenation helper for expected list contents.
[[nodiscard]] EntryList concat(EntryList first, const EntryList& second)
{
    first.insert(first.end(), second.begin(), second.end());
    return first;
}

/**
 * @brief The (limit 0) trampolineAlloc target whose window's exclusive lower
 *        bound is exactly @p lower: target = lower + 0x7fff0000.
 *
 * That inverse holds only when target >= 0x80000000 (below it the bound clamps
 * to 1) and target does not wrap. On Win32 the upper bound is then the
 * truncated constant 0xfff80000, so target must also stay below it for its own
 * block to be a candidate. Returns std::nullopt when the arena's address makes
 * the inverse impossible (the caller skips).
 */
[[nodiscard]] std::optional<std::uintptr_t> targetForLowerBound(std::uintptr_t lower) noexcept
{
    if (lower > (std::numeric_limits<std::uintptr_t>::max)() - cWindowBelow) {
        return std::nullopt;
    }
    const std::uintptr_t target = lower + cWindowBelow;
    if (target < 0x80000000u) {
        return std::nullopt;
    }
#if defined(_M_IX86)
    if (target >= 0xfff80000u) {
        return std::nullopt;
    }
#endif
    return target;
}

/// @brief A region that is busy for blockAlloc (committed, not free).
[[nodiscard]] FakeWin32Api::FakeRegion busy(std::uintptr_t base, std::size_t size) noexcept
{
    return {base, size, MEM_COMMIT, PAGE_READWRITE};
}

/// @brief A free region.
[[nodiscard]] FakeWin32Api::FakeRegion freeRegion(std::uintptr_t base, std::size_t size) noexcept
{
    return {base, size, MEM_FREE, PAGE_NOACCESS};
}

/// @brief Expects @p call to be blockAlloc's documented VirtualAlloc call at @p address.
void expectBlockAllocCall(const FakeWin32Api::VirtualAllocCall& call, std::uintptr_t address, std::size_t size)
{
    EXPECT_EQ(call.address, address);
    EXPECT_EQ(call.size, size);
    EXPECT_EQ(call.allocation_type, static_cast<DWORD>(MEM_COMMIT | MEM_RESERVE));
    EXPECT_EQ(call.protect, static_cast<DWORD>(PAGE_EXECUTE_READWRITE));
}

/// @brief Expects @p block to be chained in address order with null ends.
void expectChainedInAddressOrder(std::span<Trampoline> block)
{
    for (std::size_t i = 0; i < block.size(); ++i) {
        EXPECT_EQ(block[i].pPrevTrampoline, i == 0 ? nullptr : &block[i - 1]) << "entry " << i;
        EXPECT_EQ(block[i].pNextTrampoline, i + 1 == block.size() ? nullptr : &block[i + 1]) << "entry " << i;
    }
}

/**
 * @brief Fixture for tests that use gHooks / gFreeList: both start empty and
 *        the engine's real heads are restored afterwards, even on failure.
 */
class TrampolineListTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        _saved_hooks = gHooks;
        _saved_free_list = gFreeList;
        gHooks = nullptr;
        gFreeList = nullptr;
    }

    void TearDown() override
    {
        gHooks = _saved_hooks;
        gFreeList = _saved_free_list;
    }

    /// @brief Makes gFreeList exactly @p entries, in that order.
    static void seedFreeList(const EntryList& entries)
    {
        for (auto it = entries.rbegin(); it != entries.rend(); ++it) {
            listPrepend(gFreeList, **it);
        }
    }

    /// @brief Makes gHooks exactly @p entries, in that order.
    static void seedHooks(const EntryList& entries)
    {
        for (auto it = entries.rbegin(); it != entries.rend(); ++it) {
            listPrepend(gHooks, **it);
        }
    }

private:
    Trampoline* _saved_hooks = nullptr;
    Trampoline* _saved_free_list = nullptr;
};

class TrampolineAllocTests : public TrampolineListTest
{
};

class FindTrampolineInRangeTests : public TrampolineListTest
{
};

class TrampolineGetTests : public TrampolineListTest
{
};

class TrampolineFreeTests : public TrampolineListTest
{
};

// ---------------------------------------------------------------------------
// blockAlloc
// ---------------------------------------------------------------------------

TEST(BlockAllocTests, ProbesInDocumentedSpiralOrderAndStopsAtFirstFreeRegion)
{
    FakeWin32Api fake;
    const std::uintptr_t g = cFakeBase;
    fake.addRegion({g, cBlock, MEM_COMMIT, PAGE_EXECUTE_READ});  // offset 0: busy
    fake.addRegion({g - cBlock, cBlock, MEM_RESERVE, PAGE_NOACCESS});  // offset -1: busy
    fake.addRegion(freeRegion(g + cBlock, cBlock));  // offset +1: first free region
    fake.addRegion(freeRegion(g - 2 * cBlock, cBlock));  // offset -2: free, must not be reached
    TrampolineArena arena(entriesFor(cBlock));
    fake.queueAllocation(arena.bytesFrom(0, cBlock));

    // An unaligned target: the spiral starts at the target rounded down to the block.
    const auto block =
        blockAlloc(fake, fabricated(g + 0x123), fabricated(g - 0x100000), fabricated(g + 0x100000), cBlock);

    ASSERT_TRUE(block.has_value());
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {g, g - cBlock, g + cBlock}));
    ASSERT_EQ(fake.virtualAllocLog().size(), 1u);
    expectBlockAllocCall(fake.virtualAllocLog()[0], g + cBlock, cBlock);
    EXPECT_EQ(block->data(), &arena[0]);  // carves what virtualAlloc returned
    EXPECT_EQ(block->size(), cEntriesPerBlock);
    expectChainedInAddressOrder(*block);
}

TEST(BlockAllocTests, SpiralAlternatesBelowAndAboveUntilCandidateReachesLowerBound)
{
    FakeWin32Api fake;
    const std::uintptr_t g = cFakeBase;
    fake.addRegion(busy(g - 16 * cBlock, 32 * cBlock));  // everything near g is busy

    // Candidates g, g-1, g+1, g-2, g+2, g-3, g+3, g-4, g+4, then g-5 == lower:
    // the loop stops there even though g+5 would still be inside the window.
    const auto block = blockAlloc(fake, fabricated(g), fabricated(g - 5 * cBlock), fabricated(g + 0x100000), cBlock);

    EXPECT_FALSE(block.has_value());
    EXPECT_EQ(fake.virtualQueryLog(),
              (AddressLog {g,
                           g - cBlock,
                           g + cBlock,
                           g - 2 * cBlock,
                           g + 2 * cBlock,
                           g - 3 * cBlock,
                           g + 3 * cBlock,
                           g - 4 * cBlock,
                           g + 4 * cBlock}));
    EXPECT_TRUE(fake.virtualAllocLog().empty());
}

TEST(BlockAllocTests, SpiralStopsWhenCandidateReachesUpperBound)
{
    FakeWin32Api fake;
    const std::uintptr_t g = cFakeBase;
    fake.addRegion(busy(g - 16 * cBlock, 32 * cBlock));

    // g+2 == upper is not strictly inside, so the fifth candidate ends the search.
    const auto block = blockAlloc(fake, fabricated(g), fabricated(g - 0x100000), fabricated(g + 2 * cBlock), cBlock);

    EXPECT_FALSE(block.has_value());
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {g, g - cBlock, g + cBlock, g - 2 * cBlock}));
}

TEST(BlockAllocTests, FirstCandidateOnWindowBoundMakesNoQuery)
{
    FakeWin32Api fake;
    const std::uintptr_t g = cFakeBase;
    fake.addRegion(freeRegion(g - 16 * cBlock, 32 * cBlock));

    // The rounded-down target equals the exclusive lower bound.
    const auto block = blockAlloc(fake, fabricated(g + 0x10), fabricated(g), fabricated(g + 0x100000), cBlock);

    EXPECT_FALSE(block.has_value());
    EXPECT_TRUE(fake.virtualQueryLog().empty());
    EXPECT_TRUE(fake.virtualAllocLog().empty());
}

TEST(BlockAllocTests, VirtualQueryFailureEndsSearch)
{
    FakeWin32Api fake;
    const std::uintptr_t g = cFakeBase;
    fake.addRegion(busy(g, cBlock));
    // nothing scripted at g-1: that query fails
    fake.addRegion(freeRegion(g + cBlock, cBlock));  // free, but never reached
    TrampolineArena arena(entriesFor(cBlock));
    fake.queueAllocation(arena.bytesFrom(0, cBlock));

    const auto block = blockAlloc(fake, fabricated(g), fabricated(g - 0x100000), fabricated(g + 0x100000), cBlock);

    EXPECT_FALSE(block.has_value());
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {g, g - cBlock}));
    EXPECT_TRUE(fake.virtualAllocLog().empty());
}

TEST(BlockAllocTests, FreeRegionSmallerThanBlockIsSkipped)
{
    constexpr std::size_t cBigBlock = 2 * cBlock;
    FakeWin32Api fake;
    const std::uintptr_t g = cFakeBase;  // a multiple of cBigBlock
    fake.addRegion(freeRegion(g, cBigBlock / 2));  // free but too small
    fake.addRegion(busy(g + cBigBlock / 2, cBigBlock / 2));
    fake.addRegion(busy(g - cBigBlock, cBigBlock));
    fake.addRegion(freeRegion(g + cBigBlock, cBigBlock));
    TrampolineArena arena(entriesFor(cBigBlock));
    fake.queueAllocation(arena.bytesFrom(0, cBigBlock));

    const auto block = blockAlloc(fake, fabricated(g), fabricated(g - 0x100000), fabricated(g + 0x100000), cBigBlock);

    ASSERT_TRUE(block.has_value());
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {g, g - cBigBlock, g + cBigBlock}));
    ASSERT_EQ(fake.virtualAllocLog().size(), 1u);
    expectBlockAllocCall(fake.virtualAllocLog()[0], g + cBigBlock, cBigBlock);
    EXPECT_EQ(block->size(), cBigBlock / sizeof(Trampoline));
    expectChainedInAddressOrder(*block);
}

TEST(BlockAllocTests, VirtualAllocFailureContinuesSpiral)
{
    FakeWin32Api fake;
    const std::uintptr_t g = cFakeBase;
    fake.addRegion(freeRegion(g, cBlock));  // free, but the allocation fails
    fake.addRegion(busy(g - cBlock, cBlock));
    fake.addRegion(freeRegion(g + cBlock, cBlock));
    TrampolineArena arena(entriesFor(cBlock));
    fake.queueAllocation({});  // first virtualAlloc fails
    fake.queueAllocation(arena.bytesFrom(0, cBlock));

    const auto block = blockAlloc(fake, fabricated(g), fabricated(g - 0x100000), fabricated(g + 0x100000), cBlock);

    ASSERT_TRUE(block.has_value());
    EXPECT_EQ(block->data(), &arena[0]);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {g, g - cBlock, g + cBlock}));
    ASSERT_EQ(fake.virtualAllocLog().size(), 2u);
    expectBlockAllocCall(fake.virtualAllocLog()[0], g, cBlock);
    expectBlockAllocCall(fake.virtualAllocLog()[1], g + cBlock, cBlock);
}

TEST(BlockAllocTests, BlockSmallerThanOneTrampolineFailsWithoutQuerying)
{
    for (const std::size_t block_size : {std::size_t {0}, sizeof(Trampoline) - 1}) {
        FakeWin32Api fake;
        fake.addRegion(freeRegion(cFakeBase - 0x100000, 0x200000));

        const auto block = blockAlloc(fake,
                                      fabricated(cFakeBase),
                                      fabricated(cFakeBase - 0x100000),
                                      fabricated(cFakeBase + 0x100000),
                                      block_size);

        EXPECT_FALSE(block.has_value()) << "block_size " << block_size;
        EXPECT_TRUE(fake.virtualQueryLog().empty()) << "block_size " << block_size;
        EXPECT_TRUE(fake.virtualAllocLog().empty()) << "block_size " << block_size;
    }
}

TEST(BlockAllocTests, BlockOfExactlyOneTrampolineHasNullLinks)
{
    constexpr std::size_t cOneEntry = sizeof(Trampoline);
    FakeWin32Api fake;
    // A multiple of the block size, so the target is its own first candidate.
    const std::uintptr_t g = cFakeBase / cOneEntry * cOneEntry;
    fake.addRegion(freeRegion(g, cBlock));
    TrampolineArena arena(1);
    arena[0].pPrevTrampoline = &arena[0];  // garbage the zero fill must clear
    arena[0].pNextTrampoline = &arena[0];
    fake.queueAllocation(arena.bytesFrom(0, cOneEntry));

    const auto block = blockAlloc(fake, fabricated(g), fabricated(g - 0x100000), fabricated(g + 0x100000), cOneEntry);

    ASSERT_TRUE(block.has_value());
    ASSERT_EQ(block->size(), 1u);
    EXPECT_EQ(block->data(), &arena[0]);
    EXPECT_EQ(arena[0].pPrevTrampoline, nullptr);
    EXPECT_EQ(arena[0].pNextTrampoline, nullptr);
}

// ---------------------------------------------------------------------------
// findTrampolineInRange
// ---------------------------------------------------------------------------

TEST_F(FindTrampolineInRangeTests, BoundsAreStrict)
{
    TrampolineArena arena(3);
    seedFreeList(arena.range(0, 3));
    const auto* const lower = reinterpret_cast<const std::byte*>(&arena[0]);
    const auto* const upper = reinterpret_cast<const std::byte*>(&arena[2]);

    // arena[0] sits exactly on lower and arena[2] exactly on upper: neither is taken.
    EXPECT_EQ(findTrampolineInRange(lower, upper), &arena[1]);
    EXPECT_EQ(arena[1].pPrevTrampoline, nullptr);  // unlinked by findTrampolineInRange itself
    EXPECT_EQ(arena[1].pNextTrampoline, nullptr);
    EXPECT_EQ(walk(gFreeList), (EntryList {&arena[0], &arena[2]}));

    EXPECT_EQ(findTrampolineInRange(lower, upper), nullptr);
    EXPECT_EQ(walk(gFreeList), (EntryList {&arena[0], &arena[2]}));
}

TEST_F(FindTrampolineInRangeTests, TakesFirstInRangeEntryInListOrder)
{
    TrampolineArena arena(3);
    seedFreeList({&arena[2], &arena[0], &arena[1]});
    const auto* const lower = reinterpret_cast<const std::byte*>(&arena[0]) - 1;
    const auto* const upper = reinterpret_cast<const std::byte*>(&arena[2]) + 1;

    EXPECT_EQ(findTrampolineInRange(lower, upper), &arena[2]);  // the head
    EXPECT_EQ(walk(gFreeList), (EntryList {&arena[0], &arena[1]}));
}

TEST_F(FindTrampolineInRangeTests, EmptyFreeListGivesNull)
{
    EXPECT_EQ(findTrampolineInRange(fabricated(1), fabricated((std::numeric_limits<std::uintptr_t>::max)())), nullptr);
    EXPECT_EQ(gFreeList, nullptr);
}

// ---------------------------------------------------------------------------
// trampolineAlloc
// ---------------------------------------------------------------------------

TEST_F(TrampolineAllocTests, FreeListSurvivesBlockAllocFailure)
{
    // Regression test for ARCHITECTURE.md section 9. The pre-fix
    // TrampolineAlloc (git show d133711:mhook/src/mhook.cpp) did
    //     g_pFreeList = BlockAlloc(api, pSystemFunction, pLower, pUpper);
    // unconditionally, so a failed BlockAlloc set the head to NULL and dropped
    // every existing free entry; with that code the walk below would be empty.
    TrampolineArena arena(3);
    const EntryList seeded = arena.range(0, 3);
    seedFreeList(seeded);
    // Every seeded entry lies below the window's lower bound.
    const auto target = targetForLowerBound(addressOf(&arena[2]) + sizeof(Trampoline) / 2);
    if (!target) {
        GTEST_SKIP() << "test arena address leaves no room for an out-of-window target";
    }
    const std::uintptr_t candidate = *target / cBlock * cBlock;
    FakeWin32Api fake;
    fake.addRegion(freeRegion(candidate, cBlock));
    fake.queueAllocation({});  // the only free candidate's virtualAlloc fails

    Trampoline* const trampoline = trampolineAlloc(fake, fabricated(*target), 0, 0, cBlock);

    EXPECT_EQ(trampoline, nullptr);
    EXPECT_EQ(fake.virtualAllocLog().size(), 1u);  // blockAlloc really ran and failed
    EXPECT_EQ(walk(gFreeList), seeded) << "pre-existing free-list entries must survive a blockAlloc failure";
    EXPECT_EQ(gHooks, nullptr);
}

TEST_F(TrampolineAllocTests, FreeListSurvivesWhenNoCandidateCanBeQueried)
{
    TrampolineArena arena(2);
    const EntryList seeded = arena.range(0, 2);
    seedFreeList(seeded);
    const auto target = targetForLowerBound(addressOf(&arena[1]) + sizeof(Trampoline) / 2);
    if (!target) {
        GTEST_SKIP() << "test arena address leaves no room for an out-of-window target";
    }
    FakeWin32Api fake;  // default: every virtualQuery fails

    EXPECT_EQ(trampolineAlloc(fake, fabricated(*target), 0, 0, cBlock), nullptr);

    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {*target / cBlock * cBlock}));
    EXPECT_EQ(walk(gFreeList), seeded);
    EXPECT_EQ(gHooks, nullptr);
}

TEST_F(TrampolineAllocTests, NewBlockIsSplicedBeforeOldEntriesAndFirstInWindowEntryIsUsed)
{
    // Entries 0 and 1 are pre-existing (out of window); the new block is carved
    // from entry 2 onwards, which is inside the window.
    TrampolineArena arena(2 + entriesFor(cBlock));
    const EntryList old_entries = arena.range(0, 2);
    seedFreeList(old_entries);
    const auto target = targetForLowerBound(addressOf(&arena[1]) + sizeof(Trampoline) / 2);
    if (!target) {
        GTEST_SKIP() << "test arena address leaves no room for an out-of-window target";
    }
    const std::uintptr_t candidate = *target / cBlock * cBlock;
    FakeWin32Api fake;
    fake.addRegion(freeRegion(candidate, cBlock));
    fake.queueAllocation(arena.bytesFrom(2, cBlock));

    Trampoline* const trampoline = trampolineAlloc(fake, fabricated(*target), 0, 0, cBlock);

    ASSERT_EQ(trampoline, &arena[2]);  // first entry of the new block
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {candidate}));
    ASSERT_EQ(fake.virtualAllocLog().size(), 1u);
    expectBlockAllocCall(fake.virtualAllocLog()[0], candidate, cBlock);
    EXPECT_EQ(walk(gHooks), (EntryList {&arena[2]}));
    // The returned entry left gFreeList; the rest of the block precedes the old entries.
    EXPECT_EQ(walk(gFreeList), concat(arena.range(3, cEntriesPerBlock - 1), old_entries));
}

TEST_F(TrampolineAllocTests, OldFreeListHeadIsLinkedBackToNewBlock)
{
    // Ruling D2 regression: the pre-fix code spliced the block in front of the
    // free list without setting the old head's pPrevTrampoline, so removing
    // that old head later left the block's last entry pointing at it.
    TrampolineArena arena(1 + entriesFor(cBlock));
    Trampoline& old_head = arena[0];
    seedFreeList({&old_head});
    const auto target = targetForLowerBound(addressOf(&old_head) + sizeof(Trampoline) / 2);
    if (!target) {
        GTEST_SKIP() << "test arena address leaves no room for an out-of-window target";
    }
    FakeWin32Api fake;
    fake.addRegion(freeRegion(*target / cBlock * cBlock, cBlock));
    fake.queueAllocation(arena.bytesFrom(1, cBlock));
    Trampoline& block_last = arena[cEntriesPerBlock];

    ASSERT_EQ(trampolineAlloc(fake, fabricated(*target), 0, 0, cBlock), &arena[1]);

    EXPECT_EQ(block_last.pNextTrampoline, &old_head);
    EXPECT_EQ(old_head.pPrevTrampoline, &block_last);

    listRemove(gFreeList, old_head);

    EXPECT_EQ(block_last.pNextTrampoline, nullptr) << "block's last entry still points at the removed entry";
    EXPECT_EQ(walk(gFreeList), arena.range(2, cEntriesPerBlock - 1));
}

TEST_F(TrampolineAllocTests, ReusesInWindowFreeEntryWithoutAllocating)
{
    TrampolineArena arena(2);
    Trampoline& free_entry = arena[0];
    Trampoline& existing_hook = arena[1];
    seedFreeList({&free_entry});
    seedHooks({&existing_hook});
    const auto target = targetForLowerBound(addressOf(&free_entry) - 8);
    if (!target) {
        GTEST_SKIP() << "test arena address leaves no room for the target";
    }
    FakeWin32Api fake;

    EXPECT_EQ(trampolineAlloc(fake, fabricated(*target), 0, 0, cBlock), &free_entry);

    EXPECT_TRUE(fake.virtualQueryLog().empty());
    EXPECT_TRUE(fake.virtualAllocLog().empty());
    EXPECT_EQ(gFreeList, nullptr);
    EXPECT_EQ(walk(gHooks), (EntryList {&free_entry, &existing_hook}));  // prepended
}

TEST_F(TrampolineAllocTests, LimitUpRaisesLowerBound)
{
    TrampolineArena arena(2);
    seedFreeList(arena.range(0, 2));
    // With limit_up 0 both entries are in the window and arena[0] (the head) would be taken.
    const auto target = targetForLowerBound(addressOf(&arena[0]) - 8);
    if (!target) {
        GTEST_SKIP() << "test arena address leaves no room for the target";
    }
    FakeWin32Api fake;
    // lower = arena[0] - 8 + sizeof(Trampoline): above arena[0], below arena[1].
    const auto limit_up = static_cast<std::int64_t>(sizeof(Trampoline));

    EXPECT_EQ(trampolineAlloc(fake, fabricated(*target), limit_up, 0, cBlock), &arena[1]);

    EXPECT_EQ(walk(gFreeList), (EntryList {&arena[0]}));
    EXPECT_TRUE(fake.virtualAllocLog().empty());
}

TEST_F(TrampolineAllocTests, LowerBoundClampsToOneForTargetsBelowTwoGigabytes)
{
    // target - 0x7fff0000 would wrap; the bound is clamped to 1 instead. The
    // spiral visits 0x3000, 0x2000, 0x4000, 0x1000, 0x5000 and stops at 0,
    // which is not above 1. Without the clamp no candidate would be queried.
    FakeWin32Api fake;
    fake.addRegion(busy(0, 0x100000));

    EXPECT_EQ(trampolineAlloc(fake, fabricated(0x3456), 0, 0, cBlock), nullptr);

    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {0x3000, 0x2000, 0x4000, 0x1000, 0x5000}));
    EXPECT_EQ(gFreeList, nullptr);
    EXPECT_EQ(gHooks, nullptr);
}

#if defined(_M_X64)

// The window-edge tests below use a block as large as the window's half-width,
// so the spiral reaches the edge in one or two steps; the addresses need more
// than 32 bits, hence x64 only.

TEST_F(TrampolineAllocTests, LowerBoundIsTargetMinus7FFF0000Exclusive)
{
    constexpr std::size_t cHugeBlock = cWindowBelow;
    const std::uintptr_t target = cHugeBlock * 0x100;
    FakeWin32Api fake;
    fake.addRegion(busy(target - 3 * cHugeBlock, 6 * cHugeBlock));

    // Second candidate target - 0x7fff0000 is exactly the lower bound.
    EXPECT_EQ(trampolineAlloc(fake, fabricated(target), 0, 0, cHugeBlock), nullptr);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {target}));
}

TEST_F(TrampolineAllocTests, NegativeLimitUpLowersLowerBound)
{
    constexpr std::size_t cHugeBlock = cWindowBelow;
    const std::uintptr_t target = cHugeBlock * 0x100;
    FakeWin32Api fake;
    fake.addRegion(busy(target - 3 * cHugeBlock, 6 * cHugeBlock));

    // lower = target - 1 - 0x7fff0000 admits the second candidate; the third
    // (target + 0x7fff0000) is beyond the upper bound target + 0x7ff80000.
    EXPECT_EQ(trampolineAlloc(fake, fabricated(target), -1, 0, cHugeBlock), nullptr);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {target, target - cHugeBlock}));
}

TEST_F(TrampolineAllocTests, UpperBoundIsTargetPlus7FF80000Exclusive)
{
    constexpr std::size_t cHugeBlock = cWindowAbove;
    const std::uintptr_t target = cHugeBlock * 0x100;
    FakeWin32Api fake;
    fake.addRegion(busy(target - 3 * cHugeBlock, 6 * cHugeBlock));

    // target - 0x7ff80000 is inside (lower is target - 0x7fff0000); the third
    // candidate target + 0x7ff80000 is exactly the upper bound.
    EXPECT_EQ(trampolineAlloc(fake, fabricated(target), 0, 0, cHugeBlock), nullptr);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {target, target - cHugeBlock}));
}

TEST_F(TrampolineAllocTests, PositiveLimitDownRaisesUpperBound)
{
    constexpr std::size_t cHugeBlock = cWindowAbove;
    const std::uintptr_t target = cHugeBlock * 0x100;
    FakeWin32Api fake;
    fake.addRegion(busy(target - 3 * cHugeBlock, 6 * cHugeBlock));

    // upper = target + 1 + 0x7ff80000 admits the third candidate; the fourth
    // (target - 2 * 0x7ff80000) is below the lower bound.
    EXPECT_EQ(trampolineAlloc(fake, fabricated(target), 0, 1, cHugeBlock), nullptr);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {target, target - cHugeBlock, target + cHugeBlock}));
}

TEST_F(TrampolineAllocTests, NegativeLimitDownExcludesFreeEntryAboveNarrowedUpperBound)
{
    // On Win32 a target this close below a heap entry would make the upper
    // bound clamp to 0xfff80000 instead, so limit_down has no visible effect.
    TrampolineArena arena(2);
    seedFreeList({&arena[1], &arena[0]});  // arena[1] is the head
    const std::uintptr_t upper = addressOf(&arena[1]) + 8;  // with limit_down 0 both entries are inside
    if (upper < cWindowAbove + 0x80000000u) {
        GTEST_SKIP() << "test arena address too low for this window";
    }
    const std::uintptr_t target = upper - cWindowAbove;
    FakeWin32Api fake;
    // upper becomes arena[1] + 8 - sizeof(Trampoline): above arena[0], below arena[1].
    const auto limit_down = -static_cast<std::int64_t>(sizeof(Trampoline));

    EXPECT_EQ(trampolineAlloc(fake, fabricated(target), 0, limit_down, cBlock), &arena[0]);

    EXPECT_EQ(walk(gFreeList), (EntryList {&arena[1]}));
    EXPECT_TRUE(fake.virtualAllocLog().empty());
}

#elif defined(_M_IX86)

TEST_F(TrampolineAllocTests, UpperBoundClampsToFFF80000ForTargetsAboveTwoGigabytes)
{
    // On Win32 the 64-bit constants truncate: a target at or above 0x80000000
    // gets the fixed upper bound 0xfff80000 rather than target + 0x7ff80000
    // (which would wrap). The third candidate, 0xfff80000, is exactly on it.
    constexpr std::size_t cStep = 0x10000;
    const std::uintptr_t target = 0xfff70000u;
    FakeWin32Api fake;
    fake.addRegion(busy(0xfff00000u, 0xf0000));

    EXPECT_EQ(trampolineAlloc(fake, fabricated(target), 0, 0, cStep), nullptr);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {target, target - cStep}));
}

#endif

// ---------------------------------------------------------------------------
// trampolineGet
// ---------------------------------------------------------------------------

TEST_F(TrampolineGetTests, FindsHookByCodeTrampolineAddress)
{
    TrampolineArena arena(2);
    seedHooks(arena.range(0, 2));

    EXPECT_EQ(trampolineGet(TrampolineAddress {arena[1].codeTrampoline.data()}), &arena[1]);
    EXPECT_EQ(trampolineGet(TrampolineAddress {arena[0].codeTrampoline.data()}), &arena[0]);
    EXPECT_EQ(walk(gHooks), arena.range(0, 2));  // lookup does not unlink
}

TEST_F(TrampolineGetTests, OtherAddressesAreNotFound)
{
    TrampolineArena arena(2);
    seedHooks({&arena[0]});
    seedFreeList({&arena[1]});

    // Other buffers or the entry's own start are not the trampoline address.
    EXPECT_EQ(trampolineGet(TrampolineAddress {arena[0].codeJumpToHookFunction.data()}), nullptr);
    EXPECT_EQ(trampolineGet(TrampolineAddress {arena[0].codeUntouched.data()}), nullptr);
    EXPECT_EQ(trampolineGet(TrampolineAddress::fromPointer(&arena[0])), nullptr);
    EXPECT_EQ(trampolineGet(TrampolineAddress {arena[0].codeTrampoline.data() + 1}), nullptr);
    // Entries on the free list are not hooks.
    EXPECT_EQ(trampolineGet(TrampolineAddress {arena[1].codeTrampoline.data()}), nullptr);
    EXPECT_EQ(trampolineGet(TrampolineAddress {}), nullptr);
}

TEST_F(TrampolineGetTests, EmptyHookListGivesNull)
{
    TrampolineArena arena(1);
    EXPECT_EQ(trampolineGet(TrampolineAddress {arena[0].codeTrampoline.data()}), nullptr);
}

// ---------------------------------------------------------------------------
// trampolineFree (the parameter is never_used: true returns the entry to
// gFreeList, false leaks it; the opposite sense of the task spec's wasUsed)
// ---------------------------------------------------------------------------

TEST_F(TrampolineFreeTests, UsedTrampolineIsLeakedNotRecycled)
{
    TrampolineArena arena(3);
    Trampoline& used = arena[1];
    seedHooks({&arena[0], &used, &arena[2]});
    TrampolineArena free_arena(1);
    seedFreeList({&free_arena[0]});

    trampolineFree(used, /*never_used=*/false);

    EXPECT_EQ(walk(gHooks), (EntryList {&arena[0], &arena[2]}));
    EXPECT_EQ(walk(gFreeList), (EntryList {&free_arena[0]}));
    EXPECT_EQ(used.pPrevTrampoline, nullptr);
    EXPECT_EQ(used.pNextTrampoline, nullptr);
}

TEST_F(TrampolineFreeTests, NeverUsedTrampolineReturnsToFreeList)
{
    TrampolineArena arena(3);
    Trampoline& unused = arena[0];
    seedHooks({&unused, &arena[1]});
    seedFreeList({&arena[2]});

    trampolineFree(unused, /*never_used=*/true);

    EXPECT_EQ(walk(gHooks), (EntryList {&arena[1]}));
    EXPECT_EQ(walk(gFreeList), (EntryList {&unused, &arena[2]}));  // the new head
}

TEST_F(TrampolineFreeTests, NeverUsedTrampolineMayBeTheOnlyEntry)
{
    TrampolineArena arena(1);
    seedHooks({&arena[0]});

    trampolineFree(arena[0], /*never_used=*/true);

    EXPECT_EQ(gHooks, nullptr);
    EXPECT_EQ(walk(gFreeList), (EntryList {&arena[0]}));
}

// ---------------------------------------------------------------------------
// decodableCodeSize (deferred from story 02.0)
// ---------------------------------------------------------------------------

constexpr std::uintptr_t cCodePage = cFakeBase;
constexpr std::uintptr_t cNextPage = cCodePage + 0x1000;

TEST(DecodableCodeSizeTests, FirstQueryFailureFallsBackToMaxCodeBytes)
{
    FakeWin32Api fake;
    EXPECT_EQ(decodableCodeSize(fake, fabricated(cCodePage + 0x10)), cMaxCodeBytes);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {cCodePage + 0x10}));
}

TEST(DecodableCodeSizeTests, LargeRegionGivesMaxCodeBytesAfterOneQuery)
{
    FakeWin32Api fake;
    fake.addRegion({cCodePage, 0x10000, MEM_COMMIT, PAGE_EXECUTE_READ});
    EXPECT_EQ(decodableCodeSize(fake, fabricated(cCodePage + 0x10)), cMaxCodeBytes);
    EXPECT_EQ(fake.virtualQueryLog().size(), 1u);
}

TEST(DecodableCodeSizeTests, ExactlyMaxCodeBytesBeforeRegionEndNeedsOneQuery)
{
    FakeWin32Api fake;
    fake.addRegion({cCodePage, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READ});
    EXPECT_EQ(decodableCodeSize(fake, fabricated(cNextPage - cMaxCodeBytes)), cMaxCodeBytes);
    EXPECT_EQ(fake.virtualQueryLog().size(), 1u);
}

TEST(DecodableCodeSizeTests, StopsAtRegionEndWhenNextRegionIsNotCommitted)
{
    FakeWin32Api fake;
    fake.addRegion({cCodePage, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READ});
    fake.addRegion({cNextPage, 0x1000, MEM_RESERVE, PAGE_NOACCESS});
    EXPECT_EQ(decodableCodeSize(fake, fabricated(cNextPage - 3)), 3u);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {cNextPage - 3, cNextPage}));
}

TEST(DecodableCodeSizeTests, StopsAtRegionEndWhenNextQueryFails)
{
    FakeWin32Api fake;
    fake.addRegion({cCodePage, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READ});
    EXPECT_EQ(decodableCodeSize(fake, fabricated(cNextPage - 3)), 3u);
}

TEST(DecodableCodeSizeTests, StraddlesTwoCommittedRegions)
{
    FakeWin32Api fake;
    fake.addRegion({cCodePage, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READ});
    fake.addRegion({cNextPage, 0x1000, MEM_COMMIT, PAGE_READONLY});  // different protection, still readable
    EXPECT_EQ(decodableCodeSize(fake, fabricated(cNextPage - 3)), cMaxCodeBytes);
    EXPECT_EQ(fake.virtualQueryLog(), (AddressLog {cNextPage - 3, cNextPage}));
}

TEST(DecodableCodeSizeTests, StopsBeforeGuardPage)
{
    FakeWin32Api fake;
    fake.addRegion({cCodePage, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READ});
    fake.addRegion({cNextPage, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READ | PAGE_GUARD});
    EXPECT_EQ(decodableCodeSize(fake, fabricated(cNextPage - 3)), 3u);
}

TEST(DecodableCodeSizeTests, StopsBeforeNoAccessPage)
{
    FakeWin32Api fake;
    fake.addRegion({cCodePage, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READ});
    fake.addRegion({cNextPage, 0x1000, MEM_COMMIT, PAGE_NOACCESS});
    EXPECT_EQ(decodableCodeSize(fake, fabricated(cNextPage - 3)), 3u);
}

TEST(DecodableCodeSizeTests, UnreadableTargetGivesZero)
{
    const FakeWin32Api::FakeRegion unreadable[] = {
        {cCodePage, 0x1000, MEM_RESERVE, PAGE_NOACCESS},
        {cCodePage, 0x1000, MEM_FREE, PAGE_NOACCESS},
        {cCodePage, 0x1000, MEM_COMMIT, PAGE_NOACCESS},
        {cCodePage, 0x1000, MEM_COMMIT, PAGE_EXECUTE_READ | PAGE_GUARD},
    };
    for (const FakeWin32Api::FakeRegion& region : unreadable) {
        FakeWin32Api fake;
        fake.addRegion(region);
        EXPECT_EQ(decodableCodeSize(fake, fabricated(cCodePage + 0x10)), 0u)
            << "state 0x" << std::hex << region.state << " protect 0x" << region.protect;
        EXPECT_EQ(fake.virtualQueryLog().size(), 1u);
    }
}

}  // namespace
}  // namespace mhook::detail
