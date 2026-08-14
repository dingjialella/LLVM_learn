// =============================================================================
// Toy Op 声明 —— Ops.h
// =============================================================================
// 包含 mlir-tblgen 生成的 Op 声明（Ops.h.inc），再加少量手写方法。
// 生成由 CMake 调 mlir-tblgen-18 完成。
// =============================================================================
#ifndef TOY_OPS_H
#define TOY_OPS_H

#include "mlir/IR/BuiltinAttributes.h"
#include "mlir/IR/BuiltinTypes.h"
#include "mlir/IR/OpDefinition.h"
#include "mlir/IR/OpImplementation.h"
#include "mlir/IR/Builders.h"
#include "mlir/Interfaces/SideEffectInterfaces.h"

// 让生成的代码知道自己属于哪个方言。
namespace mlir {
namespace toy {
class ToyDialect;
}  // namespace toy
}  // namespace mlir

// TableGen 生成的 Op 声明。
#define GET_OP_CLASSES
#include "Ops.h.inc"

#endif
