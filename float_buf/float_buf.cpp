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
    std::cout << x.fl << " len=" << std::string_view(tmp.str()).length() << std::endl;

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
    return std::string_view(tmp.str()).length();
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
void DoBrutForceThreaded(Func f, size_t threads, std::string name) {
    std::deque<std::thread> treads;

    std::mutex lock;
    TBestState result;
    const auto start = std::chrono::system_clock::now();
    for(size_t t = 0; t < threads; ++ t) {
        treads.emplace_back([&, t]() {
            TBestState localResult;
            localResult.BestN = threads + t;

            for(uint32_t i = localResult.BestN; i >= threads ; i += threads) {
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


    doDump({.bits = result.BestN}, name);
}

template<class Func>
void DoBrutForce(Func f, std::string name) {
    const auto start = std::chrono::system_clock::now();
    uint32_t best = 0;
    size_t bestN = 1;
    for(uint32_t i = 1; i  != 0 ; ++i) {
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
    doDump({.bits = best}, name);
}

int main() {
    doDump({.fl = std::numeric_limits<float>::max()}, "nl_max");

    DoBrutForceThreaded(CalcSprintfLen, 6, "max auto len threaded-6");
    DoBrutForceThreaded(CalcDecLen, 6, "max dec len threaded");
    DoBrutForceThreaded(CalcAutoLen, 6, "max auto len threaded-6");
    // DoBrutForce(CalcSprintfLen, "max auto len");
    DoBrutForce(CalcAutoLen, "max auto len");
    // DoBrutForce(CalcDecLen, "max dec len");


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
