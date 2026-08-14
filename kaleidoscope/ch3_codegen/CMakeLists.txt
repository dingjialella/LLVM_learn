# 第 3 章：LLVM IR 代码生成
# 支持单独构建：cd ch3_codegen && cmake -B build -G Ninja && ninja -C build
cmake_minimum_required(VERSION 3.16)
project(ch3 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

add_executable(ch3
  main.cpp
  Lexer.cpp
  Parser.cpp
  AST.cpp
  Codegen.cpp
)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/LLVM.cmake)
target_compile_options(ch3 PRIVATE ${LLVM_CXXFLAGS_LIST})
target_link_options(ch3 PRIVATE ${LLVM_LINK_FLAGS_LIST})
