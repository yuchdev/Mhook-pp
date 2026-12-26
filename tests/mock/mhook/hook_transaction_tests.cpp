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

#include <gtest/gtest.h>

#include "fake_win32_api.h"
#include "mhook_internal.h"

namespace mhook::detail
{
namespace
{

using mhook::test::FakeWin32Api;

[[nodiscard]] std::uintptr_t addressOf(const void* pointer) noexcept
{
    return reinterpret_cast<std::uintptr_t>(pointer);
}

class HookTransactionTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        _saved_hooks = gHooks;
        _saved_free_list = gFreeList;
        gHooks = nullptr;
        gFreeList = nullptr;

        _target.fill(std::byte {0x90});
        _target.back() = std::byte {0xC3};
        _hook.fill(std::byte {0xCC});
        _hook.front() = std::byte {0xC3};
        _original = _target;
        _slot = _target.data();

        _api.addRegion({addressOf(_target.data()), _target.size(), MEM_COMMIT, PAGE_EXECUTE_READ});
    }

    void TearDown() override
    {
        gHooks = _saved_hooks;
        gFreeList = _saved_free_list;
    }

    void seedFreeTrampoline()
    {
        _trampoline = Trampoline {};
        listPrepend(gFreeList, _trampoline);
    }

    void expectTargetUnchanged() const { EXPECT_EQ(_target, _original); }

    FakeWin32Api _api;
    std::array<std::byte, 64> _target {};
    std::array<std::byte, 16> _hook {};
    std::array<std::byte, 64> _original {};
    Trampoline _trampoline {};
    PVOID _slot = nullptr;

private:
    Trampoline* _saved_hooks = nullptr;
    Trampoline* _saved_free_list = nullptr;
};

TEST_F(HookTransactionTests, AllocationFailureLeavesSlotListsAndCodeUnchanged)
{
    EXPECT_FALSE(setHook(_api, &_slot, _hook.data()));

    EXPECT_EQ(_slot, _target.data());
    EXPECT_EQ(gHooks, nullptr);
    EXPECT_EQ(gFreeList, nullptr);
    EXPECT_TRUE(_api.virtualProtectLog().empty());
    expectTargetUnchanged();
}

TEST_F(HookTransactionTests, TargetProtectionFailureRecyclesNeverUsedTrampoline)
{
    seedFreeTrampoline();
    _api.failVirtualProtectCall(1);

    EXPECT_FALSE(setHook(_api, &_slot, _hook.data()));

    EXPECT_EQ(_slot, _target.data());
    EXPECT_EQ(gHooks, nullptr);
    EXPECT_EQ(gFreeList, &_trampoline);
    EXPECT_FALSE(static_cast<bool>(_trampoline.pSystemFunction));
    ASSERT_EQ(_api.virtualProtectLog().size(), 1u);
    EXPECT_EQ(_api.virtualProtectLog()[0].address, addressOf(_target.data()));
    EXPECT_EQ(_api.virtualProtectLog()[0].new_protect, static_cast<DWORD>(PAGE_EXECUTE_READWRITE));
    expectTargetUnchanged();
}

TEST_F(HookTransactionTests, TrampolineProtectionFailureRestoresTargetProtectionAndRecycles)
{
    seedFreeTrampoline();
    _api.failVirtualProtectCall(2);

    EXPECT_FALSE(setHook(_api, &_slot, _hook.data()));

    EXPECT_EQ(_slot, _target.data());
    EXPECT_EQ(gHooks, nullptr);
    EXPECT_EQ(gFreeList, &_trampoline);
    ASSERT_EQ(_api.virtualProtectLog().size(), 3u);
    EXPECT_EQ(_api.virtualProtectLog()[0].address, addressOf(_target.data()));
    EXPECT_EQ(_api.virtualProtectLog()[1].address, addressOf(&_trampoline));
    EXPECT_EQ(_api.virtualProtectLog()[2].address, addressOf(_target.data()));
    EXPECT_EQ(_api.virtualProtectLog()[2].new_protect, static_cast<DWORD>(PAGE_EXECUTE_READ));
    expectTargetUnchanged();
}

TEST_F(HookTransactionTests, SuccessfulInstallAndUnhookRestoreSlotCodeAndLists)
{
    seedFreeTrampoline();

    ASSERT_TRUE(setHook(_api, &_slot, _hook.data()));
    EXPECT_EQ(_slot, _trampoline.codeTrampoline.data());
    EXPECT_EQ(gHooks, &_trampoline);
    EXPECT_EQ(gFreeList, nullptr);
    EXPECT_EQ(_trampoline.pSystemFunction.get(), _target.data());
    EXPECT_EQ(_trampoline.pHookFunction.get(), _hook.data());
    EXPECT_EQ(_trampoline.cbOverwrittenCode, 5u);
    EXPECT_TRUE(std::equal(
        _original.begin(), _original.begin() + _trampoline.cbOverwrittenCode, _trampoline.codeUntouched.begin()));
    EXPECT_NE(_target, _original);

    ASSERT_TRUE(unhook(_api, &_slot));
    EXPECT_EQ(_slot, _target.data());
    EXPECT_EQ(gHooks, nullptr);
    EXPECT_EQ(gFreeList, nullptr);
    expectTargetUnchanged();
    EXPECT_EQ(_api.virtualProtectLog().size(), 6u);
}

TEST_F(HookTransactionTests, UnhookProtectionFailureKeepsHookSlotAndPatchedCode)
{
    seedFreeTrampoline();
    ASSERT_TRUE(setHook(_api, &_slot, _hook.data()));
    const PVOID trampoline_address = _slot;
    const auto patched = _target;
    _api.failVirtualProtectCall(5);

    EXPECT_FALSE(unhook(_api, &_slot));
    EXPECT_EQ(_slot, trampoline_address);
    EXPECT_EQ(gHooks, &_trampoline);
    EXPECT_EQ(gFreeList, nullptr);
    EXPECT_EQ(_target, patched);

    ASSERT_TRUE(unhook(_api, &_slot));
    EXPECT_EQ(_slot, _target.data());
    EXPECT_EQ(gHooks, nullptr);
    expectTargetUnchanged();
}

TEST_F(HookTransactionTests, UnknownTrampolineFailsWithoutMutation)
{
    _slot = _target.data() + 16;

    EXPECT_FALSE(unhook(_api, &_slot));

    EXPECT_EQ(_slot, _target.data() + 16);
    EXPECT_EQ(gHooks, nullptr);
    EXPECT_EQ(gFreeList, nullptr);
    EXPECT_TRUE(_api.virtualProtectLog().empty());
    expectTargetUnchanged();
}

}  // namespace
}  // namespace mhook::detail
