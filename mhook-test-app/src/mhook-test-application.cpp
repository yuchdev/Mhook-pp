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

// mhook-test-app: a demonstration of mhook on real Windows APIs.
//
//   mhook-test-app          runs the manual demo (see demo.h)
//   mhook-test-app --e2e    runs the end-to-end self-check (see e2e_self_check.h);
//                           exit code 0 = pass, nonzero = fail
//
// Any other arguments are ignored and run the manual demo, as before --e2e existed.

#include <cstddef>

#include <span>
#include <string_view>

#include <mhook-test-app/demo.h>
#include <mhook-test-app/e2e_self_check.h>

namespace
{

constexpr std::string_view cE2eFlag = "--e2e";

/// @brief Whether the first command-line argument is the --e2e flag.
[[nodiscard]] bool isE2eRequested(std::span<char*> arguments) noexcept
{
    return arguments.size() > 1 && arguments[1] != nullptr && std::string_view {arguments[1]} == cE2eFlag;
}

}  // namespace

int main(int argc, char* argv[])
{
    if (isE2eRequested({argv, static_cast<std::size_t>(argc)})) {
        return static_cast<int>(mhook_test_app::runE2eSelfCheck());
    }
    mhook_test_app::runDemo();
    return 0;
}
