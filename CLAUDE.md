# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 项目概述

这是一个面向新手的 LLVM + MLIR 中文学习教程项目。两部分：
- `kaleidoscope/`：LLVM Kaleidoscope 教程（7 章，C++），把玩具语言 Kaleidoscope 从词法分析实现到 JIT 执行。
- `mlir_toy/`：MLIR Toy 教程（进行中），用 MLIR 框架编译带张量的玩具语言。

代码忠实于官方教程，但用**现代 LLVM 18 API**，配中文注释。

## 环境

- 运行在 Docker 容器里（VS Code Devcontainer）。基于本地 Ubuntu 24.04 镜像，apt 装 LLVM/MLIR 18。
- 镜像 tag：`llvm-mlir-learn:dev`（由 `Dockerfile` 构建）。
- 工具：`clang++-18`、`llvm-config-18`、`mlir-tblgen-18`、`mlir-opt-18`、`cmake`、`ninja`。
- 容器用户 `vscode`（uid 1000），项目挂载到 `/workspace`。
- 国内网络：Dockerfile apt 源切到华为云镜像；GitHub HTTPS 可达（SSH 22 被墙，用 HTTPS push）。

## 常用命令

### 构建

```bash
# 一键构建全部章节（在容器 /workspace 下）
cmake -B build -G Ninja && ninja -C build

# 单独构建某一章
cd kaleidoscope/ch5_control_flow
cmake -B build -G Ninja && ninja -C build
```

构建产物：`build/kaleidoscope/chN_xxx/chN` 或单章的 `build/chN`。

### 运行测试

每章是 REPL，从 stdin 读 Kaleidoscope 代码：
```bash
echo 'def fib(x) if x < 3 then 1 else fib(x-1) + fib(x-2);
fib(10);' | build/kaleidoscope/ch5_control_flow/ch5
# = 55
```

### Docker 镜像

```bash
docker build -t llvm-mlir-learn:dev -f Dockerfile .
```
首次约 2-3 分钟。Dockerfile 里 `ldconfig /usr/lib/llvm-18/lib` 注册 MLIR 共享库路径——别删，否则运行 MLIR 程序要手动设 `LD_LIBRARY_PATH`。

## 架构

### 构建系统
- 顶层 `CMakeLists.txt` 加 `kaleidoscope/` 和 `mlir_toy/` 子目录。
- `cmake/LLVM.cmake`：用 `llvm-config-18` 拿编译/链接参数（`LLVM_CXXFLAGS_LIST` / `LLVM_LINK_FLAGS_LIST`）。**自包含**，不依赖被 include 的位置。
- `cmake/MLIR.cmake`：`mlir-tblgen-18` 路径 + MLIR 库（`-lMLIR -lLLVM-18`）。
- 每章 `CMakeLists.txt` 自包含（有 `cmake_minimum_required` + `project`），支持单独构建。
- 本环境 LLVM 是**单个共享库** `libLLVM-18.so`（`llvm-config --libs all` 返回 `-lLLVM-18`），链接简单，不用逐个列组件。

### Kaleidoscope 章节演进（每章在前一章基础上加东西）
- ch1 Lexer：`Lexer.h/.cpp`，`gettok()`。
- ch2 Parser：加 `AST.h`、`Parser.h/.cpp`，递归下降 + 优先级爬升（`ParseBinOpRHS`）。
- ch3 Codegen：加 `Codegen.h/.cpp`（全局 `LLVMContext`/`Module`/`IRBuilder`/`NamedValues`），实现各 AST 节点 `codegen()`。
- ch4 JIT：加 `JIT.h/.cpp`（`orc::LLJIT`）、`FunctionPassManager`→`ModulePassManager`。
- ch5 Control Flow：加 `IfExprAST`/`ForExprAST`，codegen 用基本块 + `CreateCondBr` + PHI。
- ch6 Operators：加 `UnaryExprAST`/`VarExprAST`，`ParsePrototype` 支持 `binary`/`unary`。
- ch7 Mutable：加 `VarExprAST`（var/in）、`alloca`/`load`/`store`，`CreateEntryBlockAlloca`。

