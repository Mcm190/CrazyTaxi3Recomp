cmake_minimum_required(VERSION 3.24)
project(crazytaxi3_recomp VERSION 1.0.4 LANGUAGES C CXX)

# Crazy Taxi 3: High Roller (Xbox) as a native PC port, built with Dukebox (vendored in dukebox/ by
# tools/sync_dukebox.sh). The program has no game code in it: beside it lies builder/, which turns the player's
# own disc into a game library on their computer.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(DUKEBOX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/dukebox" CACHE PATH "Dukebox checkout")
add_subdirectory(${DUKEBOX_DIR} dukebox)
duke_add_port(CrazyTaxi3Recomp ID crazytaxi3 CONFIG config/crazytaxi3.toml THEME launcher
  ICON res/icon_256.png ICON_ICO res/icon.ico SOURCES src/crazytaxi3.cpp)
target_compile_definitions(CrazyTaxi3Recomp PRIVATE PORT_VERSION="${PROJECT_VERSION}")
set_target_properties(CrazyTaxi3Recomp PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/CrazyTaxi3Recomp)
