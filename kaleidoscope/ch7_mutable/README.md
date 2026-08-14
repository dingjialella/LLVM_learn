# 第 7 章：可变变量（mutable variables）

## 这一章学什么

到目前为止 Kaleidoscope 的变量都是**只读**的（函数参数 + 循环变量）。
这一章加入 `var/in` 语法，支持**局部可变变量**，能写赋值、循环累加等。

```
def fib(x)
  var a = 1, b = 1, c = 0 in
    (for i = 3, x, 1 in
       var t = c in
         (c = a + b; a = b; b = t);
     c);
fib(10);   # 迭代版 fib，应得 55
```

## 核心概念：SSA 与 alloca

### 为什么可变变量在 LLVM IR 里是个问题？
LLVM IR 是 **SSA**（静态单赋值）形式：每个变量只能被赋值一次。
但"可变变量"就是要多次赋值（`x = x + 1`）——直接在 SSA 里写很麻烦
（每次赋值得换一个新名字，还得用 PHI 节点串起来）。

### 解决方案：alloca + load/store
官方教程用一个聪明的办法绕开 SSA 的复杂性：
1. 用 `alloca` 在栈上分配一个内存槽（一个 double 的空间）。
2. 读变量：`load` 从内存槽读值。
3. 写变量：`store` 把值写进内存槽。
内存槽可以反复读写，所以"可变"在内存层面天然支持。

### mem2reg pass 把它变回 SSA
alloca/load/store 写起来简单，但生成的 IR 质量差（一堆内存操作）。
LLVM 的 **mem2reg**（PromotePass）优化能把 alloca 提升回 SSA 寄存器，
消除所有 load/store，生成高效代码。我们在第 4 章已经把它加进优化管道了，
所以第 7 章的代码经过优化后，alloca 全消失，变成漂亮的 SSA。

### 关键技巧：把 alloca 放在函数入口
所有局部变量的 alloca 都集中在函数入口基本块，这样 mem2reg 能轻松识别并提升它们。
（分散在各处的 alloca 不一定能被 mem2reg 提升。）

## 怎么运行

```bash
cd kaleidoscope/ch7_mutable
cmake -B build -G Ninja && ninja -C build
./build/ch7
```
试试：
```
# 可变变量：循环累加 1..10
def sumn(n)
  var i = 1, sum = 0 in
    (for i = 1, n, 1 in
       sum = sum + i;
     sum);
sumn(100);   # 应得 5050

# 迭代版 fib
def fib(x)
  var a = 1, b = 1, c = 0 in
    (for i = 3, x, 1 in
       var t = c in
         (c = a + b; a = b; b = t);
     c);
fib(10);     # 应得 55
```

## 代码导读

- `Lexer.h`：加 `tok_var` 关键字。
- `AST.h`：加 `VarExprAST`（var/in 表达式）和 `BinaryExprAST` 支持 `=` 赋值。
- `Parser.cpp`：加 `ParseVarExpr`；`=` 作为最低优先级二元运算符（= 1）。
- `AST.cpp`：
  - `VarExprAST::codegen`：在入口块 alloca 各变量，存初值，记进符号表（指向内存槽），
    codegen body 后删除变量。
  - `BinaryExprAST` 对 `=` 走特殊路径：左操作数必须是变量名，`store` 右值进它的内存槽。
  - `VariableExprAST::codegen`：从符号表拿到内存槽后 `load`。
- `Codegen.cpp`：加 `CreateEntryBlockAlloca` 辅助函数（在入口块插 alloca）。
- 优化管道（第 4 章的 mem2reg）会把 alloca 提升成 SSA 寄存器。

## 概念：为什么用 alloca 而不是直接 SSA？

直接手写 SSA 需要预先算好每个变量的所有定义点，并在控制流汇合处插 PHI 节点——
对人类来说太繁琐、易错。alloca/load/store 把"可变"降级成内存操作，
写起来像普通命令式语言，把"提升成 SSA"这个难活交给 LLVM 的 mem2reg pass。
这是 LLVM 前端的通用模式：Clang 也是这么处理 C 的局部变量的。
