#include "cache.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

static const char* USAGE =
    "usage: cachesim <trace> [--size BYTES] [--block BYTES] [--ways N]\n"
    "                [--policy lru|fifo] [--write back|through] [--csv]\n";

static std::uint64_t number(const std::string& s, int base = 10) {
    std::size_t used = 0;
    if (s.empty() || s[0] == '-') throw std::invalid_argument("bad number: " + s);
    std::uint64_t value = 0;
    try { value = std::stoull(s, &used, base); }
    catch (const std::exception&) { throw std::invalid_argument("bad number: " + s); }
    if (used != s.size()) throw std::invalid_argument("bad number: " + s);
    return value;
}

int main(int argc, char** argv) {
    try {
        if (argc < 2) { std::cerr << USAGE; return 1; }
        Config config;
        bool csv = false;
        for (int i = 2; i < argc; ++i) {
            const std::string flag = argv[i];
            if (flag == "--csv") { csv = true; continue; }
            if (i + 1 >= argc) throw std::invalid_argument("missing value for " + flag);
            const std::string value = argv[++i];
            if (flag == "--size") config.cacheSize = number(value);
            else if (flag == "--block") config.blockSize = number(value);
            else if (flag == "--ways") config.ways = number(value);
            else if (flag == "--policy" && (value == "lru" || value == "fifo"))
                config.replacement = value == "lru" ? Replacement::LRU : Replacement::FIFO;
            else if (flag == "--write" && (value == "back" || value == "through"))
                config.write = value == "back" ? WritePolicy::WriteBack : WritePolicy::WriteThrough;
            else throw std::invalid_argument("bad option: " + flag + " " + value);
        }

        Cache cache(config);
        std::ifstream file(argv[1]);
        if (!file) throw std::runtime_error("cannot open trace file");

        // Each line: R|W <hex address>. Lines starting with # are comments.
        std::string line;
        for (std::size_t n = 1; std::getline(file, line); ++n) {
            std::istringstream in(line);
            std::string op, address, extra;
            if (!(in >> op) || op[0] == '#') continue;
            if ((op != "R" && op != "W") || !(in >> address) || (in >> extra))
                throw std::runtime_error("bad trace line " + std::to_string(n));
            cache.access(number(address, 16), op == "W");
        }

        const Stats& s = cache.stats();
        if (csv) {
            std::cout << config.cacheSize << ',' << config.ways << ',' << s.hitRate() << '\n';
            return 0;
        }
        std::cout << "Sets:          " << cache.numSets()
                  << "\nAccesses:      " << s.accesses() << " (" << s.reads << " R, " << s.writes << " W)"
                  << "\nHits:          " << s.hits
                  << "\nMisses:        " << s.misses
                  << "\nEvictions:     " << s.evictions
                  << "\nHit rate:      " << std::fixed << std::setprecision(2) << s.hitRate() * 100 << "%"
                  << "\nMemory reads:  " << s.memReads
                  << "\nMemory writes: " << s.memWrites
                  << "\nDirty at end:  " << cache.dirtyBlocks() << '\n';
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
