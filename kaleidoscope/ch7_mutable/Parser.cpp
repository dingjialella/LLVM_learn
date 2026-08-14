// =============================================================================
// 第 2 章：parser 实现 —— Parser.cpp
// =============================================================================
// 递归下降 parser 的实现。核心是 ParseExpression / ParseBinOpRHS（优先级爬升）。
// 错误处理用 helper 函数返回 nullptr，简单直接（官方教程的风格）。
// =============================================================================
#include "Parser.h"

#include <cstdio>
#include <map>
#include <memory>
#include <string>

#include "llvm/Support/raw_ostream.h"

// ---- 错误处理 helper ----
// 解析失败时打印错误信息并返回 nullptr。因为返回类型是 unique_ptr<某AST>，
// 这里返回 nullptr 表示"出错"。
std::unique_ptr<ExprAST> LogError(const char *Str) {
  fprintf(stderr, "Error: %s\n", Str);
  return nullptr;
}
std::unique_ptr<PrototypeAST> LogErrorP(const char *Str) {
  LogError(Str);
  return nullptr;
}

// ---- 当前 token 游标 ----
int CurTok;  // 当前 token
int getNextToken() {
  return CurTok = gettok();  // 调用词法分析器读下一个，更新 CurTok
}

// ---- 二元运算符优先级 ----
// 把运算符字符映射到优先级数字。不在表里的运算符视为 -1（不是二元运算符）。
// 这个表是可扩展的——第 6 章用户自定义运算符时会动态往里加。
static std::map<int, int> BinopPrecedence;

int GetTokPrecedence() {
  // CurTok 必须是一个运算符字符（正 ASCII 码）才查表。
  if (!isascii(CurTok))
    return -1;

  auto it = BinopPrecedence.find(CurTok);
  if (it == BinopPrecedence.end())
    return -1;
  return it->second;
}

// 初始化默认优先级。main 里调用一次。
void InitBinopPrecedence() {
  BinopPrecedence['='] = 2;   // 第 7 章：赋值最低优先级
  BinopPrecedence['<'] = 10;
  BinopPrecedence['+'] = 20;
  BinopPrecedence['-'] = 20;
  BinopPrecedence['*'] = 40;
  BinopPrecedence['/'] = 40;
}

// ---- 解析数字字面量 ----
// 当前 token 是 tok_number。构造 NumberExprAST，然后前进到下一个 token。
std::unique_ptr<ExprAST> ParseNumberExpr() {
  auto Result = std::make_unique<NumberExprAST>(NumVal);
  getNextToken();  // 消费掉这个数字
  return Result;
}

// ---- 解析括号表达式 ( expr ) ----
// 语法：'(' expression ')'
std::unique_ptr<ExprAST> ParseParenExpr() {
  getNextToken();  // 消费 '('
  auto V = ParseExpression();  // 解析括号里的表达式
  if (!V)
    return nullptr;
  if (CurTok != ')')  // 括号必须配对
    return LogError("expected ')'");
  getNextToken();  // 消费 ')'
  return V;
}

// ---- 解析标识符 ----
// 标识符可能是：
//   1. 变量引用：`x`
//   2. 函数调用：`fib(a, b)`
// 所以看完标识符后，要 peek 下一个 token 是不是 '(' 来区分。
std::unique_ptr<ExprAST> ParseIdentifierExpr() {
  std::string IdName = IdentifierStr;  // 记下名字
  getNextToken();  // 消费标识符

  if (CurTok != '(')  // 不是 '('，说明是普通变量引用
    return std::make_unique<VariableExprAST>(IdName);

  // 是 '('，说明是函数调用。
  getNextToken();  // 消费 '('
  std::vector<std::unique_ptr<ExprAST>> Args;
  if (CurTok != ')') {
    while (true) {
      auto Arg = ParseExpression();  // 解析每个实参
      if (!Arg)
        return nullptr;
      Args.push_back(std::move(Arg));
      if (CurTok == ')')
        break;
      if (CurTok != ',')  // 参数之间用逗号分隔
        return LogError("Expected ')' or ',' in argument list");
      getNextToken();  // 消费 ','
    }
  }
  getNextToken();  // 消费 ')'
  return std::make_unique<CallExprAST>(IdName, std::move(Args));
}

