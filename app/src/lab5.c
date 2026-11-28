#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/zbus/zbus.h>
#include <zephyr/task_wdt/task_wdt.h>




LOG_MODULE_REGISTER(lab5, LOG_LEVEL_INF);

/* Datos que el sensor publica en cada muestra. */
struct sensor_data {
    int32_t temperature_mc;
    uint32_t sample_number;
};

/* Reservá espacio para ocho muestras pendientes de procesar. */
#define QUEUE_DEPTH 8

K_MSGQ_DEFINE(sensor_queue, sizeof(struct sensor_data), QUEUE_DEPTH, 4);

/* Actualiza la pantalla simulada con la muestra recién publicada. */
static void display_callback(const struct zbus_channel *chan)
{
    const struct sensor_data *sample = zbus_chan_const_msg(chan);

    LOG_INF("[PANTALLA] muestra=%u temperatura=%d mC",
            (unsigned int)sample->sample_number,
            (int)sample->temperature_mc);
}

/* Vincula el listener con su función de respuesta. */
ZBUS_LISTENER_DEFINE(display_listener, display_callback);
/* Reserva una cola para cuatro notificaciones del subscriber. */
ZBUS_SUBSCRIBER_DEFINE(logger_sub, 4);

/* El canal guarda la muestra más reciente del sensor. */
ZBUS_CHAN_DEFINE(
    sensor_chan,
    struct sensor_data,
    NULL,                 
    NULL,                 
    ZBUS_OBSERVERS(display_listener, logger_sub),
    ZBUS_MSG_INIT(.temperature_mc = 0, .sample_number = 0)
);

/* Recibí notificaciones de zbus y pasá las muestras a la cola. */
static void logger_fn(void *p1, void *p2, void *p3)
{
    const struct zbus_channel *chan;

    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        struct sensor_data sample;
        int ret;

        /* Esperá hasta que haya una publicación en el canal. */
        ret = zbus_sub_wait(&logger_sub, &chan, K_FOREVER);
        if (ret != 0) {
            LOG_ERR("Error al esperar notificacion: %d", ret);
            continue;
        }

        /* Copiá la muestra más reciente del canal. */
        ret = zbus_chan_read(chan, &sample, K_MSEC(50));
        if (ret != 0) {
            LOG_ERR("Error al leer el canal: %d", ret);
            continue;
        }

        /* Si la cola está llena, descartá la muestra sin bloquearte. */
        ret = k_msgq_put(&sensor_queue, &sample, K_NO_WAIT);
        if (ret != 0) {
            LOG_WRN("[COLA] llena; muestra %u descartada",
                    (unsigned int)sample.sample_number);
        }
    }
}


K_THREAD_DEFINE(logger_thread, 1024, logger_fn, NULL, NULL, NULL, 5, 0, 0);

/* Se ejecuta si el consumidor deja de alimentar el watchdog. */
static void consumer_wdt_callback(int channel_id, void *user_data)
{
    ARG_UNUSED(user_data);

    LOG_ERR("[WATCHDOG] consumidor sin respuesta; canal=%d", channel_id);
}

/* Consumí las muestras pendientes de la cola. */
static void consumer_fn(void *p1, void *p2, void *p3)
{
    struct sensor_data sample;

    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    int ret = task_wdt_init(NULL);

    if (ret != 0) {
        LOG_ERR("Error al iniciar task watchdog: %d", ret);
        return;
    }

    LOG_INF("Task watchdog iniciado");

    int wdt_channel = task_wdt_add(2000, consumer_wdt_callback, NULL);

    if (wdt_channel < 0) {
        LOG_ERR("Error al registrar watchdog: %d", wdt_channel);
        return;
    }

    while (1) {
        /* Esperá sin ocupar CPU hasta que llegue una muestra. */
        int ret = k_msgq_get(&sensor_queue, &sample, K_FOREVER);

        if (ret == 0) {
            LOG_INF("[CONSUMIDOR] muestra=%u temperatura=%d mC",
            (unsigned int)sample.sample_number,
            (int)sample.temperature_mc);

            task_wdt_feed(wdt_channel);

            if (sample.sample_number == 10) {
                LOG_WRN("[CONSUMIDOR] simulando bloqueo durante 5 segundos");
                k_sleep(K_SECONDS(5));
            }

        }
    }
}

/* Iniciá el consumidor en un thread independiente. */
K_THREAD_DEFINE(consumer_thread, 1024, consumer_fn,
                NULL, NULL, NULL, 5, 0, 0);

                /* Vigilá la ocupación de la cola. */
static void health_check_fn(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        uint32_t used = k_msgq_num_used_get(&sensor_queue);

        if (used >= (QUEUE_DEPTH * 3 / 4)) {
            LOG_WRN("[SALUD] cola ocupada: %u de %u",
                    (unsigned int)used,
                    (unsigned int)QUEUE_DEPTH);
        }

        k_msleep(100);
    }
}

K_THREAD_DEFINE(health_check_thread, 1024, health_check_fn,
                NULL, NULL, NULL, 5, 0, 0);

int main(void)
{
    struct sensor_data sample = {
        .temperature_mc = 25000,
        .sample_number = 0,
    };

    LOG_INF("Laboratorio 5: confiabilidad bajo carga");

    while (1) {
        int ret;

        /* Generá una nueva muestra de temperatura simulada. */
        sample.sample_number++;
        sample.temperature_mc += 100;

        /* Publica la muestra y comprueba si hubo algun error. */
        ret = zbus_chan_pub(&sensor_chan, &sample, K_MSEC(50));
        if (ret != 0) {
            LOG_ERR("Error al publicar: %d", ret);
        } else {
            LOG_INF("[SENSOR] muestra=%u temperatura=%d mC",
                    (unsigned int)sample.sample_number,
                    (int)sample.temperature_mc);
        }

        k_msleep(100);
    }

    return 0;
}


