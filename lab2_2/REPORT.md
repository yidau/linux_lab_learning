# 2.2 · 实验证据

上机开放后再填。可以直接把相同内容发给导师。

## 任务 1/2 · 计数

| 取证点 | 我的实测或解释 |
| --- | --- |
| `make count` 中 `split` 与 `hit` 的输出 | |
| 从两个线程的旧值还原一次交错 | |
| 我的语句怎样保证每次返回不同的旧值 | |

## 任务 2/2 · 生命周期

| 取证点 | 我的实测或解释 |
| --- | --- |
| `make life` 中从 `reader: first` 到 `drop` 的关键事件 | |
| 在 `probe` 行，甲的局部指针和 `cur` 各指向什么 | |
| 哪条证据支持回收判断，哪条日志无法给出实际等待时长 | |

## 验收复盘 · 在源码旁做三个标注

对照 [Linux v6.12 通知链](https://github.com/torvalds/linux/blob/v6.12/kernel/notifier.c#L171-L219) 和 [回调约定](https://github.com/torvalds/linux/blob/v6.12/include/linux/notifier.h#L16-L36)，用自己的话各写一句。

| 源码位置 | 标注问题 | 我的判断与证据 |
| --- | --- | --- |
| `atomic_notifier_call_chain` 调用回调处 | 回调能否睡眠，依据是什么？ | |
| `atomic_notifier_chain_unregister` 修改链表处 | 哪把锁保护哪几行，读者如何访问？ | |
| 同一注销函数的返回处 | 旧回调对象何时才可考虑回收，还要满足什么前提？ | |

`make grade` 的结果和仍有疑问的地方留在这里。
