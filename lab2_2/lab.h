#ifndef LAB_H
#define LAB_H

#include <pthread.h>
#include <stdatomic.h>
#include <urcu.h>

struct cfg {
    unsigned ver;        /* 发布后版本号只读 */
    atomic_uint hits;    /* 同一版本的访问次数 */
};

extern struct cfg *cur;
extern pthread_mutex_t mu;

unsigned hit(struct cfg *p);
void update(struct cfg *next);

void wait_gp(void);
void drop(struct cfg *p);

#endif
