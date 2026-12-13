# Linux 底层实验

一个实验对应一个可以编译、调试和验收的工程。仓库保留初始代码、公开测试与实验讲义，学习者在自己的副本里实现核心功能。

| 章节 | 核心问题 | 实验资料 |
| --- | --- | --- |
| 2.1 · C、GNU C 与 x86-64 | 回调只拿到一个嵌入成员的地址，怎样找回原任务，再跟踪它的一次输出？ | [实验讲义](2.1-01-intrusive-queue/LAB.md) · [起始代码](2.1-01-intrusive-queue/student/) · [报告模板](2.1-01-intrusive-queue/REPORT.md) |
| 2.2 · 执行上下文、锁、原子操作与 RCU | 两个读者共用一份配置，怎样避免少计一次访问，又能在更新后安全回收旧版本？ | [实验讲义](lab2_2/LAB.md) · [两个填空](lab2_2/lab.c) · [报告模板](lab2_2/REPORT.md) |

## 获取 2.1

`main` 是课程目录，`lab-2.1` 保留本节起点。已有导师部署目录时直接使用该目录。需要独立副本时，在 Ubuntu 22.04 x86-64 终端中执行以下命令。

```sh
git clone --branch lab-2.1 https://github.com/yidau/linux_lab_learning.git
cd linux_lab_learning/2.1-01-intrusive-queue
make smoke
```

`make smoke` 只检查起始环境。使用导师模式时，先完成讲义 B、C 两节所需的前置考核，再进入实现。届时可以在自己的工作分支记录修改。

```sh
git switch -c work/2.1
make grade
```

初始状态下功能项会失败。按照讲义逐步完成 `student/`，保留测试原样。最后提交两份实现文件与 `REPORT.md` 中的证据。自动测试只判断可观察行为，机制解释由人复核。

## 获取 2.2

`lab-2.2` 保留本节起点。导师已部署的副本可直接使用。另取一份时，在 Ubuntu 22.04 x86-64 上执行以下命令。

```sh
git clone --branch lab-2.2 https://github.com/yidau/linux_lab_learning.git linux-2.2
cd linux-2.2/lab2_2
make deps
make smoke
```

`make deps` 只在工程的 `.deps/` 里解包 Ubuntu 的 liburcu 软件包，无需 sudo。`make smoke` 检查对照组和 RCU 探针。导师模式下先完成前置考核，再依次手写 `lab.c` 的两处标记，以 `make count` 和 `make life` 单独验收。起始 `make grade` 应为 0/2。

本仓库为独立设计的 Linux 用户态教学实验，采用课程讲义、起始分支和本地自测的组织方式。各实验的技术来源见对应讲义。
