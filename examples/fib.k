# Kaleidoscope 示例：函数与递归（第 5 章控制流后可用）
# 递归 fib
def fib(x)
  if x < 3 then
    1
  else
    fib(x-1) + fib(x-2);

fib(10);   # = 55
fib(20);   # = 6765

# 阶乘（用 if）
def fact(n)
  if n < 2 then 1 else n * fact(n - 1);

fact(5);   # = 120
