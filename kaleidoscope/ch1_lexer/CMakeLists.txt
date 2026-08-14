# 第 1 章：词法分析器
# 支持单独构建：cd ch1_lexer && cmake -B build -G Ninja && ninja -C build
cmake_minimum_required(VERSION 3.16)
project(ch1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

add_executable(ch1
  main.cpp
  Lexer.cpp
)
