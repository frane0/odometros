#ifndef ODOMETROS_MUTEX_H
#define ODOMETROS_MUTEX_H

#include "task.h"

struct mutex {
    struct tcb *owner;
    struct tcb *waiter;
    uint8_t locked;
};

void mutex_init(struct mutex *m);
void mutex_lock(struct mutex *m);
void mutex_unlock(struct mutex *m);

#endif
