#include "bytecode/reader.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>
#include <stdexcept>

namespace lvm::bytecode {
namespace {

TEST(ReaderTest, EmptyInput) {
    Reader reader{std::span<const std::byte>{}};

    EXPECT_TRUE(reader.empty());
    EXPECT_EQ(reader.offset(), 0u);
    EXPECT_EQ(reader.remaining(), 0u);
}

TEST(ReaderTest, ReadByte) {
    constexpr std::uint8_t data[] = {0x10, 0x71};

    Reader reader{std::as_bytes(std::span{data})};

    EXPECT_EQ(reader.read_u8(), 0x10);
    EXPECT_EQ(reader.offset(), 1u);
    EXPECT_EQ(reader.remaining(), 1u);

    EXPECT_EQ(reader.read_u8(), 0x71);
    EXPECT_TRUE(reader.empty());
}

TEST(ReaderTest, ReadUnalignedInt32) {
    alignas(std::int32_t) constexpr std::uint8_t data[] = {0x10, 0x2a, 0x00,
                                                           0x00, 0x00};

    Reader reader{std::as_bytes(std::span{data})};

    EXPECT_EQ(reader.read_u8(), 0x10);
    EXPECT_EQ(reader.read_i32(), 42);
    EXPECT_EQ(reader.offset(), 5u);
    EXPECT_TRUE(reader.empty());
}

TEST(ReaderTest, ReadNegativeInt32) {
    constexpr std::uint8_t data[] = {0xff, 0xff, 0xff, 0xff};

    Reader reader{std::as_bytes(std::span{data})};

    EXPECT_EQ(reader.read_i32(), -1);
    EXPECT_TRUE(reader.empty());
}

TEST(ReaderTest, ReadBytes) {
    constexpr std::uint8_t data[] = {0x10, 0x20, 0x30, 0x40};

    auto bytes = std::as_bytes(std::span{data});
    Reader reader{bytes};

    auto result = reader.read_bytes(2);

    EXPECT_EQ(result.size(), 2u);
    EXPECT_EQ(result.data(), bytes.data());
    EXPECT_EQ(reader.offset(), 2u);
    EXPECT_EQ(reader.remaining(), 2u);
}

TEST(ReaderTest, ReadPastEnd) {
    Reader reader{std::span<const std::byte>{}};

    EXPECT_THROW(reader.read_u8(), std::runtime_error);
    EXPECT_THROW(reader.read_i32(), std::runtime_error);
    EXPECT_THROW(reader.read_bytes(1), std::runtime_error);

    EXPECT_EQ(reader.offset(), 0u);
}

TEST(ReaderTest, ReadTruncatedInt32) {
    constexpr std::uint8_t data[] = {0x10, 0x2a, 0x00, 0x00, 0x00};

    auto bytes = std::as_bytes(std::span{data});

    for (auto size : std::views::iota(std::size_t{1}, bytes.size())) {
        SCOPED_TRACE(size);

        Reader reader{bytes.first(size)};

        ASSERT_EQ(reader.read_u8(), 0x10);

        EXPECT_THROW(reader.read_i32(), std::runtime_error);
        EXPECT_EQ(reader.offset(), 1u);
    }
}

} // namespace
} // namespace lvm::bytecode