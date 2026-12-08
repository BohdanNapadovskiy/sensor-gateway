#include "hal/posix/unique_fd.hpp"

#include <cerrno>
#include <fcntl.h>
#include <gtest/gtest.h>
#include <unistd.h>
#include <utility>

namespace {
    bool IsFdOpen(int fd) {
        errno = 0;
        return ::fcntl(fd, F_GETFD) != -1 || errno != EBADF;
    }

    std::pair<int, int> CreatePipe() {
        int fds[2]{-1, -1};
        EXPECT_EQ(::pipe(fds), 0);
        return {fds[0], fds[1]};
    }
}
using namespace sg::hal;

TEST(UniqueFdTest, DefaultConstructedIsInvalid) {
    UniqueFd fd;
    EXPECT_EQ(fd.get(), -1);
    EXPECT_FALSE(fd.valid());
    EXPECT_FALSE(static_cast<bool>(fd));
}

TEST(UniqueFdTest, ReleaseTransfersOwnershipWithoutClosing) {
    auto [read_fd, write_fd] = CreatePipe();
    close(write_fd);

    UniqueFd fd(read_fd);
    const int raw = fd.release();

    EXPECT_EQ(raw, read_fd);
    EXPECT_EQ(fd.get(), -1);
    EXPECT_FALSE(fd.valid());
    EXPECT_TRUE(IsFdOpen(raw));
    close(raw);
}

TEST(UniqueFdTest, ResetClosesOldAndTakesNew) {
    auto [fd1, fd2] = CreatePipe();
    ASSERT_TRUE(IsFdOpen(fd1));
    ASSERT_TRUE(IsFdOpen(fd2));

    UniqueFd fd(fd1);
    fd.reset(fd2);

    EXPECT_FALSE(IsFdOpen(fd1));
    EXPECT_TRUE(IsFdOpen(fd2));
    EXPECT_EQ(fd.get(), fd2);

    fd.reset();
    EXPECT_FALSE(IsFdOpen(fd2));
    EXPECT_FALSE(fd.valid());
}

TEST(UniqueFdTest, ZeroFdIsConsideredValid) {
    UniqueFd fd(0);
    EXPECT_TRUE(fd.valid());
    EXPECT_TRUE(static_cast<bool>(fd));
    EXPECT_EQ(fd.release(), 0);
}

TEST(UniqueFdTest, OwnsValidFdAndClosesOnDestruction) {
    auto [read_fd, write_fd] = CreatePipe();
    close(write_fd);

    ASSERT_TRUE(IsFdOpen(read_fd));

    {
        UniqueFd fd(read_fd);
        EXPECT_EQ(fd.get(), read_fd);
        EXPECT_TRUE(fd.valid());
        EXPECT_TRUE(static_cast<bool>(fd));
    }

    EXPECT_FALSE(IsFdOpen(read_fd));
}

TEST(UniqueFdTest, MoveConstructorTransfersOwnership) {
    auto [read_fd, write_fd] = CreatePipe();
    close(write_fd);

    UniqueFd source(read_fd);
    {
        UniqueFd dest(std::move(source));
        EXPECT_FALSE(source.valid());
        EXPECT_EQ(source.get(), -1);
        EXPECT_TRUE(dest.valid());
        EXPECT_EQ(dest.get(), read_fd);
        EXPECT_TRUE(IsFdOpen(read_fd));
    }
    EXPECT_FALSE(IsFdOpen(read_fd));
}

TEST(UniqueFdTest, MoveAssignmentClosesOldAndTransfersNew) {
    auto [fd1, fd2] = CreatePipe();

    UniqueFd target(fd1);
    UniqueFd source(fd2);

    target = std::move(source);

    EXPECT_FALSE(IsFdOpen(fd1));
    EXPECT_TRUE(IsFdOpen(fd2));
    EXPECT_EQ(target.get(), fd2);
    EXPECT_FALSE(source.valid());
}

TEST(UniqueFdTest, SelfMoveAssignmentDoesNotCloseFd) {
    auto [read_fd, write_fd] = CreatePipe();
    close(write_fd);

    UniqueFd fd(read_fd);
    auto& ref = fd;
    fd = std::move(ref);

    EXPECT_TRUE(fd.valid());
    EXPECT_EQ(fd.get(), read_fd);
    EXPECT_TRUE(IsFdOpen(read_fd));
}

TEST(UniqueFdTest, ResetWithOwnFdIsNoOp) {
    auto [read_fd, write_fd] = CreatePipe();
    close(write_fd);
    {
        UniqueFd fd(read_fd);
        const auto a1 = fd.get();
        EXPECT_TRUE(IsFdOpen(read_fd));
        fd.reset(a1);
        EXPECT_TRUE(IsFdOpen(read_fd));
        EXPECT_EQ(fd.get(), a1);
    }
    EXPECT_FALSE(IsFdOpen(read_fd));

}

static_assert(!std::is_copy_constructible_v<UniqueFd>, "Copy constructor should be delete");
static_assert(!std::is_copy_assignable_v<UniqueFd>, "Copy assignment should be delete");
static_assert(std::is_nothrow_move_constructible_v<UniqueFd>, "Move constructor should be nothrow");
static_assert(std::is_nothrow_move_assignable_v<UniqueFd>, "Move assignment should be nothrow");
static_assert(!std::is_convertible_v<int, UniqueFd>, "Conversion should disabled");