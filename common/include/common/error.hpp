#pragma once

#include <cstdint>
#include <expected>

namespace sg::common {
    enum class ErrorCode : std::uint8_t {
        Unknown = 0,
        Timeout,
        Io,
        Disconnected,
        Busy,
        InvalidArgument,
        BadResponse,
        NotInitialized
    };

    struct Error {
        ErrorCode   code{ErrorCode::Unknown};
        int         sys_errno{0};      // errno of the failed syscall; 0 = not a syscall error
        // Short description of the failed operation, e.g. "i2c read".
        // Must point to a string with static storage duration (a string literal):
        // Error is copied freely and never owns this memory, so passing c_str()
        // of a temporary or local std::string leaves a dangling pointer.
        const char* context{""};
    };

    template <class T>
    using Result = std::expected<T, Error>;

    [[nodiscard]] constexpr const char* message_from_code(ErrorCode code) noexcept {
        switch (code) {
            case ErrorCode::Timeout:
                return "operation timed out";
            case ErrorCode::Io:
                return "I/O error";
            case ErrorCode::Disconnected:
                return "device disconnected or not responding";
            case ErrorCode::Busy:
                return "device or bus busy";
            case ErrorCode::InvalidArgument:
                return "invalid argument";
            case ErrorCode::BadResponse:
                return "unexpected response from device";
            case ErrorCode::NotInitialized:
                return "device not initialized";
            case ErrorCode::Unknown:
                return "unknown error";
        }
        return "unknown error";
    }
}
