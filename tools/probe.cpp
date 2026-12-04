#define DIRECTINPUT_VERSION 0x0700
#include <windows.h>
#include <dinput.h>
#include <xinput.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

struct Target {
    DWORD productId = 0x550124c6;
    GUID guid{};
    unsigned count{};
};

BOOL CALLBACK selectTarget(const DIDEVICEINSTANCEA* device, void* context) {
    auto& target = *static_cast<Target*>(context);
    std::printf("product=%s product_id=%08lx\n", device->tszProductName, device->guidProduct.Data1);
    if (device->guidProduct.Data1 == target.productId) {
        target.guid = device->guidInstance;
        ++target.count;
    }
    return DIENUM_CONTINUE;
}

bool checked(const char* operation, HRESULT result) {
    if (SUCCEEDED(result)) return true;
    std::fprintf(stderr, "%s failed: %08lx\n", operation, result);
    return false;
}


#ifdef EFZ_LOADER_CHECK
HMODULE loadManager() {
    wchar_t path[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return nullptr;
    auto* slash = std::wcsrchr(path, L'\\');
    if (!slash) return nullptr;
    slash[1] = 0;
    if (wcscat_s(path, L"dinput.dll")) return nullptr;
    return LoadLibraryW(path);
}

bool checkReads(IDirectInputDevice7A* pad) {
    LARGE_INTEGER start, end, frequency;
    QueryPerformanceFrequency(&frequency);
    constexpr unsigned reads = 20000;
    DIJOYSTATE state{};
    for (unsigned batch=0; batch<7; ++batch) {
        QueryPerformanceCounter(&start);
        for (unsigned i=0; i<reads; ++i) {
            if (!checked("GetDeviceState", pad->GetDeviceState(sizeof(state), &state))) return false;
        }
        QueryPerformanceCounter(&end);
        std::printf("reads=%u ns/read=%.2f\n", reads, (end.QuadPart-start.QuadPart)*1e9/frequency.QuadPart/reads);
    }
    const HRESULT badSize = pad->GetDeviceState(sizeof(state)-1, &state);
    if (!checked("Unacquire", pad->Unacquire())) return false;
    const HRESULT inactive = pad->GetDeviceState(sizeof(state), &state);
    std::printf("invalid_size=%08lx unacquired=%08lx\n", badSize, inactive);
    return FAILED(badSize) && FAILED(inactive);
}
#endif

int main(int argc, char** argv) {
    // A diagnostic run samples independently of EFZ, for a bounded time.
    int seconds = argc >= 2 ? std::atoi(argv[1]) : 120;
#ifndef EFZ_LOADER_CHECK
    if (argc > 3 || seconds < 1 || seconds > 600) return 2;
#endif
    setvbuf(stdout, nullptr, _IONBF, 0);
#ifdef EFZ_LOADER_CHECK
    if (argc < 2 || argc > 3 || (std::strcmp(argv[1], "0") && std::strcmp(argv[1], "1"))) return 2;
    bool enabled = argv[1][0] == '1';
    auto systemDI = loadManager();
#else
    auto systemDI = LoadLibraryExW(L"dinput.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
#endif
    if (!systemDI) return 3;
    auto create = reinterpret_cast<decltype(&DirectInputCreateEx)>(GetProcAddress(systemDI, "DirectInputCreateEx"));
    IDirectInput7A* di = nullptr;
    if (!create || !checked("DirectInputCreateEx", create(GetModuleHandleW(nullptr), 0x700, IID_IDirectInput7A, reinterpret_cast<void**>(&di), nullptr))) return 3;
    Target target;
    if (argc == 3) {
        char* end = nullptr;
        target.productId = std::strtoul(argv[2], &end, 16);
        if (end == argv[2] || *end) return 2;
    }
    if (!checked("EnumDevices", di->EnumDevices(DIDEVTYPE_JOYSTICK, selectTarget, &target, DIEDFL_ATTACHEDONLY)) || target.count != 1) return 4;
    IDirectInputDevice7A* pad = nullptr;
    if (!checked("CreateDeviceEx", di->CreateDeviceEx(target.guid, IID_IDirectInputDevice7A, reinterpret_cast<void**>(&pad), nullptr))) return 5;
    HWND window = CreateWindowExW(0, L"STATIC", L"EfzInputProbe", WS_POPUP, 0,0,1,1, nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    if (!window || !checked("SetDataFormat", pad->SetDataFormat(&c_dfDIJoystick)) ||
        !checked("SetCooperativeLevel", pad->SetCooperativeLevel(window, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE))) return 6;
    DIPROPRANGE range{{sizeof(range),sizeof(DIPROPHEADER),DIJOFS_X,DIPH_BYOFFSET},-1000,1000};
    auto xhr = pad->SetProperty(DIPROP_RANGE, &range.diph);
    range.diph.dwObj = DIJOFS_Y;
    auto yhr = pad->SetProperty(DIPROP_RANGE, &range.diph);
    std::printf("SetProperty range [-1000,1000] X=%08lx Y=%08lx\n",xhr,yhr);
#ifdef EFZ_LOADER_CHECK
    const auto expected = enabled ? DI_OK : DIERR_OBJECTNOTFOUND;
    if (xhr != expected || yhr != expected) return 9;
    // A different range on the absent Y axis must still return the driver error.
    range.lMax = 777;
    if (pad->SetProperty(DIPROP_RANGE, &range.diph) != DIERR_OBJECTNOTFOUND) return 10;
#endif
    if (!checked("Acquire", pad->Acquire())) return 6;
    DIDEVCAPS caps{sizeof(caps)};
    if (!checked("GetCapabilities",pad->GetCapabilities(&caps))) return 6;
    std::printf("DI7 caps axes=%lu pov=%lu buttons=%lu\n",caps.dwAxes,caps.dwPOVs,caps.dwButtons);
#ifdef EFZ_LOADER_CHECK
    const bool passed = checkReads(pad);
    pad->Release();
    di->Release();
    DestroyWindow(window);
    return passed ? 0 : 11;
#else
    DIJOYSTATE previous{};
    XINPUT_STATE previousX[XUSER_MAX_COUNT]{};
    bool wasConnected[XUSER_MAX_COUNT]{};
    bool first = true;
    auto start = GetTickCount64();
    while (GetTickCount64() - start < static_cast<ULONGLONG>(seconds) * 1000) {
        auto t = GetTickCount64() - start;
        DIJOYSTATE state{};
        if (!checked("Poll",pad->Poll()) || !checked("GetDeviceState",pad->GetDeviceState(sizeof(state),&state))) return 7;
        if (first || std::memcmp(&state,&previous,sizeof(state))) {
            DWORD mask = 0;
            for (unsigned i=0; i<32; ++i) if (state.rgbButtons[i] & 0x80) mask |= 1ul << i;
            std::printf("%llu DI x=%ld y=%ld z=%ld rx=%ld ry=%ld rz=%ld pov=%lu buttons=%08lx\n",t,state.lX,state.lY,state.lZ,state.lRx,state.lRy,state.lRz,state.rgdwPOV[0],mask);
            previous = state;
        }
        for (DWORD slot=0; slot<XUSER_MAX_COUNT; ++slot) {
            XINPUT_STATE xs{};
            auto result = XInputGetState(slot,&xs);
            if (result != ERROR_SUCCESS && result != ERROR_DEVICE_NOT_CONNECTED) return 8;
            bool connected = result == ERROR_SUCCESS;
            if (first || connected != wasConnected[slot] || (connected && std::memcmp(&xs.Gamepad,&previousX[slot].Gamepad,sizeof(xs.Gamepad)))) {
                const auto& x = xs.Gamepad;
                std::printf("%llu XI slot=%lu connected=%d mask=%04x lt=%u rt=%u lx=%d ly=%d rx=%d ry=%d\n",t,slot,connected,x.wButtons,x.bLeftTrigger,x.bRightTrigger,x.sThumbLX,x.sThumbLY,x.sThumbRX,x.sThumbRY);
            }
            previousX[slot] = xs;
            wasConnected[slot] = connected;
        }
        first = false;
        Sleep(8);
    }
    pad->Unacquire();
    pad->Release();
    di->Release();
    DestroyWindow(window);
    FreeLibrary(systemDI);
    return 0;
#endif
}
