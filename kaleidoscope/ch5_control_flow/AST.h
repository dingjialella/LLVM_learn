// =============================================================================
// 第 3 章：AST 声明 —— AST.h
// =============================================================================
// 和第 2 章的 AST 结构相同，但这一章真正实现 codegen()。
// =============================================================================
#ifndef KALEIDOSCOPE_AST_H
#define KALEIDOSCOPE_AST_H

#include <memory>
#include <string>
#include <vector>

#include "llvm/IR/Value.h"

namespace llvm {
class Function;
}

// ---- 表达式基类 ----
class ExprAST {
public:
  virtual ~ExprAST() = default;
  virtual llvm::Value *codegen() = 0;  // 翻译成 LLVM IR，返回产生的 Value
};

// ---- 数字字面量 ----
class NumberExprAST : public ExprAST {
  double Val;

public:
  NumberExprAST(double Val) : Val(Val) {}
  llvm::Value *codegen() override;
};

// ---- 变量引用 ----
class VariableExprAST : public ExprAST {
  std::string Name;

public:
  VariableExprAST(const std::string &Name) : Name(Name) {}
  llvm::Value *codegen() override;
};

// ---- 二元运算 ----
class BinaryExprAST : public ExprAST {
  char Op;
  std::unique_ptr<ExprAST> LHS, RHS;

public:
  BinaryExprAST(char Op, std::unique_ptr<ExprAST> LHS,
                std::unique_ptr<ExprAST> RHS)
      : Op(Op), LHS(std::move(LHS)), RHS(std::move(RHS)) {}
  llvm::Value *codegen() override;
};

// ---- 函数调用 ----
class CallExprAST : public ExprAST {
  std::string Callee;
  std::vector<std::unique_ptr<ExprAST>> Args;

public:
  CallExprAST(const std::string &Callee,
              std::vector<std::unique_ptr<ExprAST>> Args)
      : Callee(Callee), Args(std::move(Args)) {}
  llvm::Value *codegen() override;
};

// ---- if/then/else 表达式 ----
// 语法：if cond then expr1 else expr2
// 注意 Kaleidoscope 里 if 是"表达式"（有返回值），不是语句。
class IfExprAST : public ExprAST {
  std::unique_ptr<ExprAST> Cond, Then, Else;

public:
  IfExprAST(std::unique_ptr<ExprAST> Cond, std::unique_ptr<ExprAST> Then,
            std::unique_ptr<ExprAST> Else)
      : Cond(std::move(Cond)), Then(std::move(Then)), Else(std::move(Else)) {}
  llvm::Value *codegen() override;
};

// ---- for 循环表达式 ----
// 语法：for i = start, end, step in body
//   start/end/step 是表达式，step 可省（默认 1）。
//   返回值是 0.0（Kaleidoscope 的 for 表达式只为副作用，比如累加到外部变量）。
class ForExprAST : public ExprAST {
  std::string VarName;
  std::unique_ptr<ExprAST> Start, End, Step, Body;

public:
  ForExprAST(const std::string &VarName, std::unique_ptr<ExprAST> Start,
             std::unique_ptr<ExprAST> End, std::unique_ptr<ExprAST> Step,
             std::unique_ptr<ExprAST> Body)
      : VarName(VarName), Start(std::move(Start)), End(std::move(End)),
        Step(std::move(Step)), Body(std::move(Body)) {}
  llvm::Value *codegen() override;
};

// ---- 函数原型 ----
class PrototypeAST {
  std::string Name;
  std::vector<std::string> Args;

public:
  PrototypeAST(const std::string &Name, std::vector<std::string> Args)
      : Name(Name), Args(std::move(Args)) {}
  const std::string &getName() const { return Name; }
  llvm::Function *codegen();
};

// ---- 完整函数定义 ----
class FunctionAST {
  std::unique_ptr<PrototypeAST> Proto;
  std::unique_ptr<ExprAST> Body;

public:
  FunctionAST(std::unique_ptr<PrototypeAST> Proto,
              std::unique_ptr<ExprAST> Body)
      : Proto(std::move(Proto)), Body(std::move(Body)) {}
  llvm::Function *codegen();
};

#endif  // KALEIDOSCOPE_AST_H
