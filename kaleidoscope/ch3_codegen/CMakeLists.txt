# 第 3 章：LLVM IR 代码生成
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
