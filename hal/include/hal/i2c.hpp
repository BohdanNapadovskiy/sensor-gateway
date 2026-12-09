#pragma once

#include "common/error.hpp"

#include <span>
#include <cstdint>

namespace sg::hal {
    // Bus-level I2C interface: one instance per physical bus (e.g. /dev/i2c-1),
    // shared by every device driver on that bus. The device address is passed
    // with each call; bus selection and setup belong to the implementation's
    // constructor or factory, never to this interface.
    //
    // Contract for all implementations:
    //  - address is a 7-bit device address; values above 0x7F -> InvalidArgument.
    //  - data must not be empty -> otherwise InvalidArgument.
    //  - a transfer either completes in full or returns an error; there are
    //    no partial reads or writes.
    //  - no device acknowledging the address (NACK) -> Disconnected.
    //  - byte order of multi-byte registers is the driver's concern; the bus
    //    only moves raw bytes.
    //  - an instance is not thread-safe: use it from one thread at a time.
    class II2c {
    protected:
        II2c() = default;

    public:
        virtual ~II2c() = default;

        II2c(const II2c &) = delete;

        II2c &operator=(const II2c &) = delete;

        // Reads data.size() bytes starting at register reg of the device at
        // address (register write, repeated start, read: one combined transaction).
        [[nodiscard]] virtual sg::common::Result<void> read_from_register(
            std::uint8_t address, std::uint8_t reg, std::span<std::uint8_t> data) = 0;

        // Writes data to the device at address, starting at register reg
        // (register number followed by the data in one transaction).
        [[nodiscard]] virtual sg::common::Result<void> write_to_register(
            std::uint8_t address, std::uint8_t reg, std::span<const std::uint8_t> data) = 0;
    };
}
