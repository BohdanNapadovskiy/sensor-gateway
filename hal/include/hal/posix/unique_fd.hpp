#pragma once

namespace sg::hal {
    class UniqueFd {
    public:
        UniqueFd() noexcept = default;
        explicit UniqueFd(int fd) noexcept;
        ~UniqueFd();
        UniqueFd(const UniqueFd&) = delete;
        UniqueFd& operator=(const UniqueFd&) = delete;
        UniqueFd(UniqueFd&& other) noexcept;
        UniqueFd& operator=(UniqueFd&& other) noexcept;

        [[nodiscard]] int get() const noexcept;
        [[nodiscard]] int release() noexcept;
        void reset(int fd = -1) noexcept;
        [[nodiscard]] bool valid() const noexcept;
        explicit operator bool() const noexcept;

    private:
        int fd_{-1};
    };
}

