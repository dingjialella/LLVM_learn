// =============================================================================
// Toy 第 1 章：main —— 读文件、解析、dump AST
// =============================================================================
#include "Parser.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <cstdlib>
#include <unistd.h>  // write, close, unlink, mkstemp

int main(int argc, char **argv) {
  // 从文件读源码（默认 examples/simple.toy）。
  std::string file = (argc > 1) ? argv[1] : "examples/simple.toy";
  std::ifstream f(file);
  if (!f) {
    std::cerr << "打不开文件: " << file << "\n";
    return 1;
  }
  std::stringstream ss;
  ss << f.rdbuf();
  std::string src = ss.str();

  // lexer 用 getchar() 读 stdin。我们把源码写到临时文件，freopen 重定向 stdin。
  // （getchar 读的是 C 运行时的 stdin，freopen 能改它指向。）
  char tmpl[] = "/tmp/toyXXXXXX";
  int fd = mkstemp(tmpl);
  if (fd < 0) {
    std::cerr << "mkstemp 失败\n";
    return 1;
  }
  write(fd, src.data(), src.size());
  close(fd);
  if (!freopen(tmpl, "r", stdin)) {
    std::cerr << "freopen 失败\n";
    return 1;
  }
  unlink(tmpl);

  getNextToken();
  auto Module = ParseModule();
  if (!Module) {
    std::cerr << "解析失败\n";
    return 1;
  }
  std::cout << "=== Toy AST (" << file << ") ===\n";
  Module->dump();
  return 0;
}
