/*
 * temp_alarm - Happy-path unit tests (homework skeleton)
 *
 * test_status_after_init is provided as a worked example. Finish Task 0 first,
 * then fill in the Task 1 stubs according to TEST_SPEC.md. The stubs call
 * ztest_test_skip(), so the binary builds and runs cleanly until each test is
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

/*
 * Shared by every suite: a clean fake, then the module initialised
 * with the fake device. temp_alarm_init() resets all module state,
 * so no deinit is needed between tests.
 */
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
 * Test Suite: temp_alarm_get_status
 *
 * The status right after a successful init.
 * ============================================================================
 */
ZTEST_SUITE(temp_alarm_get_status, NULL, NULL, before, NULL, NULL);

/* PROVIDED — study this test before writing the rest. */
ZTEST(temp_alarm_get_status, test_status_after_init)
{
	struct temp_alarm_status status;

	zassert_ok(temp_alarm_get_status(&status), "get_status must succeed");

	zassert_equal(status.last_temp, 0, "last_temp must be 0 after init, got %d",
		      status.last_temp);
	zassert_equal(status.alarm_count, 0U, "alarm_count must be 0 after init, got %u",
		      status.alarm_count);
	zassert_false(status.is_alarming, "is_alarming must be false after init");
	zassert_equal(status.last_error, 0, "last_error must be 0 after init, got %d",
		      status.last_error);
}

/*
 * ============================================================================
 * Test Suite: temp_alarm_check
 *
 * Readings below, at and above the threshold.
 * ============================================================================
 */
ZTEST_SUITE(temp_alarm_check, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_check, test_below_threshold)
{
	/* TODO(l8-task1): a reading of 20 C is below the threshold.
	 * Check the status, and how the module talked to the sensor.
	 * See TEST_SPEC.md "Suite temp_alarm_check" #1.
	 */
	struct temp_alarm_status status;

	sensor_fake_set_temperature(20);

	zassert_ok(temp_alarm_check(), "check debe funcionar");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");

	zassert_equal(status.last_temp, 20, "la última temperatura debe ser 20");
	zassert_false(status.is_alarming, "no debe activarse la alarma");

	zassert_equal(fake_sensor_sample_fetch_fake.call_count, 1,
              "debe solicitar una muestra");
	zassert_equal(fake_sensor_channel_get_fake.arg1_val, SENSOR_CHAN_AMBIENT_TEMP,
              "debe leer el canal de temperatura ambiente");

	zassert_equal(fake_sensor_channel_get_fake.call_count, 1,
              "debe leer el canal una vez");

}

ZTEST(temp_alarm_check, test_at_threshold)
{
	/* TODO(l8-task1): a reading equal to the threshold (30 C) is not an alarm.
	 * See TEST_SPEC.md "Suite temp_alarm_check" #2.
	 */
	struct temp_alarm_status status;

	sensor_fake_set_temperature(30);

	zassert_ok(temp_alarm_check(), "check debe funcionar");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");

	zassert_false(status.is_alarming, "30 C no debe activar la alarma");
	zassert_equal(status.alarm_count, 0, "no debe contar una alarma");
}

ZTEST(temp_alarm_check, test_above_threshold)
{
	/* TODO(l8-task1): a reading of 40 C raises the alarm and counts it.
	 * See TEST_SPEC.md "Suite temp_alarm_check" #3.
	 */
	struct temp_alarm_status status;

	sensor_fake_set_temperature(40);

	zassert_ok(temp_alarm_check(), "check debe funcionar");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");

	zassert_equal(status.last_temp, 40, "la última temperatura debe ser 40");
	zassert_true(status.is_alarming, "debe activarse la alarma");
	zassert_equal(status.alarm_count, 1, "debe contar una alarma");

}

/*
 * ============================================================================
 * Test Suite: temp_alarm_threshold
 *
 * Changing the threshold at run time.
 * ============================================================================
 */
ZTEST_SUITE(temp_alarm_threshold, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_threshold, test_new_threshold_clears_alarm)
{
	/* TODO(l8-task1): raise the alarm, then move the threshold
	 * above the reading. The alarm must clear and stay cleared.
	 * See TEST_SPEC.md "Suite temp_alarm_threshold" #1.
	 */
	struct temp_alarm_status status;

	/* 40 C supera el umbral inicial de 30 C. */
	sensor_fake_set_temperature(40);
	zassert_ok(temp_alarm_check(), "la primera lectura debe funcionar");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");
	zassert_true(status.is_alarming, "la primera lectura debe activar la alarma");

	/* Al subir el umbral a 50 C, la alarma debe apagarse. */
	zassert_ok(temp_alarm_set_threshold(50), "el nuevo umbral debe ser válido");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");
	zassert_false(status.is_alarming, "el cambio de umbral debe apagar la alarma");

	/* La misma temperatura ahora queda por debajo del nuevo umbral. */
	zassert_ok(temp_alarm_check(), "la segunda lectura debe funcionar");
	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");
	zassert_false(status.is_alarming, "la alarma debe permanecer apagada");
	zassert_equal(status.alarm_count, 1, "debe conservarse una alarma contada");	
	}

/*
 * ============================================================================
 * Test Suite: temp_alarm_reset
 *
 * temp_alarm_reset() clears the alarm but keeps the last reading.
 * ============================================================================
 */
ZTEST_SUITE(temp_alarm_reset, NULL, NULL, before, NULL, NULL);

ZTEST(temp_alarm_reset, test_reset_clears_state)
{
	/* TODO(l8-task1): raise the alarm three times, then reset.
	 * The alarm state must clear, but the last reading must stay.
	 * See TEST_SPEC.md "Suite temp_alarm_reset" #1.
	 */
	struct temp_alarm_status status;

	sensor_fake_set_temperature(40);

	for (int i = 0; i < 3; i++) {
    	zassert_ok(temp_alarm_check(), "cada lectura debe funcionar");
	}

	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");
	zassert_equal(status.alarm_count, 3, "debe haber tres alarmas contadas");

	temp_alarm_reset();

	zassert_ok(temp_alarm_get_status(&status), "get_status debe funcionar");
	zassert_false(status.is_alarming, "reset debe apagar la alarma");
	zassert_equal(status.alarm_count, 0, "reset debe borrar el contador");
	zassert_equal(status.last_error, 0, "reset debe borrar el último error");
	zassert_equal(status.last_temp, 40, "reset debe conservar la última lectura");
}
