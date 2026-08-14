# =============================================================================
# 获取 LLVM 的编译/链接参数（通过 llvm-config-18）。
# 在任何需要链接 LLVM 的 target 里 include 这个文件，然后用 LLVM_CXXFLAGS /
# LLVM_LINK_FLAGS 即可。
#
# 本环境里 LLVM 是单个共享库 libLLVM-18.so（llvm-config --libs 返回 -lLLVM-18），
# 所以不需要逐个列 LLVMXxx 组件，链接 -lLLVM-18 就全有了。
# =============================================================================
find_program(LLVM_CONFIG_BIN llvm-config-18 llvm-config
             HINTS /usr/lib/llvm-18/bin /usr/bin)
if(NOT LLVM_CONFIG_BIN)
  message(FATAL_ERROR "找不到 llvm-config，请确认 llvm-18-dev 已安装")
endif()

execute_process(
  COMMAND ${LLVM_CONFIG_BIN} --cxxflags
  OUTPUT_VARIABLE LLVM_CXXFLAGS
  OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(
  COMMAND ${LLVM_CONFIG_BIN} --ldflags --system-libs --libs all
  OUTPUT_VARIABLE LLVM_LINK_FLAGS
  OUTPUT_STRIP_TRAILING_WHITESPACE)

# 拆成 list（CMake 的 target_compile_options / target_link_options 要 list）。
separate_arguments(LLVM_CXXFLAGS_LIST UNIX_COMMAND "${LLVM_CXXFLAGS}")
separate_arguments(LLVM_LINK_FLAGS_LIST UNIX_COMMAND "${LLVM_LINK_FLAGS}")
