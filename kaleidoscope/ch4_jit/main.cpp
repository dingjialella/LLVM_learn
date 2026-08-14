// =============================================================================
// 第 4 章：JIT REPL —— main.cpp
// =============================================================================
// 顶层表达式 codegen 后，把整个 Module 交给 JIT 编译，调用匿名函数拿到返回值打印。
// =============================================================================
#include "Parser.h"
#include "Codegen.h"
#include "JIT.h"

#include <iostream>

#include "llvm/ExecutionEngine/Orc/ThreadSafeModule.h"
#include "llvm/Support/Error.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Support/TargetSelect.h"  // InitializeNativeTarget 等

static void HandleDefinition() {
  if (auto FnAST = ParseDefinition()) {
    if (auto *FnIR = FnAST->codegen()) {
      // 跑优化，再打印，让你看到优化后的 IR。
      OptimizeModule();
      std::cout << "Parsed a function definition. 优化后的 IR:\n";
      FnIR->print(llvm::outs());
      std::cout << "\n";
      // 把当前 Module（含这个新函数）交给 JIT，后面调用时能找到它。
      // 函数定义要保留在 JIT 里，所以用一个长期 ResourceTracker。
      auto TSM = llvm::orc::ThreadSafeModule(std::move(TheModule),
                                             std::move(TheContext));
      auto RTOrErr = TheJIT->addModule(std::move(TSM));
      if (!RTOrErr) {
        std::cerr << "JIT addModule 失败: "
                  << llvm::toString(RTOrErr.takeError()) << "\n";
        return;
      }
      // 重新建一个空 Module 给后续输入。
      InitializeModule();
    }
  } else {
    getNextToken();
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

// 处理顶层表达式：codegen -> 交给 JIT -> 调用匿名函数 -> 打印返回值。
static void HandleTopLevelExpression() {
  auto FnAST = ParseTopLevelExpr();
  if (!FnAST) {
    getNextToken();
    return;
  }
  auto *FnIR = FnAST->codegen();
  if (!FnIR) {
    getNextToken();
    return;
  }

  // 跑优化后再交给 JIT。
  OptimizeModule();

  // 把当前 Module 包成 ThreadSafeModule 交给 JIT，拿到它的 ResourceTracker。
  // 注意：每个顶层表达式都是匿名函数 __anon_expr，如果不删掉前一个 module，
  // 下一个 __anon_expr 会和前一个同名冲突（"Duplicate definition"）。
  // 所以执行完要 remove 掉。
  auto TSM = llvm::orc::ThreadSafeModule(std::move(TheModule), std::move(TheContext));
  auto RTOrErr = TheJIT->addModule(std::move(TSM));
  if (!RTOrErr) {
    std::cerr << "JIT addModule 失败: " << llvm::toString(RTOrErr.takeError())
              << "\n";
    return;
  }
  auto RT = std::move(*RTOrErr);

  // 准备一个新的空 Module 给后续输入（上下文也新建，避免和已提交的冲突）。
  InitializeModule();

  // 查匿名函数地址，转成函数指针调用。
  auto ExprSymbol = TheJIT->lookup(FnIR->getName().str());
  if (!ExprSymbol) {
    std::cerr << "JIT lookup 失败: "
              << llvm::toString(ExprSymbol.takeError()) << "\n";
    return;
  }

  // 顶层表达式都是 double() 无参函数，转成这个签名。
  auto *FP = (double (*)())(intptr_t)*ExprSymbol;
  double Result = FP();
  std::cout << "= " << Result << "\n";

  // 执行完后删除这个匿名 module，避免下次 __anon_expr 重名冲突。
  if (auto Err = TheJIT->removeModule(RT))
    std::cerr << "JIT removeModule 失败: " << llvm::toString(std::move(Err))
              << "\n";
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

  // 初始化 LLVM 的本机目标后端（JIT 要把 IR 编成宿主机器码，必须先注册目标）。
  // 没这两行，JIT 会报 "no targets are registered"。
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmPrinter();
  llvm::InitializeNativeTargetAsmParser();

  // 先建 JIT（InitializeModule 要用它的 DataLayout）。
  TheJIT = JIT::create();
  if (!TheJIT) {
    std::cerr << "JIT 创建失败，退出。\n";
    return 1;
  }

  InitializeModule();
  InitializePassManager();

  std::cout << "Kaleidoscope JIT (第4章). 输入代码，Ctrl+D 结束。\n";
  std::cout << "试试: def doubleit(x) x + x; 然后 doubleit(21);\n"
            << "      或直接输入: 1 + 2 * 3;\n"
            << "      (if/then/else 和递归 fib 在第5章支持)\n";
  getNextToken();
  MainLoop();
  return 0;
}
