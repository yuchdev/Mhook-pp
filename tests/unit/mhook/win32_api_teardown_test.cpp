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

#include <cstdlib>

#include <mhook/win32_api.h>

namespace
{

void verifyAdapterDuringTeardown()
{
    MEMORY_BASIC_INFORMATION info = {};
    if (mhook::defaultWin32Api().virtualQuery(&info, &info, sizeof(info)) == 0) {
        std::abort();
    }
}

}  // namespace

int main()
{
    if (std::atexit(verifyAdapterDuringTeardown) != 0) {
        return 1;
    }
    (void)mhook::defaultWin32Api();
    return 0;
}
