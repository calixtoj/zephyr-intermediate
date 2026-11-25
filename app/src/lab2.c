#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(race_lab, LOG_LEVEL_INF);

#define STACK_SIZE 1024
#define WORKER_PRIORITY 5
#define INCREMENTS_PER_THREAD 1000

/* volatile hace visibles estos accesos, pero no los sincroniza. */
static volatile unsigned int counter;
K_MUTEX_DEFINE(counter_mutex);
K_SEM_DEFINE(finished, 0, 2);

void worker_fn(void *p1, void *p2, void *p3)
{
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        unsigned int value;

#if defined(CONFIG_LAB_USE_MUTEX)
        k_mutex_lock(&counter_mutex, K_FOREVER);
#endif
        value = counter;
        /* Favorecé un cambio de thread entre la lectura y la escritura. */
        k_yield();
        counter = value + 1;
#if defined(CONFIG_LAB_USE_MUTEX)
        k_mutex_unlock(&counter_mutex);
#endif
    }

    k_sem_give(&finished);
}

K_THREAD_DEFINE(worker_a, STACK_SIZE, worker_fn, NULL, NULL, NULL,
                WORKER_PRIORITY, 0, 0);
K_THREAD_DEFINE(worker_b, STACK_SIZE, worker_fn, NULL, NULL, NULL,
                WORKER_PRIORITY, 0, 0);

int main(void)
{
    k_sem_take(&finished, K_FOREVER);
    k_sem_take(&finished, K_FOREVER);

    LOG_INF("Mutex: %s", IS_ENABLED(CONFIG_LAB_USE_MUTEX) ? "ON" : "OFF");
    LOG_INF("Expected: %u, actual: %u", 2U * INCREMENTS_PER_THREAD, counter);
    return 0;
}
