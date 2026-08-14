// =============================================================================
// Toy 语言词法分析器 —— Lexer.cpp
// =============================================================================
#include "Lexer.h"

#include <cctype>
#include <cstdio>
#include <string>

std::string IdentifierStr;
double NumVal;
int CurTok;

static int LastChar = ' ';

int gettok() {
  // 跳过空白。
  while (isspace(LastChar))
    LastChar = getchar();

  // 注释：# 到行尾。
  if (LastChar == '#') {
    do
      LastChar = getchar();
    while (LastChar != EOF && LastChar != '\n' && LastChar != '\r');
    if (LastChar != EOF)
      return gettok();
  }

  // 标识符 / 关键字。
  if (isalpha(LastChar)) {
    IdentifierStr = LastChar;
    while (isalnum(LastChar = getchar()))
      IdentifierStr += LastChar;
    if (IdentifierStr == "def")
      return tok_def;
    // var/print/return 不设独立 token，保持 tok_identifier，
    // parser 在 ParseIdentifierExpr 里按名字分派。
    return tok_identifier;
  }

  // 数字（支持小数）。
  if (isdigit(LastChar) || LastChar == '.') {
    std::string NumStr;
    do {
      NumStr += LastChar;
      LastChar = getchar();
    } while (isdigit(LastChar) || LastChar == '.');
    NumVal = strtod(NumStr.c_str(), nullptr);
    return tok_number;
  }

  if (LastChar == EOF)
    return tok_eof;

  int ThisChar = LastChar;
  LastChar = getchar();
  return ThisChar;  // 运算符 / 括号等直接返回 ASCII。
}

int getNextToken() { return CurTok = gettok(); }
