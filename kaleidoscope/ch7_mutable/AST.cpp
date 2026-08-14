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
#include "llvm/IR/Instructions.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"

// ---- NumberExprAST ----
llvm::Value *NumberExprAST::codegen() {
  return llvm::ConstantFP::get(*TheContext, llvm::APFloat(Val));
}

// ---- VariableExprAST ----
// 第 7 章：NamedValues 里的值可能是函数参数（Argument*，直接是值），
// 也可能是可变变量的内存槽（AllocaInst*，需要 load 读出值）。
// 判断类型决定要不要 load。
llvm::Value *VariableExprAST::codegen() {
  auto it = NamedValues.find(Name);
  if (it == NamedValues.end())
    return LogErrorV("Unknown variable name");

  llvm::Value *V = it->second;
  if (auto *AI = llvm::dyn_cast<llvm::AllocaInst>(V)) {
    // 是内存槽，load 读值。
    return Builder->CreateLoad(llvm::Type::getDoubleTy(*TheContext), AI,
                               Name.c_str());
  }
  return V;  // 函数参数等直接值
}

// ---- BinaryExprAST ----
// 第 6 章扩展：不是内置运算符时，按函数调用处理（函数名约定为 "binary" + 运算符字符）。
// 第 7 章扩展：'=' 赋值运算符特殊处理（左操作数必须是变量名，store 进它的内存槽）。
llvm::Value *BinaryExprAST::codegen() {
  // ---- 赋值：var = expr ----
  // 左操作数必须是变量。用 getVarName() 判断（空串表示不是变量）。
  if (Op == '=') {
    std::string VarName = LHS->getVarName();
    if (VarName.empty())
      return LogErrorV("destination of '=' must be a variable");
    // codegen 右侧值。
    llvm::Value *Val = RHS->codegen();
    if (!Val)
      return nullptr;
    // 找到变量的内存槽。
    auto it = NamedValues.find(VarName);
    if (it == NamedValues.end())
      return LogErrorV("Unknown variable name in assignment");
    auto *Alloca = llvm::dyn_cast<llvm::AllocaInst>(it->second);
    if (!Alloca)
      return LogErrorV("Cannot assign to a function parameter");
    Builder->CreateStore(Val, Alloca);
    return Val;  // 赋值表达式返回右值
  }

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
      break;  // 不是内置，走用户自定义运算符路径
  }

  // 用户自定义二元运算符：函数名是 "binary" + 运算符字符（如 "binary|"）。
  std::string FnName = "binary";
  FnName += Op;
  llvm::Function *F = TheModule->getFunction(FnName);
  if (!F) {
    auto Addr = TheJIT->getFunctionAddr(FnName);
    if (Addr == 0)
      return LogErrorV("Unknown binary operator");
    std::vector<llvm::Type *> Doubles(2, llvm::Type::getDoubleTy(*TheContext));
    llvm::FunctionType *FT = llvm::FunctionType::get(
        llvm::Type::getDoubleTy(*TheContext), Doubles, false);
    F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, FnName,
                               TheModule.get());
  }

  llvm::Value *ArgsV[] = {L, R};
  return Builder->CreateCall(F, ArgsV, "binop");
}

// ---- UnaryExprAST：一元运算（第 6 章新增）----
// 用户自定义一元运算符，函数名约定为 "unary" + 运算符字符（如 "unary!"）。
llvm::Value *UnaryExprAST::codegen() {
  llvm::Value *OperandV = Operand->codegen();
  if (!OperandV)
    return nullptr;

  std::string FnName = "unary";
  FnName += Opcode;
  llvm::Function *F = TheModule->getFunction(FnName);
  if (!F) {
    auto Addr = TheJIT->getFunctionAddr(FnName);
    if (Addr == 0)
      return LogErrorV("Unknown unary operator");
    llvm::FunctionType *FT = llvm::FunctionType::get(
        llvm::Type::getDoubleTy(*TheContext),
        llvm::Type::getDoubleTy(*TheContext), false);
    F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, FnName,
                               TheModule.get());
  }

  return Builder->CreateCall(F, OperandV, "unop");
}

