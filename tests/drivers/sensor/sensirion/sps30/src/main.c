/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/sps30.h>
#include <zephyr/ztest.h>

#include "sps30.h"
#include "sps30_emul.h"
#include "sps30_test.h"

/* MC 1.0/2.5/4.0/10, NC 0.5/1.0/2.5/4.0/10, typical particle size 550 nm */
static const uint16_t test_values[SPS30_NUM_VALUES] = {5, 8, 10, 12, 30, 36, 38, 39, 40, 550};

void sps30_test_prepare(void)
{
	static bool first_fetch_checked;
	const struct device *dev = DEVICE_DT_GET(DT_ALIAS(sps30));
	const struct emul *target = EMUL_DT_GET(DT_ALIAS(sps30));

	zassert_true(device_is_ready(dev));
	zassert_equal(sps30_emul_get_format(target), SPS30_FORMAT_UINT16);

	sps30_emul_set_values(target, test_values);
	sps30_emul_set_corrupt_crc(target, false);

	/* Until the first measurement completes, fetching reports no data yet */
	if (!first_fetch_checked) {
		first_fetch_checked = true;
		zassert_equal(sensor_sample_fetch(dev), -EAGAIN);
	}

	sps30_emul_set_data_ready(target, true);
}

static void *sps30_setup(void)
{
	sps30_test_prepare();

	return NULL;
}

static void sps30_before(void *f)
{
	ARG_UNUSED(f);

	sps30_emul_set_values(EMUL_DT_GET(DT_ALIAS(sps30)), test_values);
	sps30_emul_set_corrupt_crc(EMUL_DT_GET(DT_ALIAS(sps30)), false);
}

ZTEST_SUITE(sps30, NULL, sps30_setup, sps30_before, NULL, NULL);

ZTEST(sps30, test_fetch_mass_concentration)
{
	const struct device *dev = DEVICE_DT_GET(DT_ALIAS(sps30));
	struct sensor_value val;

	zassert_ok(sensor_sample_fetch(dev));

	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_PM_1_0, &val));
	zassert_equal(val.val1, 5);
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_PM_2_5, &val));
	zassert_equal(val.val1, 8);
	zassert_ok(sensor_channel_get(dev, (enum sensor_channel)SENSOR_CHAN_SPS30_PM_4_0, &val));
	zassert_equal(val.val1, 10);
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_PM_10, &val));
	zassert_equal(val.val1, 12);
	zassert_equal(val.val2, 0);
}

ZTEST(sps30, test_fetch_number_concentration_and_size)
{
	const struct device *dev = DEVICE_DT_GET(DT_ALIAS(sps30));
	struct sensor_value val;

	zassert_ok(sensor_sample_fetch_chan(dev, (enum sensor_channel)SENSOR_CHAN_SPS30_NC_10));

	zassert_ok(sensor_channel_get(dev, (enum sensor_channel)SENSOR_CHAN_SPS30_NC_0_5, &val));
	zassert_equal(val.val1, 30);
	zassert_ok(sensor_channel_get(dev, (enum sensor_channel)SENSOR_CHAN_SPS30_NC_10, &val));
	zassert_equal(val.val1, 40);

	/* 550 nm */
	zassert_ok(sensor_channel_get(
		dev, (enum sensor_channel)SENSOR_CHAN_SPS30_TYPICAL_PARTICLE_SIZE, &val));
	zassert_equal(val.val1, 0);
	zassert_equal(val.val2, 550000);
}

ZTEST(sps30, test_fetch_without_new_data_returns_latest)
{
	const struct device *dev = DEVICE_DT_GET(DT_ALIAS(sps30));
	struct sensor_value val;

	/* Read Measured Values clears the flag; later fetches still succeed */
	zassert_ok(sensor_sample_fetch(dev));
	zassert_ok(sensor_sample_fetch(dev));
	zassert_ok(sensor_channel_get(dev, SENSOR_CHAN_PM_2_5, &val));
	zassert_equal(val.val1, 8);
}

ZTEST(sps30, test_crc_error_invalidates_sample)
{
	const struct device *dev = DEVICE_DT_GET(DT_ALIAS(sps30));
	struct sensor_value val;

	zassert_ok(sensor_sample_fetch(dev));

	sps30_emul_set_corrupt_crc(EMUL_DT_GET(DT_ALIAS(sps30)), true);
	zassert_equal(sensor_sample_fetch(dev), -EIO);
	zassert_equal(sensor_channel_get(dev, SENSOR_CHAN_PM_2_5, &val), -ENODATA);
}

ZTEST(sps30, test_unsupported_channel)
{
	const struct device *dev = DEVICE_DT_GET(DT_ALIAS(sps30));
	struct sensor_value val;

	zassert_ok(sensor_sample_fetch(dev));
	zassert_equal(sensor_sample_fetch_chan(dev, SENSOR_CHAN_PM_0_3_COUNT), -ENOTSUP);
	zassert_equal(sensor_channel_get(dev, SENSOR_CHAN_PM_0_3_COUNT, &val), -ENOTSUP);
}
