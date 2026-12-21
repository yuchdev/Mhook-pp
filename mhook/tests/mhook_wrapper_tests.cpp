#include <cstddef>

#include <optional>
#include <utility>

#include <gtest/gtest.h>
#include <mhook/mhook.hpp>

#include "mhook_internal.h"

// Unit tests for milestone 0006 story 02.0: the C++20 wrapper
// mhook/include/mhook/mhook.hpp (mhook::Hook, mhook::SetHook).
//
// Type:       unit. Each test hooks its own local noinline function through
//             the wrapper, which calls the real Mhook_SetHook/Mhook_Unhook;
//             no Win32 API is hooked (ruling D8; the real-function proof is
//             story 03.0, mhook_integration_tests).
// Scenarios:  SetHook installs (calls reach the hook, the trampoline reaches
//             the original); destroying the Hook unhooks and restores the
//             slot; move construction and move assignment transfer
//             ownership; a moved-from Hook unhooks nothing; self-move keeps
//             the hook; null inputs give HookError::SetHookFailed.
//             Regressions for the 0006 security review (findings 1 and 2):
//             the Hook unhooks by its stored trampoline, so an overwritten
//             slot still unhooks and keeps the caller's value, and
//             OriginalFunction() never reads the slot; Reset() reports the
//             result and keeps ownership on failure; hooks on different
//             targets can be destroyed in any order.
// Boundaries: ownership is observed through behaviour (which function a call
//             reaches) plus the slot's value; whether Mhook_Unhook itself
//             was called is not intercepted.
// On failure, first check: if SetHook fails on a valid target, the
//             disassembly of Probe<N>::target in that configuration (it must
//             start with at least 5 bytes mhook can relocate; see Probe);
//             otherwise the move operations and Hook::unhookOwned in
//             mhook.hpp.

namespace
{

/// The signature shared by Probe<N>::target and Probe<N>::hook.
using ProbeFunction = int (*)(int* target_calls, int value);

/**
 * @brief A hookable target and a hook, unique per test.
 *
 * Each test uses its own N, so no two tests hook the same code. The bodies
 * differ by N, so /OPT:ICF cannot fold the instantiations together, and each
 * target increments a counter and computes its result, which gives at least
 * the 5 bytes of patchable code a hook needs.
 *
 * The target counts its calls through a pointer parameter, not by touching
 * target_calls directly: on x64 a global access is RIP-relative, and mhook's
 * relocator accepts only a 64-bit `mov`/`lea` with a RIP-relative operand in
 * the bytes it overwrites (isSupportedRipRelative), so the 32-bit
 * `inc dword ptr [rip+disp32]` (Release) or `mov eax, [rip+disp32]` (ASan
 * Debug) at the function start makes SetHook fail. That is an existing engine limit, not something these tests cover.
 */
template<int N>
struct Probe
{
    static inline int target_calls = 0;
    static inline int hook_calls = 0;

    __declspec(noinline) static int target(int* calls, int value)
    {
        ++*calls;
        return value * (N + 3) + N;
    }

    /// Counts in hook_calls; the target's counter argument is ignored.
    __declspec(noinline) static int hook(int* /*calls*/, int value)
    {
        ++hook_calls;
        return -(value + 1000 * (N + 1));
    }

    /// What target(value) returns when it is not hooked.
    static constexpr int originalResult(int value) { return value * (N + 3) + N; }
    /// What a call to target(value) returns when it is hooked.
    static constexpr int hookedResult(int value) { return -(value + 1000 * (N + 1)); }

    static PVOID targetAddress() { return reinterpret_cast<PVOID>(&target); }
    static PVOID hookAddress() { return reinterpret_cast<PVOID>(&hook); }

