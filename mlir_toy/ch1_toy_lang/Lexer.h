// =============================================================================
// Toy 语言词法分析器 —— Lexer.h
// =============================================================================
#ifndef TOY_LEXER_H
#define TOY_LEXER_H

#include <string>

// Toy 的 token 类型。
enum Token {
  tok_eof = -1,

  // 关键字（def/return/var/print 作为普通标识符处理，IdentifierStr 存名字，
  // parser 里按名字判断，这样 var/print/return 能进 ParseIdentifierExpr 分派）。
  tok_def = -2,
  tok_return = -3,
  tok_var = -4,
  tok_print = -5,

  // 标识符 / 数字
  tok_identifier = -6,
  tok_number = -7,
};

// 当前 token 附带的值。
extern std::string IdentifierStr;
extern double NumVal;

// 读下一个 token。
int gettok();
int getNextToken();

// 当前 token。
extern int CurTok;

#endif
