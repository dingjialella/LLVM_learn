// =============================================================================
// 第 1 章：词法分析器 —— Lexer.cpp
// =============================================================================
// 实现 gettok()：从 stdin 读字符，返回下一个 token。
// 这是官方 LLVM Kaleidoscope 教程第 1 章的忠实实现，加了中文注释。
// =============================================================================
#include "Lexer.h"

#include <cctype>
#include <cstdio>
#include <string>

// 全局状态定义。
std::string IdentifierStr;  // 如果当前 token 是 identifier，这里是它的名字；
                            // 如果是关键字 def/extern，这里也存着那个词（parser 不需要，但留着无害）。
double NumVal;              // 如果当前 token 是 number，这里是它的数值。

// ---- 辅助：读一个字符，带"放回"功能 ----
// 标准库 getchar() 一次读一个字符。但词法分析常常需要"偷看下一个字符决定当前 token 怎么结束"，
// 偷看完发现不属于当前 token 时，要把它"还回去"给下次用。getchar() 没有放回功能，
// 所以我们用一个全局变量 LastChar 缓存"上次读到的、还没处理的"字符。
static int LastChar = ' ';

// 从 stdin 读下一个 token。
// 返回 Token 枚举值（tok_def / tok_identifier / tok_number / tok_eof），
// 或者运算符的 ASCII 码（如 '+' 返回 43）。
int gettok() {
  // 跳过空白字符（空格、制表符、换行）。它们不是 token 的一部分。
  while (isspace(LastChar))
    LastChar = getchar();

  // ---- 情况 1：标识符 / 关键字 ----
  // 标识符以字母或下划线开头（[a-zA-Z_]），后面跟字母/数字/下划线。
  if (isalpha(LastChar) || LastChar == '_') {
    IdentifierStr = LastChar;          // 记下第一个字符
    while (true) {
      LastChar = getchar();            // 继续读
      if (isalnum(LastChar) || LastChar == '_') {
        IdentifierStr += LastChar;     // 是标识符字符就接着拼
      } else {
        break;                         // 遇到非标识符字符（如空格、'('、';'），标识符结束
      }
    }
    // 拼完整词后，判断是不是关键字。
    if (IdentifierStr == "def")
      return tok_def;
    if (IdentifierStr == "extern")
      return tok_extern;
    // 第 5 章新增控制流关键字。
    if (IdentifierStr == "if")
      return tok_if;
    if (IdentifierStr == "then")
      return tok_then;
    if (IdentifierStr == "else")
      return tok_else;
    if (IdentifierStr == "for")
      return tok_for;
    if (IdentifierStr == "in")
      return tok_in;
    // 第 6 章新增运算符定义关键字。
    if (IdentifierStr == "unary")
      return tok_unary;
    if (IdentifierStr == "binary")
      return tok_binary;
    if (IdentifierStr == "var")  // 第 7 章新增
      return tok_var;
    return tok_identifier;  // 普通标识符
  }

  // ---- 情况 2：数字字面量 ----
  // 数字以数字或 '.' 开头（支持 3.14、.5、42. 等写法）。
  if (isdigit(LastChar) || LastChar == '.') {
    std::string NumStr;
    do {
      NumStr += LastChar;              // 把所有数字和 '.' 都拼起来
      LastChar = getchar();
    } while (isdigit(LastChar) || LastChar == '.');
    NumVal = strtod(NumStr.c_str(), nullptr);  // 字符串转 double
    return tok_number;
  }

  // ---- 情况 3：注释 ----
  // Kaleidoscope 用 '#' 开头表示行注释（到行尾）。
  if (LastChar == '#') {
    do
      LastChar = getchar();
    while (LastChar != EOF && LastChar != '\n' && LastChar != '\r');

    // 注释结束后，继续读下一个 token（注释本身不产生 token）。
    if (LastChar != EOF)
      return gettok();
  }

  // ---- 情况 4：文件结束 ----
  if (LastChar == EOF)
    return tok_eof;

  // ---- 情况 5：运算符 / 括号等 ----
  // 其它字符（+ - * / ( ) ; < > 等）直接作为 token 返回它的 ASCII 码。
  // 注意：这里要先存下当前字符再读下一个，否则当前字符就丢了。
  int ThisChar = LastChar;
  LastChar = getchar();
  return ThisChar;
}
