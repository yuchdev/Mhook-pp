#include <cstddef>
#include <cstdint>

#include <initializer_list>
#include <optional>
#include <span>
#include <vector>

#include <gtest/gtest.h>
#include <mhook/win32_api.h>

#include "fake_win32_api.h"
#include "mhook_internal.h"

// Mock tests for milestone 0005 story 04.0 (thread-safety rewrite on the
// IWin32Api seam): mhook::detail::suspendOneThread, suspendOtherThreads and
// resumeOtherThreads, called directly through the private header (ruling D4).
//
// No real thread is created or suspended: every Toolhelp, thread-control and
// Sleep call goes through mhook::test::FakeWin32Api, whose suspend/resume only
// move a per-thread counter and whose sleep() only records its argument, so a
// retry costs no real time. The patch range is a fabricated address that the
// code under test only compares, never reads.
//
// Retry counts follow the as-built policy (status.md ruling D3), not the
// story spec's snippet: a colliding thread gets cSuspendRetryCount (3) retries
// and is given up on the 4th collision, so 4 IP probes, 4 suspends, 4 resumes
// and 3 sleeps; each thread is opened once, not once per attempt.
//
// Every test runs in ThreadSuspensionTest, whose TearDown resumes whatever a
// test left suspended (even after a failed ASSERT), then checks that no fake
// thread is still suspended, that the process handle count is back to its
// SetUp value (the fake hands out real event handles, so a leaked thread or
// snapshot handle shows up there) and that the calling thread's real priority
// was restored (suspend/resumeOtherThreads raise it with direct calls).

namespace mhook::test
{
namespace
{

/// Fabricated start of the bytes "about to be patched"; never dereferenced.
constexpr std::uintptr_t cPatchBase = 0x10000;
/// Length of the fabricated patch range.
constexpr std::size_t cPatchSize = 16;

/// Fake thread ids. Real thread ids are multiples of 4, so odd ids can never
/// be the calling thread's id (which suspendOtherThreads skips).
constexpr DWORD cThreadA = 101;
constexpr DWORD cThreadB = 103;
constexpr DWORD cThreadC = 105;

/// The fabricated patch range [cPatchBase, cPatchBase + cPatchSize).
std::span<const std::byte> patchRange()
{
    return {reinterpret_cast<const std::byte*>(cPatchBase), cPatchSize};
}

/// An instruction pointer @p offset bytes from cPatchBase (may be negative).
PBYTE ipAt(std::ptrdiff_t offset)
{
    return reinterpret_cast<PBYTE>(cPatchBase + static_cast<std::uintptr_t>(offset));
}

/// An IP well clear of the patch range.
PBYTE ipOutside()
{
    return ipAt(0x1000);
}

/// A fake thread whose first IP probe is already clear of the patch range.
FakeWin32Api::FakeThread clearThread(DWORD thread_id)
{
    return {thread_id, {ipOutside()}};
}

/// Thread ids of @p threads, in order.
std::vector<DWORD> idsOf(const detail::SuspendAllResult& result)
{
    std::vector<DWORD> ids;
    for (std::size_t i = 0; i < result.thread_count; ++i) {
        ids.push_back(result.threads[i].thread_id);
    }
    return ids;
}

/// Current number of open handles in this process.
DWORD processHandleCount()
{
    DWORD count = 0;
    EXPECT_TRUE(GetProcessHandleCount(GetCurrentProcess(), &count));
    return count;
}

/**
 * @brief Owns the fake and every suspension result of a test, and guarantees
 *        clean-up: TearDown resumes anything still suspended, then asserts no
 *        fake thread is left suspended, no handle leaked and the calling
 *        thread's priority is restored.
 *
 * Tests store results in _attempt / _result instead of locals, so a failing
 * ASSERT cannot skip the resume.
 */
class ThreadSuspensionTest : public ::testing::Test
{
protected:
    /// Debug builds trace through ODPRINTF -> OutputDebugStringW, whose first
    /// call in the process opens a DBWIN mutex handle that it keeps for the
    /// process lifetime. Make that one-time handle exist before any baseline,
    /// so the per-test handle check sees only handles the code under test owns.
    static void SetUpTestSuite() { OutputDebugStringW(L"mhook_mock_tests: thread_safety_tests warm-up\n"); }

