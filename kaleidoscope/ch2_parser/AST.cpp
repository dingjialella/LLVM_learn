// =============================================================================
// 第 2 章：AST 的 dump() 实现 —— AST.cpp
// =============================================================================
// 第 2 章只 parse + 打印 AST 结构，不生成代码。codegen() 返回 nullptr 占位。
// dump() 用缩进打印树结构，方便你直观看到 parser 产出的 AST 长什么样。
// =============================================================================
#include "AST.h"

#include <string>

#include "llvm/Support/raw_ostream.h"

// 辅助：打印 indent 个空格。
static void indentTo(int n) {
  for (int i = 0; i < n; ++i)
    llvm::outs() << "  ";
}

// ---- NumberExprAST ----
llvm::Value *NumberExprAST::codegen() { return nullptr; }  // 第 3 章实现
void NumberExprAST::dump(int i) const {
  indentTo(i);
  llvm::outs() << "Number(" << Val << ")\n";
}

// ---- VariableExprAST ----
llvm::Value *VariableExprAST::codegen() { return nullptr; }
void VariableExprAST::dump(int i) const {
  indentTo(i);
  llvm::outs() << "Variable(" << Name << ")\n";
}

// ---- BinaryExprAST ----
llvm::Value *BinaryExprAST::codegen() { return nullptr; }
void BinaryExprAST::dump(int i) const {
  indentTo(i);
  llvm::outs() << "BinOp('" << Op << "')\n";
  LHS->dump(i + 1);
  RHS->dump(i + 1);
}

// ---- CallExprAST ----
llvm::Value *CallExprAST::codegen() { return nullptr; }
void CallExprAST::dump(int i) const {
  indentTo(i);
  llvm::outs() << "Call(" << Callee << ")\n";
  for (const auto &A : Args)
    A->dump(i + 1);
}

// ---- PrototypeAST ----
llvm::Function *PrototypeAST::codegen() { return nullptr; }
void PrototypeAST::dump(int i) const {
  indentTo(i);
  llvm::outs() << "Proto(" << Name << ")[";
  for (size_t k = 0; k < Args.size(); ++k) {
    if (k)
      llvm::outs() << ", ";
    llvm::outs() << Args[k];
  }
  llvm::outs() << "]\n";
}

// ---- FunctionAST ----
llvm::Function *FunctionAST::codegen() { return nullptr; }
void FunctionAST::dump(int i) const {
  indentTo(i);
  llvm::outs() << "Function:\n";
  Proto->dump(i + 1);
  Body->dump(i + 1);
}
