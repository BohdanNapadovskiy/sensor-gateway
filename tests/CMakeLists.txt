find_package(GTest REQUIRED)

add_executable(sg_tests
        unit/smoke_test.cpp
)
target_link_libraries(sg_tests PRIVATE
        sg_warnings
        GTest::gtest_main
        GTest::gmock
)

include(GoogleTest)
gtest_discover_tests(sg_tests)
