// =============================================================================
// Toy 语言 parser 接口 —— Parser.h
// =============================================================================
#ifndef TOY_PARSER_H
#define TOY_PARSER_H

#include <memory>

#include "AST.h"
#include "Lexer.h"

std::unique_ptr<ModuleAST> ParseModule();
std::unique_ptr<FunctionAST> ParseDefinition();
std::unique_ptr<PrototypeAST> ParsePrototype();
std::unique_ptr<ExprAST> ParseExpression();
std::unique_ptr<ExprAST> ParsePrimary();
std::unique_ptr<ExprAST> ParseBinOpRHS(int Prec, std::unique_ptr<ExprAST> LHS);
std::unique_ptr<ExprAST> ParseParenExpr();
std::unique_ptr<ExprAST> ParseIdentifierExpr();
std::unique_ptr<ExprAST> ParseNumberExpr();
std::unique_ptr<ExprAST> ParseLiteralExpr();
std::unique_ptr<ExprAST> ParseVarDeclExpr();
std::unique_ptr<ExprAST> ParsePrintExpr();
std::unique_ptr<ExprAST> ParseReturnExpr();

#endif
