# 第 5 章：控制流（if/then/else + for）

## 这一章学什么

给 Kaleidoscope 加上**控制流**：`if/then/else` 条件表达式和 `for` 循环。
这一章深入 LLVM IR 的核心概念：**基本块、分支、PHI 节点**。

学完这章，递归函数 `fib` 才能真正跑起来（需要 `if` 做终止条件判断）。

## 核心概念

### 基本块（BasicBlock）
LLVM IR 里，函数由若干**基本块**组成。每个基本块是一串顺序执行的指令，
**只能从第一条进、从最后一条出**（末尾必须是分支或返回）。
控制流就是"在基本块之间跳来跳去"。

### 条件分支 CreateCondBr
`CreateCondBr(cond, thenBB, elseBB)` 生成一条条件跳转指令：
`cond` 为真跳 thenBB，为假跳 elseBB。
对应 IR：`br i1 %cond, label %then, label %else`。

### PHI 节点（φ 节点）—— SSA 的关键
LLVM IR 是 **SSA**（Static Single Assignment，静态单赋值）形式：每个变量只被赋值一次。
那 `if` 的两个分支各自算出一个值，merge 时怎么"合并"成一个变量？答案是 **PHI 节点**：
```
%iftmp = phi double [ %thenval, %then ], [ %elseval, %else ]
```
PHI 说："如果控制流从 then 块来，我的值是 thenval；从 else 块来，值是 elseval。"
PHI 是 SSA 处理控制流汇合的标准手段。

### for 循环
循环变量用 PHI 表示：第一次迭代从 preheader 来（初值），后续迭代从 loop 块自身来（i+step）。
循环条件用 CondBr，真则继续循环，假则跳出。

## 怎么运行

```bash
cd kaleidoscope/ch5_control_flow
cmake -B build -G Ninja && ninja -C build
./build/ch5
```
试试：
```
def fib(x) if x < 3 then 1 else fib(x-1) + fib(x-2);
fib(10);    # 应得 55
fib(20);    # 应得 6765

# for 循环：算 1+2+...+10
extern putchard(x);
def sumto(n)
  for i = 1, n, 1.0 in
    putchard(42);   # 打印 '*' 字符，循环 n 次
sumto(10);
```

## 代码导读

- `Lexer.h/.cpp`：加 `if/then/else/for/in` 关键字 token。
- `AST.h`：加 `IfExprAST`、`ForExprAST` 节点。
- `Parser.cpp`：加 `ParseIfExpr()`、`ParseForExpr()`，并在 `ParsePrimary` 里分派。
- `AST.cpp`：**本章核心**——`IfExprAST::codegen`（基本块 + CondBr + PHI）、
  `ForExprAST::codegen`（循环变量 PHI + 条件跳转）。
- 其余（JIT、优化、Codegen）同第 4 章。

## 概念：为什么 if 在 Kaleidoscope 里是表达式？

很多语言的 `if` 是语句（没有返回值）。Kaleidoscope 学 LISP/ML，把 `if` 做成**表达式**：
`if c then a else b` 整体返回一个值（a 或 b）。这让语法更统一（一切皆表达式），
codegen 也更直接（PHI 直接合并两个表达式的结果）。
