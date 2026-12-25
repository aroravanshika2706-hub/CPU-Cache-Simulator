#include "../src/cache.hpp"
#include <iostream>
#include <stdexcept>

static int failures = 0;
#define CHECK(x) do { if (!(x)) { ++failures; \
    std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; } } while (0)

int main() {
    {   // direct-mapped conflict: 4 sets x 16 bytes
        Cache c({64, 16, 1});
        CHECK(!c.access(0x00, false));
        CHECK(c.access(0x04, false));
        CHECK(!c.access(0x40, false));
        CHECK(!c.access(0x00, false));
        CHECK(c.stats().evictions == 2);
    }
    {   // 2-way removes that conflict
        Cache c({128, 16, 2});
        c.access(0x00, false);
        c.access(0x40, false);
        CHECK(c.access(0x00, false));
    }
    for (auto policy : {Replacement::LRU, Replacement::FIFO}) {
        Cache c({32, 16, 2, policy});  // one set, two ways
        c.access(0x00, false);
        c.access(0x10, false);
        c.access(0x00, false);  // refreshes 0x00 under LRU only
        c.access(0x20, false);  // evicts 0x10 (LRU) or 0x00 (FIFO)
        CHECK(c.access(0x00, false) == (policy == Replacement::LRU));
    }
    {   // write-back writes memory only when a dirty block is evicted
        Cache c({16, 16, 1});
        c.access(0x00, true);
        c.access(0x00, true);
        CHECK(c.stats().memWrites == 0);
        CHECK(c.dirtyBlocks() == 1);
        c.access(0x10, false);
        CHECK(c.stats().memWrites == 1);
        CHECK(c.dirtyBlocks() == 0);
    }
    {   // write-through, no-write-allocate
        Cache c({16, 16, 1, Replacement::LRU, WritePolicy::WriteThrough});
        c.access(0x00, true);
        CHECK(!c.access(0x00, false));
        c.access(0x00, true);
        CHECK(c.stats().memWrites == 2);
        CHECK(c.dirtyBlocks() == 0);
    }
    {   // invalid configuration is rejected
        bool threw = false;
        try { Cache c({100, 16, 1}); } catch (const std::invalid_argument&) { threw = true; }
        CHECK(threw);
    }
    std::cout << (failures ? "Tests failed\n" : "All tests passed\n");
    return failures != 0;
}
