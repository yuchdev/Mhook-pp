// Copyright (c) 2007-2008, Marton Anka, 2018 Yurii Cherkasov
//
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sub-license,
// and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
// IN THE SOFTWARE.

#include <Windows.h>
#include <cassert>
#include <cctype>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <stdio.h>
#include <tlhelp32.h>

#include <algorithm>
#include <initializer_list>
#include <mutex>
#include <new>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

// All decoding goes through disasm-pp (milestone 0004); mhook includes no
// disasm header and calls no disasm C function (ruling D8).
#include <disasm-pp/disasm.hpp>
#include <mhook/mhook.h>
#include <mhook/win32_api.h>

#include "mhook_internal.h"

//=========================================================================
#ifndef cntof
#    define cntof(a) (sizeof(a) / sizeof(a[0]))
#endif

//=========================================================================
#ifndef GOOD_HANDLE
#    define GOOD_HANDLE(a) ((a != INVALID_HANDLE_VALUE) && (a != NULL))
#endif

//=========================================================================
#ifndef gle
#    define gle GetLastError
#endif

//=========================================================================
#ifndef ODPRINTF

#    ifdef _DEBUG
#        define ODPRINTF(a) odprintf a
#    else
#        define ODPRINTF(a)
#    endif

inline void __cdecl odprintf(PCSTR format, ...)
{
    va_list args;
    va_start(args, format);
    int len = _vscprintf(format, args);
    if (len > 0) {
        len += (1 + 2);
        PSTR buf = (PSTR)malloc(len);
        if (buf) {
            len = vsprintf_s(buf, len, format, args);
            if (len > 0) {
                while (len && isspace(buf[len - 1])) {
                    len--;
                }
                buf[len++] = '\r';
                buf[len++] = '\n';
                buf[len] = 0;
                OutputDebugStringA(buf);
            }
            free(buf);
        }
        va_end(args);
    }
}

inline void __cdecl odprintf(PCWSTR format, ...)
{
    va_list args;
    va_start(args, format);
    int len = _vscwprintf(format, args);
    if (len > 0) {
        len += (1 + 2);
        PWSTR buf = (PWSTR)malloc(sizeof(WCHAR) * len);
        if (buf) {
            len = vswprintf_s(buf, len, format, args);
            if (len > 0) {
                while (len && iswspace(buf[len - 1])) {
                    len--;
                }
                buf[len++] = L'\r';
                buf[len++] = L'\n';
                buf[len] = 0;
                OutputDebugStringW(buf);
            }
            free(buf);
        }
        va_end(args);
    }
}

#endif  // #ifndef ODPRINTF

//=========================================================================
// The trampoline structure - stores every bit of info about a hook
// (mhook::detail::Trampoline, declared in mhook_internal.h)
using mhook::detail::Trampoline;

//=========================================================================
// The patch data structures - store info about rip-relative instructions
// during hook placement
// (mhook::detail::RipInfo and mhook::detail::PatchData, declared in mhook_internal.h)
using mhook::detail::PatchData;

//=========================================================================
// Global vars
// The trampoline lists are mhook::detail globals (declared in
// mhook_internal.h) so mhook_tests can inspect them; guarded by hookLock().
Trampoline* mhook::detail::gHooks = nullptr;
Trampoline* mhook::detail::gFreeList = nullptr;
#define MHOOK_JMPSIZE 5
#define MHOOK_MINALLOCSIZE 4096

