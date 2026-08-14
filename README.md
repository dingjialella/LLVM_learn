# LLVM + MLIR 新手学习项目

从零开始学习 **LLVM** 和 **MLIR** 的中文教程项目。基于官方教程，**完全面向新手**，
代码忠实于官方实现 + 详细中文注释，每章都能独立编译运行。

- **LLVM 部分**：官方 *Kaleidoscope: Implementing a Language with LLVM*（7 章）
- **MLIR 部分**：官方 *Toy Tutorial*（进行中）

## 为什么做这个

网上学 LLVM/MLIR 的资料要么太官方（纯英文、假设你已懂编译原理）、要么太碎片。
这个项目把官方教程**拆成可运行的、带中文讲解的小步章节**，每章：
- 先讲概念（这章学什么、为什么需要）
- 再看代码（官方结构 + 逐行中文注释）
- 立即运行验证（编译跑通，看到结果）

让你能真正"搞会"，而不是看着教程发呆。

## 工具链

- **LLVM / MLIR 18.1.3**（Ubuntu 24.04 apt 提供，稳定 LTS 版本）
- **clang++ 18**、**cmake 3.28**、**ninja 1.11**
- 运行在 **Docker 容器**里（基于本地 Ubuntu 24.04 镜像，apt 装 LLVM/MLIR，无需联网下镜像）

## 怎么开始（3 步）

### 1. 装 VS Code + Dev Containers 扩展
- 装 [VS Code](https://code.visualstudio.com/)
- 装扩展 "Dev Containers"（`ms-vscode-remote.remote-containers`）
- 装 [Docker Desktop](https://www.docker.com/products/docker-desktop/) 并启动

### 2. 用 Dev Container 打开本项目
- VS Code 打开本文件夹
- `Ctrl+Shift+P` → `Dev Containers: Reopen in Container`
- VS Code 会自动用 `Dockerfile` 构建镜像（首次约 2-3 分钟，装 LLVM/MLIR 18）、
  启动容器、挂载项目目录到 `/workspace`

> 如果你的 Docker 拉镜像源坏了（国内常见），本项目 Dockerfile 基于本地已有镜像，
> apt 源切到华为云镜像，**不依赖 Docker Hub**，能绕开这个问题。

### 3. 编译运行某一章
容器里打开终端（`Ctrl+` `），例如跑第 5 章（控制流，递归 fib）：
```bash
cd kaleidoscope/ch5_control_flow
cmake -B build -G Ninja && ninja -C build
echo 'def fib(x) if x < 3 then 1 else fib(x-1) + fib(x-2);
fib(10);' | ./build/ch5
# 输出: = 55
```

或一键构建全部章节：
```bash
cmake -B build -G Ninja && ninja -C build
```

## 课程结构

### LLVM Kaleidoscope（7 章，已完成 ✅）

用一个玩具语言 Kaleidoscope，从词法分析一步步实现到 JIT 执行。
详见 [kaleidoscope/README.md](kaleidoscope/README.md)。

| 章节 | 学什么 |
|------|--------|
| [ch1_lexer](kaleidoscope/ch1_lexer) | 词法分析器：token、`gettok()` |
| [ch2_parser](kaleidoscope/ch2_parser) | AST + 递归下降 parser、运算符优先级爬升 |
| [ch3_codegen](kaleidoscope/ch3_codegen) | LLVM IR 代码生成：`IRBuilder`、Module、Value |
| [ch4_jit](kaleidoscope/ch4_jit) | JIT 执行 + 优化：`orc::LLJIT`、PassManager |
| [ch5_control_flow](kaleidoscope/ch5_control_flow) | 控制流：基本块、`if/then/else`、PHI 节点、`for` |
| [ch6_operators](kaleidoscope/ch6_operators) | 用户自定义运算符 |
| [ch7_mutable](kaleidoscope/ch7_mutable) | 可变变量：`alloca`/`load`/`store`、SSA、`mem2reg` |

### MLIR Toy（进行中 ⏳）

用 MLIR 框架编译一门带张量的玩具语言。
详见 [mlir_toy/README.md](mlir_toy/README.md)。

| 章节 | 学什么 | 状态 |
|------|--------|------|
| [ch1_toy_lang](mlir_toy/ch1_toy_lang) | Toy 语言 lexer/parser/AST | ✅ |
| [ch2_dialect](mlir_toy/ch2_dialect) | 定义 Toy 方言（TableGen/ODS） | ⏳ 进行中 |
| ch3_optimize | MLIR pass + shape inference | 🔲 |
| ch4_lowering | Toy → 标准方言 lowering | 🔲 |
| ch5_codegen | → LLVM dialect → LLVM IR 执行 | 🔲 |

## 版本管理

每章一个 git commit + tag（如 `ch5-control-flow`），你可以：
```bash
git checkout ch3-codegen      # 切到第 3 章的版本
git diff ch3-codegen ch4-jit -- kaleidoscope/  # 看第 3→4 章加了什么
```
对比相邻两章代码的差异，是理解"每章加了什么、为什么加"最好的方式。

## 前置知识

- **C++**：会读基本 C++（类、`std::unique_ptr`、模板）。不用精通，代码有注释。
- **编译原理概念**：知道"编译器大概分词法/语法/代码生成几步"即可，每章会讲具体概念。

## 目录结构

```
LLVM_test/
├── Dockerfile              # LLVM/MLIR 18 开发环境
├── .devcontainer/          # VS Code Devcontainer 配置
├── cmake/                  # LLVM.cmake / MLIR.cmake 构建辅助
├── kaleidoscope/           # LLVM 教程（7 章，每章独立）
│   └── chN_xxx/
│       ├── README.md       # 中文讲解
│       ├── *.h / *.cpp     # 源码（官方结构 + 中文注释）
│       └── CMakeLists.txt
├── mlir_toy/               # MLIR 教程（进行中）
└── examples/               # 示例 .k 文件
```

## 关于官方教程对照

代码结构忠实于官方：
- LLVM：[llvm.org/docs/tutorial/MyFirstLanguageFrontend](https://llvm.org/docs/tutorial/MyFirstLanguageFrontend/index.html)
- MLIR：[mlir.llvm.org/docs/Tutorials/Toy](https://mlir.llvm.org/docs/Tutorials/Toy/)

但用的是**现代 LLVM 18 API**（`orc::LLJIT`、`IRBuilder`、`std::unique_ptr` 管理所有权），
不是 2008 老教程的废弃 API。你可以对照官方原文阅读，每章 README 也指出关键差异。
