#pragma once

#include <cstddef>
#include <cstdint>

#include <deque>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <mhook/win32_api.h>

namespace mhook::test
{

/**
 * @brief In-memory IWin32Api test double for mhook.cpp's thread-suspension
 *        and trampoline-memory logic.
 *
 * Models a fixed set of fake threads, each owned by the current process
 * (th32OwnerProcessID is the real GetCurrentProcessId(), because the code under
 * test compares it with a direct GetCurrentProcessId() call). Every
 * getThreadContext() call on a thread reports the next instruction pointer of
 * that thread's scripted @ref FakeThread::ip_sequence, so a test can hold a
 * thread's IP inside a "colliding" range for a chosen number of
 * SuspendOneThread retries and then move it out. sleep() only records its
 * argument, so a retry costs no real time. suspendThread()/resumeThread() only
 * update a per-thread counter; no real thread is ever suspended.
 *
 * Opt-in extras (all off by default, so a fake that never calls them behaves
 * exactly as described above): failSnapshot(), failOpenThreadFor() and
 * failSuspendThreadFor() inject Win32 failures; setOwnerProcessFor() reports a
 * thread as owned by another process; hideThreadBeforePass() keeps a thread out
 * of the first Thread32First/Next walks of a snapshot, modelling a thread that
 * appears between suspendOtherThreads' counting and suspending passes.
 *
 * Handles: createToolhelp32Snapshot() and openThread() return real, unnamed
 * event handles created by the fake. The code under test closes them with the
 * real CloseHandle (CloseHandle is outside the seam), so an invented handle
 * value could close an unrelated handle of the test process. Ownership of each
 * returned handle passes to the caller, exactly as with the real API.
 *
 * Memory: virtualProtect() and virtualFree() succeed without doing anything.
 * By default virtualQuery() and virtualAlloc() fail (return 0 / nullptr), so an
 * incidental BlockAlloc stops at once instead of writing through an invented
 * pointer. A test can opt in to a scripted memory model instead:
 *
 * - addRegion() scripts the address space virtualQuery() reports. Regions are
 *   pure bookkeeping on (usually fabricated) addresses; nothing is mapped and
 *   no real VirtualQuery is made. A query inside a region reports it the way
 *   VirtualQuery does: BaseAddress is the queried address rounded down to its
 *   4 KB page (but not below the region's base) and RegionSize runs from there
 *   to the region's end. A query outside every region fails.
 * - queueAllocation() supplies test-owned memory for virtualAlloc(). Each call
 *   consumes the next queued entry: an empty span makes that call fail; a span
 *   at least as long as the requested size is zero-filled (as VirtualAlloc
 *   commits zeroed pages) for the requested size and its start is returned;
 *   a shorter span fails the call. With nothing queued, the call fails. The
 *   returned pointer is the test's buffer, not the requested address: the code
 *   under test (blockAlloc) carves whatever virtualAlloc returns, so the
 *   candidate addresses can be fabricated while the carved memory is real.
 * - virtualQueryLog() / virtualAllocLog() record every call, in order, in both
 *   the default and the scripted mode.
 *
 * Not thread-safe; one instance per test.
 */
class FakeWin32Api final : public IWin32Api
{
public:
    /// @brief One scripted address-space region reported by virtualQuery().
    struct FakeRegion
    {
        std::uintptr_t base;  ///< first byte of the region
        std::size_t size;  ///< length in bytes
        DWORD state;  ///< MEM_FREE, MEM_RESERVE or MEM_COMMIT
        DWORD protect;  ///< PAGE_* protection (may include PAGE_GUARD)
    };

    /// @brief Arguments of one recorded virtualAlloc() call.
    struct VirtualAllocCall
    {
        std::uintptr_t address;
        SIZE_T size;
        DWORD allocation_type;
        DWORD protect;
    };

    /// @brief Arguments of one recorded virtualProtect() call.
    struct VirtualProtectCall
    {
        std::uintptr_t address;
        SIZE_T size;
        DWORD new_protect;
    };

    /// @brief A fake with no threads (for memory-model tests).
    FakeWin32Api();

    /// @brief One fake thread: its id and the IP each successive
    ///        getThreadContext() reports. Once the sequence is exhausted,
    ///        getThreadContext() fails.
    struct FakeThread
    {
        DWORD thread_id;
        std::vector<PBYTE> ip_sequence;
    };

    /// @param threads Threads the fake process contains, in enumeration order.
    ///        Use ids that are not real thread ids (real ones are multiples of
    ///        4) unless a test means to list the calling thread itself, by
    ///        passing GetCurrentThreadId(), to check that mhook skips it.
    explicit FakeWin32Api(std::vector<FakeThread> threads);

    HANDLE createToolhelp32Snapshot(DWORD flags, DWORD process_id) override;
    BOOL thread32First(HANDLE snapshot, LPTHREADENTRY32 entry) override;
    BOOL thread32Next(HANDLE snapshot, LPTHREADENTRY32 entry) override;

    HANDLE openThread(DWORD access, BOOL inherit_handle, DWORD thread_id) override;
    DWORD suspendThread(HANDLE thread) override;
    DWORD resumeThread(HANDLE thread) override;
    BOOL getThreadContext(HANDLE thread, LPCONTEXT context) override;
    /// @brief Records the call (see sleepCallCount()/sleepDurations()); never sleeps.
    void sleep(DWORD milliseconds) override;

    BOOL virtualProtect(LPVOID address, SIZE_T size, DWORD new_protect, PDWORD old_protect) override;
    SIZE_T virtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length) override;
    LPVOID virtualAlloc(LPVOID address, SIZE_T size, DWORD allocation_type, DWORD protect) override;
    BOOL virtualFree(LPVOID address, SIZE_T size, DWORD free_type) override;

