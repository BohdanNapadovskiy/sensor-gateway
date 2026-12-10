#pragma once

#include "common/error.hpp"

#include <cstdint>
#include <chrono>

namespace sg::hal {
    // Logical line level: active-low is already applied by the implementation,
    // so Active always means "asserted" (e.g. button pressed), whatever the wiring.
    enum class GpioLevel : std::uint8_t {
        Inactive = 0,
        Active = 1
    };

    // Logical edge, after active-low inversion: with a button wired to ground,
    // a pull-up and active-low, pressing the button is a Rising edge.
    enum class GpioEdge : std::uint8_t {
        Rising = 0,
        Falling = 1
    };

    struct GpioEvent {
        GpioEdge edge{};
        // Kernel timestamp on the monotonic clock (CLOCK_MONOTONIC): suitable for
        // measuring intervals, not for wall-clock time.
        std::chrono::nanoseconds timestamp{0};
        // Per-line sequence number assigned by the kernel; a gap between two
        // consecutive events means events were lost (event queue overflow).
        std::uint64_t sequence{0};

        bool operator==(const GpioEvent &) const = default;
    };

    // A single GPIO input line. Chip, line offset, bias, active-low, watched
    // edges and debounce period are set when the implementation is created,
    // never through this interface.
    //
    // An instance is not thread-safe: use it from one thread at a time.
    class IGpioInput {
    protected:
        IGpioInput() = default;
    public:
        virtual ~IGpioInput() = default;

        IGpioInput(const IGpioInput&) = delete;
        IGpioInput& operator=(const IGpioInput&) = delete;
        IGpioInput(IGpioInput&&) = delete;
        IGpioInput& operator=(IGpioInput&&) = delete;

        // Returns the current logical level of the line.
        [[nodiscard]] virtual sg::common::Result<GpioLevel> read() = 0;

        // Waits for the next edge event on the line.
        //  - timeout == 0: check for a pending event without blocking.
        //  - timeout < 0 -> InvalidArgument.
        //  - no event within the timeout -> Timeout.
        //  - each call returns exactly one event; events already queued by the
        //    kernel are returned immediately, without waiting.
        [[nodiscard]] virtual sg::common::Result<GpioEvent> wait_event(std::chrono::milliseconds timeout) = 0;
    };

    // A single GPIO output line. The initial level and whether the line is
    // driven inactive on destruction are part of the implementation's
    // configuration; the line state after destruction is defined there.
    //
    // An instance is not thread-safe: use it from one thread at a time.
    class IGpioOutput {
    protected:
        IGpioOutput() = default;
    public:
        virtual ~IGpioOutput() = default;

        IGpioOutput(const IGpioOutput&) = delete;
        IGpioOutput& operator=(const IGpioOutput&) = delete;
        IGpioOutput(IGpioOutput&&) = delete;
        IGpioOutput& operator=(IGpioOutput&&) = delete;

        // Drives the line to the given logical level; on success the line
        // already has that level.
        [[nodiscard]] virtual sg::common::Result<void> write(GpioLevel level) = 0;
    };
}
