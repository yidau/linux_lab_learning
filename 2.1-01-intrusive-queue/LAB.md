# 2.1　从队列节点到一次 write

**C、GNU C 与 x86-64 基础 · 一个实验，一条执行路径**

> 导师模式的起始状态为前置考核。先看 A–D。导师确认通过后，才按当轮任务进入 E–I。后半部分是完整实验说明，无须一次做完。

## A. 基本信息

三个任务等待处理。第二个带有紧急标志，但本实验仍按 FIFO 出队。队列只接触任务内的一个 `hook`，回调也只收到这个成员的地址。**怎样证明回调找回了原来的那个任务，并把它的内容传到了输出系统调用？**

```text
                      create(id)
                          │
                          ▼
   items[i]         ┌─────────────┬───────────────────┐
   struct job       │ flags · id …│ link              │
                    └─────────────┴─────────┬─────────┘
                                            │ struct hook *
           q_load → q_push → 队列 → q_pop ────┘
                                    │
                                    ▼
                             dispatch(node, fn)
                                    │ 间接调用
                                    ▼
                              recover(node)
                                    │ struct job *
                                    ▼
                          emit → write → Linux
```

- **目标**　在正常执行和中途失败两条路径上维护对象身份与生命周期，用地址、测试、反汇编和调用栈解释结果。
- **规模**　预计 5–8 小时，可分多次完成。中等难度，难点在两层指针、宏实参求值、错误回滚和机器级证据的对应。
- **涉及技术**　GNU C11、结构体布局、内嵌节点、位掩码、函数指针、x86-64 System V ABI、GDB、objdump、ASan 与 UBSan。
- **来源与边界**　自拟用户态工程，借鉴 [Linux 的嵌入式链表节点](https://docs.kernel.org/core-api/list.html) 和 [Linux v6.12 的 GNU C 环境](https://docs.kernel.org/6.12/process/programming-language.html)。本队列为单线程、单向、以空指针结束的 FIFO。内核 `list_head` 是循环双向链表。只读对照红黑树、per-CPU、同步与异常入口，不实现调度器、锁或内核模块。

## B. 前置知识

| 动手前需要会什么 | 在哪里用到 |
| --- | --- |
| 区分对象、指针变量、指针的值和所指对象，辨别 `.`、`->`、`&`、`*` | 描述 `items[i]` 与 `items[i].link`，理解 `q_pop` 的输出参数 |
| 顺着数组和结构体找到成员，知道局部对象何时失效 | 判断回调能否继续使用一个地址 |
| 看懂函数原型、返回值、基本条件分支和按位运算 | 区分回调、失败码和紧急标志 |
| 知道先进先出和空队列的含义，能手画两个节点 | 推演一次出队后留下的连接 |

不要求提前写出 `container_of`、背出寄存器表或掌握红黑树平衡算法。它们分别属于本次实现、观察和阅读的内容。

## C. AI 辅助知识准备

按薄弱点选读，建议控制在 20–30 分钟。以下问题供自学，导师会根据实际回答调整，不逐题照问。

| 概念 | 可以问 AI 的问题 | 最短阅读位置 |
| --- | --- | --- |
| 地址与步长 | 数组里两个相邻结构体的地址差，为什么可能与字段大小之和不同？ | [宋劲杉《Linux C 编程一站式学习》第 23 章](https://akaedu.github.io/book/ch23.html) 第 3、5、6、8 节，工程 `include/lab.h` |
| 所有权与生存期 | 把对象的地址放进队列，能让它活得更久吗？请用另一个例子解释。 | `tools/demo.c` 的 `items` 与 `tests/check.c` 的 `create/destroy` |
| 预处理 | 怎样用一个带计数器的函数观察宏参数到底执行了几次？ | [宏定义](https://akaedu.github.io/book/ch21s02.html)、[GCC 的重复求值说明](https://gcc.gnu.org/onlinedocs/cpp/Duplication-of-Side-Effects.html) |
| 调用边界 | 为什么一个函数指针也能产生调用栈帧？ | `tools/demo.c` 的 `callback` 与 `dispatch`、[GDB 寄存器](https://sourceware.org/gdb/current/onlinedocs/gdb.html/Registers.html) |

**准备完成标准**　能解释一个地址指向哪一层对象，能预测改变一个指针或结束其所指对象的生命周期会产生什么影响，并能对简单队列场景给出依据。实现中用到的 Linux 源码按 J 节定位，先独立尝试后再读宏定义。

## D. 环境要求

- 目标为 VMware 中的 Ubuntu 22.04 LTS，x86-64。验证基线为 Ubuntu 22.04.5、内核 `6.8.0-149-generic`、GCC 11.4、Make 4.3、GDB 12.1、binutils 2.38。J 节固定的 Linux v6.12 为上游阅读版本。
- 所需工具包括 GCC 和 libc 开发头文件、GNU Make、Bash、coreutils、GDB、objdump、ASan 和 UBSan 运行库。普通用户可构建并调试自己的子进程，无需 sudo 或修改内核参数。
- 导师部署时通过 SSH 使用个人虚拟机，在 `~/cpp/2.1-01-intrusive-queue` 工作。独立克隆仓库时进入同名子目录即可。地址、认证材料只在个人环境管理，不写进报告。
- 编译参数见 `Makefile`。默认 `-std=gnu11 -O0 -g3 -fno-omit-frame-pointer` 便于观察。地址随机化可以保留。不要把某次绝对地址当成预期值。

## E. 实验任务

所有修改集中在 `student/owner.h` 和 `student/queue.c`。不要改接口、字段顺序、测试或驱动来绕过失败。以下是同一程序的里程碑。

### 1　从回调参数找回对象

- 实现 `LAB_OWNER_OF(ptr, type, member)`。对有效的、仍存活的外层对象的嵌入成员，返回正确的 `type *`。用 `offsetof`、GNU `typeof` 和语句表达式，确保实参只求值一次。禁止写死偏移、对象类型、全局查表或额外的外层对象指针。只要求处理本实验用到的非 const、非变长成员。
- `recover(node)` 是真正被函数指针调用的回调。用上述宏完成转换，对 `NULL` 返回 `NULL`，保留 `noinline`。不能由任意独立的 `struct hook` 伪造 `struct job`。
- `LAB_SET_FLAG(byte, mask)` 是可在无花括号的 `if/else` 中使用的 `do … while (0)` 语句宏。分别只求值一次，置指定的位并保留其余位。`job_urgent` 为 `static inline`，对有效对象返回严格的 0 或 1。检查 `JOB_URGENT` 所指的位。

### 2　让节点按身份进入和离开队列

队列和节点由调用者清零初始化。入队后对象及队列地址须保持稳定。队列借用节点，不复制、不分配、不释放它。空队列的首尾均为空且长度为零。非空队列从头沿 `next` 恰好到达 `len` 个不同节点，最后一个是 `tail`，尾节点无后继。队内节点的 `owner` 指向该队列，脱离后 `next` 和 `owner` 均为空。

| 接口 | 成功返回 0 | 失败行为 |
| --- | --- | --- |
| `q_push(q, node)` | 常数时间追加到尾部 | 已属于任一队列时返回 `-EBUSY` |
| `q_pop(q, out)` | 常数时间移除头节点，通过 `*out` 交还原地址 | 空队列返回 `-ENOENT`，并令 `*out` 为空 |
| `q_remove(q, node)` | 按地址摘除指定节点，可以线性查找 | 已摘除、尚未入队或属于其他队列时返回 `-ENOENT` |

以上接口的必需指针为空时返回 `-EINVAL`。失败不得损坏队列或节点。`out` 是调用者独立的输出变量地址，不与队列内部字段重叠。禁止通过值相等替代对象身份判断。

### 3　把分配失败也当作正常路径设计

`q_load(q, n, create, destroy)` 只接受空队列。参数指针无效返回 `-EINVAL`，非空队列返回 `-EBUSY`，`n > BATCH_LIMIT` 返回 `-E2BIG`，零个任务成功且不调用工厂。边界检查须在任何可能回绕的运算、窄化或分配前完成。测试含 `SIZE_MAX`。

正常时按 1 到 n 依次调用 `create(id)`，将返回对象的内嵌节点入队。工厂返回独立且已初始化的任务，或以 `NULL` 指示失败。成功后由调用者负责最终释放。创建失败立即停止，返回 `-ENOMEM`。本批已取得的每个对象必须先脱离队列，再恰好交还 `destroy` 一次，队列恢复为空。入队若意外失败也要清理并传回该错误。只能通过回调回收，驱动和测试的存储来源不同。

### 4　沿同一次分发核对机器行为

在正常路径上追踪第一个任务。在 `REPORT.md` 中把成员地址、回调的参数与返回值、间接调用、栈帧和第一次标准输出关联起来。再用变更布局的构建作对照。最后为同一个队列写一段内核设计评审，要求见 H 节。

## F. 工程结构和代码

| 文件 | 负责人 | 用途 |
| --- | --- | --- |
| `Makefile`、`include/lab.h` | 导师 · 基础设施 | 构建入口、结构定义、接口、上限和错误码 |
| `tools/demo.c` | 导师 · 驱动 | 使用静态数组提供任务，分发回调，核对身份，向标准输出写结果 |
| `tools/trace.gdb`、`tools/syscall.gdb` | 导师 · 调试 | 停在第一条回调指令、返回点和系统调用边界 |
| `student/owner.h` | 学习者 · 核心 | 两个宏及内联函数。初始版本不恢复对象、不修改标志 |
| `student/queue.c` | 学习者 · 核心 | 回调和四个队列接口。初始版返回 `NULL` 或 `-ENOSYS` |
| `tests/check.c`、`tools/grade.sh` | 导师搭建，学习者分析 | 身份、求值次数、边界、故障注入、内存检查和分项结果 |
| `REPORT.md` | 学习者 · 记录 | 预测、观测、解释和证据局限 |
| `build/` | 自动生成 | 二进制与预处理输出，已忽略 |

## G. 实验操作

### 部署期 · 基础检查

以下命令均在虚拟机实验目录运行。已有独立克隆时，以仓库内的同名目录为准。

```sh
cd ~/cpp/2.1-01-intrusive-queue
make smoke
```

起始基线为普通、宽布局和消毒器三次 `PASS infra`，并能在 GDB 中停到 `main`。`make smoke` 不要求核心功能已经完成。初始 `make grade` 预期为 0/9，主程序会报告 `q_load returned -38`。这些结果不代表考核已通过。

### 实践期 · 前置考核通过后开放

**布局预测。** 先读 `include/lab.h`，画出一个任务中各字段和填充的位置，再比对以下输出。记录同一次运行内的地址差，不能跨进程相减。

```sh
make
./build/demo --layout
make build/demo-wide
./build/demo-wide --layout
gdb -q -nx -batch -ex 'ptype /o struct job' ./build/demo
```

**局部验证。** 只运行当前步骤对应的命令。每次修改源文件后先用 `make` 重建普通版本。`make expand` 显示回调预处理后的代码，完整内容保存在 `build/demo.i`。

```sh
make
make expand
./build/check owner
./build/demo --probe
./build/check flags
./build/check fifo
./build/check edges
./build/check batch
```

失败会给出第一个未满足的断言和源码行。出现卡住时用 Ctrl+C 停止。要定位某次错误路径，可用 `gdb -q --args ./build/check batch`，在 `q_load`、`create` 或 `destroy` 设断点，用 `run`、`bt`、`print *q`、`next` 和 `continue` 观察当前栈帧中的变量。用 `quit` 退出。

**正常分发和总体验证。** 预期输出为 ID 依次为 1、2、3，只有 ID 2 的 urgent 为 1。每个自动检查限时 10 秒，超时应先检查链表是否成环。普通版、宽布局和消毒器有各自的构建产物。

```sh
make grade
./build/demo
# 需要隔离失败时，仅选相应目标
make test
make wide
make sanitize
```

**从源码到指令。** `--probe` 使用同一个回调单独检查 `0x12345678` 的字节顺序。随后切回完整分发路径，比较两个构建中的地址计算。这里的 GDB 脚本是观察工具，命令退出成功不等于被调试程序通过测试。

```sh
gdb -q -nx -batch -ex 'set args --probe' -x tools/trace.gdb ./build/demo
make asm
make trace
gdb -q -nx -batch -x tools/trace.gdb ./build/demo-wide
make syscall
```

1. `make asm` 对照源行与 Intel 语法指令。找出 `dispatch` 中经函数指针进行的调用、`recover` 中与布局有关的指令及返回点。若看不到预想的助记符，解释实际出现的等价指令。
2. `make trace` 在 `*recover` 的机器入口取样。比较 `$rdi` 与 `&items[0].link`，用 `bt` 记录调用者，`finish` 后比较 `$rax` 与 `&items[0]`。入口可能还没把参数存入栈槽，此时 GDB 的形参显示可能与寄存器不同。需要时用 `si` 逐条走过序言再比对。
3. `make syscall` 观察第一个 `write` 的进入与返回。先确认 `fd=1`、内容确为第一个任务且栈中有 `emit`，排除错误输出。观察 `orig_rax`、`rdi`、`rsi`、`rdx`、返回的 `rax` 和实际缓冲区。脚本的 `$pc-2` 针对此处 x86-64 的两字节 `syscall` 指令。缺少本机 glibc 源文件时仍可观察寄存器、栈和指令。
4. GDB 在这里显示用户进程和系统调用边界。按 J 节把边界之后的路径标为源码推断，勿把它当成实测内核调用栈。普通函数、系统调用与同步异常须分别解释。

## H. 验收标准

### 自动检查

`make grade` 应为 **9/9**，且退出码为 0。任何一项失败保留原始断言、退出码或消毒器信息。未报告问题只覆盖本次执行过的路径。

| 项目 | 对照与通过条件 |
| --- | --- |
| owner、flags | 数组不同元素和另一种外层类型均能恢复身份。带副作用的实参各求值一次，置位保留其他位，重复置位结果稳定 |
| fifo、edges | 空、单节点、多节点、重复入队、跨队列、头中尾删除、重复摘除、节点复用、无效参数均满足 E 节契约 |
| batch | 依次令第 1 到 4 次创建失败，检查已释放个数、脱链状态和空队列。零、最大合法数量、超限、`SIZE_MAX` 及非空队列符合约定 |
| changed layout、ASan + UBSan | 改变布局后整套测试仍通过。普通布局在消毒器下无已检测到的泄漏、无效访问或未定义行为 |
| dispatch、dispatch (wide) | 两种布局均按预期分发三个原始对象，标志和顺序正确 |

### 机制复核

把以下证据填入 [REPORT.md](REPORT.md)，并让导师核对实现。仅有测试分数不足以判断解释是否正确。

- **对象身份**　用同一次运行的地址、布局对照和指令解释回调结果。标出填充、数组步长、小端字节序。比较宏展开与内联函数调用，说明 `inline` 对最终指令的影响如何验证。
- **生命周期**　画出一次中途分配失败的时间线，标出对象所有者、摘除时刻和回收次数。说明极大输入在哪一步被拒绝，错误的检查顺序会怎样。
- **机器边界**　将 `main → dispatch → recover` 和 `main → emit → write` 分别映射到源码与调用栈，指出参数、返回值和特权级变化的证据与局限。对比一次缺页异常的进入原因。解释哪些约定属于本机 ABI，哪些属于可移植的 C 接口。
- **同一队列的内核设计评审**　引用 J 节符号，分别讨论按到达顺序、按键排序、每 CPU 独立持有任务三个要求。指出各自需要的节点或访问方式。假设另一 CPU 读取刚发布的队头，解释 `volatile`、`READ_ONCE` 和 `WRITE_ONCE` 各自不能保证什么，还需考虑哪些顺序与生命周期条件。列出驱动中两处不能原样带入内核的 libc 依赖。只需读懂和评审，不增加并发实现。

## I. 思考题

1. 如果把 `link` 调到首字段，哪类错误可能暂时通过？现有哪项观察能揭穿它？
2. 队尾和已摘除节点都可能具有空的 `next`。如何用你的测试区分这两种状态？
3. `create` 第三次失败时，若先销毁对象再操作其节点，哪一次访问最先失去依据？
4. 一次运行中 `bt` 的形参显示与入口寄存器不一致时，如何判断是传参错误还是取样时机导致？
5. 看到了三行输出，能否据此确定发生了三次系统调用？需要怎样的独立证据？
6. 如果另一个 CPU 在看到队头后立即读取任务 ID，成功的单线程测试能排除哪些问题，又留下了哪些问题？

## J. 参考资料

### 实现与调试时查阅

- [Linux v6.12 Programming Language](https://docs.kernel.org/6.12/process/programming-language.html) 核对 GNU C11 和编译器扩展。GCC 手册按需查看 [typeof](https://gcc.gnu.org/onlinedocs/gcc/Typeof.html)、[语句表达式](https://gcc.gnu.org/onlinedocs/gcc/Statement-Exprs.html)、[offsetof](https://gcc.gnu.org/onlinedocs/gcc/Offsetof.html) 和 [语句宏中的分号](https://gcc.gnu.org/onlinedocs/cpp/Swallowing-the-Semicolon.html)。
- [x86-64 psABI](https://gitlab.com/x86-psABIs/x86-64-ABI) 查函数调用约定，[syscall(2)](https://man7.org/linux/man-pages/man2/syscall.2.html) 查系统调用架构表。[objdump 手册](https://sourceware.org/binutils/docs/binutils/objdump.html) 查 `-d`、`-S` 和 `--disassemble`。

### 独立尝试后对照上游 Linux v6.12

| 观察对象 | 最短源码阅读路径 |
| --- | --- |
| 内嵌节点 | [include/linux/list.h 的 list_entry](https://github.com/torvalds/linux/blob/v6.12/include/linux/list.h#L561) → [include/linux/container_of.h 的 container_of](https://github.com/torvalds/linux/blob/v6.12/include/linux/container_of.h#L15-L20)。比较类型检查和参数求值 |
| 排序与局部性 | [红黑树文档](https://docs.kernel.org/6.12/core-api/rbtree.html)、[kernel/sched/fair.c 的 __enqueue_entity](https://github.com/torvalds/linux/blob/v6.12/kernel/sched/fair.c#L800-L807)。只定位树根、内嵌节点和比较器 |
| 每 CPU 数据 | [kernel/sched/core.c 的 runqueues](https://github.com/torvalds/linux/blob/v6.12/kernel/sched/core.c#L114) → [kernel/sched/sched.h 的 cpu_rq 与 this_rq](https://github.com/torvalds/linux/blob/v6.12/kernel/sched/sched.h#L1252-L1254)，对照 [this_cpu 操作](https://github.com/torvalds/linux/blob/v6.12/Documentation/core-api/this_cpu_ops.rst) |
| 单次访问与同步 | [include/asm-generic/rwonce.h](https://github.com/torvalds/linux/blob/v6.12/include/asm-generic/rwonce.h)、[volatile 的限制](https://docs.kernel.org/6.12/process/volatile-considered-harmful.html)、[内存屏障文档](https://docs.kernel.org/6.12/core-api/wrappers/memory-barriers.html)。只查单次访问、编译器屏障与发布获取的区别 |
| 传统 x86-64 系统调用入口 | [entry_SYSCALL_64](https://github.com/torvalds/linux/blob/v6.12/arch/x86/entry/entry_64.S#L83) → [do_syscall_64](https://github.com/torvalds/linux/blob/v6.12/arch/x86/entry/common.c#L70) → 经分派到 [fs/read_write.c 中的 write 与 ksys_write](https://github.com/torvalds/linux/blob/v6.12/fs/read_write.c#L680-L705) |
| 同步异常对照 | [arch/x86/mm/fault.c 的 exc_page_fault](https://github.com/torvalds/linux/blob/v6.12/arch/x86/mm/fault.c#L1401)。只比较触发原因和入口信息，无须故意引发崩溃 |
