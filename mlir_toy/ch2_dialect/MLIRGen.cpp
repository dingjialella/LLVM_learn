// =============================================================================
// MLIRGen 实现 —— MLIRGen.cpp
// =============================================================================
// 遍历 AST，用 OpBuilder 创建对应的 Toy op，产出 MLIR Module。
// 这是 MLIR 教程第 2 章核心：学会"怎么从 AST 构造 MLIR IR"。
// =============================================================================
#include "MLIRGen.h"

#include "Ops.h"
#include "ToyDialect.h"

#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/IR/Builders.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/BuiltinTypes.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/Value.h"
#include "mlir/IR/Verifier.h"

#include "llvm/ADT/ArrayRef.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/ADT/StringMap.h"

using namespace mlir;
using namespace mlir::toy;

namespace {

class MLIRGenImpl {
  mlir::ModuleOp theModule;
  Builder builder;
  // 符号表：变量名 -> Value。函数参数和 var 声明都登记在这里。
  llvm::StringMap<mlir::Value> variables;

public:
  MLIRGenImpl(mlir::MLIRContext &ctx) : builder(ctx) {}

  mlir::ModuleOp gen(ModuleAST &moduleAST) {
    theModule = mlir::ModuleOp::create(builder.getUnknownLoc());
    Builder::InsertionGuard guard(builder);
    builder.setInsertionPointToStart(theModule.getBody());
    for (auto &f : moduleAST.Functions)
      genFunction(*f);
    return theModule;
  }

private:
  // 函数定义 -> func.func + body。
  mlir::func::FuncOp genFunction(FunctionAST &fnAST) {
    auto &proto = *fnAST.Proto;
    Location loc = builder.getUnknownLoc();

    // 参数和返回都用 unranked tensor<f64>（动态形状，简化教学）。
    auto tensorType = UnrankedTensorType::get(builder.getF64Type());
    mlir::FunctionType funcType = builder.getFunctionType(
        SmallVector<mlir::Type, 4>(proto.Args.size(), tensorType),
        {tensorType});

    mlir::func::FuncOp function = builder.create<mlir::func::FuncOp>(
        loc, proto.Name, funcType);

    // 函数体基本块。
    mlir::Block *entry = function.addEntryBlock();
    variables.clear();
    for (size_t i = 0; i < proto.Args.size(); ++i)
      variables.insert({proto.Args[i], entry->getArgument(i)});

    Builder::InsertionGuard guard(builder);
    builder.setInsertionPointToStart(entry);
    for (auto &expr : fnAST.Body) {
      if (!genExpr(*expr))
        return nullptr;
    }
    // 没有显式 return 就补一个。
    if (entry->empty() || !isa<toy::ReturnOp>(entry->back()))
      builder.create<toy::ReturnOp>(loc, mlir::Value());
    return function;
  }

  // 表达式 -> Value。按 ASTKind 分派。
  mlir::Value genExpr(ExprAST &expr) {
    switch (expr.getKind()) {
      case ASTKind::Number:
        return genNumber(cast<NumberExprAST>(expr));
      case ASTKind::Literal:
        return genLiteral(cast<LiteralExprAST>(expr));
      case ASTKind::Variable:
        return genVariable(cast<VariableExprAST>(expr));
      case ASTKind::Binary:
        return genBinary(cast<BinaryExprAST>(expr));
      case ASTKind::Paren:
        return genExpr(*cast<ParenExprAST>(expr).Child);
      case ASTKind::Call:
        return genCall(cast<CallExprAST>(expr));
      case ASTKind::VarDecl:
        return genVarDecl(cast<VarDeclExprAST>(expr));
      case ASTKind::Print:
        return genPrint(cast<PrintExprAST>(expr));
      case ASTKind::Return:
        return genReturn(cast<ReturnExprAST>(expr));
    }
    return nullptr;
  }

  // ---- Number：包装成 1x1 张量常量 ----
  mlir::Value genNumber(NumberExprAST &num) {
    auto type = RankedTensorType::get({}, builder.getF64Type());
    auto attr = DenseElementsAttr::get(type, llvm::APFloat(num.Val));
    auto op = builder.create<toy::ConstantOp>(builder.getUnknownLoc(), attr);
    return op.getResult();
  }

