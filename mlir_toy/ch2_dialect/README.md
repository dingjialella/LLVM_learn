# 第 2 章：定义 Toy 方言（TableGen + ODS）—— 进行中 (WIP)

> ⚠️ **本章尚未完成，未加入顶层构建。** TableGen 定义（`ToyOps.td`）已验证可用，
> `mlir-tblgen-18` 能成功生成 Op 的 C++ 代码；但 MLIR 18 apt 包里生成的 `Ops.h.inc`
> 需要一组较繁的头文件 include 才能编译，集成尚在调试。代码先保留在此目录。

## 这一章学什么（计划）

用 **TableGen + ODS** 声明式地定义一个**方言**（Dialect）和它的**操作**（Op），
然后用 `mlir-tblgen` 自动生成 C++ 代码。再把第 1 章的 AST 翻译成 MLIR 的 Toy 方言 IR。

## 已验证可用的部分

`ToyOps.td` 的 TableGen 定义能成功生成 C++ Op 类（`ConstantOp`/`AddOp`/`PrintOp`/`ReturnOp`）：
```bash
mlir-tblgen-18 --gen-op-decls ToyOps.td -I /usr/lib/llvm-18/include  # 生成 Ops.h.inc
mlir-tblgen-18 --gen-op-defs  ToyOps.td -I /usr/lib/llvm-18/include  # 生成 Ops.cpp.inc
```
可以学到 ODS 怎么声明一个 Op（操作数、结果、属性、trait、assemblyFormat）。

## 待解决

把生成的 `Ops.h.inc` 集成进 C++ 编译——需要补齐 `InferTypeOpInterface.h`、
`BytecodeOpInterface.h` 等 MLIR 18 头文件，或改用纯手工 C++ Op 定义（需对齐 MLIR 18 的 trait 名）。
