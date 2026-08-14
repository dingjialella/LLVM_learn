# 第 2 章：定义 Toy 方言 + MLIRGen
cmake_minimum_required(VERSION 3.16)
project(toy_ch2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/MLIR.cmake)

# ---- 用 mlir-tblgen 从 ToyOps.td 生成 Op 的 C++ 声明/定义 ----
set(TD_SRC ${CMAKE_CURRENT_SOURCE_DIR}/ToyOps.td)
set(GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/gen)
file(MAKE_DIRECTORY ${GEN_DIR})

add_custom_command(
  OUTPUT ${GEN_DIR}/Ops.h.inc
  COMMAND ${MLIR_TABLEGEN_EXE} --gen-op-decls ${TD_SRC}
          -I /usr/lib/llvm-18/include -o ${GEN_DIR}/Ops.h.inc
  DEPENDS ${TD_SRC}
  COMMENT "mlir-tblgen: 生成 Ops.h.inc"
)
add_custom_command(
  OUTPUT ${GEN_DIR}/Ops.cpp.inc
  COMMAND ${MLIR_TABLEGEN_EXE} --gen-op-defs ${TD_SRC}
          -I /usr/lib/llvm-18/include -o ${GEN_DIR}/Ops.cpp.inc
  DEPENDS ${TD_SRC}
  COMMENT "mlir-tblgen: 生成 Ops.cpp.inc"
)

add_executable(toy_ch2
  main.cpp
  Lexer.cpp
  Parser.cpp
  AST.cpp
  ToyDialect.cpp
  Ops.cpp
  MLIRGen.cpp
  ${GEN_DIR}/Ops.h.inc
  ${GEN_DIR}/Ops.cpp.inc
)

# 让 Ops.h 能找到生成的 Ops.h.inc / Ops.cpp.inc。
target_include_directories(toy_ch2 PRIVATE ${GEN_DIR})

target_compile_options(toy_ch2 PRIVATE ${MLIR_CXXFLAGS_LIST})
target_link_options(toy_ch2 PRIVATE ${LLVM_LINK_FLAGS_LIST})
target_link_libraries(toy_ch2 PRIVATE ${MLIR_LIBS_LIST})
