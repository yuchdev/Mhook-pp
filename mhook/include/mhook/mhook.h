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

#include <Windows.h>

// C linkage, so C and C++ callers link against the same unmangled symbols.
#ifdef __cplusplus
extern "C"
{
#endif

//=========================================================================
/// @brief Set function hook.
/// Replace the initial part of a defined function code with our own code (also known as trampoline)
/// Upon execution, the function jumps to a hook handler. Store the original version of the
/// replaced code of the defined function. This is required for the defined function to operate properly
/// @param ppSystemFunction: pointer to pointer to the hooked (system) function; on success
/// it is rewritten to point at the trampoline, which calls the original code
/// @param pHookFunction: pointer to hook function, which will be executed instead
/// @return: TRUE on success, FALSE otherwise
/// @note A null ppSystemFunction, *ppSystemFunction or pHookFunction makes the call
/// return FALSE without touching any memory or taking the hook lock.
BOOL Mhook_SetHook(PVOID* ppSystemFunction, PVOID pHookFunction);

//=========================================================================
/// @brief Remove function hook.
/// Restore the hooked function
/// @param ppHookedFunction: pointer to the function pointer that Mhook_SetHook rewrote
/// (it points at the trampoline); on success it is set back to the original function
/// @return: TRUE if the hook was found and removed, FALSE otherwise
/// @note A null ppHookedFunction or *ppHookedFunction makes the call return FALSE
/// without touching any memory or taking the hook lock.
BOOL Mhook_Unhook(PVOID* ppHookedFunction);

#ifdef __cplusplus
}  // extern "C"
#endif
