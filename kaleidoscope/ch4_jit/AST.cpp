// =============================================================================
// 第 4 章：AST 的 codegen（加 JIT 查找 + 优化）—— AST.cpp
// =============================================================================
// 在第 3 章基础上：
// - CallExprAST 找不到函数时，去 JIT 里查并注册进 Module（支持递归调用）。
// - FunctionAST codegen 完后跑一遍优化 pass。
// =============================================================================
#include "AST.h"

#include <memory>

#include "Codegen.h"
#include "JIT.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"

// ---- NumberExprAST ----
llvm::Value *NumberExprAST::codegen() {
  return llvm::ConstantFP::get(*TheContext, llvm::APFloat(Val));
}

// ---- VariableExprAST ----
llvm::Value *VariableExprAST::codegen() {
  auto it = NamedValues.find(Name);
  if (it == NamedValues.end())
    return LogErrorV("Unknown variable name");
  return it->second;
}

// ---- BinaryExprAST ----
llvm::Value *BinaryExprAST::codegen() {
  llvm::Value *L = LHS->codegen();
  llvm::Value *R = RHS->codegen();
  if (!L || !R)
    return nullptr;

  switch (Op) {
    case '+':
      return Builder->CreateFAdd(L, R, "addtmp");
    case '-':
      return Builder->CreateFSub(L, R, "subtmp");
    case '*':
      return Builder->CreateFMul(L, R, "multmp");
    case '/':
      return Builder->CreateFDiv(L, R, "divtmp");
    case '<':
      L = Builder->CreateFCmpULT(L, R, "cmptmp");
      return Builder->CreateUIToFP(L, llvm::Type::getDoubleTy(*TheContext),
                                   "booltmp");
    default:
      return LogErrorV("invalid binary operator");
  }
}

// ---- CallExprAST ----
// 第 4 章新增：函数不在 Module 里时，去 JIT 查，把地址注册成外部函数。
llvm::Value *CallExprAST::codegen() {
  llvm::Function *CalleeF = TheModule->getFunction(Callee);
  if (!CalleeF) {
    // Module 里没有，查 JIT（递归调用场景：fib 里调 fib，fib 还没完全注册）。
    auto Addr = TheJIT->getFunctionAddr(Callee);
    if (Addr == 0)
      return LogErrorV("Unknown function referenced");
    // 用 JIT 里的地址在 Module 里创建一个外部函数声明，签名按实参数量猜。
    // Kaleidoscope 全是 double，所以返回 double、参数全 double。
    std::vector<llvm::Type *> Doubles(Args.size(),
                                      llvm::Type::getDoubleTy(*TheContext));
    llvm::FunctionType *FT = llvm::FunctionType::get(
        llvm::Type::getDoubleTy(*TheContext), Doubles, false);
    CalleeF = llvm::Function::Create(FT, llvm::Function::ExternalLinkage,
                                     Callee, TheModule.get());
    CalleeF->setCallingConv(llvm::CallingConv::C);
  }

  if (CalleeF->arg_size() != Args.size())
    return LogErrorV("Incorrect # arguments passed");

  std::vector<llvm::Value *> ArgsV;
  for (auto &Arg : Args) {
    ArgsV.push_back(Arg->codegen());
    if (!ArgsV.back())
      return nullptr;
  }
  return Builder->CreateCall(CalleeF, ArgsV, "calltmp");
}

// ---- PrototypeAST ----
llvm::Function *PrototypeAST::codegen() {
  std::vector<llvm::Type *> Doubles(Args.size(),
                                    llvm::Type::getDoubleTy(*TheContext));
  llvm::FunctionType *FT =
      llvm::FunctionType::get(llvm::Type::getDoubleTy(*TheContext), Doubles,
                              false);
  llvm::Function *F =
      llvm::Function::Create(FT, llvm::Function::ExternalLinkage, Name,
                             TheModule.get());
  unsigned Idx = 0;
  for (auto &Arg : F->args())
    Arg.setName(Args[Idx++]);
  return F;
}

// ---- FunctionAST ----
llvm::Function *FunctionAST::codegen() {
  // 先拿到/创建函数声明。
  llvm::Function *TheFunction = TheModule->getFunction(Proto->getName());
  if (!TheFunction)
    TheFunction = Proto->codegen();
  if (!TheFunction)
    return nullptr;

  llvm::BasicBlock *BB =
      llvm::BasicBlock::Create(*TheContext, "entry", TheFunction);
  Builder->SetInsertPoint(BB);

  NamedValues.clear();
  for (auto &Arg : TheFunction->args())
    NamedValues[std::string(Arg.getName())] = &Arg;
  if (llvm::Value *RetVal = Body->codegen()) {
    Builder->CreateRet(RetVal);
    llvm::verifyFunction(*TheFunction);
    // 优化不在每次 codegen 内跑——在把 Module 交给 JIT 前统一跑一次（见 main.cpp）。
    // 原因：在 codegen 过程中 IR 还在构造、Builder 插入点还指向当前基本块，
    // 此时跑会修改 IR 让 Builder 指向悬空位置，导致后续崩溃。
    return TheFunction;
  }

  TheFunction->eraseFromParent();
  return nullptr;
}
