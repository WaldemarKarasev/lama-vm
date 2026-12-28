#include "bytecode/opcode.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <ranges>

namespace lvm::bytecode {
namespace {

TEST(OpcodeTest, LookupConst) {
    auto info = lookup_opcode(0x10);

    ASSERT_TRUE(info.has_value());

    EXPECT_EQ(info->opcode, Opcode::Const);
    EXPECT_EQ(info->mnemonic, "CONST");
    EXPECT_EQ(info->format, OperandFormat::Integer);
}

TEST(OpcodeTest, LookupBegin) {
    auto info = lookup_opcode(0x52);

    ASSERT_TRUE(info.has_value());

    EXPECT_EQ(info->opcode, Opcode::Begin);
    EXPECT_EQ(info->mnemonic, "BEGIN");
    EXPECT_EQ(info->format, OperandFormat::Frame);
}

TEST(OpcodeTest, LookupBinaryOperation) {
    auto info = lookup_opcode(0x08);

    ASSERT_TRUE(info.has_value());

    EXPECT_EQ(info->opcode, Opcode::Gt);
    EXPECT_EQ(info->mnemonic, "BINOP >");
    EXPECT_EQ(info->format, OperandFormat::None);
}

TEST(OpcodeTest, LookupGlobalVariable) {
    auto info = lookup_opcode(0x20);

    ASSERT_TRUE(info.has_value());

    EXPECT_EQ(info->opcode, Opcode::LdGlobal);
    EXPECT_EQ(info->format, OperandFormat::Global);
}

TEST(OpcodeTest, LookupClosure) {
    auto info = lookup_opcode(0x54);

    ASSERT_TRUE(info.has_value());

    EXPECT_EQ(info->opcode, Opcode::Closure);
    EXPECT_EQ(info->format, OperandFormat::Closure);
}

TEST(OpcodeTest, RejectUnknownOpcode) {
    EXPECT_FALSE(lookup_opcode(0x00));
    EXPECT_FALSE(lookup_opcode(0x0e));
    EXPECT_FALSE(lookup_opcode(0x24));
    EXPECT_FALSE(lookup_opcode(0x80));
    EXPECT_FALSE(lookup_opcode(0xfe));
}

TEST(OpcodeTest, EndMarkerIsNotInstruction) {
    EXPECT_FALSE(lookup_opcode(end_marker));
}

TEST(OpcodeTest, ValidOpcodeCount) {
    std::size_t count = 0;

    for (auto raw : std::views::iota(0, 256)) {
        auto info = lookup_opcode(static_cast<std::uint8_t>(raw));

        if (info) {
            EXPECT_EQ(static_cast<std::uint8_t>(info->opcode), raw);
            EXPECT_FALSE(info->mnemonic.empty());

            ++count;
        }
    }

    EXPECT_EQ(count, 60u);
}

} // namespace
} // namespace lvm::bytecode