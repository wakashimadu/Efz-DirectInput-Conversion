#include "input.h"
#include <atomic>
#include <new>

void convertDirection(DIJOYSTATE& state) noexcept {
    // Only the eight discrete angles observed on RAP VX-SA have a direction.
    LONG x = 0, y = 0;
    switch (state.rgdwPOV[0]) {
    case 0:     y = -1000; break;
    case 4500:  x = 1000; y = -1000; break;
    case 9000:  x = 1000; break;
    case 13500: x = 1000; y = 1000; break;
    case 18000: y = 1000; break;
    case 22500: x = -1000; y = 1000; break;
    case 27000: x = -1000; break;
    case 31500: x = -1000; y = -1000; break;
    }
    state.lX = x;
    state.lY = y;
}

namespace {
bool isHoriArcadeStick(const GUID& product) noexcept {
    // DirectInput's PIDVID GUID stores the PID above the VID in Data1.
    const GUID pidVid = {product.Data1, 0, 0, {0, 0, 0x50, 0x49, 0x44, 0x56, 0x49, 0x44}};
    if (product != pidVid) return false;
    // Xbox 360 arcade stick IDs from the Linux xpad device table. VID alone
    // matches unrelated products. The device's DirectInput layout is checked separately.
    switch (product.Data1) {
    case 0x000a0f0d: // DOA4 FightStick
    case 0x000d0f0d: // Fighting Stick EX2
    case 0x00160f0d: // Real Arcade Pro.EX
    case 0x001b0f0d: // Real Arcade Pro VX
    case 0xf5021bad: // Real Arcade Pro.VX SA
    case 0xf5031bad: // Fighting Stick VX
    case 0xf5041bad: // Real Arcade Pro.EX
    case 0xf5051bad: // Fighting Stick EX2B
    case 0xf5061bad: // Real Arcade Pro.EX Premium VLX
    case 0x550124c6: // Real Arcade Pro VX-SA
    case 0x550224c6: // Fighting Stick VX Alt
    case 0x550324c6: // Fighting Edge
    case 0x550624c6: // Soulcalibur V Stick
    case 0x550e24c6: // Real Arcade Pro V Kai 360
        return true;
    default:
        return false;
    }
}

bool gameJoystickFormat(const DIDATAFORMAT& format) {
    const auto& joy = c_dfDIJoystick;
    if (format.dwSize != sizeof(format) || format.dwObjSize != sizeof(DIOBJECTDATAFORMAT) ||
        format.dwFlags != DIDF_ABSAXIS || format.dwDataSize != sizeof(DIJOYSTATE) ||
        format.dwNumObjs != joy.dwNumObjs || !format.rgodf) return false;
    for (DWORD i = 0; i < joy.dwNumObjs; ++i) {
        const auto& a = format.rgodf[i];
        const auto& b = joy.rgodf[i];
        if (a.dwOfs != b.dwOfs || a.dwType != b.dwType || a.dwFlags != b.dwFlags ||
            bool(a.pguid) != bool(b.pguid) || (a.pguid && *a.pguid != *b.pguid)) return false;
    }
    return true;
}

class ArcadeStick final : public IDirectInputDevice7A {
    IDirectInputDevice7A* real_;
    LONG refs_ = 1;
    enum : unsigned { Format = 1, X = 2, Y = 4 };
    std::atomic<unsigned> configuration_{0};
    static_assert(std::atomic<unsigned>::is_always_lock_free);

public:
    explicit ArcadeStick(IDirectInputDevice7A* real) noexcept : real_(real) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid != IID_IUnknown && iid != IID_IDirectInputDevice7A &&
            iid != IID_IDirectInputDevice2A && iid != IID_IDirectInputDeviceA) return E_NOINTERFACE;
        *out = static_cast<IDirectInputDevice7A*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs_); }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG remaining = InterlockedDecrement(&refs_);
        if (remaining == 0) {
            real_->Release();
            delete this;
        }
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE SetDataFormat(const DIDATAFORMAT* format) override {
        HRESULT hr = real_->SetDataFormat(format);
        if (SUCCEEDED(hr)) configuration_.store(format && gameJoystickFormat(*format) ? Format : 0);
        return hr;
    }

    HRESULT STDMETHODCALLTYPE SetProperty(REFGUID property, LPCDIPROPHEADER header) override {
        HRESULT hr = real_->SetProperty(property, header);
        if (&property != &DIPROP_RANGE || !header || header->dwSize != sizeof(DIPROPRANGE) ||
            header->dwHeaderSize != sizeof(*header) || header->dwHow != DIPH_BYOFFSET ||
            (header->dwObj != DIJOFS_X && header->dwObj != DIJOFS_Y) ||
            !(configuration_.load() & Format)) return hr;
        const auto& range = *reinterpret_cast<const DIPROPRANGE*>(header);
        if (hr == DIERR_OBJECTNOTFOUND && range.lMin == -1000 && range.lMax == 1000) {
            configuration_.fetch_or(header->dwObj == DIJOFS_X ? X : Y);
            return DI_OK;
        }
        return hr;
    }

    HRESULT STDMETHODCALLTYPE GetDeviceState(DWORD size, void* data) override {
        HRESULT hr = real_->GetDeviceState(size, data);
        if (SUCCEEDED(hr) && size == sizeof(DIJOYSTATE) && data &&
            configuration_.load(std::memory_order_relaxed) == (Format | X | Y)) {
            convertDirection(*static_cast<DIJOYSTATE*>(data));
        }
        return hr;
    }
    HRESULT STDMETHODCALLTYPE GetCapabilities(LPDIDEVCAPS caps) override {
        return real_->GetCapabilities(caps);
    }
    HRESULT STDMETHODCALLTYPE EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKA callback, LPVOID context, DWORD flags) override {
        return real_->EnumObjects(callback, context, flags);
    }
    HRESULT STDMETHODCALLTYPE GetProperty(REFGUID property, LPDIPROPHEADER header) override {
        return real_->GetProperty(property, header);
    }
    HRESULT STDMETHODCALLTYPE Acquire() override {
        return real_->Acquire();
    }
    HRESULT STDMETHODCALLTYPE Unacquire() override {
        return real_->Unacquire();
    }
    HRESULT STDMETHODCALLTYPE GetDeviceData(DWORD size, LPDIDEVICEOBJECTDATA data, LPDWORD count, DWORD flags) override {
        return real_->GetDeviceData(size, data, count, flags);
    }
    HRESULT STDMETHODCALLTYPE SetEventNotification(HANDLE event) override {
        return real_->SetEventNotification(event);
    }
    HRESULT STDMETHODCALLTYPE SetCooperativeLevel(HWND window, DWORD flags) override {
        return real_->SetCooperativeLevel(window, flags);
    }
    HRESULT STDMETHODCALLTYPE GetObjectInfo(LPDIDEVICEOBJECTINSTANCEA info, DWORD object, DWORD how) override {
        return real_->GetObjectInfo(info, object, how);
    }
    HRESULT STDMETHODCALLTYPE GetDeviceInfo(LPDIDEVICEINSTANCEA info) override {
        return real_->GetDeviceInfo(info);
    }
    HRESULT STDMETHODCALLTYPE RunControlPanel(HWND window, DWORD flags) override {
        return real_->RunControlPanel(window, flags);
    }
    HRESULT STDMETHODCALLTYPE Initialize(HINSTANCE instance, DWORD version, REFGUID guid) override {
        return real_->Initialize(instance, version, guid);
    }
    HRESULT STDMETHODCALLTYPE CreateEffect(REFGUID guid, LPCDIEFFECT effect, LPDIRECTINPUTEFFECT* out, LPUNKNOWN outer) override {
        return real_->CreateEffect(guid, effect, out, outer);
    }
    HRESULT STDMETHODCALLTYPE EnumEffects(LPDIENUMEFFECTSCALLBACKA callback, LPVOID context, DWORD type) override {
        return real_->EnumEffects(callback, context, type);
    }
    HRESULT STDMETHODCALLTYPE GetEffectInfo(LPDIEFFECTINFOA info, REFGUID guid) override {
        return real_->GetEffectInfo(info, guid);
    }
    HRESULT STDMETHODCALLTYPE GetForceFeedbackState(LPDWORD state) override {
        return real_->GetForceFeedbackState(state);
    }
    HRESULT STDMETHODCALLTYPE SendForceFeedbackCommand(DWORD command) override {
        return real_->SendForceFeedbackCommand(command);
    }
    HRESULT STDMETHODCALLTYPE EnumCreatedEffectObjects(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK callback, LPVOID context, DWORD flags) override {
        return real_->EnumCreatedEffectObjects(callback, context, flags);
    }
    HRESULT STDMETHODCALLTYPE Escape(LPDIEFFESCAPE escape) override {
        return real_->Escape(escape);
    }
    HRESULT STDMETHODCALLTYPE Poll() override {
        return real_->Poll();
    }
    HRESULT STDMETHODCALLTYPE SendDeviceData(DWORD size, LPCDIDEVICEOBJECTDATA data, LPDWORD count, DWORD flags) override {
        return real_->SendDeviceData(size, data, count, flags);
    }
    HRESULT STDMETHODCALLTYPE EnumEffectsInFile(LPCSTR file, LPDIENUMEFFECTSINFILECALLBACK callback, LPVOID context, DWORD flags) override {
        return real_->EnumEffectsInFile(file, callback, context, flags);
    }
    HRESULT STDMETHODCALLTYPE WriteEffectToFile(LPCSTR file, DWORD count, LPDIFILEEFFECT effects, DWORD flags) override {
        return real_->WriteEffectToFile(file, count, effects, flags);
    }

};

