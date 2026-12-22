// Week 1: C++ cache performance model
// ------------------------------------
// A runnable starting point, not a finished simulator.
//
// What it does today:
//   * Generates a deterministic synthetic address trace with locality
//     (80% of accesses to a 64 KiB working set, 20% streaming).
//   * Sweeps cache size (16 KiB .. 1 MiB) and associativity (1-way, 4-way).
//   * Models set-associative placement with LRU replacement.
//   * Reports hit rate, miss rate, compulsory misses, AMAT, and the
//     memory-bandwidth demand created by misses.
//
// Your job (see README.md): explain the knee of the curve, then extend
// the model at the TODO markers.
//
// Build & run:
//   make run
// or:
//   g++ -std=c++17 -O2 -Wall -Wextra -o cache_model main.cpp && ./cache_model

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <unordered_set>
#include <vector>

namespace {

// ---------------------------------------------------------------------------
// Model parameters. Change these and re-run: that *is* performance modelling.
// ---------------------------------------------------------------------------
struct Params {
    std::size_t num_accesses        = 200'000;
    std::size_t line_size_bytes     = 64;
    double      hit_time_cycles     = 1.0;
    double      miss_penalty_cycles = 100.0;  // extra cycles on a miss
    double      frequency_hz        = 3.0e9;

    // Synthetic workload shape.
    std::size_t working_set_bytes   = 1024 * 1024;
    double      working_set_share   = 0.50;   // rest is streaming
    std::uint64_t seed              = 42;     // fixed => reproducible sweeps
};

struct CacheConfig {
    std::size_t size_bytes;
    std::size_t associativity;
};

struct Stats {
    std::size_t accesses = 0;
    std::size_t hits = 0;
    std::size_t misses = 0;
    std::size_t compulsory_misses = 0;  // first touch of a line, any cache

    double hit_rate() const {
        return accesses ? static_cast<double>(hits) / accesses : 0.0;
    }
    double miss_rate() const { return 1.0 - hit_rate(); }
};

// ---------------------------------------------------------------------------
// The cache itself.
// ---------------------------------------------------------------------------
class Cache {
  public:
    Cache(const CacheConfig& cfg, std::size_t line_size)
        : cfg_(cfg), line_size_(line_size) {
        if (cfg_.associativity == 0 || line_size_ == 0 ||
            cfg_.size_bytes < cfg_.associativity * line_size_) {
            throw std::invalid_argument("cache too small for its geometry");
        }
        num_sets_ = cfg_.size_bytes / (cfg_.associativity * line_size_);
        sets_.assign(num_sets_, std::vector<Line>(cfg_.associativity));
    }

    // Returns true on a hit. Updates LRU state either way.
    bool access(std::uint64_t address) {
        const std::uint64_t line_number = address / line_size_;
        const std::size_t set_index = line_number % num_sets_;
        const std::uint64_t tag = line_number / num_sets_;
        auto& set = sets_[set_index];
        ++tick_;

        for (auto& line : set) {
            if (line.valid && line.tag == tag) {
                line.last_used = tick_;  // LRU: a hit makes it youngest
                return true;
            }
        }

        // Miss: fill an invalid way first, otherwise evict the LRU way.
        Line* victim = &set.front();
        for (auto& line : set) {
            if (!line.valid) { victim = &line; break; }
            if (line.last_used < victim->last_used) victim = &line;
        }
        // TODO(week1): count evictions, and dirty evictions once you add
        // writes. Dirty writebacks are extra memory traffic your AMAT
        // and bandwidth numbers currently ignore.
        victim->valid = true;
        victim->tag = tag;
        victim->last_used = tick_;
        return false;
    }

  private:
    struct Line {
        bool valid = false;
        std::uint64_t tag = 0;
        std::uint64_t last_used = 0;
    };

