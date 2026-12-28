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
        0x05, 0x00, 0x00, 0x00, // string table size
        0x01, 0x00, 0x00, 0x00, // number of global variables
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

std::vector<std::byte> make_program(std::initializer_list<std::uint8_t> code) {
    auto data = make_bytecode();

    // Remove the original code section.
    data.resize(25);

    for (auto byte : code) {
        data.push_back(std::byte{byte});
    }

    data.push_back(std::byte{0xff});

    return data;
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

TEST(FileTest, ReadString) {
    auto file = File::parse(make_bytecode());

    auto symbol = file.string_at(0);

    EXPECT_EQ(symbol, "main");
    EXPECT_EQ(symbol.size(), 4u);
}

TEST(FileTest, RejectInvalidStringOffset) {
    auto file = File::parse(make_bytecode());

    EXPECT_THROW(file.string_at(5), std::out_of_range);
}

TEST(FileTest, ReadPublicSymbol) {
    auto file = File::parse(make_bytecode());

    auto symbol = file.public_symbol(0);

    EXPECT_EQ(symbol.name, "main");
    EXPECT_EQ(symbol.code_offset, 0u);
}

TEST(FileTest, RejectInvalidPublicSymbolIndex) {
    auto file = File::parse(make_bytecode());

    EXPECT_THROW(file.public_symbol(1), std::out_of_range);
}

TEST(FileTest, FindPublicSymbol) {
    File file = File::parse(make_bytecode());

    auto symbols = file.public_symbols();

    auto it = std::ranges::find(symbols, "main", &PublicSymbol::name);

    ASSERT_NE(it, symbols.end());

    EXPECT_EQ((*it).code_offset, 0u);
}

TEST(FileTest, RejectUnterminatedStringTable) {
    auto data = make_bytecode();

    data[24] = std::byte{0x41};

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, RejectInvalidSymbolNameOffset) {
    auto data = make_bytecode();

    data[12] = std::byte{0x05};

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, RejectInvalidSymbolCodeOffset) {
    auto data = make_bytecode();

    data[16] = std::byte{0x0a};

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, ReadMultiplePublicSymbols) {
    auto data = make_bytecode();

    data[0] = std::byte{7}; // String table size
    data[8] = std::byte{2}; // Public symbols count

    constexpr std::uint8_t raw[] = {
        0x05, 0x00, 0x00, 0x00, // name offset for symbol 1
        0x09, 0x00, 0x00, 0x00  // code offset for symbol 1
    };

    auto entry = std::as_bytes(std::span{raw});

    data.insert(data.begin() + 20, entry.begin(), entry.end());

    data.insert(data.begin() + 33, {std::byte{'x'}, std::byte{0}});

    auto file = File::parse(std::move(data));

    EXPECT_EQ(file.public_symbols_count(), 2u);

    auto symbol = file.public_symbol(1);

    EXPECT_EQ(symbol.name, "x");
    EXPECT_EQ(symbol.code_offset, 9u);
}

TEST(FileTest, AcceptForwardJump) {
    auto data = make_program({
        0x15, 0x05, 0x00, 0x00, 0x00, // JMP 5
        0x16                          // END
    });

    EXPECT_NO_THROW(File::parse(std::move(data)));
}

TEST(FileTest, AcceptBackwardJump) {
    auto data = make_program({
        0x18,                         // DROP
        0x15, 0x00, 0x00, 0x00, 0x00  // JMP 0
    });

    EXPECT_NO_THROW(File::parse(std::move(data)));
}

TEST(FileTest, RejectJumpIntoOperand) {
    auto data = make_program({
        0x15, 0x02, 0x00, 0x00, 0x00, // JMP 2
        0x16
    });

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, RejectJumpOutsideCode) {
    auto data = make_program({
        0x15, 0xff, 0x00, 0x00, 0x00, // JMP 255
        0x16
    });

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, RejectJumpToEndMarker) {
    auto data = make_program({
        0x15, 0x06, 0x00, 0x00, 0x00, // JMP 6
        0x16
    });

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, RejectInvalidGlobalIndex) {
    auto data = make_program({
        0x20, 0x01, 0x00, 0x00, 0x00, // LD G(1)
        0x16
    });

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, RejectInvalidStringOperand) {
    auto data = make_program({
        0x11, 0x05, 0x00, 0x00, 0x00, // STRING 5
        0x16
    });

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

TEST(FileTest, AcceptNegativeConstant) {
    auto data = make_program({
        0x10, 0xff, 0xff, 0xff, 0xff, // CONST -1
        0x16
    });

    EXPECT_NO_THROW(File::parse(std::move(data)));
}

TEST(FileTest, RejectPublicSymbolInsideOperand) {
    auto data = make_bytecode();

    data[16] = std::byte{0x02};

    EXPECT_THROW(File::parse(std::move(data)), std::runtime_error);
}

} // namespace
} // namespace lvm::bytecode