// ---- VarExprAST：var/in（第 7 章新增）----
// 在函数入口为每个变量 alloca 一个内存槽，存初值，把名字->内存槽记进符号表，
// codegen body，最后从符号表删除（作用域结束）。
llvm::Value *VarExprAST::codegen() {
  std::vector<llvm::AllocaInst *> OldBindings;
  llvm::Function *TheFunction = Builder->GetInsertBlock()->getParent();

  // 为每个变量分配内存槽并存初值。
  for (auto &[Name, Init] : VarNames) {
    // codegen 初值表达式。
    llvm::Value *InitVal = Init->codegen();
    if (!InitVal)
      return nullptr;

    // 在入口块 alloca 一个 double 槽。
    llvm::AllocaInst *Alloca = CreateEntryBlockAlloca(TheFunction, Name);
    Builder->CreateStore(InitVal, Alloca);

    // 记进符号表。先保存旧值（可能外层有同名变量），结束后恢复——实现变量作用域。
    OldBindings.push_back(
        llvm::dyn_cast_or_null<llvm::AllocaInst>(NamedValues[Name]));
    NamedValues[Name] = Alloca;
  }

  // codegen body。
  llvm::Value *BodyVal = Body->codegen();
  if (!BodyVal)
    return nullptr;

  // 恢复符号表（var 作用域结束，变量失效）。
  for (size_t i = 0; i < VarNames.size(); ++i)
    NamedValues[VarNames[i].first] = OldBindings[i];

  return BodyVal;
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

// ---- IfExprAST：if/then/else ----
// 这是第 5 章的核心概念：用基本块（BasicBlock）+ 条件分支（CreateCondBr）+ PHI 节点实现控制流。
//
// 整体结构生成 3 个基本块：
//   then  块：条件为真时执行
//   else  块：条件为假时执行
//   merge 块：两条分支汇合的地方
// 条件跳转：entry -> (cond ? then : else)
// then/else 各自在末尾无条件跳到 merge。
// merge 块用 PHI 节点把 then 和 else 的返回值"合并"成一个值。
llvm::Value *IfExprAST::codegen() {
  // 1. codegen 条件表达式，得到一个 double。需要转成 i1（bool）用于分支判断。
  llvm::Value *CondV = Cond->codegen();
  if (!CondV)
    return nullptr;

  // 用 FCmpONE 把 double 和 0.0 比较，非零为真。转成 i1。
  CondV = Builder->CreateFCmpONE(
      CondV, llvm::ConstantFP::get(*TheContext, llvm::APFloat(0.0)),
      "ifcond");

  // 2. 拿到当前所在函数（IRBuilder 知道当前插入点属于哪个函数）。
  llvm::Function *TheFunction = Builder->GetInsertBlock()->getParent();

  // 3. 创建 then / else / merge 三个基本块。先建 then 和 else，merge 稍后建。
  //    then 块先不插入到函数里（等 codegen 完内容再插），避免顺序错乱。
  llvm::BasicBlock *ThenBB =
      llvm::BasicBlock::Create(*TheContext, "then", TheFunction);
  llvm::BasicBlock *ElseBB =
      llvm::BasicBlock::Create(*TheContext, "else");
  llvm::BasicBlock *MergeBB =
      llvm::BasicBlock::Create(*TheContext, "ifcont");

  // 4. 在当前块（entry 或外层）末尾插入条件跳转：if cond then else。
  Builder->CreateCondBr(CondV, ThenBB, ElseBB);

  // ---- codegen then 分支 ----
  Builder->SetInsertPoint(ThenBB);
  llvm::Value *ThenV = Then->codegen();
  if (!ThenV)
    return nullptr;
  // then 分支末尾跳到 merge。
  Builder->CreateBr(MergeBB);
  // then 的 codegen 可能新增了基本块，更新 ThenV 所在的块（PHI 要用）。
  ThenBB = Builder->GetInsertBlock();

  // ---- codegen else 分支 ----
  TheFunction->insert(TheFunction->end(), ElseBB);
  Builder->SetInsertPoint(ElseBB);
  llvm::Value *ElseV = Else->codegen();
  if (!ElseV)
    return nullptr;
  Builder->CreateBr(MergeBB);
  ElseBB = Builder->GetInsertBlock();

  // ---- codegen merge 块 + PHI 节点 ----
  TheFunction->insert(TheFunction->end(), MergeBB);
  Builder->SetInsertPoint(MergeBB);

  // PHI 节点：从 ThenBB 来的值是 ThenV，从 ElseBB 来的值是 ElseV。
  // PHI 把两个分支的结果合并成一个 SSA 值。
  llvm::PHINode *PN =
      Builder->CreatePHI(llvm::Type::getDoubleTy(*TheContext), 2, "iftmp");
  PN->addIncoming(ThenV, ThenBB);
  PN->addIncoming(ElseV, ElseBB);
  return PN;
}

// ---- ForExprAST：for 循环 ----
// 语法：for i = start, end, step in body
// 结构生成：preheader（初始化 i）-> loop（条件检查 + body）-> afterloop
// 用 PHI 节点表示循环变量 i（每次迭代 i = i + step）。
llvm::Value *ForExprAST::codegen() {
  // 1. codegen 起始值，存进一个临时变量。
  llvm::Value *StartVal = Start->codegen();
  if (!StartVal)
    return nullptr;

  llvm::Function *TheFunction = Builder->GetInsertBlock()->getParent();
  llvm::BasicBlock *PreheaderBB = Builder->GetInsertBlock();
  llvm::BasicBlock *LoopBB =
      llvm::BasicBlock::Create(*TheContext, "loop", TheFunction);

  // 2. preheader 末尾跳到 loop。
  Builder->CreateBr(LoopBB);

  // ---- loop 块开始 ----
  Builder->SetInsertPoint(LoopBB);

  // PHI 节点表示循环变量：第一次迭代从 preheader 来（值=StartVal），
  // 后续迭代从 loop 自身来（值=i+step）。
  llvm::PHINode *Var = Builder->CreatePHI(
      llvm::Type::getDoubleTy(*TheContext), 2, VarName.c_str());
  Var->addIncoming(StartVal, PreheaderBB);

  // 把循环变量记进符号表，body 里能用它。先保存旧值（可能同名），结束后恢复。
  llvm::Value *OldVal = NamedValues[VarName];
  NamedValues[VarName] = Var;

  // 3. codegen 循环体。
  if (!Body->codegen())
    return nullptr;

  // 4. codegen 步长（默认 1.0），算出新的 i。
  llvm::Value *StepVal = nullptr;
  if (Step) {
    StepVal = Step->codegen();
    if (!StepVal)
      return nullptr;
  } else {
    StepVal = llvm::ConstantFP::get(*TheContext, llvm::APFloat(1.0));
  }
  llvm::Value *NextVar =
      Builder->CreateFAdd(Var, StepVal, "nextvar");

  // 5. codegen 结束条件，比较 当前 i 和 end。
  llvm::Value *EndCond = End->codegen();
  if (!EndCond)
    return nullptr;
  EndCond = Builder->CreateFCmpONE(
      EndCond, llvm::ConstantFP::get(*TheContext, llvm::APFloat(0.0)),
      "loopcond");

  // 6. 创建 afterloop 块，在 loop 末尾插入条件跳转：i<end ? loop : afterloop。
  llvm::BasicBlock *AfterBB =
      llvm::BasicBlock::Create(*TheContext, "afterloop", TheFunction);
  Builder->CreateCondBr(EndCond, LoopBB, AfterBB);

  // PHI 的新值（来自 loop 自身，下次迭代用）。
  Var->addIncoming(NextVar, Builder->GetInsertBlock());

  // 恢复符号表。
  NamedValues[VarName] = OldVal;

  // for 表达式返回 0.0（只为副作用，比如循环里累加到外部变量）。
  Builder->SetInsertPoint(AfterBB);
  return llvm::ConstantFP::get(*TheContext, llvm::APFloat(0.0));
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
