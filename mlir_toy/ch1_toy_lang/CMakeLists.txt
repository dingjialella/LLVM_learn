# 第 1 章：Toy 语言 lexer/parser/AST
cmake_minimum_required(VERSION 3.16)
project(toy_ch1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

add_executable(toy_ch1
  main.cpp
  Lexer.cpp
  Parser.cpp
  AST.cpp
)

# AST.cpp 用了 llvm::outs()，需要 LLVM support 头和库。
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/LLVM.cmake)
target_compile_options(toy_ch1 PRIVATE ${LLVM_CXXFLAGS_LIST})
target_link_options(toy_ch1 PRIVATE ${LLVM_LINK_FLAGS_LIST})
