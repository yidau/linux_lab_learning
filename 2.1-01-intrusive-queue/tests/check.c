#include "lab.h"
#include "owner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr); \
        exit(1); \
    } \
} while (0)

static int empty(const struct queue *q)
{
    return !q->head && !q->tail && q->len == 0;
}

static int detached(const struct hook *p)
{
    return !p->next && !p->owner;
}

static void infra(void)
{
    struct queue q = {0};
    CHECK(empty(&q));
    CHECK(sizeof(void *) == 8);
    CHECK(offsetof(struct job, link) > 0);
    CHECK(offsetof(struct job, link) % _Alignof(struct hook) == 0);
}

static int hits;
static struct hook *counted(struct hook *p)
{
    ++hits;
    return p;
}

static void owner(void)
{
    struct job items[2] = {0};
    struct envelope { char prefix[29]; struct hook h; } other = {0};
    hits = 0;
    struct job *result = LAB_OWNER_OF(counted(&items[1].link), struct job, link);
    CHECK(hits == 1);
    CHECK(result == &items[1]);
    CHECK(LAB_OWNER_OF(&other.h, struct envelope, h) == &other);
    CHECK(recover(&items[0].link) == &items[0]);
    CHECK(recover(&items[1].link) == &items[1]);
    CHECK(recover(NULL) == NULL);
}

static void flags(void)
{
    struct job a[4] = {0};
    a[0].flags = 0x81;
    CHECK(job_urgent(&a[0]) == 0);
    size_t i = 0;
    if (a[0].flags)
        LAB_SET_FLAG(a[i++].flags, JOB_URGENT);
    else
        CHECK(0);
    CHECK(i == 1 && a[0].flags == (0x81 | JOB_URGENT));
    CHECK(job_urgent(&a[0]) == 1);
    LAB_SET_FLAG(a[0].flags, JOB_URGENT);
    CHECK(a[0].flags == (0x81 | JOB_URGENT));
    uint8_t masks[4] = {0x10, 0x20, 0x40, 0x80};
    i = 0;
    LAB_SET_FLAG(a[1].flags, masks[i++]);
    CHECK(i == 1 && a[1].flags == 0x10);
}

static void fifo(void)
{
    struct queue q = {0};
    struct hook a = {0}, b = {0}, *out = &a;
    CHECK(q_pop(&q, &out) == -ENOENT);
    CHECK(out == NULL && empty(&q));
    CHECK(q_push(&q, &a) == 0);
    CHECK(q.head == &a && q.tail == &a && q.len == 1);
    CHECK(a.owner == &q && a.next == NULL);
    CHECK(q_push(&q, &b) == 0);
    CHECK(q.head == &a && q.tail == &b && q.len == 2);
    CHECK(a.next == &b && b.owner == &q && b.next == NULL);
    CHECK(q_pop(&q, &out) == 0 && out == &a && detached(&a));
    CHECK(q.head == &b && q.tail == &b && q.len == 1);
    CHECK(q_pop(&q, &out) == 0 && out == &b && detached(&b));
    CHECK(empty(&q));
    CHECK(q_push(&q, &a) == 0);
    CHECK(q_pop(&q, &out) == 0 && out == &a && empty(&q));
}

