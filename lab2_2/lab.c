#include <limits.h>
#include "lab.h"

struct cfg *cur;
pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;

unsigned hit(struct cfg *p)
{
    /* TODO 1 · 只换下面的 return。p 有效，调用者已进入读侧。
     * lab.h 的 p->hits 是 atomic_uint。用一次原子读改写加 1，
     * 返回修改前的值。例：原来是 7，返回 7，计数变 8。
     * 不加锁，不拆成读和写。可查 <stdatomic.h> 的 fetch 系列。
     * make count 应显示 PASS count。UINT_MAX 是未填标记。
     */
    (void)p;
    return UINT_MAX;
}

void update(struct cfg *next)
{
    pthread_mutex_lock(&mu);
    struct cfg *old = rcu_xchg_pointer(&cur, next);

    /* TODO 2 · 只把下面的占位行换成 3 个调用，每个用一次。
     * old 指向 v1，cur 已换成 v2，当前线程仍持有 mu。
     * 可选接口（无序）：drop(p) 回收指定配置，pthread_mutex_unlock(m)
     * 释放互斥锁，wait_gp() 等待宽限期。声明见 lab.h 和 pthread.h。
     * 等待时其他写者应能拿到锁，旧读者最后一次访问必须安全。
     * make life 应显示 PASS life。不要加延时或直接 free。
     */
    (void)old;
}
