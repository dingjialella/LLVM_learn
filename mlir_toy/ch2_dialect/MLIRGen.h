// =============================================================================
// MLIRGen：把 Toy AST 翻译成 MLIR Toy 方言 IR —— MLIRGen.h
// =============================================================================
#ifndef TOY_MLIRGEN_H
#define TOY_MLIRGEN_H

#include <memory>

#include "AST.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/OwningOpRef.h"

class ModuleOp;

namespace mlir {
namespace toy {

// 把一个 ModuleAST 翻译成 MLIR ModuleOp（含 Toy 方言 IR）。
mlir::OwningOpRef<mlir::ModuleOp> mlirGen(mlir::MLIRContext &ctx,
                                          ModuleAST &moduleAST);

}  // namespace toy
}  // namespace mlir

#endif