// ---- 基本表达式分派 ----
// 根据当前 token 类型，调用对应的解析函数。
std::unique_ptr<ExprAST> ParsePrimary() {
  switch (CurTok) {
    case tok_identifier:
      return ParseIdentifierExpr();
    case tok_number:
      return ParseNumberExpr();
    case '(':
      return ParseParenExpr();
    case tok_if:
      return ParseIfExpr();
    case tok_for:
      return ParseForExpr();
    case tok_var:    // 第 7 章新增
      return ParseVarExpr();
    default:
      // 第 6 章：如果不是关键字但是个可做一元运算符的字符（如 '!', '-'），
      // 走一元运算符解析。否则报错。
      if (isascii(CurTok))
        return ParseUnaryExpr();
      return LogError("unknown token when expecting an expression");
  }
}

// ---- 第 6 章：解析一元运算符表达式 ----
// 语法：operator expr（如 !x, -x）
// 思路：当前 token 是一元运算符字符，消费它，递归 ParsePrimary 拿到操作数，
// 包成 UnaryExprAST。
std::unique_ptr<ExprAST> ParseUnaryExpr() {
  if (!isascii(CurTok) || CurTok == '(' || CurTok == ',')
    return ParsePrimary();  // 不是一元运算符，按普通基本表达式解析

  char Opc = CurTok;
  getNextToken();  // 消费运算符
  auto Operand = ParseUnaryExpr();  // 递归支持 !!x 这种嵌套
  if (!Operand)
    return nullptr;
  return std::make_unique<UnaryExprAST>(Opc, std::move(Operand));
}

// ---- 解析 if/then/else 表达式 ----
// 语法：if expression then expression else expression
// 注意：if 在 Kaleidoscope 里是表达式，必须有 else 分支。
std::unique_ptr<ExprAST> ParseIfExpr() {
  getNextToken();  // 消费 'if'

  // 条件
  auto Cond = ParseExpression();
  if (!Cond)
    return nullptr;

  if (CurTok != tok_then)
    return LogError("expected then");
  getNextToken();  // 消费 'then'

  auto Then = ParseExpression();
  if (!Then)
    return nullptr;

  if (CurTok != tok_else)
    return LogError("expected else");
  getNextToken();  // 消费 'else'

  auto Else = ParseExpression();
  if (!Else)
    return nullptr;

  return std::make_unique<IfExprAST>(std::move(Cond), std::move(Then),
                                     std::move(Else));
}

// ---- 解析 for 循环表达式 ----
// 语法：for identifier = expr, expr, expr in expr
//   第二个 expr 是循环条件（结束值），第三个 expr 是步长（可省，默认 1）。
std::unique_ptr<ExprAST> ParseForExpr() {
  getNextToken();  // 消费 'for'

  if (CurTok != tok_identifier)
    return LogError("expected identifier after for");

  std::string IdName = IdentifierStr;
  getNextToken();  // 消费循环变量名

  if (CurTok != '=')
    return LogError("expected '=' after for");
  getNextToken();  // 消费 '='

  auto Start = ParseExpression();
  if (!Start)
    return nullptr;
  if (CurTok != ',')
    return LogError("expected ',' after for start value");
  getNextToken();  // 消费 ','

  auto End = ParseExpression();
  if (!End)
    return nullptr;

  // 步长可省。
  std::unique_ptr<ExprAST> Step;
  if (CurTok == ',') {
    getNextToken();  // 消费 ','
    Step = ParseExpression();
    if (!Step)
      return nullptr;
  }

  if (CurTok != tok_in)
    return LogError("expected 'in' after for");
  getNextToken();  // 消费 'in'

  auto Body = ParseExpression();
  if (!Body)
    return nullptr;

  return std::make_unique<ForExprAST>(IdName, std::move(Start), std::move(End),
                                      std::move(Step), std::move(Body));
}

