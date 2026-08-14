// =============================================================================
// 第 2 章：parser 接口 —— Parser.h
// =============================================================================
// 递归下降 parser：把 token 流组装成 AST。
// 设计：parser 维护一个"当前 token"（CurTok），每个解析函数消费若干 token
// 并返回 AST 节点（unique_ptr）。
// =============================================================================
#ifndef KALEIDOSCOPE_PARSER_H
#define KALEIDOSCOPE_PARSER_H

#include <memory>

#include "AST.h"
#include "Lexer.h"

// 当前 token（parser 的"游标"）。每次解析前调用 getNextToken() 前进一格。
extern int CurTok;

// 读下一个 token，更新 CurTok 并返回它。
int getNextToken();

// 二元运算符优先级表（字符 -> 优先级数字，越大越先算）。
// 例如 '*' 是 40，'+' 是 20，所以 a + b * c 里 b*c 先算。
int GetTokPrecedence();

// 初始化默认优先级表（main 里调用一次）。第 6 章用户自定义运算符时会动态扩展。
void InitBinopPrecedence();

// ---- 表达式解析 ----
std::unique_ptr<ExprAST> ParseExpression();          // 表达式入口
std::unique_ptr<ExprAST> ParseNumberExpr();          // 数字
std::unique_ptr<ExprAST> ParseParenExpr();           // 括号 ( ... )
std::unique_ptr<ExprAST> ParseIdentifierExpr();      // 标识符（可能是变量，也可能是函数调用）
std::unique_ptr<ExprAST> ParseIfExpr();              // if/then/else
std::unique_ptr<ExprAST> ParseForExpr();             // for ... in ...
std::unique_ptr<ExprAST> ParseUnaryExpr();           // 第 6 章：一元运算符
std::unique_ptr<ExprAST> ParseVarExpr();             // 第 7 章：var/in
std::unique_ptr<ExprAST> ParsePrimary();             // 基本表达式：根据 CurTok 分派
std::unique_ptr<ExprAST> ParseBinOpRHS(int ExprPrec, // 优先级爬升：处理右侧的二元运算
                                       std::unique_ptr<ExprAST> LHS);

// ---- 函数原型 / 定义 / 声明 ----
std::unique_ptr<PrototypeAST> ParsePrototype();
std::unique_ptr<FunctionAST> ParseDefinition();     // def ...
std::unique_ptr<PrototypeAST> ParseExtern();        // extern ...
std::unique_ptr<FunctionAST> ParseTopLevelExpr();   // 顶层表达式（包成一个无参函数）

#endif  // KALEIDOSCOPE_PARSER_H
