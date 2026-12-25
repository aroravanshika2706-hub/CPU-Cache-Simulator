# Cache Simulator

A trace-driven, single-level CPU cache simulator in C++17.

## Features
- Configurable cache size, block size and associativity
- LRU and FIFO replacement
- Write-back (write-allocate) and write-through (no-write-allocate)
- Hit, miss, eviction and memory traffic counts

## Build and run (Linux, macOS or WSL)
    make
    make test
    make traces     # needs Python 3
    ./cachesim traces/row.trace --size 8192

Options: `--size BYTES --block BYTES --ways N --policy lru|fifo --write back|through --csv`

Defaults: 32768 bytes, 64-byte blocks, 4 ways, LRU, write-back.

## Trace format
One access per line: `R` or `W`, then a hex address. Lines starting with `#` are ignored.

## Experiment: traversal order
Reading a 256x256 `int` matrix (8 KiB cache, 64-byte blocks, 4-way, LRU):

| Traversal | Hit rate | Misses |
|-----------|----------|--------|
| Row-wise | 93.75% | 4096 |
| Column-wise | 0.00% | 65536 |

Row-wise access reuses each 64-byte block for 16 integers. Column-wise access
jumps 1 KiB each time, so blocks are evicted before they are reused.

## Sweep cache sizes (CSV output: size, ways, hit rate)
    for s in 4096 8192 16384 32768 65536 131072 262144; do
      ./cachesim traces/column.trace --size $s --csv
    done

Column-wise stays at 0% up to 128 KiB because the 1 KiB stride uses only a few sets (conflict misses). At 256 KiB the blocks of a column fit and the hit rate rises.

## Limitations
Each trace line touches one block. No timing model, multi-level cache or coherence.
