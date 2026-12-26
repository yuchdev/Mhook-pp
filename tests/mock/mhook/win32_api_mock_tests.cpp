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

#include <cstddef>
#include <cstdint>

#include <algorithm>
#include <array>
#include <span>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "mhook_internal.h"
#include "mock_win32_api.h"

namespace mhook::detail
{
namespace
{

using mhook::test::MockWin32Api;
using ::testing::_;
using ::testing::DoAll;
using ::testing::InSequence;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::SetArgPointee;
using ::testing::StrictMock;

constexpr DWORD cOtherThreadId = 101;
constexpr std::uintptr_t cPatchBase = 0x10000;

[[nodiscard]] std::uintptr_t addressOf(const void* pointer) noexcept
{
    return reinterpret_cast<std::uintptr_t>(pointer);
}

[[nodiscard]] std::span<const std::byte> patchRange() noexcept
{
    return {reinterpret_cast<const std::byte*>(cPatchBase), 16};
}

void setInstructionPointer(LPCONTEXT context, std::uintptr_t instruction_pointer)
{
#if defined(_M_X64)
    context->Rip = static_cast<DWORD64>(instruction_pointer);
#elif defined(_M_IX86)
    context->Eip = static_cast<DWORD>(instruction_pointer);
#else
#    error "Mock tests support only x86 and x64"
#endif
}

BOOL reportThread(LPTHREADENTRY32 entry, DWORD thread_id)
{
    EXPECT_EQ(entry->dwSize, sizeof(*entry));
    entry->th32ThreadID = thread_id;
    entry->th32OwnerProcessID = GetCurrentProcessId();
    return TRUE;
}

HANDLE newOwnedHandle()
{
    HANDLE handle = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    EXPECT_NE(handle, nullptr);
    return handle;
}

class HookListMockTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        _saved_hooks = gHooks;
        _saved_free_list = gFreeList;
        gHooks = nullptr;
        gFreeList = nullptr;
    }

    void TearDown() override
    {
        gHooks = _saved_hooks;
        gFreeList = _saved_free_list;
    }

private:
    Trampoline* _saved_hooks = nullptr;
    Trampoline* _saved_free_list = nullptr;
};

TEST(Win32ApiMockTests, DecodableCodeSizeUsesVirtualQueryContract)
{
    StrictMock<MockWin32Api> api;
    std::array<std::byte, 64> code {};

    EXPECT_CALL(api, virtualQuery(code.data(), _, sizeof(MEMORY_BASIC_INFORMATION)))
        .WillOnce(Invoke([&code](LPCVOID, PMEMORY_BASIC_INFORMATION region, SIZE_T) {
            *region = MEMORY_BASIC_INFORMATION {};
            region->BaseAddress = code.data();
            region->RegionSize = code.size();
            region->State = MEM_COMMIT;
            region->Protect = PAGE_EXECUTE_READ;
            return sizeof(MEMORY_BASIC_INFORMATION);
        }));

    EXPECT_EQ(decodableCodeSize(api, code.data()), cMaxCodeBytes);
}

TEST(Win32ApiMockTests, BlockAllocUsesExecutableCommitReserveContract)
{
    StrictMock<MockWin32Api> api;
    constexpr std::uintptr_t candidate = 0x20000000;
    constexpr std::size_t block_size = 0x1000;
    alignas(Trampoline) std::array<std::byte, block_size> storage {};

    EXPECT_CALL(api, virtualQuery(reinterpret_cast<LPCVOID>(candidate), _, sizeof(MEMORY_BASIC_INFORMATION)))
        .WillOnce(Invoke([](LPCVOID address, PMEMORY_BASIC_INFORMATION region, SIZE_T) {
            *region = MEMORY_BASIC_INFORMATION {};
            region->BaseAddress = const_cast<LPVOID>(address);
            region->RegionSize = block_size;
            region->State = MEM_FREE;
            region->Protect = PAGE_NOACCESS;
            return sizeof(MEMORY_BASIC_INFORMATION);
        }));
    EXPECT_CALL(api,
                virtualAlloc(reinterpret_cast<LPVOID>(candidate),
                             block_size,
                             static_cast<DWORD>(MEM_COMMIT | MEM_RESERVE),
                             PAGE_EXECUTE_READWRITE))
        .WillOnce(Return(storage.data()));

    const auto block = blockAlloc(api,
                                  reinterpret_cast<const std::byte*>(candidate + 0x123),
                                  reinterpret_cast<const std::byte*>(candidate - block_size),
                                  reinterpret_cast<const std::byte*>(candidate + block_size),
                                  block_size);

    ASSERT_TRUE(block.has_value());
    EXPECT_EQ(block->data(), reinterpret_cast<Trampoline*>(storage.data()));
    EXPECT_EQ(block->size(), block_size / sizeof(Trampoline));
}

