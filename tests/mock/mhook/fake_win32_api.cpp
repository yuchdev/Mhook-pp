#include "fake_win32_api.h"

#include <cstdint>
#include <cstring>

#include <utility>

namespace mhook::test
{

namespace
{

/// Page granularity virtualQuery() rounds BaseAddress down to, as VirtualQuery does.
constexpr std::uintptr_t cPageSize = 0x1000;

int countFor(const std::unordered_map<DWORD, int>& counts, DWORD thread_id)
{
    auto it = counts.find(thread_id);
    return it == counts.end() ? 0 : it->second;
}

}  // namespace

FakeWin32Api::FakeWin32Api()
    : FakeWin32Api(std::vector<FakeThread> {})
{
}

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
    const DWORD thread_id = _threads[index].thread_id;
    auto owner = _owner_process.find(thread_id);
    entry->th32ThreadID = thread_id;
    entry->th32OwnerProcessID = owner == _owner_process.end() ? GetCurrentProcessId() : owner->second;
    entry->tpBasePri = THREAD_PRIORITY_NORMAL;
    entry->tpDeltaPri = 0;
    entry->dwFlags = 0;
    return TRUE;
}

size_t FakeWin32Api::nextVisible(size_t index, int pass) const
{
    for (; index < _threads.size(); ++index) {
        auto hidden = _first_visible_pass.find(_threads[index].thread_id);
        if (hidden == _first_visible_pass.end() || pass >= hidden->second) {
            break;
        }
    }
    return index;
}

HANDLE FakeWin32Api::createToolhelp32Snapshot(DWORD /*flags*/, DWORD /*process_id*/)
{
    if (_fail_snapshot) {
        SetLastError(ERROR_ACCESS_DENIED);
        return INVALID_HANDLE_VALUE;
    }
    HANDLE snapshot = newOwnedHandle();
    if (snapshot == nullptr) {
        return INVALID_HANDLE_VALUE;  // CreateToolhelp32Snapshot's failure value
    }
    _snapshot_cursor[snapshot] = SnapshotCursor {};
    return snapshot;
}

BOOL FakeWin32Api::thread32First(HANDLE snapshot, LPTHREADENTRY32 entry)
{
    auto it = _snapshot_cursor.find(snapshot);
    if (it == _snapshot_cursor.end()) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    SnapshotCursor& cursor = it->second;
    ++cursor.pass;
    cursor.index = nextVisible(0, cursor.pass);
    return fillEntry(cursor.index, entry);
}

BOOL FakeWin32Api::thread32Next(HANDLE snapshot, LPTHREADENTRY32 entry)
{
    auto it = _snapshot_cursor.find(snapshot);
    if (it == _snapshot_cursor.end()) {
        SetLastError(ERROR_INVALID_HANDLE);
        return FALSE;
    }
    SnapshotCursor& cursor = it->second;
    if (cursor.index < _threads.size()) {
        cursor.index = nextVisible(cursor.index + 1, cursor.pass);
    }
    return fillEntry(cursor.index, entry);
}

HANDLE FakeWin32Api::openThread(DWORD /*access*/, BOOL /*inherit_handle*/, DWORD thread_id)
{
    ++_open_calls[thread_id];
    if (_fail_open.contains(thread_id)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return nullptr;
    }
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
    if (_fail_suspend.contains(fake->thread_id)) {
        SetLastError(ERROR_ACCESS_DENIED);
        return static_cast<DWORD>(-1);
    }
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

void FakeWin32Api::sleep(DWORD milliseconds)
{
    _sleep_durations.push_back(milliseconds);
}

BOOL FakeWin32Api::virtualProtect(LPVOID address, SIZE_T size, DWORD new_protect, PDWORD old_protect)
{
    _protect_log.push_back({reinterpret_cast<std::uintptr_t>(address), size, new_protect});
    if (_fail_virtual_protect_calls.contains(_protect_log.size())) {
        SetLastError(ERROR_ACCESS_DENIED);
        return FALSE;
    }
    if (old_protect != nullptr) {
        *old_protect = PAGE_EXECUTE_READ;
    }
    return TRUE;
}

SIZE_T FakeWin32Api::virtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length)
{
    const auto queried = reinterpret_cast<std::uintptr_t>(address);
    _query_log.push_back(queried);
    if (buffer == nullptr || length < sizeof(MEMORY_BASIC_INFORMATION)) {
        SetLastError(ERROR_BAD_LENGTH);
        return 0;
    }
    for (const FakeRegion& region : _regions) {
        if (queried < region.base || queried - region.base >= region.size) {
            continue;
        }
        const std::uintptr_t page = queried / cPageSize * cPageSize;
        const std::uintptr_t reported_base = page < region.base ? region.base : page;
        const bool is_free = region.state == MEM_FREE;
        *buffer = MEMORY_BASIC_INFORMATION {};
        buffer->BaseAddress = reinterpret_cast<PVOID>(reported_base);
        buffer->AllocationBase = is_free ? nullptr : reinterpret_cast<PVOID>(region.base);
        buffer->AllocationProtect = is_free ? 0 : region.protect;
        buffer->RegionSize = region.base + region.size - reported_base;
        buffer->State = region.state;
        buffer->Protect = region.protect;
        buffer->Type = is_free ? 0 : MEM_PRIVATE;
        return sizeof(MEMORY_BASIC_INFORMATION);
    }
    SetLastError(ERROR_INVALID_PARAMETER);
    return 0;
}

LPVOID FakeWin32Api::virtualAlloc(LPVOID address, SIZE_T size, DWORD allocation_type, DWORD protect)
{
    _alloc_log.push_back({reinterpret_cast<std::uintptr_t>(address), size, allocation_type, protect});
    if (_allocations.empty()) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    const std::span<std::byte> memory = _allocations.front();
    _allocations.pop_front();
    if (memory.empty() || memory.size() < size) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    std::memset(memory.data(), 0, size);  // VirtualAlloc commits zero-filled pages
    return memory.data();
}

void FakeWin32Api::addRegion(const FakeRegion& region)
{
    _regions.push_back(region);
}

void FakeWin32Api::queueAllocation(std::span<std::byte> memory)
{
    _allocations.push_back(memory);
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

int FakeWin32Api::openThreadCallCount(DWORD thread_id) const
{
    return countFor(_open_calls, thread_id);
}

int FakeWin32Api::suspendCount(DWORD thread_id) const
{
    return countFor(_suspend_count, thread_id);
}

}  // namespace mhook::test
