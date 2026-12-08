find_package(GTest REQUIRED)

add_executable(sg_tests
        unit/unique_fd_test.cpp
        unit/error_test.cpp
)
target_link_libraries(sg_tests PRIVATE
        sg_warnings
        sg_hal
        GTest::gtest_main
        GTest::gmock
)

include(GoogleTest)
gtest_discover_tests(sg_tests NO_PRETTY_VALUES)
