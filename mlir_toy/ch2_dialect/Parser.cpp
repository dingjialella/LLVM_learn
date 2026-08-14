// =============================================================================
// Toy 语言 parser 实现 —— Parser.cpp
// =============================================================================
#include "Parser.h"

#include <cstdio>
#include <map>
#include <memory>
#include <string>

static std::map<int, int> BinopPrecedence;

static std::unique_ptr<ExprAST> LogError(const char *Str) {
  fprintf(stderr, "Toy Parse Error: %s\n", Str);
  return nullptr;
}
static std::unique_ptr<PrototypeAST> LogErrorP(const char *Str) {
  LogError(Str);
  return nullptr;
}

static int GetTokPrecedence() {
  if (!isascii(CurTok))
    return -1;
  switch (CurTok) {
    case '<':
    case '>':
      return 10;
    case '+':
    case '-':
      return 20;
    case '*':
    case '/':
      return 40;
    default:
      return -1;
  }
}

// ---- 数字 ----
std::unique_ptr<ExprAST> ParseNumberExpr() {
  auto R = std::make_unique<NumberExprAST>(NumVal);
  getNextToken();
  return R;
}

// ---- 括号 ----
std::unique_ptr<ExprAST> ParseParenExpr() {
  getNextToken();  // (
  auto V = ParseExpression();
  if (!V)
    return nullptr;
  if (CurTok != ')')
    return LogError("expected ')'");
  getNextToken();
  return std::make_unique<ParenExprAST>(std::move(V));
}

// ---- 标识符：变量 或 函数调用 或 var/print/return ----
std::unique_ptr<ExprAST> ParseIdentifierExpr() {
  std::string Name = IdentifierStr;

  // 特殊关键字走专用解析。
  if (Name == "var")
    return ParseVarDeclExpr();
  if (Name == "print")
    return ParsePrintExpr();
  if (Name == "return")
    return ParseReturnExpr();

  getNextToken();  // 消费标识符
  if (CurTok != '(')
    return std::make_unique<VariableExprAST>(Name);  // 普通变量

  // 函数调用。
  getNextToken();  // (
  std::vector<std::unique_ptr<ExprAST>> Args;
  if (CurTok != ')') {
    while (true) {
      auto Arg = ParseExpression();
      if (!Arg)
        return nullptr;
      Args.push_back(std::move(Arg));
      if (CurTok == ')')
        break;
      if (CurTok != ',')
        return LogError("expected ')' or ',' in args");
      getNextToken();
    }
  }
  getNextToken();  // )
  return std::make_unique<CallExprAST>(Name, std::move(Args));
}

// ---- 张量字面量 [1, 2, 3] 或 [[..],[..]] ----
// 简化版：只支持一维和二维（嵌套），递归处理。
std::unique_ptr<ExprAST> ParseLiteralExpr() {
  getNextToken();  // [
  std::vector<std::unique_ptr<ExprAST>> Values;

  if (CurTok == ']') {
    getNextToken();
    return std::make_unique<LiteralExprAST>(std::move(Values), Shape{0});
  }

  // 第一个元素判断是嵌套（二维）还是数字。
  bool nested = (CurTok == '[');

  while (true) {
    if (nested) {
      auto sub = ParseLiteralExpr();
      if (!sub)
        return nullptr;
      Values.push_back(std::move(sub));
    } else {
      auto e = ParseExpression();
      if (!e)
        return nullptr;
      Values.push_back(std::move(e));
    }
    if (CurTok == ']')
      break;
    if (CurTok != ',')
      return LogError("expected ',' or ']' in literal");
    getNextToken();
  }
  getNextToken();  // ]

  Shape Dims;
  if (nested) {
    // 二维：rows x cols（这里 cols 取第一行元素数，简化）。
    int rows = Values.size();
    Dims.push_back(rows);
    // 不深究每行 cols，教学版够用。
  } else {
    Dims.push_back((int)Values.size());
  }
  return std::make_unique<LiteralExprAST>(std::move(Values), std::move(Dims));
}

// ---- var name<shape> = expr; ----
std::unique_ptr<ExprAST> ParseVarDeclExpr() {
  getNextToken();  // var
  if (CurTok != tok_identifier)
    return LogError("expected identifier after var");
  std::string Name = IdentifierStr;
  getNextToken();

  // 可选形状 <d1, d2, ...>。
  Shape Dims;
  if (CurTok == '<') {
    getNextToken();
    while (CurTok == tok_number) {
      Dims.push_back((int64_t)NumVal);
      getNextToken();
      if (CurTok == ',')
        getNextToken();
    }
    if (CurTok != '>')
      return LogError("expected '>' in shape");
    getNextToken();
  }

  if (CurTok != '=')
    return LogError("expected '=' in var decl");
  getNextToken();

  auto Init = ParseExpression();
  if (!Init)
    return nullptr;
  if (CurTok != ';')
    return LogError("expected ';' after var decl");
  getNextToken();
  return std::make_unique<VarDeclExprAST>(Name, std::move(Dims), std::move(Init));
}

