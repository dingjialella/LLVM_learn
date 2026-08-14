# 第 6 章：用户自定义运算符
add_executable(ch6
  main.cpp
  Lexer.cpp
  Parser.cpp
  AST.cpp
  Codegen.cpp
  JIT.cpp
)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/LLVM.cmake)
target_compile_options(ch6 PRIVATE ${LLVM_CXXFLAGS_LIST})
target_link_options(ch6 PRIVATE ${LLVM_LINK_FLAGS_LIST})