TEST(Win32ApiMockTests, SuspendOneThreadUsesExactOpenSuspendAndContextContract)
{
    StrictMock<MockWin32Api> api;
    const HANDLE thread = newOwnedHandle();
    {
        InSequence sequence;
        EXPECT_CALL(api, openThread(THREAD_ALL_ACCESS, FALSE, cOtherThreadId)).WillOnce(Return(thread));
        EXPECT_CALL(api, suspendThread(thread)).WillOnce(Return(0));
        EXPECT_CALL(api, getThreadContext(thread, _)).WillOnce(Invoke([](HANDLE, LPCONTEXT context) {
            EXPECT_EQ(context->ContextFlags, static_cast<DWORD>(CONTEXT_CONTROL));
            setInstructionPointer(context, cPatchBase + 0x1000);
            return TRUE;
        }));
    }

    SuspendAttempt attempt = suspendOneThread(api, cOtherThreadId, patchRange());

    EXPECT_EQ(attempt.outcome, SuspendOutcome::Suspended);
    EXPECT_EQ(attempt.handle.get(), thread);
}

TEST(Win32ApiMockTests, SuspendOneThreadRetriesInResumeSleepSuspendOrder)
{
    StrictMock<MockWin32Api> api;
    const HANDLE thread = newOwnedHandle();
    {
        InSequence sequence;
        EXPECT_CALL(api, openThread(THREAD_ALL_ACCESS, FALSE, cOtherThreadId)).WillOnce(Return(thread));
        EXPECT_CALL(api, suspendThread(thread)).WillOnce(Return(0));
        EXPECT_CALL(api, getThreadContext(thread, _)).WillOnce(Invoke([](HANDLE, LPCONTEXT context) {
            setInstructionPointer(context, cPatchBase + 1);
            return TRUE;
        }));
        EXPECT_CALL(api, resumeThread(thread)).WillOnce(Return(1));
        EXPECT_CALL(api, sleep(cSuspendRetryDelayMs));
        EXPECT_CALL(api, suspendThread(thread)).WillOnce(Return(0));
        EXPECT_CALL(api, getThreadContext(thread, _)).WillOnce(Invoke([](HANDLE, LPCONTEXT context) {
            setInstructionPointer(context, cPatchBase + 0x1000);
            return TRUE;
        }));
    }

    SuspendAttempt attempt = suspendOneThread(api, cOtherThreadId, patchRange());

    EXPECT_EQ(attempt.outcome, SuspendOutcome::Suspended);
    EXPECT_EQ(attempt.handle.get(), thread);
}

TEST(Win32ApiMockTests, SuspendOtherThreadsUsesBothSnapshotPassesAndResumeContract)
{
    StrictMock<MockWin32Api> api;
    const HANDLE snapshot = newOwnedHandle();
    const HANDLE thread = newOwnedHandle();
    {
        InSequence sequence;
        EXPECT_CALL(api, createToolhelp32Snapshot(TH32CS_SNAPTHREAD, GetCurrentProcessId())).WillOnce(Return(snapshot));
        EXPECT_CALL(api, thread32First(snapshot, _)).WillOnce(Invoke([](HANDLE, LPTHREADENTRY32 entry) {
            return reportThread(entry, cOtherThreadId);
        }));
        EXPECT_CALL(api, thread32Next(snapshot, _)).WillOnce(Return(FALSE));
        EXPECT_CALL(api, thread32First(snapshot, _)).WillOnce(Invoke([](HANDLE, LPTHREADENTRY32 entry) {
            return reportThread(entry, cOtherThreadId);
        }));
        EXPECT_CALL(api, openThread(THREAD_ALL_ACCESS, FALSE, cOtherThreadId)).WillOnce(Return(thread));
        EXPECT_CALL(api, suspendThread(thread)).WillOnce(Return(0));
        EXPECT_CALL(api, getThreadContext(thread, _)).WillOnce(Invoke([](HANDLE, LPCONTEXT context) {
            setInstructionPointer(context, cPatchBase + 0x1000);
            return TRUE;
        }));
        EXPECT_CALL(api, thread32Next(snapshot, _)).WillOnce(Return(FALSE));
        EXPECT_CALL(api, resumeThread(thread)).WillOnce(Return(1));
    }

    SuspendAllResult result = suspendOtherThreads(api, patchRange());
    ASSERT_TRUE(result.succeeded);
    ASSERT_EQ(result.thread_count, 1u);
    EXPECT_EQ(result.threads[0].thread_id, cOtherThreadId);

    resumeOtherThreads(api, result);
    EXPECT_EQ(result.thread_count, 0u);
}

