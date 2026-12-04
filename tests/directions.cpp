#include "../src/input.h"
#include <array>
#include <cstdio>
#include <cstring>

struct Sample { DWORD pov; LONG x, y; };
constexpr Sample cases[] = {
    {0,0,-1000}, {4500,1000,-1000}, {9000,1000,0}, {13500,1000,1000},
    {18000,0,1000}, {22500,-1000,1000}, {27000,-1000,0}, {31500,-1000,-1000},
    {0xffffffff,0,0}, {65535,0,0}, {17,0,0}
};

int main() {
    for (const Sample& c : cases) {
        DIJOYSTATE state;
        std::memset(&state,0xa5,sizeof(state));
        state.rgdwPOV[0] = c.pov;
        DIJOYSTATE expected = state;
        expected.lX = c.x;
        expected.lY = c.y;
        convertDirection(state);
        if (std::memcmp(&expected,&state,sizeof(state))) return 1;
    }
    constexpr int iterations = 2000000;
    LARGE_INTEGER frequency, begin, end;
    QueryPerformanceFrequency(&frequency);
    DIJOYSTATE state{};
    long long checksum = 0;
    std::printf("11 full-state cases passed. Batched conversion + input selection + checksum, ns/call:\n");
    for (int run=0; run<9; ++run) {
        QueryPerformanceCounter(&begin);
        for (int i=0; i<iterations; ++i) {
            state.rgdwPOV[0] = cases[i % std::size(cases)].pov;
            convertDirection(state);
            checksum += state.lX + state.lY;
        }
        QueryPerformanceCounter(&end);
        std::printf("%.3f\n", (end.QuadPart-begin.QuadPart)*1.e9/frequency.QuadPart/iterations);
    }
    std::printf("checksum=%lld\n",checksum);
    return 0;
}
