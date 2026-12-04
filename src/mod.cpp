#include "input.h"
#include <detours.h>
#include <intrin.h>
#include <cwchar>

namespace {
using Factory = decltype(&DirectInputCreateEx);
Factory original;
decltype(&DirectInputCreateW) originalWide;
wchar_t gameDdraw[MAX_PATH]{};
HMODULE game;

HRESULT WINAPI gameFactory(HINSTANCE instance, DWORD version, REFIID iid, void** out, IUnknown* outer) {
    HRESULT result = original(instance, version, iid, out, outer);
    if (FAILED(result) || instance != game || version != 0x0700 || iid != IID_IDirectInput7A ||
        outer || !out || !*out) return result;
    HMODULE caller = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(_ReturnAddress()), &caller) && caller == game) {
        auto input = static_cast<IDirectInput7A*>(*out);
        adaptGameInput(&input);
        *out = input;
    }
    return result;
}
HRESULT WINAPI revivalFactory(HINSTANCE instance, DWORD version, IDirectInputW** out, IUnknown* outer) {
    HRESULT result = originalWide(instance, version, out, outer);
    if (FAILED(result) || instance != game || version != 0x0700 || outer || !out || !*out) return result;
    // Only the factory call observed in the bundled Revival DDRAW is in scope.
    HMODULE ddraw = GetModuleHandleW(gameDdraw);
    if (ddraw && reinterpret_cast<ULONG_PTR>(_ReturnAddress()) == reinterpret_cast<ULONG_PTR>(ddraw) + 0x1d145) {
        adaptGameInput(out);
    }
    return result;
}
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, void*) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    game = GetModuleHandleW(nullptr);
    wchar_t path[MAX_PATH]{};
    DWORD count = GetModuleFileNameW(game, path, MAX_PATH);
    if (!count || count >= MAX_PATH) return FALSE;
    const wchar_t* slash = std::wcsrchr(path, L'\\');
    if (!slash || _wcsicmp(slash + 1, L"efz.exe")) return FALSE;
    if (wcsncpy_s(gameDdraw, path, slash - path + 1) || wcscat_s(gameDdraw, L"DDRAW.dll")) return FALSE;
    // ModManager loads the system DirectInput module before loading enabled mods.
    count = GetSystemDirectoryW(path, MAX_PATH);
    if (!count || count >= MAX_PATH || wcscat_s(path, L"\\dinput.dll")) return FALSE;
    HMODULE system = GetModuleHandleW(path);
    if (!system) return FALSE;
    original = reinterpret_cast<Factory>(GetProcAddress(system, "DirectInputCreateEx"));
    originalWide = reinterpret_cast<decltype(originalWide)>(GetProcAddress(system, "DirectInputCreateW"));
    if (!originalWide || !original || DetourTransactionBegin() != NO_ERROR) return FALSE;
    if (DetourUpdateThread(GetCurrentThread()) != NO_ERROR ||
        DetourAttach(reinterpret_cast<PVOID*>(&original), gameFactory) != NO_ERROR ||
        DetourAttach(reinterpret_cast<PVOID*>(&originalWide), revivalFactory) != NO_ERROR) {
        DetourTransactionAbort();
        return FALSE;
    }
    // Configured at process startup. The factory hook and live COM objects share
    // the process lifetime. Uninstallation takes effect on the next launch.
    HMODULE pinned = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(self), &pinned)) {
        DetourTransactionAbort();
        return FALSE;
    }
    return DetourTransactionCommit() == NO_ERROR;
}
