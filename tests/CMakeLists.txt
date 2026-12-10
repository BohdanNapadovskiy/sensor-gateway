find_package(GTest REQUIRED)

add_library(sg_hal_mock INTERFACE)
target_include_directories(sg_hal_mock INTERFACE ${CMAKE_SOURCE_DIR}/hal/mock/include)
target_link_libraries(sg_hal_mock INTERFACE sg_hal GTest::gmock)

add_executable(sg_tests
        unit/unique_fd_test.cpp
        unit/error_test.cpp
        unit/fake_i2c_test.cpp
        unit/gpio_mock_test.cpp
)
target_link_libraries(sg_tests PRIVATE
        sg_warnings
        sg_hal
        sg_hal_mock
        GTest::gtest_main
        GTest::gmock
)

include(GoogleTest)
gtest_discover_tests(sg_tests NO_PRETTY_VALUES)
