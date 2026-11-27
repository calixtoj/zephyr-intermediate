#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/zbus/zbus.h>



LOG_MODULE_REGISTER(lab4, LOG_LEVEL_INF);

/* Datos que el sensor publica en cada muestra. */
struct sensor_data {
    int32_t temperature_mc;
    uint32_t sample_number;
};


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

/* Esperá notificaciones en un thread separado del publicador. */
static void logger_fn(void *p1, void *p2, void *p3)
{
    const struct zbus_channel *chan;
    unsigned int notifications = 0;

    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        int ret = zbus_sub_wait(&logger_sub, &chan, K_FOREVER);

        if (ret != 0) {
            LOG_ERR("Error al esperar notificacion: %d", ret);
            continue;
        }

        notifications++;

        /* Registrá una de cada cinco notificaciones recibidas. */
        if (notifications % 5 == 0) {
            struct sensor_data sample;

            ret = zbus_chan_read(chan, &sample, K_MSEC(50));
            if (ret != 0) {
                LOG_ERR("Error al leer el canal: %d", ret);
                continue;
            }

            LOG_INF("[LOGGER] muestra=%u temperatura=%d mC",
                    (unsigned int)sample.sample_number,
                    (int)sample.temperature_mc);
        }
    }
}

K_THREAD_DEFINE(logger_thread, 1024, logger_fn, NULL, NULL, NULL, 5, 0, 0);

int main(void)
{
    struct sensor_data sample = {
        .temperature_mc = 25000,
        .sample_number = 0,
    };

    LOG_INF("Laboratorio 4: comunicacion con zbus");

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