    /// @brief Number of resumeThread() calls made on @p thread_id's handles.
    int resumeCallCount(DWORD thread_id) const;
    /// @brief Number of suspendThread() calls made on @p thread_id's handles.
    int suspendCallCount(DWORD thread_id) const;
    /// @brief Number of getThreadContext() calls made on @p thread_id's handles.
    int getThreadContextCallCount(DWORD thread_id) const;
    /// @brief Number of sleep() calls, on any thread.
    int sleepCallCount() const { return static_cast<int>(_sleep_durations.size()); }
    /// @brief The argument of every sleep() call, in call order.
    const std::vector<DWORD>& sleepDurations() const { return _sleep_durations; }
    /// @brief Number of openThread() calls for @p thread_id, failed ones included.
    int openThreadCallCount(DWORD thread_id) const;
    /// @brief Net suspend count of @p thread_id: successful suspendThread()
    ///        calls minus resumeThread() calls that decremented it (never below 0).
    int suspendCount(DWORD thread_id) const;

    /// @brief Makes every later createToolhelp32Snapshot() call fail with
    ///        INVALID_HANDLE_VALUE (ERROR_ACCESS_DENIED); no handle is created.
    void failSnapshot() { _fail_snapshot = true; }
    /// @brief Makes every openThread() call for @p thread_id fail with NULL
    ///        (ERROR_ACCESS_DENIED). The call is still counted.
    void failOpenThreadFor(DWORD thread_id) { _fail_open.insert(thread_id); }
    /// @brief Makes every suspendThread() call on @p thread_id's handles fail with
    ///        (DWORD)-1 (ERROR_ACCESS_DENIED), leaving its suspend count
    ///        unchanged. The call is still counted.
    void failSuspendThreadFor(DWORD thread_id) { _fail_suspend.insert(thread_id); }
    /// @brief Makes the one-based @p call_number virtualProtect() call fail.
    void failVirtualProtectCall(std::size_t call_number) { _fail_virtual_protect_calls.insert(call_number); }
    /// @brief Reports @p owner_process_id, instead of the current process id, as
    ///        @p thread_id's th32OwnerProcessID.
    void setOwnerProcessFor(DWORD thread_id, DWORD owner_process_id) { _owner_process[thread_id] = owner_process_id; }
    /// @brief Hides @p thread_id from a snapshot's walks before its
    ///        @p first_pass-th one (1-based; each thread32First() call starts a
    ///        walk). With 2, the thread is missing from suspendOtherThreads'
    ///        counting pass but present in its suspending pass.
    void hideThreadBeforePass(DWORD thread_id, int first_pass) { _first_visible_pass[thread_id] = first_pass; }

    /// @brief Adds a region to the scripted address space. Regions must not
    ///        overlap; the first one containing a queried address wins.
    void addRegion(const FakeRegion& region);
    /// @brief Queues the memory the next unanswered virtualAlloc() call hands
    ///        out; an empty span makes that call fail. @p memory must outlive
    ///        every use of the returned pointer and be suitably aligned for
    ///        whatever the code under test stores in it.
    void queueAllocation(std::span<std::byte> memory);
    /// @brief Address of every virtualQuery() call, in call order.
    const std::vector<std::uintptr_t>& virtualQueryLog() const { return _query_log; }
    /// @brief Arguments of every virtualAlloc() call, in call order.
    const std::vector<VirtualAllocCall>& virtualAllocLog() const { return _alloc_log; }
    /// @brief Arguments of every virtualProtect() call, in call order.
    const std::vector<VirtualProtectCall>& virtualProtectLog() const { return _protect_log; }

private:
    /// Fake thread behind @p thread, or nullptr for an unknown handle.
    FakeThread* threadFor(HANDLE thread);
    /// Fills @p entry with thread @p index; FALSE (ERROR_NO_MORE_FILES) past the end.
    BOOL fillEntry(size_t index, LPTHREADENTRY32 entry);
    /// Index of the first thread at or after @p index visible in walk @p pass,
    /// or _threads.size() if there is none.
    size_t nextVisible(size_t index, int pass) const;

    /// Position of one snapshot's current walk.
    struct SnapshotCursor
    {
        size_t index = 0;  ///< thread the walk is on (_threads.size() at the end)
        int pass = 0;  ///< 1-based number of the current walk (thread32First calls)
    };
    /// Creates a real, unnamed event handle; ownership passes to the caller.
    static HANDLE newOwnedHandle();

    std::vector<FakeThread> _threads;
    std::unordered_map<HANDLE, size_t> _handle_to_thread_index;
    std::unordered_map<HANDLE, SnapshotCursor> _snapshot_cursor;
    std::unordered_map<DWORD, size_t> _ip_sequence_position;
    std::unordered_map<DWORD, int> _suspend_count;
    std::unordered_map<DWORD, int> _resume_calls;
    std::unordered_map<DWORD, int> _suspend_calls;
    std::unordered_map<DWORD, int> _get_context_calls;
    std::vector<DWORD> _sleep_durations;
    std::unordered_map<DWORD, int> _open_calls;

    bool _fail_snapshot = false;
    std::unordered_set<DWORD> _fail_open;
    std::unordered_set<DWORD> _fail_suspend;
    std::unordered_set<std::size_t> _fail_virtual_protect_calls;
    std::unordered_map<DWORD, DWORD> _owner_process;
    std::unordered_map<DWORD, int> _first_visible_pass;

    std::vector<FakeRegion> _regions;
    std::deque<std::span<std::byte>> _allocations;
    std::vector<std::uintptr_t> _query_log;
    std::vector<VirtualAllocCall> _alloc_log;
    std::vector<VirtualProtectCall> _protect_log;
};

}  // namespace mhook::test
