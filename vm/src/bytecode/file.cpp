#include <bytecode/file.hpp>
#include <cstddef>
#include <format>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <utility>

#include "bytecode/decoder.hpp"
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

File File::load(const std::filesystem::path &path, CodeLayout *layout) {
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

    return File::parse(std::move(data), layout);
}

File File::parse(std::vector<std::byte> data, CodeLayout *layout) {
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

    file.validate_code(layout);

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

void File::validate_code(CodeLayout *layout) const {

    CodeLayout result;

    if (layout != nullptr) {
        result.labels.resize(code().size());
    }

    Decoder decoder{code()};

    std::vector<bool> starts(code().size());

    std::vector<std::pair<std::size_t, std::size_t>> targets;

    std::size_t ip = 0;

    while (auto inst = decoder.decode(ip)) {
        starts[ip] = true;

        auto fail = [ip](const char *message) {
            throw std::runtime_error(
                std::format("Code offset 0x{:08x}: {}", ip, message));
        };

        auto a = inst->first;
        auto b = inst->second;

        using enum OperandFormat;

        switch (inst->info.format) {
        case None:
        case Integer:
        case Location:
        case Line:
            break;

        case Global:
            if (a < 0 || std::cmp_greater_equal(a, globals_)) {
                fail("Invalid global index");
            }
            break;

        case Local:
        case Argument:
        case Capture:
        case Count:
            if (a < 0) {
                fail("Negative index or count");
            }
            break;

        case Frame:
            if (a < 0 || b < 0) {
                fail("Negative frame size");
            }
            break;

        case StringOffset:
        case StringAndCount:
            if (a < 0 || std::cmp_greater_equal(a, string_table_size())) {
                fail("Invalid string offset");
            }

            if (b < 0) {
                fail("Negative arity");
            }
            break;

        case Target:
        case TargetAndCount:
        case Closure: {
            if (a < 0 || std::cmp_greater_equal(a, starts.size())) {
                fail("Target outside code");
            }

            if (b < 0) {
                fail("Negative argument count");
            }

            targets.emplace_back(ip, a);

            Reader captures{inst->captures};

            while (!captures.empty()) {
                auto kind = captures.read_u8();
                auto index = captures.read_i32();

                if (kind > 3 || index < 0 ||
                    (kind == 0 && std::cmp_greater_equal(index, globals_))) {
                    fail("Invalid closure capture");
                }
            }

            break;
        }
        }

        if (layout) {
            result.instructions.push_back(*inst);

            if (inst->info.format == OperandFormat::Frame) {
                result.labels[ip] = true;
            }
        }

        ip = inst->next_offset;
    }

    for (auto [source, target] : targets) {
        if (!starts[target]) {
            throw std::runtime_error(
                std::format("Code offset 0x{:08x}: invalid target 0x{:08x}",
                            source, target));
        }
        if (layout) {
            result.labels[target] = true;
        }
    }

    for (std::size_t i = 0; i < symbols_; ++i) {
        auto target = symbol_offsets(i).second;

        if (!starts[target]) {
            throw std::runtime_error(std::format(
                "Public symbol {}: invalid target 0x{:08x}", i, target));
        }

        if (layout) {
            result.labels[target] = true;
        }
    }

    if (layout) {
        *layout = std::move(result);
    }
}

} // namespace lvm::bytecode