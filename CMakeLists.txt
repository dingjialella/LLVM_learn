# =============================================================================
# LLVM + MLIR 学习项目 顶层 CMake
# =============================================================================
# 顶层只负责把两个子目录加进来，各章各自有自己的 CMakeLists.txt，可单独构建。
# 用法（在容器里）：
#   cmake -B build -G Ninja
#   ninja -C build
# 或者只构建某一章：
#   cd kaleidoscope/ch3_codegen && cmake -B build -G Ninja && ninja -C build
# =============================================================================
cmake_minimum_required(VERSION 3.16)
project(llvm_mlir_learn LANGUAGES C CXX)

# 用 C++17（LLVM 18 要求至少 C++17）。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 默认用 clang++（容器里 CXX=clang++，这里只是兜底）。
if(NOT CMAKE_CXX_COMPILER)
  set(CMAKE_CXX_COMPILER clang++)
endif()

# 给所有 target 加上警告，新手能看到潜在问题。
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

add_subdirectory(kaleidoscope)
add_subdirectory(mlir_toy)
