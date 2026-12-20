#pragma once

#include <mhook/win32_api.h>

namespace mhook::test
{

/**
 * @brief Test-only entry point to mhook.cpp's file-local SuspendOtherThreads.
 *
 * Enumerates threads through @p api, suspends every one except the calling
 * thread, and retries a thread whose instruction pointer lies in
 * [@p pbCode, @p pbCode + @p cbBytes). The handles of the threads it suspended
 * are kept in mhook.cpp's global list; the caller must then call
 * CallResumeOtherThreadsForTest() with the same @p api to resume and close
 * them and free the list.
 *
 * Defined in src/mhook.cpp only when the mhook target is compiled with
 * MHOOK_BUILD_TESTS. Not thread-safe: unlike Mhook_SetHook, it does not take
 * mhook's critical section.
 *
 * @return TRUE on success, as SuspendOtherThreads returns it.
 */
BOOL CallSuspendOtherThreadsForTest(mhook::IWin32Api& api, PBYTE pbCode, DWORD cbBytes);

/**
 * @brief Test-only entry point to mhook.cpp's file-local ResumeOtherThreads:
 *        resumes and closes every handle the last suspension stored, and frees
 *        the global handle list. Same build condition and threading caveat as
 *        CallSuspendOtherThreadsForTest().
 */
VOID CallResumeOtherThreadsForTest(mhook::IWin32Api& api);

}  // namespace mhook::test
