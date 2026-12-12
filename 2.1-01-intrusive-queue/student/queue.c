#include "lab.h"
#include "owner.h"

__attribute__((noinline))
struct job *recover(struct hook *node)
{
    (void)node;
    return NULL;
}

int q_push(struct queue *q, struct hook *node)
{
    (void)q;
    (void)node;
    return -ENOSYS;
}

int q_pop(struct queue *q, struct hook **out)
{
    (void)q;
    (void)out;
    return -ENOSYS;
}

int q_remove(struct queue *q, struct hook *node)
{
    (void)q;
    (void)node;
    return -ENOSYS;
}

int q_load(struct queue *q, size_t n, job_alloc_fn create, job_free_fn destroy)
{
    (void)q;
    (void)n;
    (void)create;
    (void)destroy;
    return -ENOSYS;
}
