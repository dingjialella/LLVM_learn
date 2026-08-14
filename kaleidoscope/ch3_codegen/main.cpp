// =============================================================================
// 第 3 章：REPL —— main.cpp
// =============================================================================
// 解析输入，调用 codegen 生成 IR，然后打印整个 Module 的 IR。
// =============================================================================
#include "Parser.h"
#include "Codegen.h"

#include <iostream>

#include "llvm/IR/Verifier.h"
#include "llvm/Support/raw_ostream.h"

static void HandleDefinition() {
  if (auto FnAST = ParseDefinition()) {
    if (auto *FnIR = FnAST->codegen()) {
      std::cout << "Parsed a function definition. 生成的 IR:\n";
      FnIR->print(llvm::outs());
      std::cout << "\n";
    }
  } else {
    getNextToken();  // 出错跳过
  }
}

static void HandleExtern() {
  if (auto P = ParseExtern()) {
    if (auto *FnIR = P->codegen()) {
      std::cout << "Parsed an extern. 生成的 IR:\n";
      FnIR->print(llvm::outs());
      std::cout << "\n";
    }
  } else {
    getNextToken();
  }
}

static void HandleTopLevelExpression() {
  if (auto FnAST = ParseTopLevelExpr()) {
    if (auto *FnIR = FnAST->codegen()) {
      std::cout << "Parsed a top-level expr. 生成的 IR:\n";
      FnIR->print(llvm::outs());
      std::cout << "\n";
    }
  } else {
    getNextToken();
  }
}

static void MainLoop() {
  while (true) {
    std::cout << "ready> " << std::flush;
    switch (CurTok) {
      case tok_eof:
        return;
      case ';':
        getNextToken();
        break;
      case tok_def:
        HandleDefinition();
        break;
      case tok_extern:
        HandleExtern();
        break;
      default:
        HandleTopLevelExpression();
        break;
    }
  }
}

int main() {
  InitBinopPrecedence();
  InitializeModule();  // 创建 LLVMContext / Module / Builder
  std::cout << "Kaleidoscope Codegen (第3章). 输入代码，Ctrl+D 结束。\n";
  getNextToken();
  MainLoop();

  // 退出前打印整个 Module（所有函数的 IR）。
  std::cout << "\n=== 最终 Module 的完整 IR ===\n";
  TheModule->print(llvm::outs(), nullptr);
  return 0;
}
