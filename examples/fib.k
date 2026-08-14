# Kaleidoscope 示例：斐波那契
# 定义 fib，然后调用 fib(10) 看结果（第 4 章 JIT 才能真正算出 55，第 3 章只能看 IR）。
def fib(x)
  if x < 3 then
    1
  else
    fib(x-1) + fib(x-2);

fib(10);
