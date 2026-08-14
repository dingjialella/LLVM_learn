// =============================================================================
// 第 1 章：词法分析器 —— Lexer.h
// =============================================================================
// 词法分析器把源代码字符流切成 token。这是编译器的第一步。
// 本文件声明 Token 类型和一个全局的 gettok() 函数（官方教程的写法）。
// =============================================================================
#ifndef KALEIDOSCOPE_LEXER_H
#define KALEIDOSCOPE_LEXER_H

#include <string>

// ---- Token 类型 ----
// 用 enum 给每种 token 一个编号。
// 注意：运算符（+ - * / ( ) ; < 等）不在这里，而是直接用它们的 ASCII 码当 token 值，
// 这样 parser 里判断很方便：if (CurTok == '+')。
enum Token {
  tok_eof = -1,         // 输入结束

  // 关键字
  tok_def = -2,         // def
  tok_extern = -3,      // extern

  // 带值的 token
  tok_identifier = -4,  // 标识符（变量名/函数名），值放在 IdentifierStr
  tok_number = -5,      // 数字字面量，值放在 NumVal
};

// ---- 全局状态（官方教程为了简洁用了全局变量）----
// gettok() 读到一个 identifier/number 时，把它的值存到这两个全局变量里，
// parser 随后取用。
extern std::string IdentifierStr;  // 当前 identifier 的名字
extern double NumVal;              // 当前 number 的数值

// 从标准输入读下一个 token，返回 token 类型（Token 枚举值 或 运算符的 ASCII）。
int gettok();

#endif  // KALEIDOSCOPE_LEXER_H
