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
#include <zephyr/rtio/rtio.h>
#include <zephyr/ztest.h>

#include "sps30_emul.h"
#include "sps30_test.h"

#define SPS30_NODE DT_ALIAS(sps30)

SENSOR_DT_READ_IODEV(sps30_iodev, SPS30_NODE, {SENSOR_CHAN_PM_2_5, 0},
		     {(enum sensor_channel)SENSOR_CHAN_SPS30_NC_10, 0},
		     {(enum sensor_channel)SENSOR_CHAN_SPS30_TYPICAL_PARTICLE_SIZE, 0});
RTIO_DEFINE(sps30_rtio, 1, 1);

static void *sps30_async_setup(void)
{
	sps30_test_prepare();

	return NULL;
}

static void sps30_async_before(void *f)
{
	ARG_UNUSED(f);

	sps30_emul_set_corrupt_crc(EMUL_DT_GET(SPS30_NODE), false);
}

ZTEST_SUITE(sps30_async, NULL, sps30_async_setup, sps30_async_before, NULL, NULL);

static q31_t decode_q31(const uint8_t *buf, enum sensor_channel chan, int8_t *shift)
{
	const struct device *dev = DEVICE_DT_GET(SPS30_NODE);
	const struct sensor_decoder_api *decoder;
	struct sensor_chan_spec spec = {chan, 0};
	struct sensor_q31_data out = {0};
	uint32_t fit = 0;

	zassert_ok(sensor_get_decoder(dev, &decoder));
	zassert_equal(decoder->decode(buf, spec, &fit, 1, &out), 1);
	*shift = out.shift;

	return out.readings[0].value;
}

ZTEST(sps30_async, test_read_and_decode)
{
	uint8_t buf[48];
	int8_t shift;

	zassert_ok(sensor_read(&sps30_iodev, &sps30_rtio, buf, sizeof(buf)));

	/* Concentrations are integers scaled by 2^(31 - 16) */
	zassert_equal(decode_q31(buf, SENSOR_CHAN_PM_2_5, &shift), 8 << 15);
	zassert_equal(shift, 16);
	zassert_equal(decode_q31(buf, (enum sensor_channel)SENSOR_CHAN_SPS30_NC_10, &shift),
		      40 << 15);

	/* 550 nm is 0.55 um, scaled by 2^(31 - 7) and truncated */
	zassert_equal(decode_q31(buf, (enum sensor_channel)SENSOR_CHAN_SPS30_TYPICAL_PARTICLE_SIZE,
				 &shift),
		      9227468);
	zassert_equal(shift, 7);
}

ZTEST(sps30_async, test_read_crc_error)
{
	uint8_t buf[48];

	sps30_emul_set_corrupt_crc(EMUL_DT_GET(SPS30_NODE), true);

	zassert_equal(sensor_read(&sps30_iodev, &sps30_rtio, buf, sizeof(buf)), -EIO);
}