// ---- 第 7 章：解析 var/in 表达式 ----
// 语法：var name = expr (, name = expr)* in body
std::unique_ptr<ExprAST> ParseVarExpr() {
  getNextToken();  // 消费 'var'

  std::vector<std::pair<std::string, std::unique_ptr<ExprAST>>> VarNames;

  // 至少要有一个变量声明。
  if (CurTok != tok_identifier)
    return LogError("expected identifier after var");

  while (true) {
    std::string Name = IdentifierStr;
    getNextToken();  // 消费变量名

    // 可选初值：name = expr（不写则默认 0）。
    std::unique_ptr<ExprAST> Init;
    if (CurTok == '=') {
      getNextToken();  // 消费 '='
      Init = ParseExpression();
      if (!Init)
        return nullptr;
    } else {
      Init = std::make_unique<NumberExprAST>(0.0);  // 默认 0
    }
    VarNames.emplace_back(Name, std::move(Init));

    // 没有逗号就结束变量列表。
    if (CurTok != ',')
      break;
    getNextToken();  // 消费 ','
    if (CurTok != tok_identifier)
      return LogError("expected identifier after ',' in var");
  }

  // 'in' 关键字。
  if (CurTok != tok_in)
    return LogError("expected 'in' after var");
  getNextToken();  // 消费 'in'

  auto Body = ParseExpression();
  if (!Body)
    return nullptr;

  return std::make_unique<VarExprAST>(std::move(VarNames), std::move(Body));
}

// ---- 优先级爬升（核心）----
// 参数：
//   ExprPrec: 当前允许的最低优先级（只吃优先级 >= 它的运算符）。
//   LHS: 已经解析出的左侧表达式。
// 流程：
//   看 CurTok 是不是二元运算符；
//   若是且其优先级 >= ExprPrec，就把它和 LHS、右侧表达式组合成 BinaryExprAST，
//   然后继续看下一个运算符（可能优先级更高，要继续合并）。
std::unique_ptr<ExprAST> ParseBinOpRHS(int ExprPrec,
                                       std::unique_ptr<ExprAST> LHS) {
  while (true) {
    int TokPrec = GetTokPrecedence();  // 当前运算符的优先级

    // 当前不是运算符，或优先级不够，就返回当前左侧。
    if (TokPrec < ExprPrec)
      return LHS;

    // 是个二元运算符。
    int BinOp = CurTok;
    getNextToken();  // 消费运算符

    // 解析右侧的"基本表达式"。
    auto RHS = ParsePrimary();
    if (!RHS)
      return nullptr;

    // 看 RHS 后面是不是还有运算符，且优先级比当前高——若是，先把它并进 RHS。
    // （这就是"爬升"：让高优先级的运算先组合。）
    int NextPrec = GetTokPrecedence();
    if (TokPrec < NextPrec) {
      RHS = ParseBinOpRHS(TokPrec + 1, std::move(RHS));
      if (!RHS)
        return nullptr;
    }

    // 合并 LHS op RHS。
    LHS = std::make_unique<BinaryExprAST>(BinOp, std::move(LHS),
                                          std::move(RHS));
    // 循环继续，看后面还有没有运算符。
  }
}

// ---- 表达式入口 ----
// expression = primary ( binop primary )*  ——一个基本表达式后跟若干二元运算。
std::unique_ptr<ExprAST> ParseExpression() {
  auto LHS = ParsePrimary();
  if (!LHS)
    return nullptr;
  return ParseBinOpRHS(0, std::move(LHS));  // 从优先级 0 开始，吃掉所有运算符
}

