cmake_minimum_required(VERSION 3.10)
project(WavePrint)

set(CMAKE_CXX_STANDARD 17)

# --- MAC HOMEBREW PATHS ---
# This explicitly tells CMake where to look on Apple Silicon Macs
include_directories(/opt/homebrew/include)
link_directories(/opt/homebrew/lib)

# --- FIND LIBRARIES ---
find_package(raylib REQUIRED)
# We won't use find_package for FFTW to avoid strict config errors.
# We will link it manually since we added the paths above.

# --- SOURCE FILES ---
add_executable(WavePrint src/main.cpp)

# --- LINKING ---
# Link Raylib and FFTW3. 
# "m" and "dl" are system libraries often needed for audio/math.
target_link_libraries(WavePrint raylib fftw3 m dl pthread)