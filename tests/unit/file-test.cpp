#include <bytecode/file.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <ranges>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace lvm::bytecode {
namespace {

std::vector<std::byte> make_bytecode() {
    constexpr std::uint8_t raw[] = {
        // Header
        0x05, 0x00, 0x00, 0x00,   // string table size
        0x01, 0x00, 0x00, 0x00,   // number of global variables
        0x01, 0x00, 0x00, 0x00, // number of public symbols

        // Public symbol
        // symbol 0
        0x00, 0x00, 0x00, 0x00, // symbol_0::name_offset
        0x00, 0x00, 0x00, 0x00, // symbol_0::code_offset

        // String table
        'm', 'a', 'i', 'n', 0x00,

        // BEGIN 2 0
        0x52, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

        // END
        0x16,

        // End marker
        0xff};

    auto bytes = std::as_bytes(std::span{raw});

    return {bytes.begin(), bytes.end()};
}

TEST(FileTest, ReadHeader) {
    File file = File::parse(make_bytecode());

    EXPECT_EQ(file.string_table_size(), 5u);
    EXPECT_EQ(file.global_area_size(), 1u);
    EXPECT_EQ(file.public_symbols_count(), 1u);
}

TEST(FileTest, ReadCodeSection) {
    File file = File::parse(make_bytecode());

    auto code = file.code();

    ASSERT_EQ(code.size(), 11u);

    EXPECT_EQ(code.front(), std::byte{0x52});
    EXPECT_EQ(code[9], std::byte{0x16});
    EXPECT_EQ(code.back(), std::byte{0xff});
}

TEST(FileTest, RejectEmptyFile) {
    EXPECT_THROW(File::parse(std::vector<std::byte>{}), std::runtime_error);
}

TEST(FileTest, RejectTruncatedFile) {
    auto data = make_bytecode();

    for (auto size : std::views::iota(std::size_t{0}, data.size())) {
        SCOPED_TRACE(size);

        auto truncated = data;
        truncated.resize(size);

        EXPECT_THROW(File::parse(std::move(truncated)), std::runtime_error);
    }
}

TEST(FileTest, RejectNegativeHeaderFields) {
    for (auto field : std::views::iota(0u, 3u)) {
        SCOPED_TRACE(field);

        auto data = make_bytecode();

        data[field * 4 + 3] = std::byte{0x80};

        EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
    }
}

TEST(FileTest, RejectInvalidPublicSymbolCount) {
    auto data = make_bytecode();

    data[8] = std::byte{0xff};

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, RejectMissingEndMarker) {
    auto data = make_bytecode();

    data.back() = std::byte{0x00};

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

} // namespace
} // namespace lvm::bytecode