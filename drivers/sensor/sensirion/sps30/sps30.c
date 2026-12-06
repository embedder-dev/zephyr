/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT sensirion_sps30

#include <errno.h>

#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/sensor/sps30.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/crc.h>

#include "sps30.h"

LOG_MODULE_REGISTER(SPS30, CONFIG_SENSOR_LOG_LEVEL);

uint8_t sps30_crc(const uint8_t *data)
{
	return crc8(data, 2U, SPS30_CRC_POLY, SPS30_CRC_INIT, false);
}

static int sps30_set_pointer(const struct device *dev, uint16_t ptr)
{
	const struct sps30_config *config = dev->config;
	uint8_t buf[2];

	sys_put_be16(ptr, buf);

	return i2c_write_dt(&config->i2c, buf, sizeof(buf));
}

/* Set the pointer, then read CRC-protected words; data is available immediately */
static int sps30_read_words(const struct device *dev, uint16_t ptr, uint16_t *words,
			    size_t num_words)
{
	const struct sps30_config *config = dev->config;
	uint8_t buf[SPS30_NUM_VALUES * SPS30_WORD_LEN];
	int ret;

	__ASSERT_NO_MSG(num_words <= SPS30_NUM_VALUES);

	ret = sps30_set_pointer(dev, ptr);
	if (ret != 0) {
		return ret;
	}

	ret = i2c_read_dt(&config->i2c, buf, num_words * SPS30_WORD_LEN);
	if (ret != 0) {
		return ret;
	}

	for (size_t i = 0; i < num_words; i++) {
		const uint8_t *word = &buf[i * SPS30_WORD_LEN];

		if (sps30_crc(word) != word[2]) {
			LOG_DBG("CRC mismatch in word %u", (unsigned int)i);
			return -EIO;
		}
		words[i] = sys_get_be16(word);
	}

	return 0;
}

static int sps30_start_measurement(const struct device *dev)
{
	const struct sps30_config *config = dev->config;
	uint8_t buf[2U + SPS30_WORD_LEN];

	sys_put_be16(SPS30_PTR_START_MEASUREMENT, buf);
	buf[2] = SPS30_FORMAT_UINT16;
	buf[3] = 0x00U;
	buf[4] = sps30_crc(&buf[2]);

	return i2c_write_dt(&config->i2c, buf, sizeof(buf));
}

int sps30_read_values(const struct device *dev, uint16_t *values)
{
	struct sps30_data *data = dev->data;
	uint16_t ready;
	int ret;

	/*
	 * A new measurement is available every second and Read Measured Values
	 * always returns the latest one, so the data-ready flag only matters
	 * until the first measurement after starting has completed.
	 */
	if (!data->first_ready) {
		ret = sps30_read_words(dev, SPS30_PTR_READ_DATA_READY, &ready, 1U);
		if (ret != 0) {
			return ret;
		}

		if ((ready & 0xFFU) == 0U) {
			return -EAGAIN;
		}

		data->first_ready = true;
	}

	return sps30_read_words(dev, SPS30_PTR_READ_VALUES, values, SPS30_NUM_VALUES);
}

static int sps30_sample_fetch(const struct device *dev, enum sensor_channel chan)
{
	struct sps30_data *data = dev->data;
	int ret;

	if ((chan != SENSOR_CHAN_ALL) && (sps30_chan_to_value(chan) < 0)) {
		return -ENOTSUP;
	}

	data->valid = false;

	ret = sps30_read_values(dev, data->values);
	if (ret != 0) {
		return ret;
	}

	data->valid = true;

	return 0;
}

static int sps30_channel_get(const struct device *dev, enum sensor_channel chan,
			     struct sensor_value *val)
{
	const struct sps30_data *data = dev->data;
	int idx = sps30_chan_to_value(chan);

	if (idx < 0) {
		return -ENOTSUP;
	}

	if (!data->valid) {
		return -ENODATA;
	}

	if (idx == SPS30_TYPICAL_SIZE_NM) {
		/* Reported in nm, exposed in um */
		return sensor_value_from_milli(val, data->values[idx]);
	}

	val->val1 = data->values[idx];
	val->val2 = 0;

	return 0;
}

static DEVICE_API(sensor, sps30_driver_api) = {
	.sample_fetch = sps30_sample_fetch,
	.channel_get = sps30_channel_get,
#ifdef CONFIG_SENSOR_ASYNC_API
	.submit = sps30_submit,
	.get_decoder = sps30_get_decoder,
#endif
};

static int sps30_init(const struct device *dev)
{
	const struct sps30_config *config = dev->config;
	uint16_t version;
	int ret;

	if (!i2c_is_ready_dt(&config->i2c)) {
		LOG_ERR_DEVICE_NOT_READY(config->i2c.bus);
		return -ENODEV;
	}

	ret = sps30_set_pointer(dev, SPS30_PTR_RESET);
	if (ret != 0) {
		LOG_ERR("Reset failed (%d)", ret);
		return ret;
	}
	k_msleep(SPS30_RESET_MS);

	ret = sps30_read_words(dev, SPS30_PTR_READ_VERSION, &version, 1U);
	if (ret != 0) {
		LOG_ERR("Failed to read firmware version (%d)", ret);
		return ret;
	}

	if ((version >> 8) < SPS30_MIN_FW_MAJOR) {
		LOG_ERR("Firmware %u.%u lacks the integer output format", version >> 8,
			version & 0xFFU);
		return -ENOTSUP;
	}

	ret = sps30_start_measurement(dev);
	if (ret != 0) {
		LOG_ERR("Failed to start measurement (%d)", ret);
		return ret;
	}
	k_msleep(SPS30_START_MEASUREMENT_MS);

	return 0;
}

#define SPS30_DEFINE(inst)                                                                         \
	static struct sps30_data sps30_data_##inst;                                                \
	static const struct sps30_config sps30_config_##inst = {                                   \
		.i2c = I2C_DT_SPEC_INST_GET(inst),                                                 \
	};                                                                                         \
	SENSOR_DEVICE_DT_INST_DEFINE(inst, sps30_init, NULL, &sps30_data_##inst,                   \
				     &sps30_config_##inst, POST_KERNEL,                            \
				     CONFIG_SENSOR_INIT_PRIORITY, &sps30_driver_api);

DT_INST_FOREACH_STATUS_OKAY(SPS30_DEFINE)
