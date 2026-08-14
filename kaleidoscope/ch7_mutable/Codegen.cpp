// =============================================================================
// 第 4 章：codegen 实现 + 优化 pass 初始化 —— Codegen.cpp
// =============================================================================
#include "Codegen.h"
#include "JIT.h"

#include <cstdio>

#include "llvm/Analysis/CGSCCPassManager.h"
#include "llvm/Analysis/LoopAnalysisManager.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Transforms/InstCombine/InstCombine.h"
#include "llvm/Transforms/Scalar/GVN.h"
#include "llvm/Transforms/Scalar/Reassociate.h"
#include "llvm/Transforms/Scalar/SimplifyCFG.h"
#include "llvm/Transforms/Utils/Mem2Reg.h"

std::unique_ptr<llvm::LLVMContext> TheContext;
std::unique_ptr<llvm::IRBuilder<>> Builder;
std::unique_ptr<llvm::Module> TheModule;
std::map<std::string, llvm::Value *> NamedValues;
std::unique_ptr<llvm::ModulePassManager> TheMPM;
llvm::FunctionAnalysisManager TheFAM;
llvm::ModuleAnalysisManager TheMAM;
llvm::CGSCCAnalysisManager TheCGAM;
llvm::LoopAnalysisManager TheLAM;
std::unique_ptr<JIT> TheJIT;

llvm::Value *LogErrorV(const char *Str) {
  fprintf(stderr, "Error: %s\n", Str);
  return nullptr;
}

void InitializeModule() {
  TheContext = std::make_unique<llvm::LLVMContext>();
  Builder = std::make_unique<llvm::IRBuilder<>>(*TheContext);
  TheModule = std::make_unique<llvm::Module>("kaleidoscope ch4", *TheContext);
  // 告诉 JIT 数据布局（目标机器的指针大小、对齐等），优化更准确。
  if (TheJIT)
    TheModule->setDataLayout(TheJIT->getDataLayout());
}

// 初始化函数级 pass 管理器，注册几个对新手最有代表性的优化 pass。
// 关键：用 PassBuilder 的 text pipeline 解析，能正确接好所有层级的分析管理器
// （Module/Function proxy 等），避免单独跑 FPM 时缺少 dominator tree 等分析导致崩溃。
void InitializePassManager() {
  llvm::PassBuilder PB;

  // 注册所有层级的分析 pass 到对应的 analysis manager。
  PB.registerModuleAnalyses(TheMAM);
  PB.registerFunctionAnalyses(TheFAM);
  PB.registerCGSCCAnalyses(TheCGAM);
  PB.registerLoopAnalyses(TheLAM);

  // 关键：把各层级的分析代理互相注册（Module <-> CGSCC <-> Loop <-> Function）。
  // 没这步，函数级 pass 找模块级分析时会拿到空指针而崩溃。
  PB.crossRegisterProxies(TheLAM, TheFAM, TheCGAM, TheMAM);

  // 用文本描述优化管道，parsePassPipeline 帮我们正确接线。
  // 这些 pass 对新手最有代表性：mem2reg、指令合并、重排、GVN、CFG 简化。
  TheMPM = std::make_unique<llvm::ModulePassManager>();
  auto Err = PB.parsePassPipeline(*TheMPM,
      "function(mem2reg,instcombine,reassociate,gvn,simplifycfg)");
  if (Err) {
    llvm::errs() << "解析 pass pipeline 失败: " << llvm::toString(std::move(Err))
                 << "\n";
  }
}

// 对当前 TheModule 跑一遍优化。在 codegen 完成后、提交给 JIT 前调用。
// 此时 IR 已完整构造好，Builder 也不会再用，跑 pass 安全。
void OptimizeModule() {
  if (TheMPM && TheModule)
    TheMPM->run(*TheModule, TheMAM);
}

// 第 7 章：在函数入口块插一条 alloca 指令，分配一个 double 的栈槽。
// 关键：用 IRBuilder 在入口块开头插入（不是当前插入点），保证所有 alloca 集中在入口，
// mem2reg 才能识别并提升。返回这个 alloca 指令（代表变量的"内存槽地址"）。
llvm::AllocaInst *CreateEntryBlockAlloca(llvm::Function *TheFunction,
                                         const std::string &VarName) {
  llvm::IRBuilder<> TmpB(&TheFunction->getEntryBlock(),
                         TheFunction->getEntryBlock().begin());
  return TmpB.CreateAlloca(llvm::Type::getDoubleTy(*TheContext),
                           nullptr, VarName.c_str());
}
