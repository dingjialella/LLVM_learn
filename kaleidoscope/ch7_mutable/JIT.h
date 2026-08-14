// =============================================================================
// 第 4 章：JIT —— JIT.h
// =============================================================================
// 封装 LLVM 的 orc::LLJIT，提供"编译并执行顶层表达式"的能力。
// 这是现代 LLVM 18 的 orc JIT API（与老教程的 KaleidoscopeJIT 不同，老的已废弃）。
// =============================================================================
#ifndef KALEIDOSCOPE_JIT_H
#define KALEIDOSCOPE_JIT_H

#include <memory>

#include "llvm/ExecutionEngine/Orc/LLJIT.h"
#include "llvm/ExecutionEngine/Orc/ThreadSafeModule.h"
#include "llvm/IR/Function.h"
#include "llvm/Target/TargetMachine.h"

class JIT {
private:
  std::unique_ptr<llvm::orc::LLJIT> LLJIT;

  // 显式构造，外部通过 create() 工厂方法创建。
  explicit JIT(std::unique_ptr<llvm::orc::LLJIT> J) : LLJIT(std::move(J)) {}

public:
  ~JIT();

  // 工厂方法：创建并初始化 JIT。失败返回 nullptr。
  static std::unique_ptr<JIT> create();

  // 把当前 TheModule 移交给 JIT 编译。
  // 返回这个 module 里函数的查找资源（key），后续 getFunction 用它定位。
  llvm::Error addModule(llvm::orc::ThreadSafeModule TSM);

  // 按名字查找已 JIT 编译的函数，返回可调用的函数指针。
  // 用这个让递归调用（如 fib 调 fib）能找到前面编译的版本。
  llvm::Expected<llvm::JITTargetAddress> lookup(const std::string &Name);

  // 取一个 JIT 里函数的地址，转成 C 函数指针返回（方便直接调用）。
  // 内部会做签名转换（Kaleidoscope 函数都是 double(double,...) 形式）。
  llvm::JITTargetAddress getFunctionAddr(const std::string &Name);

  // 返回 JIT 的数据布局（目标机器的指针大小、对齐等），给 Module 设上能优化更准。
  const llvm::DataLayout &getDataLayout() const;
};

#endif  // KALEIDOSCOPE_JIT_H
