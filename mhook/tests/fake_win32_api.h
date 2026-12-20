#pragma once

#include <cstddef>

#include <unordered_map>
#include <vector>

#include <mhook/win32_api.h>

namespace mhook::test
{

/**
 * @brief In-memory IWin32Api test double for mhook.cpp's thread-suspension
 *        logic.
 *
 * Models a fixed set of fake threads, each owned by the current process.
 * Every getThreadContext() call on a thread reports the next instruction
 * pointer of that thread's scripted @ref FakeThread::ip_sequence, so a test
 * can hold a thread's IP inside a "colliding" range for a chosen number of
 * SuspendOneThread retries and then move it out.
 *
 * Handles: createToolhelp32Snapshot() and openThread() return real, unnamed
 * event handles created by the fake. The code under test closes them with the
 * real CloseHandle (CloseHandle is outside the seam), so an invented handle
 * value could close an unrelated handle of the test process. Ownership of each
 * returned handle passes to the caller, exactly as with the real API.
 *
 * Memory: virtualProtect() and virtualFree() succeed without doing anything;
 * virtualQuery() and virtualAlloc() fail (return 0 / nullptr), so an incidental
 * BlockAlloc stops at once instead of writing through an invented pointer.
 * Memory allocation is not modelled.
 *
 * Not thread-safe; one instance per test.
 */
class FakeWin32Api final : public IWin32Api
{
public:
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
};

}  // namespace mhook::test
