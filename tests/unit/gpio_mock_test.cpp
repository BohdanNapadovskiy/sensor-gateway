#include "hal/mock/mock_gpio.hpp"

#include <cerrno>
#include <gtest/gtest.h>
#include <chrono>

namespace {
    using namespace std::chrono_literals;
    using sg::common::Error;
    using sg::common::Result;
    using sg::hal::GpioEdge;
    using sg::hal::GpioEvent;
    using sg::hal::GpioLevel;
    using sg::hal::IGpioInput;
    using sg::hal::IGpioOutput;
    using sg::hal::mock::MockGpioInput;
    using sg::hal::mock::MockGpioOutput;
    using ::testing::Return;
    using ::testing::StrictMock;

    TEST(GpioMockTest, WaitEventReturnsSequenceThenTimeout) {
        StrictMock<MockGpioInput> input;

        constexpr GpioEvent first_event{
            .edge = GpioEdge::Rising,
            .timestamp = 100ns,
            .sequence = 1
        };
        constexpr GpioEvent second_event{
            .edge = GpioEdge::Falling,
            .timestamp = 250ns,
            .sequence = 2
        };
        const auto error = Error{
            .code = sg::common::ErrorCode::Timeout,
            .sys_errno = ETIMEDOUT,
            .context = "mock timeout",
        };

        EXPECT_CALL(input, wait_event(50ms))
                .WillOnce(Return(Result<GpioEvent>{first_event}))
                .WillOnce(Return(Result<GpioEvent>{second_event}))
                .WillOnce(Return(Result<GpioEvent>{std::unexpected(error)}));
        const auto res1 = input.wait_event(50ms);
        ASSERT_TRUE(res1.has_value());
        EXPECT_EQ(*res1, first_event);

        const auto res2 = input.wait_event(50ms);
        ASSERT_TRUE(res2.has_value());
        EXPECT_EQ(*res2, second_event);

        const auto res3 = input.wait_event(50ms);
        ASSERT_FALSE(res3.has_value());
        EXPECT_EQ(res3.error().code, error.code);
        EXPECT_EQ(res3.error().sys_errno, error.sys_errno);
    }

    TEST(GpioMockTest, WriteViaInterfaceReferenceSucceeds) {
        StrictMock<MockGpioOutput> mock_output;
        IGpioOutput &output = mock_output;

        EXPECT_CALL(mock_output, write(GpioLevel::Active))
                .WillOnce(Return(Result<void>{}));

        const auto res = output.write(GpioLevel::Active);
        EXPECT_TRUE(res.has_value());
    }

    TEST(GpioMockTest, ReadReturnsActiveLevel) {
        StrictMock<MockGpioInput> input;

        EXPECT_CALL(input, read())
                .WillOnce(Return(Result<GpioLevel>{GpioLevel::Active}));

        const auto res = input.read();
        ASSERT_TRUE(res.has_value());
        EXPECT_EQ(*res, GpioLevel::Active);
    }
}