TEST(Win32ApiMockTests, SnapshotFailureStopsBeforeEnumeration)
{
    StrictMock<MockWin32Api> api;
    EXPECT_CALL(api, createToolhelp32Snapshot(TH32CS_SNAPTHREAD, GetCurrentProcessId()))
        .WillOnce(Return(INVALID_HANDLE_VALUE));

    const SuspendAllResult result = suspendOtherThreads(api, patchRange());

    EXPECT_FALSE(result.succeeded);
    EXPECT_EQ(result.thread_count, 0u);
}

TEST_F(HookListMockTests, SetHookUsesQuerySnapshotAndProtectionSeamsBeforeRollback)
{
    StrictMock<MockWin32Api> api;
    std::array<std::byte, 64> target {};
    std::array<std::byte, 16> hook {};
    target.fill(std::byte {0x90});
    target.back() = std::byte {0xC3};
    hook.fill(std::byte {0xCC});
    hook.front() = std::byte {0xC3};
    const auto original = target;
    PVOID slot = target.data();
    Trampoline trampoline {};
    listPrepend(gFreeList, trampoline);

    {
        InSequence sequence;
        EXPECT_CALL(api, virtualQuery(target.data(), _, sizeof(MEMORY_BASIC_INFORMATION)))
            .WillOnce(Invoke([&target](LPCVOID, PMEMORY_BASIC_INFORMATION region, SIZE_T) {
                *region = MEMORY_BASIC_INFORMATION {};
                region->BaseAddress = target.data();
                region->RegionSize = target.size();
                region->State = MEM_COMMIT;
                region->Protect = PAGE_EXECUTE_READ;
                return sizeof(MEMORY_BASIC_INFORMATION);
            }));
        EXPECT_CALL(api, createToolhelp32Snapshot(TH32CS_SNAPTHREAD, GetCurrentProcessId()))
            .WillOnce(Return(INVALID_HANDLE_VALUE));
        EXPECT_CALL(api, virtualProtect(target.data(), 5, PAGE_EXECUTE_READWRITE, _)).WillOnce(Return(FALSE));
    }

    EXPECT_FALSE(setHook(api, &slot, hook.data()));
    EXPECT_EQ(slot, target.data());
    EXPECT_EQ(target, original);
    EXPECT_EQ(gHooks, nullptr);
    EXPECT_EQ(gFreeList, &trampoline);
}

TEST_F(HookListMockTests, UnhookUsesProtectionSeamToRestoreOriginalBytes)
{
    StrictMock<MockWin32Api> api;
    std::array<std::byte, 16> target {};
    target.fill(std::byte {0xCC});
    Trampoline trampoline {};
    trampoline.cbOverwrittenCode = 5;
    trampoline.pSystemFunction = SystemFunctionAddress {target.data()};
    std::fill_n(trampoline.codeUntouched.begin(), trampoline.cbOverwrittenCode, std::byte {0x90});
    listPrepend(gHooks, trampoline);
    PVOID slot = trampoline.codeTrampoline.data();

    {
        InSequence sequence;
        EXPECT_CALL(api, createToolhelp32Snapshot(TH32CS_SNAPTHREAD, GetCurrentProcessId()))
            .WillOnce(Return(INVALID_HANDLE_VALUE));
        EXPECT_CALL(api, virtualProtect(target.data(), 5, PAGE_EXECUTE_READWRITE, _))
            .WillOnce(DoAll(SetArgPointee<3>(PAGE_EXECUTE_READ), Return(TRUE)));
        EXPECT_CALL(api, virtualProtect(target.data(), 5, PAGE_EXECUTE_READ, _)).WillOnce(Return(TRUE));
    }

    EXPECT_TRUE(unhook(api, &slot));
    EXPECT_EQ(slot, target.data());
    EXPECT_TRUE(
        std::all_of(target.begin(), target.begin() + 5, [](std::byte byte) { return byte == std::byte {0x90}; }));
    EXPECT_EQ(gHooks, nullptr);
}

}  // namespace
}  // namespace mhook::detail
