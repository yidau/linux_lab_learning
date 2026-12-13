# 2.2 · 换了配置，旧指针还能用多久？

**起始阶段｜前置考核待完成，上机待开放。** 现在只需看 A–C。导师确认通过后再进入 E、G。每次只做一项。

## A. 基本信息

一个服务用 `cur` 指向当前配置。读者甲拿到 v1，写者切换到 v2，甲还要用一次手里的指针。与此同时，多个读者都会给配置的访问计数加一。

**目标**　沿着同一份配置的访问和回收过程，解释每一处共享状态由谁保护，以及在哪里可以等待。最后能给一段 Linux 代码标出执行上下文、锁的范围与对象的存活边界。

**难度**　中等。只需手写一条返回语句和三个函数调用。主要难点是区分计数变化、指针发布、读者退出这三件事。

**设计来源**　自拟单实验。采用 [Userspace RCU 0.13.1](https://github.com/urcu/userspace-rcu/blob/v0.13.1/doc/rcu-api.md) 运行读写线程，用 [Linux v6.12 通知链](https://github.com/torvalds/linux/blob/v6.12/kernel/notifier.c#L171-L219) 对照。涉及 C11 原子读改写、pthread 互斥锁、RCU 读侧临界区与宽限期。只运行用户态程序，不加载模块，不实现 RCU 算法，也不测内核中断延迟。

| 阶段 | 预计用时 |
| --- | ---: |
| 读题与自适应前置考核 | 10–15 分钟 |
| 两项上机，含看接口、思考、手写、调试和复测 | 55–70 分钟 |
| 对照源码、验收与复盘 | 10–15 分钟 |
| **合计** | **75–100 分钟** |

另留 20 分钟给答疑、工具等待和意外排错，按上限共 120 分钟。导师预先准备工程。明确暂停时停表。开始和结束每项时更新剩余估计，保留上表作初始参照。

## B. 前置知识

- 能画出 `struct cfg *p` 和 `cur` 分别指向哪个对象，用于判断改写一个指针会影响哪些访问。
- 能把一个普通整数的自增拆成读、计算、写，用于分析两条执行路径如何交错。
- 知道互斥锁限制的是遵守同一加锁约定的访问路径，用于划出写者的临界区。
- 知道线程可能被挂起，能区分主动等待与继续运行。内核回调的限制在 C 节中准备。

不要求预先会写 RCU 调用顺序、记忆内存序或推导汇编指令。

## C. AI 辅助知识准备

按需选读，约 5 分钟。下列问题供自学，前置考核另行互动。

| 概念与阅读位置 | 可以问 AI 的问题 |
| --- | --- |
| 指针副本与对象生存期。看 [Linux RCU 简介](https://docs.kernel.org/6.12/RCU/whatisRCU.html) 中读侧临界区的含义 | 能用两个指针和两个对象画出更新前后的箭头吗？ |
| 单次原子访问和读改写。看 [Linux Atomic types 的 API 分类](https://docs.kernel.org/6.12/core-api/wrappers/atomic_t.html)，用户态写法用 [C11 参考](https://en.cppreference.com/w/c/atomic/atomic_fetch_add) | 如果读和写各自都是原子的，中间还能插入别的访问吗？ |
| 上下文与锁。看 [锁类型的基本规则](https://docs.kernel.org/6.12/locking/locktypes.html) 和 [include/linux/notifier.h 第 16–36 行](https://github.com/torvalds/linux/blob/v6.12/include/linux/notifier.h#L16-L36) | 一个函数可能阻塞，调用前要检查调用位置的哪些条件？ |

**准备完成标准**　能追踪一次指针赋值，举出两个执行流交错的例子，并说明判断能否睡眠需要哪些上下文信息。预计 4 个主问题，按回答取舍。需要补充时单独编号。

## D. 环境要求

| 项目 | 本次配置 |
| --- | --- |
| 目标 | 经 SSH 登录指定的 VMware Ubuntu 22.04.5 LTS 虚拟机，普通用户，目录 `~/cpp/lab2_2` |
| 运行环境 | x86-64，发行版内核 `6.8.0-149-generic`。讲义引用的上游 Linux v6.12 仅作阅读对照 |
| 工具 | GCC 11.4、GNU Make 4.3、GDB 12.1、pthread、GNU timeout |
| 依赖 | Ubuntu Jammy amd64 的 `liburcu-dev` 和 `liburcu8` 0.13.1-1，工程内 `.deps/`，动态链接 `liburcu-memb.so.8` |
| 权限 | 无需 root、内核头文件、虚拟机设置变更或全局安装。独立新副本首次取依赖需能访问 Ubuntu 软件源 |

导师部署的目录已经具备依赖。你只需准备能登录虚拟机的终端和常用编辑器。交付包不含二进制、个人连接信息和学习记录。

## E. 实验任务

主线共 **2 项**，在同一个 `lab.c` 中完成。两个命令独立运行。代码行号按起始版，修改后用标记定位。

| 编号 | 目标与方式 | 位置 | 预计用时 | 单项证据 |
| --- | --- | --- | ---: | --- |
| 1/2 | 手写一次原子读改写，观察两个读者取得的旧值 | `lab.c:9` · `hit` · `TODO 1` | 25–35 分钟 | `make count` 的对照、总数、唯一数和 `PASS count` |
| 2/2 | 手写更新的收尾顺序，观察同一时刻的两份版本 | `lab.c:24` · `update` · `TODO 2` | 30–35 分钟 | `make life` 的版本、锁状态、回收事件和 `PASS life` |

### 任务 1/2 · 每次访问都拿到唯一的旧值

**已提供**

- `lab.h` 定义 `struct cfg`。`unsigned ver` 为版本，`atomic_uint hits` 为访问次数。`lab.c` 中 `unsigned hit(struct cfg *p)` 是骨架。`p` 有效，并发调用时调用者已进入读侧。首次单独检查时对象也始终有效。
- `lab.h` 已包含 `<stdatomic.h>`。可查 `atomic_fetch_add(obj, arg)` 的参数和返回值。`test.c` 的 `worker` 已处理线程和 RCU。`count` 先做单次检查，再用两个线程各调用 `N = 20000` 次。`UINT_MAX` 是 `<limits.h>` 中的无符号上限，测试把它作为占位信号，输入不发生回绕。

**你要实现**

只换 `return UINT_MAX;` 这一句。让 `p->hits` 通过一次原子读改写增加 1，返回增加前的值。输入 7 时应返回 7，字段变成 8。不能拆成独立的读、写，也不用加锁或改版本。`(void)p;` 可以保留。

`make count` 必须同时报告 `final=40000`、`unique=40000` 和 `PASS count`。不要求哪个线程先拿到 0。任务 2 可以保持原样。

### 任务 2/2 · 旧读者仍在使用 v1

**已提供**

- `lab.c` 中 `void update(struct cfg *next)` 已获得 `pthread_mutex_t mu`，并通过 [`rcu_xchg_pointer`](https://github.com/urcu/userspace-rcu/blob/v0.13.1/include/urcu/static/pointer.h#L135-L152) 换掉 `struct cfg *cur`。到达标记时 `next` 指向 v2，局部变量 `struct cfg *old` 保存原来的 v1。两个对象有效且不同。
- 下表是可用接口清单，排列与执行次序无关。

| 接口 | 位置与行为 |
| --- | --- |
| `void drop(struct cfg *p)` | `lab.h` 声明，`test.c` 实现。检查回收条件和对象身份，安全时才实际释放 |
| `int pthread_mutex_unlock(pthread_mutex_t *m)` | `lab.h` 包含的 `<pthread.h>`，释放调用线程持有的互斥锁，成功返回 0 |
| `void wait_gp(void)` | `lab.h` 声明，`test.c` 实现。检查写锁状态，采样当前版本，放行旧读者，调用真实的 `synchronize_rcu()` 并记录返回 |

**你要实现**

只把 `(void)old;` 换成三条调用，上表各用一次，自己决定参数与先后。要求等待期间写锁可用，旧读者能安全地最后访问一次 v1，函数返回时只回收 v1 一次。不要直接调用 `free`、用延时猜测时序或改动探针。

`make life` 应能同时观察到探针读 v2、旧读者仍读 v1，最后打印 `PASS life`。这个测试不调用 `hit`。

## F. 工程结构和代码

```text
lab2_2/
├── LAB.md        讲义
├── REPORT.md     证据与源码标注模板
├── Makefile      构建与分项检查
├── lab.h         数据结构和接口
├── lab.c         两处手写位置
├── test.c        线程、探针与测试
└── .gitignore    忽略本地依赖和产物
```

| 类别 | 负责人 | 范围 |
| --- | --- | --- |
| 基础 | Codex | `Makefile`、`lab.h`、`lab.c` 的全局变量、函数骨架和发布操作 |
| 辅助 | Codex | `test.c` 的 `new_cfg`、`meet`、`read_ver`、`wait_gp`、`drop` 等。`meet` 用两方 [pthread 屏障](https://man7.org/linux/man-pages/man3/pthread_barrier_wait.3p.html) 控制交错 |
| 核心 | 学习者 | `lab.c` 中 `hit` 的返回语句与 `update` 的收尾调用。其余代码不需要修改 |
| 测试 | Codex 搭建，学习者运行和解释 | `test.c` 的 `baseline`、`count`、`life` 和线程入口。结果记入 [REPORT.md](REPORT.md)，也可以直接发给导师 |

## G. 实验操作

### 部署期间的基础检查

导师在 Ubuntu 工程目录内完成。另取仓库副本时，将第一行换成该副本的 `lab2_2` 路径。`make deps` 使用系统现有软件源，在本目录下载并解包依赖，已有依赖时直接检查。

```sh
cd ~/cpp/lab2_2
uname -rm
gcc --version | head -1
make deps
make smoke
ldd ./check | grep urcu
```

起始包实测如下。`smoke` 故意不换版本，用于排除读者、同步和依赖本身的故障。

```text
split: saw=0,0 final=1
reader: first=v1
probe: cur=v1 lock=free
wait_gp: enter
reader: last=v1
wait_gp: returned
PASS smoke
```

起始版还实测到 `FAIL TODO 1`、`FAIL TODO 2` 和 `Checks: 0/2`。这时 `make grade` 返回非零符合预期。下面的通过信号是待验证的目标。

### 前置考核通过后 · 任务 1/2

在 Ubuntu 中进入 `~/cpp/lab2_2`。两个目标均会自动重新编译。先做第一项，核对结果后再进入第二项。

```sh
grep -n TODO lab.c
vim +9 lab.c
make count
```

比较 `split` 中两个线程保存的旧值和 `hit` 的总数、唯一数。对照组的 `meet()` 把两次读取都安排在两次写入之前。若单次检查就失败，可以用以下命令核对 7 的输入和函数返回值。

```text
gdb -q ./check
(gdb) tbreak hit
(gdb) run count
(gdb) p p->hits
(gdb) finish
(gdb) p first->hits
(gdb) continue
(gdb) quit
```

### 前置考核通过后 · 任务 2/2

```sh
vim +/TODO.2 lab.c
make life
```

沿 `reader: first`、`probe`、`reader: last`、`wait_gp: returned` 和 `drop` 追踪两个对象。遇到异常，只看第一处失败。必要时在探针入口比较局部指针和共享指针。

```text
gdb -q ./check
(gdb) break wait_gp
(gdb) run life
(gdb) p cur->ver
(gdb) up
(gdb) p old->ver
(gdb) continue
(gdb) quit
```

若还未调用探针，断点不会命中，可改用 `break update` 重跑。`make` 下每个测试限时 10 秒。直接用 GDB 调试没有此限制，卡住可按 Ctrl+C，用 `thread apply all bt` 检查会合点，再用 `kill` 结束进程。修正后重跑对应目标。地址、线程号和哪个线程先取得某个计数值可能改变。

两项均通过后用 `make grade` 汇总。只复跑上述两个测试，期望 `Checks: 2/2`。

## H. 验收标准

| 范围 | 要提供的证据 | 判据 |
| --- | --- | --- |
| 1/2 | `make count` 的 `split` 与 `hit` 输出、你写的返回语句 | 单次 7 变 8 且返回 7。两线程共 40000 次，旧值恰好覆盖 0–39999。能用交错顺序解释对照组为何少一次，并确认实现只有一次原子读改写 |
| 2/2 | `make life` 的事件行、你写的三个调用 | 对照 `smoke`，说明为何这次探针读到 v2 而甲最后读 v1。等待入口锁可用，等待返回后只回收 v1，退出时 v2 仍有效 |
| 复盘 | 用 [报告模板](REPORT.md) 在同一段 Linux 源码旁做三处简短标注 | 指出回调能否睡眠及其依据、哪段写操作受哪把锁保护、注销与回收边界。能区分实验中真实观测与内核源码推断 |

**证据边界**　`wait_gp: enter` 是探针入口。它放行旧读者后才进入库函数，旧读者可能已经退出，因此日志不能量出真实阻塞时长。`reader: last` 在读侧解锁之前打印。新读是写线程临时进入的另一个读侧临界区。`lock=free` 由单写者场景的 `trylock` 检查，无法证明多个写者在任意调度下都正确。重复通过也不能单独证明计数语句具有原子性。

**内核对照**　复盘只看 [`kernel/notifier.c` 第 171–219 行](https://github.com/torvalds/linux/blob/v6.12/kernel/notifier.c#L171-L219) 和 [回调上下文约定](https://github.com/torvalds/linux/blob/v6.12/include/linux/notifier.h#L16-L36)。用户态测试允许用屏障固定读者进度。不要把其中的阻塞调用照搬到内核原子上下文。按普通非 PREEMPT_RT 内核分析，区分 pthread 互斥锁和内核自旋锁。对象回收仅讨论已从此入口撤下、没有其他持有者的情形。注销代码本身并未释放外层对象。

## I. 思考题

以下问题用来选做复盘，不新增上机任务。

1. 两个读者各执行了一次原子读和原子写，如何利用 `split` 日志还原一次丢失的更新？
2. 如果手里只有 `probe: cur=v2 lock=free` 一行，你能断定旧版本可以释放吗？还需要哪条证据？
3. 如果甲把指针存起来，退出读侧后又解引用，现有证据还能支持哪一部分结论？
4. `atomic_notifier_call_chain` 名字里的 `atomic` 与 `atomic_uint` 分别约束什么？用源码和本次输出各举一例。

## J. 参考资料

**必读节选**　每处只读对应符号或段落。

- [Userspace RCU v0.13.1 API](https://github.com/urcu/userspace-rcu/blob/v0.13.1/doc/rcu-api.md) 中的 `rcu_read_lock`、`rcu_read_unlock`、`synchronize_rcu`。对照 [membarrier 示例](https://github.com/urcu/userspace-rcu/blob/v0.13.1/doc/examples/urcu-flavors/membarrier.c) 的线程注册方式。
- [Linux v6.12 RCU 简介](https://docs.kernel.org/6.12/RCU/whatisRCU.html) 的核心 API 部分，用于区分更新与回收。
- [Linux v6.12 通知链声明](https://github.com/torvalds/linux/blob/v6.12/include/linux/notifier.h#L16-L36)和[注销及回调实现](https://github.com/torvalds/linux/blob/v6.12/kernel/notifier.c#L171-L219)，用于复盘标注。

**按需查阅**

- [Linux 锁类型](https://docs.kernel.org/6.12/locking/locktypes.html) 与 [Linux 原子类型](https://docs.kernel.org/6.12/core-api/wrappers/atomic_t.html)。内核接口与用户态 C11 接口各有自己的使用约定。
- [POSIX 互斥锁](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html)和 [C11 原子读改写参考](https://en.cppreference.com/w/c/atomic/atomic_fetch_add)，用于查参数、旧值和返回规则。
