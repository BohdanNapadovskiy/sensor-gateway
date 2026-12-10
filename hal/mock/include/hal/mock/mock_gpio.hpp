#pragma once

#include "hal/gpio.hpp"

#include <gmock/gmock.h>

namespace sg::hal::mock {

    class MockGpioInput : public IGpioInput {
    public:
        MOCK_METHOD(sg::common::Result<GpioLevel>, read, (), (override));
        MOCK_METHOD(sg::common::Result<GpioEvent>, wait_event, (std::chrono::milliseconds timeout), (override));
    };

    class MockGpioOutput : public IGpioOutput {
    public:
        MOCK_METHOD(sg::common::Result<void>, write, (GpioLevel level), (override));
    };
}
