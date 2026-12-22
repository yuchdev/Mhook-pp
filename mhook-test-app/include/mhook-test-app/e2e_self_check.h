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

#pragma once

namespace mhook_test_app
{

/// @brief Process exit codes of the --e2e self-check, which CTest reads as pass/fail.
enum class E2eExitCode : int
{
    /// Every check passed.
    ePass = 0,
    /// At least one check failed; each failure is named on stderr.
    eCheckFailed = 1,
};

/**
 * @brief Runs the project's end-to-end self-check (`mhook-test-app --e2e`, the
 *        `mhook_e2e` CTest entry) against real Windows APIs, with no mocks.
 *
 * For ntdll!NtOpenProcess (reached through OpenProcess) and ws2_32!getaddrinfo
 * it checks, in this order:
 * - the export resolves, and mhook::SetHook installs the hook;
 * - the caller's slot now holds the trampoline;
 * - a real call through the public API reaches the hook (counted by an atomic
 *   side-channel, not by console text) and returns a correct result through
 *   the trampoline;
 * - Hook::Reset() unhooks, the slot holds the original address again, and the
 *   target's first code bytes equal their pre-hook snapshot;
 * - a second real call works and no longer reaches the hook.
 *
 * Every check prints `E2E ok   [<id>]` to stdout or `E2E FAIL [<id>]: <reason>`
 * to stderr. A scenario stops at its first failed check, since later checks
 * depend on it. Nothing is printed from inside a hook.
 *
 * @return E2eExitCode::ePass if every check passed, else E2eExitCode::eCheckFailed.
 */
[[nodiscard]] E2eExitCode runE2eSelfCheck();

}  // namespace mhook_test_app
