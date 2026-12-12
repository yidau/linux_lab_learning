#ifndef LAB_H
#define LAB_H

#include <errno.h>
#include <stddef.h>
#include <stdint.h>

/* All objects start zero-initialized. Keep their addresses stable while linked. */
struct queue;
struct hook {
    struct hook *next;
    struct queue *owner;
};
struct queue {
    struct hook *head, *tail;
    size_t len;
};
struct job {
    uint8_t flags;
    uint32_t id;
#ifdef LAB_WIDE
    uint64_t stamp;
#endif
    struct hook link;
};

enum { JOB_URGENT = 1u << 2 };
struct job *recover(struct hook *node);

int q_push(struct queue *q, struct hook *node);
int q_pop(struct queue *q, struct hook **out);
int q_remove(struct queue *q, struct hook *node);

/* Caller supplies an empty queue. A failing batch must leave it empty. */
enum { BATCH_LIMIT = 32 };
typedef struct job *(*job_alloc_fn)(uint32_t id);
typedef void (*job_free_fn)(struct job *job);
int q_load(struct queue *q, size_t n, job_alloc_fn create, job_free_fn destroy);

#endif
