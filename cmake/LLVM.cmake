# =============================================================================
# 获取 LLVM 的编译/链接参数（通过 llvm-config-18）。
# 在任何需要链接 LLVM 的 target 里 include 这个文件，然后用 LLVM_CXXFLAGS /
# LLVM_LDFLAGS / LLVM_LIBS 即可。
# =============================================================================
# 用 execute_process 调 llvm-config-18，把输出存到变量里。
# （注意：CMake 里不能用 make 的 $(shell ...) 语法。）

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
  COMMAND ${LLVM_CONFIG_BIN} --ldflags
  OUTPUT_VARIABLE LLVM_LDFLAGS
  OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(
  COMMAND ${LLVM_CONFIG_BIN} --system-libs
  OUTPUT_VARIABLE LLVM_SYSTEM_LIBS
  OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(
  COMMAND ${LLVM_CONFIG_BIN} --libs core support
  OUTPUT_VARIABLE LLVM_LIBS
  OUTPUT_STRIP_TRAILING_WHITESPACE)

# 拼成完整的链接串。
set(LLVM_LINK_FLAGS "${LLVM_LDFLAGS} ${LLVM_LIBS} ${LLVM_SYSTEM_LIBS}")

# 把 cxxflags 拆成 list（CMake 的 target_compile_options 要 list）。
separate_arguments(LLVM_CXXFLAGS_LIST UNIX_COMMAND "${LLVM_CXXFLAGS}")
separate_arguments(LLVM_LINK_FLAGS_LIST UNIX_COMMAND "${LLVM_LINK_FLAGS}")
