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
  // 第 7 章：赋值时判断左操作数是不是变量。默认不是，只有 VariableExprAST 重写返回名字。
  virtual std::string getVarName() const { return ""; }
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
  const std::string &getName() const { return Name; }  // 第 7 章：赋值时要用名字
  std::string getVarName() const override { return Name; }  // 标记这是变量节点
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

// ---- 一元运算（第 6 章新增）----
// 语法：!expr 或 -expr（前置一元运算符）。
class UnaryExprAST : public ExprAST {
  char Opcode;  // 运算符字符
  std::unique_ptr<ExprAST> Operand;

public:
  UnaryExprAST(char Opcode, std::unique_ptr<ExprAST> Operand)
      : Opcode(Opcode), Operand(std::move(Operand)) {}
  llvm::Value *codegen() override;
};

// ---- var/in 表达式（第 7 章新增）----
// 语法：var name1 = expr1, name2 = expr2, ... in body
// 声明一组可变局部变量并赋初值，在 body 里用（可被重新赋值）。
class VarExprAST : public ExprAST {
  std::vector<std::pair<std::string, std::unique_ptr<ExprAST>>> VarNames;
  std::unique_ptr<ExprAST> Body;

public:
  VarExprAST(std::vector<std::pair<std::string, std::unique_ptr<ExprAST>>> VarNames,
             std::unique_ptr<ExprAST> Body)
      : VarNames(std::move(VarNames)), Body(std::move(Body)) {}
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
// 第 6 章扩展：支持运算符原型。
//   IsOperator：是不是运算符定义
//   Operator：运算符字符（如 '|', '!'）
//   Precedence：优先级（仅二元运算符有意义）
class PrototypeAST {
  std::string Name;
  std::vector<std::string> Args;
  bool IsOperator = false;
  unsigned Precedence = 0;  // 0 = 不是二元运算符或默认
  char Operator = 0;

public:
  PrototypeAST(const std::string &Name, std::vector<std::string> Args,
               bool IsOperator = false, unsigned Prec = 0, char Op = 0)
      : Name(Name), Args(std::move(Args)), IsOperator(IsOperator),
        Precedence(Prec), Operator(Op) {}
  const std::string &getName() const { return Name; }
  bool isUnaryOp() const { return IsOperator && Args.size() == 1; }
  bool isBinaryOp() const { return IsOperator && Args.size() == 2; }
  char getOperator() const { return Operator; }
  unsigned getPrecedence() const { return Precedence; }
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
