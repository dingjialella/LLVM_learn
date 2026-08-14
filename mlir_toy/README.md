# MLIR Toy 教程

这是官方 MLIR 教程 [*Toy Tutorial*](https://mlir.llvm.org/docs/Tutorials/Toy/) 的中文学习版。

MLIR（Multi-Level Intermediate Representation，多级中间表示）是 LLVM 生态里比 LLVM IR 更高层的
编译框架。它的核心思想是**用"方言"（Dialect）分层表示程序**：从高层语言特性（如 Tensor、Toy）一层层
lowering 到低层（arith、memref、LLVM dialect、LLVM IR），每层都能做对应的优化。

学这个教程你会理解：
- 什么是**方言**、**操作**（Op）、**类型**（Type）、**属性**（Attribute）
- 怎么用 **TableGen + ODS** 声明式地定义一个方言的 IR（而不是手写一堆 C++）
- 什么是 **pass**（变换/优化）、怎么写 pass
- 什么是 **lowering**（把高层方言翻译成低层方言）
- MLIR 怎么最终生成 LLVM IR 并执行

## 章节结构

| 章节 | 学什么 | 关键概念 |
|------|--------|----------|
| [ch1_toy_lang](ch1_toy_lang) | Toy 语言 lexer/parser/AST | 递归下降（复用 Kaleidoscope 经验） |
| [ch2_dialect](ch2_dialect) | 定义 Toy 方言 | TableGen、ODS、Op 定义、`mlir-tblgen` |
| [ch3_optimize](ch3_optimize) | MLIR pass + shape inference | Pass 框架、Op 重写、常量折叠 |
| [ch4_lowering](ch4_lowering) | Toy → 标准方言 lowering | DialectConversion、ConversionPattern |
| [ch5_codegen](ch5_codegen) | → LLVM dialect → LLVM IR | `mlir-translate`、`lli` 执行 |

## 怎么编译运行（在容器里）

MLIR 章节用 `mlir-tblgen-18`、`mlir-opt-18`、`mlir-translate-18`、`lli-18`。
```bash
cd mlir_toy/ch2_dialect
cmake -B build -G Ninja && ninja -C build
# 用 mlir-opt-18 跑 toy-toy pass，观察 IR 变化：
mlir-opt-18 --toy-parser 你的文件.toy --toy-shape-inference --print-ir
```

## Toy 语言长什么样

```
# Toy 语言：支持张量、函数、print
def main() {
  var a = [1, 2, 3];
  var b = a + a;
  print(b);
}
```

## 和 Kaleidoscope 的关系

Kaleidoscope 教你"怎么用 LLVM IR 编译一门语言"；Toy 教程教你"怎么用 MLIR 这套更现代的框架
编译一门（带张量的）语言"。两者互补：
- Kaleidoscope：手写 codegen，直接生成 LLVM IR，感受底层。
- Toy：用 MLIR 声明式定义 IR，分层 lowering，感受现代编译器框架的抽象层次。

建议先学完 Kaleidoscope 再看 Toy，很多概念（lexer/parser/AST）能直接迁移。