    static void resetCounts()
    {
        target_calls = 0;
        hook_calls = 0;
    }
};

/// @brief Calls @p function (P::target, a trampoline or a restored slot) with
///        P's target counter, through a volatile pointer, so the optimiser
///        cannot inline or constant-fold the call in Release.
template<class P>
__declspec(noinline) int callThrough(PVOID function, int value)
{
    const ProbeFunction volatile fn = reinterpret_cast<ProbeFunction>(function);
    return fn(&P::target_calls, value);
}

/// @brief The address Mhook_Unhook writes back: the target after mhook has
///        followed its jump stubs (for example an incremental-linking thunk).
PVOID restoredAddress(PVOID target)
{
    return mhook::detail::skipJumps(static_cast<std::byte*>(target));
}

/// @brief A call to P::target reaches the hook, not the original code.
template<class P>
void expectHooked()
{
    P::resetCounts();
    EXPECT_EQ(callThrough<P>(P::targetAddress(), 7), P::hookedResult(7));
    EXPECT_EQ(P::hook_calls, 1);
    EXPECT_EQ(P::target_calls, 0);
}

/// @brief A call to P::target runs the original code, and the hook is not reached.
template<class P>
void expectUnhooked()
{
    P::resetCounts();
    EXPECT_EQ(callThrough<P>(P::targetAddress(), 7), P::originalResult(7));
    EXPECT_EQ(P::target_calls, 1);
    EXPECT_EQ(P::hook_calls, 0);
}

/// @brief After unhooking: @p slot holds the original address again and both
///        it and the target run the original code.
template<class P>
void expectRestored(PVOID slot)
{
    EXPECT_EQ(slot, restoredAddress(P::targetAddress()));
    expectUnhooked<P>();
    P::resetCounts();
    EXPECT_EQ(callThrough<P>(slot, 7), P::originalResult(7));
    EXPECT_EQ(P::target_calls, 1);
    EXPECT_EQ(P::hook_calls, 0);
}

}  // namespace

TEST(MhookWrapperTests, SetHookSucceedsAndDestructorUnhooks)
{
    using P = Probe<1>;
    expectUnhooked<P>();
    PVOID original = P::targetAddress();
    {
        auto result = mhook::SetHook(&original, P::hookAddress());
        ASSERT_TRUE(result.has_value());
        // the slot now holds the trampoline, which OriginalFunction() reports
        EXPECT_NE(original, P::targetAddress());
        EXPECT_NE(original, nullptr);
        EXPECT_EQ(result->OriginalFunction(), original);

        expectHooked<P>();
        // calling through the trampoline runs the original code
        P::resetCounts();
        EXPECT_EQ(callThrough<P>(result->OriginalFunction(), 7), P::originalResult(7));
        EXPECT_EQ(P::target_calls, 1);
        EXPECT_EQ(P::hook_calls, 0);
    }
    expectRestored<P>(original);
}

TEST(MhookWrapperTests, MoveConstructorTransfersOwnership)
{
    using P = Probe<2>;
    PVOID original = P::targetAddress();
    std::optional<mhook::Hook> owner;
    PVOID trampoline = nullptr;
    {
        auto result = mhook::SetHook(&original, P::hookAddress());
        ASSERT_TRUE(result.has_value());
        trampoline = result->OriginalFunction();
        owner.emplace(std::move(*result));
        // the moved-from Hook owns nothing; the new one owns the hook
        EXPECT_EQ(result->OriginalFunction(), nullptr);  // NOLINT(bugprone-use-after-move): the state under test
        EXPECT_EQ(owner->OriginalFunction(), trampoline);
    }
    // destroying the moved-from Hook left the hook and the slot alone
    EXPECT_EQ(original, trampoline);
    expectHooked<P>();

    owner.reset();
    expectRestored<P>(original);
}

