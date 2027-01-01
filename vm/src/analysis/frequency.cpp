#include "analysis/frequency.hpp"

#include <algorithm>
#include <functional>

namespace lvm::analysis {

void FrequencyAnalyzer::observe(InstructionKey current) {
    ++counts_[{current, std::nullopt}];

    if (previous_) {
        ++counts_[{*previous_, current}];
    }

    previous_ = current;
}

std::vector<Frequency> FrequencyAnalyzer::results() const {
    std::vector<Frequency> result;

    result.reserve(counts_.size());

    for (const auto &[sequence, count] : counts_) {
        result.push_back({sequence, count});
    }

    std::ranges::stable_sort(result, std::greater{}, &Frequency::count);

    return result;
}

} // namespace lvm::analysis