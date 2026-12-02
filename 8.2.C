#include <stdint.h>
#define SEMAPHORE_PID 6

#define MAX_SEMAPHORES 32
#define MAX_WAITERS 32

#define SEM_CREATE 1
#define SEM_WAIT 2
#define SEM_SIGNAL 3
#define SEM_DESTROY 4
#define SEM_REPLY 5

typedef struct {
    int id; 
    int value;
    int status;
} msg_semaphore;

typedef struct {
    int active;
    int value;
    int waiters[MAX_WAITERS];
    int waiter_count;
} semaphore_t;

semaphore_t semaphores[MAX_SEMAPHORES];

void reply(int pid, int id, int status) {
    message_t msg;
    msg.type = SEM_REPLY;
    msg.sem.id = id;
    msg.sem.status = status;

    send(pid, &msg);
}

void semaphore_init(void) {
    for (int i = 0; i < MAX_SEMAPHORES; i++) {
        semaphores[i].active = 0;
        semaphores[i].value = 0;
        semaphores[i].waiter_count = 0;
    }
}

int create_sem(int value) {
    if (value < 0) {
        return -1;
    }

    for (int i = 0; i < MAX_SEMAPHORES; i++) {
        if (!semaphores[i].active) {
            semaphores[i].active = 1;
            semaphores[i].value = value;
            semaphores[i].waiter_count = 0;

            return i;
        }
    }
    return -1;
}

void wait_sem(int id, int pid) {
    if (id < 0 || id >= MAX_SEMAPHORES || !semaphores[id].active) {
        reply(pid, id, -1);
        return;
    }

    semaphore_t *sem = &semaphores[id];

    if (sem->value > 0) {
        sem->value--;
        reply(pid, id, 0);
    } else {
        if (sem->waiter_count < MAX_WAITERS) {
            sem->waiters[sem->waiter_count] = pid;
            sem->waiter_count++;
        } else {
            reply(pid, id, -1);
        }
    }
}

int signal_sem(int id) {
    if (id < 0 || id >= MAX_SEMAPHORES || !semaphores[id].active) {
        return -1;
    }

    semaphore_t *sem = &semaphores[id];
    if (sem->waiter_count > 0) {
        int pid = sem->waiters[0];

        for (int i = 0; i <sem->waiter_count - 1; i++) {
            sem->waiters[i] = sem->waiters[i+1];
        }

        sem->waiter_count--;

        reply(pid, id, 0);
    } else {
        sem->value++;
    }
    return 0;
}

int destroy_sem(int id) {
    if (id < 0 || id >= MAX_SEMAPHORES || !semaphores[id].active) {
        return -1;
    }

    if (semaphores[id].waiter_count > 0) {
        return -1;
    }

    semaphores[id].active = 0;
    return 0;
}

void semaphore_server(void) {
    message_t msg;
    while (1) {
        receive(ANY, &msg);

        switch (msg.type) {
            case SEM_CREATE: {
                int id = create_sem(msg.sem.value);
                reply(msg.source, id, id);
                break;
            }

            case SEM_WAIT: {
                wait_sem(msg.sem.id, msg.source);
                break;
            }

            case SEM_SIGNAL: {
                 int status = signal_sem(msg.sem.id);
                reply(msg.source, msg.sem.id, status);
                break;
            }

            case SEM_DESTROY: {
                int status = destroy_sem(msg.sem.id);
                reply(msg.source, msg.sem.id, status);
                break;
            }
        }
    }
}

int create_semaphore(int value) {
    message_t msg;
    msg.type = SEM_CREATE;
    msg.sem.value = value;

    sendrec(SEMAPHORE_PID, &msg);

    return msg.sem.id;
}

int semaphore_wait(int id) {
    message_t msg;

    msg.type = SEM_WAIT;
    msg.sem.id = id;
    sendrec(SEMAPHORE_PID, &msg);
    return msg.sem.status;
}

int semaphore_signal(int id) {
    message_t msg;

    msg.type = SEM_SIGNAL;
    msg.sem.id = id;
        sendrec(SEMAPHORE_PID, &msg);
            
        return msg.sem.status;
}

int destroy_semaphore(int id) {
    message_t msg;

    msg.type = SEM_DESTROY;
    msg.sem.id = id;

    sendrec(SEMAPHORE_PID, &msg);

    return msg.sem.status;
}
