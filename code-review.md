# xv6 2026 Util 实验代码审查

审查版本为 `b324598`，依据 [MIT 6.1810 Util 实验要求](https://pdos.csail.mit.edu/6.1810/2026/labs/util.html) 和本地 [grade-lab-util](grade-lab-util)。作者已通过官方评分。本次审查以源码检查和 QEMU 补充测试为主，未重新运行完整评分。

建议先修复 **14 字节文件名漏匹配、exec 失败后子进程继续遍历、memdump 的内存访问和错误提示**。这些问题分别涉及目录项的存储格式、进程控制流和字节缓冲区的读取方式。

## QEMU 中已复现的问题

以下结果来自该版本。文件名测试在新建的目录中执行。

| 操作 | 实际结果 | 预期或建议 |
|---|---|---|
| `mkdir t`，然后 `echo > t/abcdefghijklmn`，再执行 `find t abcdefghijklmn` | `ls t` 能看到文件，`find` 无输出 | 输出 `t/abcdefghijklmn` |
| `echo > t/b`，然后 `find t b -exec missing` | 无错误提示 | 建议报告命令执行失败并立即退出子进程 |
| `echo a \| memdump s` | 报告格式 `'c'` 数据不足 | 应报告格式 `'s'` 数据不足 |
| `echo 3000000000 4294967296 \| sixfive` | 只输出 `0` | 应只输出 `3000000000` |
| `sleep -1` | 直接返回 | 若保留负数检查，应在转换前识别负号 |

下面的行号对应审查版本。除上述现象外，其余风险来自源码分析。

## 1. sleep

[user/sleep.c](user/sleep.c#L8) 已处理缺少参数的情况，并通过 `pause(ticks)` 等待指定的时钟滴答数，满足基本要求。

**负数检查没有达到预期。** [xv6 的 atoi](user/ulib.c#L102) 只读取开头连续的十进制数字。因此 `atoi("-1")` 返回 0，`atoi("12abc")` 返回 12。转换后的 `ticks < 0` 无法识别输入的负号。

若希望严格检查参数，可以要求 `argc == 2`，拒绝空串和非数字字符，并在累积数值前检查范围。课程未明确要求严格校验所有非法参数。未使用的 `kernel/fcntl.h` 可以删除。

## 2. sixfive

[user/sixfive.c](user/sixfive.c#L28) 的三状态解析逻辑正确。非法字段会一直被忽略到下一个分隔符。状态保存在读取循环外，能处理跨缓冲区的数字，也能输出文件末尾没有分隔符的合法数字。

- **整数溢出**。第 48 行用有符号 `int` 累积数值，超过范围会产生未定义行为。输入中的长数字串即使最终被判为非法字段，也可能先触发溢出。可用 `uint64` 配合 `%lu` 扩大范围，并在乘加前检查上限。若要支持任意长度，保存数字串，同时用 `r = (r * 10 + digit) % 30` 更新余数，字段结束时检查能否被 5 或 6 整除。
- **读取失败**。第 38–56 行将 `read() < 0` 和 EOF 合并处理。应在输出末尾数字前检查 `len < 0`，报告错误并返回，避免输出不完整的数字。
- **可维护性**。用 `sizeof(buf)` 代替读取长度 512，给枚举命名并用该类型声明状态。宏 `isnum` 和 `issixfive` 可能重复求值，当前传入普通变量是安全的。若将来需要传入带副作用的表达式，建议改用内联函数。

## 3. memdump

[user/memdump.c](user/memdump.c#L61) 按格式拆分函数，固定宽度格式在读取前检查剩余长度。大写 `S` 遇到 NUL 或数据末尾停止，并在存在 NUL 时消费该字节，这一点应保留。

### 3.1 按字节复制多字节值

第 68、83、98、128 行通过强制转换后的指针解引用。格式 `ci` 会先消费一个字节，接下来的地址可能不满足 `int` 的对齐要求。即使硬件允许未对齐访问，直接按另一种类型读取字符数组也存在 C 语言类型别名风险。

建议先检查长度，再复制到对齐正确的局部变量。以下示例采用第 3.3 节的长度管理方案。

```c
static int
dumpi(char *data, int len)
{
  int x;
  if (len < (int)sizeof(x)) {
    fprintf(2, "memdump: not enough data for 'i'\n");
    return -1;
  }
  memcpy(&x, data, sizeof(x));
  printf("%d\n", x);
  return sizeof(x);
}
```

对 `p`、`h`、`s` 分别使用 `uint64`、`short`、`char *` 局部变量。对于小写 `s`，长度检查只能保证指针本身的字节足够，调用者还需确保指针指向有效的 C 字符串。

### 3.2 修正报错和未知格式处理

- [第 124 行](user/memdump.c#L124) 的 `dumps()` 应输出 `memdump: not enough data for 's'`。评分脚本中的短输入测试只检查了通用错误前缀，没有覆盖此处的格式字符。
- [第 163 行](user/memdump.c#L163) 的 `switch` 缺少 `default`。例如格式 `ixi` 遇到 `x` 会沿用前一个 `i` 返回的 4，使指针多移动 4 字节，剩余长度却没有减少。建议遇到未知格式时报告错误并立即返回，防止后续越界读取。

### 3.3 统一维护指针和剩余长度

目前辅助函数修改 `*len`，调用者移动 `data`。建议让所有辅助函数按值接收剩余长度，只返回消费字节数或 -1，由调用者统一更新。

```c
if (ret < 0)
  return;
data += ret;
len -= ret;
```

这样每次成功解析后，`data + len` 都指向原始有效数据的末尾。改动时要同步删除各辅助函数中对长度的扣减，避免重复扣减。

## 4. find

### 4.1 先将目录项名称转换为 C 字符串

[第 43–47 行](user/find.c#L43) 将 `de.name` 传给 `strcmp` 和内部使用 `strlen` 的 `full_path`。[kernel/fs.h](kernel/fs.h#L54) 规定 `DIRSIZ` 为 14，名称占满 14 字节时没有结尾的 NUL。继续读取数组外的字节可能导致漏匹配或拼接错误路径。

在每次读取有效目录项后复制并补齐终止符，后续比较、拼接和递归都使用转换后的名称。

```c
if (de.inum == 0)
  continue;

char filename[DIRSIZ + 1];
memcpy(filename, de.name, DIRSIZ);
filename[DIRSIZ] = '\0';
if (!strcmp(filename, ".") || !strcmp(filename, ".."))
  continue;

char *fp = full_path(path, filename);
```

匹配目标时也要改用 `strcmp(filename, name)`。

### 4.2 路径与文件描述符

- [full_path](user/find.c#L11) 的分配大小 `n1 + n2 + 2` 正确。第 18、77 行的 `malloc` 都应检查返回值。父路径已有尾部斜杠时可避免重复添加。
- [find](user/find.c#L35) 用 `goto out` 统一关闭描述符是合理的。建议区分普通文件、打开失败、获取元数据失败和目录读取失败，避免静默漏掉子树。
- 递归时每层保留一个目录描述符。[NOFILE](kernel/param.h) 为 16，标准输入输出和错误流通常占用 3 个。深目录可能耗尽描述符，子进程还会继承这些描述符。进阶方案是先收集待遍历路径，关闭目录后再递归，代价是额外内存。

## 5. find -exec

### 5.1 失败的子进程必须退出

[第 52–55 行](user/find.c#L52) 中，只有成功的 `exec` 才会替换当前程序。失败时子进程会继续调用 `wait` 并进入后续遍历。父子进程继承的目录描述符共享文件偏移量，因此子进程可能消耗父进程尚未读取的目录项。当前代码还会在 `fork` 失败时调用 `wait`。

建议明确区分三条执行路径。

```c
int pid = fork();
if (pid < 0) {
  fprintf(2, "find: fork failed\n");
} else if (pid == 0) {
  exec(cmd[0], cmd);
  fprintf(2, "find: exec %s failed\n", cmd[0]);
  exit(1);
} else {
  wait(0);
}
```

### 5.2 简化参数构造

[第 75–82 行](user/find.c#L75) 的下标计算正确。可用 `kernel/param.h` 中的 `MAXARG` 声明参数数组，让 `ncmd` 只表示命令及固定参数的数量。在确保有两个空位后，将匹配路径写入 `cmd[ncmd]`，将空指针写入 `cmd[ncmd + 1]`。这样可去掉动态分配和多处下标换算。

## 6. 工程检查与回归测试

[Makefile](Makefile#L203) 已加入新增程序，原有的 memdump 保持可用。[time.txt](time.txt) 已提交。仅供本文件使用的辅助函数可声明为 `static`，只读路径参数可使用 `const char *`。

修复后先重跑文首的五组复现用例，再补充以下检查。

- [ ] `echo xv6 6th 1a5 /6, | sixfive` 只输出 6。另测数字跨越第 512 字节且末尾没有换行。
- [ ] `echo abcde | memdump ci` 输出字符 a 和后四个字节对应的整数。即使运行成功，也应检查实现是否避免了未对齐解引用。
- [ ] `echo abcdefg | memdump ixi` 在未知格式处安全停止。
- [ ] `find . README -exec echo a b c` 正确保留固定参数并在末尾追加路径。
- [ ] 创建多个同名目标后执行不存在的命令，确认每个目标只报告一次失败，遍历正常结束。
- [ ] 在宿主机运行 `make grade`，确认原有评分项没有回归。
