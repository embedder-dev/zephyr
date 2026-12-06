/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/ztest.h>

#include "mlx90614_emul.h"

struct mlx90614_fixture {
	const struct device *dev;
	const struct emul *target;
};

static void mlx90614_after(void *data)
{
	const struct mlx90614_fixture *fixture = data;

	zassert_ok(mlx90614_emul_reset(fixture->target));
}

static void *mlx90614_setup(void)
{
	static struct mlx90614_fixture fixture = {
		.dev = DEVICE_DT_GET(DT_ALIAS(mlx90614)),
		.target = EMUL_DT_GET(DT_ALIAS(mlx90614)),
	};

	zassert_not_null(fixture.dev);
	zassert_not_null(fixture.target);
	zassert_true(device_is_ready(fixture.dev));

	return &fixture;
}

ZTEST_SUITE(mlx90614, NULL, mlx90614_setup, NULL, mlx90614_after, NULL);

ZTEST_F(mlx90614, test_fetch_temperatures)
{
	struct sensor_value ambient = {0};
	struct sensor_value die = {0};

	zassert_ok(mlx90614_emul_set_raw_word(fixture->target, MLX90614_EMUL_RAM_AMBIENT, 14808U));
	zassert_ok(mlx90614_emul_set_raw_word(fixture->target, MLX90614_EMUL_RAM_OBJECT, 14908U));

	zassert_ok(sensor_sample_fetch(fixture->dev));
	zassert_ok(sensor_channel_get(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, &ambient));
	zassert_ok(sensor_channel_get(fixture->dev, SENSOR_CHAN_DIE_TEMP, &die));

	zassert_equal(25, ambient.val1);
	zassert_equal(10000, ambient.val2);
	zassert_equal(23, die.val1);
	zassert_equal(10000, die.val2);
}

ZTEST_F(mlx90614, test_corrupt_pec_invalidates_channel)
{
	struct sensor_value value = {0};

	zassert_ok(mlx90614_emul_set_raw_word(fixture->target, MLX90614_EMUL_RAM_OBJECT, 14908U));
	zassert_ok(mlx90614_emul_set_pec_corrupt(fixture->target, true));

	zassert_equal(-EIO, sensor_sample_fetch_chan(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP));
	zassert_equal(-ENODATA, sensor_channel_get(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, &value));
}

ZTEST_F(mlx90614, test_object_invalid_word_invalidates_channel)
{
	struct sensor_value value = {0};

	zassert_ok(mlx90614_emul_set_raw_word(fixture->target, MLX90614_EMUL_RAM_OBJECT, 0x8000U));

	zassert_equal(-EIO, sensor_sample_fetch_chan(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP));
	zassert_equal(-ENODATA, sensor_channel_get(fixture->dev, SENSOR_CHAN_AMBIENT_TEMP, &value));
}
