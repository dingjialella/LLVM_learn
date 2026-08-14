// =============================================================================
// 第 5 章：词法分析器 —— Lexer.h
// =============================================================================
// 在第 1 章基础上加控制流关键字 token：if/then/else/for/in。
// =============================================================================
#ifndef KALEIDOSCOPE_LEXER_H
#define KALEIDOSCOPE_LEXER_H

#include <string>

// ---- Token 类型 ----
enum Token {
  tok_eof = -1,

  // 关键字
  tok_def = -2,
  tok_extern = -3,

  // 带值的 token
  tok_identifier = -4,
  tok_number = -5,

  // 第 5 章新增：控制流关键字
  tok_if = -6,      // if
  tok_then = -7,    // then
  tok_else = -8,    // else
  tok_for = -9,     // for
  tok_in = -10,     // in

  // 第 6 章新增：运算符定义关键字
  tok_unary = -11,  // unary
  tok_binary = -12, // binary

  // 第 7 章新增：可变变量关键字
  tok_var = -13,    // var
};

extern std::string IdentifierStr;
extern double NumVal;

int gettok();

#endif  // KALEIDOSCOPE_LEXER_H
