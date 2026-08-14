# 第 3 章：LLVM IR 代码生成

## 这一章学什么

这是真正开始用 LLVM 的一章。我们把上一章的 AST **翻译成 LLVM IR**（中间表示）。

LLVM IR 是一种类似汇编但更高级的表示，是 LLVM 的核心——所有优化、代码生成都基于它。
学完这章你会理解：一段高级语言代码是怎么变成 LLVM IR 的。

## 核心概念

### LLVM 的几个基本对象
| 对象 | 作用 |
|------|------|
| `LLVMContext` | 上下文，所有 LLVM 对象的"容器"（线程隔离用）。一个程序通常一个。 |
| `Module` | 一个编译单元，包含若干函数、全局变量。类似一个 .c 文件。 |
| `IRBuilder` | 构造 IR 指令的工具，`CreateAdd`、`CreateFMul`、`CreateCall` 等。 |
| `Value` | 所有 IR 值的基类——一个常数、一个变量、一条指令的结果都是 Value。 |
| `Function` | 一个函数，由若干 BasicBlock 组成。 |
| `BasicBlock` | 基本块，一串顺序执行的指令，末尾以分支/返回结束。 |

### 符号表
`NamedValues` 是一个 `map<string, Value*>`，记录当前函数的参数（以及第 7 章的局部变量）。
codegen 遇到 `VariableExprAST` 时，去这里查 `x` 对应的 `Value*`。

### 类型系统
Kaleidoscope 只有 double，所以所有值都是 `Type::getDoubleTy()`。
这让第 3 章简单很多——不用处理类型推断。

## 怎么运行

```bash
cd kaleidoscope/ch3_codegen
cmake -B build -G Ninja && ninja -C build
# REPL：输入代码，它会打印生成的 LLVM IR
echo 'def fib(x) 1 + x * 2;' | ./build/ch3
```

你会看到类似这样的 IR 输出：
```
define double @fib(double %x) {
entry:
  %multmp = fmul double 2.000000e+00, %x
  %addtmp = fadd double 1.000000e+00, %multmp
  ret double %addtmp
}
```

读懂这些 IR 是本章的目标——`fmul` 是浮点乘，`fadd` 是浮点加，`%x` 是参数，
`@fib` 是函数，`entry:` 是基本块标签。

## 代码导读

- `AST.h`：和第 2 章一样（接口不变），但这一章实现了 codegen()。
- `AST.cpp`：**本章核心**——每个 AST 节点的 codegen() 实现。
- `Codegen.h/.cpp`：全局 LLVM 对象（Context、Module、Builder、NamedValues）和优化用的 PassManager。
- `main.cpp`：REPL，解析后调用 codegen()，然后 `Module->print()` 打印 IR。

## 概念：为什么 codegen 返回 Value*？

LLVM IR 里每条指令都"产生一个值"（即使是 void 也用一个特殊值表示）。
所以 codegen() 统一返回 `Value*`：`1` 返回一个 ConstantFP，`a+b` 返回那 add 指令本身。
父节点拿子节点的 Value* 去构造更大的表达式，自然组合。
