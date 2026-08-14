# LLVM Kaleidoscope 教程

这是官方 LLVM 教程 [*Kaleidoscope: Implementing a Language with LLVM*](https://llvm.org/docs/tutorial/MyFirstLanguageFrontend/index.html) 的中文学习版。

我们用一个玩具语言 **Kaleidoscope**（简写 `.k`），从零开始一步步实现：
**词法分析 → 语法分析 → AST → LLVM IR 代码生成 → 优化 → JIT 执行**。

## 章节结构（每章都能单独编译运行）

| 章节 | 学什么 | 关键概念 |
|------|--------|----------|
| [ch1_lexer](ch1_lexer) | 词法分析器 | token、`gettok()`、逐字符识别 |
| [ch2_parser](ch2_parser) | 语法分析 + AST | 递归下降、运算符优先级爬升、AST 节点 |
| [ch3_codegen](ch3_codegen) | LLVM IR 代码生成 | `IRBuilder`、Module、Value、符号表 |
| [ch4_jit](ch4_jit) | JIT 执行 + 优化 | `orc::LLJIT`、`FunctionPassManager` |
| [ch5_control_flow](ch5_control_flow) | 控制流 | `if/then/else`、基本块、PHI 节点、`for` |
| [ch6_operators](ch6_operators) | 用户自定义运算符 | 扩展 parser + codegen |
| [ch7_mutable](ch7_mutable) | 可变变量 | `alloca`/`load`/`store`、SSA、`mem2reg` |

## 怎么编译运行（在容器里）

```bash
# 进入某一章，比如第 3 章
cd kaleidoscope/ch3_codegen
cmake -B build -G Ninja      # 生成构建文件
ninja -C build               # 编译
./build/ch3                  # 跑 REPL，输入 Kaleidoscope 代码
```

也可以用管道喂示例代码：
```bash
./build/ch3 < examples/fib.k
```

## Kaleidoscope 语言长什么样

```
# 定义函数
def fib(x)
  if x < 3 then
    1
  else
    fib(x-1) + fib(x-2);

# 调用
fib(10);
```

就这么简单——支持函数定义、函数调用、二元运算、`if/then/else`、`for` 循环、用户自定义运算符。

## 学习建议

1. **按顺序读**，每章都建立在前一章的基础上。
2. 每章先读 `README.md`（中文讲解概念），再看代码（有中文行内注释）。
3. 用 `git checkout` 切到任意一章的 tag，对比前后两章代码的差异——这是理解"加了什么、为什么加"最好的方式。
4. 改改代码、加点 print、故意写错看看报什么错，是最好的学习方式。
