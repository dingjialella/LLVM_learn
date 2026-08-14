// =============================================================================
// 第 3 章：codegen 全局对象 —— Codegen.h
// =============================================================================
// LLVM 的几个核心对象在这里作为全局变量持有（官方教程为简洁用全局，真实项目会封装成类）。
// 所有 AST 节点的 codegen() 都读写这些全局对象。
// =============================================================================
#ifndef KALEIDOSCOPE_CODEGEN_H
#define KALEIDOSCOPE_CODEGEN_H

#include <map>
#include <string>

#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Value.h"
#include "llvm/IR/Function.h"

// ---- 全局 LLVM 对象 ----
// TheContext: LLVM 上下文，所有 IR 对象都在它里面创建。
// Builder:    IRBuilder，用来构造 IR 指令（CreateAdd/CreateCall/...）。
// TheModule:  存放所有函数/全局变量的 Module，最后 print 出来就是 IR 文本。
extern std::unique_ptr<llvm::LLVMContext> TheContext;
extern std::unique_ptr<llvm::IRBuilder<>> Builder;
extern std::unique_ptr<llvm::Module> TheModule;

// 值符号表：函数参数名 -> 对应的 Value*。
// codegen 函数体时，遇到 VariableExprAST 就在这里查。
extern std::map<std::string, llvm::Value *> NamedValues;

// 错误处理：codegen 失败返回 nullptr。
llvm::Value *LogErrorV(const char *Str);

// 初始化全局 LLVM 对象（main 里调用）。
void InitializeModule();

#endif  // KALEIDOSCOPE_CODEGEN_H
