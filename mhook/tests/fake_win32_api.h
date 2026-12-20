#pragma once

#include <cstddef>
#include <cstdint>

#include <deque>
#include <span>
#include <unordered_map>
#include <vector>

#include <mhook/win32_api.h>

namespace mhook::test
{

/**
 * @brief In-memory IWin32Api test double for mhook.cpp's thread-suspension
 *        and trampoline-memory logic.
 *
 * Models a fixed set of fake threads, each owned by the current process.
 * Every getThreadContext() call on a thread reports the next instruction
 * pointer of that thread's scripted @ref FakeThread::ip_sequence, so a test
 * can hold a thread's IP inside a "colliding" range for a chosen number of
 * SuspendOneThread retries and then move it out. sleep() only records its
 * argument, so a retry costs no real time.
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
    ///        Their ids must differ from the calling thread's id, which mhook
    ///        skips.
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

private:
    /// Fake thread behind @p thread, or nullptr for an unknown handle.
    FakeThread* threadFor(HANDLE thread);
    /// Fills @p entry with thread @p index; FALSE (ERROR_NO_MORE_FILES) past the end.
    BOOL fillEntry(size_t index, LPTHREADENTRY32 entry);
    /// Creates a real, unnamed event handle; ownership passes to the caller.
    static HANDLE newOwnedHandle();

    std::vector<FakeThread> _threads;
    std::unordered_map<HANDLE, size_t> _handle_to_thread_index;
    std::unordered_map<HANDLE, size_t> _snapshot_cursor;
    std::unordered_map<DWORD, size_t> _ip_sequence_position;
    std::unordered_map<DWORD, int> _suspend_count;
    std::unordered_map<DWORD, int> _resume_calls;
    std::unordered_map<DWORD, int> _suspend_calls;
    std::unordered_map<DWORD, int> _get_context_calls;
    std::vector<DWORD> _sleep_durations;

    std::vector<FakeRegion> _regions;
    std::deque<std::span<std::byte>> _allocations;
    std::vector<std::uintptr_t> _query_log;
    std::vector<VirtualAllocCall> _alloc_log;
};

}  // namespace mhook::test