TEST(MhookWrapperTests, MoveAssignmentUnhooksPreviouslyOwnedHook)
{
    using P = Probe<5>;
    using Q = Probe<6>;
    PVOID p_original = P::targetAddress();
    PVOID q_original = Q::targetAddress();
    {
        auto p_result = mhook::SetHook(&p_original, P::hookAddress());
        ASSERT_TRUE(p_result.has_value());
        auto q_result = mhook::SetHook(&q_original, Q::hookAddress());
        ASSERT_TRUE(q_result.has_value());
        const PVOID q_trampoline = q_result->OriginalFunction();

        mhook::Hook& target = *p_result;
        target = std::move(*q_result);
        // P's hook was released by the assignment, Q's moved over
        expectRestored<P>(p_original);
        EXPECT_EQ(target.OriginalFunction(), q_trampoline);
        EXPECT_EQ(q_result->OriginalFunction(), nullptr);  // NOLINT(bugprone-use-after-move): the state under test
        expectHooked<Q>();
    }
    expectRestored<Q>(q_original);
}

TEST(MhookWrapperTests, SelfMoveAssignmentIsSafe)
{
    using P = Probe<3>;
    PVOID original = P::targetAddress();
    {
        auto result = mhook::SetHook(&original, P::hookAddress());
        ASSERT_TRUE(result.has_value());
        mhook::Hook hook {std::move(*result)};
        const PVOID trampoline = hook.OriginalFunction();

        // through a reference, so GCC/Clang -Wself-move does not reject the test itself
        mhook::Hook& same = hook;
        hook = std::move(same);
        // still owning and still installed: self-move did not unhook
        EXPECT_EQ(hook.OriginalFunction(), trampoline);
        EXPECT_EQ(original, trampoline);
        expectHooked<P>();
    }
    expectRestored<P>(original);
}

TEST(MhookWrapperTests, DefaultConstructedHookOwnsNothing)
{
    const mhook::Hook hook;
    EXPECT_EQ(hook.OriginalFunction(), nullptr);
}

// Ruling D3: a null target makes Mhook_SetHook return FALSE instead of crashing.
TEST(MhookWrapperTests, SetHookFailureReturnsUnexpectedError)
{
    using P = Probe<4>;
    PVOID original = nullptr;
    const auto result = mhook::SetHook(&original, P::hookAddress());
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), mhook::HookError::SetHookFailed);
    EXPECT_EQ(original, nullptr);
}

TEST(MhookWrapperTests, SetHookWithNullHookFunctionFails)
{
    using P = Probe<4>;
    PVOID original = P::targetAddress();
    const auto result = mhook::SetHook(&original, nullptr);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), mhook::HookError::SetHookFailed);
    // the slot is untouched and the target still runs unhooked
    EXPECT_EQ(original, P::targetAddress());
    expectUnhooked<P>();
}

// Security review 0006, finding 1: the Hook used to unhook whatever the slot
// held at destruction, so an overwritten slot left the hook installed.
TEST(MhookWrapperTests, DestructorUnhooksWhenSlotWasOverwritten)
{
    using P = Probe<7>;
    PVOID slot = P::targetAddress();
    // any value other than the trampoline; a callable one, in case it is called
    const PVOID caller_value = P::hookAddress();
    {
        auto result = mhook::SetHook(&slot, P::hookAddress());
        ASSERT_TRUE(result.has_value());
        slot = caller_value;
        expectHooked<P>();
    }
    // the hook is gone, and the caller's value was not replaced
    expectUnhooked<P>();
    EXPECT_EQ(slot, caller_value);
}

// Security review 0006, finding 2: OriginalFunction() used to read the slot.
TEST(MhookWrapperTests, OriginalFunctionIgnoresOverwrittenSlot)
{
    using P = Probe<8>;
    PVOID slot = P::targetAddress();
    {
        auto result = mhook::SetHook(&slot, P::hookAddress());
        ASSERT_TRUE(result.has_value());
        const PVOID trampoline = slot;
        slot = nullptr;

        EXPECT_EQ(result->OriginalFunction(), trampoline);
        // still the working trampoline: it runs the original code
        P::resetCounts();
        EXPECT_EQ(callThrough<P>(result->OriginalFunction(), 7), P::originalResult(7));
        EXPECT_EQ(P::target_calls, 1);
        EXPECT_EQ(P::hook_calls, 0);
        expectHooked<P>();
    }
    expectUnhooked<P>();
    EXPECT_EQ(slot, nullptr);
}