    void SetUp() override
    {
        _priority_before = GetThreadPriority(GetCurrentThread());
        _handles_before = processHandleCount();
    }

    void TearDown() override
    {
        if (_api) {
            if (_attempt.handle) {
                _api->resumeThread(_attempt.handle.get());
            }
            detail::resumeOtherThreads(*_api, _result);
            for (const DWORD thread_id : _thread_ids) {
                EXPECT_EQ(_api->suspendCount(thread_id), 0) << "thread " << thread_id << " left suspended";
            }
        }
        _attempt.handle.reset();
        _result.threads.reset();
        _api.reset();
        EXPECT_EQ(processHandleCount(), _handles_before) << "handle leak";
        EXPECT_EQ(GetThreadPriority(GetCurrentThread()), _priority_before);
    }

    /// Creates the test's fake with @p threads and remembers their ids for TearDown.
    FakeWin32Api& makeApi(std::vector<FakeWin32Api::FakeThread> threads)
    {
        _thread_ids.clear();
        for (const FakeWin32Api::FakeThread& thread : threads) {
            _thread_ids.push_back(thread.thread_id);
        }
        return _api.emplace(std::move(threads));
    }

    std::optional<FakeWin32Api> _api;
    std::vector<DWORD> _thread_ids;
    detail::SuspendAttempt _attempt;
    detail::SuspendAllResult _result;
    DWORD _handles_before = 0;
    int _priority_before = THREAD_PRIORITY_NORMAL;
};

using SuspendOneThreadTests = ThreadSuspensionTest;
using SuspendOtherThreadsTests = ThreadSuspensionTest;
using ResumeOtherThreadsTests = ThreadSuspensionTest;

// --- suspendOneThread: retry policy (task 02) -------------------------------

/// @brief Story 04.0's headline scenario: the IP is in the patch range on the
///        first two probes and clear on the third, so exactly two retries.
TEST_F(SuspendOneThreadTests, RetriesTwiceThenSucceedsOnThirdProbe)
{
    FakeWin32Api& api = makeApi({{cThreadA, {ipAt(2), ipAt(10), ipOutside()}}});

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::Suspended);
    EXPECT_TRUE(_attempt.handle);
    EXPECT_EQ(api.openThreadCallCount(cThreadA), 1);  // opened once, not per attempt
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 3);
    EXPECT_EQ(api.suspendCallCount(cThreadA), 3);  // initial suspend + 2 retries
    EXPECT_EQ(api.resumeCallCount(cThreadA), 2);  // one per retry
    EXPECT_EQ(api.sleepCallCount(), 2);
    EXPECT_EQ(api.sleepDurations(), (std::vector<DWORD> {detail::cSuspendRetryDelayMs, detail::cSuspendRetryDelayMs}));
    EXPECT_EQ(detail::cSuspendRetryDelayMs, 100U);
    EXPECT_EQ(api.suspendCount(cThreadA), 1);  // left suspended for the caller
}

/// @brief The IP never leaves the patch range: 3 retries, then the thread is
///        resumed, its handle closed, and the outcome is GivenUp (ruling D3).
TEST_F(SuspendOneThreadTests, GivesUpAfterThreeFailedRetries)
{
    FakeWin32Api& api = makeApi({{cThreadA, {ipAt(1), ipAt(1), ipAt(1), ipAt(1), ipAt(1)}}});

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::GivenUp);
    EXPECT_FALSE(_attempt.handle);  // closed, not handed out
    EXPECT_EQ(detail::cSuspendRetryCount, 3);
    EXPECT_EQ(api.openThreadCallCount(cThreadA), 1);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 4);  // 3 retries, give up on the 4th
    EXPECT_EQ(api.suspendCallCount(cThreadA), 4);  // initial suspend + 3 retries
    EXPECT_EQ(api.resumeCallCount(cThreadA), 4);  // 3 retries + 1 on giving up
    EXPECT_EQ(api.sleepDurations(), (std::vector<DWORD> {100, 100, 100}));  // none on giving up
    EXPECT_EQ(api.suspendCount(cThreadA), 0);  // left running
    EXPECT_EQ(processHandleCount(), _handles_before);  // thread handle closed
}

