#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lab.h"

static pthread_barrier_t gate;
static struct cfg *first;
static int want, waited, dropped;
static atomic_int last;

static void fail(const char *why)
{
    fprintf(stderr, "FAIL %s\n", why);
    fflush(NULL);
    _Exit(1);
}

static void ok(int err)
{
    if (err)
        fail(strerror(err));
}

/* 两个线程都到了这一行，才一起继续。不用 sleep 猜时序。 */
static void meet(void)
{
    int r = pthread_barrier_wait(&gate);
    if (r != PTHREAD_BARRIER_SERIAL_THREAD)
        ok(r);
}

static struct cfg *new_cfg(unsigned ver)
{
    struct cfg *p = malloc(sizeof *p);
    if (!p)
        fail("malloc");
    p->ver = ver;
    atomic_init(&p->hits, 0);
    return p;
}

static unsigned read_ver(void)
{
    rcu_read_lock();
    struct cfg *p = rcu_dereference(cur);
    unsigned v = p->ver;
    rcu_read_unlock();
    return v;
}

/* 计数对照。两个原子操作之间刻意插入一次会合。 */
enum { N = 20000 };
struct run {
    unsigned before;
    unsigned ticket[N];
    int split;
};
static struct run jobs[2];

static void *worker(void *arg)
{
    struct run *r = arg;
    rcu_register_thread();
    rcu_read_lock();
    struct cfg *p = rcu_dereference(cur);
    if (r->split) {
        r->before = atomic_load(&p->hits);
        meet();
        atomic_store(&p->hits, r->before + 1);
    } else {
        meet();
        for (int i = 0; i < N; ++i)
            r->ticket[i] = hit(p);
    }
    rcu_read_unlock();
    rcu_unregister_thread();
    return NULL;
}

static void pair(int split)
{
    pthread_t th[2];
    for (int i = 0; i < 2; ++i) {
        jobs[i].split = split;
        ok(pthread_create(&th[i], NULL, worker, &jobs[i]));
    }
    for (int i = 0; i < 2; ++i)
        ok(pthread_join(th[i], NULL));
}

static void baseline(void)
{
    pair(1);
    unsigned a = jobs[0].before, b = jobs[1].before;
    unsigned n = atomic_load(&first->hits);
    printf("split: saw=%u,%u final=%u\n", a, b, n);
    if (a || b || n != 1)
        fail("split control");
    atomic_store(&first->hits, 0);
}

static void count(void)
{
    unsigned char seen[2 * N] = {0};
    atomic_store(&first->hits, 7);
    rcu_read_lock();
    struct cfg *p = rcu_dereference(cur);
    unsigned prev = hit(p);
    rcu_read_unlock();
    if (prev == UINT_MAX)
        fail("TODO 1: hit() still returns UINT_MAX");
    if (prev != 7 || atomic_load(&first->hits) != 8)
        fail("hit: start at 7, check return value and counter separately");
    atomic_store(&first->hits, 0);
    pair(0);
    unsigned n = atomic_load(&first->hits);
    printf("hit: final=%u expected=%d\n", n, 2 * N);
    if (n != 2 * N)
        fail("hit: lost updates");
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < N; ++j) {
            unsigned k = jobs[i].ticket[j];
            if (k >= 2 * N || seen[k])
                fail("hit: previous value repeated or out of range");
            seen[k] = 1;
        }
    }
    printf("hit: unique=%u\n", n);
}

/* 生命周期。读者保留旧指针，直到探针已经读到当前版本。 */
static void *reader(void *arg)
{
    (void)arg;
    rcu_register_thread();
    rcu_read_lock();
    struct cfg *p = rcu_dereference(cur);
    printf("reader: first=v%u\n", p->ver);
    if (p != first || p->ver != 1)
        fail("reader: expected v1");
    meet();
    meet();
    unsigned v = p->ver;
    printf("reader: last=v%u\n", v);
    atomic_store(&last, (int)v);
    rcu_read_unlock();
    rcu_unregister_thread();
    return NULL;
}

/* 探针仅用于本实验。这里只有一个写者，所以 trylock 可检测持锁等待。 */
void wait_gp(void)
{
    if (waited || dropped)
        fail("wait_gp: unexpected second call");
    int err = pthread_mutex_trylock(&mu);
    if (err == EBUSY)
        fail("wait_gp: writer mutex is still locked");
    ok(err);
    ok(pthread_mutex_unlock(&mu));
    unsigned v = read_ver();
    printf("probe: cur=v%u lock=free\n", v);
    if (v != (unsigned)want)
        fail("probe: wrong published version");
    puts("wait_gp: enter");
    meet();
    synchronize_rcu();
    if (atomic_load(&last) != 1)
        fail("wait_gp: v1 last use missing");
    waited = 1;
    puts("wait_gp: returned");
}

void drop(struct cfg *p)
{
    if (dropped)
        fail("drop: repeated");
    if (!waited)
        fail("drop: no completed grace period, free blocked");
    if (p != first)
        fail("drop: wrong object, free blocked");
    printf("drop: v%u\n", p->ver);
    dropped = 1;
    free(p);
    first = NULL;
}

static void life(int smoke)
{
    pthread_t th;
    want = smoke ? 1 : 2;
    ok(pthread_create(&th, NULL, reader, NULL));
    meet();
    if (smoke) {
        /* 只测读侧和探针。无版本更新，不走学习者的回收路径。 */
        wait_gp();
    } else {
        update(new_cfg(2));
        if (!waited)
            fail("TODO 2: update() returned without a grace period");
        if (!dropped)
            fail("update: v1 was not reclaimed");
    }
    ok(pthread_join(th, NULL));
    if (read_ver() != (unsigned)want)
        fail("wrong current version after join");
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc != 2)
        fail("use ./check smoke|count|life");
    rcu_init();
    rcu_register_thread();
    ok(pthread_barrier_init(&gate, NULL, 2));
    first = new_cfg(1);
    rcu_assign_pointer(cur, first);
    if (!strcmp(argv[1], "smoke")) {
        baseline();
        life(1);
    } else if (!strcmp(argv[1], "count")) {
        baseline();
        count();
    } else if (!strcmp(argv[1], "life")) {
        life(0);
    } else {
        fail("unknown check");
    }
    /* 到这里所有工作线程都已退出。 */
    struct cfg *left = rcu_xchg_pointer(&cur, (struct cfg *)NULL);
    free(left);
    ok(pthread_barrier_destroy(&gate));
    rcu_unregister_thread();
    printf("PASS %s\n", argv[1]);
    return 0;
}
