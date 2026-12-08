#include "common/error.hpp"

#include <gtest/gtest.h>
#include <string_view>
#include <string>
#include <type_traits>
#include <limits>
#include <cerrno>

using sg::common::ErrorCode;
using sg::common::message_from_code;

class ErrorCodeMessageTest : public testing::TestWithParam<ErrorCode> {
};

TEST_P(ErrorCodeMessageTest, HasDedicatedMessage) {
    const std::string_view msg = message_from_code(GetParam());
    EXPECT_FALSE(msg.empty());
    EXPECT_NE(msg, "unknown error");
}

INSTANTIATE_TEST_SUITE_P(
    AllCodes, ErrorCodeMessageTest,
    testing::Values(ErrorCode::Timeout, ErrorCode::Io, ErrorCode::Disconnected,
        ErrorCode::Busy, ErrorCode::InvalidArgument,
        ErrorCode::BadResponse, ErrorCode::NotInitialized),
    [](const testing::TestParamInfo<ErrorCode>& param_info) {
        return std::to_string(static_cast<int>(param_info.param));
    }
);

TEST(ErrorMessageTest, UnknownErrorMessage) {
    const auto code = static_cast<ErrorCode>(std::numeric_limits<std::uint8_t>::max());
    const std::string_view msg = message_from_code(code);
    EXPECT_EQ(msg, "unknown error");
}

TEST(ErrorMessageTest, UnknownErrorMessageForZeroCode) {
    const auto code = ErrorCode::Unknown;
    const std::string_view msg = message_from_code(code);
    EXPECT_EQ(msg, "unknown error");
}

TEST(ErrorMessageTest, EmptyError) {
    auto err = sg::common::Error{};
    EXPECT_EQ(err.code, ErrorCode::Unknown);
    EXPECT_STREQ(err.context, "");
    EXPECT_EQ(err.sys_errno, 0);

}

TEST(ErrorResultTest, HoldsErrorProperly) {
    sg::common::Result<int> res = std::unexpected(sg::common::Error{
        .code = ErrorCode::Timeout,
        .sys_errno = ETIMEDOUT,
        .context = "mock timeout"
    });

    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().code, ErrorCode::Timeout);
    EXPECT_EQ(res.error().sys_errno, ETIMEDOUT);
    EXPECT_STREQ(res.error().context, "mock timeout");
}

TEST(ErrorResultTest, VoidResultWithError) {
    sg::common::Result<void> res{
        std::unexpect,
        ErrorCode::Busy, EBUSY,
        "bus locked"
    };
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error().code, ErrorCode::Busy);
    EXPECT_EQ(res.error().sys_errno, EBUSY);
    EXPECT_STREQ(res.error().context, "bus locked");
}

TEST(ErrorResultTest, VoidResultSuccess) {
    sg::common::Result<void> res{};
    EXPECT_TRUE(res.has_value());
}

static_assert(std::is_trivially_copyable_v<sg::common::Error>, "Error must stay trivially copyable: do not add owning members such as std::string");
