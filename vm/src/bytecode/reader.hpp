#pragma once

#include <cstddef>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <stdint.h>

namespace lvm::bytecode {

class Reader {
  public:
    using buf_type = std::span<const std::byte>;

  public:
    explicit Reader(buf_type data) : data_{data} {}

    size_t offset() const noexcept { return offset_; }

    size_t remaining() const noexcept { return data_.size() - offset_; }

    bool empty() const noexcept { return remaining() == 0; }

    buf_type read_bytes(size_t count) {
        if (count > remaining()) {
            throw std::runtime_error("Unexpected end of input at offset " +
                                     std::to_string(offset_));
        }

        auto bytes = data_.subspan(offset_, count);
        offset_ += count;

        return bytes;
    }

    uint8_t read_u8() {
        return std::to_integer<uint8_t>(read_bytes(1).front());
    }

    int32_t read_i32() {
        int32_t value;

        auto bytes = read_bytes(sizeof(value));

        std::memcpy(&value, bytes.data(), sizeof(value));

        return value;
    }

  private:
    buf_type data_;
    size_t offset_{};
};

} // namespace lvm::bytecode