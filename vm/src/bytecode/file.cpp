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

    return File{std::move(data), globals, symbols, strings_offset, code_offset};
}

} // namespace lvm::bytecode