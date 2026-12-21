/*
 * Plain-C consumer of the public API (milestone 0006, ruling D2). This file
 * is compiled as C into mhook_tests: it proves that mhook.h parses as C, that
 * both declarations have the documented types (a mismatching function pointer
 * assignment is a warning, and /W4 /WX makes it an error), and, because the
 * C++ test MhookHeaderTests.CTranslationUnitLinksAndCalls calls
 * mhookCAbiCheck, that the C-linkage symbols link.
 */
#include <mhook/mhook.h>

/**
 * @brief Calls both public functions from C with null inputs.
 *
 * Null inputs are rejected before any memory is touched (ruling D3), so the
 * calls are safe and change nothing.
 *
 * @return 1 if both calls returned FALSE and the slot is still null, else 0.
 */
int mhookCAbiCheck(void)
{
    BOOL (*const setHook)(PVOID*, PVOID) = &Mhook_SetHook;
    BOOL (*const unhook)(PVOID*) = &Mhook_Unhook;
    PVOID slot = NULL;
    const BOOL setResult = setHook(&slot, NULL);
    const BOOL unhookResult = unhook(&slot);
    return setResult == FALSE && unhookResult == FALSE && slot == NULL;
}