/// @brief openThread fails: OpenFailed, and nothing else is attempted.
TEST_F(SuspendOneThreadTests, ReportsOpenFailedWhenThreadCannotBeOpened)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA)});
    api.failOpenThreadFor(cThreadA);

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::OpenFailed);
    EXPECT_FALSE(_attempt.handle);
    EXPECT_EQ(api.openThreadCallCount(cThreadA), 1);
    EXPECT_EQ(api.suspendCallCount(cThreadA), 0);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 0);
    EXPECT_EQ(api.resumeCallCount(cThreadA), 0);
    EXPECT_EQ(api.sleepCallCount(), 0);
}

/// @brief suspendThread returns (DWORD)-1: SuspendFailed, the handle is closed,
///        and the thread is neither probed nor resumed.
TEST_F(SuspendOneThreadTests, ReportsSuspendFailedAndClosesHandleWhenSuspendFails)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA)});
    api.failSuspendThreadFor(cThreadA);

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::SuspendFailed);
    EXPECT_FALSE(_attempt.handle);
    EXPECT_EQ(api.suspendCallCount(cThreadA), 1);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 0);
    EXPECT_EQ(api.resumeCallCount(cThreadA), 0);
    EXPECT_EQ(api.suspendCount(cThreadA), 0);
    EXPECT_EQ(processHandleCount(), _handles_before);  // thread handle closed
}

/// @brief getThreadContext fails on the first probe: the thread counts as
///        Suspended and its handle is kept (original behaviour, ruling D3).
TEST_F(SuspendOneThreadTests, KeepsThreadSuspendedWhenContextUnreadableOnFirstProbe)
{
    FakeWin32Api& api = makeApi({{cThreadA, {}}});  // empty sequence: every probe fails

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::Suspended);
    EXPECT_TRUE(_attempt.handle);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 1);
    EXPECT_EQ(api.suspendCallCount(cThreadA), 1);
    EXPECT_EQ(api.resumeCallCount(cThreadA), 0);
    EXPECT_EQ(api.sleepCallCount(), 0);
    EXPECT_EQ(api.suspendCount(cThreadA), 1);
}

/// @brief getThreadContext fails after one collision: the loop ends, and the
///        re-suspended thread counts as Suspended with its handle kept.
TEST_F(SuspendOneThreadTests, KeepsThreadSuspendedWhenContextFailsMidRetry)
{
    FakeWin32Api& api = makeApi({{cThreadA, {ipAt(3)}}});  // collides once, then the probe fails

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::Suspended);
    EXPECT_TRUE(_attempt.handle);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 2);
    EXPECT_EQ(api.suspendCallCount(cThreadA), 2);
    EXPECT_EQ(api.resumeCallCount(cThreadA), 1);
    EXPECT_EQ(api.sleepDurations(), (std::vector<DWORD> {100}));
    EXPECT_EQ(api.suspendCount(cThreadA), 1);
}

// --- suspendOneThread: range boundaries ------------------------------------

/// @brief The range is half-open: an IP exactly at its end does not collide.
TEST_F(SuspendOneThreadTests, TreatsIpAtRangeEndAsOutside)
{
    FakeWin32Api& api = makeApi({{cThreadA, {ipAt(static_cast<std::ptrdiff_t>(cPatchSize))}}});

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::Suspended);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 1);
    EXPECT_EQ(api.resumeCallCount(cThreadA), 0);
    EXPECT_EQ(api.sleepCallCount(), 0);
}

/// @brief An IP one byte before the range does not collide.
TEST_F(SuspendOneThreadTests, TreatsIpJustBeforeRangeAsOutside)
{
    FakeWin32Api& api = makeApi({{cThreadA, {ipAt(-1)}}});

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::Suspended);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 1);
    EXPECT_EQ(api.sleepCallCount(), 0);
}

/// @brief The first and the last byte of the range both collide.
TEST_F(SuspendOneThreadTests, TreatsFirstAndLastByteOfRangeAsInside)
{
    FakeWin32Api& api =
        makeApi({{cThreadA, {ipAt(0), ipAt(static_cast<std::ptrdiff_t>(cPatchSize) - 1), ipOutside()}}});

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange());

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::Suspended);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 3);
    EXPECT_EQ(api.resumeCallCount(cThreadA), 2);
    EXPECT_EQ(api.sleepCallCount(), 2);
}

