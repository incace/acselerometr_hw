#pragma once

#include "acselerometer/common/types.hpp"

#include <atomic>
#include <mutex>
#include <optional>

namespace acselerometer {

class DuplicateFilter {
public:
    explicit DuplicateFilter(float threshold = 0.00005f);

    ~DuplicateFilter()                               = default;
    DuplicateFilter(const DuplicateFilter&)          = default;
    DuplicateFilter& operator=(const DuplicateFilter&) = default;
    DuplicateFilter(DuplicateFilter&&)               = default;
    DuplicateFilter& operator=(DuplicateFilter&&)    = default;

    bool is_duplicate(const AccelData& data);

    void reset();

    std::size_t total_received()  const noexcept { return total_received_.load(); }
    std::size_t total_dropped()   const noexcept { return total_dropped_.load(); }

private:
    float                   threshold_;
    std::optional<AccelData> last_;
    mutable std::mutex       mutex_;
    std::atomic<std::size_t> total_received_{0};
    std::atomic<std::size_t> total_dropped_{0};
};

}
