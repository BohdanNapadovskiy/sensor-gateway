#include "hal/mock/fake_i2c.hpp"

#include <gtest/gtest.h>
#include <span>
#include <array>
#include <cstdint>
#include <cerrno>

using sg::common::ErrorCode;

TEST(FakeI2cTest, ReadReturnsStoredBytes) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x48, 0x01, {0xAA, 0xBB, 0xCC});
    std::array<std::uint8_t, 3> buffer{};
    const auto res = i2c.read_from_register(0x48, 0x01, buffer);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(buffer, (std::array<std::uint8_t, 3>{0xAA, 0xBB, 0xCC}));
}

TEST(FakeI2cTest, ReadReturnsBadResponseWhenRegisterMissing) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x48, 0x01, {0xAA, 0xBB, 0xCC});

    std::array<std::uint8_t, 1> small_buf{};
    const auto res_missing_reg = i2c.read_from_register(0x48, 0x02, small_buf);
    ASSERT_FALSE(res_missing_reg.has_value());
    EXPECT_EQ(res_missing_reg.error().code, ErrorCode::BadResponse);
}

TEST(FakeI2cTest, ReadReturnsBadResponseWhenBytesTooLarge) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x48, 0x01, {0xAA, 0xBB, 0xCC});

    std::array<std::uint8_t, 4> large_buf{};
    const auto res_short = i2c.read_from_register(0x48, 0x01, large_buf);
    ASSERT_FALSE(res_short.has_value());
    EXPECT_EQ(res_short.error().code, ErrorCode::BadResponse);
}

TEST(FakeI2cTest, ReadReturnsInvalidArgumentWhenAddressTooBig) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x7F, 0x00, {0x42});

    std::array<std::uint8_t, 1> buffer{};
    const auto res_addr_80 = i2c.read_from_register(0x80, 0x00, buffer);
    ASSERT_FALSE(res_addr_80.has_value());
    EXPECT_EQ(res_addr_80.error().code, ErrorCode::InvalidArgument);
}

TEST(FakeI2cTest, ReadReturnsInvalidArgumentWhenBufferIsEmpty) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x7F, 0x00, {0x42});

    std::span<std::uint8_t> empty_span{};
    const auto res_empty = i2c.read_from_register(0x7F, 0x00, empty_span);
    ASSERT_FALSE(res_empty.has_value());
    EXPECT_EQ(res_empty.error().code, ErrorCode::InvalidArgument);
}

TEST(FakeI2cTest, ReadReturnsDisconnectedWhenAddressUnknown) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x40, 0x00, {0x01});

    std::array<std::uint8_t, 1> buffer{};
    const auto res = i2c.read_from_register(0x48, 0x00, buffer);

    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().code, ErrorCode::Disconnected);
}

TEST(FakeI2cTest, WriteReturnsInvalidArgumentWhenAddressTooBig) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x7F, 0x00, {0x42});

    std::array<std::uint8_t, 1> buffer{};
    const auto res_addr_80 = i2c.write_to_register(0x80, 0x00, buffer);
    ASSERT_FALSE(res_addr_80.has_value());
    EXPECT_EQ(res_addr_80.error().code, ErrorCode::InvalidArgument);
}

TEST(FakeI2cTest, WriteReturnsInvalidArgumentWhenBufferIsEmpty) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x7F, 0x00, {0x42});

    std::span<std::uint8_t> empty_span{};
    const auto res_empty = i2c.write_to_register(0x7F, 0x00, empty_span);
    ASSERT_FALSE(res_empty.has_value());
    EXPECT_EQ(res_empty.error().code, ErrorCode::InvalidArgument);
}

TEST(FakeI2cTest, WriteReturnsDisconnectedWhenAddressUnknown) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x40, 0x00, {0x01});

    std::array<std::uint8_t, 1> buffer{};
    const auto res = i2c.write_to_register(0x48, 0x00, buffer);

    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error().code, ErrorCode::Disconnected);
}

TEST(FakeI2cTest, SuccessfulWriteAddsExactlyOneRecordToLog) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x48, 0x00, {0x00});
    ASSERT_TRUE(i2c.get_write_log().empty());

    const std::array<std::uint8_t, 3> payload{0x12, 0x34, 0x56};
    const auto result = i2c.write_to_register(0x48, 0x0A, payload);

    ASSERT_TRUE(result.has_value());
    ASSERT_EQ(i2c.get_write_log().size(), 1);

    const sg::hal::mock::FakeI2c::WriteRecord expected{
        .address = 0x48,
        .reg = 0x0A,
        .data = {0x12, 0x34, 0x56}
    };
    EXPECT_EQ(i2c.get_write_log().front(), expected);
}

TEST(FakeI2cTest, FailNextCallInjectsErrorOnceForReadAndWrite) {
    sg::hal::mock::FakeI2c i2c;
    i2c.set_register(0x48, 0x01, {0x77});

    const sg::common::Error injected{
        .code = ErrorCode::Timeout,
        .sys_errno = ETIMEDOUT,
        .context = "injected timeout"
    };

    i2c.fail_next_call_with(injected);

    std::array<std::uint8_t, 1> buf{};
    const auto res_read1 = i2c.read_from_register(0x48, 0x01, buf);
    ASSERT_FALSE(res_read1.has_value());
    EXPECT_EQ(res_read1.error().code, ErrorCode::Timeout);
    EXPECT_EQ(res_read1.error().sys_errno, ETIMEDOUT);

    ASSERT_TRUE(i2c.read_from_register(0x48, 0x01, buf).has_value());
    EXPECT_EQ(buf[0], 0x77);

    i2c.fail_next_call_with(injected);

    const std::array<std::uint8_t, 1> payload{0x88};
    const auto res_write1 = i2c.write_to_register(0x48, 0x01, payload);
    ASSERT_FALSE(res_write1.has_value());
    EXPECT_EQ(res_write1.error().code, ErrorCode::Timeout);
    EXPECT_TRUE(i2c.get_write_log().empty());

    ASSERT_TRUE(i2c.write_to_register(0x48, 0x01, payload).has_value());
    EXPECT_EQ(i2c.get_write_log().size(), 1);
}
