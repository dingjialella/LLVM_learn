// =============================================================================
// 第 4 章：JIT 实现 —— JIT.cpp
// =============================================================================
// 用 LLVM 18 的 orc::LLJIT 实现 JIT 编译执行。
// 现代 API 要点：
// - ThreadSafeModule：把 Module 和它的 LLVMContext 绑在一起，线程安全地交给 JIT。
// - JIT 默认把符号加进一个 "main JITDylib"，能按名字 lookup 出函数地址。
// =============================================================================
#include "JIT.h"

#include "llvm/ExecutionEngine/Orc/LLJIT.h"
#include "llvm/ExecutionEngine/Orc/ThreadSafeModule.h"
#include "llvm/Support/Error.h"
#include "llvm/Support/TargetSelect.h"

JIT::~JIT() = default;

// 创建 LLJIT 实例。
// 关键：必须给它一个 JITTargetMachineBuilder，否则 LLJIT 没有目标机器，
// 无法把 IR 编成机器码，getDataLayout 也会是空的（导致后续 SetDataLayout 越界）。
std::unique_ptr<JIT> JIT::create() {
  // 先建本机目标机器 builder（需要前面 InitializeNativeTarget 注册过本机后端）。
  auto JTMB = llvm::orc::JITTargetMachineBuilder::detectHost();
  if (!JTMB) {
    llvm::errs() << "Failed to detect host target: "
                 << llvm::toString(JTMB.takeError()) << "\n";
    return nullptr;
  }

  auto J = llvm::orc::LLJITBuilder()
               .setJITTargetMachineBuilder(std::move(*JTMB))
               .create();
  if (!J) {
    llvm::errs() << "Failed to create LLJIT: " << llvm::toString(J.takeError())
                 << "\n";
    return nullptr;
  }
  return std::unique_ptr<JIT>(new JIT(std::move(*J)));
}

// 把一个 ThreadSafeModule 加进 JIT 的 main JITDylib，用独立的 ResourceTracker 管理。
// 返回 tracker：调用方执行完顶层表达式后用它 remove 掉 module，避免同名符号冲突。
llvm::Expected<llvm::orc::ResourceTrackerSP>
JIT::addModule(llvm::orc::ThreadSafeModule TSM) {
  auto &JD = LLJIT->getMainJITDylib();
  auto RT = JD.createResourceTracker();
  if (auto Err = LLJIT->addIRModule(RT, std::move(TSM)))
    return std::move(Err);
  return RT;
}

// 删除某个 tracker 管理的 module（连带它定义的所有符号）。
llvm::Error JIT::removeModule(llvm::orc::ResourceTrackerSP RT) {
  return RT->remove();
}

// 按名字查找符号地址。
llvm::Expected<llvm::JITTargetAddress> JIT::lookup(const std::string &Name) {
  // 现代 LLJIT::lookup 接收 JITDylib + 未 mangle 的名字，返回 ExecutorAddr。
  // 它会自动处理 mangling 并触发尚未编译 module 的编译。
  auto &JD = LLJIT->getMainJITDylib();
  auto Sym = LLJIT->lookup(JD, Name);
  if (!Sym)
    return Sym.takeError();
  return Sym->getValue();
}

// 拿到函数地址（可直接转成函数指针调用）。
llvm::JITTargetAddress JIT::getFunctionAddr(const std::string &Name) {
  auto A = lookup(Name);
  if (!A) {
    llvm::errs() << "JIT lookup 失败: " << llvm::toString(A.takeError())
                 << "\n";
    return 0;
  }
  return *A;
}

// 返回目标机器的数据布局。
const llvm::DataLayout &JIT::getDataLayout() const {
  return LLJIT->getDataLayout();
}
