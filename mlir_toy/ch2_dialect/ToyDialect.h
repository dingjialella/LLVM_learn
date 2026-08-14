// =============================================================================
// Toy 方言注册 —— ToyDialect.h
// =============================================================================
#ifndef TOY_DIALECT_H
#define TOY_DIALECT_H

#include "mlir/IR/Dialect.h"

namespace mlir {
namespace toy {

class ToyDialect : public Dialect {
public:
  explicit ToyDialect(MLIRContext *ctx);
  static StringRef getDialectNamespace() { return "toy"; }

  // 解析 toy 命名空间下的自定义类型（本教程用标准类型，这里留空实现）。
  Type parseType(DialectAsmParser &parser) const override;
  void printType(Type ty, DialectAsmPrinter &os) const override;
};

}  // namespace toy
}  // namespace mlir

#endif
