/*
 * temp_alarm - Error-path unit tests (homework skeleton)
 *
 * Task 2: fill in the stubs according to TEST_SPEC.md. Each stub calls
 * ztest_test_skip(), so the binary builds and runs cleanly until the test is
 * implemented.
 *
 * Run:
 *   west twister -T tests/temp_alarm -p native_sim
 */

#include <errno.h>
#include <zephyr/fff.h>
#include <zephyr/ztest.h>

#include "sensor_fake.h"
#include "temp_alarm.h"

#define DEFAULT_THRESHOLD 30

/* Same before() hook as in test_basic.c: a clean fake and an initialised module. */
static void before(void *fixture)
{
	ARG_UNUSED(fixture);

	sensor_fake_reset();
	sensor_fake_init();

	zassume_ok(temp_alarm_init(&fake_sensor_dev, DEFAULT_THRESHOLD),
		   "precondition: temp_alarm_init must succeed");
}

/*
 * ============================================================================
 * Test Suite: temp_alarm_sensor_errors
 *
 * Failures from the sensor driver, injected through the fakes.
 * ============================================================================
 */
ZTEST_SUITE(temp_alarm_sensor_errors, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_sensor_errors, test_fetch_error_propagates)
{
	/* TODO(l8-task2): a failed fetch is reported,
	 * and the module does not go on to read the channel.
	 * See TEST_SPEC.md "Suite temp_alarm_sensor_errors" #1.
	 */
	struct temp_alarm_status status;

	fake_sensor_sample_fetch_fake.return_val = -EIO;

	zassert_equal(temp_alarm_check(), -EIO,
              "check debe devolver el error del sensor");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");

	zassert_equal(status.last_error, -EIO, "debe guardar el error");
	zassert_equal(fake_sensor_sample_fetch_fake.call_count, 1,
              "debe intentar obtener una muestra");
	zassert_equal(fake_sensor_channel_get_fake.call_count, 0,
              "no debe leer el canal si falla fetch");
}

ZTEST(temp_alarm_sensor_errors, test_channel_get_error_propagates)
{
	/* TODO(l8-task2): a failed channel read is reported.
	 * See TEST_SPEC.md "Suite temp_alarm_sensor_errors" #2.
	 */
	struct temp_alarm_status status;

	/* Desactivamos la función que normalmente devuelve la temperatura. */
	fake_sensor_channel_get_fake.custom_fake = NULL;
	fake_sensor_channel_get_fake.return_val = -EIO;

	zassert_equal(temp_alarm_check(), -EIO,
              "check debe devolver el error de channel_get");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");

	zassert_equal(status.last_error, -EIO, "debe guardar el error");
	zassert_equal(fake_sensor_sample_fetch_fake.call_count, 1,
              "debe haber solicitado una muestra");
	zassert_equal(fake_sensor_channel_get_fake.call_count, 1,
              "debe haber intentado leer el canal");
}

ZTEST(temp_alarm_sensor_errors, test_fail_then_recover)
{
	/* TODO(l8-task2): the first fetch fails and the second one succeeds.
	 * The module must recover on the second check.
	 * See TEST_SPEC.md "Suite temp_alarm_sensor_errors" #3.
	 */
	struct temp_alarm_status status;

	sensor_fake_set_temperature(20);

	/* Primera lectura: falla la solicitud de muestra. */
	fake_sensor_sample_fetch_fake.return_val = -EIO;
	zassert_equal(temp_alarm_check(), -EIO, "la primera lectura debe fallar");

	/* Segunda lectura: el sensor vuelve a responder. */
	fake_sensor_sample_fetch_fake.return_val = 0;
	zassert_ok(temp_alarm_check(), "la segunda lectura debe funcionar");

	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");
	zassert_equal(status.last_temp, 20, "debe guardar la nueva temperatura");
	zassert_false(status.is_alarming, "20 C no debe activar la alarma");
	zassert_equal(status.last_error, -EIO, "debe conservar el último error");
}

/*
 * ============================================================================
 * Test Suite: temp_alarm_invalid_input
 *
 * Arguments the public API must reject.
 * ============================================================================
 */
ZTEST_SUITE(temp_alarm_invalid_input, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_invalid_input, test_get_status_null)
{
	/* TODO(l8-task2): a NULL status pointer is rejected.
	 * See TEST_SPEC.md "Suite temp_alarm_invalid_input" #1.
	 */
	zassert_equal(temp_alarm_get_status(NULL), -EINVAL,
              "get_status debe rechazar un puntero NULL");
}

ZTEST(temp_alarm_invalid_input, test_init_without_device)
{
	/* TODO(l8-task2): init without a sensor device is rejected.
	 * See TEST_SPEC.md "Suite temp_alarm_invalid_input" #2.
	 */
	zassert_equal(temp_alarm_init(NULL, DEFAULT_THRESHOLD), -ENODEV,
              "init debe rechazar un dispositivo NULL");
}

ZTEST(temp_alarm_invalid_input, test_init_threshold_out_of_range)
{
	/* TODO(l8-task2): init rejects thresholds outside the allowed range.
	 * See TEST_SPEC.md "Suite temp_alarm_invalid_input" #3.
	 */
	zassert_equal(temp_alarm_init(&fake_sensor_dev, -1), -EINVAL,
              "init debe rechazar un umbral menor que 0");

	zassert_equal(temp_alarm_init(&fake_sensor_dev, 101), -EINVAL,
              "init debe rechazar un umbral mayor que 100");
}

ZTEST(temp_alarm_invalid_input, test_set_threshold_out_of_range)
{
	/* TODO(l8-task2): set_threshold rejects values outside the allowed range,
	 * and keeps the old threshold.
	 * See TEST_SPEC.md "Suite temp_alarm_invalid_input" #4.
	 */
	struct temp_alarm_status status;

	zassert_equal(temp_alarm_set_threshold(-1), -EINVAL,
              "debe rechazar un umbral menor que 0");
	zassert_equal(temp_alarm_set_threshold(101), -EINVAL,
              "debe rechazar un umbral mayor que 100");

/* El umbral inicial de 30 C debe seguir vigente. */
	sensor_fake_set_temperature(30);
	zassert_ok(temp_alarm_check(), "la lectura debe funcionar");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");
	zassert_false(status.is_alarming, "30 C no debe superar el umbral");

	sensor_fake_set_temperature(31);
	zassert_ok(temp_alarm_check(), "la lectura debe funcionar");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");
	zassert_true(status.is_alarming, "31 C debe superar el umbral de 30 C");

}
