# Sensor Gateway

Telemetry acquisition service for Raspberry Pi, aimed at industrial monitoring.
Reads an IMU (I²C) and an analog signal (ADC over I²C), drives an SPI display, a button
and a status LED, talks to a test device over UART, and publishes data to ROS 2.

## Architecture

```
Raspberry Pi ──► HAL (GPIO / UART / I²C / SPI) ──► Sensor Manager ──► ROS 2 adapter ──► topics / services
                   │                                  (core, no ROS)
                   └── mock HAL (tests, gpio-sim, PTY via socat)
```

| Layer | Folder | Responsibility |
|-------|--------|----------------|
| HAL | `hal/` | `IGpio`, `ISerial`, `II2c`, `ISpi` interfaces; Linux impl (libgpiod, termios, ioctl); RAII fd wrappers |
| Drivers | `drivers/` | MPU6050, ADS1115, SPI display — depend only on HAL interfaces |
| Core | `core/` | `ISensor`, Sensor Manager: polling, timeouts, reconnect, statistics, error log |
| ROS adapter | `ros_adapter/` | Publisher, YAML parameters, `reset_stats` service |
| Tests | `tests/` | Unit tests against mock HAL; integration with gpio-sim / PTY |

## Hardware

Raspberry Pi 4/5, MPU6050, ADS1115, SPI display, push button, LED + resistor,
UART loopback or ESP32. Wiring: [`docs/wiring/`](docs/wiring/).

## Dependencies

- Ubuntu 24.04 (or Raspberry Pi OS Trixie 64-bit — Bookworm ships GCC 12), ROS 2 Jazzy
- CMake ≥ 3.22, GCC ≥ 13 with C++23 (`std::expected` for error handling)
- libgpiod **v2.1.3** (v2 API), built from source — distro packages on Ubuntu 24.04 /
  Raspberry Pi OS Bookworm ship 1.6.3 (v1 API, incompatible)
- `i2c-tools`, `socat`, Google Test / Google Mock

### Installing libgpiod v2

```bash
sudo apt remove libgpiod-dev   # avoid picking up v1 headers
sudo apt install autoconf autoconf-archive automake libtool pkg-config
git clone --branch v2.1.3 --depth 1 https://git.kernel.org/pub/scm/libs/libgpiod/libgpiod.git
cd libgpiod && ./autogen.sh --prefix=/usr/local && make -j && sudo make install && sudo ldconfig
pkg-config --modversion libgpiod   # expect 2.1.3
```

## Build

```bash
# Core + HAL + tests (host, no ROS)
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure

# ROS 2 package
cd ~/ros2_ws && colcon build --packages-select sensor_gateway
```

## Run

```bash
source ~/ros2_ws/install/setup.bash
ros2 launch sensor_gateway gateway.launch.py
ros2 topic hz /sensor_gateway/imu
ros2 service call /sensor_gateway/reset_stats std_srvs/srv/Trigger
```

## Readiness criteria (targets)

- [ ] Publishes data at 10 Hz for 10 minutes
- [ ] Sensor disconnect does not terminate the process
- [ ] Data is available again after the connection is restored

## Failure handling

| Failure | Detection | Handling |
|---------|-----------|----------|
| I²C sensor unplugged | ioctl/read error, timeout | TBD |
| UART device silent | read timeout | TBD |
| Display SPI error | transfer error | TBD |

## Results

TBD — see [`docs/measurements/`](docs/measurements/).

## Demonstrates

Embedded Linux, POSIX, libgpiod, termios, ioctl, HAL design, ROS 2.