static void edges(void)
{
    struct queue q = {0}, other = {0};
    struct hook a = {0}, b = {0}, c = {0}, *out = &a;
    CHECK(q_push(NULL, &a) == -EINVAL);
    CHECK(q_push(&q, NULL) == -EINVAL);
    CHECK(q_pop(NULL, &out) == -EINVAL);
    CHECK(q_pop(&q, NULL) == -EINVAL);
    CHECK(q_remove(NULL, &a) == -EINVAL);
    CHECK(q_remove(&q, NULL) == -EINVAL);
    CHECK(q_remove(&q, &a) == -ENOENT && empty(&q));
    CHECK(q_push(&q, &a) == 0 && q_push(&q, &b) == 0);
    CHECK(q_push(&q, &b) == -EBUSY);
    CHECK(q_push(&other, &a) == -EBUSY);
    CHECK(q_remove(&other, &a) == -ENOENT);
    CHECK(empty(&other) && a.owner == &q && a.next == &b && q.len == 2);
    CHECK(q_push(&q, &c) == 0);
    CHECK(q_remove(&q, &b) == 0 && detached(&b));
    CHECK(q_remove(&q, &b) == -ENOENT && detached(&b));
    CHECK(q.len == 2 && q.head == &a && q.tail == &c && a.next == &c);
    CHECK(q_remove(&q, &c) == 0 && detached(&c));
    CHECK(q.head == &a && q.tail == &a && !a.next && q.len == 1);
    CHECK(q_push(&q, &b) == 0 && q_remove(&q, &a) == 0);
    CHECK(detached(&a) && q.head == &b && q.tail == &b && q.len == 1);
    CHECK(q_remove(&q, &b) == 0 && empty(&q) && detached(&b));
}

static struct job *live[BATCH_LIMIT + 1];
static size_t attempts, fail_at, freed;

static struct job *create(uint32_t id)
{
    ++attempts;
    CHECK(id == attempts && id <= BATCH_LIMIT);
    if (attempts == fail_at)
        return NULL;
    struct job *j = calloc(1, sizeof *j);
    CHECK(j && live[id] == NULL);
    j->id = id;
    return live[id] = j;
}

static void destroy(struct job *j)
{
    CHECK(j != NULL);
    size_t index = 1;
    while (index <= BATCH_LIMIT && live[index] != j)
        ++index;
    CHECK(index <= BATCH_LIMIT);
    CHECK(detached(&j->link));
    live[index] = NULL;
    ++freed;
    free(j);
}

static void batch(void)
{
    struct queue q = {0};
    CHECK(q_load(NULL, 1, create, destroy) == -EINVAL);
    CHECK(q_load(&q, 1, NULL, destroy) == -EINVAL);
    CHECK(q_load(&q, 1, create, NULL) == -EINVAL);
    CHECK(q_load(&q, 0, create, destroy) == 0);
    CHECK(q_load(&q, BATCH_LIMIT + 1, create, destroy) == -E2BIG);
    CHECK(q_load(&q, SIZE_MAX, create, destroy) == -E2BIG);
    CHECK(!attempts && !freed && empty(&q));
    for (fail_at = 1; fail_at <= 4; ++fail_at) {
        attempts = freed = 0;
        CHECK(q_load(&q, 4, create, destroy) == -ENOMEM);
        CHECK(attempts == fail_at && freed == fail_at - 1 && empty(&q));
        printf("injected at %zu: released %zu, len=%zu\n", fail_at, freed, q.len);
    }
    attempts = freed = fail_at = 0;
    CHECK(q_load(&q, BATCH_LIMIT, create, destroy) == 0);
    CHECK(attempts == BATCH_LIMIT && q.len == BATCH_LIMIT && freed == 0);
    CHECK(q_load(&q, 1, create, destroy) == -EBUSY);
    CHECK(attempts == BATCH_LIMIT && q.len == BATCH_LIMIT && freed == 0);
    for (size_t id = 1; id <= BATCH_LIMIT; ++id) {
        struct hook *out = NULL;
        CHECK(q_pop(&q, &out) == 0 && out == &live[id]->link);
        destroy(live[id]);
    }
    CHECK(freed == BATCH_LIMIT && empty(&q));
}

int main(int argc, char **argv)
{
    const struct { const char *name; void (*run)(void); } cases[] = {
        {"infra", infra}, {"owner", owner}, {"flags", flags},
        {"fifo", fifo}, {"edges", edges}, {"batch", batch}
    };
    size_t ran = 0;
    if (argc > 2)
        return 2;
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        if (argc == 2 && strcmp(cases[i].name, argv[1]))
            continue;
        cases[i].run();
        printf("PASS %s\n", cases[i].name);
        ++ran;
    }
    if (!ran)
        fprintf(stderr, "choose infra, owner, flags, fifo, edges or batch\n");
    return ran ? 0 : 2;
}