/// @brief An empty patch range contains nothing, even an IP at its start.
TEST_F(SuspendOneThreadTests, EmptyPatchRangeNeverCollides)
{
    FakeWin32Api& api = makeApi({{cThreadA, {ipAt(0)}}});

    _attempt = detail::suspendOneThread(api, cThreadA, patchRange().first(0));

    EXPECT_EQ(_attempt.outcome, detail::SuspendOutcome::Suspended);
    EXPECT_EQ(api.getThreadContextCallCount(cThreadA), 1);
    EXPECT_EQ(api.sleepCallCount(), 0);
}

// --- suspendOtherThreads (task 03, 0003 follow-ups, D15) -------------------

/// @brief Migrated from suspend_other_threads_mock_test.cpp (ruling D12):
///        two collisions, then the thread stays suspended in the result.
TEST_F(SuspendOtherThreadsTests, RetriesUntilIpLeavesCollidingRegion)
{
    PBYTE code_start = reinterpret_cast<PBYTE>(0x1000);
    const DWORD code_len = 16;
    const DWORD thread_id = 42;  // real thread ids are multiples of 4
    ASSERT_NE(GetCurrentThreadId(), thread_id);

    // The IP is inside [code_start, code_start + code_len) on the first two
    // checks and outside it on the third.
    FakeWin32Api& api = makeApi({{thread_id, {code_start + 4, code_start + 4, code_start + code_len + 8}}});

    _result = detail::suspendOtherThreads(
        api, std::span<const std::byte> {reinterpret_cast<const std::byte*>(code_start), code_len});

    EXPECT_TRUE(_result.succeeded);
    ASSERT_EQ(_result.thread_count, 1U);
    EXPECT_EQ(_result.threads[0].thread_id, thread_id);
    EXPECT_EQ(api.getThreadContextCallCount(thread_id), 3);
    EXPECT_EQ(api.suspendCallCount(thread_id), 3);  // initial suspend + 2 retries
    EXPECT_EQ(api.resumeCallCount(thread_id), 2);  // one per retry
    EXPECT_EQ(api.sleepCallCount(), 2);  // one per retry
    EXPECT_EQ(api.sleepDurations(), (std::vector<DWORD> {100, 100}));

    // The thread stayed suspended; resuming releases it exactly once more.
    detail::resumeOtherThreads(api, _result);
    EXPECT_EQ(api.resumeCallCount(thread_id), 3);
    EXPECT_EQ(_result.thread_count, 0u);
}

/// @brief Migrated from suspend_other_threads_mock_test.cpp (ruling D12): a
///        thread that never leaves the range is dropped, the call still succeeds.
TEST_F(SuspendOtherThreadsTests, GivesUpAfterThreeRetries)
{
    PBYTE code_start = reinterpret_cast<PBYTE>(0x2000);
    const DWORD code_len = 16;
    const DWORD thread_id = 7;  // real thread ids are multiples of 4
    ASSERT_NE(GetCurrentThreadId(), thread_id);

    // The IP never leaves the colliding region.
    FakeWin32Api& api = makeApi({{thread_id, {code_start, code_start, code_start, code_start}}});

    _result = detail::suspendOtherThreads(
        api, std::span<const std::byte> {reinterpret_cast<const std::byte*>(code_start), code_len});

    // suspendOtherThreads itself still succeeds; this one thread is resumed
    // and dropped (suspendOneThread's "CAN'T FIX" branch).
    EXPECT_TRUE(_result.succeeded);
    EXPECT_EQ(_result.thread_count, 0u);
    EXPECT_EQ(api.getThreadContextCallCount(thread_id), 4);  // 3 retries, give up on the 4th
    EXPECT_EQ(api.suspendCallCount(thread_id), 4);  // initial suspend + 3 retries
    EXPECT_EQ(api.resumeCallCount(thread_id), 4);  // 3 retries + 1 on giving up
    EXPECT_EQ(api.sleepCallCount(), 3);  // one per retry, none on giving up
    EXPECT_EQ(api.sleepDurations(), (std::vector<DWORD> {100, 100, 100}));

    // The dropped thread is not in the suspended list, so resuming the list
    // does not touch it again.
    detail::resumeOtherThreads(api, _result);
    EXPECT_EQ(api.resumeCallCount(thread_id), 4);
}

