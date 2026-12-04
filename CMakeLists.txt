cmake_minimum_required(VERSION 3.24)
project(EFZDirectInputConversion LANGUAGES CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "MSVC Win32 is required.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
include(FetchContent)
FetchContent_Declare(detours URL https://github.com/microsoft/Detours/archive/refs/tags/v4.0.1.tar.gz
    URL_HASH SHA256=75df7f1f084acaf83c3b96a90328e93823c2506a97363d50556f1ee700c81f68)
FetchContent_MakeAvailable(detours)
add_library(detours STATIC
    "${detours_SOURCE_DIR}/src/detours.cpp" "${detours_SOURCE_DIR}/src/disasm.cpp"
    "${detours_SOURCE_DIR}/src/modules.cpp" "${detours_SOURCE_DIR}/src/image.cpp"
    "${detours_SOURCE_DIR}/src/creatwth.cpp")
target_include_directories(detours PUBLIC "${detours_SOURCE_DIR}/src")
add_library(EFZDirectInputConversion SHARED src/mod.cpp src/input.cpp)
target_link_libraries(EFZDirectInputConversion PRIVATE detours dxguid dinput8)
target_compile_options(EFZDirectInputConversion PRIVATE /W4 /permissive-)

option(EFZ_BUILD_TESTS "Build the direction and timing checks" OFF)
if(EFZ_BUILD_TESTS)
    enable_testing()
    add_executable(direction_checks tests/directions.cpp src/input.cpp)
    target_link_libraries(direction_checks PRIVATE dxguid dinput8)
    add_test(NAME directions COMMAND direction_checks)
endif()
