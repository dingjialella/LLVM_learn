# =============================================================================
# 获取 MLIR 的编译/链接参数 + TableGen 工具。
# include 这个文件后可用：
#   MLIR_TABLEGEN     - mlir-tblgen-18 路径
#   MLIR_INCLUDE_DIR  - MLIR 头文件目录
#   MLIR_CXXFLAGS     - 编译参数
#   MLIR_LIBS         - 链接库
# 同时导出 LLVM 的 cxxflags/ldflags（MLIR 依赖 LLVM）。
# =============================================================================
find_program(MLIR_TABLEGEN mlir-tblgen-18 mlir-tblgen
             HINTS /usr/lib/llvm-18/bin /usr/bin)
find_program(LLVM_TABLEGEN llvm-tblgen-18 llvm-tblgen
             HINTS /usr/lib/llvm-18/bin /usr/bin)
find_program(LLVM_CONFIG_BIN llvm-config-18 llvm-config
             HINTS /usr/lib/llvm-18/bin /usr/bin)

if(NOT MLIR_TABLEGEN)
  message(FATAL_ERROR "找不到 mlir-tblgen，请确认 mlir-18-tools / libmlir-18-dev 已安装")
endif()

set(MLIR_INCLUDE_DIR /usr/lib/llvm-18/include)
set(LLVM_INCLUDE_DIR /usr/lib/llvm-18/include)

# LLVM cxxflags（MLIR 头文件依赖 LLVM，要一起带上）。
execute_process(COMMAND ${LLVM_CONFIG_BIN} --cxxflags
  OUTPUT_VARIABLE LLVM_CXXFLAGS OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND ${LLVM_CONFIG_BIN} --ldflags --system-libs --libs all
  OUTPUT_VARIABLE LLVM_LINK_FLAGS OUTPUT_STRIP_TRAILING_WHITESPACE)

# MLIR 编译参数：在 LLVM cxxflags 基础上加 MLIR 头文件目录。
set(MLIR_CXXFLAGS "${LLVM_CXXFLAGS} -I${MLIR_INCLUDE_DIR}")
separate_arguments(MLIR_CXXFLAGS_LIST UNIX_COMMAND "${MLIR_CXXFLAGS}")
separate_arguments(LLVM_LINK_FLAGS_LIST UNIX_COMMAND "${LLVM_LINK_FLAGS}")

# 链接库：MLIR + LLVM（用 -lMLIR 和 LLVM 的共享库）。
set(MLIR_LIBS "-lMLIR -lLLVM-18")
separate_arguments(MLIR_LIBS_LIST UNIX_COMMAND "${MLIR_LIBS}")

# 暴露给 add_tablegen 规则用。
set(MLIR_TABLEGEN_EXE ${MLIR_TABLEGEN})
set(LLVM_TABLEGEN_EXE ${LLVM_TABLEGEN})
