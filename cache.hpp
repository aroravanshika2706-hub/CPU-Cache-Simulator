#pragma once
#include <cstdint>
#include <vector>

enum class Replacement { LRU, FIFO };
enum class WritePolicy { WriteBack, WriteThrough };

struct Config {
    std::uint64_t cacheSize = 32768;  // bytes
    std::uint64_t blockSize = 64;     // bytes
    std::uint64_t ways = 4;
    Replacement replacement = Replacement::LRU;
    WritePolicy write = WritePolicy::WriteBack;
};

struct Stats {
    std::uint64_t reads = 0, writes = 0, hits = 0, misses = 0;
    std::uint64_t evictions = 0, memReads = 0, memWrites = 0;
    std::uint64_t accesses() const { return reads + writes; }
    double hitRate() const {
        return accesses() ? static_cast<double>(hits) / accesses() : 0.0;
    }
};

// Write-back uses write-allocate; write-through uses no-write-allocate.
class Cache {
public:
    explicit Cache(const Config& config);  // throws std::invalid_argument
    bool access(std::uint64_t address, bool isWrite);  // true on a hit
    const Stats& stats() const { return stats_; }
    std::uint64_t numSets() const { return sets_.size(); }
    std::uint64_t dirtyBlocks() const;

private:
    struct Line {
        bool valid = false, dirty = false;
        std::uint64_t tag = 0;
        std::uint64_t stamp = 0;  // LRU: last use, FIFO: load time
    };
    Config config_;
    Stats stats_;
    std::vector<std::vector<Line>> sets_;
    std::uint64_t clock_ = 0;
};
