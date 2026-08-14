# 第 2 章：语法分析器 + AST

## 这一章学什么

上一章我们把源代码切成了 token 流。这一章做两件事：

1. **定义 AST**（抽象语法树）：用 C++ 类表示 Kaleidoscope 程序的结构。
   比如表达式 `1 + x * 2` 变成一棵树：
   ```
        (+)
       /   \
      1    (*)
          /   \
         x     2
   ```
2. **写 parser**：把 token 流按语法规则组装成 AST。

parser 用 **递归下降**（recursive descent）方法——为每种语法结构写一个函数，
函数之间互相调用，自然形成递归（比如表达式里可以嵌套表达式）。

## AST 节点类型

| 类 | 表示 | 例子 |
|----|------|------|
| `ExprAST` | 所有表达式的基类 | — |
| `NumberExprAST` | 数字字面量 | `3.14` |
| `VariableExprAST` | 变量引用 | `x` |
| `BinaryExprAST` | 二元运算 | `a + b` |
| `CallExprAST` | 函数调用 | `fib(10)` |
| `PrototypeAST` | 函数原型（名字 + 参数列表） | `fib(x)` |
| `FunctionAST` | 完整函数定义（原型 + 函数体） | `def fib(x) ...;` |

## 运算符优先级爬升（核心概念）

表达式里有 `+` `*` 等运算符，怎么处理优先级（`*` 比 `+` 先算）？

官方教程用一个优雅的方法：`ParseBinOpRHS` 函数接收一个"当前最低优先级"参数，
循环读取后续运算符：只要下一个运算符优先级 >= 当前优先级，就把它并进左子树，
否则返回。这叫 **运算符优先级爬升**（precedence climbing），比写一堆递归规则清晰得多。

默认优先级：
```
'=' 最低
'<' 10
'+' 20
'-' 20
'*' 40
'/' 40
```
数字越大优先级越高（越先算）。

## 怎么运行

```bash
cd kaleidoscope/ch2_parser
cmake -B build -G Ninja && ninja -C build
echo 'def fib(x) 1 + x * 2;' | ./build/ch2
```

这一章还不生成代码，只是把 parser 结果"打印"出来（用一种简化的 dump 格式），
让你看到 AST 长什么样。下一章才真正生成 LLVM IR。

## 代码导读

- `Lexer.h/.cpp`：复用第 1 章的词法分析器。
- `AST.h`：所有 AST 节点类的声明。
- `Parser.h/.cpp`：递归下降 parser。
  - `getNextToken()`：读一个 token 缓存到 `CurTok`。
  - `ParseNumberExpr()` / `ParseParenExpr()` / `ParseIdentifierExpr()`：解析基本表达式。
  - `ParsePrimary()`：根据当前 token 分派到上面三个。
  - `ParseBinOpRHS()`：优先级爬升，处理二元运算符。
  - `ParseExpression()`：表达式入口 = ParsePrimary + ParseBinOpRHS。
  - `ParsePrototype()` / `ParseDefinition()` / `ParseExtern()` / `ParseTopLevelExpr()`：函数定义/声明/顶层表达式。
- `main.cpp`：REPL，不断解析并 dump AST。
