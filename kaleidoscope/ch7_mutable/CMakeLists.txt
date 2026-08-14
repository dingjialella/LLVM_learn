# 第 7 章：可变变量
# 支持单独构建：cd ch7_mutable && cmake -B build -G Ninja && ninja -C build
cmake_minimum_required(VERSION 3.16)
project(ch7 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

add_executable(ch7
  main.cpp
  Lexer.cpp
  Parser.cpp
  AST.cpp
  Codegen.cpp
  JIT.cpp
)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/LLVM.cmake)
target_compile_options(ch7 PRIVATE ${LLVM_CXXFLAGS_LIST})
target_link_options(ch7 PRIVATE ${LLVM_LINK_FLAGS_LIST})
