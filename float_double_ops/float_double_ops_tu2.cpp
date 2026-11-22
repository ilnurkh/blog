#include <cstdint>
uint64_t DoCalcDouble(uint64_t elapsed, uint64_t maxTimeOut, uint64_t nextTimeout) {
    const double normCoeff = 1.0 + 20.0 * ((double)elapsed / (double)maxTimeOut);
    return nextTimeout * normCoeff;
}

uint64_t DoCalcFloat(uint64_t elapsed, uint64_t maxTimeOut, uint64_t nextTimeout) {
    const float normCoeff = 1.0f + 20.0f * ((float)elapsed / (float)maxTimeOut);
    return nextTimeout * normCoeff;
}
uint32_t DoCalcDoubleU32(uint32_t elapsed, uint32_t maxTimeOut, uint32_t nextTimeout) {
    const double normCoeff = 1.0 + 20.0 * ((double)elapsed / (double)maxTimeOut);
    return nextTimeout * normCoeff;
}

uint32_t DoCalcFloatU32(uint32_t elapsed, uint32_t maxTimeOut, uint32_t nextTimeout) {
    const float normCoeff = 1.0f + 20.0f * ((float)elapsed / (float)maxTimeOut);
    return nextTimeout * normCoeff;
}
uint64_t DoCalcFloatZeroXmms(uint64_t elapsed, uint64_t maxTimeOut, uint64_t nextTimeout) {
    asm volatile(
    "xorps %%xmm0, %%xmm0\n\t"
    "xorps %%xmm1, %%xmm1"
    ::: "xmm0", "xmm1");
    const float normCoeff = 1.0f + 20.0f * ((float)elapsed / (float)maxTimeOut);
    return nextTimeout * normCoeff;
}
