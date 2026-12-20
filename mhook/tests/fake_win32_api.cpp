#include "fake_win32_api.h"

#include <cstdint>

#include <utility>

namespace mhook::test
{

namespace
{

int countFor(const std::unordered_map<DWORD, int>& counts, DWORD thread_id)
{
    auto it = counts.find(thread_id);
    return it == counts.end() ? 0 : it->second;
}

}  // namespace

FakeWin32Api::FakeWin32Api(std::vector<FakeThread> threads)
    : _threads(std::move(threads))
{
}

HANDLE FakeWin32Api::newOwnedHandle()
{
    return CreateEventW(nullptr, TRUE, FALSE, nullptr);
}

FakeWin32Api::FakeThread* FakeWin32Api::threadFor(HANDLE thread)
{
    auto it = _handle_to_thread_index.find(thread);
    return it == _handle_to_thread_index.end() ? nullptr : &_threads[it->second];
}

BOOL FakeWin32Api::fillEntry(size_t index, LPTHREADENTRY32 entry)
{
    if (index >= _threads.size()) {
        SetLastError(ERROR_NO_MORE_FILES);
        return FALSE;
    }
    entry->cntUsage = 0;
    entry->th32ThreadID = _threads[index].thread_id;
    entry->th32OwnerProcessID = GetCurrentProcessId();
    entry->tpBasePri = THREAD_PRIORITY_NORMAL;
    entry->tpDeltaPri = 0;
    entry->dwFlags = 0;
    return TRUE;
}

HANDLE FakeWin32Api::createToolhelp32Snapshot(DWORD /*flags*/, DWORD /*process_id*/)
{
    HANDLE snapshot = newOwnedHandle();
    if (snapshot == nullptr) {
        return INVALID_HANDLE_VALUE;  // CreateToolhelp32Snapshot's failure value
    }
    _snapshot_cursor[snapshot] = 0;
    return snapshot;
}

BOOL FakeWin32Api::thread32First(HANDLE snapshot, LPTHREADENTRY32 entry)
{
    auto it = _snapshot_cursor.find(snapshot);
    if (it == _snapshot_cursor.end()) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    it->second = 0;
    return fillEntry(0, entry);
}

BOOL FakeWin32Api::thread32Next(HANDLE snapshot, LPTHREADENTRY32 entry)
{
    auto it = _snapshot_cursor.find(snapshot);
    if (it == _snapshot_cursor.end()) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    size_t& cursor = it->second;
    if (cursor < _threads.size()) {
        ++cursor;
    }
    return fillEntry(cursor, entry);
}

HANDLE FakeWin32Api::openThread(DWORD /*access*/, BOOL /*inherit_handle*/, DWORD thread_id)
{
    for (size_t i = 0; i < _threads.size(); ++i) {
        if (_threads[i].thread_id == thread_id) {
            HANDLE thread = newOwnedHandle();
            if (thread != nullptr) {
                // A closed handle's value can be reused by the OS; overwrite.
                _handle_to_thread_index[thread] = i;
            }
            return thread;
        }
    }
    SetLastError(ERROR_INVALID_PARAMETER);
    return nullptr;
}

DWORD FakeWin32Api::suspendThread(HANDLE thread)
{
    FakeThread* fake = threadFor(thread);
    if (fake == nullptr) {
        SetLastError(ERROR_INVALID_HANDLE);
        return static_cast<DWORD>(-1);
    }
    ++_suspend_calls[fake->thread_id];
    return static_cast<DWORD>(_suspend_count[fake->thread_id]++);  // previous count
}

DWORD FakeWin32Api::resumeThread(HANDLE thread)
{
    FakeThread* fake = threadFor(thread);
    if (fake == nullptr) {
        SetLastError(ERROR_INVALID_HANDLE);
        return static_cast<DWORD>(-1);
    }
    ++_resume_calls[fake->thread_id];
    int& count = _suspend_count[fake->thread_id];
    const int previous = count;
    if (count > 0) {
        --count;
    }
    return static_cast<DWORD>(previous);
}

BOOL FakeWin32Api::getThreadContext(HANDLE thread, LPCONTEXT context)
{
    FakeThread* fake = threadFor(thread);
    if (fake == nullptr) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    ++_get_context_calls[fake->thread_id];
    size_t& position = _ip_sequence_position[fake->thread_id];
    if (position >= fake->ip_sequence.size()) {
        SetLastError(ERROR_GEN_FAILURE);
        return FALSE;
    }
    const auto ip = reinterpret_cast<std::uintptr_t>(fake->ip_sequence[position++]);
#if defined(_M_X64)
    context->Rip = static_cast<DWORD64>(ip);
#elif defined(_M_IX86)
    context->Eip = static_cast<DWORD>(ip);
#else
#    error "FakeWin32Api supports only x86 and x64"
#endif
    return TRUE;
}

BOOL FakeWin32Api::virtualProtect(LPVOID /*address*/, SIZE_T /*size*/, DWORD /*new_protect*/, PDWORD old_protect)
{
    if (old_protect != nullptr) {
        *old_protect = PAGE_EXECUTE_READ;
    }
    return TRUE;
}

SIZE_T FakeWin32Api::virtualQuery(LPCVOID /*address*/, PMEMORY_BASIC_INFORMATION /*buffer*/, SIZE_T /*length*/)
{
    SetLastError(ERROR_INVALID_PARAMETER);
    return 0;
}

LPVOID FakeWin32Api::virtualAlloc(LPVOID /*address*/, SIZE_T /*size*/, DWORD /*allocation_type*/, DWORD /*protect*/)
{
    SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return nullptr;
}

BOOL FakeWin32Api::virtualFree(LPVOID /*address*/, SIZE_T /*size*/, DWORD /*free_type*/)
{
    return TRUE;
}

int FakeWin32Api::resumeCallCount(DWORD thread_id) const
{
    return countFor(_resume_calls, thread_id);
}

int FakeWin32Api::suspendCallCount(DWORD thread_id) const
{
    return countFor(_suspend_calls, thread_id);
}

int FakeWin32Api::getThreadContextCallCount(DWORD thread_id) const
{
    return countFor(_get_context_calls, thread_id);
}

}  // namespace mhook::test
