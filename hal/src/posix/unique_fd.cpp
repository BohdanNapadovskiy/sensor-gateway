#include "hal/posix/unique_fd.hpp"
#include <unistd.h>
#include <utility>

namespace sg::hal {
    UniqueFd::UniqueFd(int fd) noexcept : fd_{fd} {
    }

    UniqueFd::~UniqueFd() {
        reset();
    }

    UniqueFd::UniqueFd(UniqueFd &&other) noexcept : fd_{other.release()} {
    }

    UniqueFd &UniqueFd::operator=(UniqueFd &&other) noexcept {
        if (this != &other) {
            reset(other.release());
        }
        return *this;
    }

    int UniqueFd::get() const noexcept {
        return fd_;
    }

    int UniqueFd::release() noexcept {
        return std::exchange(fd_, -1);
    }

    void UniqueFd::reset(int fd) noexcept {
        if (fd_ == fd) {
            return;
        }
        const int old_fd = std::exchange(fd_, fd);
        if (old_fd >= 0) {
            // The result of close() is intentionally ignored: there is nothing useful
            // to do on failure here. Never retry on EINTR — on Linux the descriptor is
            // already released even when close() fails, so a retry could close an fd
            // that has since been reused by another open() call.
            close(old_fd);
        }
    }

    bool UniqueFd::valid() const noexcept {
        return fd_ >= 0;
    }

    UniqueFd::operator bool() const noexcept {
        return valid();
    }
}
