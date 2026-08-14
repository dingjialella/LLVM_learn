// =============================================================================
// 第 3 章：AST 的 codegen 实现 —— AST.cpp
// =============================================================================
// 这是本章核心：每个 AST 节点如何翻译成 LLVM IR。
// 关键思想：codegen() 递归遍历 AST，为每个节点生成对应的 IR 指令，
// 返回该节点"产生的值"（Value*）。父节点用子节点的 Value 继续构造。
// =============================================================================
#include "AST.h"

#include <memory>

#include "Codegen.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"

// ---- NumberExprAST：数字字面量 ----
// 数字在 IR 里是个常量（ConstantFP，因为我们是 double 类型）。
llvm::Value *NumberExprAST::codegen() {
  return llvm::ConstantFP::get(*TheContext, llvm::APFloat(Val));
  // APFloat 是 LLVM 的浮点数表示，能精确表示各种精度。这里用 double。
}

// ---- VariableExprAST：变量引用 ----
// 去 NamedValues 符号表查这个名字对应的 Value*。
llvm::Value *VariableExprAST::codegen() {
  auto it = NamedValues.find(Name);
  if (it == NamedValues.end())
    return LogErrorV("Unknown variable name");
  return it->second;
}

// ---- BinaryExprAST：二元运算 ----
// 先 codegen 左右操作数，再根据运算符用 IRBuilder 构造对应指令。
llvm::Value *BinaryExprAST::codegen() {
  llvm::Value *L = LHS->codegen();
  llvm::Value *R = RHS->codegen();
  if (!L || !R)
    return nullptr;

  // Kaleidoscope 只有 double，所以全用浮点指令（fadd/fmul/fcmp 等）。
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
      // 比较返回的是 i1（1 bit bool），Kaleidoscope 没有 bool 类型，
      // 所以用 uitofp 把它转成 double（1.0/0.0）。
      L = Builder->CreateFCmpULT(L, R, "cmptmp");
      return Builder->CreateUIToFP(L, llvm::Type::getDoubleTy(*TheContext),
                                   "booltmp");
    default:
      return LogErrorV("invalid binary operator");
  }
}

// ---- CallExprAST：函数调用 ----
llvm::Value *CallExprAST::codegen() {
  // 在 Module 里找这个函数名（之前定义的或 extern 声明的）。
  llvm::Function *CalleeF = TheModule->getFunction(Callee);
  if (!CalleeF)
    return LogErrorV("Unknown function referenced");

  // 检查参数个数。
  if (CalleeF->arg_size() != Args.size())
    return LogErrorV("Incorrect # arguments passed");

  // codegen 每个实参。
  std::vector<llvm::Value *> ArgsV;
  for (auto &Arg : Args) {
    ArgsV.push_back(Arg->codegen());
    if (!ArgsV.back())
      return nullptr;
  }

  // 创建 call 指令。
  return Builder->CreateCall(CalleeF, ArgsV, "calltmp");
}

// ---- PrototypeAST：函数原型 ----
// 生成函数声明（还没函数体）。返回类型和所有参数都是 double。
llvm::Function *PrototypeAST::codegen() {
  // 构造参数类型列表：全是 double。
  std::vector<llvm::Type *> Doubles(Args.size(),
                                    llvm::Type::getDoubleTy(*TheContext));
  // FunctionType::get(返回类型, 参数类型列表, 是否变参)。
  llvm::FunctionType *FT =
      llvm::FunctionType::get(llvm::Type::getDoubleTy(*TheContext), Doubles,
                              false);

  // 创建函数，加进 Module。
  // ExternalLinkage 表示这个函数对外可见（可被外部调用/JIT）。
  llvm::Function *F =
      llvm::Function::Create(FT, llvm::Function::ExternalLinkage, Name,
                             TheModule.get());

  // 给参数设名字（方便读 IR，也方便函数体里通过名字引用）。
  unsigned Idx = 0;
  for (auto &Arg : F->args())
    Arg.setName(Args[Idx++]);

  return F;
}

// ---- FunctionAST：完整函数定义 ----
// 生成原型 + 函数体。
llvm::Function *FunctionAST::codegen() {
  // 先生成原型。注意：如果同名函数已存在且只有声明（无函数体），复用它。
  llvm::Function *TheFunction = TheModule->getFunction(Proto->getName());
  if (!TheFunction)
    TheFunction = Proto->codegen();
  if (!TheFunction)
    return nullptr;

  // 创建基本块 entry，放进函数，把 IRBuilder 的插入点设到这里。
  llvm::BasicBlock *BB =
      llvm::BasicBlock::Create(*TheContext, "entry", TheFunction);
  Builder->SetInsertPoint(BB);

  // 把参数名 -> 参数 Value 登记进符号表，函数体里 VariableExprAST 能查到。
  NamedValues.clear();
  for (auto &Arg : TheFunction->args())
    NamedValues[std::string(Arg.getName())] = &Arg;

  // codegen 函数体表达式，然后生成 ret 指令返回它。
  if (llvm::Value *RetVal = Body->codegen()) {
    Builder->CreateRet(RetVal);  // ret <RetVal>
    // 验证生成的 IR 是否合法（类型、基本块结构等）。
    llvm::verifyFunction(*TheFunction);
    return TheFunction;
  }

  // body 出错：删掉这个函数，返回 nullptr。
  TheFunction->eraseFromParent();
  return nullptr;
}