// ---- 解析函数原型 ----
// 第 6 章扩展：支持运算符原型：
//   普通：  identifier '(' identifier* ')'
//   二元：  binary OP NUMBER '(' identifier identifier ')'
//   一元：  unary OP '(' identifier ')'
std::unique_ptr<PrototypeAST> ParsePrototype() {
  std::string FnName;
  unsigned Kind = 0;  // 0=普通标识符, 1=一元, 2=二元
  unsigned BinaryPrecedence = 30;

  switch (CurTok) {
    default:
      return LogErrorP("Expected function name in prototype");
    case tok_identifier:
      FnName = IdentifierStr;
      Kind = 0;
      getNextToken();
      break;
    case tok_unary:  // 第 6 章新增
      getNextToken();
      if (!isascii(CurTok))
        return LogErrorP("Expected unary operator");
      FnName = "unary";
      FnName += (char)CurTok;
      Kind = 1;
      getNextToken();
      break;
    case tok_binary:  // 第 6 章新增
      getNextToken();
      if (!isascii(CurTok))
        return LogErrorP("Expected binary operator");
      FnName = "binary";
      FnName += (char)CurTok;
      Kind = 2;
      getNextToken();
      // 二元运算符后跟优先级数字。
      if (CurTok == tok_number) {
        BinaryPrecedence = (unsigned)NumVal;
        if (BinaryPrecedence < 1 || BinaryPrecedence > 100)
          return LogErrorP("Invalid precedence: must be 1..100");
        getNextToken();
      }
      break;
  }

  if (CurTok != '(')
    return LogErrorP("Expected '(' in prototype");
  getNextToken();

  std::vector<std::string> ArgNames;
  while (CurTok == tok_identifier) {
    ArgNames.push_back(IdentifierStr);
    getNextToken();
    if (CurTok == ',')  // 多参数之间用逗号分隔
      getNextToken();
  }

  if (CurTok != ')')
    return LogErrorP("Expected ')' in prototype");
  getNextToken();

  // 校验参数个数：一元 1 个，二元 2 个。
  if (Kind == 1 && ArgNames.size() != 1)
    return LogErrorP("Invalid number of operands for unary operator");
  if (Kind == 2 && ArgNames.size() != 2)
    return LogErrorP("Invalid number of operands for binary operator");

  return std::make_unique<PrototypeAST>(FnName, std::move(ArgNames),
                                        Kind != 0, BinaryPrecedence,
                                        (char)(Kind ? FnName.back() : 0));
}

// ---- 解析函数定义 ----
// 语法：'def' prototype expression
// 例如 def fib(x) 1 + x;
// 第 6 章：如果定义的是二元运算符，把它的优先级注册进 BinopPrecedence 表。
std::unique_ptr<FunctionAST> ParseDefinition() {
  getNextToken();  // 消费 'def'
  auto Proto = ParsePrototype();
  if (!Proto)
    return nullptr;

  // 二元运算符定义：注册优先级，让后续解析用上新优先级。
  if (Proto->isBinaryOp())
    BinopPrecedence[Proto->getOperator()] = Proto->getPrecedence();

  auto Body = ParseExpression();
  if (!Body)
    return nullptr;
  return std::make_unique<FunctionAST>(std::move(Proto), std::move(Body));
}

// ---- 解析 extern 声明 ----
// 语法：'extern' prototype
std::unique_ptr<PrototypeAST> ParseExtern() {
  getNextToken();  // 消费 'extern'
  return ParsePrototype();
}

// ---- 解析顶层表达式 ----
// 顶层表达式（不在任何函数里的）会被包成一个无参函数，方便统一处理和 JIT。
// 例如直接输入 `1 + 2;`，相当于 `def __anon_expr() 1 + 2;`
std::unique_ptr<FunctionAST> ParseTopLevelExpr() {
  auto E = ParseExpression();
  if (!E)
    return nullptr;
  // 做一个匿名原型。
  auto Proto = std::make_unique<PrototypeAST>("__anon_expr",
                                              std::vector<std::string>());
  return std::make_unique<FunctionAST>(std::move(Proto), std::move(E));
}
