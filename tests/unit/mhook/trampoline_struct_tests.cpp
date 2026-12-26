#include <cstddef>
#include <cstring>

#include <mutex>
#include <thread>
#include <type_traits>

#include <gtest/gtest.h>

#include "mhook_internal.h"

// Unit tests for milestone 0005 story 01.0: the Trampoline struct's
// invariants, the strong address types, and the RAII CriticalSection wrapper.
// No VirtualAlloc, VirtualQuery or Toolhelp call is made here; those belong to
// stories 03.0 and 04.0.

namespace mhook::detail
{
namespace
{

// The three address types are pairwise distinct: no implicit conversion in
// either direction, and none from a raw pointer.
static_assert(!std::is_convertible_v<SystemFunctionAddress, HookFunctionAddress>);
static_assert(!std::is_convertible_v<SystemFunctionAddress, TrampolineAddress>);
static_assert(!std::is_convertible_v<HookFunctionAddress, SystemFunctionAddress>);
static_assert(!std::is_convertible_v<HookFunctionAddress, TrampolineAddress>);
static_assert(!std::is_convertible_v<TrampolineAddress, SystemFunctionAddress>);
static_assert(!std::is_convertible_v<TrampolineAddress, HookFunctionAddress>);
static_assert(!std::is_convertible_v<std::byte*, SystemFunctionAddress>);
static_assert(!std::is_convertible_v<SystemFunctionAddress, std::byte*>);
static_assert(!std::is_convertible_v<SystemFunctionAddress, bool>, "operator bool must stay explicit");

TEST(TrampolineStructTests, DefaultConstructedTrampolineHasNullAddresses)
{
    const Trampoline trampoline {};
    EXPECT_FALSE(static_cast<bool>(trampoline.pSystemFunction));
    EXPECT_FALSE(static_cast<bool>(trampoline.pHookFunction));
    EXPECT_EQ(trampoline.cbOverwrittenCode, 0u);
    EXPECT_EQ(trampoline.pPrevTrampoline, nullptr);
    EXPECT_EQ(trampoline.pNextTrampoline, nullptr);
}

TEST(TrampolineStructTests, CodeBuffersAreExactlyMaxCodeBytesLong)
{
    const Trampoline trampoline {};
    EXPECT_EQ(cMaxCodeBytes, 32u);
    EXPECT_EQ(cMaxRips, 4u);
    EXPECT_EQ(trampoline.codeJumpToHookFunction.size(), cMaxCodeBytes);
    EXPECT_EQ(trampoline.codeTrampoline.size(), cMaxCodeBytes);
    EXPECT_EQ(trampoline.codeUntouched.size(), cMaxCodeBytes);
}

// BlockAlloc treats zero-filled VirtualAlloc memory as Trampoline objects, so
// every field's all-zero bit pattern must be its default value. (Compared
// field by field: padding bytes of a value-initialised object are unspecified.)
TEST(TrampolineStructTests, ZeroFilledStorageEqualsDefaultState)
{
    Trampoline from_zeroes;
    std::memset(static_cast<void*>(&from_zeroes), 0, sizeof(from_zeroes));
    const Trampoline defaulted {};
    EXPECT_EQ(from_zeroes.pSystemFunction, defaulted.pSystemFunction);
    EXPECT_EQ(from_zeroes.cbOverwrittenCode, defaulted.cbOverwrittenCode);
    EXPECT_EQ(from_zeroes.pHookFunction, defaulted.pHookFunction);
    EXPECT_EQ(from_zeroes.codeJumpToHookFunction, defaulted.codeJumpToHookFunction);
    EXPECT_EQ(from_zeroes.codeTrampoline, defaulted.codeTrampoline);
    EXPECT_EQ(from_zeroes.codeUntouched, defaulted.codeUntouched);
    EXPECT_EQ(from_zeroes.pPrevTrampoline, defaulted.pPrevTrampoline);
    EXPECT_EQ(from_zeroes.pNextTrampoline, defaulted.pNextTrampoline);
}

TEST(AddressTests, WrapsAndComparesPointers)
{
    std::byte code[4] {};
    const SystemFunctionAddress address {code};
    EXPECT_TRUE(static_cast<bool>(address));
    EXPECT_EQ(address.get(), code);
    EXPECT_EQ(SystemFunctionAddress::fromPointer(static_cast<void*>(code)), address);
    EXPECT_FALSE(SystemFunctionAddress {code + 1} == address);
    EXPECT_EQ(SystemFunctionAddress {}, SystemFunctionAddress {nullptr});
}

TEST(CriticalSectionTests, SerializesConcurrentIncrements)
{
    CriticalSection lock;
    int counter = 0;
    const auto increment = [&] {
        for (int i = 0; i < 100000; ++i) {
            const std::scoped_lock guard {lock};
            ++counter;
        }
    };
    std::thread first(increment);
    std::thread second(increment);
    first.join();
    second.join();
    EXPECT_EQ(counter, 200000);
}

// Win32 critical sections are recursive; the wrapper must keep that, since
// nothing in mhook may deadlock on re-entry the original code tolerated.
TEST(CriticalSectionTests, IsRecursiveOnTheOwningThread)
{
    CriticalSection lock;
    const std::scoped_lock outer {lock};
    const std::scoped_lock inner {lock};
    SUCCEED();
}

TEST(CriticalSectionTests, HookLockIsOneProcessWideInstanceThatSerializes)
{
    EXPECT_EQ(&hookLock(), &hookLock());
    int counter = 0;
    const auto increment = [&] {
        for (int i = 0; i < 50000; ++i) {
            const std::scoped_lock guard {hookLock()};
            ++counter;
        }
    };
    std::thread first(increment);
    std::thread second(increment);
    first.join();
    second.join();
    EXPECT_EQ(counter, 100000);
}

}  // namespace
}  // namespace mhook::detail
