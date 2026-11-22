#include <cstddef>
#include <cstdint>
#include <chrono>
#include <iostream>

uint64_t DoCalcDouble(uint64_t elapsed, uint64_t maxTimeOut, uint64_t nextTimeout);
uint64_t DoCalcFloat(uint64_t elapsed, uint64_t maxTimeOut, uint64_t nextTimeout);
uint32_t DoCalcDoubleU32(uint32_t elapsed, uint32_t maxTimeOut, uint32_t nextTimeout);
uint32_t DoCalcFloatU32(uint32_t elapsed, uint32_t maxTimeOut, uint32_t nextTimeout);
uint64_t DoCalcFloatZeroXmms(uint64_t elapsed, uint64_t maxTimeOut, uint64_t nextTimeout);


template<class F>
__attribute__((noinline)) void DoIter(const F& f, const char name[]) {
    auto actionsStarted = std::chrono::high_resolution_clock::now();

    for(size_t i = 0; i != size_t(1e8); ++i) {
        // asm volatile(
        // "xorps %%xmm0, %%xmm0\n\t"
        // "xorps %%xmm1, %%xmm1"
        // ::: "xmm0", "xmm1");
        f(1e6, 10e6, 30e6);
    }
    auto actionsFinished = std::chrono::high_resolution_clock::now();
    std::cout << "done for " << name << " ; m-ticks: " << (actionsFinished - actionsStarted).count() / 1e6 << std::endl;
}
template<class F>
__attribute__((noinline)) void DoIterV2(const F& f, const char name[]) {
    auto actionsStarted = std::chrono::high_resolution_clock::now();

    for(size_t i = 0; i != size_t(1e8); ++i) {
        asm volatile(
        "xorps %%xmm0, %%xmm0\n\t"
        "xorps %%xmm1, %%xmm1"
        ::: "xmm0", "xmm1");
        f(1e6, 10e6, 30e6);
    }
    auto actionsFinished = std::chrono::high_resolution_clock::now();
    std::cout << "done I2 for " << name << " ; m-ticks: " << (actionsFinished - actionsStarted).count() / 1e6 << std::endl;
}
template<class F>
__attribute__((noinline)) void DoIterV3(const F& f, const char name[]) {
    auto actionsStarted = std::chrono::high_resolution_clock::now();

    for(size_t i = 0; i != size_t(1e8); ++i) {
        asm volatile(".rept 512\n\tnop\n\t.endr");
        f(1e6, 10e6, 30e6);
    }
    auto actionsFinished = std::chrono::high_resolution_clock::now();
    std::cout << "done I3 for " << name << " ; m-ticks: " << (actionsFinished - actionsStarted).count() / 1e6 << std::endl;
}

int main() {
    DoIter(DoCalcDouble, "DoCalcDouble1");
    DoIter(DoCalcFloat, "DoCalcFloat1");
    DoIterV3(DoCalcDouble, "DoCalcDouble1");
    DoIterV3(DoCalcFloat, "DoCalcFloat1");
    // DoIter(DoCalcFloatZeroXmms, "DoCalcFloatZeroXmms1");
    // DoIter(DoCalcDoubleU32, "DoCalcDouble_U32");
    // DoIter(DoCalcFloatU32, "DoCalcFloat1_U32");
    // DoIterV2(DoCalcDoubleU32, "DoCalcDouble_U32");
    // DoIterV2(DoCalcFloatU32, "DoCalcFloat1_U32");
    // DoIterV2(DoCalcDouble, "DoCalcDouble2");
    // DoIterV2(DoCalcFloat, "DoCalcFloat2");
    // DoIterV2(DoCalcFloatZeroXmms, "DoCalcFloatZeroXmms2");
    // DoIter(DoCalcDouble, "DoCalcDouble3");
    // DoIter(DoCalcFloat, "DoCalcFloat3");
    // DoIter(DoCalcFloatZeroXmms, "DoCalcFloatZeroXmms3");

    return 0;
}
