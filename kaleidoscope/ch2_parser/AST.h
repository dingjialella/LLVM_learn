// =============================================================================
// 第 2 章：AST（抽象语法树）—— AST.h
// =============================================================================
// 用 C++ 类表示 Kaleidoscope 程序的结构。parser 产出这些节点，后续 codegen 消费它们。
//
// 设计要点（官方教程）：
// - 所有表达式节点继承自 ExprAST，函数原型/定义分别是 PrototypeAST/FunctionAST。
// - 用 std::unique_ptr 管理所有权：一个节点独占它的子节点，析构时自动释放。
//   （这是现代 C++ 写法，比官方老版本的裸指针更安全。）
// =============================================================================
#ifndef KALEIDOSCOPE_AST_H
#define KALEIDOSCOPE_AST_H

#include <memory>
#include <string>
#include <vector>

#include "llvm/IR/Value.h"  // 第 3 章的 codegen 会用到 llvm::Value；这里先包含以保持接口稳定。
                             // 第 2 章只是 parse + dump，不真正生成 Value。

// 前向声明 Codegen 上下文（第 3 章实现），让 codegen() 能声明返回 llvm::Value*。
namespace llvm {
class Value;
}

// ---- 表达式基类 ----
// 所有表达式节点的公共接口。codegen() 在第 3 章实现，这里返回 nullptr 占位。
class ExprAST {
public:
  virtual ~ExprAST() = default;
  virtual llvm::Value *codegen() = 0;  // 把这个 AST 节点编译成 LLVM Value（第 3 章）
  virtual void dump(int indent = 0) const = 0;  // 打印 AST 结构（第 2 章用，方便调试）
};

// ---- 数字字面量 ----
// 例如 `3.14`。就存一个 double。
class NumberExprAST : public ExprAST {
  double Val;

public:
  NumberExprAST(double Val) : Val(Val) {}
  llvm::Value *codegen() override;
  void dump(int indent = 0) const override;
};

// ---- 变量引用 ----
// 例如 `x`。存变量名。
class VariableExprAST : public ExprAST {
  std::string Name;

public:
  VariableExprAST(const std::string &Name) : Name(Name) {}
  llvm::Value *codegen() override;
  void dump(int indent = 0) const override;
};

// ---- 二元运算 ----
// 例如 `a + b`。存运算符和左右操作数。
// Op 是运算符字符（如 '+'），LHS/RHS 是左右子表达式。
class BinaryExprAST : public ExprAST {
  char Op;
  std::unique_ptr<ExprAST> LHS, RHS;

public:
  BinaryExprAST(char Op, std::unique_ptr<ExprAST> LHS,
                std::unique_ptr<ExprAST> RHS)
      : Op(Op), LHS(std::move(LHS)), RHS(std::move(RHS)) {}
  llvm::Value *codegen() override;
  void dump(int indent = 0) const override;
};

// ---- 函数调用 ----
// 例如 `fib(10, x)`。存被调函数名和实参列表。
class CallExprAST : public ExprAST {
  std::string Callee;
  std::vector<std::unique_ptr<ExprAST>> Args;

public:
  CallExprAST(const std::string &Callee,
              std::vector<std::unique_ptr<ExprAST>> Args)
      : Callee(Callee), Args(std::move(Args)) {}
  llvm::Value *codegen() override;
  void dump(int indent = 0) const override;
};

// ---- 函数原型（签名）----
// 例如 `fib(x, y)`。存函数名和形参名列表。
// 原型不含函数体，extern 声明只需要原型，函数定义 = 原型 + 函数体。
class PrototypeAST {
  std::string Name;
  std::vector<std::string> Args;

public:
  PrototypeAST(const std::string &Name, std::vector<std::string> Args)
      : Name(Name), Args(std::move(Args)) {}
  const std::string &getName() const { return Name; }
  llvm::Function *codegen();  // 第 3 章实现
  void dump(int indent = 0) const;
};

// ---- 完整函数定义 ----
// 例如 `def fib(x) 1 + x;`。 = 原型 + 函数体（一个表达式）。
class FunctionAST {
  std::unique_ptr<PrototypeAST> Proto;
  std::unique_ptr<ExprAST> Body;

public:
  FunctionAST(std::unique_ptr<PrototypeAST> Proto,
              std::unique_ptr<ExprAST> Body)
      : Proto(std::move(Proto)), Body(std::move(Body)) {}
  llvm::Function *codegen();  // 第 3 章实现
  void dump(int indent = 0) const;
};

#endif  // KALEIDOSCOPE_AST_H
