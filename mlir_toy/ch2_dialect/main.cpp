// =============================================================================
// Toy 第 2 章 main：解析 .toy -> MLIRGen -> 打印 MLIR IR
// =============================================================================
#include "MLIRGen.h"
#include "Parser.h"
#include "ToyDialect.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unistd.h>

#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/IR/AsmState.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/Module.h"
#include "mlir/InitAllDialects.h"
#include "mlir/Support/LLVM.h"

int main(int argc, char **argv) {
  // 读 Toy 源码文件。
  std::string file = (argc > 1) ? argv[1] : "examples/simple.toy";
  std::ifstream f(file);
  if (!f) {
    std::cerr << "打不开文件: " << file << "\n";
    return 1;
  }
  std::stringstream ss;
  ss << f.rdbuf();
  std::string src = ss.str();

  // 重定向 stdin 给 lexer。
  char tmpl[] = "/tmp/toyXXXXXX";
  int fd = mkstemp(tmpl);
  if (fd < 0) { std::cerr << "mkstemp 失败\n"; return 1; }
  write(fd, src.data(), src.size());
  close(fd);
  if (!freopen(tmpl, "r", stdin)) { std::cerr << "freopen 失败\n"; return 1; }
  unlink(tmpl);

  // 解析成 AST。
  getNextToken();
  auto Module = ParseModule();
  if (!Module) {
    std::cerr << "解析失败\n";
    return 1;
  }

  // 初始化 MLIR context，注册所有标准方言 + Toy 方言 + func 方言。
  mlir::MLIRContext ctx;
  ctx.getOrLoadDialect<mlir::func::FuncDialect>();
  ctx.getOrLoadDialect<mlir::toy::ToyDialect>();

  // AST -> MLIR IR。
  auto mlirModule = mlir::toy::mlirGen(ctx, *Module);
  if (!mlirModule) {
    std::cerr << "MLIRGen 失败\n";
    return 1;
  }

  // 打印 MLIR IR。
  std::cout << "=== Toy MLIR IR ===\n";
  mlirModule->print(llvm::outs());
  std::cout << "\n";
  return 0;
}