每章复制前一章的所有文件再增量改，所以 ch7 包含完整演进后的所有代码。

### MLIR Toy
- ch1：纯 C++ Toy 语言 lexer/parser/AST（无 MLIR）。
- ch2（WIP，未加入构建）：`ToyOps.td`（TableGen/ODS 定义方言）+ `ToyDialect`/`Ops`/`MLIRGen`。TableGen 生成代码的 MLIR 18 头文件集成待解决。

## 关键技术点（LLVM 18 与老教程的差异，已适配）

### JIT（ch4-ch7）
- 用 `orc::LLJIT` + `JITTargetMachineBuilder::detectHost()`（老教程的 `KaleidoscopeJIT` 已废弃）。
- `main` 里必须调 `InitializeNativeTarget()` / `InitializeNativeTargetAsmPrinter()` / `InitializeNativeTargetAsmParser()`，否则 "no targets are registered"。
- 顶层表达式 module 用独立 `ResourceTracker`，执行完 `removeModule`——否则多次 `__anon_expr` 同名符号冲突（已修复的 bug，见 commit `63dc202`）。
- `LLJIT::lookup(JD, name)` 返回 `Expected<ExecutorAddr>`，`.getValue()` 取地址。

### 优化 pass（ch4+）
- 用 `PassBuilder` + 文本 pipeline：`function(mem2reg,instcombine,reassociate,gvn,simplifycfg)`。
- **必须** `crossRegisterProxies(LAM, FAM, CGAM, MAM)`——否则函数级 pass 找模块级分析时空指针崩溃。
- 在 `addModule` 交给 JIT **之前**对 Module 跑 `OptimizeModule()`，**不要**在 `codegen()` 内部跑（Builder 插入点还指向当前块，跑 pass 会改 IR 导致悬空）。
- trait 名：MLIR 18 用 `Pure`（不是老教程的 `NoSideEffect`）。

### MLIR 18 TableGen
- `SameOperandsAndResultType` 在 `mlir/Interfaces/InferTypeOpInterface.td`。
- `Pure` 在 `mlir/Interfaces/SideEffectInterfaces.td`。
- `ElementsAttr` 约束在 `mlir/IR/CommonAttrConstraints.td`（不要用 `DenseElementsAttr` td 名，会 include 冲突）。
- `TensorOf`/`F64` 在 `mlir/IR/BuiltinTypes.td`。
- 生成的 `Ops.h.inc` 需要额外 include `InferTypeOpInterface.h`、`BytecodeOpInterface.h` 等（ch2 待解决点）。

## 测试验证

端到端测试脚本（在容器里跑）验证 7 章：
- ch1: lexer 切分 token
- ch2: `1 + 2 * 3` 解析成 `+(1, *(2,3))`
- ch3: `fib` 生成 `fmul`/`fadd`/`ret` IR
- ch4: `1+2*3=7`，`doubleit(21)=42`，多次表达式无重复符号错误
- ch5: `fib(10)=55`，`fib(20)=6765`，IR 含 `phi`
- ch6: `1|2|3=6`（自定义 `binary|`），`!5=-5`（自定义 `unary!`）
- ch7: `var a=x in (a=a*2)` 正确，优化后 IR 无 `alloca`（mem2reg 生效）

## 注意事项

- `.gitattributes` 强制 LF 换行（容器是 Linux，Windows checkout 也保持 LF）。
- `build/` 在 `.gitignore` 里，别提交。
- 在 Windows bind-mount 上做章级独立构建有时撞 Docker Desktop 的 `pkgRedirects` cmake 错；用顶层 `/workspace/build` 构建（可靠），或把源码拷到容器内 `/tmp` 构建。
- 提交规范：`feat(kaleidoscope): 第N章 ...` / `feat(mlir): ...` / `fix(...)` / `chore:`，每章一个 commit + tag。
- 提交结尾加 `Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>`。