    CacheConfig cfg_;
    std::size_t line_size_;
    std::size_t num_sets_ = 0;
    std::uint64_t tick_ = 0;
    std::vector<std::vector<Line>> sets_;
};

// ---------------------------------------------------------------------------
// Workload: synthetic trace with locality.
// TODO(week1): add a trace-file reader (one hex address per line) so you
// can replay a real workload instead of this synthetic one.
// ---------------------------------------------------------------------------
std::vector<std::uint64_t> make_trace(const Params& p) {
    std::mt19937_64 rng(p.seed);
    std::uniform_real_distribution<double> coin(0.0, 1.0);
    std::uniform_int_distribution<std::uint64_t> in_working_set(
        0, p.working_set_bytes - 1);

    std::vector<std::uint64_t> trace;
    trace.reserve(p.num_accesses);

    std::uint64_t stream_address = 16ull * 1024 * 1024;  // far from WS
    for (std::size_t i = 0; i < p.num_accesses; ++i) {
        if (coin(rng) < p.working_set_share) {
            // Word-aligned access inside the hot working set.
            trace.push_back(in_working_set(rng) & ~std::uint64_t{7});
        } else {
            // Streaming: sequential, rarely reused.
            trace.push_back(stream_address);
            stream_address += 8;
        }
    }
    return trace;
}

Stats run_one(const CacheConfig& cfg, const Params& p,
              const std::vector<std::uint64_t>& trace) {
    Cache cache(cfg, p.line_size_bytes);
    Stats stats;
    std::unordered_set<std::uint64_t> seen_lines;

    for (std::uint64_t address : trace) {
        ++stats.accesses;
        const std::uint64_t line_number = address / p.line_size_bytes;
        if (seen_lines.insert(line_number).second) {
            ++stats.compulsory_misses;
        }
        if (cache.access(address)) {
            ++stats.hits;
        } else {
            ++stats.misses;
        }
    }
    return stats;
}

}  // namespace

int main() {
    const Params p;
    const auto trace = make_trace(p);
    std::cout << "Trace: " << p.num_accesses << " accesses, "
              << (p.working_set_share * 100) << "% to a "
              << (p.working_set_bytes / 1024) << " KiB working set, "
              << "rest streaming. Line = " << p.line_size_bytes << " B, "
              << "hit = " << p.hit_time_cycles << " cy, "
              << "miss penalty = " << p.miss_penalty_cycles << " cy, "
              << "f = " << (p.frequency_hz / 1e9) << " GHz\n\n";

    std::cout << std::setw(10) << "cache KiB"
              << std::setw(8)  << "assoc"
              << std::setw(11) << "hit %"
              << std::setw(11) << "miss %"
              << std::setw(12) << "compulsory"
              << std::setw(10) << "AMAT cy"
              << std::setw(16) << "miss BW GB/s"
              << "\n";

    for (std::size_t assoc : {std::size_t{1}, std::size_t{2}, std::size_t{4}, std::size_t{8}}) {
        for (std::size_t size_kib : {16, 32, 64, 128, 256, 512, 1024}) {
            const CacheConfig cfg{size_kib * 1024, assoc};
            const Stats s = run_one(cfg, p, trace);

            // AMAT = hit time + miss rate x miss penalty.
            const double amat = p.hit_time_cycles + s.miss_rate() * p.miss_penalty_cycles;

            // Bandwidth demand from misses, assuming accesses issue
            // back-to-back at AMAT cycles each. This is a demand
            // estimate, not a promise the memory system can supply it.
            // Sanity-check it against Little's Law (see starter pack).
            const double seconds = static_cast<double>(s.accesses) * amat / p.frequency_hz;
            const double miss_bw_gbs = static_cast<double>(s.misses) * p.line_size_bytes / seconds / 1e9;

            std::cout << std::setw(10) << size_kib
                      << std::setw(8)  << assoc
                      << std::setw(11) << std::fixed << std::setprecision(2)
                      << s.hit_rate() * 100
                      << std::setw(11) << s.miss_rate() * 100
                      << std::setw(12) << s.compulsory_misses
                      << std::setw(10) << amat
                      << std::setw(16) << miss_bw_gbs
                      << "\n";
        }
        std::cout << "\n";
    }

    std::cout << "Now the modelling part:\n"
              << "  1. Where is the knee of the hit-rate curve, and why there?\n"
              << "  2. Why does 4-way help (or not) at the same size?\n"
              << "  3. Finish this sentence: \"Beyond ___ KiB, cache size stops\n"
              << "     mattering for this workload because ___.\"\n\n"
              << "Day 2 questions (predict first, no running):\n"
              << "  1. Working set 64 KiB -> 256 KiB: where does the knee move?\n"
              << "  2. Does 4-way still lose at exactly 256 KiB?\n"
              << "  3. Working-set share 0.80 -> 0.50: what happens to the\n"
              << "     streaming contribution?\n"
              << "  4. At 1 MiB, what is the hit-rate ceiling?\n"
              << "     Streaming steps 8 B through 64 B lines: account for reuse\n"
              << "     within each line; is 50% really the ceiling?\n";
    return 0;
}
