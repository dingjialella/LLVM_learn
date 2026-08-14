// =============================================================================
// Toy Op 实现 —— Ops.cpp
// =============================================================================
// 包含 mlir-tblgen 生成的 Op 定义（Ops.cpp.inc）。手工部分目前为空
// （所有 builder/parser/printer 都由 assemblyFormat 自动生成）。
// =============================================================================
#include "Ops.h"
#include "ToyDialect.h"

#define GET_OP_DEFINITIONS
#include "Ops.cpp.inc"

using namespace mlir;
using namespace mlir::toy;
