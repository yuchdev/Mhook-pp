# 02 - Inject seam into suspend/resume and alloc paths

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Route `mhook.cpp`'s direct Win32 calls for thread suspension (`SuspendOtherThreads`, `ResumeOtherThreads`, `SuspendOneThread`) and trampoline memory allocation (`BlockAlloc`'s `VirtualQuery`/`VirtualAlloc` calls, and `Mhook_SetHook`/`Mhook_Unhook`'s `VirtualProtect` calls) through an injected `IWin32Api&`, defaulting to `mhook::defaultWin32Api()` (task 01) in production so the library's public behavior is unchanged, while making the dependency swappable for tests.

## Files

- **Modify** `mhook/src/mhook.cpp`: add the include, and thread an `IWin32Api&` parameter through the affected internal functions. Representative diff for `SuspendOneThread` (the function whose retry logic is the whole point of this seam):
  ```diff
   #include <Windows.h>
   #include <tlhelp32.h>
   #include <stdio.h>

   #include <disasm/disasm.h>
   #include <mhook/mhook.h>
  +#include <mhook/win32_api.h>

   ...

  -static HANDLE SuspendOneThread(DWORD dwThreadId, PBYTE pbCode, DWORD cbBytes) {
  -	HANDLE hThread = OpenThread(THREAD_ALL_ACCESS, FALSE, dwThreadId);
  +static HANDLE SuspendOneThread(mhook::IWin32Api& api, DWORD dwThreadId, PBYTE pbCode, DWORD cbBytes) {
  +	HANDLE hThread = api.openThread(THREAD_ALL_ACCESS, FALSE, dwThreadId);
   	if (GOOD_HANDLE(hThread)) {
  -		DWORD dwSuspendCount = SuspendThread(hThread);
  +		DWORD dwSuspendCount = api.suspendThread(hThread);
   		if (dwSuspendCount != -1) {
   			CONTEXT ctx;
   			ctx.ContextFlags = CONTEXT_CONTROL;
   			int nTries = 0;
  -			while (GetThreadContext(hThread, &ctx)) {
  +			while (api.getThreadContext(hThread, &ctx)) {
   				...
   				if (pIp >= pbCode && pIp < (pbCode + cbBytes)) {
   					if (nTries < 3) {
  -						ResumeThread(hThread);
  +						api.resumeThread(hThread);
   						Sleep(100);
  -						SuspendThread(hThread);
  +						api.suspendThread(hThread);
   						nTries++;
   					} else {
  -						ResumeThread(hThread);
  +						api.resumeThread(hThread);
   						CloseHandle(hThread);
   						...
  ```
  The same parameter-threading pattern (an `IWin32Api&` added as the first parameter, every direct Win32 call of a covered function replaced with the equivalent `api.` method call) is applied to:
  - `SuspendOtherThreads(mhook::IWin32Api& api, PBYTE pbCode, DWORD cbBytes)`: its `fnCreateToolhelp32Snapshot`/`fnThread32First`/`fnThread32Next` calls become `api.createToolhelp32Snapshot`/`api.thread32First`/`api.thread32Next`; its call to `SuspendOneThread` passes `api` through.
  - `ResumeOtherThreads(mhook::IWin32Api& api)`: its `ResumeThread` calls become `api.resumeThread`.
  - `BlockAlloc(...)`: its `VirtualQuery`/`VirtualAlloc` calls become `api.virtualQuery`/`api.virtualAlloc`.
  - `Mhook_SetHook`/`Mhook_Unhook`: their `VirtualProtect` calls become `api.virtualProtect`; their failure-path `VirtualFree` (reached only via the already-existing trampoline-discard cleanup) becomes `api.virtualFree`. Each public entry point constructs its own call to `mhook::defaultWin32Api()` once at the top and threads that single reference through every internal call it makes, so production behavior is to always use the real OS APIs.
  - The module-level `fnCreateToolhelp32Snapshot`/`fnThread32First`/`fnThread32Next` globals and their `GetProcAddress` initialization are removed from `mhook.cpp` entirely, since that exact resolution logic now lives inside `mhook::Win32Api`'s constructor (task 01) — this is a move, not a duplication.

## Functions and Classes

- `SuspendOneThread`, `SuspendOtherThreads`, `ResumeOtherThreads`, `BlockAlloc` (all `static`, file-local to `mhook.cpp`) — each gains a leading `mhook::IWin32Api&` parameter; their algorithm, retry counts, and control flow are otherwise byte-for-byte unchanged.
- `Mhook_SetHook`, `Mhook_Unhook` (public API, unchanged signatures) — internally obtain `mhook::defaultWin32Api()` once and pass it to every internal call that now takes an `IWin32Api&`.

## Constraints

- No change to retry counts, sleep durations, or branch conditions in `SuspendOneThread` — the `nTries < 3` check, the `Sleep(100)` duration, and the collision-detection comparison (`pIp >= pbCode && pIp < (pbCode + cbBytes)`) are copied verbatim; only the Win32 call sites are redirected through `api.`.
- `Mhook_SetHook`/`Mhook_Unhook`'s public signatures (`BOOL Mhook_SetHook(PVOID*, PVOID)` / `BOOL Mhook_Unhook(PVOID*)`) do not change — the seam is purely internal, per the milestone's Non-goals.
- The removal of the module-level `fnCreateToolhelp32Snapshot`/`fnThread32First`/`fnThread32Next` globals must not leave any dangling reference — every call site that used them is updated to go through `api.` in the same change.
- This task's diff must be reviewable as "parameter threading + call-site redirection," not a logic change — if a reviewer cannot tell at a glance that the algorithm is unchanged, the diff is too large and should be split further.

## Tests

Build `mhook` and `mhook_tests` and confirm both compile cleanly at `/W4 /WX`. Run the existing `mhook_tests` smoke test (`ctest --test-dir build -R mhook`) and confirm it still passes (it does not yet exercise the seam — that is task 03/04 — but this confirms the refactor didn't break the existing build). Build and run `mhook-test-app` and confirm its console output is still byte-identical to the milestone 0001 baseline, proving the seam injection introduced no behavioral change to the real hooking demo.

## Success criteria

- [ ] `mhook/src/mhook.cpp` builds cleanly at `/W4 /WX` with the seam threaded through `SuspendOneThread`, `SuspendOtherThreads`, `ResumeOtherThreads`, `BlockAlloc`, `Mhook_SetHook`, `Mhook_Unhook`.
- [ ] `grep -n 'fnCreateToolhelp32Snapshot\|fnThread32First\|fnThread32Next' mhook/src/mhook.cpp` returns no match (the globals are removed, their logic moved into `mhook::Win32Api`).
- [ ] `mhook-test-app`'s console output remains byte-identical to the milestone 0001 baseline after this change.
- [ ] `ctest --test-dir build -R mhook` still passes (the pre-existing smoke test, unaffected by this refactor).
