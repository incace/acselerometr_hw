#include "acselerometer/server/duplicate_filter.hpp"

#include <cmath>

namespace acselerometer {

DuplicateFilter::DuplicateFilter(float threshold) : threshold_(threshold) {}

bool DuplicateFilter::is_duplicate(const AccelData& data) {
    std::lock_guard lock(mutex_);
    total_received_.fetch_add(1);

    if (!last_.has_value()) {
        last_ = data;
        return false;
    }

    const auto& previous = *last_;
    const bool is_same =
        std::fabs(previous.x - data.x) < threshold_ &&
        std::fabs(previous.y - data.y) < threshold_ &&
        std::fabs(previous.z - data.z) < threshold_;

    if (is_same) {
        total_dropped_.fetch_add(1);
        return true;
    }

    last_ = data;
    return false;
}

void DuplicateFilter::reset() {
    std::lock_guard lock(mutex_);
    last_.reset();
}

}