TEST(MhookWrapperTests, ResetUnhooksRestoresSlotAndEmptiesHook)
{
    using P = Probe<9>;
    PVOID slot = P::targetAddress();
    {
        auto result = mhook::SetHook(&slot, P::hookAddress());
        ASSERT_TRUE(result.has_value());
        expectHooked<P>();

        EXPECT_TRUE(result->Reset());
        expectRestored<P>(slot);
        EXPECT_EQ(result->OriginalFunction(), nullptr);

        // documented: an empty Hook has nothing to remove, so Reset() succeeds
        EXPECT_TRUE(result->Reset());
        expectRestored<P>(slot);
        // a value written now must survive the (empty) Hook's destruction
        slot = P::hookAddress();
    }
    EXPECT_EQ(slot, P::hookAddress());
    expectUnhooked<P>();
}

TEST(MhookWrapperTests, ResetOnEmptyHookReturnsTrue)
{
    mhook::Hook hook;
    EXPECT_TRUE(hook.Reset());
    EXPECT_EQ(hook.OriginalFunction(), nullptr);
}

// Invalid use: the hook is removed behind the Hook's back through the C API.
// Mhook_Unhook then fails for the stored trampoline, and Reset() must report
// that and keep ownership instead of touching the slot.
TEST(MhookWrapperTests, ResetFailureKeepsOwnershipAndSlot)
{
    using P = Probe<12>;
    PVOID slot = P::targetAddress();
    {
        auto result = mhook::SetHook(&slot, P::hookAddress());
        ASSERT_TRUE(result.has_value());
        const PVOID trampoline = slot;
        PVOID copy = trampoline;
        ASSERT_EQ(Mhook_Unhook(&copy), TRUE);
        expectUnhooked<P>();

        EXPECT_FALSE(result->Reset());
        EXPECT_EQ(result->OriginalFunction(), trampoline);
        EXPECT_EQ(slot, trampoline);
        // a retry fails the same way and is harmless
        EXPECT_FALSE(result->Reset());
        EXPECT_EQ(slot, trampoline);
        // the unhooked trampoline is never freed and still runs the original
        P::resetCounts();
        EXPECT_EQ(callThrough<P>(slot, 7), P::originalResult(7));
        EXPECT_EQ(P::target_calls, 1);
        EXPECT_EQ(P::hook_calls, 0);
    }
    // the destructor's failed attempt left everything as it was
    expectUnhooked<P>();
}

TEST(MhookWrapperTests, HooksOnDifferentTargetsDestroyedInNonLifoOrder)
{
    using P = Probe<10>;
    using Q = Probe<11>;
    PVOID p_slot = P::targetAddress();
    PVOID q_slot = Q::targetAddress();
    std::optional<mhook::Hook> p_hook;
    std::optional<mhook::Hook> q_hook;
    {
        auto p_result = mhook::SetHook(&p_slot, P::hookAddress());
        ASSERT_TRUE(p_result.has_value());
        p_hook.emplace(std::move(*p_result));
        auto q_result = mhook::SetHook(&q_slot, Q::hookAddress());
        ASSERT_TRUE(q_result.has_value());
        q_hook.emplace(std::move(*q_result));
    }
    expectHooked<P>();
    expectHooked<Q>();

    // the first one installed goes first
    p_hook.reset();
    expectRestored<P>(p_slot);
    expectHooked<Q>();
    EXPECT_NE(q_slot, Q::targetAddress());

    q_hook.reset();
    expectRestored<Q>(q_slot);
    expectRestored<P>(p_slot);
}