/// @brief The calling thread, listed in the snapshot, is never opened.
TEST_F(SuspendOtherThreadsTests, ExcludesCallingThreadFromSuspension)
{
    const DWORD self = GetCurrentThreadId();
    FakeWin32Api& api = makeApi({clearThread(cThreadA), clearThread(self), clearThread(cThreadB)});

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_TRUE(_result.succeeded);
    EXPECT_EQ(idsOf(_result), (std::vector<DWORD> {cThreadA, cThreadB}));
    EXPECT_EQ(api.openThreadCallCount(self), 0);
    EXPECT_EQ(api.suspendCallCount(self), 0);
}

/// @brief A process whose only listed thread is the caller has no other
///        thread: not succeeded, nothing opened.
TEST_F(SuspendOtherThreadsTests, FailsWhenOnlyCallingThreadIsListed)
{
    const DWORD self = GetCurrentThreadId();
    FakeWin32Api& api = makeApi({clearThread(self)});

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_FALSE(_result.succeeded);
    EXPECT_EQ(_result.thread_count, 0u);
    EXPECT_EQ(api.openThreadCallCount(self), 0);
}

/// @brief An empty snapshot (zero threads): not succeeded, nothing suspended.
TEST_F(SuspendOtherThreadsTests, FailsWithoutSuspendingWhenNoOtherThreadExists)
{
    FakeWin32Api& api = makeApi({});

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_FALSE(_result.succeeded);
    EXPECT_EQ(_result.thread_count, 0u);
    EXPECT_EQ(api.sleepCallCount(), 0);
}

/// @brief createToolhelp32Snapshot fails: not succeeded, no thread is opened
///        or suspended.
TEST_F(SuspendOtherThreadsTests, FailsWithoutSuspendingWhenSnapshotFails)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA), clearThread(cThreadB)});
    api.failSnapshot();

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_FALSE(_result.succeeded);
    EXPECT_EQ(_result.thread_count, 0u);
    for (const DWORD thread_id : {cThreadA, cThreadB}) {
        EXPECT_EQ(api.openThreadCallCount(thread_id), 0) << thread_id;
        EXPECT_EQ(api.suspendCallCount(thread_id), 0) << thread_id;
    }
}

/// @brief One thread cannot be opened: it is skipped, the others are still
///        suspended, and the call still succeeds (best effort).
TEST_F(SuspendOtherThreadsTests, ToleratesOpenThreadFailureOnOneThread)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA), clearThread(cThreadB), clearThread(cThreadC)});
    api.failOpenThreadFor(cThreadB);

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_TRUE(_result.succeeded);
    EXPECT_EQ(idsOf(_result), (std::vector<DWORD> {cThreadA, cThreadC}));
    EXPECT_EQ(api.openThreadCallCount(cThreadB), 1);
    EXPECT_EQ(api.suspendCallCount(cThreadB), 0);
}

/// @brief One thread's suspendThread fails: it is skipped and not resumed,
///        the others are still suspended, and the call still succeeds.
TEST_F(SuspendOtherThreadsTests, ToleratesSuspendThreadFailureOnOneThread)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA), clearThread(cThreadB), clearThread(cThreadC)});
    api.failSuspendThreadFor(cThreadB);

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_TRUE(_result.succeeded);
    EXPECT_EQ(idsOf(_result), (std::vector<DWORD> {cThreadA, cThreadC}));
    EXPECT_EQ(api.suspendCallCount(cThreadB), 1);
    EXPECT_EQ(api.resumeCallCount(cThreadB), 0);
    EXPECT_EQ(api.suspendCount(cThreadB), 0);
    EXPECT_EQ(processHandleCount(), _handles_before + 2);  // only A's and C's handles are open
}

/// @brief Snapshot entries owned by another process are neither counted nor
///        opened (the th32OwnerProcessID filter, ruling D3).
TEST_F(SuspendOtherThreadsTests, IgnoresThreadsOfOtherProcesses)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA), clearThread(cThreadB)});
    api.setOwnerProcessFor(cThreadA, GetCurrentProcessId() + 4);

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_TRUE(_result.succeeded);
    EXPECT_EQ(idsOf(_result), (std::vector<DWORD> {cThreadB}));
    EXPECT_EQ(api.openThreadCallCount(cThreadA), 0);
}