  // ---- Literal：张量字面量 [1,2,3] ----
  mlir::Value genLiteral(LiteralExprAST &lit) {
    // 收集所有数字（简化：假设是一维数字列表或嵌套的数字）。
    SmallVector<double, 8> values;
    collectNumbers(lit, values);

    SmallVector<int64_t> shape;
    if (lit.Dimensions.empty())
      shape.push_back(values.size());
    else
      shape.push_back(values.size());

    auto type = RankedTensorType::get(shape, builder.getF64Type());
    SmallVector<llvm::APFloat, 8> apf;
    for (double v : values)
      apf.push_back(llvm::APFloat(v));
    auto attr = DenseElementsAttr::get(type, apf);
    return builder.create<toy::ConstantOp>(builder.getUnknownLoc(), attr).getResult();
  }

  // 递归收集 LiteralExprAST 里所有数字（处理嵌套）。
  void collectNumbers(LiteralExprAST &lit, SmallVectorImpl<double> &out) {
    for (auto &v : lit.Values) {
      if (v->getKind() == ASTKind::Number)
        out.push_back(cast<NumberExprAST>(*v).Val);
      else if (v->getKind() == ASTKind::Literal)
        collectNumbers(cast<LiteralExprAST>(*v), out);
    }
  }

  // ---- Variable：查符号表 ----
  mlir::Value genVariable(VariableExprAST &var) {
    auto it = variables.find(var.Name);
    if (it == variables.end())
      return nullptr;
    return it->second;
  }

  // ---- Binary：目前只支持 +，翻译成 toy.add ----
  mlir::Value genBinary(BinaryExprAST &bin) {
    mlir::Value lhs = genExpr(*bin.LHS);
    mlir::Value rhs = genExpr(*bin.RHS);
    if (!lhs || !rhs)
      return nullptr;
    if (bin.Op == '+')
      return builder.create<toy::AddOp>(builder.getUnknownLoc(), lhs, rhs).getResult();
    // 其它运算符简化：用 add 代替（教学版）。
    return builder.create<toy::AddOp>(builder.getUnknownLoc(), lhs, rhs).getResult();
  }

  // ---- Call：函数调用（简化：调用 main 之外的函数暂用 generic，这里直接返回第一个参数占位）----
  mlir::Value genCall(CallExprAST &call) {
    // 简化版：实参全 codegen，调用 func.call。
    SmallVector<mlir::Value, 4> args;
    for (auto &a : call.Args)
      if (auto v = genExpr(*a))
        args.push_back(v);
    auto tensorType = UnrankedTensorType::get(builder.getF64Type());
    auto callOp = builder.create<mlir::func::CallOp>(
        builder.getUnknownLoc(), call.Callee, tensorType, args);
    return callOp.getResult(0);
  }

  // ---- VarDecl：codegen 初值，登记进符号表 ----
  mlir::Value genVarDecl(VarDeclExprAST &decl) {
    mlir::Value init = genExpr(*decl.InitVal);
    if (!init)
      return nullptr;
    variables.insert({decl.Name, init});
    return init;
  }

  // ---- Print ----
  mlir::Value genPrint(PrintExprAST &print) {
    mlir::Value v = genExpr(*print.Expr);
    if (!v)
      return nullptr;
    builder.create<toy::PrintOp>(builder.getUnknownLoc(), v);
    return v;
  }

  // ---- Return ----
  mlir::Value genReturn(ReturnExprAST &ret) {
    mlir::Value v;
    if (ret.Expr)
      v = genExpr(*ret.Expr);
    builder.create<toy::ReturnOp>(builder.getUnknownLoc(), v);
    return v;
  }

  // ---- cast helper（简化版 LLVM-style，用 static_cast 因为有 getKind 可判别）----
  template <typename T>
  T &cast(ExprAST &e) {
    return static_cast<T &>(e);
  }
};

}  // namespace

// 入口：把 ModuleAST 翻译成 MLIR ModuleOp。
mlir::OwningOpRef<mlir::ModuleOp> mlir::toy::mlirGen(mlir::MLIRContext &ctx,
                                                      ModuleAST &moduleAST) {
  MLIRGenImpl impl(ctx);
  auto mod = impl.gen(moduleAST);
  if (failed(mlir::verify(mod)))
    return nullptr;
  return mod;
}
