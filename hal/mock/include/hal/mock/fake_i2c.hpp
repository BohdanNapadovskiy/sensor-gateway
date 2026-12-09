#pragma once

#include "hal/i2c.hpp"

#include <map>
#include <vector>
#include <optional>
#include <span>
#include <cstdint>
#include <utility>
#include <algorithm>

namespace sg::hal::mock {
    class FakeI2c : public II2c {
    public:
        struct WriteRecord {
            std::uint8_t address{0};
            std::uint8_t reg{0};
            std::vector<std::uint8_t> data;
            bool operator==(const WriteRecord&) const = default;
        };
    private:
        using RegKey = std::pair<std::uint8_t, std::uint8_t>;
        std::map<RegKey, std::vector<std::uint8_t> > map_registers_;
        std::vector<WriteRecord> write_log_;
        std::optional<common::Error> next_error_;

        bool has_address(std::uint8_t address) const {
            const auto it = map_registers_.lower_bound({address, 0x00});
            return it != map_registers_.end() && it->first.first == address;
        }

        std::optional<common::Error> take_next_error() {
            const auto error = next_error_;
            next_error_.reset();
            return error;
        }

    public:
        void set_register(std::uint8_t address, std::uint8_t reg, const std::vector<std::uint8_t> &data) {
            map_registers_.insert_or_assign(RegKey{address, reg}, data);
        }

        [[nodiscard]] const std::vector<WriteRecord> &get_write_log() const {
            return write_log_;
        }

        void fail_next_call_with(common::Error error) { next_error_.emplace(error); }

        [[nodiscard]] common::Result<void> read_from_register(
            std::uint8_t address, std::uint8_t reg, std::span<std::uint8_t> data) override {
            if (const auto err = take_next_error(); err.has_value()) {
                return std::unexpected(*err);
            }
            if (address > 0x7F || data.empty()) {
                return std::unexpected(common::Error{
                    .code = common::ErrorCode::InvalidArgument,
                    .sys_errno = 0,
                    .context = "fake i2c read"
                });
            }
            if (!has_address(address)) {
                return std::unexpected(common::Error{
                    .code = common::ErrorCode::Disconnected,
                    .sys_errno = 0,
                    .context = "fake i2c read"
                });
            }
            const auto it = map_registers_.find({address, reg});
            if (it == map_registers_.end() || it->second.size() < data.size()) {
                return std::unexpected(common::Error{
                    .code = common::ErrorCode::BadResponse,
                    .sys_errno = 0,
                    .context = "fake i2c read"
                });
            }
            std::copy_n(it->second.begin(), data.size(), data.begin());
            return {};
        }

        [[nodiscard]] common::Result<void> write_to_register(
            std::uint8_t address, std::uint8_t reg, std::span<const std::uint8_t> data) override {
            if (const auto err = take_next_error(); err.has_value()) {
                return std::unexpected(*err);
            }
            if (address > 0x7F || data.empty()) {
                return std::unexpected(common::Error{
                    .code = common::ErrorCode::InvalidArgument,
                    .sys_errno = 0,
                    .context = "fake i2c write"
                });
            }
            if (!has_address(address)) {
                return std::unexpected(common::Error{
                    .code = common::ErrorCode::Disconnected,
                    .sys_errno = 0,
                    .context = "fake i2c write"
                });
            }
            write_log_.push_back(WriteRecord{
                .address = address,
                .reg = reg,
                .data = std::vector(data.begin(), data.end())
            });
            return {};
        }
    };
}