/// @brief If every listed thread belongs to another process, none is counted:
///        not succeeded, nothing opened.
TEST_F(SuspendOtherThreadsTests, FailsWhenOnlyOtherProcessesThreadsAreListed)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA)});
    api.setOwnerProcessFor(cThreadA, GetCurrentProcessId() + 4);

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_FALSE(_result.succeeded);
    EXPECT_EQ(_result.thread_count, 0u);
    EXPECT_EQ(api.openThreadCallCount(cThreadA), 0);
}

/// @brief Ruling D15 (defensive bound): if the suspending pass ever saw more
///        threads than the counting pass (impossible with the real API, since
///        both passes walk the same immutable snapshot), only as many threads
///        as were counted are suspended and nothing is written past the list.
///        The original wrote past its first-pass-sized array here; the list is
///        never grown, because allocating while threads are suspended could
///        deadlock on a heap lock.
TEST_F(SuspendOtherThreadsTests, SuspendsNoMoreThreadsThanTheCountingPassSaw)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA), clearThread(cThreadB), clearThread(cThreadC)});
    api.hideThreadBeforePass(cThreadB, 2);
    api.hideThreadBeforePass(cThreadC, 2);

    _result = detail::suspendOtherThreads(api, patchRange());

    EXPECT_TRUE(_result.succeeded);
    EXPECT_EQ(idsOf(_result), (std::vector<DWORD> {cThreadA}));
    EXPECT_EQ(_result.thread_count, 1u);
    EXPECT_EQ(api.suspendCount(cThreadA), 1);
    for (const DWORD thread_id : {cThreadB, cThreadC}) {
        EXPECT_EQ(api.openThreadCallCount(thread_id), 0) << thread_id;
        EXPECT_EQ(api.suspendCount(thread_id), 0) << thread_id;
    }
}

// --- resumeOtherThreads ----------------------------------------------------

/// @brief Every kept thread is resumed exactly once and its handle closed;
///        the list is emptied.
TEST_F(ResumeOtherThreadsTests, ResumesAndClosesEveryHandle)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA), clearThread(cThreadB)});
    _result = detail::suspendOtherThreads(api, patchRange());
    ASSERT_EQ(idsOf(_result), (std::vector<DWORD> {cThreadA, cThreadB}));
    std::vector<HANDLE> handles;
    for (std::size_t i = 0; i < _result.thread_count; ++i) {
        handles.push_back(_result.threads[i].handle.get());
    }
    EXPECT_EQ(processHandleCount(), _handles_before + 2);

    detail::resumeOtherThreads(api, _result);

    EXPECT_EQ(_result.thread_count, 0u);
    for (const DWORD thread_id : {cThreadA, cThreadB}) {
        EXPECT_EQ(api.resumeCallCount(thread_id), 1) << thread_id;
        EXPECT_EQ(api.suspendCount(thread_id), 0) << thread_id;
    }
    for (const HANDLE handle : handles) {
        DWORD flags = 0;
        EXPECT_FALSE(GetHandleInformation(handle, &flags)) << "handle still open";
    }
    EXPECT_EQ(processHandleCount(), _handles_before);
}

/// @brief An empty list resumes nothing and stays empty.
TEST_F(ResumeOtherThreadsTests, EmptyListResumesNothing)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA)});

    detail::resumeOtherThreads(api, _result);

    EXPECT_EQ(_result.thread_count, 0u);
    EXPECT_EQ(api.resumeCallCount(cThreadA), 0);
}

/// @brief Transferring a result preserves ownership of every suspended thread.
TEST_F(ResumeOtherThreadsTests, ResumesThreadsAfterResultIsMoved)
{
    FakeWin32Api& api = makeApi({clearThread(cThreadA), clearThread(cThreadB)});
    auto result = detail::suspendOtherThreads(api, patchRange());
    _result = std::move(result);

    EXPECT_EQ(result.thread_count, 0u);
    ASSERT_EQ(idsOf(_result), (std::vector<DWORD> {cThreadA, cThreadB}));
    detail::resumeOtherThreads(api, _result);
    EXPECT_EQ(_result.thread_count, 0u);
    EXPECT_EQ(api.resumeCallCount(cThreadA), 1);
    EXPECT_EQ(api.resumeCallCount(cThreadB), 1);
}

}  // namespace
}  // namespace mhook::test
