#include <bytecode/file.hpp>
#include <cstddef>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <utility>

#include "bytecode/reader.hpp"

namespace lvm::bytecode {

namespace {

std::size_t read_size(Reader &reader, const char *field) {
    auto value = reader.read_i32();

    if (value < 0) {
        throw std::runtime_error(std::string{"Negative "} + field);
    }

    return static_cast<std::size_t>(value);
}

constexpr auto header_size = 3 * sizeof(std::int32_t);

constexpr auto symbol_size = 2 * sizeof(std::int32_t);

} // namespace

File File::load(const std::filesystem::path &path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);

    if (not input) {
        throw std::runtime_error("Cannot open " + path.string());
    }

    const std::streamoff size = input.tellg();

    std::vector<std::byte> data;

    if (size < 0) {
        throw std::runtime_error("Invalid file size: " + path.string());
    }

    data.resize(static_cast<std::size_t>(size));

    input.seekg(0);

    if (not input.read(reinterpret_cast<char *>(data.data()), size)) {
        throw std::runtime_error("Cannot read " + path.string());
    }

    return File::parse(std::move(data));
}

File File::parse(std::vector<std::byte> data) {
    Reader reader{data};

    auto strings_size = read_size(reader, "string table size");
    auto globals = read_size(reader, "global area size");
    auto symbols = read_size(reader, "public symbol count");

    constexpr auto symbol_size = 2 * sizeof(std::int32_t);

    if (symbols > reader.remaining() / symbol_size) {
        throw std::runtime_error("Truncated public symbol table");
    }

    reader.read_bytes(symbols * symbol_size);

    auto strings_offset = reader.offset();

    reader.read_bytes(strings_size);

    auto code_offset = reader.offset();

    if (reader.remaining() < 2 || data.back() != std::byte{0xff}) {
        throw std::runtime_error("Missing code or final 0xff");
    }

    if (strings_size != 0 && data[code_offset - 1] != std::byte{0}) {
        throw std::runtime_error("Unterminated string table");
    }

    File file{std::move(data), globals, symbols, strings_offset, code_offset};

    for (std::size_t i = 0; i < symbols; ++i) {
        (void)file.symbol_offsets(i);
    }

    return file;
}

// symbols

std::string_view File::string_at(std::size_t offset) const & {
    if (offset >= string_table_size()) {
        throw std::out_of_range("String offset out of range");
    }

    auto tail = std::span{data_}.subspan(strings_offset_ + offset,
                                         string_table_size() - offset);

    auto end = std::ranges::find(tail, std::byte{0});

    return {reinterpret_cast<const char *>(tail.data()),
            static_cast<std::size_t>(end - tail.begin())};
}

std::pair<std::size_t, std::size_t>
File::symbol_offsets(std::size_t index) const {
    if (index >= symbols_) {
        throw std::out_of_range("Public symbol index out of range");
    }

    auto pos = header_size + index * symbol_size;

    Reader reader{std::span{data_}.subspan(pos, symbol_size)};

    auto name = read_size(reader, "symbol name offset");
    auto target = read_size(reader, "symbol code offset");

    if (name >= string_table_size()) {
        throw std::runtime_error("Invalid symbol name offset");
    }

    if (target >= code().size() - 1) {
        throw std::runtime_error("Invalid symbol code offset");
    }

    return {name, target};
}

PublicSymbol File::public_symbol(std::size_t index) const & {
    auto [name, target] = symbol_offsets(index);

    return {string_at(name), target};
}

} // namespace lvm::bytecode