struct Ansi {
    using Root = IDirectInput7A;
    using Device = IDirectInputDeviceA;
    using Callback = LPDIENUMDEVICESCALLBACKA;
    using Name = LPCSTR;
    static bool supports(REFIID iid) {
        return iid == IID_IDirectInput7A || iid == IID_IDirectInput2A || iid == IID_IDirectInputA;
    }
};
struct Wide {
    using Root = IDirectInput7W;
    using Device = IDirectInputDeviceW;
    using Callback = LPDIENUMDEVICESCALLBACKW;
    using Name = LPCWSTR;
    static bool supports(REFIID iid) {
        return iid == IID_IDirectInput7W || iid == IID_IDirectInput2W || iid == IID_IDirectInputW;
    }
};

template<class Api>
class GameInput final : public Api::Root {
    using Root = typename Api::Root;
    Root* real_;
    LONG refs_ = 1;
public:
    explicit GameInput(Root* real) noexcept : real_(real) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid != IID_IUnknown && !Api::supports(iid)) return E_NOINTERFACE;
        *out = static_cast<Root*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs_); }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG remaining = InterlockedDecrement(&refs_);
        if (remaining == 0) {
            real_->Release();
            delete this;
        }
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE CreateDeviceEx(REFGUID guid, REFIID iid, void** out, IUnknown* outer) override {
        HRESULT hr = real_->CreateDeviceEx(guid, iid, out, outer);
        if (FAILED(hr) || !out || !*out || outer || iid != IID_IDirectInputDevice7A ||
            guid == GUID_SysKeyboard || guid == GUID_SysMouse) return hr;
        auto device = static_cast<IDirectInputDevice7A*>(*out);
        DIDEVICEINSTANCEA info{sizeof(info)};
        DIDEVCAPS caps{sizeof(caps)};

        if (SUCCEEDED(device->GetDeviceInfo(&info)) && isHoriArcadeStick(info.guidProduct) &&
            SUCCEEDED(device->GetCapabilities(&caps)) && caps.dwAxes == 0 && caps.dwPOVs == 1 &&
            caps.dwButtons >= 1 && caps.dwButtons <= 32) {
            if (auto stick = new (std::nothrow) ArcadeStick(device)) *out = stick;
        }
        return hr;
    }
    HRESULT STDMETHODCALLTYPE CreateDevice(REFGUID guid, typename Api::Device** out, LPUNKNOWN outer) override {
        return real_->CreateDevice(guid, out, outer);
    }
    HRESULT STDMETHODCALLTYPE EnumDevices(DWORD type, typename Api::Callback callback, LPVOID context, DWORD flags) override {
        return real_->EnumDevices(type, callback, context, flags);
    }
    HRESULT STDMETHODCALLTYPE GetDeviceStatus(REFGUID guid) override {
        return real_->GetDeviceStatus(guid);
    }
    HRESULT STDMETHODCALLTYPE RunControlPanel(HWND window, DWORD flags) override {
        return real_->RunControlPanel(window, flags);
    }
    HRESULT STDMETHODCALLTYPE Initialize(HINSTANCE instance, DWORD version) override {
        return real_->Initialize(instance, version);
    }
    HRESULT STDMETHODCALLTYPE FindDevice(REFGUID classId, typename Api::Name name, LPGUID result) override {
        return real_->FindDevice(classId, name, result);
    }

};
}

void adaptGameInput(IDirectInput7A** input) noexcept {
    if (auto adapter = new (std::nothrow) GameInput<Ansi>(*input)) *input = adapter;
}

void adaptGameInput(IDirectInputW** input) noexcept {
    IDirectInput7W* wide = nullptr;
    if (FAILED((*input)->QueryInterface(IID_IDirectInput7W, reinterpret_cast<void**>(&wide)))) return;
    if (auto adapter = new (std::nothrow) GameInput<Wide>(wide)) {
        (*input)->Release();
        *input = adapter;
    } else {
        wide->Release();
    }
}
