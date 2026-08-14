# Kaleidoscope 示例：可变变量（第 7 章）
# 用 var 声明可变变量，可以在 var/in 体内重新赋值。

# 简单的可变变量演示
def bump(x)
  var a = x in (a = a * 2);

bump(21);       # = 42

# var 里嵌套 var
def add_and_double(x, y)
  var s = x + y in
    var d = s in (d = d * 2);

add_and_double(3, 4);   # (3+4)*2 = 14

# 注意：Kaleidoscope 没有"语句序列"运算符（; 不是分隔符），
# 所以一个表达式里只能做一次赋值后再返回该变量。
# 要做"循环里多次赋值"需要更复杂的写法，这里保持简单。
