if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
  URL_HASH SHA256=40d4ec942217dcc84a9ebe2a68584ada7d4a33a8ee958755763278ea1c5e18ff)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

add_executable(seyir_tests
  cli_test.cpp
  geo_test.cpp
  guidance_test.cpp
  mission_test.cpp
  output_test.cpp
  pid_test.cpp
  scenario_test.cpp
  simulator_test.cpp
  vehicle_test.cpp
  version_test.cpp)
target_link_libraries(seyir_tests PRIVATE seyir_core seyir_warnings GTest::gtest_main)
target_compile_definitions(seyir_tests PRIVATE
  SEYIR_EXAMPLES_DIR="${PROJECT_SOURCE_DIR}/examples"
  SEYIR_EXPECTED_VERSION="${PROJECT_VERSION}")
# gtest_discover_tests, derleme yolunda ASCII dışı karakter varken Windows'ta
# başarısız oluyor; bu yüzden testler kaynak dosyalardan bulunuyor.
gtest_add_tests(TARGET seyir_tests)

# Programın sürümü tam olarak bir kez yazdığını doğrular.
add_test(NAME seyir_prints_version_once COMMAND seyir --version)
string(REPLACE "." "\\." version_regex "${PROJECT_VERSION}")
set_tests_properties(seyir_prints_version_once PROPERTIES
  PASS_REGULAR_EXPRESSION "^Seyir v${version_regex}[\r\n]*$")
