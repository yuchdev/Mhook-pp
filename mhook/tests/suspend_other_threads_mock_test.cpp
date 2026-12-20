#include <gtest/gtest.h>
#include <mhook/win32_api.h>

#include "fake_win32_api.h"
#include "mhook_test_hooks.h"

// Exercises mhook.cpp's internal SuspendOneThread retry logic (suspend, check
// the IP, resume + Sleep(100) + suspend up to 3 times, then give up) through
// the IWin32Api seam, without any real OS thread. This is the demonstrative
// mock test required by docs/roadmap/0003-test-infrastructure-foundation/
// plan.md: it proves the seam is injectable, not just defined.
//
// SuspendOneThread is static in mhook.cpp; it is reached through
// SuspendOtherThreads via the test-only entry points in mhook_test_hooks.h.
// Sleep is not part of the seam, so each retry costs a real 100 ms.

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

    const BOOL result = CallSuspendOtherThreadsForTest(api, code_start, code_len);

    EXPECT_TRUE(result);
    EXPECT_EQ(api.getThreadContextCallCount(thread_id), 3);
    EXPECT_EQ(api.suspendCallCount(thread_id), 3);  // initial suspend + 2 retries
    EXPECT_EQ(api.resumeCallCount(thread_id), 2);  // one per retry

    // The thread stayed suspended; resuming releases it exactly once more.
    CallResumeOtherThreadsForTest(api);
    EXPECT_EQ(api.resumeCallCount(thread_id), 3);
}

TEST(SuspendOtherThreadsMock, GivesUpAfterThreeRetries)
{
    PBYTE code_start = reinterpret_cast<PBYTE>(0x2000);
    const DWORD code_len = 16;
    const DWORD thread_id = 7;  // real thread ids are multiples of 4
    ASSERT_NE(GetCurrentThreadId(), thread_id);

    // The IP never leaves the colliding region.
    FakeWin32Api api({{thread_id, {code_start, code_start, code_start, code_start}}});

    const BOOL result = CallSuspendOtherThreadsForTest(api, code_start, code_len);

    // SuspendOtherThreads itself still succeeds; this one thread is resumed
    // and dropped (SuspendOneThread's "CAN'T FIX" branch).
    EXPECT_TRUE(result);
    EXPECT_EQ(api.getThreadContextCallCount(thread_id), 4);  // 3 retries, give up on the 4th
    EXPECT_EQ(api.suspendCallCount(thread_id), 4);  // initial suspend + 3 retries
    EXPECT_EQ(api.resumeCallCount(thread_id), 4);  // 3 retries + 1 on giving up

    // The dropped thread is not in the suspended list, so resuming the list
    // does not touch it again (this also frees the list).
    CallResumeOtherThreadsForTest(api);
    EXPECT_EQ(api.resumeCallCount(thread_id), 4);
}

}  // namespace
}  // namespace mhook::test
