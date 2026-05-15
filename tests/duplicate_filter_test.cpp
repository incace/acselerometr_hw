#include "acselerometer/server/duplicate_filter.hpp"

#include <iostream>

int main() {
    using namespace acselerometer;

    DuplicateFilter filter(0.00005f);

    const AccelData first{1000, 0.10000f, 9.80700f, 0.20000f};
    const AccelData duplicate{1001, 0.10001f, 9.80701f, 0.20001f};
    const AccelData distinct{1002, 0.10100f, 9.80700f, 0.20000f};

    if (filter.is_duplicate(first)) {
        std::cerr << "first packet must not be duplicate\n";
        return 1;
    }
    if (!filter.is_duplicate(duplicate)) {
        std::cerr << "near-identical packet must be duplicate\n";
        return 1;
    }
    if (filter.is_duplicate(distinct)) {
        std::cerr << "distinct packet must pass\n";
        return 1;
    }
    if (filter.total_received() != 3 || filter.total_dropped() != 1) {
        std::cerr << "counters are incorrect\n";
        return 1;
    }

    return 0;
}
