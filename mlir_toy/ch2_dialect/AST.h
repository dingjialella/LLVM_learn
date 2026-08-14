// =============================================================================
// Toy 语言 AST —— AST.h
// =============================================================================
#ifndef TOY_AST_H
#define TOY_AST_H

#include <memory>
#include <string>
#include <vector>

// 形状：张量的各维大小，如 [2, 3] 表示 2x3。
using Shape = std::vector<int64_t>;

// AST 节点种类（用于 MLIRGen dispatch）。
enum class ASTKind {
  Number, Literal, Variable, Binary, Paren, Call, VarDecl, Print, Return
};

// ---- 表达式基类 ----
class ExprAST {
  ASTKind Kind;

public:
  ExprAST(ASTKind Kind) : Kind(Kind) {}
  virtual ~ExprAST() = default;
  ASTKind getKind() const { return Kind; }
  virtual void dump(int indent = 0) const = 0;
};

// 数字字面量（单个数，本质是 1x1 张量）。
class NumberExprAST : public ExprAST {
  double Val;

public:
  NumberExprAST(double Val) : ExprAST(ASTKind::Number), Val(Val) {}
  void dump(int i = 0) const override;
};

// 张量字面量：[1, 2, 3] 或 [[1,2],[3,4]]。
class LiteralExprAST : public ExprAST {
  std::vector<std::unique_ptr<ExprAST>> Values;  // 元素（嵌套时是 LiteralExprAST）
  Shape Dimensions;                              // 形状

public:
  LiteralExprAST(std::vector<std::unique_ptr<ExprAST>> V, Shape Dims)
      : ExprAST(ASTKind::Literal), Values(std::move(V)), Dimensions(std::move(Dims)) {}
  void dump(int i = 0) const override;
};

// 变量引用。
class VariableExprAST : public ExprAST {
  std::string Name;

public:
  VariableExprAST(const std::string &Name) : ExprAST(ASTKind::Variable), Name(Name) {}
  void dump(int i = 0) const override;
};

// 二元运算：a + b 等。
class BinaryExprAST : public ExprAST {
  char Op;
  std::unique_ptr<ExprAST> LHS, RHS;

public:
  BinaryExprAST(char Op, std::unique_ptr<ExprAST> LHS, std::unique_ptr<ExprAST> RHS)
      : ExprAST(ASTKind::Binary), Op(Op), LHS(std::move(LHS)), RHS(std::move(RHS)) {}
  void dump(int i = 0) const override;
};

// 括号表达式。
class ParenExprAST : public ExprAST {
  std::unique_ptr<ExprAST> Child;

public:
  ParenExprAST(std::unique_ptr<ExprAST> Child) : ExprAST(ASTKind::Paren), Child(std::move(Child)) {}
  void dump(int i = 0) const override;
};

// 函数调用。
class CallExprAST : public ExprAST {
  std::string Callee;
  std::vector<std::unique_ptr<ExprAST>> Args;

public:
  CallExprAST(const std::string &Callee, std::vector<std::unique_ptr<ExprAST>> Args)
      : ExprAST(ASTKind::Call), Callee(Callee), Args(std::move(Args)) {}
  void dump(int i = 0) const override;
};

// 变量声明：var name<shape> = expr;
class VarDeclExprAST : public ExprAST {
  std::string Name;
  Shape ShapeDims;
  std::unique_ptr<ExprAST> InitVal;

public:
  VarDeclExprAST(const std::string &Name, Shape Dims, std::unique_ptr<ExprAST> Init)
      : ExprAST(ASTKind::VarDecl), Name(Name), ShapeDims(std::move(Dims)), InitVal(std::move(Init)) {}
  void dump(int i = 0) const override;
};

// print(expr);
class PrintExprAST : public ExprAST {
  std::unique_ptr<ExprAST> Expr;

public:
  PrintExprAST(std::unique_ptr<ExprAST> Expr) : ExprAST(ASTKind::Print), Expr(std::move(Expr)) {}
  void dump(int i = 0) const override;
};

// return expr;
class ReturnExprAST : public ExprAST {
  std::unique_ptr<ExprAST> Expr;

public:
  ReturnExprAST(std::unique_ptr<ExprAST> Expr) : ExprAST(ASTKind::Return), Expr(std::move(Expr)) {}
  void dump(int i = 0) const override;
};

// 函数原型：name(params)。
class PrototypeAST {
  std::string Name;
  std::vector<std::string> Args;

public:
  PrototypeAST(const std::string &Name, std::vector<std::string> Args)
      : Name(Name), Args(std::move(Args)) {}
  const std::string &getName() const { return Name; }
  void dump(int i = 0) const;
};

// 函数定义：def proto { body... }。
class FunctionAST {
  std::unique_ptr<PrototypeAST> Proto;
  std::vector<std::unique_ptr<ExprAST>> Body;

public:
  FunctionAST(std::unique_ptr<PrototypeAST> Proto, std::vector<std::unique_ptr<ExprAST>> Body)
      : Proto(std::move(Proto)), Body(std::move(Body)) {}
  void dump(int i = 0) const;
};

// 模块：若干函数。
class ModuleAST {
  std::vector<std::unique_ptr<FunctionAST>> Functions;

public:
  ModuleAST(std::vector<std::unique_ptr<FunctionAST>> F) : Functions(std::move(F)) {}
  void dump(int i = 0) const;
};

#endif
