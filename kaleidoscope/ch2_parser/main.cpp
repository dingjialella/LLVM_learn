// =============================================================================
// 第 2 章：parser 的 REPL —— main.cpp
// =============================================================================
// 顶层循环：读一个 token，根据类型决定是定义、extern、还是顶层表达式，
// 调用对应 parser，然后 dump 出 AST。
// =============================================================================
#include "Parser.h"

#include <cstdio>
#include <iostream>

// 处理顶层：'def' -> 函数定义
static void HandleDefinition() {
  if (auto FnAST = ParseDefinition()) {
    std::cout << "Parsed a function definition:\n";
    FnAST->dump();
  } else {
    getNextToken();  // 出错时跳过当前 token，继续
  }
}

// 'extern' -> 函数声明
static void HandleExtern() {
  if (auto P = ParseExtern()) {
    std::cout << "Parsed an extern:\n";
    P->dump();
  } else {
    getNextToken();
  }
}

// 其它 -> 顶层表达式
static void HandleTopLevelExpression() {
  if (auto FnAST = ParseTopLevelExpr()) {
    std::cout << "Parsed a top-level expr:\n";
    FnAST->dump();
  } else {
    getNextToken();
  }
}

// 主循环：根据当前 token 分派。
// ';' 表示一行结束（跳过）。EOF 退出。
static void MainLoop() {
  while (true) {
    std::cout << "ready> " << std::flush;
    switch (CurTok) {
      case tok_eof:
        return;
      case ';':
        getNextToken();  // 吃掉行尾分号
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
  InitBinopPrecedence();  // 初始化运算符优先级表
  std::cout << "Kaleidoscope Parser (第2章). 输入代码，Ctrl+D 结束。\n";
  getNextToken();  // 预读第一个 token
  MainLoop();
  return 0;
}
