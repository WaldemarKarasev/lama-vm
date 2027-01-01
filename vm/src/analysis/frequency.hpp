#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace lvm::analysis {

struct InstructionKey {
    std::span<const std::byte> bytes;
    std::size_t index;

    bool operator<(const InstructionKey &other) const {
        return std::ranges::lexicographical_compare(bytes, other.bytes);
    }
};

using Sequence = std::pair<InstructionKey, std::optional<InstructionKey>>;

struct Frequency {
    Sequence sequence;
    std::size_t count;
};

class FrequencyAnalyzer {
  public:
    void observe(InstructionKey current);

    void boundary() noexcept { previous_.reset(); }

    std::vector<Frequency> results() const;

  private:
    std::optional<InstructionKey> previous_;

    std::map<Sequence, std::size_t> counts_;
};

} // namespace lvm::analysis