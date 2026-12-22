cmake_minimum_required(VERSION 3.21)
project(seyir VERSION 1.0.1 LANGUAGES CXX)

option(SEYIR_WARNINGS_AS_ERRORS "Derleyici uyarılarını hata say" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Program, Visual C++ çalışma zamanı kurulu olmayan Windows'larda da açılsın.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(seyir_warnings INTERFACE)
if(MSVC)
  target_compile_options(seyir_warnings INTERFACE /W4 /permissive- /utf-8
    $<$<BOOL:${SEYIR_WARNINGS_AS_ERRORS}>:/WX>)
else()
  target_compile_options(seyir_warnings INTERFACE -Wall -Wextra -Wpedantic
    $<$<BOOL:${SEYIR_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

add_library(seyir_core STATIC
  src/cli.cpp
  src/geo.cpp
  src/guidance.cpp
  src/mission.cpp
  src/output.cpp
  src/pid.cpp
  src/simulator.cpp
  src/vehicle.cpp
  src/version.cpp)
target_include_directories(seyir_core PUBLIC include)
target_compile_definitions(seyir_core PRIVATE SEYIR_VERSION="${PROJECT_VERSION}")
target_link_libraries(seyir_core PRIVATE seyir_warnings)

add_executable(seyir apps/main.cpp)
target_link_libraries(seyir PRIVATE seyir_core seyir_warnings)

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
