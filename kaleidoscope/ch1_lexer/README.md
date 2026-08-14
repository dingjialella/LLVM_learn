# 第 1 章：词法分析器 (Lexer)

## 这一章学什么

**词法分析**（lexical analysis，简称 lexing / scanning）是编译器的第一步：
把源代码的字符流切成一个个有意义的"单词"，叫 **token**。

比如对于 `def fib(x) 1 + x * 2;`，词法分析器输出：
```
[def] [fib] [(] [x] [)] [1] [+] [x] [*] [2] [;]
```

每个 token 带一个类型（是关键字？标识符？数字？运算符？），后续 parser 才好处理。

## Kaleidoscope 的 token 类型

| Token | 含义 | 例子 |
|-------|------|------|
| `tok_eof` | 输入结束 | — |
| `tok_def` | 关键字 `def` | `def fib(x)` |
| `tok_extern` | 关键字 `extern` | `extern sin(x)` |
| `tok_identifier` | 标识符（变量名/函数名） | `fib`, `x` |
| `tok_number` | 数字字面量 | `3.14`, `42` |
| 其它字符 | 运算符 / 括号等，直接返回 ASCII 码 | `+`, `(`, `;` |

## 怎么运行

```bash
cd kaleidoscope/ch1_lexer
cmake -B build -G Ninja && ninja -C build
echo 'def fib(x) 1 + x;' | ./build/ch1
```

每输入一行，它会把你打的字切成 token 打印出来。

## 关键代码导读

- `Lexer.h` / `Lexer.cpp`：词法分析器实现。
  - `gettok()`：核心函数，从输入读下一个 token。
  - `IdentifierStr` / `NumVal`：当前 token 附带的值（标识符名字 / 数字数值）。
- `main.cpp`：REPL 循环，不断调用 `gettok()` 打印结果。

## 概念：为什么运算符直接返回 ASCII？

Kaleidoscope 的运算符都是单字符（`+ - * / ( ) ; < >` 等），所以 `gettok()` 直接返回
那个字符的 ASCII 码当 token 值。parser 里用 `if (CurTok == '+')` 这样判断，简单直接。
多字符运算符（如 `==`、`<=`）等到第 6 章用户自定义运算符时再处理。