// ---- print(expr); ----
std::unique_ptr<ExprAST> ParsePrintExpr() {
  getNextToken();  // print
  if (CurTok != '(')
    return LogError("expected '(' after print");
  getNextToken();
  auto E = ParseExpression();
  if (!E)
    return nullptr;
  if (CurTok != ')')
    return LogError("expected ')' after print arg");
  getNextToken();
  if (CurTok != ';')
    return LogError("expected ';' after print");
  getNextToken();
  return std::make_unique<PrintExprAST>(std::move(E));
}

// ---- return expr; ----
std::unique_ptr<ExprAST> ParseReturnExpr() {
  getNextToken();  // return
  std::unique_ptr<ExprAST> E;
  if (CurTok != ';') {
    E = ParseExpression();
    if (!E)
      return nullptr;
  }
  if (CurTok != ';')
    return LogError("expected ';' after return");
  getNextToken();
  return std::make_unique<ReturnExprAST>(std::move(E));
}

// ---- 基本表达式 ----
std::unique_ptr<ExprAST> ParsePrimary() {
  switch (CurTok) {
    default:
      return LogError("unknown token in expression");
    case tok_identifier:
      return ParseIdentifierExpr();
    case tok_number:
      return ParseNumberExpr();
    case '(':
      return ParseParenExpr();
    case '[':
      return ParseLiteralExpr();
  }
}

// ---- 优先级爬升 ----
std::unique_ptr<ExprAST> ParseBinOpRHS(int ExprPrec, std::unique_ptr<ExprAST> LHS) {
  while (true) {
    int TokPrec = GetTokPrecedence();
    if (TokPrec < ExprPrec)
      return LHS;
    int BinOp = CurTok;
    getNextToken();
    auto RHS = ParsePrimary();
    if (!RHS)
      return nullptr;
    int NextPrec = GetTokPrecedence();
    if (TokPrec < NextPrec) {
      RHS = ParseBinOpRHS(TokPrec + 1, std::move(RHS));
      if (!RHS)
        return nullptr;
    }
    LHS = std::make_unique<BinaryExprAST>(BinOp, std::move(LHS), std::move(RHS));
  }
}

std::unique_ptr<ExprAST> ParseExpression() {
  auto LHS = ParsePrimary();
  if (!LHS)
    return nullptr;
  return ParseBinOpRHS(0, std::move(LHS));
}

// ---- 函数原型 ----
std::unique_ptr<PrototypeAST> ParsePrototype() {
  if (CurTok != tok_identifier)
    return LogErrorP("expected function name");
  std::string Name = IdentifierStr;
  getNextToken();

  if (CurTok != '(')
    return LogErrorP("expected '(' in prototype");
  getNextToken();

  std::vector<std::string> Args;
  while (CurTok == tok_identifier) {
    Args.push_back(IdentifierStr);
    getNextToken();
    if (CurTok == ',')
      getNextToken();
  }
  if (CurTok != ')')
    return LogErrorP("expected ')' in prototype");
  getNextToken();
  return std::make_unique<PrototypeAST>(Name, std::move(Args));
}

// ---- 函数定义 def proto { body } ----
std::unique_ptr<FunctionAST> ParseDefinition() {
  getNextToken();  // def
  auto Proto = ParsePrototype();
  if (!Proto)
    return nullptr;
  if (CurTok != '{') {
    LogError("expected '{' to begin function body");
    return nullptr;
  }
  getNextToken();

  std::vector<std::unique_ptr<ExprAST>> Body;
  while (CurTok != '}' && CurTok != tok_eof) {
    auto E = ParseExpression();
    if (!E)
      return nullptr;
    Body.push_back(std::move(E));
  }
  if (CurTok != '}') {
    LogError("expected '}' to end function body");
    return nullptr;
  }
  getNextToken();
  return std::make_unique<FunctionAST>(std::move(Proto), std::move(Body));
}

// ---- 模块 ----
std::unique_ptr<ModuleAST> ParseModule() {
  std::vector<std::unique_ptr<FunctionAST>> Functions;
  while (CurTok == tok_def) {
    auto F = ParseDefinition();
    if (!F)
      return nullptr;
    Functions.push_back(std::move(F));
  }
  if (CurTok != tok_eof) {
    LogError("expected 'def' or EOF in module");
    return nullptr;
  }
  return std::make_unique<ModuleAST>(std::move(Functions));
}
