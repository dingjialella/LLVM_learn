# 第 5 章：控制流（if/then/else + for）
add_executable(ch5
  main.cpp
  Lexer.cpp
  Parser.cpp
  AST.cpp
  Codegen.cpp
  JIT.cpp
)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/LLVM.cmake)
target_compile_options(ch5 PRIVATE ${LLVM_CXXFLAGS_LIST})
target_link_options(ch5 PRIVATE ${LLVM_LINK_FLAGS_LIST})
