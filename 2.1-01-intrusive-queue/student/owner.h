#ifndef OWNER_H
#define OWNER_H

#include "lab.h"

/* TODO: replace this stub. See LAB.md section E. */
#define LAB_OWNER_OF(ptr, type, member) ((void)(ptr), (type *)0)

/* TODO: statement macro and flag query. */
#define LAB_SET_FLAG(byte, mask) ((void)(byte), (void)(mask))

static inline int job_urgent(const struct job *job)
{
    (void)job;
    return -ENOSYS;
}

#endif
