# 第 1 章：Toy 语言（lexer/parser/AST）

## 这一章学什么

MLIR 教程用一个叫 **Toy** 的玩具语言做例子。它比 Kaleidoscope 多了：
- **张量**（多维数组）：`var a = [1, 2, 3];`
- **print** 语句
- 类型更丰富（有显式类型）

这一章**不涉及 MLIR**，只把 Toy 语言的 lexer、parser、AST 搭起来——和 Kaleidoscope 前 2 章是同一套路。
有了 AST，下一章才开始用 MLIR 定义方言、把 AST 翻译成 MLIR IR。

## Toy 语言语法

```
# 注释用 # 开头
def main() {
  var a = [1, 2, 3];        # 1x3 张量
  var b<2, 3> = [1, 2, 3, 4, 5, 6];  # 2x3 张量（显式形状）
  var c = a + a;            # 逐元素加
  print(c);
}
```

支持：
- `def name(args) { ... }` 函数定义
- `var name = expr;` / `var name<shape> = expr;` 变量声明
- `print(expr);` 打印
- 字面量张量 `[1, 2, 3]`
- 算术 `+ - *`
- 函数调用 `foo(args)`

## 怎么运行

```bash
cd mlir_toy/ch1_toy_lang
cmake -B build -G Ninja && ninja -C build
./build/toy_ch1 < examples/simple.toy
```
它会把 Toy 程序解析成 AST 并 dump 出来（这一章还不生成任何 IR）。

## 代码导读

- `Lexer.h/.cpp`：Toy 词法分析器（比 Kaleidoscope 多了 `[` `]` `<` `>` `{` `}` 等）。
- `AST.h`：Toy 的 AST 节点（Module、Function、VarDecl、Expr、Print、LiteralTensor 等）。
- `Parser.h/.cpp`：递归下降 parser。
- `main.cpp`：读文件、解析、dump AST。

## 概念：为什么先写 AST 再碰 MLIR？

MLIR 不是凭空生成的——你得先有自己的语言表示（AST），再写一个"翻译器"
把 AST 变成 MLIR IR。这和 Kaleidoscope 第 3 章（把 AST 变成 LLVM IR）是同一模式，
只是目标从 LLVM IR 换成了 MLIR dialect IR。
