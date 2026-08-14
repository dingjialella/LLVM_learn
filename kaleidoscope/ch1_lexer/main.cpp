// =============================================================================
// 第 1 章：词法分析器 —— main.cpp
// =============================================================================
// 一个简单的 REPL：不断调用 gettok()，把读到的 token 打印出来，
// 让你直观看到源代码是怎么被切成 token 的。
// =============================================================================
#include "Lexer.h"

#include <cstdio>
#include <iostream>

// 把 token 类型转成可读字符串，方便打印。
static const char *tokenName(int tok) {
  switch (tok) {
    case tok_eof:         return "EOF";
    case tok_def:         return "DEF(def)";
    case tok_extern:      return "EXTERN(extern)";
    case tok_identifier:  return "IDENTIFIER";
    case tok_number:      return "NUMBER";
    default:              return "OP";  // 运算符，ASCII 码
  }
}

int main() {
  std::cout << "Kaleidoscope Lexer (第1章). 输入代码，Ctrl+D 结束。\n";
  std::cout << "------------------------------------------------\n";

  while (true) {
    int tok = gettok();  // 读一个 token

    if (tok == tok_eof) {
      std::cout << "[EOF]\n";
      break;
    }

    // 打印 token，对带值的 token 额外打印它的值。
    if (tok == tok_identifier) {
      std::cout << "[" << tokenName(tok) << " \"" << IdentifierStr << "\"]\n";
    } else if (tok == tok_number) {
      std::cout << "[" << tokenName(tok) << " " << NumVal << "]\n";
    } else if (tok < 0) {
      // 关键字 / eof（负数枚举值）
      std::cout << "[" << tokenName(tok) << "]\n";
    } else {
      // 运算符：ASCII 码，打印字符本身
      std::cout << "[OP '" << (char)tok << "']\n";
    }
  }

  return 0;
}
