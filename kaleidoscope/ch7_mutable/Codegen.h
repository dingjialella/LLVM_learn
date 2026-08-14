// =============================================================================
// 第 4 章：codegen 全局对象（加优化）—— Codegen.h
// =============================================================================
// 在第 3 章基础上加了 FunctionPassManager：每个函数 codegen 后跑一遍优化。
// 还加了 TheJIT 指针，让 CallExprAST 能查找已编译的函数。
// =============================================================================
#ifndef KALEIDOSCOPE_CODEGEN_H
#define KALEIDOSCOPE_CODEGEN_H

#include <map>
#include <memory>
#include <string>

#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Value.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/IR/IRBuilder.h"

class JIT;  // 前向声明

extern std::unique_ptr<llvm::LLVMContext> TheContext;
extern std::unique_ptr<llvm::IRBuilder<>> Builder;
extern std::unique_ptr<llvm::Module> TheModule;
extern std::map<std::string, llvm::Value *> NamedValues;
extern std::unique_ptr<llvm::ModulePassManager> TheMPM;     // 第 4 章：模块级优化管道（内含 function pass）
extern llvm::FunctionAnalysisManager TheFAM;                // 第 4 章：函数级分析管理器
extern llvm::ModuleAnalysisManager TheMAM;                  // 第 4 章：模块级分析管理器（FPM 跑 pass 需要完整分析栈）
extern llvm::CGSCCAnalysisManager TheCGAM;                  // 第 4 章：CGSCC 分析管理器（cross-register 需要）
extern llvm::LoopAnalysisManager TheLAM;                    // 第 4 章：循环分析管理器（cross-register 需要）
extern std::unique_ptr<JIT> TheJIT;                         // 第 4 章：JIT 实例

llvm::Value *LogErrorV(const char *Str);

// 初始化 Module（每次开始新输入前调）。
void InitializeModule();

// 初始化优化 pass 管理器（程序启动时调一次）。
void InitializePassManager();

// 对当前 TheModule 跑一遍优化（提交给 JIT 前调用）。
void OptimizeModule();

// 第 7 章：在函数入口块创建一个 alloca（分配一个 double 的栈内存槽）。
// 用于可变变量——把 alloca 放在入口块能让 mem2reg 优化轻松提升。
llvm::AllocaInst *CreateEntryBlockAlloca(llvm::Function *TheFunction,
                                         const std::string &VarName);

#endif  // KALEIDOSCOPE_CODEGEN_H
