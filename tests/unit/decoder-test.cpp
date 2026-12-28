#include <bytecode/decoder.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <ranges>
#include <span>
#include <stdexcept>

namespace lvm::bytecode {
namespace {

TEST(DecoderTest, DecodeDrop) {
    constexpr std::uint8_t raw[] = {0x18, 0xff};

    Decoder decoder{std::as_bytes(std::span{raw})};

    auto inst = decoder.decode(0);

    ASSERT_TRUE(inst);

    EXPECT_EQ(inst->info.opcode, Opcode::Drop);
    EXPECT_EQ(inst->offset, 0u);
    EXPECT_EQ(inst->next_offset, 1u);
    EXPECT_TRUE(inst->captures.empty());
}

TEST(DecoderTest, DecodeConst) {
    constexpr std::uint8_t raw[] = {0x10, 0x2a, 0x00, 0x00, 0x00, 0xff};

    Decoder decoder{std::as_bytes(std::span{raw})};

    auto inst = decoder.decode(0);

    ASSERT_TRUE(inst);

    EXPECT_EQ(inst->info.opcode, Opcode::Const);
    EXPECT_EQ(inst->first, 42);
    EXPECT_EQ(inst->next_offset, 5u);
}

TEST(DecoderTest, DecodeNegativeConst) {
    constexpr std::uint8_t raw[] = {0x10, 0xff, 0xff, 0xff, 0xff, 0xff};

    Decoder decoder{std::as_bytes(std::span{raw})};

    auto inst = decoder.decode(0);

    ASSERT_TRUE(inst);

    EXPECT_EQ(inst->first, -1);
    EXPECT_EQ(inst->next_offset, 5u);
    EXPECT_FALSE(decoder.decode(5)); // end marker 0xff should occure
}

TEST(DecoderTest, DecodeBegin) {
    constexpr std::uint8_t raw[] = {0x52, 0x02, 0x00, 0x00, 0x00,
                                    0x03, 0x00, 0x00, 0x00, 0xff};

    Decoder decoder{std::as_bytes(std::span{raw})};

    auto inst = decoder.decode(0);

    ASSERT_TRUE(inst);

    EXPECT_EQ(inst->info.opcode, Opcode::Begin);
    EXPECT_EQ(inst->first, 2);
    EXPECT_EQ(inst->second, 3);
    EXPECT_EQ(inst->next_offset, 9u);
}

TEST(DecoderTest, DecodeClosure) {
    constexpr std::uint8_t raw[] = {
        0x54, 0x20, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,

        0x01, 0x03, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,

        0xff};

    auto bytes = std::as_bytes(std::span{raw});

    Decoder decoder{bytes};

    auto inst = decoder.decode(0);

    ASSERT_TRUE(inst);

    EXPECT_EQ(inst->info.opcode, Opcode::Closure);
    EXPECT_EQ(inst->first, 0x20);
    EXPECT_EQ(inst->second, 2);
    EXPECT_EQ(inst->next_offset, 19u);

    EXPECT_EQ(inst->captures.size(), 10u);
    EXPECT_EQ(inst->captures.data(), bytes.data() + 9);
}

TEST(DecoderTest, DecodeSequence) {
    constexpr std::uint8_t raw[] = {
        0x10, 0x2a, 0x00, 0x00, 0x00,
        0x71,
        0x16,
        0xff
    };

    Decoder decoder{std::as_bytes(std::span{raw})};

    auto first = decoder.decode(0);

    ASSERT_TRUE(first);
    EXPECT_EQ(first->info.opcode, Opcode::Const);

    auto second = decoder.decode(first->next_offset);

    ASSERT_TRUE(second);
    EXPECT_EQ(second->info.opcode, Opcode::Write);

    auto third = decoder.decode(second->next_offset);

    ASSERT_TRUE(third);
    EXPECT_EQ(third->info.opcode, Opcode::End);

    EXPECT_FALSE(decoder.decode(third->next_offset));
}

TEST(DecoderTest, RejectUnknownOpcode) {
    constexpr std::uint8_t raw[] = {0xfe, 0xff};

    Decoder decoder{std::as_bytes(std::span{raw})};

    EXPECT_THROW(decoder.decode(0), std::runtime_error);
}

TEST(DecoderTest, RejectMissingEndMarker) {
    constexpr std::uint8_t raw[] = {0x16};

    Decoder decoder{std::as_bytes(std::span{raw})};

    EXPECT_THROW(decoder.decode(0), std::runtime_error);
}

TEST(DecoderTest, RejectPrematureEndMarker) {
    constexpr std::uint8_t raw[] = {
        0xff, 0x16, 0xff
    };

    Decoder decoder{std::as_bytes(std::span{raw})};

    EXPECT_THROW(decoder.decode(0), std::runtime_error);
}

TEST(DecoderTest, RejectInvalidOffset) {
    constexpr std::uint8_t raw[] = {0x16, 0xff};

    Decoder decoder{std::as_bytes(std::span{raw})};

    EXPECT_THROW(decoder.decode(2), std::runtime_error);
}

TEST(DecoderTest, RejectTruncatedOperand) {
    constexpr std::uint8_t raw[] = {
        0x10, 0xff, 0xff, 0xff, 0xff
    };

    auto bytes = std::as_bytes(std::span{raw});

    for (auto size : std::views::iota(std::size_t{2}, bytes.size() + 1)) {
        SCOPED_TRACE(size);

        Decoder decoder{bytes.first(size)};

        EXPECT_THROW(decoder.decode(0), std::runtime_error);
    }
}

TEST(DecoderTest, RejectNegativeCaptureCount) {
    constexpr std::uint8_t raw[] = {
        0x54,
        0x00, 0x00, 0x00, 0x00,
        0xff, 0xff, 0xff, 0xff,
        0xff
    };

    Decoder decoder{std::as_bytes(std::span{raw})};

    EXPECT_THROW(decoder.decode(0), std::runtime_error);
}

TEST(DecoderTest, RejectTruncatedClosure) {
    constexpr std::uint8_t raw[] = {
        0x54,
        0x20, 0x00, 0x00, 0x00,
        0x02, 0x00, 0x00, 0x00,

        0x01, 0x03, 0x00, 0x00, 0x00,

        0xff
    };

    Decoder decoder{std::as_bytes(std::span{raw})};

    EXPECT_THROW(decoder.decode(0), std::runtime_error);
}

} // namespace
} // namespace lvm::bytecode