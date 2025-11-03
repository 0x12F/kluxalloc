#include "klux/allocator_stats.h"
#include <algorithm>
#include <fstream>

namespace klux {

void AllocationStats::recordAllocation(size_t size) {
    totalAllocated += size;
    currentUsage += size;
    allocationCount++;
    peakUsage = std::max(peakUsage, currentUsage);
}

void AllocationStats::recordDeallocation(size_t size) {
    currentUsage -= size;
    deallocationCount++;
}

void AllocationStats::recordReset() {
    currentUsage = 0;
    resetCount++;
}

double AllocationStats::getFragmentationRatio() const {
    if (totalAllocated == 0) return 0.0;
    return 1.0 - (static_cast<double>(currentUsage) / static_cast<double>(totalAllocated));
}

StatsTracker::StatsTracker() = default;
StatsTracker::~StatsTracker() = default;

void StatsTracker::onAllocate(size_t size) {
    stats_.recordAllocation(size);
}

void StatsTracker::onDeallocate(size_t size) {
    stats_.recordDeallocation(size);
}

void StatsTracker::onReset() {
    stats_.recordReset();
}

void StatsTracker::reset() {
    stats_ = AllocationStats{};
}

void StatsTracker::exportToCSV(const char* filename) const {
    std::ofstream file(filename);
    if (!file) return;

    file << "Metric,Value\n";
    file << "Total Allocated," << stats_.totalAllocated << "\n";
    file << "Peak Usage," << stats_.peakUsage << "\n";
    file << "Current Usage," << stats_.currentUsage << "\n";
    file << "Allocation Count," << stats_.allocationCount << "\n";
    file << "Deallocation Count," << stats_.deallocationCount << "\n";
    file << "Reset Count," << stats_.resetCount << "\n";
    file << "Fragmentation Ratio," << stats_.getFragmentationRatio() << "\n";
}

} // namespace klux

