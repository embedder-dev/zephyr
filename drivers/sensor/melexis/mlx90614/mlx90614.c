/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT melexis_mlx90614

#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/crc.h>
#include <zephyr/sys/util.h>

LOG_MODULE_REGISTER(MLX90614, CONFIG_SENSOR_LOG_LEVEL);

#define MLX90614_RAM_AMBIENT_TEMP 0x06U
#define MLX90614_RAM_OBJECT_TEMP  0x07U
#define MLX90614_ERROR_BIT        BIT(15)

#define MLX90614_VALID_OBJECT_TEMP BIT(0)
#define MLX90614_VALID_DIE_TEMP    BIT(1)

#define MLX90614_MICRO_C_PER_LSB       20000
#define MLX90614_KELVIN_OFFSET_MICRO_C 273150000

struct mlx90614_config {
	struct i2c_dt_spec i2c;
};

struct mlx90614_data {
	int32_t object_temp_micro_c;
	int32_t die_temp_micro_c;
	uint8_t valid_channels;
};

static int mlx90614_read_ram(const struct mlx90614_config *config, uint8_t command, uint16_t *value)
{
	uint8_t rx_buf[3];
	uint8_t pec_data[5];
	uint8_t expected_pec;
	uint16_t raw;
	int ret;

	ret = i2c_write_read_dt(&config->i2c, &command, sizeof(command), rx_buf, sizeof(rx_buf));
	if (ret != 0) {
		return ret;
	}

	pec_data[0] = (uint8_t)(config->i2c.addr << 1);
	pec_data[1] = command;
	pec_data[2] = (uint8_t)((config->i2c.addr << 1) | 1U);
	pec_data[3] = rx_buf[0];
	pec_data[4] = rx_buf[1];
	expected_pec = crc8(pec_data, sizeof(pec_data), CRC8_POLY, 0U, false);
	if (expected_pec != rx_buf[2]) {
		LOG_DBG("PEC mismatch for RAM command 0x%02x", command);
		return -EIO;
	}

	raw = ((uint16_t)rx_buf[1] << 8) | rx_buf[0];
	if ((raw & MLX90614_ERROR_BIT) != 0U) {
		return -EIO;
	}

	*value = raw;
	return 0;
}

static int32_t mlx90614_raw_to_micro_c(uint16_t raw)
{
	return ((int32_t)raw * MLX90614_MICRO_C_PER_LSB) - MLX90614_KELVIN_OFFSET_MICRO_C;
}

static int mlx90614_sample_fetch(const struct device *dev, enum sensor_channel chan)
{
	struct mlx90614_data *data = dev->data;
	const struct mlx90614_config *config = dev->config;
	uint16_t ambient_raw = 0U;
	uint16_t object_raw = 0U;
	uint8_t valid_channels = 0U;
	int ret;

	data->valid_channels = 0U;

	if ((chan != SENSOR_CHAN_ALL) && (chan != SENSOR_CHAN_AMBIENT_TEMP) &&
	    (chan != SENSOR_CHAN_DIE_TEMP)) {
		return -ENOTSUP;
	}

	if ((chan == SENSOR_CHAN_ALL) || (chan == SENSOR_CHAN_DIE_TEMP)) {
		ret = mlx90614_read_ram(config, MLX90614_RAM_AMBIENT_TEMP, &ambient_raw);
		if (ret != 0) {
			return ret;
		}
		valid_channels |= MLX90614_VALID_DIE_TEMP;
	}

	if ((chan == SENSOR_CHAN_ALL) || (chan == SENSOR_CHAN_AMBIENT_TEMP)) {
		ret = mlx90614_read_ram(config, MLX90614_RAM_OBJECT_TEMP, &object_raw);
		if (ret != 0) {
			return ret;
		}
		valid_channels |= MLX90614_VALID_OBJECT_TEMP;
	}

	if ((valid_channels & MLX90614_VALID_DIE_TEMP) != 0U) {
		data->die_temp_micro_c = mlx90614_raw_to_micro_c(ambient_raw);
	}
	if ((valid_channels & MLX90614_VALID_OBJECT_TEMP) != 0U) {
		data->object_temp_micro_c = mlx90614_raw_to_micro_c(object_raw);
	}
	data->valid_channels = valid_channels;

	return 0;
}

static int mlx90614_channel_get(const struct device *dev, enum sensor_channel chan,
				struct sensor_value *val)
{
	const struct mlx90614_data *data = dev->data;
	int32_t temp_micro_c;

	if (val == NULL) {
		return -EINVAL;
	}

	if (chan == SENSOR_CHAN_AMBIENT_TEMP) {
		if ((data->valid_channels & MLX90614_VALID_OBJECT_TEMP) == 0U) {
			return -ENODATA;
		}
		temp_micro_c = data->object_temp_micro_c;
	} else if (chan == SENSOR_CHAN_DIE_TEMP) {
		if ((data->valid_channels & MLX90614_VALID_DIE_TEMP) == 0U) {
			return -ENODATA;
		}
		temp_micro_c = data->die_temp_micro_c;
	} else {
		return -ENOTSUP;
	}

	val->val1 = temp_micro_c / 1000000;
	val->val2 = temp_micro_c % 1000000;

	return 0;
}

static DEVICE_API(sensor, mlx90614_driver_api) = {
	.sample_fetch = mlx90614_sample_fetch,
	.channel_get = mlx90614_channel_get,
};

static int mlx90614_init(const struct device *dev)
{
	const struct mlx90614_config *config = dev->config;

	if (!i2c_is_ready_dt(&config->i2c)) {
		LOG_ERR_DEVICE_NOT_READY(config->i2c.bus);
		return -ENODEV;
	}

	return 0;
}

#define MLX90614_DEFINE(inst)                                                                      \
	static struct mlx90614_data mlx90614_data_##inst;                                          \
	static const struct mlx90614_config mlx90614_config_##inst = {                             \
		.i2c = I2C_DT_SPEC_INST_GET(inst),                                                 \
	};                                                                                         \
	SENSOR_DEVICE_DT_INST_DEFINE(inst, mlx90614_init, NULL, &mlx90614_data_##inst,             \
				     &mlx90614_config_##inst, POST_KERNEL,                         \
				     CONFIG_SENSOR_INIT_PRIORITY, &mlx90614_driver_api);

DT_INST_FOREACH_STATUS_OKAY(MLX90614_DEFINE)
