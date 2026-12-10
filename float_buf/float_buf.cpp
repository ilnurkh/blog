#include <charconv>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <ios>
#include <iostream>
#include <mutex>
#include <string_view>
#include <strstream>
#include <limits>
#include <string>
#include <chrono>
#include <thread>

using namespace std;


union FBits {
    float    fl;
    uint32_t bits;
};

void doDump(FBits x, std::string n) {
    std::cout << "name: " << n << std::endl;

    std::cout << std::to_string(x.fl) << " len=" << std::to_string(x.fl).length() << std::endl;
    std::strstream tmp;
    tmp << x.fl;
    std::cout << x.fl << " len=" << tmp.pcount() << std::endl;

    char buf[1024];
    snprintf(buf, 1024, "%f", x.fl);
    std::cout << std::string_view(buf) << " (sprintf) len=" << std::string_view(buf).length() << std::endl;

    std::cout << x.bits << std::endl;
    std::cout << std::hex << x.bits << std::dec << std::endl;
    std::cout << std::endl;
}

uint32_t CalcDecLen(FBits x) {
    return std::to_string(x.fl).length();
}
uint32_t CalcAutoLen(FBits x) {
    std::strstream tmp;
    tmp << x.fl;
    return tmp.pcount();
}
uint32_t CalcSprintfLen(FBits x) {
    char buf[1024];
    snprintf(buf, 1024, "%f", x.fl);
    return std::string_view(buf).length();
}

struct TBestState {
    uint32_t BestValue = 0;
    uint32_t BestN = 1;

    void MergeFrom(const TBestState& b) {
        if (b.BestValue > BestValue) {
            *this = b;
        }
        if (b.BestValue == BestValue && b.BestN < BestN) {
            *this = b;
        }
    }
};

template<class Func>
void DoBrutForceThreaded(Func f, size_t threads, std::string name, uint32_t limit) {
    std::deque<std::thread> treads;

    std::mutex lock;
    TBestState result;
    const auto start = std::chrono::system_clock::now();
    for(size_t t = 0; t < threads; ++ t) {
        treads.emplace_back([&, t]() {
            TBestState localResult;
            for(uint64_t n = 1 + t; n <= limit; n += threads) {
                const auto i = static_cast<uint32_t>(n);
                if (i % 20'000'000 == 0) {
                    auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - start);
                    std::cout << "now at " << i / 1e9 << " after " <<  milliseconds << std::endl;
                    doDump({.bits = localResult.BestN}, "current " + name);
                }
                localResult.MergeFrom(TBestState{
                    .BestValue = f({.bits = i}),
                    .BestN = i,
                });
            }

            {
                auto g = std::lock_guard(lock);
                result.MergeFrom(localResult);
            }
        });
    }
    for(auto& t : treads) {
        t.join();
    }
    auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - start);

    doDump({.bits = result.BestN}, name);
    std::cout << "done " << name << " in" <<  milliseconds << std::endl << std::endl;
}

template<class Func>
void DoBrutForce(Func f, std::string name, uint32_t limit) {
    const auto start = std::chrono::system_clock::now();
    uint32_t best = 0;
    size_t bestN = 1;
    for(uint64_t n = 1; n <= limit; ++n) {
        const auto i = static_cast<uint32_t>(n);
        if (i % 20'000'000 == 0) {
            auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - start);
            std::cout << "now at " << i / 1e9 << " after " <<  milliseconds << std::endl;
            doDump({.bits = best}, "current " + name);
        }
        size_t curLen = f({.bits = i});
        if (curLen > bestN) {
            best = i;
            bestN = curLen;
        }
    }
    auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - start);
    std::cout << "done in " <<  milliseconds << std::endl;
    doDump({.bits = best}, name);
    std::cout << "finished " << name << std::endl<< std::endl;
}

int main(int argc, char** argv) {
    const std::string_view filter = argc > 1 ? argv[1] : "";
    uint32_t limit = std::numeric_limits<uint32_t>::max();
    if (argc > 2) {
        const std::string_view arg = argv[2];
        const auto end = arg.data() + arg.size();
        const auto [ptr, err] = std::from_chars(arg.data(), end, limit);
        if (argc > 3 || err != std::errc{} || ptr != end || limit == 0) {
            std::cerr << "Usage: " << argv[0] << " [substring [max_bits: 1..4294967295]]\n";
            return 1;
        }
    }
    doDump({.fl = std::numeric_limits<float>::max()}, "nl_max");

    struct Benchmark {
        std::string_view name;
        uint32_t (*func)(FBits);
        size_t threads;
    };
    const Benchmark benchmarks[] = {
        {"CalcSprintfLen/threaded-6", CalcSprintfLen, 6},
        {"CalcDecLen/threaded-6", CalcDecLen, 6},
        {"CalcAutoLen/threaded-6", CalcAutoLen, 6},
        {"CalcAutoLen/serial", CalcAutoLen, 1},
    };
    bool matched = false;
    for (const auto& bench : benchmarks) {
        if (!filter.empty() && !bench.name.contains(filter)) continue;
        matched = true;
        std::cout << "starting " << bench.name << std::endl;
        if (bench.threads == 1) {
            DoBrutForce(bench.func, std::string(bench.name), limit);
        } else {
            DoBrutForceThreaded(bench.func, bench.threads, std::string(bench.name), limit);
        }
    }
    if (!matched) {
        std::cerr << "No benchmark matches: " << filter << '\n';
        return 1;
    }


    doDump({.fl = std::numeric_limits<float>::max()}, "nl_max");
    doDump({.fl = std::numeric_limits<float>::min()}, "nl_min");
    doDump({.fl = std::numeric_limits<float>::lowest()}, "nl_lowest");
    doDump({.fl = std::numeric_limits<float>::denorm_min()}, "dn_min");
    // f.fl = std::numeric_limits<float>::max();
    // f.fl = std::numeric_limits<float>::min();
    // f.fl = std::numeric_limits<float>::lowest();
    // f.bits |= 1 << 31;
    // f.bits |= 0xFE << 23;
    // f.bits |= ( 0x7FFFFF );
    // std::cout << f.bits << std::endl;
    // std::cout << std::hex << f.bits << std::endl;
    // std::cout << f.fl << std::endl;
    return 0;
}
