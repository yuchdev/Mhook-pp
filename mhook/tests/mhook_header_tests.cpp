#include <chrono>
#include <fstream>
#include <future>
#include <iterator>
#include <mutex>
#include <string>
#include <type_traits>

#include <gtest/gtest.h>
#include <mhook/mhook.h>

#include "mhook_internal.h"

// Unit tests for milestone 0006 story 01.0: the public C ABI header
// mhook/include/mhook/mhook.h and the null-input contract of the two
// functions it declares.
//
// Type:       unit (compile-time checks plus calls into the real Mhook_*
//             functions with inputs that are rejected before any hooking).
// Scenarios:  signatures unchanged; _M_IX86_X64 gone (ruling D4); Doxygen
//             typo gone (D6); C linkage usable from a C translation unit
//             (D2); each null input returns FALSE before the lock (D3).
// Boundaries: no hook is ever installed here; the real end-to-end hooking
//             proof is story 03.0 (mhook_integration_tests).
// On failure, first check: that mhook.h still has its extern "C" block and
//             that the null checks still come first in Mhook_SetHook and
//             Mhook_Unhook (mhook/src/mhook.cpp).

// Ruling D4: mhook.h no longer defines the implementation-reserved
// _M_IX86_X64; code tests _M_IX86 / _M_X64 directly.
#ifdef _M_IX86_X64
constexpr bool cLegacyArchMacroDefined = true;
#else
constexpr bool cLegacyArchMacroDefined = false;
#endif
static_assert(!cLegacyArchMacroDefined, "mhook.h must not define _M_IX86_X64 (ruling D4)");

// Defined as C in mhook_c_abi_check.c (ruling D2).
extern "C" int mhookCAbiCheck(void);

namespace
{

/// A real function to use as a non-null target or hook; it is never hooked.
__declspec(noinline) int headerTestFunction(int value)
{
    return value + 1;
}

/// How long a null-input call may take before it counts as blocked on the lock.
constexpr std::chrono::seconds cLockTimeout {10};

/// @brief Reads the whole public header, whose path CMake compiles in.
std::string readPublicHeader()
{
    std::ifstream in {MHOOK_PUBLIC_HEADER_PATH, std::ios::binary};
    return std::string {std::istreambuf_iterator<char> {in}, std::istreambuf_iterator<char> {}};
}

}  // namespace

TEST(MhookHeaderTests, SetHookAndUnhookSignaturesUnchanged)
{
    static_assert(std::is_same_v<decltype(Mhook_SetHook), BOOL(PVOID*, PVOID)>);
    static_assert(std::is_same_v<decltype(Mhook_Unhook), BOOL(PVOID*)>);
    SUCCEED();
}

TEST(MhookHeaderTests, LegacyArchMacroNotDefined)
{
    EXPECT_FALSE(cLegacyArchMacroDefined);
}

// Ruling D6: doc-lint as a GoogleTest instead of a Python script.
TEST(MhookHeaderTests, HeaderHasNoReturnDocTypo)
{
    const std::string header = readPublicHeader();
    // guards against a wrong path or an empty read passing vacuously
    ASSERT_NE(header.find("Mhook_SetHook"), std::string::npos) << "could not read " << MHOOK_PUBLIC_HEADER_PATH;
    EXPECT_EQ(header.find("succef"), std::string::npos);
    EXPECT_EQ(header.find("favle"), std::string::npos);
    // matches mhook.h's @return wording verbatim: rewording that doc line requires updating this test
    EXPECT_NE(header.find("TRUE on success, FALSE otherwise"), std::string::npos);
}

// Ruling D2: a C translation unit includes mhook.h, calls both functions and
// links against their C-linkage symbols.
TEST(MhookHeaderTests, CTranslationUnitLinksAndCalls)
{
    EXPECT_EQ(mhookCAbiCheck(), 1);
}

// Ruling D3 regressions: each of these crashed before milestone 0006.
TEST(MhookHeaderTests, SetHookNullSlotReturnsFalse)
{
    EXPECT_EQ(Mhook_SetHook(nullptr, reinterpret_cast<PVOID>(&headerTestFunction)), FALSE);
}

TEST(MhookHeaderTests, SetHookNullTargetReturnsFalse)
{
    PVOID target = nullptr;
    EXPECT_EQ(Mhook_SetHook(&target, reinterpret_cast<PVOID>(&headerTestFunction)), FALSE);
    EXPECT_EQ(target, nullptr);
}

TEST(MhookHeaderTests, SetHookNullHookReturnsFalse)
{
    PVOID const original = reinterpret_cast<PVOID>(&headerTestFunction);
    PVOID target = original;
    EXPECT_EQ(Mhook_SetHook(&target, nullptr), FALSE);
    // the slot is untouched and the target still runs unhooked
    EXPECT_EQ(target, original);
    EXPECT_EQ(headerTestFunction(41), 42);
}

TEST(MhookHeaderTests, UnhookNullSlotReturnsFalse)
{
    EXPECT_EQ(Mhook_Unhook(nullptr), FALSE);
}

TEST(MhookHeaderTests, UnhookNullPointerReturnsFalse)
{
    PVOID hooked = nullptr;
    EXPECT_EQ(Mhook_Unhook(&hooked), FALSE);
    EXPECT_EQ(hooked, nullptr);
}

// Ruling D3 says the null checks run before the lock is taken. With the lock
// held by this thread, null-input calls on another thread must still return.
TEST(MhookHeaderTests, NullInputsReturnWithoutTakingTheLock)
{
    std::future<bool> result;
    {
        const std::scoped_lock held {mhook::detail::hookLock()};
        result = std::async(std::launch::async, [] {
            PVOID target = nullptr;
            PVOID hooked = nullptr;
            const PVOID hook = reinterpret_cast<PVOID>(&headerTestFunction);
            PVOID realTarget = hook;
            return Mhook_SetHook(nullptr, hook) == FALSE && Mhook_SetHook(&target, hook) == FALSE
                && Mhook_SetHook(&realTarget, nullptr) == FALSE && Mhook_Unhook(nullptr) == FALSE
                && Mhook_Unhook(&hooked) == FALSE;
        });
        // checked while the lock is still held
        ASSERT_EQ(result.wait_for(cLockTimeout), std::future_status::ready)
            << "a null-input call blocked on hookLock()";
    }
    EXPECT_TRUE(result.get());
}
