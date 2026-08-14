# 第 4 章：JIT 执行 + 优化

## 这一章学什么

上一章我们把代码编译成 LLVM IR，但只是打印出来。这一章做两件大事：

1. **JIT（Just-In-Time 编译）**：把 IR 编译成机器码并立即执行，让你在 REPL 里输入
   `fib(10)` 就能看到结果 `55`。这是 Kaleidoscope 最爽的一章。
2. **优化**：用 LLVM 的 pass 管理器对 IR 跑优化（常量折叠、指令合并等），
   生成的 IR 更短更高效。

## 核心概念

### JIT 是怎么工作的
LLVM 的 `orc::LLJIT` 把 Module 里的函数编译成机器码，放进内存，
返回一个函数指针，你直接调用就行。对顶层表达式 `1 + 2 * 3;`，我们：
1. 把它包成匿名函数 `__anon_expr()`；
2. JIT 编译它；
3. 调用拿到返回值；
4. 打印结果，然后从 Module 里删掉这个匿名函数（保持 Module 干净）。

### 优化 pass
`FunctionPassManager` 管理一组作用于单个函数的优化 pass。我们加：
- `PromotePass`（mem2reg，第 7 章详细讲）
- `InstCombine`（指令合并，如 `x+0` → `x`）
- `Reassociate`（重排运算次序，利于常量折叠）
- `GVN`（全局值编号，消除冗余计算）

优化后，`def test(x) (1+2)*x;` 这样的代码会被折叠成 `3*x`，IR 变得超短。

## 怎么运行

```bash
cd kaleidoscope/ch4_jit
cmake -B build -G Ninja && ninja -C build
./build/ch4
```
然后在 REPL 里输入：
```
def fib(x) if x < 3 then 1 else fib(x-1) + fib(x-2);
fib(10);
```
会输出 `= 55`。

也可以：
```
extern sin(x);
def cos(x) ...  # 假设你想调 sin
```

## 代码导读

- `Codegen.h/.cpp`：在 ch3 基础上加 `FunctionPassManager`，codegen 后跑优化。
- `JIT.h/.cpp`：**本章核心**——封装 `orc::LLJIT`，提供 `JIT::compile()` 和 `getFunction()`。
- `AST.cpp`：基本不变（codegen 逻辑一样），但 CallExprAST 里调用未定义函数时会去 JIT 里找
  （这样 `fib` 递归调用能找到前面定义的 `fib`）。
- `main.cpp`：顶层表达式 codegen 后调 JIT 执行，打印结果。

## 概念：为什么需要"JIT 里找函数"？

Kaleidoscope 是交互式的：你先 `def fib(x) ...`，然后 `fib(10)`。
`fib` 的函数体里又调 `fib`（递归）。第一次 codegen `fib` 时，`Module` 里还没注册它，
`CreateCall` 找不到就会出错。解决：CallExprAST 先查 Module，没找到就查 JIT（已编译的），
把 JIT 里的函数地址"注册"进 Module 当外部函数声明，这样就能链接上。
