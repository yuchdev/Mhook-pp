#include <cstdlib>
#include <cstring>

#include <iostream>

#include <gtest/gtest.h>

namespace
{

bool isDiscoveryRequest(int argc, char** argv)
{
    for (int index = 1; index < argc; ++index) {
        if (std::strcmp(argv[index], "--gtest_list_tests") == 0) {
            return true;
        }
    }

    return false;
}

bool isIntegrationTestEnabled()
{
#ifdef _MSC_VER
    char* value = nullptr;
    std::size_t valueSize = 0;
    const errno_t result = ::_dupenv_s(&value, &valueSize, "MHOOK_RUN_INTEGRATION_TESTS");
    const bool isSet = result == 0 && value != nullptr;
    std::free(value);
    return isSet;
#else
    return std::getenv("MHOOK_RUN_INTEGRATION_TESTS") != nullptr;
#endif
}

}  // namespace

int main(int argc, char** argv)
{
    const bool discoveryRequest = isDiscoveryRequest(argc, argv);
    testing::InitGoogleTest(&argc, argv);

    if (!discoveryRequest && !isIntegrationTestEnabled()) {
        std::cout << "MHOOK_TEST_SKIPPED: set MHOOK_RUN_INTEGRATION_TESTS to run integration tests\n";
        return 0;
    }

    return RUN_ALL_TESTS();
}