//=========================================================================
// Thread-suspension, Sleep and memory-protection Win32 calls go through an
// mhook::IWin32Api (mhook/win32_api.h) so unit tests can substitute a fake.
// The Toolhelp functions (CreateToolhelp32Snapshot, Thread32First,
// Thread32Next) are still bound dynamically from kernel32, now inside the
// default implementation, mhook::defaultWin32Api() (src/win32_api.cpp).

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Remove the trampoline from the specified list, updating the head pointer
// if necessary.
//=========================================================================
void mhook::detail::listRemove(Trampoline*& list_head, Trampoline& node) noexcept
{
    if (node.pPrevTrampoline != nullptr) {
        node.pPrevTrampoline->pNextTrampoline = node.pNextTrampoline;
    }

    if (node.pNextTrampoline != nullptr) {
        node.pNextTrampoline->pPrevTrampoline = node.pPrevTrampoline;
    }

    if (list_head == &node) {
        list_head = node.pNextTrampoline;
        if (list_head != nullptr) {
            assert(list_head->pPrevTrampoline == nullptr);
        }
    }

    node.pPrevTrampoline = nullptr;
    node.pNextTrampoline = nullptr;
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Prepend the trampoline to the specified list and update the head pointer.
//=========================================================================
void mhook::detail::listPrepend(Trampoline*& list_head, Trampoline& node) noexcept
{
    node.pPrevTrampoline = nullptr;
    node.pNextTrampoline = list_head;
    if (list_head != nullptr) {
        list_head->pPrevTrampoline = &node;
    }
    list_head = &node;
}

//=========================================================================
// Global lock; see mhook_internal.h. Placement-new into static storage that is
// never destroyed (the same pattern as mhook::defaultWin32Api()), so the lock
// outlives every other static and Mhook_Unhook stays usable from another
// static destructor. The function-local static gives thread-safe first-use
// initialisation, replacing the old racy g_bVarsInitialized flag.
// (This relies on MSVC's /Zc:threadSafeInit, on by default; never disable it.)
mhook::detail::CriticalSection& mhook::detail::hookLock() noexcept
{
    alignas(CriticalSection) static unsigned char storage[sizeof(CriticalSection)];
    static CriticalSection* const instance = new (storage) CriticalSection;
    return *instance;
}

//=========================================================================
// Internal helpers for skipJumps: read target code in place, byte by byte for
// patterns and via memcpy for operands (no misaligned/type-punned loads).
//=========================================================================
namespace
{

/// True if the bytes at @p code begin with @p pattern. Compares left to right
/// and stops at the first mismatch, so it reads no further than the original
/// short-circuiting `p[0] == a && p[1] == b ...` checks did.
[[nodiscard]] bool startsWith(const std::byte* code, std::initializer_list<unsigned char> pattern) noexcept
{
    for (const unsigned char expected : pattern) {
        if (*code != std::byte {expected}) {
            return false;
        }
        ++code;
    }
    return true;
}

/// Reads a trivially copyable T stored (possibly unaligned) at @p at.
template<typename T>
[[nodiscard]] T readUnaligned(const std::byte* at) noexcept
{
    static_assert(std::is_trivially_copyable_v<T>);
    T value;
    std::memcpy(&value, at, sizeof(T));
    return value;
}

}  // namespace

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Skip over jumps that lead to the real function. Gets around import
// jump tables, etc. Recursive, exactly like the original SkipJumps: each
// recognised jump tail-calls skipJumps on its destination. There is no cycle
// guard (a known limitation, kept on purpose; see the header).
//=========================================================================
std::byte* mhook::detail::skipJumps(std::byte* code) noexcept
{
    std::byte* const originalCode = code;
#if defined(_M_IX86) || defined(_M_X64)
#    ifdef _M_IX86
    // mov edi,edi: hot patch point
    if (startsWith(code, {0x8b, 0xff})) {
        code += 2;
    }
    // push ebp; mov ebp, esp; pop ebp;
    // "collapsed" stackframe generated by MSVC
    if (startsWith(code, {0x55, 0x8b, 0xec, 0x5d})) {
        code += 4;
    }
#    endif
    if (startsWith(code, {0xff, 0x25})) {
#    ifdef _M_IX86
        // on x86 we have an absolute pointer...
        const auto* const pointerSlot = readUnaligned<const std::byte*>(code + 2);
        // ... that shows us an absolute pointer.
        return skipJumps(readUnaligned<std::byte*>(pointerSlot));
#    elif defined _M_X64
        // on x64 we have a 32-bit offset...
        const auto offset = readUnaligned<std::int32_t>(code + 2);
        // ... that shows us an absolute pointer
        return skipJumps(readUnaligned<std::byte*>(code + 6 + offset));
    }
    else if (startsWith(code, {0x48, 0xff, 0x25})) {
        // or we can have the same with a REX prefix
        const auto offset = readUnaligned<std::int32_t>(code + 3);
        // ... that shows us an absolute pointer
        return skipJumps(readUnaligned<std::byte*>(code + 7 + offset));
#    endif
    }
    else if (startsWith(code, {0xe9})) {
        // here the behavior is identical, we have...
        // ...a 32-bit offset to the destination.
        return skipJumps(code + 5 + readUnaligned<std::int32_t>(code + 1));
    }
    else if (startsWith(code, {0xeb})) {
        // and finally an 8-bit (signed) offset to the destination
        return skipJumps(code + 2 + readUnaligned<std::int8_t>(code + 1));
    }
#else
#    error unsupported platform
#endif
    // no jump found (the x86 pad skips alone do not count): the original address
    return originalCode;
}

//=========================================================================
// Internal function:
//
// Writes code at pbCode that jumps to pbJumpTo. Will attempt to do this
// in as few bytes as possible. Important on x64 where the long jump
// (0xff 0x25 ....) can take up 14 bytes.
//=========================================================================
static PBYTE EmitJump(PBYTE pbCode, PBYTE pbJumpTo)
{
#if defined(_M_IX86) || defined(_M_X64)
    PBYTE pbJumpFrom = pbCode + 5;
    SIZE_T cbDiff = pbJumpFrom > pbJumpTo ? pbJumpFrom - pbJumpTo : pbJumpTo - pbJumpFrom;
    ODPRINTF((L"mhooks: EmitJump: Jumping from %p to %p, diff is %p", pbJumpFrom, pbJumpTo, cbDiff));
    if (cbDiff <= 0x7fff0000) {
        pbCode[0] = 0xe9;
        pbCode += 1;
        *((PDWORD)pbCode) = (DWORD)(DWORD_PTR)(pbJumpTo - pbJumpFrom);
        pbCode += sizeof(DWORD);
    }
    else {
        pbCode[0] = 0xff;
        pbCode[1] = 0x25;
        pbCode += 2;
#    ifdef _M_IX86
        // on x86 we write an absolute address (just behind the instruction)
        *((PDWORD)pbCode) = (DWORD)(DWORD_PTR)(pbCode + sizeof(DWORD));
#    elif defined _M_X64
        // on x64 we write the relative address of the same location
        *((PDWORD)pbCode) = (DWORD)0;
#    endif
        pbCode += sizeof(DWORD);
        *((PDWORD_PTR)pbCode) = (DWORD_PTR)(pbJumpTo);
        pbCode += sizeof(DWORD_PTR);
    }
#else
#    error unsupported platform
#endif
    return pbCode;
}

//=========================================================================
// Internal function; see mhook_internal.h.
//=========================================================================
std::size_t mhook::detail::allocationBlockSize() noexcept
{
    SYSTEM_INFO system_info {};
    ::GetSystemInfo(&system_info);

    // Always allocate in bulk, in case the system actually has a smaller
    // allocation granularity than MHOOK_MINALLOCSIZE.
    return (std::max)(static_cast<std::size_t>(system_info.dwAllocationGranularity),
                      static_cast<std::size_t>(MHOOK_MINALLOCSIZE));
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Will attempt allocate a block of memory within the specified range, as
// near as possible to the specified function.
//=========================================================================
std::optional<std::span<Trampoline>> mhook::detail::blockAlloc(IWin32Api& api,
                                                               const std::byte* target,
                                                               const std::byte* lower,
                                                               const std::byte* upper,
                                                               std::size_t block_size) noexcept
{
    const std::size_t trampoline_count = block_size / sizeof(Trampoline);
    if (trampoline_count == 0) {
        return std::nullopt;  // cannot hold one entry (also rejects block_size == 0)
    }

    // Addresses are handled as std::uintptr_t: the candidates lie outside any
    // object, so pointer arithmetic on them would be undefined. Unsigned
    // arithmetic wraps modulo 2^N exactly as the original PBYTE arithmetic did
    // under MSVC, so the same candidates are produced.
    const auto lower_address = reinterpret_cast<std::uintptr_t>(lower);
    const auto upper_address = reinterpret_cast<std::uintptr_t>(upper);
    std::uintptr_t candidate = reinterpret_cast<std::uintptr_t>(target) / block_size * block_size;
    for (std::uintptr_t loop_count = 0; lower_address < candidate && candidate < upper_address; ++loop_count) {
        // determine current state
        ODPRINTF((L"mhooks: BlockAlloc: Looking at address %p", reinterpret_cast<void*>(candidate)));
        MEMORY_BASIC_INFORMATION mbi {};
        if (api.virtualQuery(reinterpret_cast<const void*>(candidate), &mbi, sizeof(mbi)) == 0) {
            break;
        }
        // free & large enough?
        if (mbi.State == MEM_FREE && mbi.RegionSize >= block_size) {
            // and then try to allocate it
            void* const block = api.virtualAlloc(
                reinterpret_cast<void*>(candidate), block_size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (block != nullptr) {
                ODPRINTF((L"mhooks: BlockAlloc: Allocated block at %p as %zu trampolines", block, trampoline_count));
                // Trampoline is an implicit-lifetime aggregate; see mhook_internal.h.
                const std::span<Trampoline> entries {static_cast<Trampoline*>(block), trampoline_count};
                // chain the entries in address order; the ends stay null for the caller to splice
                for (std::size_t i = 0; i < trampoline_count; ++i) {
                    entries[i].pPrevTrampoline = i == 0 ? nullptr : &entries[i - 1];
                    entries[i].pNextTrampoline = i + 1 == trampoline_count ? nullptr : &entries[i + 1];
                }
                return entries;
            }
        }

        // This is a spiral, should be -1, 1, -2, 2, -3, 3, etc. (* block_size)
        const std::uintptr_t step = block_size * (loop_count + 1);
        candidate = loop_count % 2 == 0 ? candidate - step : candidate + step;
    }

    return std::nullopt;
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Find (and take) a free trampoline inside the required range.
//=========================================================================
Trampoline* mhook::detail::findTrampolineInRange(const std::byte* lower, const std::byte* upper) noexcept
{
    // This is a standard free list, except we're doubly linked to deal with some return shenanigans.
    const auto lower_address = reinterpret_cast<std::uintptr_t>(lower);
    const auto upper_address = reinterpret_cast<std::uintptr_t>(upper);
    for (Trampoline* entry = gFreeList; entry != nullptr; entry = entry->pNextTrampoline) {
        const auto entry_address = reinterpret_cast<std::uintptr_t>(entry);
        if (lower_address < entry_address && entry_address < upper_address) {
            listRemove(gFreeList, *entry);
            return entry;
        }
    }

    return nullptr;
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Will try to allocate the trampoline structure within 2 gigabytes of
// the target function.
//=========================================================================
Trampoline* mhook::detail::trampolineAlloc(IWin32Api& api,
                                           const std::byte* target,
                                           std::int64_t limit_up,
                                           std::int64_t limit_down,
                                           std::size_t block_size) noexcept
{
    // determine lower and upper bounds for the allocation locations.
    // in the basic scenario this is +/- 2GB but IP-relative instructions
    // found in the original code may require a smaller window.
    // Computed on std::uintptr_t, which wraps exactly as the original PBYTE
    // arithmetic did, so the bounds are numerically unchanged.
    const auto target_address = reinterpret_cast<std::uintptr_t>(target);
    std::uintptr_t lower_address = target_address + static_cast<std::uintptr_t>(limit_up);
    lower_address =
        lower_address < static_cast<DWORD_PTR>(0x0000000080000000) ? std::uintptr_t {0x1} : lower_address - 0x7fff0000;
    std::uintptr_t upper_address = target_address + static_cast<std::uintptr_t>(limit_down);
    // C4310 (Win32 only): the 64-bit constants below truncate to 32 bits on x86.
    // That truncation is the existing behaviour and is kept; warning silenced only.
#ifdef _MSC_VER
#    pragma warning(push)
#    pragma warning(disable : 4310)
#endif
    upper_address = upper_address < static_cast<DWORD_PTR>(0xffffffff80000000)
        ? upper_address + static_cast<DWORD_PTR>(0x7ff80000)
        : static_cast<DWORD_PTR>(0xfffffffffff80000);
#ifdef _MSC_VER
#    pragma warning(pop)
#endif
    const auto* const lower = reinterpret_cast<const std::byte*>(lower_address);
    const auto* const upper = reinterpret_cast<const std::byte*>(upper_address);
    ODPRINTF((L"mhooks: TrampolineAlloc: Allocating for %p between %p and %p", target, lower, upper));

    // try to find a trampoline in the specified range
    Trampoline* trampoline = findTrampolineInRange(lower, upper);
    if (trampoline == nullptr) {
        // if we can't find it, then we need to allocate a new block and
        // try again. Just fail if that doesn't work.
        //
        // Fix (ARCHITECTURE.md section 9): the free list is only changed when a block
        // was carved. The original assigned BlockAlloc's result to the list
        // head unconditionally, so a failure set it to NULL and dropped every
        // existing free entry.
        if (const std::optional<std::span<Trampoline>> block = blockAlloc(api, target, lower, upper, block_size)) {
            // splice the new entries in front of the free list: the same order
            // as the original (new block first, then the old list)
            Trampoline& last = block->back();
            last.pNextTrampoline = gFreeList;
            // Fix (ruling D2): link the old head back to the new block. The
            // original never set it, so a later listRemove of the old head
            // left the block's last entry pointing at the removed node.
            if (gFreeList != nullptr) {
                gFreeList->pPrevTrampoline = &last;
            }
            gFreeList = block->data();
            trampoline = findTrampolineInRange(lower, upper);
        }
    }

    // found and allocated a trampoline?
    if (trampoline != nullptr) {
        listPrepend(gHooks, *trampoline);
    }

    return trampoline;
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Return the internal trampoline structure that belongs to a hooked function.
//=========================================================================
Trampoline* mhook::detail::trampolineGet(TrampolineAddress hooked_function) noexcept
{
    for (Trampoline* current = gHooks; current != nullptr; current = current->pNextTrampoline) {
        if (TrampolineAddress {current->codeTrampoline.data()} == hooked_function) {
            return current;
        }
    }

    return nullptr;
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Free a trampoline structure.
//=========================================================================
void mhook::detail::trampolineFree(Trampoline& trampoline, bool never_used) noexcept
{
    listRemove(gHooks, trampoline);

    // If a thread could feasibly have some of our trampoline code
    // on its stack and we yank the region from underneath it then it will
    // surely crash upon returning. So instead of freeing the
    // memory we just let it leak. Ugly, but safe.
    if (never_used) {
        listPrepend(gFreeList, trampoline);
    }
}

//=========================================================================
// Internal helpers for the thread-suspension functions.
//=========================================================================
namespace
{

/// The instruction pointer GetThreadContext(CONTEXT_CONTROL) reported.
[[nodiscard]] std::uintptr_t instructionPointer(const CONTEXT& context) noexcept
{
#ifdef _M_IX86
    return static_cast<std::uintptr_t>(context.Eip);
#elif defined _M_X64
    return static_cast<std::uintptr_t>(context.Rip);
#else
#    error unsupported platform
#endif
}

/// True for a Toolhelp entry of another thread of this process (the filter
/// both passes of suspendOtherThreads apply).
[[nodiscard]] bool isOtherThreadOfThisProcess(const THREADENTRY32& entry) noexcept
{
    return entry.th32OwnerProcessID == GetCurrentProcessId() && entry.th32ThreadID != GetCurrentThreadId();
}

/// Raises the calling thread to THREAD_PRIORITY_TIME_CRITICAL for its lifetime
/// and restores the previous priority on destruction (direct Win32 calls).
class TimeCriticalPriority
{
public:
    TimeCriticalPriority() noexcept
        : _original {GetThreadPriority(GetCurrentThread())}
    {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    }
    TimeCriticalPriority(const TimeCriticalPriority&) = delete;
    TimeCriticalPriority& operator=(const TimeCriticalPriority&) = delete;
    ~TimeCriticalPriority() { SetThreadPriority(GetCurrentThread(), _original); }

private:
    int _original;
};

}  // namespace

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Suspend a given thread and try to make sure that its instruction
// pointer is not in the given range.
//=========================================================================
mhook::detail::SuspendAttempt mhook::detail::suspendOneThread(IWin32Api& api,
                                                              DWORD thread_id,
                                                              std::span<const std::byte> patch_range) noexcept
{
    // open the thread
    UniqueHandle thread {api.openThread(THREAD_ALL_ACCESS, FALSE, thread_id)};
    if (!thread) {
        return SuspendAttempt {SuspendOutcome::OpenFailed, {}};
    }
    // attempt suspension
    if (api.suspendThread(thread.get()) == static_cast<DWORD>(-1)) {
        // couldn't suspend
        thread.reset();
        return SuspendAttempt {SuspendOutcome::SuspendFailed, {}};
    }

    const auto range_begin = reinterpret_cast<std::uintptr_t>(patch_range.data());
    const std::uintptr_t range_end = range_begin + patch_range.size();
    // see where the IP is; a failing getThreadContext ends the loop and the
    // thread counts as suspended (the original behaviour, ruling D3)
    CONTEXT ctx {};
    ctx.ContextFlags = CONTEXT_CONTROL;
    int tries = 0;
    while (api.getThreadContext(thread.get(), &ctx)) {
        const std::uintptr_t ip = instructionPointer(ctx);
        if (ip < range_begin || ip >= range_end) {
            // success, the IP is not conflicting
            ODPRINTF((L"mhooks: suspendOneThread: Successfully suspended thread %lu - IP is at %p",
                      thread_id,
                      reinterpret_cast<void*>(ip)));
            break;
        }
        if (tries < cSuspendRetryCount) {
            // oops - we should try to get the instruction pointer out of here.
            ODPRINTF((L"mhooks: suspendOneThread: suspended thread %lu - IP is at %p - IS COLLIDING WITH CODE",
                      thread_id,
                      reinterpret_cast<void*>(ip)));
            api.resumeThread(thread.get());
            api.sleep(cSuspendRetryDelayMs);
            api.suspendThread(thread.get());
            ++tries;
        }
        else {
            // we gave it all we could. (this will probably never
            // happen - unless the thread has already been suspended
            // to begin with)
            ODPRINTF(
                (L"mhooks: suspendOneThread: suspended thread %lu - IP is at %p - IS COLLIDING WITH CODE - "
                 L"CAN'T FIX",
                 thread_id,
                 reinterpret_cast<void*>(ip)));
            api.resumeThread(thread.get());
            thread.reset();
            return SuspendAttempt {SuspendOutcome::GivenUp, {}};
        }
    }
    return SuspendAttempt {SuspendOutcome::Suspended, std::move(thread)};
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Resumes all previously suspended threads in the current process.
//=========================================================================
void mhook::detail::resumeOtherThreads(IWin32Api& api, SuspendAllResult& result) noexcept
{
    // make sure things go as fast as possible
    const TimeCriticalPriority priority;
    // go through our list, and resume & close thread handles
    SuspendedThread* const threads = result.threads.get();
    for (std::size_t i = 0; i < result.thread_count; ++i) {
        SuspendedThread& thread = threads[i];
        api.resumeThread(thread.handle.get());
        thread.handle.reset();
    }
    result.thread_count = 0;
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Suspend all threads in this process while trying to make sure that their
// instruction pointer is not in the given range.
//=========================================================================
mhook::detail::SuspendAllResult mhook::detail::suspendOtherThreads(IWin32Api& api,
                                                                   std::span<const std::byte> patch_range) noexcept
{
    SuspendAllResult result;
    {
        // make sure we're the most important thread in the process
        const TimeCriticalPriority priority;
        // get a view of the threads in the system
        UniqueHandle snapshot {api.createToolhelp32Snapshot(TH32CS_SNAPTHREAD, GetCurrentProcessId())};
        if (snapshot) {
            THREADENTRY32 te {};
            te.dwSize = sizeof(te);
            // count threads in this process (except for ourselves)
            std::size_t other_thread_count = 0;
            if (api.thread32First(snapshot.get(), &te)) {
                do {
                    if (isOtherThreadOfThisProcess(te)) {
                        ++other_thread_count;
                    }
                    te.dwSize = sizeof(te);
                } while (api.thread32Next(snapshot.get(), &te));
            }
            ODPRINTF((L"mhooks: suspendOtherThreads: counted %zu other threads", other_thread_count));
            if (other_thread_count != 0) {
                // All memory is allocated here, before any thread is suspended:
                // allocating while other threads are suspended could deadlock on
                // a heap lock one of them holds. A std::bad_alloc here is the
                // original's malloc failure.
                bool allocation_failed = false;
                try {
                    result.threads = std::make_unique<SuspendedThread[]>(other_thread_count);
                }
                catch (const std::bad_alloc&) {
                    allocation_failed = true;
                }
                if (!allocation_failed) {
                    SuspendedThread* const threads = result.threads.get();
                    te.dwSize = sizeof(te);
                    // go through every thread
                    if (api.thread32First(snapshot.get(), &te)) {
                        do {
                            if (isOtherThreadOfThisProcess(te)) {
                                // Both passes walk the same immutable snapshot, so
                                // this pass cannot see more threads than were
                                // counted. The bound is defensive (ruling D15): the
                                // original wrote past its buffer in that case; this
                                // stops instead, and the array never reallocates.
                                if (result.thread_count == other_thread_count) {
                                    break;
                                }
                                // attempt to suspend it
                                SuspendAttempt attempt = suspendOneThread(api, te.th32ThreadID, patch_range);
                                if (attempt.outcome == SuspendOutcome::Suspended) {
                                    ODPRINTF(
                                        (L"mhooks: suspendOtherThreads: successfully suspended %lu", te.th32ThreadID));
                                    threads[result.thread_count++] =
                                        SuspendedThread {std::move(attempt.handle), te.th32ThreadID};
                                }
                                else {
                                    ODPRINTF((L"mhooks: suspendOtherThreads: error while suspending thread %lu: %d",
                                              te.th32ThreadID,
                                              static_cast<int>(attempt.outcome)));
                                    // Failures on thread suspension are ignored on
                                    // purpose (best effort): it's pretty unlikely that
                                    // we'll fail - and even if we do, the chances
                                    // of a thread's IP being in the wrong place
                                    // is pretty small.
                                }
                            }
                            te.dwSize = sizeof(te);
                        } while (api.thread32Next(snapshot.get(), &te));
                    }
                }
                // on allocation failure (the original's malloc-failure path) the
                // threads suspended so far are resumed below, so none stays suspended
                result.succeeded = !allocation_failed;
            }
            snapshot.reset();
        }
        else {
            ODPRINTF((L"mhooks: suspendOtherThreads: can't CreateToolhelp32Snapshot: %d", gle()));
        }
        // the priority is restored here, before the failure path below
    }
    if (!result.succeeded) {
        ODPRINTF((L"mhooks: suspendOtherThreads: Had a problem (or not running multithreaded), resuming all threads."));
        resumeOtherThreads(api, result);
    }
    return result;
}

//=========================================================================
// Resumes, on scope exit, whatever is still in a suspended-thread list.
// Mhook_SetHook/Mhook_Unhook resume explicitly at the original points (which
// empties the list, so this is then a no-op); the guard only makes sure no
// path can leave threads suspended. Declared after the hook lock, so it runs
// while the lock is still held.
//=========================================================================
namespace
{

class ResumeOnScopeExit
{
public:
    ResumeOnScopeExit(mhook::IWin32Api& api, mhook::detail::SuspendAllResult& threads) noexcept
        : _api {api}
        , _threads {threads}
    {
    }
    ResumeOnScopeExit(const ResumeOnScopeExit&) = delete;
    ResumeOnScopeExit& operator=(const ResumeOnScopeExit&) = delete;
    ~ResumeOnScopeExit()
    {
        if (_threads.thread_count != 0) {
            mhook::detail::resumeOtherThreads(_api, _threads);
        }
    }

private:
    mhook::IWin32Api& _api;
    mhook::detail::SuspendAllResult& _threads;
};

}  // namespace

//=========================================================================
// Internal function; see mhook_internal.h.
//
// If IP-relative addressing has been detected, fix up the copied code so each
// displacement still points to the original location.
//=========================================================================
void mhook::detail::fixupIpRelativeAddressing(std::span<std::byte> trampoline_code,
                                              std::int64_t trampoline_to_target_offset,
                                              const PatchData& patch_data) noexcept
{
#if defined _M_X64
    for (std::size_t i = 0; i < patch_data.rip_count; i++) {
        const RipInfo& rip = patch_data.rips[i];
        assert(rip.offset + sizeof(std::uint32_t) <= trampoline_code.size());
        // (DWORD)(displacement - offset) in the original; unsigned wrap-around
        // yields the same low 32 bits without signed-overflow UB.
        const auto new_displacement = static_cast<std::uint32_t>(
            static_cast<std::uint64_t>(rip.displacement) - static_cast<std::uint64_t>(trampoline_to_target_offset));
        ODPRINTF(
            (L"mhooks: fixing up RIP instruction operand for code at 0x%p: "
             L"old displacement: 0x%8.8x, new displacement: 0x%8.8x",
             trampoline_code.data() + rip.offset,
             static_cast<DWORD>(rip.displacement),
             new_displacement));
        std::memcpy(trampoline_code.data() + rip.offset, &new_displacement, sizeof(new_displacement));
    }
#else
    // No RIP-relative fixup exists on x86; parameters intentionally unused.
    static_cast<void>(trampoline_code);
    static_cast<void>(trampoline_to_target_offset);
    static_cast<void>(patch_data);
#endif
}

//=========================================================================
// Internal helpers for disassembleAndSkip and its caller.
//=========================================================================
namespace
{

/// disasm-pp decode mode for the architecture mhook is built for.
#ifdef _M_IX86
constexpr disasmpp::Mode cDecodeMode = disasmpp::Mode::X86;
#elif defined _M_X64
constexpr disasmpp::Mode cDecodeMode = disasmpp::Mode::X64;
#else
#    error unsupported platform
#endif

/// True for the categories at which disassembleAndSkip must stop: returns,
/// jumps and calls cannot be relocated into a trampoline. These are exactly
/// the original's ITYPE_RET, ITYPE_BRANCH, ITYPE_BRANCHCC, ITYPE_CALL and
/// ITYPE_CALLCC, which disasm-pp maps one-to-one to the five categories below.
/// Every enumerator is listed (no default), so the mapping is visibly exhaustive.
[[nodiscard]] constexpr bool endsRelocatableCode(disasmpp::Category category) noexcept
{
    switch (category) {
        case disasmpp::Category::Ret:
        case disasmpp::Category::Branch:
        case disasmpp::Category::ConditionalBranch:
        case disasmpp::Category::Call:
        case disasmpp::Category::ConditionalCall:
            return true;
        case disasmpp::Category::Other:
        case disasmpp::Category::Mov:
        case disasmpp::Category::Lea:
        case disasmpp::Category::Nop:
            return false;
    }
    return false;
}

#if defined _M_X64
/// x64: true if @p instruction is the IP-relative form disassembleAndSkip can
/// relocate: `mov`/`lea` with a 64-bit operand size, two operands, and a
/// `[rip+disp32]` operand in position 1 (`mov reg, [rip+d]`) or 0
/// (`mov [rip+d], reg`) whose register is RIP.
///
/// The original tested operand 1 and then operand 0, each for OP_IPREL plus
/// AMD64_REG_RIP; disasm-pp reports only the first OP_IPREL operand. The two
/// agree because an instruction has at most one OP_IPREL operand: x86 encodes
/// at most one ModRM memory operand, and disasm's only other OP_IPREL source,
/// a relative branch/call target, never occurs on a Mov or Lea. So "operand 1
/// or operand 0 is OP_IPREL with RIP" is "the OP_IPREL operand is 0 or 1 and
/// uses RIP". (operand_count == 2 already bounds the index to 0 or 1; the
/// explicit test keeps the original's two positions visible.)
[[nodiscard]] bool isSupportedRipRelative(const disasmpp::DecodedInstruction& instruction) noexcept
{
    const bool is_mov_or_lea =
        instruction.category == disasmpp::Category::Mov || instruction.category == disasmpp::Category::Lea;
    const bool has_rip_operand_0_or_1 = instruction.rip_relative_operand.has_value()
        && *instruction.rip_relative_operand <= 1 && instruction.rip_relative_operand_uses_rip;
    return is_mov_or_lea && instruction.is_relative && instruction.operand_size == 8 && instruction.operand_count == 2
        && has_rip_operand_0_or_1;
}
#endif

}  // namespace

//=========================================================================
// Internal function; see mhook_internal.h.
//=========================================================================
std::size_t mhook::detail::decodableCodeSize(IWin32Api& api, const std::byte* target) noexcept
{
    std::size_t readable = 0;
    const std::byte* cursor = target;
    while (readable < cMaxCodeBytes) {
        MEMORY_BASIC_INFORMATION mbi {};
        if (api.virtualQuery(cursor, &mbi, sizeof(mbi)) == 0) {
            if (cursor == target) {
                return cMaxCodeBytes;  // no information at all: the original unclamped read (D9)
            }
            break;
        }
        const bool is_readable = mbi.State == MEM_COMMIT && (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) == 0;
        const std::byte* const region_end = static_cast<const std::byte*>(mbi.BaseAddress) + mbi.RegionSize;
        if (!is_readable || region_end <= cursor) {
            break;
        }
        readable += static_cast<std::size_t>(region_end - cursor);
        cursor = region_end;
    }
    return (std::min)(readable, cMaxCodeBytes);
}

//=========================================================================
// Internal function; see mhook_internal.h.
//
// Examine the machine code at the target function's entry point, and
// skip bytes in a way that we'll always end on an instruction boundary.
// We also detect branches and subroutine calls (as well as returns)
// at which point disassembly must stop.
// Finally, detect and collect information on IP-relative instructions
// that we can patch.
//=========================================================================
std::optional<std::size_t> mhook::detail::disassembleAndSkip(std::span<const std::byte> code,
                                                             std::size_t min_bytes,
                                                             PatchData& patch_data) noexcept
{
    patch_data = PatchData {};
    std::size_t covered = 0;
    ODPRINTF((L"mhooks: disassembleAndSkip: Disassembling %p", code.data()));
    // covered never exceeds code.size(): Decode succeeds only for an
    // instruction that fits in the span it is given, so subspan is valid.
    while (covered < min_bytes) {
        const std::span<const std::byte> remaining = code.subspan(covered);
        const auto decoded = disasmpp::Decode(remaining, cDecodeMode);
        if (!decoded) {
            ODPRINTF((L"mhooks: disassembleAndSkip: %p: decode failed (error %d)",
                      remaining.data(),
                      static_cast<int>(decoded.error())));
            break;
        }
        const disasmpp::DecodedInstruction& instruction = *decoded;
        ODPRINTF((L"mhooks: disassembleAndSkip: %p:(0x%2.2x) category %d",
                  remaining.data(),
                  static_cast<unsigned>(instruction.length),
                  static_cast<int>(instruction.category)));
        // Check the category first: disasm also marks relative branch and call
        // targets OP_IPREL, so is_rip_relative is only meaningful after this.
        if (endsRelocatableCode(instruction.category)) {
            break;
        }

#if defined _M_X64
        if (isSupportedRipRelative(instruction)) {
            // rip-addressing "mov reg, [rip+imm32]" or "mov [rip+imm32], reg"
            ODPRINTF(
                (L"mhooks: disassembleAndSkip: found OP_IPREL on operand %u with displacement 0x%x (in memory: "
                 L"0x%x)",
                 *instruction.rip_relative_operand,
                 static_cast<DWORD>(instruction.displacement),
                 remaining.size() >= 3 + sizeof(std::uint32_t) ? readUnaligned<std::uint32_t>(remaining.data() + 3)
                                                               : 0U));
            // calculate displacement relative to function start
            const std::int64_t adjusted_displacement = instruction.displacement + static_cast<std::int64_t>(covered);
            // store displacement values furthest from zero (both positive and negative)
            patch_data.limit_down = (std::min)(patch_data.limit_down, adjusted_displacement);
            patch_data.limit_up = (std::max)(patch_data.limit_up, adjusted_displacement);
            // store patch info
            if (patch_data.rip_count < cMaxRips) {
                // +3: REX + opcode + ModRM, hardcoded as in the original (ruling D3)
                patch_data.rips[patch_data.rip_count] = RipInfo {covered + 3, instruction.displacement};
                ++patch_data.rip_count;
            }
            else {
                // no room for patch info, stop disassembly
                break;
            }
        }
        else if (instruction.is_rip_relative) {
            // unsupported rip-addressing
            ODPRINTF((L"mhooks: disassembleAndSkip: found unsupported OP_IPREL on operand %u",
                      instruction.rip_relative_operand.value_or(0)));
            // dump instruction bytes to the debug output
            for (std::size_t i = 0; i < instruction.length; i++) {
                ODPRINTF((L"mhooks: disassembleAndSkip: instr byte %2.2u: 0x%2.2x",
                          static_cast<unsigned>(i),
                          static_cast<unsigned>(remaining[i])));
            }
            break;
        }
#endif

        covered += instruction.length;
    }

    if (covered < min_bytes) {
        return std::nullopt;
    }
    return covered;
}

//=========================================================================
BOOL mhook::detail::setHook(IWin32Api& api, PVOID* ppSystemFunction, PVOID pHookFunction)
{
    // reject null inputs before any dereference and before taking the lock; the
    // slot is read exactly once, so the checked value is the one that is hooked
    if (ppSystemFunction == NULL) {
        return FALSE;
    }
    PVOID pSystemFunction = *ppSystemFunction;
    if (pSystemFunction == NULL || pHookFunction == NULL) {
        return FALSE;
    }
    Trampoline* pTrampoline = NULL;
    // ensure thread-safety; held until the function returns
    std::scoped_lock lock {mhook::detail::hookLock()};
    ODPRINTF((L"mhooks: Mhook_SetHook: Started on the job: %p / %p", pSystemFunction, pHookFunction));
    // find the real functions (jump over jump tables, if any)
    pSystemFunction = mhook::detail::skipJumps(static_cast<std::byte*>(pSystemFunction));
    pHookFunction = mhook::detail::skipJumps(static_cast<std::byte*>(pHookFunction));
    ODPRINTF((L"mhooks: Mhook_SetHook: Started on the job: %p / %p", pSystemFunction, pHookFunction));
    // figure out the length of the overwrite zone; decode at most cMaxCodeBytes,
    // and never past the end of the target's memory region (decodableCodeSize)
    const auto* const target = static_cast<const std::byte*>(pSystemFunction);
    const std::span<const std::byte> target_code {target, mhook::detail::decodableCodeSize(api, target)};
    PatchData patchdata;
    const std::optional<std::size_t> overwrite_size =
        mhook::detail::disassembleAndSkip(target_code, MHOOK_JMPSIZE, patchdata);
    if (overwrite_size.has_value()) {
        // at most cMaxCodeBytes, so it fits a DWORD
        const DWORD dwInstructionLength = static_cast<DWORD>(*overwrite_size);
        ODPRINTF((L"mhooks: Mhook_SetHook: disassembly signals %d bytes", dwInstructionLength));
        // suspend every other thread in this process, and make sure their IP
        // is not in the code we're about to overwrite. The list is owned here;
        // the guard resumes it if it is somehow still non-empty at scope exit
        // (before the lock is released).
        mhook::detail::SuspendAllResult suspended =
            mhook::detail::suspendOtherThreads(api, std::span<const std::byte> {target, dwInstructionLength});
        const ResumeOnScopeExit resume_guard {api, suspended};
        // allocate a trampoline structure (TODO: it is pretty wasteful to get
        // VirtualAlloc to grab chunks of memory smaller than 100 bytes)
        pTrampoline = mhook::detail::trampolineAlloc(
            api, target, patchdata.limit_up, patchdata.limit_down, mhook::detail::allocationBlockSize());
        if (pTrampoline) {
            ODPRINTF((L"mhooks: Mhook_SetHook: allocated structure at %p", pTrampoline));
            DWORD dwOldProtectSystemFunction = 0;
            DWORD dwOldProtectTrampolineFunction = 0;
            // set the system function to PAGE_EXECUTE_READWRITE
            if (api.virtualProtect(
                    pSystemFunction, dwInstructionLength, PAGE_EXECUTE_READWRITE, &dwOldProtectSystemFunction)) {
                ODPRINTF((L"mhooks: Mhook_SetHook: readwrite set on system function"));
                // mark our trampoline buffer to PAGE_EXECUTE_READWRITE
                if (api.virtualProtect(
                        pTrampoline, sizeof(Trampoline), PAGE_EXECUTE_READWRITE, &dwOldProtectTrampolineFunction)) {
                    ODPRINTF((L"mhooks: Mhook_SetHook: readwrite set on trampoline structure"));

                    // create our trampoline function
                    PBYTE pbCode = reinterpret_cast<PBYTE>(pTrampoline->codeTrampoline.data());
                    // save original code..
                    const std::byte* const pbOriginal = static_cast<const std::byte*>(pSystemFunction);
                    for (DWORD i = 0; i < dwInstructionLength; i++) {
                        pTrampoline->codeUntouched.data()[i] = pTrampoline->codeTrampoline.data()[i] = pbOriginal[i];
                    }
                    pbCode += dwInstructionLength;
                    // plus a jump to the continuation in the original location
                    pbCode = EmitJump(pbCode, ((PBYTE)pSystemFunction) + dwInstructionLength);
                    ODPRINTF((L"mhooks: Mhook_SetHook: updated the trampoline"));

                    // fix up any IP-relative addressing in the code
                    mhook::detail::fixupIpRelativeAddressing(
                        pTrampoline->codeTrampoline,
                        static_cast<std::int64_t>(reinterpret_cast<std::uintptr_t>(pTrampoline->codeTrampoline.data()))
                            - static_cast<std::int64_t>(reinterpret_cast<std::uintptr_t>(pSystemFunction)),
                        patchdata);

                    DWORD_PTR dwDistance = (PBYTE)pHookFunction < (PBYTE)pSystemFunction
                        ? (PBYTE)pSystemFunction - (PBYTE)pHookFunction
                        : (PBYTE)pHookFunction - (PBYTE)pSystemFunction;
                    if (dwDistance > 0x7fff0000) {
                        // create a stub that jumps to the replacement function.
                        // we need this because jumping from the API to the hook directly
                        // will be a long jump, which is 14 bytes on x64, and we want to
                        // avoid that - the API may or may not have room for such stuff.
                        // (remember, we only have 5 bytes guaranteed in the API.)
                        // on the other hand we do have room, and the trampoline will always be
                        // within +/- 2GB of the API, so we do the long jump in there.
                        // the API will jump to the "reverse trampoline" which
                        // will jump to the user's hook code.
                        const PBYTE pbJumpToHook = reinterpret_cast<PBYTE>(pTrampoline->codeJumpToHookFunction.data());
                        pbCode = pbJumpToHook;
                        pbCode = EmitJump(pbCode, (PBYTE)pHookFunction);
                        ODPRINTF((L"mhooks: Mhook_SetHook: created reverse trampoline"));
                        FlushInstructionCache(GetCurrentProcess(), pbJumpToHook, pbCode - pbJumpToHook);

                        // update the API itself
                        pbCode = (PBYTE)pSystemFunction;
                        pbCode = EmitJump(pbCode, pbJumpToHook);
                    }
                    else {
                        // the jump will be at most 5 bytes so we can do it directly
                        // update the API itself
                        pbCode = (PBYTE)pSystemFunction;
                        pbCode = EmitJump(pbCode, (PBYTE)pHookFunction);
                    }

                    // update data members
                    pTrampoline->cbOverwrittenCode = dwInstructionLength;
                    pTrampoline->pSystemFunction = mhook::detail::SystemFunctionAddress::fromPointer(pSystemFunction);
                    pTrampoline->pHookFunction = mhook::detail::HookFunctionAddress::fromPointer(pHookFunction);

                    // flush instruction cache and restore original protection
                    FlushInstructionCache(GetCurrentProcess(), pTrampoline->codeTrampoline.data(), dwInstructionLength);
                    api.virtualProtect(pTrampoline,
                                       sizeof(Trampoline),
                                       dwOldProtectTrampolineFunction,
                                       &dwOldProtectTrampolineFunction);
                }
                else {
                    ODPRINTF((L"mhooks: Mhook_SetHook: failed VirtualProtect 2: %d", gle()));
                }
                // flush instruction cache and restore original protection
                FlushInstructionCache(GetCurrentProcess(), pSystemFunction, dwInstructionLength);
                api.virtualProtect(
                    pSystemFunction, dwInstructionLength, dwOldProtectSystemFunction, &dwOldProtectSystemFunction);
            }
            else {
                ODPRINTF((L"mhooks: Mhook_SetHook: failed VirtualProtect 1: %d", gle()));
            }
            if (pTrampoline->pSystemFunction) {
                // this is what the application will use as the entry point
                // to the "original" unhooked function.
                *ppSystemFunction = pTrampoline->codeTrampoline.data();
                ODPRINTF((L"mhooks: Mhook_SetHook: Hooked the function!"));
            }
            else {
                // if we failed, return the never-used trampoline to the free list
                mhook::detail::trampolineFree(*pTrampoline, true);
                pTrampoline = NULL;
            }
        }
        // resume everybody else
        mhook::detail::resumeOtherThreads(api, suspended);
    }
    else {
        ODPRINTF((L"mhooks: disassembly covers fewer than %d bytes (unacceptable)", MHOOK_JMPSIZE));
    }
    return (pTrampoline != NULL);
}

//=========================================================================
BOOL mhook::detail::unhook(IWin32Api& api, PVOID* ppHookedFunction)
{
    // reject null inputs before any dereference (the trace below included)
    // and before taking the lock
    if (ppHookedFunction == NULL || *ppHookedFunction == NULL) {
        return FALSE;
    }
    ODPRINTF((L"mhooks: Mhook_Unhook: %p", *ppHookedFunction));
    BOOL bRet = FALSE;
    PVOID pHookedFunction = *ppHookedFunction;
    // held until the function returns
    std::scoped_lock lock {mhook::detail::hookLock()};
    // get the trampoline structure that corresponds to our function
    Trampoline* pTrampoline =
        mhook::detail::trampolineGet(mhook::detail::TrampolineAddress::fromPointer(pHookedFunction));
    if (pTrampoline) {
        // make sure nobody's executing code where we're about to overwrite a few bytes;
        // the guard resumes the list if it is somehow still non-empty at scope exit
        mhook::detail::SuspendAllResult suspended = mhook::detail::suspendOtherThreads(
            api, std::span<const std::byte> {pTrampoline->pSystemFunction.get(), pTrampoline->cbOverwrittenCode});
        const ResumeOnScopeExit resume_guard {api, suspended};
        ODPRINTF((L"mhooks: Mhook_Unhook: found struct at %p", pTrampoline));
        DWORD dwOldProtectSystemFunction = 0;
        // make memory writable
        if (api.virtualProtect(pTrampoline->pSystemFunction.get(),
                               pTrampoline->cbOverwrittenCode,
                               PAGE_EXECUTE_READWRITE,
                               &dwOldProtectSystemFunction)) {
            ODPRINTF((L"mhooks: Mhook_Unhook: readwrite set on system function"));
            std::byte* const pbCode = pTrampoline->pSystemFunction.get();
            for (DWORD i = 0; i < pTrampoline->cbOverwrittenCode; i++) {
                pbCode[i] = pTrampoline->codeUntouched.data()[i];
            }
            // flush instruction cache and make memory unwritable
            FlushInstructionCache(
                GetCurrentProcess(), pTrampoline->pSystemFunction.get(), pTrampoline->cbOverwrittenCode);
            api.virtualProtect(pTrampoline->pSystemFunction.get(),
                               pTrampoline->cbOverwrittenCode,
                               dwOldProtectSystemFunction,
                               &dwOldProtectSystemFunction);
            // return the original function pointer
            *ppHookedFunction = pTrampoline->pSystemFunction.get();
            bRet = TRUE;
            ODPRINTF((L"mhooks: Mhook_Unhook: sysfunc: %p", *ppHookedFunction));
            // free the trampoline while not really discarding it from memory
            mhook::detail::trampolineFree(*pTrampoline, false);
            ODPRINTF((L"mhooks: Mhook_Unhook: unhook successful"));
        }
        else {
            ODPRINTF((L"mhooks: Mhook_Unhook: failed VirtualProtect 1: %d", gle()));
        }
        // make the other guys runnable
        mhook::detail::resumeOtherThreads(api, suspended);
    }
    return bRet;
}

//=========================================================================
BOOL Mhook_SetHook(PVOID* ppSystemFunction, PVOID pHookFunction)
{
    return mhook::detail::setHook(mhook::defaultWin32Api(), ppSystemFunction, pHookFunction);
}

//=========================================================================
BOOL Mhook_Unhook(PVOID* ppHookedFunction)
{
    return mhook::detail::unhook(mhook::defaultWin32Api(), ppHookedFunction);
}
