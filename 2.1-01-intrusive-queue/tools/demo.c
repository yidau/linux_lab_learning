#include "lab.h"
#include "owner.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { COUNT = 3 };
static struct job items[COUNT];

static struct job *provide(uint32_t id)
{
    if (id == 0 || id > COUNT)
        return NULL;
    struct job *j = &items[id - 1];
    j->id = id;
    if (id == 2)
        LAB_SET_FLAG(j->flags, JOB_URGENT);
    return j;
}

/* The demo borrows static storage. The test allocator checks real frees. */
static void release(struct job *job)
{
    (void)job;
}

typedef struct job *(*callback)(struct hook *);

__attribute__((noinline))
static struct job *dispatch(struct hook *node, callback fn)
{
    return fn(node);
}

static int emit(const struct job *j)
{
    char line[64];
    int n = snprintf(line, sizeof line, "id=%u urgent=%d\n", j->id, job_urgent(j));
    if (n <= 0 || (size_t)n >= sizeof line)
        return 1;
    return write(STDOUT_FILENO, line, (size_t)n) == n ? 0 : 1;
}

int main(int argc, char **argv)
{
    struct queue q = {0};
    if (argc == 2 && strcmp(argv[1], "--layout") == 0) {
        printf("job=%p link=%p sizeof=%zu align=%zu offset=%zu\n",
               (void *)&items[0], (void *)&items[0].link, sizeof(struct job),
               _Alignof(struct job), offsetof(struct job, link));
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--probe") == 0) {
        items[0].id = 0x12345678;
        struct job *got = dispatch(&items[0].link, recover);
        printf("isolated callback: %p, expected %p\n", (void *)got, (void *)&items[0]);
        return got == &items[0] ? 0 : 1;
    }
    if (argc != 1) {
        fprintf(stderr, "usage: %s [--layout|--probe]\n", argv[0]);
        return 2;
    }
    int rc = q_load(&q, COUNT, provide, release);
    if (rc != 0) {
        fprintf(stderr, "q_load returned %d\n", rc);
        return 1;
    }
    for (size_t i = 0; i < COUNT; ++i) {
        struct hook *out = NULL;
        rc = q_pop(&q, &out);
        if (rc != 0 || out != &items[i].link) {
            fprintf(stderr, "wrong dequeue at index %zu (rc=%d)\n", i, rc);
            return 1;
        }
        struct job *got = dispatch(out, recover);
        if (got != &items[i] || job_urgent(got) != (i == 1) || emit(got)) {
            fprintf(stderr, "bad callback, flag or write at index %zu\n", i);
            return 1;
        }
    }
    return q.len || q.head || q.tail;
}
