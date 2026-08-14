// =============================================================================
// Toy 方言注册实现 —— ToyDialect.cpp
// =============================================================================
#include "ToyDialect.h"
#include "Ops.h"

#include "mlir/IR/DialectImplementation.h"

using namespace mlir::toy;

// 构造方言：注册名字、Op、类型解析器。
ToyDialect::ToyDialect(mlir::MLIRContext *ctx)
    : mlir::Dialect(getDialectNamespace(), ctx, mlir::TypeID::get<ToyDialect>()) {
  // 注册所有 Toy Op。
  addOperations<ConstantOp, AddOp, PrintOp, ReturnOp>();
}

// 用标准类型，不自定义类型解析。
mlir::Type ToyDialect::parseType(mlir::DialectAsmParser &parser) const {
  parser.emitError(parser.getCurrentLocation()) << "toy 无自定义类型";
  return mlir::Type();
}

void ToyDialect::printType(mlir::Type ty, mlir::DialectAsmPrinter &os) const {}
