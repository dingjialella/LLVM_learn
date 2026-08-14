// =============================================================================
// Toy 方言的 Op 定义（TableGen / ODS）—— ToyOps.td
// =============================================================================
// 用 ODS 声明式描述 Toy 方言的所有 Op。mlir-tblgen 据此生成 C++ 代码
// （Ops.h.inc / Ops.cpp.inc），省去手写 builder/parser/printer 的样板。
//
// 生成命令（CMake 里自动跑）：
//   mlir-tblgen-18 --gen-op-decls  ToyOps.td -I/usr/lib/llvm-18/include -o Ops.h.inc
//   mlir-tblgen-18 --gen-op-defs   ToyOps.td -I/usr/lib/llvm-18/include -o Ops.cpp.inc
// =============================================================================

// 必需的 MLIR 基础定义。
include "mlir/IR/OpBase.td"
include "mlir/Interfaces/SideEffectInterfaces.td"   // Pure
include "mlir/Interfaces/InferTypeOpInterface.td"   // SameOperandsAndResultType
include "mlir/IR/BuiltinTypes.td"                   // TensorOf, F64
include "mlir/IR/CommonAttrConstraints.td"          // ElementsAttr

// ---- Toy 方言 ----
def Toy_Dialect : Dialect {
  let name = "toy";
  let cppNamespace = "::mlir::toy";
  let summary = "Toy 语言方言（MLIR 教程）";
}

// ---- Toy Op 基类 ----
class Toy_Op<string mnemonic, list<Trait> traits = []> :
    Op<Toy_Dialect, mnemonic, traits>;

// ---- toy.constant：张量常量 ----
// 属性 value 是 ElementsAttr（密集元素），结果一个 f64 张量。Pure = 无副作用。
def ConstantOp : Toy_Op<"constant", [Pure]> {
  let summary = "张量常量";
  let arguments = (ins ElementsAttr:$value);
  let results = (outs TensorOf<[F64]>:$result);
  // 让结果类型从 value 属性推导。
  let builders = [
    OpBuilder<(ins "ElementsAttr":$value), [{
      auto type = RankedTensorType::get(value.getType().getShape(),
                                        value.getType().getElementType());
      build($_builder, $_state, type, value);
    }]>
  ];
  let assemblyFormat = "$value attr-dict `:` type($result)";
}

// ---- toy.add：逐元素加 ----
def AddOp : Toy_Op<"add", [Pure, SameOperandsAndResultType]> {
  let summary = "逐元素加";
  let arguments = (ins TensorOf<[F64]>:$lhs, TensorOf<[F64]>:$rhs);
  let results = (outs TensorOf<[F64]>:$result);
  let assemblyFormat = "$lhs `,` $rhs attr-dict `:` type($result)";
}

// ---- toy.print：打印张量 ----
def PrintOp : Toy_Op<"print"> {
  let summary = "打印张量";
  let arguments = (ins TensorOf<[F64]>:$input);
  let assemblyFormat = "$input attr-dict `:` type($input)";
}

// ---- toy.return：函数返回 ----
def ReturnOp : Toy_Op<"return", [Terminator]> {
  let summary = "函数返回";
  let arguments = (ins Variadic<TensorOf<[F64]>>:$input);
  let assemblyFormat = "($input^ `:` type($input))? attr-dict";
}
