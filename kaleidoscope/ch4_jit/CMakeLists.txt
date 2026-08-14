# 支持单独构建：cd ch4_jit && cmake -B build -G Ninja && ninja -C build
cmake_minimum_required(VERSION 3.16)
project(ch4 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

add_executable(ch4
  main.cpp
  Lexer.cpp
  Parser.cpp
  AST.cpp
  Codegen.cpp
  JIT.cpp
)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/LLVM.cmake)
target_compile_options(ch4 PRIVATE ${LLVM_CXXFLAGS_LIST})
target_link_options(ch4 PRIVATE ${LLVM_LINK_FLAGS_LIST})
