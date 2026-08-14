# 第 2 章：parser + AST
# 需要链接 LLVM（AST.h 用了 llvm::Value/Function 的声明，dump 用了 raw_ostream）。
add_executable(ch2
  main.cpp
  Lexer.cpp
  Parser.cpp
  AST.cpp
)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/LLVM.cmake)
target_compile_options(ch2 PRIVATE ${LLVM_CXXFLAGS_LIST})
target_link_options(ch2 PRIVATE ${LLVM_LINK_FLAGS_LIST})
