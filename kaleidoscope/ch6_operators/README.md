# 第 6 章：用户自定义运算符

## 这一章学什么

让用户能**自定义二元运算符**和**一元运算符**，并指定优先级。
比如：
```
def binary : 1 (x y) y;          # 定义 ':' 为最低优先级(1)运算，返回右值
def binary | 40 (x y) x + y;     # 自定义 '|' 等同加法
def unary ! (x) 0 - x;           # 一元 '!' 取负
```

这章展示 Kaleidoscope 的扩展性——语言本身的语法能被用户扩展。

## 核心概念

### 二元运算符定义语法
`def binary OP PREC (params) body`
- `OP` 是一个运算符字符（如 `:` `|`）。
- `PREC` 是优先级数字（越大越先算）。
- 然后像普通函数一样有参数列表和函数体。
定义后，`a : b` 就等价于调用这个函数。

### 优先级表动态扩展
parser 的 `BinopPrecedence` 表原来是固定的，这一章允许定义运算符时往里加新条目，
后续 `ParseBinOpRHS` 就能用新优先级解析。

### 一元运算符
`def unary OP (x) body`。parser 在 `ParsePrimary` 里识别前置一元运算符：
看到 `!x`，解析成 `UnaryExprAST('!', ParsePrimary())`。

## 怎么运行

```bash
cd kaleidoscope/ch6_operators
cmake -B build -G Ninja && ninja -C build
./build/ch6
```
试试：
```
def binary : 1 (x y) y;   # ':' 最低优先级，返回右值
def binary | 40 (x y) x + y;
1 | 2 | 3;                # 应得 6

def unary ! (x) 0 - x;    # 取负
!5;                       # 应得 -5

# 用自定义运算符写逻辑
def binary > 10 (x y) x < y;   # '>' 定义成 '<'（玩具示例）
1 > 2;                    # 等价 1 < 2，返回 1.0
```

## 代码导读

- `Lexer`：基本不变（运算符还是单字符）。
- `Parser.cpp`：
  - `ParsePrototype` 支持 `binary`/`unary` 前缀，解析运算符和优先级。
  - `ParseUnary`（新增）解析前置一元运算符，`ParsePrimary` 分派到它。
  - 定义二元运算符后往 `BinopPrecedence` 加条目。
- `AST.h`：加 `UnaryExprAST` 节点。
- `AST.cpp`：`UnaryExprAST::codegen`；`BinaryExprAST::codegen` 支持用户自定义运算符
  （通过名字 `"binary"` + 运算符字符查 Module 里的函数）。

## 概念：自定义运算符 vs 内置运算符

内置的 `+ - * /` 是 codegen 时直接生成 LLVM 指令（`CreateFAdd` 等）。
用户自定义的运算符其实是**普通函数**，名字约定为 `binary` + 运算符字符（如 `binary|`）。
`BinaryExprAST::codegen` 时：先查是不是内置运算符，不是就按函数调用处理。
这种"语法糖 = 函数调用"的模式很多语言在用（如 Haskell、Swift 的运算符）。
