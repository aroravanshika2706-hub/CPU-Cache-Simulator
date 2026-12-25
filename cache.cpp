#include "cache.hpp"
#include <stdexcept>

static bool isPowerOfTwo(std::uint64_t x) { return x && !(x & (x - 1)); }

Cache::Cache(const Config& c) : config_(c) {
    if (!isPowerOfTwo(c.blockSize))
        throw std::invalid_argument("block size must be a power of two");
    if (c.ways == 0 || c.cacheSize % c.blockSize != 0 ||
        (c.cacheSize / c.blockSize) % c.ways != 0)
        throw std::invalid_argument("cache size must be a multiple of block size x ways");
    const std::uint64_t sets = c.cacheSize / c.blockSize / c.ways;
    if (!isPowerOfTwo(sets))
        throw std::invalid_argument("number of sets must be a power of two");
    sets_.assign(sets, std::vector<Line>(c.ways));
}

bool Cache::access(std::uint64_t address, bool isWrite) {
    ++clock_;
    isWrite ? ++stats_.writes : ++stats_.reads;

    const std::uint64_t block = address / config_.blockSize;
    auto& set = sets_[block % sets_.size()];
    const std::uint64_t tag = block / sets_.size();
    const bool writeBack = config_.write == WritePolicy::WriteBack;

    if (isWrite && !writeBack) ++stats_.memWrites;

    for (auto& line : set) {
        if (line.valid && line.tag == tag) {
            ++stats_.hits;
            if (config_.replacement == Replacement::LRU) line.stamp = clock_;
            if (isWrite && writeBack) line.dirty = true;
            return true;
        }
    }

    ++stats_.misses;
    if (isWrite && !writeBack) return false;  // no-write-allocate

    // Use an empty line if there is one, else evict the oldest stamp.
    Line* victim = &set[0];
    for (auto& line : set) {
        if (!line.valid) { victim = &line; break; }
        if (line.stamp < victim->stamp) victim = &line;
    }
    if (victim->valid) {
        ++stats_.evictions;
        if (victim->dirty) ++stats_.memWrites;
    }
    ++stats_.memReads;
    *victim = Line{true, isWrite && writeBack, tag, clock_};
    return false;
}

std::uint64_t Cache::dirtyBlocks() const {
    std::uint64_t count = 0;
    for (const auto& set : sets_)
        for (const auto& line : set) count += line.valid && line.dirty;
    return count;
}
