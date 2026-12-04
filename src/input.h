#pragma once
#define DIRECTINPUT_VERSION 0x0700
#include <windows.h>
#include <dinput.h>

void adaptGameInput(IDirectInput7A** input) noexcept;
void convertDirection(DIJOYSTATE& state) noexcept;
void adaptGameInput(IDirectInputW** input) noexcept;
