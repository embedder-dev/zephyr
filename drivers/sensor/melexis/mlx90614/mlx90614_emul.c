/*
 * Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#define DT_DRV_COMPAT melexis_mlx90614

#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/drivers/emul.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/i2c_emul.h>
#include <zephyr/sys/crc.h>

#include "mlx90614_emul.h"

struct mlx90614_emul_data {
	uint16_t ambient_raw;
	uint16_t object_raw;
	bool corrupt_pec;
};

int mlx90614_emul_set_raw_word(const struct emul *target, uint8_t command, uint16_t raw)
{
	struct mlx90614_emul_data *data;

	if ((target == NULL) || (target->data == NULL)) {
		return -EINVAL;
	}

	data = target->data;

	switch (command) {
	case MLX90614_EMUL_RAM_AMBIENT:
		data->ambient_raw = raw;
		break;
	case MLX90614_EMUL_RAM_OBJECT:
		data->object_raw = raw;
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

int mlx90614_emul_set_pec_corrupt(const struct emul *target, bool corrupt)
{
	struct mlx90614_emul_data *data;

	if ((target == NULL) || (target->data == NULL)) {
		return -EINVAL;
	}

	data = target->data;
	data->corrupt_pec = corrupt;

	return 0;
}

int mlx90614_emul_reset(const struct emul *target)
{
	struct mlx90614_emul_data *data;

	if ((target == NULL) || (target->data == NULL)) {
		return -EINVAL;
	}

	data = target->data;
	data->ambient_raw = 0U;
	data->object_raw = 0U;
	data->corrupt_pec = false;

	return 0;
}

static int mlx90614_emul_transfer_i2c(const struct emul *target, struct i2c_msg *msgs, int num_msgs,
				      int addr)
{
	struct mlx90614_emul_data *data;
	uint16_t raw;
	uint8_t command;
	uint8_t pec_data[5];
	uint8_t pec;

	if ((target == NULL) || (target->data == NULL) || (msgs == NULL) || (num_msgs != 2) ||
	    (addr < 0) || (addr > 0x7f)) {
		return -EIO;
	}

	if ((msgs[0].buf == NULL) || (msgs[0].len != 1U) || (msgs[0].flags != I2C_MSG_WRITE) ||
	    (msgs[1].buf == NULL) || (msgs[1].len != 3U) ||
	    (msgs[1].flags != (I2C_MSG_RESTART | I2C_MSG_READ | I2C_MSG_STOP))) {
		return -EIO;
	}

	command = msgs[0].buf[0];
	data = target->data;

	switch (command) {
	case MLX90614_EMUL_RAM_AMBIENT:
		raw = data->ambient_raw;
		break;
	case MLX90614_EMUL_RAM_OBJECT:
		raw = data->object_raw;
		break;
	default:
		return -EIO;
	}

	pec_data[0] = (uint8_t)(addr << 1);
	pec_data[1] = command;
	pec_data[2] = (uint8_t)((addr << 1) | 1);
	pec_data[3] = (uint8_t)(raw & 0xffU);
	pec_data[4] = (uint8_t)(raw >> 8);
	pec = crc8(pec_data, sizeof(pec_data), CRC8_POLY, 0, false);
	if (data->corrupt_pec) {
		pec ^= 1U;
	}

	msgs[1].buf[0] = pec_data[3];
	msgs[1].buf[1] = pec_data[4];
	msgs[1].buf[2] = pec;

	return 0;
}

static int mlx90614_emul_init(const struct emul *target, const struct device *parent)
{
	ARG_UNUSED(parent);

	return mlx90614_emul_reset(target);
}

static const struct i2c_emul_api mlx90614_emul_api_i2c = {
	.transfer = mlx90614_emul_transfer_i2c,
};

#define MLX90614_EMUL_DEFINE(inst)                                                                 \
	static struct mlx90614_emul_data mlx90614_emul_data_##inst;                                \
	EMUL_DT_INST_DEFINE(inst, mlx90614_emul_init, &mlx90614_emul_data_##inst, NULL,            \
			    &mlx90614_emul_api_i2c, NULL);

DT_INST_FOREACH_STATUS_OKAY(MLX90614_EMUL_DEFINE)
