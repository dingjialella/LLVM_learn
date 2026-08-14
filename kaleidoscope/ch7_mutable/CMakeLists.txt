# 第 7 章：可变变量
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
