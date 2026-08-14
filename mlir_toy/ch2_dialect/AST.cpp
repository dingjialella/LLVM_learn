// =============================================================================
// Toy 语言 AST 的 dump 实现 —— AST.cpp
// =============================================================================
#include "AST.h"

#include <string>

#include "llvm/Support/raw_ostream.h"

static void ind(int n) {
  for (int i = 0; i < n; ++i)
    llvm::outs() << "  ";
}

void NumberExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Number(" << Val << ")\n";
}

void LiteralExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Literal[";
  for (size_t k = 0; k < Dimensions.size(); ++k) {
    if (k)
      llvm::outs() << ",";
    llvm::outs() << Dimensions[k];
  }
  llvm::outs() << "]\n";
  for (auto &v : Values)
    v->dump(i + 1);
}

void VariableExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Var(" << Name << ")\n";
}

void BinaryExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "BinOp('" << Op << "')\n";
  LHS->dump(i + 1);
  RHS->dump(i + 1);
}

void ParenExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Paren\n";
  Child->dump(i + 1);
}

void CallExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Call(" << Callee << ")\n";
  for (auto &a : Args)
    a->dump(i + 1);
}

void VarDeclExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "VarDecl(" << Name;
  if (!ShapeDims.empty()) {
    llvm::outs() << "<";
    for (size_t k = 0; k < ShapeDims.size(); ++k) {
      if (k)
        llvm::outs() << ",";
      llvm::outs() << ShapeDims[k];
    }
    llvm::outs() << ">";
  }
  llvm::outs() << ")\n";
  if (InitVal)
    InitVal->dump(i + 1);
}

void PrintExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Print\n";
  Expr->dump(i + 1);
}

void ReturnExprAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Return\n";
  if (Expr)
    Expr->dump(i + 1);
}

void PrototypeAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Proto(" << Name << ")(";
  for (size_t k = 0; k < Args.size(); ++k) {
    if (k)
      llvm::outs() << ", ";
    llvm::outs() << Args[k];
  }
  llvm::outs() << ")\n";
}

void FunctionAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Function:\n";
  Proto->dump(i + 1);
  for (auto &s : Body)
    s->dump(i + 1);
}

void ModuleAST::dump(int i) const {
  ind(i);
  llvm::outs() << "Module:\n";
  for (auto &f : Functions)
    f->dump(i + 1);
}
