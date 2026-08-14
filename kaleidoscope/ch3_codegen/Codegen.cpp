// =============================================================================
// 第 3 章：codegen 全局对象实现 —— Codegen.cpp
// =============================================================================
#include "Codegen.h"

#include <cstdio>

std::unique_ptr<llvm::LLVMContext> TheContext;
std::unique_ptr<llvm::IRBuilder<>> Builder;
std::unique_ptr<llvm::Module> TheModule;
std::map<std::string, llvm::Value *> NamedValues;

// codegen 失败时打印错误并返回 nullptr。
llvm::Value *LogErrorV(const char *Str) {
  fprintf(stderr, "Error: %s\n", Str);
  return nullptr;
}

// 创建一个新的 Module，准备往里放 IR。
void InitializeModule() {
  TheContext = std::make_unique<llvm::LLVMContext>();
  Builder = std::make_unique<llvm::IRBuilder<>>(*TheContext);
  TheModule = std::make_unique<llvm::Module>("kaleidoscope ch3", *TheContext);
}
