# 第 4 章：JIT + 优化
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
