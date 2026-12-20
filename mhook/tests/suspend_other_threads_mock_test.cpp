#include <cstddef>

#include <span>
#include <vector>

#include <gtest/gtest.h>
#include <mhook/win32_api.h>

#include "fake_win32_api.h"
#include "mhook_internal.h"

// Exercises mhook.cpp's suspension retry logic (suspend, check the IP,
// resume + sleep(100) + suspend up to 3 times, then give up) through the
// IWin32Api seam, without any real OS thread. This is the demonstrative mock
// test required by docs/roadmap/0003-test-infrastructure-foundation/plan.md:
// it proves the seam is injectable, not just defined.
//
// mhook::detail::suspendOtherThreads / resumeOtherThreads are called directly
// through the private header mhook_internal.h (milestone 0005, ruling D4).
// sleep is part of the seam (ruling D1), so the fake records it and a retry
// costs no real time. The patch range is a fabricated address that is only
// compared, never read.

namespace mhook::test
{
namespace
{

TEST(SuspendOtherThreadsMock, RetriesUntilIpLeavesCollidingRegion)
{
    PBYTE code_start = reinterpret_cast<PBYTE>(0x1000);
    const DWORD code_len = 16;
    const DWORD thread_id = 42;  // real thread ids are multiples of 4
    ASSERT_NE(GetCurrentThreadId(), thread_id);

    // The IP is inside [code_start, code_start + code_len) on the first two
    // checks and outside it on the third.
    FakeWin32Api api({{thread_id, {code_start + 4, code_start + 4, code_start + code_len + 8}}});

    detail::SuspendAllResult result = detail::suspendOtherThreads(
        api, std::span<const std::byte> {reinterpret_cast<const std::byte*>(code_start), code_len});

    EXPECT_TRUE(result.succeeded);
    ASSERT_EQ(result.threads.size(), 1U);
    EXPECT_EQ(result.threads[0].thread_id, thread_id);
    EXPECT_EQ(api.getThreadContextCallCount(thread_id), 3);
    EXPECT_EQ(api.suspendCallCount(thread_id), 3);  // initial suspend + 2 retries
    EXPECT_EQ(api.resumeCallCount(thread_id), 2);  // one per retry
    EXPECT_EQ(api.sleepCallCount(), 2);  // one per retry
    EXPECT_EQ(api.sleepDurations(), (std::vector<DWORD> {100, 100}));

    // The thread stayed suspended; resuming releases it exactly once more.
    detail::resumeOtherThreads(api, result.threads);
    EXPECT_EQ(api.resumeCallCount(thread_id), 3);
    EXPECT_TRUE(result.threads.empty());
}

TEST(SuspendOtherThreadsMock, GivesUpAfterThreeRetries)
{
    PBYTE code_start = reinterpret_cast<PBYTE>(0x2000);
    const DWORD code_len = 16;
    const DWORD thread_id = 7;  // real thread ids are multiples of 4
    ASSERT_NE(GetCurrentThreadId(), thread_id);

    // The IP never leaves the colliding region.
    FakeWin32Api api({{thread_id, {code_start, code_start, code_start, code_start}}});

    detail::SuspendAllResult result = detail::suspendOtherThreads(
        api, std::span<const std::byte> {reinterpret_cast<const std::byte*>(code_start), code_len});

    // suspendOtherThreads itself still succeeds; this one thread is resumed
    // and dropped (suspendOneThread's "CAN'T FIX" branch).
    EXPECT_TRUE(result.succeeded);
    EXPECT_TRUE(result.threads.empty());
    EXPECT_EQ(api.getThreadContextCallCount(thread_id), 4);  // 3 retries, give up on the 4th
    EXPECT_EQ(api.suspendCallCount(thread_id), 4);  // initial suspend + 3 retries
    EXPECT_EQ(api.resumeCallCount(thread_id), 4);  // 3 retries + 1 on giving up
    EXPECT_EQ(api.sleepCallCount(), 3);  // one per retry, none on giving up
    EXPECT_EQ(api.sleepDurations(), (std::vector<DWORD> {100, 100, 100}));

    // The dropped thread is not in the suspended list, so resuming the list
    // does not touch it again.
    detail::resumeOtherThreads(api, result.threads);
    EXPECT_EQ(api.resumeCallCount(thread_id), 4);
}

}  // namespace
}  // namespace mhook::test
