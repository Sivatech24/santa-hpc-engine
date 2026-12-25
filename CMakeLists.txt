cmake_minimum_required(VERSION 3.24)
project(santa_hpc_engine VERSION 0.1.0 LANGUAGES CXX)

option(SANTA_ENABLE_CUDA "Build CUDA candidate evaluator when a CUDA compiler is available" ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(nlohmann_json CONFIG QUIET)
if(NOT nlohmann_json_FOUND)
  include(FetchContent)
  FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  FetchContent_MakeAvailable(json)
endif()
find_package(OpenMP QUIET)

set(SANTA_SOURCES
  src/main.cpp
  src/csv.cpp
  src/features.cpp
  src/simulator.cpp
  src/search.cpp)

if(SANTA_ENABLE_CUDA)
  include(CheckLanguage)
  check_language(CUDA)
  if(CMAKE_CUDA_COMPILER)
    enable_language(CUDA)
    set(CMAKE_CUDA_STANDARD 17)
    set(CMAKE_CUDA_STANDARD_REQUIRED ON)
    list(APPEND SANTA_SOURCES cuda/arithmetic_kernel.cu)
    add_compile_definitions(SANTA_HAS_CUDA=1)
    set(CMAKE_CUDA_ARCHITECTURES 75 86)
    message(STATUS "CUDA enabled: T4 (75) and RTX 3050 (86) targets")
  else()
    message(WARNING "CUDA compiler not found; building CPU-only")
  endif()
endif()

add_executable(santa_hpc ${SANTA_SOURCES})
target_include_directories(santa_hpc PRIVATE include)
target_link_libraries(santa_hpc PRIVATE nlohmann_json::nlohmann_json)
if(OpenMP_CXX_FOUND)
  target_link_libraries(santa_hpc PRIVATE OpenMP::OpenMP_CXX)
  message(STATUS "OpenMP enabled")
endif()

if(MSVC)
  target_compile_options(santa_hpc PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:/O2>
    $<$<COMPILE_LANGUAGE:CXX>:/W4>
    $<$<COMPILE_LANGUAGE:CXX>:/permissive->)
else()
  target_compile_options(santa_hpc PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-O3>
    $<$<COMPILE_LANGUAGE:CXX>:-Wall>
    $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
    $<$<COMPILE_LANGUAGE:CXX>:-Wpedantic>)
endif()
